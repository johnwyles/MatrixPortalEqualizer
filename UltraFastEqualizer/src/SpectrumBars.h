/**
 * @file SpectrumBars.h
 * @brief Classic spectrum analyzer visualization
 */

#ifndef SPECTRUM_BARS_H
#define SPECTRUM_BARS_H

#include "Visualization.h"

// Fall physics modes
enum FallMode {
    FALL_INSTANT = 0,
    FALL_FAST,
    FALL_MEDIUM,
    FALL_SLOW,
    FALL_GRAVITY,
    FALL_ELASTIC,
    FALL_MODE_COUNT
};

class SpectrumBars : public Visualization {
private:
    // Bar data
    float* barHeights;
    float* barVelocities;
    float* peakHeights;
    uint32_t* peakTimers;
    uint8_t numBars;
    
    // Physics settings
    FallMode fallMode;
    float gravity;
    float elasticity;
    float friction;
    
    // Color settings
    bool rainbowMode;
    RGB primaryColor;
    RGB peakColor;
    
    // Peak hold time in ms
    uint32_t peakHoldTime;
    
    // Helper methods
    void updatePhysics();
    RGB getBarColor(uint8_t bar, float height);
    void drawBar(uint8_t bar, float height);
    void drawPeak(uint8_t bar, float height);
    
public:
    SpectrumBars(Adafruit_Protomatter* m);
    ~SpectrumBars();
    
    void begin() override;
    void reset() override;
    void update(const float* fftMags, const float* bandMags, 
               const BeatDetector* beat, float level) override;
    void render() override;
    
    const char* getName() const override { return "Spectrum Bars"; }
    
    // Configuration
    void setFallMode(FallMode mode) { fallMode = mode; }
    void setRainbowMode(bool enable) { rainbowMode = enable; }
    void setPeakHoldTime(uint32_t ms) { peakHoldTime = ms; }
    void setPrimaryColor(const RGB& color) { primaryColor = color; }
    
    void onButtonPress(uint8_t button) override;
};

#endif // SPECTRUM_BARS_H