#!/usr/bin/env python3
"""Reset Matrix Portal into bootloader mode"""
import serial
import time
import sys

port = sys.argv[1] if len(sys.argv) > 1 else '/dev/ttyACM1'

try:
    print(f"Resetting {port} into bootloader mode...")
    # Open at 1200 baud to trigger reset
    ser = serial.Serial(port, 1200)
    ser.close()
    time.sleep(0.5)
    
    # Wait for bootloader
    print("Waiting for bootloader...")
    time.sleep(2)
    
    print("Board should be in bootloader mode now")
except Exception as e:
    print(f"Error: {e}")