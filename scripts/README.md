# Matrix Portal Audio Scripts

This directory contains host-side scripts for testing and using the Matrix Portal M4 as an audio visualizer.

## Scripts

### test_cdc_audio.py
Simple test script that sends audio test patterns via CDC serial. No external audio libraries required.

**Usage:**
```bash
# Send test tones
python3 test_cdc_audio.py /dev/ttyACM0

# Send frequency sweep
python3 test_cdc_audio.py /dev/ttyACM0 --sweep
```

### cdc_audio_bridge.py
Full audio bridge that captures system audio and streams it to the Matrix Portal.

**Requirements:**
```bash
pip install -r requirements.txt
```

**Usage:**
```bash
# List available audio devices
python3 cdc_audio_bridge.py --list-devices

# Stream audio to Matrix Portal
python3 cdc_audio_bridge.py /dev/ttyACM0
```

## How It Works

Since the Matrix Portal M4's SAMD51 has limited USB Audio Class support with TinyUSB, these scripts use CDC serial as a transport mechanism for PCM audio data:

1. **Host Side**: Captures audio (from system or test generator)
2. **Transport**: Sends raw PCM samples (16-bit stereo, 44.1kHz) via CDC serial
3. **Device Side**: Matrix Portal receives data and processes for visualization

## Audio Format

- Sample Rate: 44,100 Hz
- Channels: 2 (stereo)
- Bit Depth: 16-bit signed integer
- Byte Order: Little-endian
- Data Rate: ~176.4 KB/s

## Troubleshooting

### Linux
- May need to add user to `dialout` group: `sudo usermod -a -G dialout $USER`
- For system audio capture, install PulseAudio loopback: `pactl load-module module-loopback`

### Windows
- Install VB-Audio Virtual Cable for system audio capture
- Use Device Manager to find correct COM port

### macOS
- Install BlackHole or Soundflower for system audio capture
- Matrix Portal usually appears as `/dev/tty.usbmodem*`

## Performance Notes

- CDC serial at 115200 baud is too slow for real-time audio
- Consider increasing baudrate to 921600 or higher if supported
- Alternatively, implement compression or downsampling