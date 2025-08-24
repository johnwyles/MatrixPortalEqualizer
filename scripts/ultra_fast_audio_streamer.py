#!/usr/bin/env python3
"""
Ultra-Fast Audio Streamer for Matrix Portal M4 - Phase 2 Implementation
Achieves <50ms latency by sending pre-computed FFT bins instead of raw audio
"""

import sys
import time
import struct
import serial
import serial.tools.list_ports
import numpy as np
import threading
import queue
from typing import Optional, List
from dataclasses import dataclass

# Audio backend with fallbacks
try:
    import sounddevice as sd
    AUDIO_BACKEND = 'sounddevice'
except ImportError:
    try:
        import pyaudio
        AUDIO_BACKEND = 'pyaudio'
    except ImportError:
        print("Error: Install sounddevice or pyaudio:")
        print("  pip install sounddevice numpy")
        sys.exit(1)

# Ultra-fast configuration for <50ms latency
SAMPLE_RATE = 22050      # Match Matrix Portal ADC rate
CHANNELS = 1             # Mono for maximum speed
FFT_SIZE = 256           # Small FFT for low latency
CHUNK_SIZE = FFT_SIZE    # Process exactly one FFT worth
OVERLAP = 128            # 50% overlap for smooth transitions
BAUDRATE = 2000000       # 2Mbps

# Frequency band configuration
NUM_BANDS = 16           # Reduce to 16 bands for speed
FREQ_MIN = 80            # Bass starts at 80Hz
FREQ_MAX = 8000          # Upper limit for music visualization

@dataclass
class AudioPacket:
    """Ultra-compact audio packet containing only essential data"""
    timestamp: int           # 4 bytes - microsecond timestamp
    audio_level: float      # 4 bytes - RMS level (0-1)
    peak_level: float       # 4 bytes - Peak level (0-1) 
    bands: List[float]      # 64 bytes - 16 bands × 4 bytes each
    
    def to_bytes(self) -> bytes:
        """Pack into minimal 76-byte packet"""
        data = struct.pack('<I', self.timestamp & 0xFFFFFFFF)
        data += struct.pack('<ff', self.audio_level, self.peak_level)
        for band in self.bands:
            data += struct.pack('<f', band)
        return data
    
    @classmethod
    def from_bytes(cls, data: bytes) -> 'AudioPacket':
        """Unpack from bytes"""
        timestamp = struct.unpack('<I', data[0:4])[0]
        audio_level, peak_level = struct.unpack('<ff', data[4:12])
        bands = []
        for i in range(NUM_BANDS):
            band = struct.unpack('<f', data[12 + i*4:16 + i*4])[0]
            bands.append(band)
        return cls(timestamp, audio_level, peak_level, bands)

class UltraFastAudioProcessor:
    """Processes audio with minimal latency using optimized FFT"""
    
    def __init__(self):
        self.window = np.hanning(FFT_SIZE)
        self.freq_bins = np.fft.rfftfreq(FFT_SIZE, 1/SAMPLE_RATE)
        
        # Pre-calculate band mapping for speed
        self.band_indices = self._calculate_band_mapping()
        
        # Overlapping buffer for smooth processing
        self.overlap_buffer = np.zeros(OVERLAP, dtype=np.float32)
        
        # Peak tracking
        self.peak_level = 0.0
        self.peak_decay = 0.95
        
    def _calculate_band_mapping(self) -> List[tuple]:
        """Pre-calculate frequency band to FFT bin mapping"""
        band_edges = np.logspace(np.log10(FREQ_MIN), np.log10(FREQ_MAX), NUM_BANDS + 1)
        band_indices = []
        
        for i in range(NUM_BANDS):
            start_freq = band_edges[i]
            end_freq = band_edges[i + 1]
            
            start_bin = int(start_freq * FFT_SIZE / SAMPLE_RATE)
            end_bin = int(end_freq * FFT_SIZE / SAMPLE_RATE)
            
            # Ensure valid range
            start_bin = max(1, start_bin)  # Skip DC component
            end_bin = min(FFT_SIZE // 2, end_bin)
            
            band_indices.append((start_bin, end_bin))
        
        return band_indices
    
    def process_audio_chunk(self, audio_chunk: np.ndarray) -> AudioPacket:
        """Process audio chunk and return FFT bands with minimal latency"""
        start_time = time.time() * 1000000  # Microseconds
        
        # Convert to float32 for processing speed
        if audio_chunk.dtype != np.float32:
            audio_chunk = audio_chunk.astype(np.float32) / 32768.0
        
        # Combine with overlap buffer for continuity
        full_buffer = np.concatenate([self.overlap_buffer, audio_chunk])
        
        # Save overlap for next iteration
        self.overlap_buffer = audio_chunk[-OVERLAP:].copy()
        
        # Apply window to reduce spectral leakage
        windowed = full_buffer * self.window
        
        # Compute FFT (optimized real FFT)
        fft_result = np.fft.rfft(windowed)
        magnitudes = np.abs(fft_result)
        
        # Calculate audio levels
        rms_level = np.sqrt(np.mean(audio_chunk ** 2))
        current_peak = np.max(np.abs(audio_chunk))
        
        # Update peak with decay
        self.peak_level = max(current_peak, self.peak_level * self.peak_decay)
        
        # Extract frequency bands using pre-calculated indices
        bands = []
        for start_bin, end_bin in self.band_indices:
            if start_bin < end_bin:
                band_magnitude = np.mean(magnitudes[start_bin:end_bin])
                bands.append(min(band_magnitude / 1000.0, 1.0))  # Normalize and clamp
            else:
                bands.append(0.0)
        
        # Ensure we have exactly NUM_BANDS
        while len(bands) < NUM_BANDS:
            bands.append(0.0)
        
        timestamp = int(start_time) & 0xFFFFFFFF
        return AudioPacket(timestamp, rms_level, self.peak_level, bands[:NUM_BANDS])

class MatrixPortalUltraFastStreamer:
    def __init__(self, port: Optional[str] = None):
        self.port = port
        self.serial = None
        self.audio_stream = None
        self.processor = UltraFastAudioProcessor()
        self.running = False
        
        # Ultra-fast queue with minimal buffering
        self.packet_queue = queue.Queue(maxsize=2)  # Only 2 packets max
        
        # Performance metrics
        self.stats = {
            'packets_sent': 0,
            'processing_time_us': 0,
            'serial_time_us': 0,
            'max_latency_us': 0,
            'dropped_packets': 0,
            'start_time': time.time()
        }
    
    def find_matrix_portal(self) -> Optional[str]:
        """Find Matrix Portal with enhanced detection"""
        ports = serial.tools.list_ports.comports()
        
        # Try Adafruit VID first
        for port in ports:
            if port.vid == 0x239A:
                return port.device
        
        # Try handshake with likely ports
        candidates = [p for p in ports if 'ACM' in p.device or 'USB' in p.device]
        for port in candidates:
            try:
                test_serial = serial.Serial(port.device, BAUDRATE, timeout=0.5)
                test_serial.write(b'PING\\n')
                time.sleep(0.1)
                if test_serial.in_waiting:
                    response = test_serial.readline().decode().strip()
                    if 'MATRIX_PORTAL' in response or 'PONG' in response:
                        test_serial.close()
                        return port.device
                test_serial.close()
            except:
                continue
        
        return None
    
    def connect(self) -> bool:
        """Connect with optimized settings for minimum latency"""
        if not self.port:
            self.port = self.find_matrix_portal()
            if not self.port:
                print("Matrix Portal M4 not found!")
                return False
        
        try:
            self.serial = serial.Serial(
                port=self.port,
                baudrate=BAUDRATE,
                bytesize=8,
                parity='N',
                stopbits=1,
                timeout=0.001,      # 1ms timeout for minimum latency
                write_timeout=0.001  # 1ms write timeout
            )
            
            # Minimal connection setup
            time.sleep(0.1)
            self.serial.reset_input_buffer()
            self.serial.reset_output_buffer()
            
            print(f"Connected to {self.port} (ultra-fast mode)")
            return True
            
        except Exception as e:
            print(f"Connection failed: {e}")
            return False
    
    def init_audio(self) -> bool:
        """Initialize audio with minimal latency configuration"""
        try:
            print(f"Initializing {AUDIO_BACKEND} for ultra-low latency...")
            
            if AUDIO_BACKEND == 'sounddevice':
                # Force use of PulseAudio monitor source
                import subprocess
                try:
                    # Use pactl to load module-virtual-source for monitoring
                    subprocess.run(['pactl', 'load-module', 'module-virtual-source', 'source_name=MonitorMaster'], 
                                  check=False, capture_output=True)
                    
                    # Use pipewire/pulseaudio default device but force it to work
                    device_id = 5  # pipewire device from the list
                    
                    print("Using PipeWire audio system for system monitoring")
                    
                except Exception as e:
                    print(f"Warning: Could not configure monitor source: {e}")
                    device_id = sd.default.device[0]
                
                self.audio_stream = sd.InputStream(
                    samplerate=SAMPLE_RATE,
                    channels=CHANNELS,
                    dtype=np.int16,
                    blocksize=CHUNK_SIZE,
                    callback=self.audio_callback_sd,
                    device=device_id,
                    latency='low'  # Request low latency from driver
                )
            
            else:  # PyAudio fallback
                self.pa = pyaudio.PyAudio()
                device_id = self.pa.get_default_input_device_info()['index']
                
                self.audio_stream = self.pa.open(
                    format=pyaudio.paInt16,
                    channels=CHANNELS,
                    rate=SAMPLE_RATE,
                    input=True,
                    input_device_index=device_id,
                    frames_per_buffer=CHUNK_SIZE,
                    stream_callback=self.audio_callback_pa
                )
            
            print(f"Audio: {SAMPLE_RATE}Hz, {CHUNK_SIZE} samples, ~{CHUNK_SIZE/SAMPLE_RATE*1000:.1f}ms chunks")
            return True
            
        except Exception as e:
            print(f"Audio initialization failed: {e}")
            return False
    
    def audio_callback_sd(self, indata, frames, time, status):
        """Sounddevice callback - process immediately"""
        if not self.running:
            return
        
        start_time = time.inputBufferAdcTime * 1000000  # Convert to microseconds
        
        try:
            # Process audio chunk to FFT bands
            audio_chunk = indata[:, 0] if indata.ndim > 1 else indata  # Ensure mono
            packet = self.processor.process_audio_chunk(audio_chunk)
            
            # Try to queue packet without blocking
            try:
                self.packet_queue.put_nowait(packet)
            except queue.Full:
                # Drop oldest packet to maintain real-time performance
                try:
                    self.packet_queue.get_nowait()
                    self.packet_queue.put_nowait(packet)
                    self.stats['dropped_packets'] += 1
                except queue.Empty:
                    pass
        
        except Exception as e:
            self.stats['dropped_packets'] += 1
    
    def audio_callback_pa(self, in_data, frame_count, time_info, status):
        """PyAudio callback"""
        if self.running:
            audio_chunk = np.frombuffer(in_data, dtype=np.int16)
            packet = self.processor.process_audio_chunk(audio_chunk)
            
            try:
                self.packet_queue.put_nowait(packet)
            except queue.Full:
                self.stats['dropped_packets'] += 1
        
        return (None, pyaudio.paContinue)
    
    def streaming_thread(self):
        """Ultra-fast streaming with minimal processing"""
        print("Ultra-fast streaming thread started")
        
        while self.running:
            try:
                # Get packet with minimal timeout
                packet = self.packet_queue.get(timeout=0.005)  # 5ms max wait
                
                # Send immediately without additional processing
                packet_bytes = packet.to_bytes()
                
                send_start = time.time() * 1000000
                self.serial.write(packet_bytes)
                send_time = time.time() * 1000000 - send_start
                
                # Update statistics
                self.stats['packets_sent'] += 1
                self.stats['serial_time_us'] = int(send_time)
                
                # Calculate end-to-end latency
                current_time = int(time.time() * 1000000) & 0xFFFFFFFF
                latency = current_time - packet.timestamp
                if latency > 0:  # Handle timestamp wraparound
                    self.stats['max_latency_us'] = max(self.stats['max_latency_us'], latency)
                
            except queue.Empty:
                continue
            except Exception as e:
                print(f"Streaming error: {e}")
                break
    
    def start(self):
        """Start ultra-fast streaming"""
        print("Starting ultra-fast audio streaming...")
        self.running = True
        
        # Start threads
        self.stream_thread = threading.Thread(target=self.streaming_thread, daemon=True)
        self.stream_thread.start()
        
        # Start audio
        if AUDIO_BACKEND == 'sounddevice':
            self.audio_stream.start()
        else:
            self.audio_stream.start_stream()
        
        print("Streaming active. Target latency: <50ms")
        
        # Monitor performance
        last_stats = time.time()
        while self.running:
            try:
                time.sleep(1)
                
                if time.time() - last_stats > 3:
                    self.print_performance_stats()
                    last_stats = time.time()
                
            except KeyboardInterrupt:
                break
    
    def stop(self):
        """Stop streaming"""
        print("\\nStopping ultra-fast stream...")
        self.running = False
        
        if self.audio_stream:
            if AUDIO_BACKEND == 'sounddevice':
                self.audio_stream.stop()
                self.audio_stream.close()
            else:
                self.audio_stream.stop_stream()
                self.audio_stream.close()
                self.pa.terminate()
        
        if hasattr(self, 'stream_thread'):
            self.stream_thread.join(timeout=1)
        
        if self.serial:
            self.serial.close()
        
        self.print_performance_stats()
    
    def print_performance_stats(self):
        """Print performance metrics"""
        runtime = time.time() - self.stats['start_time']
        
        if runtime > 0:
            pkt_rate = self.stats['packets_sent'] / runtime
            drop_rate = self.stats['dropped_packets'] / runtime if runtime > 0 else 0
            
            print(f"\\rPerf: {pkt_rate:.0f} pkt/s | "
                  f"Latency: {self.stats['max_latency_us']/1000:.1f}ms | "
                  f"Drops: {drop_rate:.1f}/s | "
                  f"Serial: {self.stats['serial_time_us']}μs", end="")

def main():
    print("Matrix Portal M4 Ultra-Fast Audio Streamer")
    print("==========================================")
    print(f"Target: <50ms latency with {NUM_BANDS} frequency bands")
    
    port = sys.argv[1] if len(sys.argv) > 1 else None
    streamer = MatrixPortalUltraFastStreamer(port)
    
    if not streamer.connect():
        sys.exit(1)
    
    if not streamer.init_audio():
        sys.exit(1)
    
    try:
        streamer.start()
    except KeyboardInterrupt:
        pass
    finally:
        streamer.stop()

if __name__ == '__main__':
    main()