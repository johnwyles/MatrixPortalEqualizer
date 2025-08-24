#!/usr/bin/env python3
"""
Real System Audio Streamer for Matrix Portal M4
Captures actual desktop audio and streams it to the device
"""

import serial
import serial.tools.list_ports
import sounddevice as sd
import numpy as np
import time
import struct
import sys
import threading
from queue import Queue, Empty

# Configuration
PORT = '/dev/ttyACM0'
BAUDRATE = 2000000
SAMPLE_RATE = 44100
CHANNELS = 2
CHUNK_SIZE = 512  # Samples per chunk
DTYPE = np.int16

class AudioStreamer:
    def __init__(self):
        self.running = False
        self.serial_conn = None
        self.audio_queue = Queue(maxsize=10)
        self.stats = {
            'samples_sent': 0,
            'packets_sent': 0,
            'start_time': 0,
            'bytes_sent': 0
        }
        
    def find_matrix_portal(self):
        """Find Matrix Portal serial port"""
        ports = serial.tools.list_ports.comports()
        for port in ports:
            if 'ACM' in port.device:
                return port.device
        return PORT
        
    def find_audio_device(self):
        """Find desktop audio monitor device by exact PulseAudio name"""
        import subprocess
        
        # Get the exact monitor device name from PulseAudio
        try:
            result = subprocess.run(['pactl', 'list', 'sources', 'short'], 
                                  capture_output=True, text=True)
            if result.returncode == 0:
                for line in result.stdout.split('\n'):
                    if '.monitor' in line and 'analog-stereo.monitor' in line:
                        monitor_name = line.split()[1]
                        print(f"Found desktop audio monitor: {monitor_name}")
                        # Return the exact PulseAudio device name instead of sounddevice index
                        return monitor_name
        except Exception as e:
            print(f"Could not detect PulseAudio monitor: {e}")
        
        # Fallback to device index approach
        devices = sd.query_devices()
        for i, device in enumerate(devices):
            name = device['name'].lower()
            if ('monitor' in name or 'loopback' in name) and device['max_input_channels'] > 0:
                print(f"Using fallback monitor device: {device['name']} (index {i})")
                return i
                
        # Last resort
        print("WARNING: No monitor device found, using default (likely microphone)")
        return sd.default.device[0] if sd.default.device[0] is not None else 0
        
    def setup_audio_loopback(self):
        """Configure PulseAudio for desktop audio capture"""
        try:
            import subprocess
            
            # Check if we have a desktop audio monitor available
            result = subprocess.run(['pactl', 'list', 'sources', 'short'], 
                                  capture_output=True, text=True)
            if result.returncode == 0:
                has_monitor = False
                for line in result.stdout.split('\n'):
                    if '.monitor' in line and 'analog-stereo.monitor' in line:
                        has_monitor = True
                        monitor_name = line.split()[1]
                        print(f"Desktop audio monitor available: {monitor_name}")
                        break
                
                if has_monitor:
                    print("Desktop audio monitor ready for capture")
                else:
                    print("Warning: No desktop audio monitor found")
                    # Try to create a null sink for testing
                    try:
                        subprocess.run(['pactl', 'load-module', 'module-null-sink', 
                                      'sink_name=virtual_output', 'sink_properties=device.description=VirtualOutput'], 
                                     capture_output=True, timeout=5)
                        print("Created virtual audio sink for testing")
                    except:
                        pass
            else:
                print("Could not query PulseAudio sources")
                        
        except Exception as e:
            print(f"Audio setup error: {e}")
            
    def audio_callback(self, indata, frames, time, status):
        """Audio input callback"""
        if status:
            print(f"Audio callback status: {status}")
            
        # Convert float32 to int16
        audio_data = (indata * 32767).astype(np.int16)
        
        # Put in queue for serial transmission
        try:
            self.audio_queue.put_nowait(audio_data.copy())
        except:
            pass  # Drop samples if queue is full
            
    def create_packet(self, audio_data):
        """Create raw audio data packet"""
        packet = b''
        
        # Add stereo samples (no headers/footers)
        for sample in audio_data:
            packet += struct.pack('<h', sample[0])  # Left
            packet += struct.pack('<h', sample[1])  # Right
            
        return packet
        
    def serial_sender_thread(self):
        """Thread for sending audio data over serial"""
        while self.running:
            try:
                # Get audio data with timeout
                audio_data = self.audio_queue.get(timeout=0.1)
                
                # Create and send packet
                packet = self.create_packet(audio_data)
                self.serial_conn.write(packet)
                
                # Update statistics
                self.stats['samples_sent'] += len(audio_data)
                self.stats['packets_sent'] += 1
                self.stats['bytes_sent'] += len(packet)
                
            except Empty:
                continue
            except Exception as e:
                print(f"Serial send error: {e}")
                break
                
    def print_stats(self):
        """Print streaming statistics"""
        elapsed = time.time() - self.stats['start_time']
        if elapsed > 0:
            sample_rate = self.stats['samples_sent'] / elapsed
            packet_rate = self.stats['packets_sent'] / elapsed
            bandwidth = self.stats['bytes_sent'] * 8 / elapsed / 1000  # kbps
            
            print(f"\rStreaming: {sample_rate:.0f} samples/sec, "
                  f"{packet_rate:.1f} packets/sec, {bandwidth:.0f} kbps, "
                  f"Queue: {self.audio_queue.qsize()}", end='', flush=True)
            
    def run(self):
        """Main streaming loop"""
        print("Matrix Portal Real Audio Streamer")
        print("=" * 40)
        
        # Set up audio loopback
        self.setup_audio_loopback()
        
        # Find devices
        port = self.find_matrix_portal()
        audio_device = self.find_audio_device()
        
        print(f"\nConnecting to Matrix Portal on {port}...")
        try:
            self.serial_conn = serial.Serial(port, BAUDRATE, timeout=1)
            time.sleep(2)  # Wait for connection
            print("Serial connection established!")
        except Exception as e:
            print(f"Serial connection failed: {e}")
            return
            
        # Start serial sender thread
        self.running = True
        serial_thread = threading.Thread(target=self.serial_sender_thread)
        serial_thread.daemon = True
        serial_thread.start()
        
        # Start audio streaming
        self.stats['start_time'] = time.time()
        print(f"\nStarting audio capture from device {audio_device}...")
        print("Press Ctrl+C to stop\n")
        
        try:
            # Handle both device names (strings) and indices (integers)
            device_param = audio_device
            if isinstance(audio_device, str):
                # It's a PulseAudio device name - use it directly
                print(f"Using PulseAudio device: {audio_device}")
                import os
                os.environ['PULSE_SOURCE'] = audio_device
                # Let sounddevice auto-detect the device
                device_param = None
            else:
                # It's a device index
                print(f"Using device index: {audio_device}")
            
            with sd.InputStream(
                device=device_param,
                channels=CHANNELS,
                samplerate=SAMPLE_RATE,
                blocksize=CHUNK_SIZE,
                dtype=DTYPE,
                callback=self.audio_callback
            ):
                # Print stats periodically
                while self.running:
                    self.print_stats()
                    time.sleep(0.5)
                    
        except KeyboardInterrupt:
            print("\n\nStopping audio streaming...")
        except Exception as e:
            print(f"\nAudio streaming error: {e}")
        finally:
            self.running = False
            if self.serial_conn:
                self.serial_conn.close()
            print("\nDisconnected")

if __name__ == '__main__':
    streamer = AudioStreamer()
    streamer.run()