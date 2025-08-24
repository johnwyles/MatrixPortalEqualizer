#!/usr/bin/env python3
"""
High-speed CDC Serial Audio Streamer for Matrix Portal M4
Captures system audio and streams it to the Matrix Portal via USB CDC at 2Mbps
"""

import sys
import time
import struct
import serial
import serial.tools.list_ports
import numpy as np
import threading
import queue
from typing import Optional

# Audio capture backend selection
try:
    import sounddevice as sd
    AUDIO_BACKEND = 'sounddevice'
except ImportError:
    try:
        import pyaudio
        AUDIO_BACKEND = 'pyaudio'
    except ImportError:
        print("Error: No audio backend found. Install sounddevice or pyaudio:")
        print("  pip install sounddevice")
        print("  or")
        print("  pip install pyaudio")
        sys.exit(1)

# Configuration
SAMPLE_RATE = 44100
CHANNELS = 2
CHUNK_SIZE = 512  # Samples per chunk
BAUDRATE = 2000000  # 2Mbps
PACKET_HEADER = b'\xAA\x55'
PACKET_FOOTER = b'\x55\xAA'

class MatrixPortalAudioStreamer:
    def __init__(self, port: Optional[str] = None):
        self.port = port
        self.serial = None
        self.audio_stream = None
        self.running = False
        self.audio_queue = queue.Queue(maxsize=10)
        self.stats = {
            'packets_sent': 0,
            'bytes_sent': 0,
            'errors': 0,
            'start_time': time.time()
        }
        
    def find_matrix_portal(self) -> Optional[str]:
        """Find Matrix Portal M4 serial port"""
        ports = serial.tools.list_ports.comports()
        for port in ports:
            # Check for Adafruit vendor ID or Matrix Portal product string
            if port.vid == 0x239A or 'Matrix Portal' in (port.product or ''):
                return port.device
            # Also check for generic CDC ACM devices
            if 'ACM' in port.device or 'USB' in port.device:
                # Try to connect and check for handshake
                try:
                    test_serial = serial.Serial(port.device, BAUDRATE, timeout=1)
                    test_serial.write(b'\n')
                    time.sleep(0.1)
                    if test_serial.in_waiting:
                        response = test_serial.readline().decode().strip()
                        if 'MATRIX_PORTAL' in response:
                            test_serial.close()
                            return port.device
                    test_serial.close()
                except:
                    pass
        return None
    
    def connect(self) -> bool:
        """Connect to Matrix Portal"""
        if not self.port:
            self.port = self.find_matrix_portal()
            if not self.port:
                print("Error: Matrix Portal M4 not found")
                print("Please ensure the device is connected and drivers are installed")
                return False
        
        try:
            print(f"Connecting to {self.port} at {BAUDRATE} baud...")
            self.serial = serial.Serial(
                port=self.port,
                baudrate=BAUDRATE,
                bytesize=8,
                parity='N',
                stopbits=1,
                timeout=1,
                write_timeout=1
            )
            
            # Wait for connection
            time.sleep(2)
            
            # Clear any pending data
            self.serial.reset_input_buffer()
            self.serial.reset_output_buffer()
            
            # Send newline to trigger handshake
            self.serial.write(b'\n')
            time.sleep(0.1)
            
            # Check for handshake
            if self.serial.in_waiting:
                response = self.serial.readline().decode().strip()
                if 'MATRIX_PORTAL_AUDIO' in response:
                    print(f"Connected! Handshake: {response}")
                    return True
                elif 'CONNECTED' in response:
                    print("Matrix Portal ready for audio streaming")
                    return True
            
            print("Warning: No handshake received, attempting to stream anyway...")
            return True
            
        except Exception as e:
            print(f"Error connecting to serial port: {e}")
            return False
    
    def init_audio(self) -> bool:
        """Initialize audio capture"""
        try:
            if AUDIO_BACKEND == 'sounddevice':
                print("Using sounddevice backend")
                
                # List audio devices
                devices = sd.query_devices()
                print("\nAvailable audio devices:")
                for i, dev in enumerate(devices):
                    if dev['max_input_channels'] > 0:
                        print(f"  [{i}] {dev['name']} ({dev['max_input_channels']} ch)")
                
                # Use default input device or loopback if available
                device_id = sd.default.device[0]
                
                # Look for loopback/monitor device
                for i, dev in enumerate(devices):
                    name_lower = dev['name'].lower()
                    if 'loopback' in name_lower or 'monitor' in name_lower or 'stereo mix' in name_lower:
                        device_id = i
                        print(f"Using loopback device: {dev['name']}")
                        break
                
                self.audio_stream = sd.InputStream(
                    samplerate=SAMPLE_RATE,
                    channels=CHANNELS,
                    dtype='int16',
                    blocksize=CHUNK_SIZE,
                    callback=self.audio_callback,
                    device=device_id
                )
                
            else:  # pyaudio
                print("Using PyAudio backend")
                self.pa = pyaudio.PyAudio()
                
                # List audio devices
                print("\nAvailable audio devices:")
                for i in range(self.pa.get_device_count()):
                    info = self.pa.get_device_info_by_index(i)
                    if info['maxInputChannels'] > 0:
                        print(f"  [{i}] {info['name']} ({info['maxInputChannels']} ch)")
                
                # Use default input device
                device_id = self.pa.get_default_input_device_info()['index']
                
                # Look for loopback/monitor device
                for i in range(self.pa.get_device_count()):
                    info = self.pa.get_device_info_by_index(i)
                    name_lower = info['name'].lower()
                    if 'loopback' in name_lower or 'monitor' in name_lower or 'stereo mix' in name_lower:
                        device_id = i
                        print(f"Using loopback device: {info['name']}")
                        break
                
                self.audio_stream = self.pa.open(
                    format=pyaudio.paInt16,
                    channels=CHANNELS,
                    rate=SAMPLE_RATE,
                    input=True,
                    input_device_index=device_id,
                    frames_per_buffer=CHUNK_SIZE,
                    stream_callback=self.audio_callback_pyaudio
                )
            
            print(f"Audio initialized: {SAMPLE_RATE}Hz, {CHANNELS} channels")
            return True
            
        except Exception as e:
            print(f"Error initializing audio: {e}")
            print("\nTroubleshooting:")
            print("1. On Linux: Install PulseAudio loopback: pactl load-module module-loopback")
            print("2. On Windows: Enable 'Stereo Mix' in recording devices")
            print("3. On Mac: Use BlackHole or Soundflower for audio routing")
            return False
    
    def audio_callback(self, indata, frames, time_info, status):
        """Sounddevice audio callback"""
        if status:
            self.stats['errors'] += 1
        
        if self.running and not self.audio_queue.full():
            # Convert to int16 if needed
            audio_data = indata.astype(np.int16).tobytes()
            self.audio_queue.put_nowait(audio_data)
    
    def audio_callback_pyaudio(self, in_data, frame_count, time_info, status):
        """PyAudio audio callback"""
        if status:
            self.stats['errors'] += 1
        
        if self.running and not self.audio_queue.full():
            self.audio_queue.put_nowait(in_data)
        
        return (None, pyaudio.paContinue)
    
    def send_audio_packet(self, audio_data: bytes):
        """Send audio packet with header and footer"""
        try:
            packet = PACKET_HEADER + audio_data + PACKET_FOOTER
            self.serial.write(packet)
            self.stats['packets_sent'] += 1
            self.stats['bytes_sent'] += len(packet)
        except Exception as e:
            self.stats['errors'] += 1
            if self.stats['errors'] % 100 == 0:
                print(f"Send errors: {self.stats['errors']}")
    
    def streaming_thread(self):
        """Thread for streaming audio data"""
        print("Streaming thread started")
        
        while self.running:
            try:
                # Get audio data from queue (with timeout to allow checking running flag)
                audio_data = self.audio_queue.get(timeout=0.1)
                self.send_audio_packet(audio_data)
                
            except queue.Empty:
                continue
            except Exception as e:
                print(f"Streaming error: {e}")
                self.stats['errors'] += 1
    
    def start(self):
        """Start audio streaming"""
        if not self.serial:
            print("Error: Not connected to Matrix Portal")
            return
        
        print("Starting audio stream...")
        self.running = True
        
        # Start streaming thread
        self.stream_thread = threading.Thread(target=self.streaming_thread)
        self.stream_thread.start()
        
        # Start audio capture
        if AUDIO_BACKEND == 'sounddevice':
            self.audio_stream.start()
        else:
            self.audio_stream.start_stream()
        
        print("Audio streaming active. Press Ctrl+C to stop.")
        
        # Monitor loop
        last_stats_time = time.time()
        while self.running:
            try:
                time.sleep(1)
                
                # Print statistics every 5 seconds
                if time.time() - last_stats_time > 5:
                    self.print_stats()
                    last_stats_time = time.time()
                
                # Check for Matrix Portal status messages
                if self.serial.in_waiting:
                    msg = self.serial.readline().decode().strip()
                    if msg.startswith('STATUS:'):
                        parts = msg.split(':')[1].split(',')
                        buffer_count = int(parts[0])
                        buffer_level = int(parts[1])
                        print(f"Matrix Portal buffer: {buffer_level}% ({buffer_count} samples)")
                
            except KeyboardInterrupt:
                break
    
    def stop(self):
        """Stop audio streaming"""
        print("\nStopping audio stream...")
        self.running = False
        
        # Stop audio capture
        if self.audio_stream:
            if AUDIO_BACKEND == 'sounddevice':
                self.audio_stream.stop()
                self.audio_stream.close()
            else:
                self.audio_stream.stop_stream()
                self.audio_stream.close()
                self.pa.terminate()
        
        # Wait for streaming thread
        if hasattr(self, 'stream_thread'):
            self.stream_thread.join(timeout=2)
        
        # Close serial
        if self.serial:
            self.serial.close()
        
        self.print_stats()
        print("Stopped")
    
    def print_stats(self):
        """Print streaming statistics"""
        runtime = time.time() - self.stats['start_time']
        data_rate = self.stats['bytes_sent'] / runtime / 1024
        packet_rate = self.stats['packets_sent'] / runtime
        
        print(f"\nStatistics:")
        print(f"  Runtime: {runtime:.1f}s")
        print(f"  Packets sent: {self.stats['packets_sent']}")
        print(f"  Data rate: {data_rate:.1f} KB/s")
        print(f"  Packet rate: {packet_rate:.1f} pkt/s")
        print(f"  Errors: {self.stats['errors']}")
        print(f"  Queue size: {self.audio_queue.qsize()}")

def main():
    """Main entry point"""
    print("Matrix Portal M4 Audio Streamer")
    print("================================")
    
    # Parse command line arguments
    port = None
    if len(sys.argv) > 1:
        port = sys.argv[1]
        print(f"Using port: {port}")
    
    # Create streamer
    streamer = MatrixPortalAudioStreamer(port)
    
    # Connect to Matrix Portal
    if not streamer.connect():
        sys.exit(1)
    
    # Initialize audio
    if not streamer.init_audio():
        sys.exit(1)
    
    # Start streaming
    try:
        streamer.start()
    except KeyboardInterrupt:
        pass
    finally:
        streamer.stop()

if __name__ == '__main__':
    main()