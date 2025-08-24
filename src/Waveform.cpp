/**
 * @file Waveform.cpp
 * @brief Simple, effective audio waveform visualization
 */

#include "Waveform.h"
#include <math.h>

Waveform::Waveform(Adafruit_Protomatter* m) 
    : Visualization(m),
      bufferPos(0),
      smoothedLevel(0.0f),
      historyPos(0),
      waveColor(0, 255, 0),
      colorMode(true) {
    
    // Allocate wave buffer for scrolling
    waveBuffer = new uint8_t[width];
    memset(waveBuffer, height/2, width);
    
    // Sample history for smoother waveform
    sampleHistory = new float[width];
    memset(sampleHistory, 0, width * sizeof(float));
}

Waveform::~Waveform() {
    delete[] waveBuffer;
    delete[] sampleHistory;
}

void Waveform::begin() {
    Visualization::begin();
    reset();
}

void Waveform::reset() {
    Visualization::reset();
    bufferPos = 0;
    smoothedLevel = 0.0f;
    historyPos = 0;
    memset(waveBuffer, height/2, width);
    memset(sampleHistory, 0, width * sizeof(float));
}

void Waveform::update(const float* fftMags, const float* bandMags,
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
    
    // Smooth the audio level for more stable waveform
    smoothedLevel = smoothedLevel * 0.7f + audioLevel * 0.3f;
    
    // Create waveform from real audio data
    float waveValue = height / 2.0f; // Center line
    
    if (fftMagnitudes) {
        // Use low frequency FFT data for waveform shape
        float lowFreq = 0.0f;
        for (int i = 0; i < 8; i++) { // Low frequencies
            lowFreq += fftMagnitudes[i];
        }
        lowFreq *= sensitivity * 0.5f;
        
        // Convert to waveform amplitude
        waveValue = (height / 2.0f) + (sin(frameTime * 0.01f + lowFreq * 10.0f) * smoothedLevel * height * 0.4f);
        waveValue = constrain(waveValue, 0, height - 1);
    }
    
    // Store in sample history
    sampleHistory[historyPos] = waveValue;
    historyPos = (historyPos + 1) % width;
    
    // Update waveform buffer (scroll left)
    for (int x = 0; x < width - 1; x++) {
        waveBuffer[x] = waveBuffer[x + 1];
    }
    
    // Add new sample to right edge
    waveBuffer[width - 1] = (uint8_t)waveValue;
}

void Waveform::render() {
    clear();
    
    // Draw center line (faint)
    for (int x = 0; x < width; x++) {
        setPixel(x, height / 2, RGB(32, 32, 32));
    }
    
    // Draw waveform
    for (int x = 0; x < width; x++) {
        int y = waveBuffer[x];
        if (y >= 0 && y < height) {
            RGB color = waveColor;
            
            if (colorMode && fftMagnitudes) {
                // Reactive color based on frequency content at this position
                float intensity = 0.0f;
                int freqBin = (x * FFT_BINS) / width;
                if (freqBin < FFT_BINS) {
                    intensity = fftMagnitudes[freqBin] * sensitivity;
                    intensity = constrain(intensity, 0.0f, 1.0f);
                }
                
                // Color based on intensity
                if (intensity < 0.3f) {
                    color = RGB(0, 128 + intensity * 127, 255);
                } else if (intensity < 0.7f) {
                    color = RGB(0, 255, 255 - (intensity - 0.3f) * 255);
                } else {
                    color = RGB((intensity - 0.7f) * 255, 255, 0);
                }
            }
            
            // Draw the waveform point
            setPixel(x, y, color);
            
            // Add slight thickness for visibility
            if (y > 0) setPixel(x, y - 1, RGB(color.r/4, color.g/4, color.b/4));
            if (y < height - 1) setPixel(x, y + 1, RGB(color.r/4, color.g/4, color.b/4));
        }
    }
    
    // Add beat flash effect
    if (beatDetector && beatDetector->isAnyBeat()) {
        float intensity = beatDetector->getOverallIntensity();
        // Flash the border
        RGB flashColor = RGB(255 * intensity, 255 * intensity, 255 * intensity);
        for (int x = 0; x < width; x++) {
            setPixel(x, 0, flashColor);
            setPixel(x, height - 1, flashColor);
        }
        for (int y = 0; y < height; y++) {
            setPixel(0, y, flashColor);
            setPixel(width - 1, y, flashColor);
        }
    }
}

void Waveform::onButtonPress(uint8_t button) {
    if (button == BUTTON_UP_PIN) {
        // Toggle color mode
        colorMode = !colorMode;
    } else if (button == BUTTON_DOWN_PIN) {
        // Reset waveform
        reset();
    }
}