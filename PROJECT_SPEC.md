# Matrix Portal M4 USB Audio Spectrum Analyzer - Complete Specification

## Project Overview
Create a USB device that appears as headphones to computers, capturing audio and displaying stunning visualizations on an RGB LED matrix with complex fractal-like effects inspired by MilkDrop.

## Hardware Specifications

### Main Board
- **Board**: Adafruit Matrix Portal M4
- **Processor**: ATSAMD51J19 Cortex-M4
  - 120 MHz clock speed
  - Hardware DSP/floating point support
  - 512KB Flash
  - 192KB SRAM
- **Connectivity**: USB-C for data and power
- **Coprocessor**: ESP32 for WiFi (not used in this project)

### Display
- **LED Matrix**: HUB75 RGB LED Matrix
  - Supported sizes: 32x32, 64x32, 32x64
  - Per-pixel RGB control
  - PWM brightness control
- **Orientation Detection**: Automatic
  - Landscape (64x32): 32 frequency bands, shorter bars
  - Portrait (32x64): 16 frequency bands, taller bars

### User Interface
- **UP Button** (Pin 2): Cycle through visualization modes
- **DOWN Button** (Pin 3): Adjust bar fall speed (6 modes)
- **RESET Button**: Built-in, hold during power-on for factory reset
- **NeoPixel** (Pin 4): Single RGB LED for additional feedback

## USB Audio Requirements

### USB Device Configuration
- **Device Class**: USB Audio Class 1.0 (UAC1)
- **Device Name**: "Matrix Portal Visualizer"
- **Vendor ID**: 0x239A (Adafruit)
- **Product ID**: 0x8100 (Custom)
- **Type**: Audio Sink (Headphones)

### Audio Specifications
- **Sample Rate**: 44,100 Hz
- **Bit Depth**: 16-bit
- **Channels**: 2 (Stereo)
- **Transfer Type**: Isochronous
- **Buffer Strategy**: Double buffering with ring buffer

## Audio Processing Pipeline

### FFT Processing
- **FFT Size**: 512 points
- **Window Function**: Hamming
- **Frequency Range**: 20 Hz - 20 kHz
- **Frequency Scale**: Logarithmic
- **Update Rate**: ~86 Hz (512 samples @ 44.1kHz)

### Beat Detection
- **Bass Band**: 20-250 Hz
- **Mid Band**: 250-4000 Hz
- **Treble Band**: 4000-20000 Hz
- **Detection Method**: Energy threshold with adaptive baseline

### Audio Features
- **Auto-Gain Control**: Automatic level adjustment
- **Peak Detection**: With configurable hold time
- **Level Normalization**: Prevent clipping

## Visualization Modes

### 1. Spectrum Bars
- **Description**: Classic frequency spectrum analyzer
- **Features**:
  - Orientation-aware (32 bands landscape, 16 portrait)
  - 6 gravity fall speeds (instant to elastic)
  - Peak dots with hold time
  - Rainbow or gradient coloring
- **Physics Modes**:
  1. FALL_INSTANT - No delay
  2. FALL_FAST - 50ms fall time
  3. FALL_MEDIUM - 100ms fall time
  4. FALL_SLOW - 200ms fall time
  5. FALL_GRAVITY - Realistic physics simulation
  6. FALL_ELASTIC - Bounce effect

### 2. Waveform
- **Description**: Real-time oscilloscope display
- **Features**:
  - Landscape: Full-width waveform
  - Portrait: Stacked L/R channels
  - Auto-scaling amplitude
  - Trigger level detection

### 3. VU Meter
- **Description**: Classic stereo level meters
- **Features**:
  - Landscape: Side-by-side L/R meters
  - Portrait: Stacked L/R meters
  - Peak indicators
  - Clipping warning (red)

### 4. Waterfall
- **Description**: Scrolling frequency spectrogram
- **Features**:
  - Landscape: Horizontal scroll
  - Portrait: Vertical scroll
  - Heat map coloring
  - History depth adjustment

### 5. Plasma Vortex
- **Description**: Audio-reactive plasma effect with vortex center
- **Algorithm**:
  ```
  v1 = sin(x * 0.1 + phase1 + audioEnergy[bass])
  v2 = sin((x * sin(phase2) + y * cos(phase3)) * 0.05)
  v3 = sin(sqrt((x - vortexCenter.x)² + (y - vortexCenter.y)²) * 0.1)
  plasma = (v1 + v2 + v3) / 3
  ```
- **Features**:
  - Multi-layer sine wave interference
  - Vortex center follows dominant frequency
  - Per-pixel brightness creates depth illusion
  - Audio modulates phase evolution

### 6. Lorenz Attractor
- **Description**: 3D strange attractor projected to 2D
- **Algorithm**: Lorenz differential equations
  ```
  dx/dt = σ(y - x)
  dy/dt = x(ρ - z) - y
  dz/dt = xy - βz
  ```
- **Features**:
  - 16 particles with motion trails
  - Audio modulates σ, ρ parameters
  - 3D rotation based on audio
  - Z-depth brightness mapping
  - Velocity-based coloring

### 7. Reaction-Diffusion
- **Description**: Gray-Scott reaction-diffusion system
- **Algorithm**:
  ```
  ∂A/∂t = D_A∇²A - AB² + f(1-A)
  ∂B/∂t = D_B∇²B + AB² - (k+f)B
  ```
- **Features**:
  - Audio modulates feed/kill rates
  - Beat injection creates disturbances
  - Chemical concentration as brightness
  - Organic pattern evolution

### 8. Julia Set Explorer
- **Description**: Real-time fractal exploration
- **Algorithm**: Julia set iteration z(n+1) = z(n)² + c
- **Features**:
  - Audio modulates complex constant c
  - Auto-zoom with treble level
  - Smooth coloring algorithm
  - Edge detection for enhanced brightness
  - Fractal panning animation

### 9. Particle Flow Field
- **Description**: Perlin noise flow field with particles
- **Algorithm**:
  - 3D Perlin noise for flow vectors
  - Particle physics simulation
- **Features**:
  - 128 particles with motion blur
  - Audio modulates flow strength
  - Speed-based brightness
  - Anti-aliased sub-pixel rendering
  - Velocity-limited physics

### 10. Matrix Rain
- **Description**: Digital rain effect (inspired by The Matrix)
- **Features**:
  - Beat-reactive drop speed
  - Character brightness decay
  - Audio modulates spawn rate
  - Green phosphor color scheme
  - Random character generation

## Per-Pixel Brightness Techniques

### Depth Simulation
- Use brightness to represent Z-axis in 3D projections
- Closer objects brighter, distant objects dimmer
- Creates illusion of depth on 2D display

### Anti-Aliasing
- Distribute pixel intensity across neighbors
- Sub-pixel rendering for smooth motion
- Reduces jagged edges on diagonals

### Motion Blur
- Trail effects with graduated brightness
- Previous frame blending
- Speed-dependent trail length

### Edge Enhancement
- Gradient detection between pixels
- Highlight fractal boundaries
- Glow effects on high-contrast edges

### Energy Mapping
- Brightness represents audio energy
- Multi-band frequency response
- Pulsing and breathing effects

## NeoPixel Audio Response

### Modes
1. **Level Meter**: Brightness follows volume
2. **Frequency Color**: Hue matches dominant frequency
3. **Beat Flash**: Strobe on beat detection
4. **Mode Indicator**: Color shows current visualization
5. **Peak Warning**: Red when clipping
6. **Spectrum Rotate**: Cycle through frequency colors
7. **Tri-Band**: RGB for bass/mid/treble

### Implementation
- Smooth color transitions
- Configurable brightness
- Synchronized with main display

## Button Controls

### UP Button (Pin 2)
- **Short Press**: Next visualization mode
- **Long Press** (>1s): Mode selection menu
- **Double Press**: Toggle favorite modes

### DOWN Button (Pin 3)
- **Short Press**: Cycle fall speed (6 modes)
- **Long Press** (>1s): Toggle auto-gain
- **Double Press**: Reset to defaults

### Combined Controls
- **UP + DOWN**: Cycle NeoPixel mode
- **RESET (hold on boot)**: Factory reset

## Configuration System

### Compile-Time (Config.h)
```cpp
#define MATRIX_WIDTH          32
#define MATRIX_HEIGHT         32
#define SAMPLE_RATE           44100
#define AUDIO_BUFFER_SIZE     512
#define FFT_SIZE              256
#define NUM_VISUALIZATIONS    10
#define BUTTON_DEBOUNCE_MS    50
#define MAX_BRIGHTNESS        255
#define DEFAULT_BRIGHTNESS    128
#define FRAME_RATE           60
```

### Runtime Settings (EEPROM)
- Current visualization mode
- Brightness level
- Fall speed setting
- Auto-gain enabled
- NeoPixel mode
- Frequency scale (linear/log)
- Peak hold time
- Color scheme

### User Configuration (settings.ini)
```ini
[Display]
brightness = 128
default_mode = 0
auto_orientation = true

[Audio]
input_gain = 1.0
auto_gain = true
frequency_scale = log

[Physics]
fall_speed = 2
peak_hold = 0.5
rainbow = false

[System]
debug = false
fps = 60
```

## Performance Requirements

### Display
- **Frame Rate**: 60+ FPS
- **Refresh Method**: DMA-driven when possible
- **Color Depth**: 24-bit RGB
- **Brightness Levels**: 256 per channel

### Audio
- **Latency**: <10ms
- **Buffer Underruns**: None
- **Processing Time**: <5ms per frame

### Memory Budget
- **Audio Buffers**: 16KB
- **Display Buffer**: 8KB
- **FFT Working**: 4KB
- **Settings**: 1KB
- **Stack**: 8KB
- **Heap**: ~150KB available

## Required Libraries

### Core Libraries
- **Adafruit_TinyUSB**: USB device stack
- **Adafruit_Protomatter**: LED matrix driver
- **Adafruit_NeoPixel**: NeoPixel control
- **Adafruit_GFX**: Graphics primitives

### DSP Libraries
- **arm_math.h**: CMSIS-DSP for FFT
- **arm_const_structs.h**: FFT constants

### System Libraries
- **EEPROM.h**: Settings persistence
- **SPI.h**: Communication
- **Wire.h**: I2C communication

## File Structure

```
MatrixPortalEqualizer/
├── MatrixPortalEqualizer.ino    # Main sketch
├── Config.h                     # Compile-time configuration
├── Settings.h/cpp               # Runtime settings management
├── USBAudio.h/cpp              # USB audio implementation
├── USBDescriptors.h            # USB descriptors
├── AudioBuffer.h/cpp           # Audio buffering
├── AudioProcessor.h/cpp        # DSP processing
├── FFTProcessor.h/cpp          # FFT implementation
├── BeatDetector.h/cpp          # Beat detection
├── Display.h/cpp               # LED matrix control
├── ButtonHandler.h/cpp         # Button input
├── NeoPixel.h/cpp             # NeoPixel control
├── Physics.h/cpp              # Bar physics system
├── Visualizations.h/cpp       # Base visualization class
├── SpectrumBars.h/cpp         # Spectrum analyzer
├── Waveform.h/cpp             # Oscilloscope
├── VUMeter.h/cpp              # Level meters
├── Waterfall.h/cpp            # Spectrogram
├── PlasmaVortex.h/cpp         # Plasma effect
├── LorenzAttractor.h/cpp      # Lorenz attractor
├── ReactionDiffusion.h/cpp    # Reaction-diffusion
├── JuliaSet.h/cpp             # Julia fractals
├── ParticleFlow.h/cpp         # Flow field
├── MatrixRain.h/cpp           # Matrix effect
├── settings.ini               # User settings
├── .gitignore                 # Git ignore file
├── README.md                  # Documentation
└── LICENSE                    # MIT License
```

## Development Standards

### Code Style
- **Naming Conventions**:
  - Classes: PascalCase (`AudioProcessor`)
  - Functions: camelCase (`processAudio()`)
  - Constants: UPPER_SNAKE_CASE (`MAX_BRIGHTNESS`)
  - Private members: underscore prefix (`_audioBuffer`)

### Documentation
- Doxygen-style comments for public APIs
- Inline comments for complex algorithms
- README with setup instructions
- Examples for each visualization mode

### Error Handling
- Graceful degradation
- Serial debug output with levels
- LED error indicators
- Watchdog timer for recovery

### Testing
- Power-on self test
- Audio loopback mode
- Test patterns for each visualization
- Performance profiling output

## Arduino IDE Configuration

### Board Settings
- **Board**: "Adafruit Matrix Portal M4 (SAMD51)"
- **USB Stack**: "TinyUSB"
- **Optimize**: "Faster (-O2)"
- **Debug**: "Off"
- **Port**: (Select USB port when connected)

### Library Installation
Install via Arduino Library Manager:
1. Adafruit Protomatter
2. Adafruit NeoPixel
3. Adafruit GFX Library
4. Adafruit TinyUSB Library

### Additional Setup
- Install SAMD board support package
- Configure TinyUSB for USB Audio Class
- Enable CMSIS-DSP library

## Success Criteria

- ✅ Device enumerates as USB headphones on Windows/Mac/Linux
- ✅ Audio streams without drops or glitches
- ✅ All 10 visualization modes working
- ✅ Smooth 60 FPS display
- ✅ Responsive button controls with debouncing
- ✅ Settings persist across power cycles
- ✅ Auto-orientation detection works
- ✅ NeoPixel audio response synchronized
- ✅ Per-pixel brightness effects visible
- ✅ Professional code structure and documentation