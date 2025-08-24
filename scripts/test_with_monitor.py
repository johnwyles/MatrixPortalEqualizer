#!/usr/bin/env python3
"""
Test ultra-fast audio streamer with monitor source
"""

import sounddevice as sd
import numpy as np
import time

def test_monitor_audio():
    """Test if we can capture audio from the monitor source"""
    print("Testing audio capture from system monitor...")
    
    # List devices
    devices = sd.query_devices()
    print("\nAvailable audio devices:")
    for i, dev in enumerate(devices):
        if dev['max_input_channels'] > 0:
            print(f"  [{i}] {dev['name']} ({dev['max_input_channels']} ch)")
    
    # Use monitor source (should be device 59 based on pactl output)
    monitor_device = None
    for i, dev in enumerate(devices):
        name = dev['name'].lower()
        if 'monitor' in name or 'loopback' in name:
            monitor_device = i
            print(f"\nUsing monitor device: [{i}] {dev['name']}")
            break
    
    if monitor_device is None:
        print("No monitor device found! Using default input.")
        monitor_device = sd.default.device[0]
    
    # Record for 3 seconds to test
    print("Recording 3 seconds of system audio...")
    duration = 3
    sample_rate = 22050
    
    try:
        audio_data = sd.rec(int(duration * sample_rate), 
                           samplerate=sample_rate, 
                           channels=1, 
                           device=monitor_device,
                           dtype='int16')
        sd.wait()  # Wait for recording to complete
        
        # Analyze the captured audio
        max_level = np.max(np.abs(audio_data))
        rms_level = np.sqrt(np.mean(audio_data ** 2))
        
        print(f"Audio captured successfully!")
        print(f"  Max level: {max_level/32768.0:.3f} ({max_level})")
        print(f"  RMS level: {rms_level/32768.0:.3f} ({rms_level})")
        
        if max_level > 100:  # Some threshold
            print("✓ Audio signal detected - ready for streaming!")
            return True
        else:
            print("✗ No audio signal detected - play some music/sound")
            return False
            
    except Exception as e:
        print(f"Error capturing audio: {e}")
        return False

if __name__ == '__main__':
    test_monitor_audio()