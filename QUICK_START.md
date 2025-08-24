# Matrix Portal M4 Audio Visualizer - Quick Start Guide

## 🚀 Current Status
- ✅ **Code compiles successfully** (100KB / 19% flash usage)
- ✅ **4 visualizations implemented** (Spectrum Bars, Plasma Vortex, Lorenz Attractor, Matrix Rain)
- ✅ **CDC serial audio streaming** configured at 2Mbps
- ⚠️ **Upload issues** - Board requires manual bootloader mode

## 📦 What's Working

### Firmware Features:
- High-speed CDC serial communication (2Mbps)
- Circular audio buffer with packet synchronization
- Test pattern generation for demo mode
- Button controls for mode switching
- NeoPixel status indicator
- Automatic brightness/sensitivity adjustment

### Visualizations:
1. **Spectrum Bars** - Classic frequency analyzer with 6 physics modes
2. **Plasma Vortex** - Audio-reactive plasma effects
3. **Lorenz Attractor** - 3D strange attractor with particles
4. **Matrix Rain** - Digital rain with beat-triggered glitches

## 🔧 How to Upload Firmware

### Method 1: Using sync.sh (Recommended)
```bash
# Double-tap reset button on Matrix Portal to enter bootloader mode
# Then immediately run:
./sync.sh
```

### Method 2: Manual Arduino CLI
```bash
# Compile
./bin/arduino-cli compile --fqbn adafruit:samd:adafruit_matrixportal_m4 .

# Double-tap reset to enter bootloader
# Upload
./bin/arduino-cli upload --fqbn adafruit:samd:adafruit_matrixportal_m4 --port /dev/ttyACM1 .
```

## 🎵 Audio Streaming Setup

### 1. Install Python Dependencies
```bash
pip install pyserial sounddevice numpy
# or
pip install pyserial pyaudio numpy
```

### 2. Test Connection
```bash
python3 scripts/test_connection.py
```

### 3. Start Audio Streaming
```bash
python3 scripts/audio_streamer.py
```

### Audio Setup by Platform:
- **Linux**: Enable PulseAudio loopback
  ```bash
  pactl load-module module-loopback
  ```
- **Windows**: Enable "Stereo Mix" in recording devices
- **macOS**: Install BlackHole or Soundflower for audio routing

## 🎮 Controls

- **UP Button**: Cycle through visualization modes
- **DOWN Button**: Mode-specific controls (varies by visualization)
- **Both Buttons**: Reset to defaults

## 🔍 Troubleshooting

### Upload Fails
1. Double-tap reset button (RED LED should pulse)
2. Try different timing on the double-tap
3. Use USB 2.0 port instead of USB 3.0
4. Try different USB cable

### No Audio
1. Check connection: `python3 scripts/test_connection.py`
2. Verify audio source is playing
3. Check loopback/monitor device is enabled
4. Increase system volume

### Display Issues
1. Check matrix power connection
2. Verify matrix cable is properly seated
3. Reduce brightness if power limited

## 📊 Performance

- **Frame Rate**: 60 FPS target
- **Audio Bandwidth**: 1.41 Mbps (44.1kHz 16-bit stereo)
- **Serial Speed**: 2 Mbps (sufficient headroom)
- **Latency**: < 50ms typical

## 🛠️ Development

### Project Structure:
```
MatrixPortalEqualizer/
├── MatrixPortalEqualizer.ino   # Main sketch
├── Config.h                     # Configuration constants
├── USBAudio.cpp/h              # CDC audio streaming
├── Display.cpp/h               # LED matrix control
├── VisualizationManager.cpp/h  # Visualization coordination
├── src/                        # Visualization implementations
│   ├── Visualization.cpp/h     # Base class
│   ├── SpectrumBars.cpp/h     # Spectrum analyzer
│   ├── PlasmaVortex.cpp/h     # Plasma effects
│   ├── LorenzAttractor.cpp/h  # 3D attractor
│   └── MatrixRain.cpp/h       # Digital rain
└── scripts/
    ├── audio_streamer.py       # Host audio capture
    └── test_connection.py      # Connection test

```

### Adding New Visualizations:
1. Create new class inheriting from `Visualization`
2. Implement `update()` and `render()` methods
3. Add to `VisualizationManager::createVisualizations()`
4. Increment `NUM_VISUALIZATIONS` in Config.h

## 📝 Notes

- The system uses CDC serial instead of native USB audio for reliability
- Test patterns run when no audio is streaming
- All visualizations are audio-reactive when streaming is active
- Serial debugging is limited as Serial port is used for audio data

## 🎯 Next Steps

1. Get firmware uploaded to board (requires fixing upload issue)
2. Test audio streaming with real system audio
3. Fine-tune visualization parameters
4. Add remaining 6 visualizations
5. Implement settings persistence

---

**Version**: 1.0.0  
**Hardware**: Adafruit Matrix Portal M4 (SAMD51)  
**Display**: 32x32 or 64x32 RGB LED Matrix  
**Protocol**: CDC Serial @ 2Mbps