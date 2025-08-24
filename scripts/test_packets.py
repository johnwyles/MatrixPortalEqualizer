#!/usr/bin/env python3
"""
Simple test to send mock audio packets to Matrix Portal
"""

import serial
import time
import struct
import sys

def create_test_packet():
    """Create a test audio packet"""
    timestamp = int(time.time() * 1000000) & 0xFFFFFFFF  # Current time in microseconds
    audio_level = 0.5  # 50% audio level
    peak_level = 0.8   # 80% peak level
    
    # Create 16 frequency bands with a simple pattern
    bands = []
    for i in range(16):
        # Create a sine wave pattern across bands
        band_value = abs(0.5 + 0.3 * (i / 15.0 - 0.5))  # 0.2 to 0.8 range
        bands.append(band_value)
    
    # Pack into 76-byte packet format
    packet = struct.pack('<I', timestamp)  # 4 bytes timestamp
    packet += struct.pack('<ff', audio_level, peak_level)  # 8 bytes levels
    for band in bands:  # 64 bytes for 16 bands
        packet += struct.pack('<f', band)
    
    return packet

def main():
    port = sys.argv[1] if len(sys.argv) > 1 else '/dev/ttyACM0'
    
    print(f"Testing Matrix Portal packet reception on {port}")
    print("Sending mock audio packets...")
    
    try:
        # Open serial connection
        ser = serial.Serial(port, 2000000, timeout=1)
        time.sleep(1)  # Wait for connection
        
        packet_count = 0
        start_time = time.time()
        
        while packet_count < 1000:  # Send 1000 test packets
            packet = create_test_packet()
            ser.write(packet)
            
            packet_count += 1
            
            # Print progress every 50 packets
            if packet_count % 50 == 0:
                elapsed = time.time() - start_time
                rate = packet_count / elapsed
                print(f"Sent {packet_count} packets ({rate:.1f} pkt/s)")
            
            # Send at ~40Hz rate (25ms intervals) for realistic streaming
            time.sleep(0.025)
        
        print(f"Test complete! Sent {packet_count} packets")
        
        # Read any response from Matrix Portal
        if ser.in_waiting:
            response = ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
            print(f"Matrix Portal response: {response}")
        
        ser.close()
        
    except Exception as e:
        print(f"Error: {e}")

if __name__ == '__main__':
    main()