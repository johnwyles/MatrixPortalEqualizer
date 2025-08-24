#!/usr/bin/env python3
"""
Test connection to Matrix Portal M4
"""

import serial
import serial.tools.list_ports
import time
import sys

def find_matrix_portal():
    """Find Matrix Portal serial port"""
    ports = serial.tools.list_ports.comports()
    for port in ports:
        print(f"Found port: {port.device} - {port.description}")
        if port.vid == 0x239A or 'Matrix Portal' in (port.description or ''):
            return port.device
        if 'ACM' in port.device:
            return port.device
    return None

def test_connection(port):
    """Test serial connection"""
    try:
        print(f"\nConnecting to {port}...")
        ser = serial.Serial(port, 2000000, timeout=1)
        time.sleep(2)
        
        # Send newline to trigger response
        ser.write(b'\n')
        time.sleep(0.1)
        
        # Read response
        if ser.in_waiting:
            response = ser.readline().decode().strip()
            print(f"Response: {response}")
            
            if 'MATRIX_PORTAL' in response or 'CONNECTED' in response:
                print("✓ Matrix Portal detected and ready for audio streaming!")
                return True
        
        # Try reading any data
        print("Waiting for data...")
        start = time.time()
        while time.time() - start < 3:
            if ser.in_waiting:
                data = ser.readline().decode().strip()
                print(f"Received: {data}")
            time.sleep(0.1)
        
        ser.close()
        return True
        
    except Exception as e:
        print(f"Error: {e}")
        return False

def main():
    port = find_matrix_portal()
    if not port:
        print("Matrix Portal not found!")
        sys.exit(1)
    
    print(f"Testing Matrix Portal on {port}")
    if test_connection(port):
        print("\nConnection test successful!")
        print("You can now run: python3 scripts/audio_streamer.py")
    else:
        print("\nConnection test failed")

if __name__ == '__main__':
    main()