#!/usr/bin/env python3
"""
Test script to directly capture desktop audio monitor
"""
import sounddevice as sd
import numpy as np
import time

def test_audio_callback(indata, frames, time, status):
    """Simple callback to check if we get real data"""
    if status:
        print(f"Status: {status}")
    
    # Check if we're getting real audio data
    max_sample = np.max(np.abs(indata))
    rms = np.sqrt(np.mean(indata**2))
    
    print(f"Max: {max_sample:.6f}, RMS: {rms:.6f}")

print("Testing desktop audio monitor capture...")
print("Available devices:")
devices = sd.query_devices()
for i, dev in enumerate(devices):
    if dev['max_input_channels'] > 0:
        print(f"{i}: {dev['name']} - {dev['max_input_channels']} inputs")

# Try with different device approaches
test_devices = [
    5,  # PipeWire generic
    6,  # Default
    'default',  # System default
]

for device in test_devices:
    print(f"\n=== Testing device: {device} ===")
    try:
        with sd.InputStream(
            device=device,
            channels=1,  # Mono for simplicity
            samplerate=44100,
            blocksize=512,
            callback=test_audio_callback
        ):
            print("Listening for 3 seconds... PLAY MUSIC NOW!")
            time.sleep(3)
    except Exception as e:
        print(f"Error with device {device}: {e}")