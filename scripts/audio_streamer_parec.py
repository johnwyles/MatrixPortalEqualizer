#!/usr/bin/env python3
"""
PulseAudio parec-based Audio Streamer for Matrix Portal M4
Uses parec subprocess to capture desktop audio monitor
"""

import serial
import serial.tools.list_ports
import numpy as np
import time
import struct
import sys
import threading
import subprocess
from queue import Queue, Empty

# Configuration
PORT = '/dev/ttyACM0'
BAUDRATE = 2000000
SAMPLE_RATE = 44100
CHANNELS = 2
CHUNK_SIZE = 64   # Samples per chunk - REDUCE LATENCY
DTYPE = np.int16

class AudioStreamer:
    def __init__(self):
        self.running = False
        self.serial_conn = None
        self.audio_queue = Queue(maxsize=10)
        self.parec_process = None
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
        
    def start_parec_capture(self):
        """Start parec subprocess to capture desktop audio"""
        cmd = [
            'parec',
            '--device=alsa_output.pci-0000_00_1f.3.analog-stereo.monitor',
            '--format=s16le',
            f'--rate={SAMPLE_RATE}',
            f'--channels={CHANNELS}'
        ]
        
        print(f"Starting parec: {' '.join(cmd)}")
        self.parec_process = subprocess.Popen(
            cmd,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            bufsize=0
        )
        return self.parec_process is not None
        
    def audio_reader_thread(self):
        """Thread to read audio from parec and put in queue"""
        if not self.parec_process:
            return
            
        bytes_per_sample = 2  # 16-bit = 2 bytes
        bytes_per_chunk = CHUNK_SIZE * CHANNELS * bytes_per_sample
        
        while self.running and self.parec_process.poll() is None:
            try:
                # Read raw audio data from parec
                raw_data = self.parec_process.stdout.read(bytes_per_chunk)
                if len(raw_data) == bytes_per_chunk:
                    # Convert to numpy array
                    audio_data = np.frombuffer(raw_data, dtype=np.int16)
                    audio_data = audio_data.reshape(-1, CHANNELS)  # Interleaved stereo
                    
                    # Put in queue for serial transmission
                    try:
                        self.audio_queue.put_nowait(audio_data.copy())
                    except:
                        pass  # Drop samples if queue is full
                        
            except Exception as e:
                if self.running:
                    print(f"Audio read error: {e}")
                break
                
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
            
            print(f"\\rStreaming: {sample_rate:.0f} samples/sec, "
                  f"{packet_rate:.1f} packets/sec, {bandwidth:.0f} kbps, "
                  f"Queue: {self.audio_queue.qsize()}", end='', flush=True)
            
    def cleanup(self):
        """Clean up processes"""
        self.running = False
        
        if self.parec_process:
            try:
                self.parec_process.terminate()
                self.parec_process.wait(timeout=2)
            except:
                try:
                    self.parec_process.kill()
                    self.parec_process.wait(timeout=1)
                except:
                    pass
            
        if self.serial_conn:
            self.serial_conn.close()
            
    def run(self):
        """Main streaming loop"""
        print("Matrix Portal PulseAudio Desktop Streamer")
        print("=" * 40)
        
        # Find Matrix Portal
        port = self.find_matrix_portal()
        print(f"\\nConnecting to Matrix Portal on {port}...")
        
        try:
            self.serial_conn = serial.Serial(port, BAUDRATE, timeout=1)
            time.sleep(2)  # Wait for connection
            print("Serial connection established!")
        except Exception as e:
            print(f"Serial connection failed: {e}")
            return
            
        # Start parec audio capture
        if not self.start_parec_capture():
            print("Failed to start desktop audio capture")
            return
            
        # Start threads
        self.running = True
        
        # Audio reader thread
        audio_thread = threading.Thread(target=self.audio_reader_thread)
        audio_thread.daemon = True
        audio_thread.start()
        
        # Serial sender thread  
        serial_thread = threading.Thread(target=self.serial_sender_thread)
        serial_thread.daemon = True
        serial_thread.start()
        
        # Main loop
        self.stats['start_time'] = time.time()
        print("\\nCapturing desktop audio with parec...")
        print("Press Ctrl+C to stop\\n")
        
        try:
            # Print stats periodically
            while self.running:
                self.print_stats()
                time.sleep(0.5)
                
        except KeyboardInterrupt:
            print("\\n\\nStopping audio streaming...")
        except Exception as e:
            print(f"\\nError: {e}")
        finally:
            self.cleanup()
            print("\\nDisconnected")

if __name__ == '__main__':
    streamer = AudioStreamer()
    streamer.run()