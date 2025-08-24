#!/usr/bin/env python3
"""
CDC Audio Bridge for Matrix Portal M4
This script captures system audio and sends it to the Matrix Portal via CDC serial
"""

import serial
import pyaudio
import numpy as np
import argparse
import time
import sys
from typing import Optional

class CDCAudioBridge:
    def __init__(self, port: str, baudrate: int = 115200):
        """Initialize the CDC Audio Bridge
        
        Args:
            port: Serial port (e.g., /dev/ttyACM0 or COM3)
            baudrate: Serial baudrate (default 115200)
        """
        self.port = port
        self.baudrate = baudrate
        self.serial: Optional[serial.Serial] = None
        self.audio: Optional[pyaudio.PyAudio] = None
        self.stream = None
        
        # Audio parameters matching Matrix Portal expectations
        self.sample_rate = 44100
        self.channels = 2
        self.chunk_size = 512  # Samples per chunk
        
    def connect_serial(self) -> bool:
        """Connect to the Matrix Portal via serial"""
        try:
            self.serial = serial.Serial(
                port=self.port,
                baudrate=self.baudrate,
                timeout=0.1
            )
            print(f"Connected to {self.port} at {self.baudrate} baud")
            return True
        except serial.SerialException as e:
            print(f"Failed to connect to serial port: {e}")
            return False
    
    def setup_audio(self) -> bool:
        """Setup audio capture from system"""
        try:
            self.audio = pyaudio.PyAudio()
            
            # Find the default input device (loopback or microphone)
            default_input = self.audio.get_default_input_device_info()
            print(f"Using audio input: {default_input['name']}")
            
            # Open audio stream
            self.stream = self.audio.open(
                format=pyaudio.paInt16,
                channels=self.channels,
                rate=self.sample_rate,
                input=True,
                frames_per_buffer=self.chunk_size,
                stream_callback=self.audio_callback
            )
            
            print(f"Audio stream opened: {self.sample_rate}Hz, {self.channels} channels")
            return True
            
        except Exception as e:
            print(f"Failed to setup audio: {e}")
            return False
    
    def audio_callback(self, in_data, frame_count, time_info, status):
        """Callback for audio stream - sends data to Matrix Portal"""
        if status:
            print(f"Audio stream status: {status}")
        
        if self.serial and self.serial.is_open:
            try:
                # Send raw audio data directly
                # Data is already in int16 format from PyAudio
                self.serial.write(in_data)
            except serial.SerialException:
                print("Serial write error")
        
        return (in_data, pyaudio.paContinue)
    
    def run(self):
        """Main loop - monitors connection and handles graceful shutdown"""
        if not self.connect_serial():
            return
        
        if not self.setup_audio():
            return
        
        print("CDC Audio Bridge running. Press Ctrl+C to stop.")
        print("Audio data is being sent to Matrix Portal...")
        
        try:
            self.stream.start_stream()
            
            # Monitor loop
            while self.stream.is_active():
                time.sleep(0.1)
                
                # Check if serial is still connected
                if not self.serial.is_open:
                    print("Serial connection lost")
                    break
                    
        except KeyboardInterrupt:
            print("\nShutting down...")
        finally:
            self.cleanup()
    
    def cleanup(self):
        """Clean up resources"""
        if self.stream:
            self.stream.stop_stream()
            self.stream.close()
        
        if self.audio:
            self.audio.terminate()
        
        if self.serial and self.serial.is_open:
            self.serial.close()
        
        print("CDC Audio Bridge stopped")

def list_audio_devices():
    """List available audio devices"""
    p = pyaudio.PyAudio()
    print("\nAvailable audio devices:")
    for i in range(p.get_device_count()):
        info = p.get_device_info_by_index(i)
        print(f"  {i}: {info['name']} - {info['maxInputChannels']} input channels")
    p.terminate()

def main():
    parser = argparse.ArgumentParser(description='CDC Audio Bridge for Matrix Portal M4')
    parser.add_argument('port', help='Serial port (e.g., /dev/ttyACM0 or COM3)')
    parser.add_argument('-b', '--baudrate', type=int, default=115200,
                       help='Serial baudrate (default: 115200)')
    parser.add_argument('-l', '--list-devices', action='store_true',
                       help='List available audio devices')
    
    args = parser.parse_args()
    
    if args.list_devices:
        list_audio_devices()
        sys.exit(0)
    
    # Create and run bridge
    bridge = CDCAudioBridge(args.port, args.baudrate)
    bridge.run()

if __name__ == '__main__':
    main()