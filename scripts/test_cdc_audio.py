#!/usr/bin/env python3
"""
Simple CDC Audio Test for Matrix Portal M4
Sends test audio patterns without requiring PyAudio
"""

import serial
import struct
import math
import time
import argparse

def generate_sine_wave(frequency: float, sample_rate: int, duration: float):
    """Generate sine wave samples
    
    Args:
        frequency: Frequency in Hz
        sample_rate: Sample rate in Hz
        duration: Duration in seconds
        
    Returns:
        List of stereo int16 samples
    """
    num_samples = int(sample_rate * duration)
    samples = []
    
    for i in range(num_samples):
        t = i / sample_rate
        value = int(32767 * 0.5 * math.sin(2 * math.pi * frequency * t))
        samples.append(value)  # Left channel
        samples.append(value)  # Right channel
    
    return samples

def send_test_pattern(port: str, baudrate: int = 115200):
    """Send test audio pattern to Matrix Portal
    
    Args:
        port: Serial port path
        baudrate: Serial baudrate
    """
    try:
        ser = serial.Serial(port, baudrate, timeout=1)
        print(f"Connected to {port}")
        
        # Wait for device to be ready
        time.sleep(2)
        
        print("Sending test audio patterns...")
        
        # Test patterns
        patterns = [
            (440, 1.0, "440Hz - A4 note"),
            (880, 1.0, "880Hz - A5 note"),
            (220, 1.0, "220Hz - A3 note"),
            (1000, 0.5, "1kHz test tone"),
            (100, 0.5, "100Hz bass"),
            (5000, 0.5, "5kHz treble"),
        ]
        
        for freq, duration, description in patterns:
            print(f"  Sending: {description}")
            
            # Generate samples
            samples = generate_sine_wave(freq, 44100, duration)
            
            # Pack as bytes (little-endian int16)
            data = struct.pack(f'<{len(samples)}h', *samples)
            
            # Send in chunks to avoid buffer overflow
            chunk_size = 512
            for i in range(0, len(data), chunk_size):
                chunk = data[i:i+chunk_size]
                ser.write(chunk)
                time.sleep(0.01)  # Small delay to prevent overflow
        
        print("Test complete!")
        
        # Keep sending a continuous tone
        print("Sending continuous 440Hz tone. Press Ctrl+C to stop.")
        while True:
            samples = generate_sine_wave(440, 44100, 0.1)
            data = struct.pack(f'<{len(samples)}h', *samples)
            ser.write(data)
            
    except serial.SerialException as e:
        print(f"Serial error: {e}")
    except KeyboardInterrupt:
        print("\nStopped")
    finally:
        if 'ser' in locals() and ser.is_open:
            ser.close()

def sweep_test(port: str, baudrate: int = 115200):
    """Send frequency sweep test
    
    Args:
        port: Serial port path
        baudrate: Serial baudrate
    """
    try:
        ser = serial.Serial(port, baudrate, timeout=1)
        print(f"Connected to {port}")
        
        time.sleep(2)
        
        print("Sending frequency sweep (20Hz to 20kHz)...")
        
        sample_rate = 44100
        duration = 10.0  # 10 second sweep
        num_samples = int(sample_rate * duration)
        
        start_freq = 20
        end_freq = 20000
        
        samples = []
        for i in range(num_samples):
            t = i / sample_rate
            # Exponential frequency sweep
            freq = start_freq * math.exp(t * math.log(end_freq / start_freq) / duration)
            phase = 2 * math.pi * freq * t
            value = int(32767 * 0.5 * math.sin(phase))
            samples.append(value)  # Left
            samples.append(value)  # Right
        
        # Send in chunks
        data = struct.pack(f'<{len(samples)}h', *samples)
        chunk_size = 1024
        
        for i in range(0, len(data), chunk_size):
            chunk = data[i:i+chunk_size]
            ser.write(chunk)
            time.sleep(0.01)
            
            # Print progress
            progress = (i / len(data)) * 100
            freq = start_freq * math.exp((i/len(data)) * duration * math.log(end_freq / start_freq) / duration)
            print(f"  Progress: {progress:.1f}% - Current frequency: {freq:.1f}Hz", end='\r')
        
        print("\nSweep complete!")
        
    except serial.SerialException as e:
        print(f"Serial error: {e}")
    except KeyboardInterrupt:
        print("\nStopped")
    finally:
        if 'ser' in locals() and ser.is_open:
            ser.close()

def main():
    parser = argparse.ArgumentParser(description='Test CDC Audio on Matrix Portal M4')
    parser.add_argument('port', help='Serial port (e.g., /dev/ttyACM0 or COM3)')
    parser.add_argument('-b', '--baudrate', type=int, default=115200,
                       help='Serial baudrate (default: 115200)')
    parser.add_argument('-s', '--sweep', action='store_true',
                       help='Send frequency sweep instead of test tones')
    
    args = parser.parse_args()
    
    if args.sweep:
        sweep_test(args.port, args.baudrate)
    else:
        send_test_pattern(args.port, args.baudrate)

if __name__ == '__main__':
    main()