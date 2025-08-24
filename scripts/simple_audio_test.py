#!/usr/bin/env python3
"""
Simple audio test for Matrix Portal M4
Sends test audio data over serial
"""

import serial
import time
import struct
import math

# Configuration
PORT = '/dev/ttyACM1'
BAUDRATE = 2000000
SAMPLE_RATE = 44100

def main():
    print("Matrix Portal Audio Test")
    print("========================")
    
    # Connect to Matrix Portal
    print(f"Connecting to {PORT}...")
    ser = serial.Serial(PORT, BAUDRATE, timeout=1)
    time.sleep(2)  # Wait for connection
    
    print("Connected! Sending test audio...")
    
    # Audio generation variables
    phase = 0
    samples_sent = 0
    start_time = time.time()
    
    try:
        while True:
            # Generate a chunk of audio (512 samples)
            chunk = []
            for i in range(256):  # 256 stereo samples
                # Generate multiple frequencies for interesting visualization
                t = (phase + i) / SAMPLE_RATE
                
                # Mix different frequencies
                sample = 0
                sample += math.sin(2 * math.pi * 440 * t) * 0.3    # A4
                sample += math.sin(2 * math.pi * 880 * t) * 0.2    # A5
                sample += math.sin(2 * math.pi * 220 * t) * 0.2    # A3
                sample += math.sin(2 * math.pi * 55 * t) * 0.3     # Bass
                
                # Add some modulation
                sample *= (0.8 + 0.2 * math.sin(2 * math.pi * 2 * t))
                
                # Convert to 16-bit integer
                sample_int = int(sample * 8000)
                sample_int = max(-32768, min(32767, sample_int))
                
                # Add stereo samples (left and right)
                chunk.append(sample_int)  # Left
                chunk.append(int(sample_int * 0.9))  # Right slightly different
            
            # Create packet with header and footer
            packet = b'\xAA\x55'  # Header
            for sample in chunk:
                packet += struct.pack('<h', sample)  # Little-endian 16-bit
            packet += b'\x55\xAA'  # Footer
            
            # Send packet
            ser.write(packet)
            
            # Update counters
            phase = (phase + 256) % SAMPLE_RATE
            samples_sent += 256
            
            # Print statistics every second
            elapsed = time.time() - start_time
            if int(elapsed) > int(elapsed - 0.044):  # ~44ms per chunk
                rate = samples_sent / elapsed
                print(f"Sent {samples_sent} samples, rate: {rate:.0f} Hz")
            
            # Sleep to maintain sample rate (256 samples at 44100Hz = ~5.8ms)
            time.sleep(0.0058)
            
    except KeyboardInterrupt:
        print("\nStopping...")
    finally:
        ser.close()
        print("Disconnected")

if __name__ == '__main__':
    main()