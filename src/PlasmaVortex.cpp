/**
 * @file PlasmaVortex.cpp
 * @brief Plasma vortex implementation
 */

#include "PlasmaVortex.h"
#include <math.h>

PlasmaVortex::PlasmaVortex(Adafruit_Protomatter* m)
    : Visualization(m),
      phase1(0), phase2(0), phase3(0),
      phaseSpeed1(0.02f), phaseSpeed2(0.03f), phaseSpeed3(0.01f),
      vortexX(width / 2.0f), vortexY(height / 2.0f),
      vortexTargetX(width / 2.0f), vortexTargetY(height / 2.0f),
      vortexRadius(5.0f),
      bassEnergy(0), midEnergy(0), trebleEnergy(0),
      paletteOffset(0) {
    
    plasmaBuffer = new uint8_t[width * height];
    generatePalette();
}

PlasmaVortex::~PlasmaVortex() {
    delete[] plasmaBuffer;
}

void PlasmaVortex::begin() {
    Visualization::begin();
    generatePalette();
}

void PlasmaVortex::reset() {
    Visualization::reset();
    phase1 = phase2 = phase3 = 0;
    vortexX = vortexTargetX = width / 2.0f;
    vortexY = vortexTargetY = height / 2.0f;
    memset(plasmaBuffer, 0, width * height);
}

void PlasmaVortex::generatePalette() {
    // Audio-reactive color palette - intensity based
    for (int i = 0; i < 256; i++) {
        float intensity = i / 255.0f;
        
        // Color transitions based on intensity (like spectrum analyzer)
        float r, g, b;
        if (intensity < 0.25f) {
            // Low: Deep blue to cyan
            r = 0;
            g = intensity * 4.0f * 0.5f;
            b = 0.8f + intensity * 0.8f;
        } else if (intensity < 0.5f) {
            // Mid-low: Cyan to green
            float t = (intensity - 0.25f) * 4.0f;
            r = 0;
            g = 0.5f + t * 0.5f;
            b = 0.8f - t * 0.8f;
        } else if (intensity < 0.75f) {
            // Mid-high: Green to yellow
            float t = (intensity - 0.5f) * 4.0f;
            r = t;
            g = 1.0f;
            b = 0;
        } else {
            // High: Yellow to red
            float t = (intensity - 0.75f) * 4.0f;
            r = 1.0f;
            g = 1.0f - t;
            b = 0;
        }
        
        palette[i] = RGB(
            constrain(r * 255, 0, 255),
            constrain(g * 255, 0, 255),
            constrain(b * 255, 0, 255)
        );
    }
}

float PlasmaVortex::calculatePlasma(float x, float y) {
    // REAL AUDIO-DRIVEN plasma - NO fake patterns
    
    // Get actual frequency data for this position
    int freqBin = constrain((x / (float)width) * FFT_BINS, 0, FFT_BINS - 1);
    float magnitude = (bandMagnitudes && freqBin < FFT_BINS) ? bandMagnitudes[freqBin] : 0.0f;
    
    // Distance from vortex center
    float dx = x - vortexX;
    float dy = y - vortexY;
    float dist = sqrtf(dx * dx + dy * dy);
    
    // Use FFT magnitude as base plasma value, modulated by distance
    float plasma = magnitude * sensitivity * 0.5f;
    
    // Add radial effect based on actual audio energy
    float radialEffect = (vortexRadius - dist) / vortexRadius;
    radialEffect = constrain(radialEffect, -1.0f, 1.0f);
    
    // Combine actual audio data with position
    plasma += radialEffect * audioLevel * 0.5f;
    
    // Add frequency-based rotation effect
    float angle = atan2f(dy, dx);
    int angleBin = constrain(((angle + PI) / (2 * PI)) * FFT_BINS, 0, FFT_BINS - 1);
    float angleMag = (fftMagnitudes && angleBin < FFT_BINS) ? fftMagnitudes[angleBin] : 0.0f;
    plasma += angleMag * 0.3f;
    
    // Normalize to 0-1 range using actual audio data
    return constrain(plasma, 0.0f, 1.0f);
}

void PlasmaVortex::updateVortexPosition() {
    // Move vortex based on dominant frequency
    if (fftMagnitudes && bandMagnitudes) {
        // Find dominant frequency band
        float maxMag = 0;
        int dominantBand = 0;
        
        for (int i = 0; i < FFT_BINS; i++) {
            if (bandMagnitudes[i] > maxMag) {
                maxMag = bandMagnitudes[i];
                dominantBand = i;
            }
        }
        
        // Map dominant band to position
        vortexTargetX = (dominantBand / (float)FFT_BINS) * width;
        vortexTargetY = height / 2.0f + sin(phase1 * 2) * height * 0.3f;
        
        // Add some randomness on beats
        if (beatDetector && beatDetector->isBeat(BEAT_BAND_BASS)) {
            vortexTargetX += (random(100) - 50) * 0.1f * width;
            vortexTargetY += (random(100) - 50) * 0.1f * height;
        }
    }
    
    // Smooth vortex movement
    vortexX += (vortexTargetX - vortexX) * 0.1f;
    vortexY += (vortexTargetY - vortexY) * 0.1f;
    
    // Update vortex radius based on audio level
    vortexRadius = 3.0f + audioLevel * 10.0f;
}

void PlasmaVortex::update(const float* fftMags, const float* bandMags,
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
    
    // Extract energy from frequency bands
    if (beatDetector) {
        bassEnergy = beatDetector->getEnergy(BEAT_BAND_BASS);
        midEnergy = beatDetector->getEnergy(BEAT_BAND_MID);
        trebleEnergy = beatDetector->getEnergy(BEAT_BAND_TREBLE);
    }
    
    // Update phase speeds based on audio
    phaseSpeed1 = 0.02f + bassEnergy * 0.05f;
    phaseSpeed2 = 0.03f + midEnergy * 0.04f;
    phaseSpeed3 = 0.01f + trebleEnergy * 0.06f;
    
    // Update phases
    phase1 += phaseSpeed1 * sensitivity;
    phase2 += phaseSpeed2 * sensitivity;
    phase3 += phaseSpeed3 * sensitivity;
    
    // Keep phases in reasonable range
    if (phase1 > TWO_PI) phase1 -= TWO_PI;
    if (phase2 > TWO_PI) phase2 -= TWO_PI;
    if (phase3 > TWO_PI) phase3 -= TWO_PI;
    
    // Update vortex position
    updateVortexPosition();
    
    // Rotate palette on beats
    if (beatDetector && beatDetector->isBeat(BEAT_BAND_MID)) {
        paletteOffset += 5;
    }
    paletteOffset = (paletteOffset + 1) % 256;
    
    // Calculate plasma values using REAL audio data only
    for (uint16_t y = 0; y < height; y++) {
        for (uint16_t x = 0; x < width; x++) {
            float plasma = calculatePlasma(x, y);
            uint8_t colorIndex = (uint8_t)(plasma * 255);
            plasmaBuffer[y * width + x] = colorIndex;
        }
    }
}

void PlasmaVortex::render() {
    // Render plasma buffer to display
    for (uint16_t y = 0; y < height; y++) {
        for (uint16_t x = 0; x < width; x++) {
            uint8_t colorIndex = plasmaBuffer[y * width + x];
            
            // Apply palette rotation
            colorIndex = (colorIndex + paletteOffset) % 256;
            
            // Get color from palette
            RGB color = palette[colorIndex];
            
            // Apply brightness based on distance from vortex (creates depth)
            float dx = x - vortexX;
            float dy = y - vortexY;
            float dist = sqrtf(dx * dx + dy * dy);
            float brightness = 1.0f - (dist / (width * 0.7f));
            brightness = constrain(brightness, 0.3f, 1.0f);
            
            // Apply audio reactive brightness
            brightness *= (0.7f + audioLevel * 0.3f);
            
            // Set pixel with adjusted brightness
            setPixel(x, y, RGB(
                color.r * brightness,
                color.g * brightness,
                color.b * brightness
            ));
        }
    }
    
    // Draw vortex center highlight
    if (beatDetector && beatDetector->isAnyBeat()) {
        float intensity = beatDetector->getOverallIntensity();
        
        // Draw bright spot at vortex center
        for (int dy = -2; dy <= 2; dy++) {
            for (int dx = -2; dx <= 2; dx++) {
                int x = vortexX + dx;
                int y = vortexY + dy;
                if (x >= 0 && x < width && y >= 0 && y < height) {
                    float dist = sqrtf(dx * dx + dy * dy);
                    float bright = (1.0f - dist / 3.0f) * intensity;
                    if (bright > 0) {
                        setPixel(x, y, RGB(255 * bright, 255 * bright, 255 * bright));
                    }
                }
            }
        }
    }
}

void PlasmaVortex::onButtonPress(uint8_t button) {
    if (button == BUTTON_UP_PIN) {
        // Regenerate palette
        generatePalette();
    } else if (button == BUTTON_DOWN_PIN) {
        // Reset vortex to center
        vortexX = vortexTargetX = width / 2.0f;
        vortexY = vortexTargetY = height / 2.0f;
    }
}