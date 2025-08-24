/**
 * @file SpectrumBars.cpp
 * @brief Spectrum analyzer implementation
 */

#include "SpectrumBars.h"
#include <math.h>

SpectrumBars::SpectrumBars(Adafruit_Protomatter* m) 
    : Visualization(m),
      barHeights(nullptr),
      barVelocities(nullptr),
      peakHeights(nullptr),
      peakTimers(nullptr),
      numBars(0),
      fallMode(FALL_INSTANT),
      gravity(0.5f),
      elasticity(0.3f),
      friction(0.95f),
      rainbowMode(true),
      primaryColor(0, 255, 0),
      peakColor(255, 255, 255),
      peakHoldTime(500) {
    
    // Calculate number of bars based on display orientation - USE FULL 64 for high resolution
    numBars = 64;
    
    // Allocate arrays
    barHeights = new float[numBars];
    barVelocities = new float[numBars];
    peakHeights = new float[numBars];
    peakTimers = new uint32_t[numBars];
    
    // Initialize arrays
    for (uint8_t i = 0; i < numBars; i++) {
        barHeights[i] = 0;
        barVelocities[i] = 0;
        peakHeights[i] = 0;
        peakTimers[i] = 0;
    }
}

SpectrumBars::~SpectrumBars() {
    delete[] barHeights;
    delete[] barVelocities;
    delete[] peakHeights;
    delete[] peakTimers;
}

void SpectrumBars::begin() {
    Visualization::begin();
}

void SpectrumBars::reset() {
    Visualization::reset();
    
    for (uint8_t i = 0; i < numBars; i++) {
        barHeights[i] = 0;
        barVelocities[i] = 0;
        peakHeights[i] = 0;
        peakTimers[i] = 0;
    }
}

void SpectrumBars::update(const float* fftMags, const float* bandMags, 
                          const BeatDetector* beat, float level) {
    // Store audio data
    fftMagnitudes = fftMags;
    bandMagnitudes = bandMags;
    beatDetector = beat;
    audioLevel = level;
    
    // Update timing
    uint32_t now = millis();
    deltaTime = now - lastFrameTime;
    lastFrameTime = now;
    frameTime = now;
    
    // Update bar heights from REAL frequency bands - NO FAKE PATTERNS
    if (bandMagnitudes) {
        for (uint8_t i = 0; i < numBars && i < FFT_BINS; i++) {
            // Use ACTUAL FFT magnitude data - multiply by sensitivity for visibility
            float targetHeight = bandMagnitudes[i] * height * sensitivity * 0.5f;
            targetHeight = constrain(targetHeight, 0, height - 1);
            
            // Apply different physics based on mode
            switch (fallMode) {
                case FALL_INSTANT:
                    barHeights[i] = targetHeight;
                    break;
                    
                case FALL_FAST:
                    barHeights[i] += (targetHeight - barHeights[i]) * 0.9f;
                    break;
                    
                case FALL_MEDIUM:
                    barHeights[i] += (targetHeight - barHeights[i]) * 0.7f;
                    break;
                    
                case FALL_SLOW:
                    barHeights[i] += (targetHeight - barHeights[i]) * 0.4f;
                    break;
                    
                case FALL_GRAVITY:
                    if (targetHeight > barHeights[i]) {
                        // Jump up immediately
                        barHeights[i] = targetHeight;
                        barVelocities[i] = 0;
                    } else {
                        // Fall with gravity
                        barVelocities[i] += gravity;
                        barHeights[i] -= barVelocities[i];
                        if (barHeights[i] < 0) {
                            barHeights[i] = 0;
                            barVelocities[i] = 0;
                        }
                    }
                    break;
                    
                case FALL_ELASTIC:
                    if (targetHeight > barHeights[i]) {
                        barHeights[i] = targetHeight;
                        barVelocities[i] = -2.0f; // Bounce
                    } else {
                        barVelocities[i] += gravity;
                        barVelocities[i] *= friction;
                        barHeights[i] += barVelocities[i];
                        
                        if (barHeights[i] < 0) {
                            barHeights[i] = 0;
                            barVelocities[i] = -barVelocities[i] * elasticity;
                        }
                    }
                    break;
            }
            
            // Update peaks
            if (barHeights[i] > peakHeights[i]) {
                peakHeights[i] = barHeights[i];
                peakTimers[i] = now;
            } else if (now - peakTimers[i] > peakHoldTime) {
                // Peak falls after hold time
                peakHeights[i] *= 0.95f;
                if (peakHeights[i] < 1) {
                    peakHeights[i] = 0;
                }
            }
        }
    }
}

void SpectrumBars::render() {
    clear();
    
    // Calculate bar width
    float barWidth = (float)width / numBars;
    
    for (uint8_t i = 0; i < numBars; i++) {
        // Draw bar
        if (barHeights[i] > 0) {
            drawBar(i, barHeights[i]);
        }
        
        // Draw peak
        if (peakHeights[i] > 0) {
            drawPeak(i, peakHeights[i]);
        }
    }
    
    // Add beat flash effect
    if (beatDetector && beatDetector->isAnyBeat()) {
        float intensity = beatDetector->getOverallIntensity();
        // Flash the borders
        for (uint16_t x = 0; x < width; x++) {
            setPixel(x, 0, RGB(255 * intensity, 255 * intensity, 255 * intensity));
            setPixel(x, height - 1, RGB(255 * intensity, 255 * intensity, 255 * intensity));
        }
    }
}

void SpectrumBars::drawBar(uint8_t bar, float barHeight) {
    float barWidth = (float)width / numBars;
    int16_t x = bar * barWidth;
    int16_t w = (barWidth > 1) ? barWidth - 1 : 1; // Leave gap between bars
    
    // Get the actual FFT magnitude for this bar's color intensity
    float intensity = (bar < FFT_BINS && bandMagnitudes) ? bandMagnitudes[bar] : 0.0f;
    intensity = constrain(intensity * 2.0f, 0.0f, 1.0f);
    
    for (int16_t y = 0; y < barHeight && y < this->height; y++) {
        RGB color = getBarColor(bar, intensity);
        
        // Draw bar width
        for (int16_t dx = 0; dx < w; dx++) {
            setPixel(x + dx, this->height - 1 - y, color);
        }
    }
}

void SpectrumBars::drawPeak(uint8_t bar, float height) {
    float barWidth = (float)width / numBars;
    int16_t x = bar * barWidth;
    int16_t w = (barWidth > 1) ? barWidth - 1 : 1;
    int16_t y = this->height - 1 - (int16_t)height;
    
    if (y >= 0 && y < this->height) {
        for (int16_t dx = 0; dx < w; dx++) {
            setPixel(x + dx, y, peakColor);
        }
    }
}

RGB SpectrumBars::getBarColor(uint8_t bar, float intensity) {
    if (rainbowMode) {
        // Rainbow gradient based on frequency bin
        float hue = (bar / (float)numBars) * 360.0f;
        // Use actual audio intensity for saturation/brightness
        float sat = 0.8f + intensity * 0.2f;
        float val = 0.3f + intensity * 0.7f;
        return RGB::fromHSV(hue, sat, val);
    } else {
        // Audio-reactive color based on actual intensity
        if (intensity < 0.3f) {
            // Low: Blue to green
            return RGB::blend(RGB(0, 0, 255), RGB(0, 255, 0), intensity * 3.33f);
        } else if (intensity < 0.7f) {
            // Mid: Green to yellow
            return RGB::blend(RGB(0, 255, 0), RGB(255, 255, 0), (intensity - 0.3f) * 2.5f);
        } else {
            // High: Yellow to red
            return RGB::blend(RGB(255, 255, 0), RGB(255, 0, 0), (intensity - 0.7f) * 3.33f);
        }
    }
}

void SpectrumBars::onButtonPress(uint8_t button) {
    if (button == BUTTON_DOWN_PIN) {
        // Cycle fall mode
        fallMode = (FallMode)((fallMode + 1) % FALL_MODE_COUNT);
    } else if (button == BUTTON_UP_PIN) {
        // Toggle rainbow mode
        rainbowMode = !rainbowMode;
    }
}