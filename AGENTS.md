# Matrix Portal M4 USB Audio Spectrum Analyzer - Agent Architecture

## Overview
This document defines the agent-based development approach for the Matrix Portal M4 USB Audio Spectrum Analyzer project. Each agent is responsible for a specific component and has clearly defined interfaces with other agents.

## Agent Definitions

### Agent 1: USB Audio Infrastructure
**Priority**: Phase 1 (Foundation)

**Responsibilities**:
- Implement USB Audio Class 1.0 device enumeration
- Configure TinyUSB stack for SAMD51
- Handle audio streaming from host computer
- Manage audio buffering for downstream processing

**Files to Create**:
```
USBAudio.h
USBAudio.cpp
USBDescriptors.h
AudioBuffer.h
AudioBuffer.cpp
```

**Key Interfaces**:
```cpp
class USBAudio {
public:
    bool begin();
    bool isConnected();
    uint16_t getSampleRate();
    bool getAudioBuffer(int16_t* buffer, size_t samples);
    void setAudioCallback(void (*callback)(int16_t* buffer, size_t samples));
};

class AudioBuffer {
public:
    bool write(int16_t* data, size_t samples);
    bool read(int16_t* data, size_t samples);
    size_t available();
    void clear();
};
```

**Dependencies**:
- Adafruit_TinyUSB library
- Config.h (from Agent 6)

**Success Criteria**:
- Device appears as "Matrix Portal Visualizer" in OS audio devices
- Continuous audio streaming without buffer underruns
- Proper enumeration on Windows, Mac, and Linux

---

### Agent 2: Display & Hardware Control
**Priority**: Phase 1 (Foundation)

**Responsibilities**:
- Initialize and control RGB LED matrix
- Implement orientation detection
- Handle button inputs with debouncing
- Control NeoPixel for audio feedback
- Provide display abstraction layer

**Files to Create**:
```
Display.h
Display.cpp
ButtonHandler.h
ButtonHandler.cpp
NeoPixel.h
NeoPixel.cpp
```

**Key Interfaces**:
```cpp
class Display {
public:
    enum Orientation { LANDSCAPE, PORTRAIT };
    
    bool begin();
    void clear();
    void show();
    void setBrightness(uint8_t level);
    void drawPixel(uint8_t x, uint8_t y, uint32_t color);
    void drawPixelWithBrightness(uint8_t x, uint8_t y, uint32_t color, uint8_t brightness);
    Orientation getOrientation();
    uint8_t getWidth();
    uint8_t getHeight();
};

class ButtonHandler {
public:
    enum Button { UP, DOWN };
    enum Event { PRESS, LONG_PRESS, DOUBLE_PRESS };
    
    void begin();
    void update();
    bool isPressed(Button btn);
    Event getEvent(Button btn);
};

class NeoPixelController {
public:
    void begin();
    void setColor(uint32_t color);
    void setBrightness(uint8_t brightness);
    void update(float* fftData, float audioLevel);
    void setMode(uint8_t mode);
};
```

**Dependencies**:
- Adafruit_Protomatter library
- Adafruit_NeoPixel library
- Config.h (from Agent 6)

**Success Criteria**:
- 60+ FPS refresh rate
- Automatic orientation detection
- Reliable button input with proper debouncing
- NeoPixel synchronized with visualizations

---

### Agent 3: Audio Processing & DSP
**Priority**: Phase 2 (Audio Pipeline)

**Responsibilities**:
- Implement FFT processing using CMSIS-DSP
- Map frequency bins logarithmically
- Detect beats in multiple frequency bands
- Implement auto-gain control
- Provide processed audio data to visualizations

**Files to Create**:
```
AudioProcessor.h
AudioProcessor.cpp
FFTProcessor.h
FFTProcessor.cpp
BeatDetector.h
BeatDetector.cpp
```

**Key Interfaces**:
```cpp
class AudioProcessor {
public:
    void processBuffer(int16_t* audioBuffer, size_t samples);
    float* getFFTMagnitudes();
    float getAudioLevel();
    float getBassLevel();
    float getMidLevel();
    float getTrebleLevel();
    void setAutoGain(bool enabled);
};

class FFTProcessor {
public:
    void begin();
    void process(int16_t* input, float* output);
    void applyWindow(int16_t* buffer);
    uint16_t getFrequencyBin(float frequency);
};

class BeatDetector {
public:
    void update(float* fftData);
    bool isBeat();
    bool isBassBeat();
    bool isTrebleBeat();
    float getBeatIntensity();
    float getTempo();
};
```

**Dependencies**:
- arm_math.h (CMSIS-DSP)
- USBAudio (from Agent 1)
- Config.h (from Agent 6)

**Success Criteria**:
- Real-time FFT processing at 86Hz update rate
- Accurate beat detection
- Smooth auto-gain control
- No audio processing artifacts

---

### Agent 4: Basic Visualizations
**Priority**: Phase 3 (Basic Visualizations)

**Responsibilities**:
- Implement base visualization class
- Create spectrum bars with physics
- Implement waveform display
- Create VU meters
- Implement waterfall spectrogram
- Handle orientation-aware rendering

**Files to Create**:
```
Visualizations.h
Visualizations.cpp
SpectrumBars.h
SpectrumBars.cpp
Waveform.h
Waveform.cpp
VUMeter.h
VUMeter.cpp
Waterfall.h
Waterfall.cpp
Physics.h
Physics.cpp
```

**Key Interfaces**:
```cpp
class Visualization {
public:
    virtual void begin(Display* display) = 0;
    virtual void update(float* fftData, int16_t* audioBuffer) = 0;
    virtual void render() = 0;
    virtual const char* getName() = 0;
    virtual void onOrientationChange(Display::Orientation orientation);
};

class SpectrumBars : public Visualization {
public:
    void setFallSpeed(uint8_t speed);
    void setPeakHold(bool enabled);
    void setColorScheme(uint8_t scheme);
};

class Physics {
public:
    enum FallSpeed { INSTANT, FAST, MEDIUM, SLOW, GRAVITY, ELASTIC };
    
    void updateBar(uint8_t band, float targetHeight);
    float getBarHeight(uint8_t band);
    void setFallSpeed(FallSpeed speed);
};
```

**Dependencies**:
- Display (from Agent 2)
- AudioProcessor (from Agent 3)
- Config.h (from Agent 6)

**Success Criteria**:
- Smooth animation at 60 FPS
- All 6 fall speed modes working
- Proper orientation adaptation
- No visual artifacts

---

### Agent 5: Advanced Fractal Visualizations
**Priority**: Phase 4 (Advanced Effects)

**Responsibilities**:
- Implement complex mathematical visualizations
- Create audio-reactive fractal effects
- Utilize per-pixel brightness for depth
- Implement smooth parameter evolution

**Files to Create**:
```
PlasmaVortex.h
PlasmaVortex.cpp
LorenzAttractor.h
LorenzAttractor.cpp
ReactionDiffusion.h
ReactionDiffusion.cpp
JuliaSet.h
JuliaSet.cpp
ParticleFlow.h
ParticleFlow.cpp
MatrixRain.h
MatrixRain.cpp
```

**Key Interfaces**:
```cpp
class PlasmaVortex : public Visualization {
private:
    float phase1, phase2, phase3;
    float vortexCenter[2];
public:
    void setVortexSpeed(float speed);
    void setColorCycleRate(float rate);
};

class LorenzAttractor : public Visualization {
private:
    struct Particle {
        float x, y, z;
        float trail[8][3];
    };
    Particle particles[16];
public:
    void setRotationSpeed(float speed);
    void setAttractorParameters(float sigma, float rho, float beta);
};

class JuliaSet : public Visualization {
private:
    float cReal, cImag;
    float zoom, centerX, centerY;
public:
    void setComplexConstant(float real, float imag);
    void setZoomSpeed(float speed);
};
```

**Dependencies**:
- Display (from Agent 2)
- AudioProcessor (from Agent 3)
- Visualizations base class (from Agent 4)

**Success Criteria**:
- Smooth fractal animations
- Audio-reactive parameter modulation
- Effective use of per-pixel brightness
- Visually stunning effects

---

### Agent 6: Configuration & Settings
**Priority**: Phase 1 (Foundation)

**Responsibilities**:
- Define compile-time configuration
- Implement runtime settings management
- Handle EEPROM persistence
- Parse user configuration files

**Files to Create**:
```
Config.h
Settings.h
Settings.cpp
settings.ini
.gitignore
```

**Key Interfaces**:
```cpp
// Config.h - compile-time constants
#define MATRIX_WIDTH 32
#define MATRIX_HEIGHT 32
#define SAMPLE_RATE 44100
// ... etc

class Settings {
public:
    struct Config {
        uint8_t brightness;
        uint8_t visualizationMode;
        uint8_t fallSpeed;
        bool autoGain;
        uint8_t neoPixelMode;
    };
    
    void begin();
    void load();
    void save();
    void reset();
    Config& get();
    void set(const Config& config);
};
```

**Dependencies**:
- EEPROM library
- No agent dependencies (foundation component)

**Success Criteria**:
- Settings persist across power cycles
- User-editable configuration file
- Proper defaults for all settings

---

### Agent 7: Main Integration
**Priority**: Phase 1 (Foundation)

**Responsibilities**:
- Create main Arduino sketch
- Initialize all subsystems
- Coordinate visualization pipeline
- Handle mode switching
- Manage main loop timing

**Files to Create**:
```
MatrixPortalEqualizer.ino
README.md
LICENSE
```

**Key Code Structure**:
```cpp
// MatrixPortalEqualizer.ino
#include "Config.h"
#include "USBAudio.h"
#include "Display.h"
#include "AudioProcessor.h"
#include "Visualizations.h"
// ... all other includes

USBAudio usbAudio;
Display display;
AudioProcessor audioProcessor;
ButtonHandler buttons;
NeoPixelController neoPixel;
Settings settings;

Visualization* visualizations[NUM_VISUALIZATIONS];
uint8_t currentMode = 0;

void setup() {
    Serial.begin(115200);
    
    // Initialize all subsystems
    settings.begin();
    display.begin();
    usbAudio.begin();
    audioProcessor.begin();
    buttons.begin();
    neoPixel.begin();
    
    // Initialize visualizations
    initializeVisualizations();
}

void loop() {
    // Get audio data
    int16_t audioBuffer[AUDIO_BUFFER_SIZE];
    if (usbAudio.getAudioBuffer(audioBuffer, AUDIO_BUFFER_SIZE)) {
        // Process audio
        audioProcessor.processBuffer(audioBuffer, AUDIO_BUFFER_SIZE);
        
        // Update current visualization
        visualizations[currentMode]->update(
            audioProcessor.getFFTMagnitudes(),
            audioBuffer
        );
    }
    
    // Handle button input
    handleButtons();
    
    // Render visualization
    visualizations[currentMode]->render();
    display.show();
    
    // Update NeoPixel
    neoPixel.update(
        audioProcessor.getFFTMagnitudes(),
        audioProcessor.getAudioLevel()
    );
}
```

**Dependencies**:
- All other agents' outputs

**Success Criteria**:
- Smooth operation without crashes
- Proper initialization sequence
- Clean mode switching
- Maintains target frame rate

---

## Development Phases

### Phase 1: Foundation
**Agents**: 1, 2, 6, 7
**Duration**: First implementation cycle
**Goal**: Basic USB enumeration, display control, and project structure

### Phase 2: Audio Pipeline
**Agents**: 3
**Duration**: Second implementation cycle
**Goal**: Audio processing and FFT working

### Phase 3: Basic Visualizations
**Agents**: 4
**Duration**: Third implementation cycle
**Goal**: Core visualization modes functional

### Phase 4: Advanced Effects
**Agents**: 5
**Duration**: Fourth implementation cycle
**Goal**: Complex fractal visualizations

### Phase 5: Integration & Polish
**All Agents**: Refinement
**Duration**: Final cycle
**Goal**: Performance optimization and bug fixes

---

## Inter-Agent Dependencies

```
Agent 6 (Config) ──┬──> Agent 1 (USB Audio)
                   ├──> Agent 2 (Display)
                   ├──> Agent 3 (Audio Processing)
                   ├──> Agent 4 (Basic Viz)
                   └──> Agent 5 (Advanced Viz)

Agent 1 (USB Audio) ──> Agent 3 (Audio Processing)

Agent 3 (Audio Processing) ──┬──> Agent 4 (Basic Viz)
                             └──> Agent 5 (Advanced Viz)

Agent 2 (Display) ──┬──> Agent 4 (Basic Viz)
                    └──> Agent 5 (Advanced Viz)

Agent 4 (Basic Viz) ──> Agent 5 (Advanced Viz) [base class]

All Agents ──> Agent 7 (Main Integration)
```

---

## Communication Protocol Between Agents

### Data Flow
1. USB Audio → Audio Buffer → Audio Processor
2. Audio Processor → FFT Data → Visualizations
3. Visualizations → Display Buffer → LED Matrix
4. Button Handler → Mode Control → Visualization Selection
5. Settings → All Components → Configuration

### Shared Data Structures
```cpp
// Shared audio data format
struct AudioData {
    int16_t samples[512];
    float fftMagnitudes[256];
    float audioLevel;
    float bassLevel;
    float midLevel;
    float trebleLevel;
    bool beatDetected;
};

// Shared display format
struct DisplayBuffer {
    uint32_t pixels[64][32];
    uint8_t brightness[64][32];
};
```

---

## Testing Strategy for Each Agent

### Agent 1 (USB Audio)
- Test enumeration on multiple OS
- Verify sample rate and bit depth
- Check buffer overflow handling

### Agent 2 (Display)
- Test pattern display
- Verify orientation detection
- Button response testing

### Agent 3 (Audio Processing)
- Sine wave input testing
- FFT accuracy verification
- Beat detection validation

### Agent 4 (Basic Visualizations)
- Frame rate testing
- Physics simulation verification
- Orientation switching test

### Agent 5 (Advanced Visualizations)
- Performance profiling
- Visual quality assessment
- Parameter range testing

### Agent 6 (Configuration)
- EEPROM read/write test
- Settings persistence verification
- Default values validation

### Agent 7 (Main Integration)
- End-to-end testing
- Memory usage monitoring
- Long-run stability test

---

## Success Metrics

### Performance Metrics
- 60+ FPS display refresh
- <10ms audio latency
- <5% CPU idle time
- Zero buffer underruns

### Quality Metrics
- All 10 visualizations working
- Smooth transitions between modes
- No visual artifacts
- Responsive controls

### Code Metrics
- 100% documented public APIs
- <10% code duplication
- Consistent naming conventions
- Comprehensive error handling