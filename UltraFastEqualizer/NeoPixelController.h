/**
 * @file NeoPixelController.h
 * @brief NeoPixel audio response controller for Matrix Portal M4
 * 
 * Controls the onboard NeoPixel to provide additional audio visualization
 * feedback with multiple response modes.
 */

#ifndef NEOPIXEL_CONTROLLER_H
#define NEOPIXEL_CONTROLLER_H

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "Config.h"

/**
 * @enum NeoPixelMode
 * @brief Available NeoPixel visualization modes
 */
enum NeoPixelMode {
    NPM_OFF,                // NeoPixel disabled
    NPM_LEVEL_METER,        // Brightness follows audio level
    NPM_FREQUENCY_COLOR,    // Color represents dominant frequency
    NPM_BEAT_FLASH,         // Flash on beat detection
    NPM_MODE_INDICATOR,     // Show current visualization mode
    NPM_PEAK_WARNING,       // Red when audio is clipping
    NPM_SPECTRUM_ROTATE,    // Cycle through frequency spectrum colors
    NPM_TRI_BAND,          // RGB for bass/mid/treble levels
    NPM_PULSE,             // Smooth pulsing with audio
    NPM_RAINBOW,           // Rainbow cycle modulated by audio
    NPM_MODE_COUNT         // Total number of modes
};

/**
 * @struct AudioMetrics
 * @brief Audio analysis data for NeoPixel visualization
 */
struct AudioMetrics {
    float audioLevel;           // Overall audio level (0-1)
    float bassLevel;            // Bass level (0-1)
    float midLevel;             // Mid level (0-1)
    float trebleLevel;          // Treble level (0-1)
    float* fftData;             // FFT magnitude data
    uint16_t fftSize;           // Size of FFT data
    bool beatDetected;          // Beat flag
    float beatIntensity;        // Beat strength (0-1)
    uint16_t dominantFreq;      // Dominant frequency in Hz
    float tempo;                // Detected BPM (if available)
};

/**
 * @class NeoPixelController
 * @brief Controls the onboard NeoPixel for audio visualization
 */
class NeoPixelController {
public:
    /**
     * @brief Constructor
     * @param pin NeoPixel data pin
     * @param count Number of NeoPixels (usually 1 for Matrix Portal)
     */
    NeoPixelController(uint8_t pin = NEOPIXEL_PIN, uint8_t count = NEOPIXEL_COUNT);
    
    /**
     * @brief Destructor
     */
    ~NeoPixelController();
    
    /**
     * @brief Initialize the NeoPixel
     * @return true if initialization successful
     */
    bool begin();
    
    /**
     * @brief Update NeoPixel based on audio data
     * @param metrics Audio analysis data
     */
    void update(const AudioMetrics& metrics);
    
    /**
     * @brief Update with simple audio level
     * @param audioLevel Audio level (0-1)
     */
    void updateSimple(float audioLevel);
    
    /**
     * @brief Update with FFT data
     * @param fftData FFT magnitude array
     * @param fftSize Size of FFT array
     * @param audioLevel Overall audio level
     */
    void updateFFT(float* fftData, uint16_t fftSize, float audioLevel);
    
    // ========================================================================
    // Mode Control
    // ========================================================================
    
    /**
     * @brief Set visualization mode
     * @param mode NeoPixel mode
     */
    void setMode(NeoPixelMode mode);
    
    /**
     * @brief Get current mode
     * @return Current NeoPixel mode
     */
    NeoPixelMode getMode() const { return _mode; }
    
    /**
     * @brief Cycle to next mode
     */
    void nextMode();
    
    /**
     * @brief Cycle to previous mode
     */
    void previousMode();
    
    /**
     * @brief Get mode name as string
     * @param mode NeoPixel mode
     * @return Mode name
     */
    static const char* getModeName(NeoPixelMode mode);
    
    // ========================================================================
    // Direct Control
    // ========================================================================
    
    /**
     * @brief Set NeoPixel color directly
     * @param r Red component (0-255)
     * @param g Green component (0-255)
     * @param b Blue component (0-255)
     */
    void setColor(uint8_t r, uint8_t g, uint8_t b);
    
    /**
     * @brief Set NeoPixel color
     * @param color 32-bit color value
     */
    void setColor(uint32_t color);
    
    /**
     * @brief Set NeoPixel color with HSV
     * @param h Hue (0-255)
     * @param s Saturation (0-255)
     * @param v Value/brightness (0-255)
     */
    void setColorHSV(uint8_t h, uint8_t s, uint8_t v);
    
    /**
     * @brief Set global brightness
     * @param brightness Brightness (0-255)
     */
    void setBrightness(uint8_t brightness);
    
    /**
     * @brief Get current brightness
     * @return Brightness (0-255)
     */
    uint8_t getBrightness() const { return _brightness; }
    
    /**
     * @brief Turn NeoPixel on/off
     * @param on true to turn on, false to turn off
     */
    void setEnabled(bool on);
    
    /**
     * @brief Check if NeoPixel is enabled
     * @return true if enabled
     */
    bool isEnabled() const { return _enabled; }
    
    // ========================================================================
    // Effects
    // ========================================================================
    
    /**
     * @brief Flash the NeoPixel
     * @param color Flash color
     * @param duration Flash duration in ms
     */
    void flash(uint32_t color, uint32_t duration = 50);
    
    /**
     * @brief Pulse effect
     * @param color Pulse color
     * @param period Pulse period in ms
     */
    void pulse(uint32_t color, uint32_t period = 1000);
    
    /**
     * @brief Fade to color
     * @param targetColor Target color
     * @param duration Fade duration in ms
     */
    void fadeTo(uint32_t targetColor, uint32_t duration = 500);
    
    /**
     * @brief Rainbow cycle effect
     * @param speed Cycle speed (0-255)
     */
    void rainbow(uint8_t speed = 10);
    
    /**
     * @brief Breathing effect
     * @param color Breath color
     * @param rate Breathing rate
     */
    void breathe(uint32_t color, float rate = 1.0);
    
    // ========================================================================
    // Configuration
    // ========================================================================
    
    /**
     * @brief Set beat detection threshold
     * @param threshold Beat threshold (0-1)
     */
    void setBeatThreshold(float threshold);
    
    /**
     * @brief Set frequency ranges for tri-band mode
     * @param bassMax Maximum frequency for bass band (Hz)
     * @param midMax Maximum frequency for mid band (Hz)
     */
    void setFrequencyRanges(uint16_t bassMax, uint16_t midMax);
    
    /**
     * @brief Set response smoothing
     * @param smoothing Smoothing factor (0-1, higher = smoother)
     */
    void setSmoothing(float smoothing);
    
    /**
     * @brief Set color scheme
     * @param scheme Color scheme index
     */
    void setColorScheme(uint8_t scheme);
    
    /**
     * @brief Show visualization mode briefly
     * @param modeIndex Visualization mode to indicate
     */
    void showModeIndicator(uint8_t modeIndex);

private:
    // NeoPixel object
    Adafruit_NeoPixel* _pixel;
    uint8_t _pin;
    uint8_t _count;
    
    // State
    NeoPixelMode _mode;
    bool _enabled;
    uint8_t _brightness;
    uint32_t _currentColor;
    
    // Audio response
    float _smoothLevel;
    float _smoothBass;
    float _smoothMid;
    float _smoothTreble;
    float _beatThreshold;
    uint32_t _lastBeatTime;
    
    // Frequency ranges
    uint16_t _bassMaxFreq;
    uint16_t _midMaxFreq;
    
    // Effects state
    uint32_t _effectStartTime;
    uint32_t _flashEndTime;
    uint32_t _flashColor;
    uint32_t _fadeStartColor;
    uint32_t _fadeTargetColor;
    uint32_t _fadeDuration;
    uint16_t _rainbowHue;
    float _pulsePhase;
    float _breathPhase;
    
    // Configuration
    float _smoothingFactor;
    uint8_t _colorScheme;
    
    // Mode update functions
    void _updateOff();
    void _updateLevelMeter(const AudioMetrics& metrics);
    void _updateFrequencyColor(const AudioMetrics& metrics);
    void _updateBeatFlash(const AudioMetrics& metrics);
    void _updateModeIndicator(const AudioMetrics& metrics);
    void _updatePeakWarning(const AudioMetrics& metrics);
    void _updateSpectrumRotate(const AudioMetrics& metrics);
    void _updateTriBand(const AudioMetrics& metrics);
    void _updatePulse(const AudioMetrics& metrics);
    void _updateRainbow(const AudioMetrics& metrics);
    
    // Helper functions
    uint32_t _frequencyToColor(uint16_t frequency);
    uint32_t _levelToColor(float level);
    uint32_t _heatMapColor(float value);
    uint32_t _blendColors(uint32_t color1, uint32_t color2, uint8_t blend);
    uint32_t _applyBrightness(uint32_t color, uint8_t brightness);
    float _extractBassLevel(float* fftData, uint16_t fftSize);
    float _extractMidLevel(float* fftData, uint16_t fftSize);
    float _extractTrebleLevel(float* fftData, uint16_t fftSize);
    uint16_t _findDominantFrequency(float* fftData, uint16_t fftSize);
    
    // Color conversion
    uint32_t _HSVtoRGB(uint8_t h, uint8_t s, uint8_t v);
    void _RGBtoHSV(uint32_t rgb, uint8_t& h, uint8_t& s, uint8_t& v);
};

#endif // NEOPIXEL_CONTROLLER_H