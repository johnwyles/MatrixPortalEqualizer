/**
 * @file MatrixRain.cpp
 * @brief Matrix rain implementation
 */

#include "MatrixRain.h"
#include <math.h>

MatrixRain::MatrixRain(Adafruit_Protomatter* m)
    : Visualization(m),
      spawnRate(0.3f),
      baseSpeed(0.5f),
      speedVariation(0.3f),
      primaryColor(0, 255, 70),   // Matrix green
      headColor(200, 255, 200),   // Bright green-white
      classicMode(true) {
    
    numColumns = width;
    drops = new RainDrop[numColumns];
    charBuffer = new uint8_t[width * height];
    brightnessBuffer = new uint8_t[width * height];
    
    // Initialize drops
    for (uint8_t i = 0; i < numColumns; i++) {
        drops[i].active = false;
        drops[i].y = 0;
        drops[i].speed = 0.5f;
        drops[i].brightness = 0;
        drops[i].character = 0;
    }
    
    memset(charBuffer, 0, width * height);
    memset(brightnessBuffer, 0, width * height);
}

MatrixRain::~MatrixRain() {
    delete[] drops;
    delete[] charBuffer;
    delete[] brightnessBuffer;
}

void MatrixRain::begin() {
    Visualization::begin();
    
    // Start with some drops
    for (uint8_t i = 0; i < numColumns / 3; i++) {
        spawnDrop(random(numColumns));
    }
}

void MatrixRain::reset() {
    Visualization::reset();
    
    for (uint8_t i = 0; i < numColumns; i++) {
        drops[i].active = false;
    }
    
    memset(charBuffer, 0, width * height);
    memset(brightnessBuffer, 0, width * height);
}

uint8_t MatrixRain::getRandomChar() {
    // Return random "matrix" character (simplified to patterns)
    // In real implementation, could use actual Japanese characters
    return random(256);
}

void MatrixRain::spawnDrop(uint8_t column) {
    if (column >= numColumns) return;
    
    // Use REAL audio data to determine drop properties
    float magnitude = 0.0f;
    if (fftMagnitudes && column < FFT_BINS) {
        magnitude = fftMagnitudes[column] * sensitivity;
    }
    
    drops[column].y = 0;
    // Speed based on actual frequency magnitude
    drops[column].speed = 0.2f + magnitude * 2.0f;
    // Brightness based on audio intensity
    drops[column].brightness = constrain(100 + magnitude * 400, 50, 255);
    drops[column].character = getRandomChar();
    drops[column].active = true;
}

void MatrixRain::updateColumn(uint8_t col) {
    if (col >= numColumns) return;
    
    RainDrop& drop = drops[col];
    
    if (!drop.active) return;
    
    // Move drop down
    drop.y += drop.speed;
    
    // Add character at current position
    int y = (int)drop.y;
    if (y >= 0 && y < height) {
        int idx = y * width + col;
        charBuffer[idx] = drop.character;
        brightnessBuffer[idx] = drop.brightness;
        
        // Add bright head
        if (y > 0) {
            int headIdx = (y - 1) * width + col;
            brightnessBuffer[headIdx] = 255;
        }
    }
    
    // Randomly change character
    if (random(100) < 10) {
        drop.character = getRandomChar();
    }
    
    // Check if drop has fallen off screen
    if (drop.y >= height + 10) {
        drop.active = false;
    }
}

void MatrixRain::update(const float* fftMags, const float* bandMags,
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
    
    // Use REAL audio data to control spawning - NO fake patterns
    if (beatDetector) {
        float bassEnergy = beatDetector->getEnergy(BEAT_BAND_BASS);
        float midEnergy = beatDetector->getEnergy(BEAT_BAND_MID);
        float trebleEnergy = beatDetector->getEnergy(BEAT_BAND_TREBLE);
        
        // Spawn drops based on actual frequency bins with significant energy
        if (fftMagnitudes) {
            for (int i = 0; i < numColumns && i < FFT_BINS; i++) {
                if (fftMagnitudes[i] > 0.3f && !drops[i].active) {
                    if (random(100) < fftMagnitudes[i] * 50.0f) {
                        spawnDrop(i);
                    }
                }
            }
        }
        
        // Additional burst on strong beats
        if (beatDetector->isBeat(BEAT_BAND_BASS) && bassEnergy > 0.7f) {
            // Spawn drops in highest magnitude bins
            for (int i = 0; i < 5; i++) {
                int bestBin = 0;
                float maxMag = 0;
                for (int j = 0; j < FFT_BINS && j < numColumns; j++) {
                    if (fftMagnitudes[j] > maxMag && !drops[j].active) {
                        maxMag = fftMagnitudes[j];
                        bestBin = j;
                    }
                }
                if (maxMag > 0.2f) {
                    spawnDrop(bestBin);
                }
            }
        }
    }
    
    // Fade all brightness values
    for (int i = 0; i < width * height; i++) {
        if (brightnessBuffer[i] > 0) {
            brightnessBuffer[i] = brightnessBuffer[i] * 0.92f;
            if (brightnessBuffer[i] < 10) {
                brightnessBuffer[i] = 0;
                charBuffer[i] = 0;
            }
        }
    }
    
    // Update existing drops
    for (uint8_t col = 0; col < numColumns; col++) {
        updateColumn(col);
    }
    
    // No random spawning - only spawn based on actual audio data above
    
    // On beat, randomly change some characters (glitch effect)
    if (beatDetector && beatDetector->isBeat(BEAT_BAND_TREBLE)) {
        int glitches = random(5, 20);
        for (int i = 0; i < glitches; i++) {
            int idx = random(width * height);
            if (brightnessBuffer[idx] > 50) {
                charBuffer[idx] = getRandomChar();
                brightnessBuffer[idx] = min(255, brightnessBuffer[idx] + 100);
            }
        }
    }
}

void MatrixRain::render() {
    clear();
    
    for (uint16_t y = 0; y < height; y++) {
        for (uint16_t x = 0; x < width; x++) {
            int idx = y * width + x;
            uint8_t brightness = brightnessBuffer[idx];
            
            if (brightness > 0) {
                RGB color;
                
                if (classicMode) {
                    // Classic Matrix green with phosphor glow
                    if (brightness > 200) {
                        // Bright head - almost white
                        color = RGB::blend(primaryColor, headColor, (brightness - 200) / 55.0f);
                    } else {
                        // Green fade
                        float factor = brightness / 255.0f;
                        color = RGB(
                            primaryColor.r * factor * 0.3f,  // Slight red for warmth
                            primaryColor.g * factor,
                            primaryColor.b * factor * 0.7f   // Slight blue for depth
                        );
                    }
                } else {
                    // Rainbow mode based on character value
                    float hue = (charBuffer[idx] / 255.0f) * 360.0f;
                    float saturation = 0.8f;
                    float value = brightness / 255.0f;
                    color = RGB::fromHSV(hue, saturation, value);
                }
                
                // Add slight variation based on character
                uint8_t charVal = charBuffer[idx];
                if ((charVal & 0x03) == 0) {
                    // Some characters are brighter
                    color.r = min(255, color.r * 1.2f);
                    color.g = min(255, color.g * 1.2f);
                    color.b = min(255, color.b * 1.2f);
                }
                
                setPixel(x, y, color);
            }
        }
    }
    
    // Add audio level indicator as horizontal line at bottom
    if (audioLevel > 0.1f) {
        int barWidth = width * audioLevel;
        RGB barColor = classicMode ? primaryColor : RGB::fromHSV(audioLevel * 360, 1.0f, 0.5f);
        
        for (int x = 0; x < barWidth; x++) {
            setPixel(x, height - 1, RGB(
                barColor.r * 0.5f,
                barColor.g * 0.5f,
                barColor.b * 0.5f
            ));
        }
    }
}

void MatrixRain::onButtonPress(uint8_t button) {
    if (button == BUTTON_UP_PIN) {
        // Toggle classic/rainbow mode
        classicMode = !classicMode;
        
        if (!classicMode) {
            // Set rainbow colors
            primaryColor = RGB(100, 200, 255);
            headColor = RGB(255, 255, 255);
        } else {
            // Back to Matrix green
            primaryColor = RGB(0, 255, 70);
            headColor = RGB(200, 255, 200);
        }
    } else if (button == BUTTON_DOWN_PIN) {
        // Clear and respawn
        reset();
        for (uint8_t i = 0; i < numColumns / 2; i++) {
            spawnDrop(random(numColumns));
        }
    }
}