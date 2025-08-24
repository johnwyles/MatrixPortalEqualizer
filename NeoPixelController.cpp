/**
 * @file NeoPixelController.cpp
 * @brief NeoPixel audio response controller implementation
 */

#include "NeoPixelController.h"
#include <math.h>

// ============================================================================
// Constructor and Initialization
// ============================================================================

NeoPixelController::NeoPixelController(uint8_t pin, uint8_t count)
    : _pin(pin)
    , _count(count)
    , _mode(NPM_LEVEL_METER)
    , _enabled(true)
    , _brightness(128)
    , _currentColor(0)
    , _smoothLevel(0)
    , _smoothBass(0)
    , _smoothMid(0)
    , _smoothTreble(0)
    , _beatThreshold(0.7)
    , _lastBeatTime(0)
    , _bassMaxFreq(250)
    , _midMaxFreq(4000)
    , _effectStartTime(0)
    , _flashEndTime(0)
    , _flashColor(0)
    , _fadeStartColor(0)
    , _fadeTargetColor(0)
    , _fadeDuration(0)
    , _rainbowHue(0)
    , _pulsePhase(0)
    , _breathPhase(0)
    , _smoothingFactor(0.8)
    , _colorScheme(0) {
    
    _pixel = new Adafruit_NeoPixel(count, pin, NEO_GRB + NEO_KHZ800);
}

NeoPixelController::~NeoPixelController() {
    if (_pixel) {
        delete _pixel;
    }
}

bool NeoPixelController::begin() {
    if (!_pixel) return false;
    
    _pixel->begin();
    _pixel->setBrightness(_brightness);
    _pixel->clear();
    _pixel->show();
    
    return true;
}

// ============================================================================
// Update Functions
// ============================================================================

void NeoPixelController::update(const AudioMetrics& metrics) {
    if (!_enabled || !_pixel) return;
    
    // Smooth audio levels
    _smoothLevel = _smoothLevel * _smoothingFactor + metrics.audioLevel * (1 - _smoothingFactor);
    _smoothBass = _smoothBass * _smoothingFactor + metrics.bassLevel * (1 - _smoothingFactor);
    _smoothMid = _smoothMid * _smoothingFactor + metrics.midLevel * (1 - _smoothingFactor);
    _smoothTreble = _smoothTreble * _smoothingFactor + metrics.trebleLevel * (1 - _smoothingFactor);
    
    // Update based on current mode
    switch (_mode) {
        case NPM_OFF:
            _updateOff();
            break;
        case NPM_LEVEL_METER:
            _updateLevelMeter(metrics);
            break;
        case NPM_FREQUENCY_COLOR:
            _updateFrequencyColor(metrics);
            break;
        case NPM_BEAT_FLASH:
            _updateBeatFlash(metrics);
            break;
        case NPM_MODE_INDICATOR:
            _updateModeIndicator(metrics);
            break;
        case NPM_PEAK_WARNING:
            _updatePeakWarning(metrics);
            break;
        case NPM_SPECTRUM_ROTATE:
            _updateSpectrumRotate(metrics);
            break;
        case NPM_TRI_BAND:
            _updateTriBand(metrics);
            break;
        case NPM_PULSE:
            _updatePulse(metrics);
            break;
        case NPM_RAINBOW:
            _updateRainbow(metrics);
            break;
        default:
            break;
    }
    
    // Handle flash effect overlay
    if (_flashEndTime > millis()) {
        _pixel->setPixelColor(0, _flashColor);
    }
    
    // Handle fade effect
    if (_fadeDuration > 0) {
        uint32_t elapsed = millis() - _effectStartTime;
        if (elapsed < _fadeDuration) {
            uint8_t blend = (elapsed * 255) / _fadeDuration;
            uint32_t color = _blendColors(_fadeStartColor, _fadeTargetColor, blend);
            _pixel->setPixelColor(0, color);
        } else {
            _fadeDuration = 0;
        }
    }
    
    _pixel->show();
}

void NeoPixelController::updateSimple(float audioLevel) {
    AudioMetrics metrics = {0};
    metrics.audioLevel = audioLevel;
    update(metrics);
}

void NeoPixelController::updateFFT(float* fftData, uint16_t fftSize, float audioLevel) {
    AudioMetrics metrics = {0};
    metrics.fftData = fftData;
    metrics.fftSize = fftSize;
    metrics.audioLevel = audioLevel;
    
    if (fftData && fftSize > 0) {
        metrics.bassLevel = _extractBassLevel(fftData, fftSize);
        metrics.midLevel = _extractMidLevel(fftData, fftSize);
        metrics.trebleLevel = _extractTrebleLevel(fftData, fftSize);
        metrics.dominantFreq = _findDominantFrequency(fftData, fftSize);
    }
    
    update(metrics);
}

// ============================================================================
// Mode Control
// ============================================================================

void NeoPixelController::setMode(NeoPixelMode mode) {
    if (mode < NPM_MODE_COUNT) {
        _mode = mode;
        _effectStartTime = millis();
    }
}

void NeoPixelController::nextMode() {
    _mode = (NeoPixelMode)((_mode + 1) % NPM_MODE_COUNT);
    _effectStartTime = millis();
}

void NeoPixelController::previousMode() {
    _mode = (_mode == 0) ? (NeoPixelMode)(NPM_MODE_COUNT - 1) : (NeoPixelMode)(_mode - 1);
    _effectStartTime = millis();
}

const char* NeoPixelController::getModeName(NeoPixelMode mode) {
    switch (mode) {
        case NPM_OFF:               return "Off";
        case NPM_LEVEL_METER:       return "Level Meter";
        case NPM_FREQUENCY_COLOR:   return "Frequency Color";
        case NPM_BEAT_FLASH:        return "Beat Flash";
        case NPM_MODE_INDICATOR:    return "Mode Indicator";
        case NPM_PEAK_WARNING:      return "Peak Warning";
        case NPM_SPECTRUM_ROTATE:   return "Spectrum Rotate";
        case NPM_TRI_BAND:         return "Tri-Band";
        case NPM_PULSE:            return "Pulse";
        case NPM_RAINBOW:          return "Rainbow";
        default:                    return "Unknown";
    }
}

// ============================================================================
// Direct Control
// ============================================================================

void NeoPixelController::setColor(uint8_t r, uint8_t g, uint8_t b) {
    if (!_pixel) return;
    _currentColor = _pixel->Color(r, g, b);
    _pixel->setPixelColor(0, _currentColor);
    _pixel->show();
}

void NeoPixelController::setColor(uint32_t color) {
    if (!_pixel) return;
    _currentColor = color;
    _pixel->setPixelColor(0, color);
    _pixel->show();
}

void NeoPixelController::setColorHSV(uint8_t h, uint8_t s, uint8_t v) {
    setColor(_HSVtoRGB(h, s, v));
}

void NeoPixelController::setBrightness(uint8_t brightness) {
    _brightness = brightness;
    if (_pixel) {
        _pixel->setBrightness(brightness);
        _pixel->show();
    }
}

void NeoPixelController::setEnabled(bool on) {
    _enabled = on;
    if (!on && _pixel) {
        _pixel->clear();
        _pixel->show();
    }
}

// ============================================================================
// Effects
// ============================================================================

void NeoPixelController::flash(uint32_t color, uint32_t duration) {
    _flashColor = color;
    _flashEndTime = millis() + duration;
}

void NeoPixelController::pulse(uint32_t color, uint32_t period) {
    _pulsePhase = (millis() % period) / (float)period;
    uint8_t brightness = (sin(_pulsePhase * 2 * PI) + 1) * 127;
    setColor(_applyBrightness(color, brightness));
}

void NeoPixelController::fadeTo(uint32_t targetColor, uint32_t duration) {
    _fadeStartColor = _currentColor;
    _fadeTargetColor = targetColor;
    _fadeDuration = duration;
    _effectStartTime = millis();
}

void NeoPixelController::rainbow(uint8_t speed) {
    _rainbowHue = (_rainbowHue + speed) % 256;
    setColorHSV(_rainbowHue, 255, 255);
}

void NeoPixelController::breathe(uint32_t color, float rate) {
    _breathPhase += rate * 0.01;
    if (_breathPhase > 2 * PI) _breathPhase -= 2 * PI;
    uint8_t brightness = (sin(_breathPhase) + 1) * 127;
    setColor(_applyBrightness(color, brightness));
}

// ============================================================================
// Configuration
// ============================================================================

void NeoPixelController::setBeatThreshold(float threshold) {
    _beatThreshold = constrain(threshold, 0, 1);
}

void NeoPixelController::setFrequencyRanges(uint16_t bassMax, uint16_t midMax) {
    _bassMaxFreq = bassMax;
    _midMaxFreq = midMax;
}

void NeoPixelController::setSmoothing(float smoothing) {
    _smoothingFactor = constrain(smoothing, 0, 0.99);
}

void NeoPixelController::setColorScheme(uint8_t scheme) {
    _colorScheme = scheme;
}

void NeoPixelController::showModeIndicator(uint8_t modeIndex) {
    // Show a color based on visualization mode
    uint32_t colors[] = {
        _pixel->Color(255, 0, 0),     // Red
        _pixel->Color(255, 128, 0),   // Orange
        _pixel->Color(255, 255, 0),   // Yellow
        _pixel->Color(0, 255, 0),     // Green
        _pixel->Color(0, 255, 255),   // Cyan
        _pixel->Color(0, 0, 255),     // Blue
        _pixel->Color(128, 0, 255),   // Purple
        _pixel->Color(255, 0, 255),   // Magenta
        _pixel->Color(255, 255, 255), // White
        _pixel->Color(128, 128, 128)  // Gray
    };
    
    flash(colors[modeIndex % 10], 200);
}

// ============================================================================
// Private Mode Update Functions
// ============================================================================

void NeoPixelController::_updateOff() {
    _pixel->clear();
}

void NeoPixelController::_updateLevelMeter(const AudioMetrics& metrics) {
    uint8_t brightness = _smoothLevel * 255;
    setColor(_applyBrightness(_pixel->Color(0, 255, 0), brightness));
}

void NeoPixelController::_updateFrequencyColor(const AudioMetrics& metrics) {
    if (metrics.dominantFreq > 0) {
        uint32_t color = _frequencyToColor(metrics.dominantFreq);
        uint8_t brightness = _smoothLevel * 255;
        setColor(_applyBrightness(color, brightness));
    }
}

void NeoPixelController::_updateBeatFlash(const AudioMetrics& metrics) {
    if (metrics.beatDetected) {
        flash(_pixel->Color(255, 255, 255), 50);
        _lastBeatTime = millis();
    } else {
        uint32_t timeSinceBeat = millis() - _lastBeatTime;
        if (timeSinceBeat < 100) {
            uint8_t fade = 255 - (timeSinceBeat * 255 / 100);
            setColor(_pixel->Color(fade, fade, fade));
        } else {
            setColor(_pixel->Color(0, 64, 0));
        }
    }
}

void NeoPixelController::_updateModeIndicator(const AudioMetrics& metrics) {
    // This would show different colors for different visualization modes
    // Implementation depends on having access to current visualization mode
    setColorHSV((_mode * 25) % 256, 255, 128);
}

void NeoPixelController::_updatePeakWarning(const AudioMetrics& metrics) {
    if (metrics.audioLevel > 0.95) {
        setColor(_pixel->Color(255, 0, 0));  // Red for clipping
    } else if (metrics.audioLevel > 0.7) {
        setColor(_pixel->Color(255, 255, 0)); // Yellow for loud
    } else {
        setColor(_pixel->Color(0, 255, 0));   // Green for normal
    }
}

void NeoPixelController::_updateSpectrumRotate(const AudioMetrics& metrics) {
    uint16_t hue = (millis() / 10 + (uint16_t)(metrics.beatIntensity * 360)) % 256;
    uint8_t brightness = 64 + _smoothLevel * 191;
    setColorHSV(hue, 255, brightness);
}

void NeoPixelController::_updateTriBand(const AudioMetrics& metrics) {
    uint8_t r = _smoothBass * 255;
    uint8_t g = _smoothMid * 255;
    uint8_t b = _smoothTreble * 255;
    setColor(r, g, b);
}

void NeoPixelController::_updatePulse(const AudioMetrics& metrics) {
    float period = 1000.0 / (1.0 + metrics.beatIntensity * 2);
    pulse(_frequencyToColor(metrics.dominantFreq), period);
}

void NeoPixelController::_updateRainbow(const AudioMetrics& metrics) {
    uint8_t speed = 1 + metrics.audioLevel * 20;
    rainbow(speed);
}

// ============================================================================
// Helper Functions
// ============================================================================

uint32_t NeoPixelController::_frequencyToColor(uint16_t frequency) {
    // Map frequency to hue (20Hz = red, 20kHz = violet)
    uint8_t hue = map(constrain(frequency, 20, 20000), 20, 20000, 0, 255);
    return _HSVtoRGB(hue, 255, 255);
}

uint32_t NeoPixelController::_levelToColor(float level) {
    // Green to yellow to red gradient
    uint8_t r, g;
    if (level < 0.5) {
        r = level * 2 * 255;
        g = 255;
    } else {
        r = 255;
        g = (1 - level) * 2 * 255;
    }
    return _pixel->Color(r, g, 0);
}

uint32_t NeoPixelController::_heatMapColor(float value) {
    // Blue -> Green -> Yellow -> Red
    uint8_t r, g, b;
    if (value < 0.25) {
        r = 0;
        g = value * 4 * 255;
        b = 255;
    } else if (value < 0.5) {
        r = 0;
        g = 255;
        b = (0.5 - value) * 4 * 255;
    } else if (value < 0.75) {
        r = (value - 0.5) * 4 * 255;
        g = 255;
        b = 0;
    } else {
        r = 255;
        g = (1 - value) * 4 * 255;
        b = 0;
    }
    return _pixel->Color(r, g, b);
}

uint32_t NeoPixelController::_blendColors(uint32_t color1, uint32_t color2, uint8_t blend) {
    uint8_t r1 = (color1 >> 16) & 0xFF;
    uint8_t g1 = (color1 >> 8) & 0xFF;
    uint8_t b1 = color1 & 0xFF;
    
    uint8_t r2 = (color2 >> 16) & 0xFF;
    uint8_t g2 = (color2 >> 8) & 0xFF;
    uint8_t b2 = color2 & 0xFF;
    
    uint8_t r = r1 + ((r2 - r1) * blend / 255);
    uint8_t g = g1 + ((g2 - g1) * blend / 255);
    uint8_t b = b1 + ((b2 - b1) * blend / 255);
    
    return _pixel->Color(r, g, b);
}

uint32_t NeoPixelController::_applyBrightness(uint32_t color, uint8_t brightness) {
    uint8_t r = ((color >> 16) & 0xFF) * brightness / 255;
    uint8_t g = ((color >> 8) & 0xFF) * brightness / 255;
    uint8_t b = (color & 0xFF) * brightness / 255;
    return _pixel->Color(r, g, b);
}

float NeoPixelController::_extractBassLevel(float* fftData, uint16_t fftSize) {
    if (!fftData || fftSize == 0) return 0;
    
    // Calculate bass energy (20Hz - bassMaxFreq)
    uint16_t maxBin = (_bassMaxFreq * fftSize) / (SAMPLE_RATE / 2);
    maxBin = min(maxBin, fftSize / 2);
    
    float sum = 0;
    for (uint16_t i = 1; i < maxBin; i++) {
        sum += fftData[i];
    }
    
    return constrain(sum / maxBin, 0, 1);
}

float NeoPixelController::_extractMidLevel(float* fftData, uint16_t fftSize) {
    if (!fftData || fftSize == 0) return 0;
    
    uint16_t minBin = (_bassMaxFreq * fftSize) / (SAMPLE_RATE / 2);
    uint16_t maxBin = (_midMaxFreq * fftSize) / (SAMPLE_RATE / 2);
    minBin = min(minBin, fftSize / 2);
    maxBin = min(maxBin, fftSize / 2);
    
    if (maxBin <= minBin) return 0;
    
    float sum = 0;
    for (uint16_t i = minBin; i < maxBin; i++) {
        sum += fftData[i];
    }
    
    return constrain(sum / (maxBin - minBin), 0, 1);
}

float NeoPixelController::_extractTrebleLevel(float* fftData, uint16_t fftSize) {
    if (!fftData || fftSize == 0) return 0;
    
    uint16_t minBin = (_midMaxFreq * fftSize) / (SAMPLE_RATE / 2);
    minBin = min(minBin, fftSize / 2);
    
    float sum = 0;
    uint16_t count = 0;
    for (uint16_t i = minBin; i < fftSize / 2; i++) {
        sum += fftData[i];
        count++;
    }
    
    return count > 0 ? constrain(sum / count, 0, 1) : 0;
}

uint16_t NeoPixelController::_findDominantFrequency(float* fftData, uint16_t fftSize) {
    if (!fftData || fftSize == 0) return 0;
    
    float maxMag = 0;
    uint16_t maxBin = 0;
    
    for (uint16_t i = 1; i < fftSize / 2; i++) {
        if (fftData[i] > maxMag) {
            maxMag = fftData[i];
            maxBin = i;
        }
    }
    
    // Convert bin to frequency
    return (maxBin * SAMPLE_RATE) / fftSize;
}

uint32_t NeoPixelController::_HSVtoRGB(uint8_t h, uint8_t s, uint8_t v) {
    uint8_t r, g, b;
    
    if (s == 0) {
        r = g = b = v;
    } else {
        uint8_t region = h / 43;
        uint8_t remainder = (h - (region * 43)) * 6;
        
        uint8_t p = (v * (255 - s)) >> 8;
        uint8_t q = (v * (255 - ((s * remainder) >> 8))) >> 8;
        uint8_t t = (v * (255 - ((s * (255 - remainder)) >> 8))) >> 8;
        
        switch (region) {
            case 0: r = v; g = t; b = p; break;
            case 1: r = q; g = v; b = p; break;
            case 2: r = p; g = v; b = t; break;
            case 3: r = p; g = q; b = v; break;
            case 4: r = t; g = p; b = v; break;
            default: r = v; g = p; b = q; break;
        }
    }
    
    return _pixel->Color(r, g, b);
}

void NeoPixelController::_RGBtoHSV(uint32_t rgb, uint8_t& h, uint8_t& s, uint8_t& v) {
    uint8_t r = (rgb >> 16) & 0xFF;
    uint8_t g = (rgb >> 8) & 0xFF;
    uint8_t b = rgb & 0xFF;
    
    uint8_t rgbMin = min(min(r, g), b);
    uint8_t rgbMax = max(max(r, g), b);
    
    v = rgbMax;
    if (v == 0) {
        h = 0;
        s = 0;
        return;
    }
    
    s = 255 * (rgbMax - rgbMin) / v;
    if (s == 0) {
        h = 0;
        return;
    }
    
    if (rgbMax == r) {
        h = 0 + 43 * (g - b) / (rgbMax - rgbMin);
    } else if (rgbMax == g) {
        h = 85 + 43 * (b - r) / (rgbMax - rgbMin);
    } else {
        h = 171 + 43 * (r - g) / (rgbMax - rgbMin);
    }
}