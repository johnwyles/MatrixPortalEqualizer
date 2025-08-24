# Matrix Portal M4 Ultra-Fast Audio Equalizer

Real-time audio spectrum analyzer with <50ms latency for Adafruit Matrix Portal M4.

## Features

- Ultra-low latency (<50ms) audio visualization
- 16 frequency bands with logarithmic scaling
- Pre-computed FFT on PC side for minimal Matrix Portal processing
- 2Mbps serial communication
- 60 FPS display refresh rate
- PipeWire/PulseAudio system audio capture

## Hardware Requirements

- Adafruit Matrix Portal M4
- RGB LED Matrix (32x32 or 64x32)
- USB cable for data connection

## Software Requirements

- Python 3.8+
- Arduino CLI
- sounddevice or pyaudio
- numpy
- pyserial

## Installation

1. Install Python dependencies:
```bash
pip install sounddevice numpy pyserial
```

2. Install Arduino CLI and Adafruit SAMD board support:
```bash
./bin/arduino-cli core install adafruit:samd
```

3. Upload firmware to Matrix Portal:
```bash
cd UltraFastEqualizer
../bin/arduino-cli compile --fqbn adafruit:samd:adafruit_matrixportal_m4
../bin/arduino-cli upload -p /dev/ttyACM0 --fqbn adafruit:samd:adafruit_matrixportal_m4
```

4. Run the audio streamer:
```bash
python scripts/ultra_fast_audio_streamer.py /dev/ttyACM0
```

## Architecture

The system uses a two-component architecture:

1. **PC Side**: Captures system audio, computes FFT, sends frequency band data
2. **Matrix Portal**: Receives pre-computed bands, displays visualization

This approach minimizes latency by offloading FFT computation to the PC.

## Performance

- Latency: <50ms end-to-end
- Packet rate: 85+ packets/second
- Display refresh: 60 FPS
- Serial bandwidth: 2Mbps

## License

MIT
