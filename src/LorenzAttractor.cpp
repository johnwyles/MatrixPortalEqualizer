/**
 * @file LorenzAttractor.cpp
 * @brief Lorenz attractor implementation
 */

#include "LorenzAttractor.h"
#include <math.h>

LorenzAttractor::LorenzAttractor(Adafruit_Protomatter* m)
    : Visualization(m),
      sigma(10.0f), rho(28.0f), beta(8.0f / 3.0f),
      targetSigma(10.0f), targetRho(28.0f),
      rotationX(0), rotationY(0), rotationZ(0),
      rotationSpeedX(0.01f), rotationSpeedY(0.02f), rotationSpeedZ(0.005f),
      scale(0.7f),
      centerX(width / 2.0f), centerY(height / 2.0f),
      zOffset(30.0f) {
    
    trailBuffer = new uint8_t[width * height];
    memset(trailBuffer, 0, width * height);
    
    // Initialize particles with slight variations
    for (int i = 0; i < NUM_PARTICLES; i++) {
        particles[i].x = 0.1f + (random(100) - 50) * 0.001f;
        particles[i].y = 0.1f + (random(100) - 50) * 0.001f;
        particles[i].z = 0.1f + (random(100) - 50) * 0.001f;
        particles[i].vx = particles[i].vy = particles[i].vz = 0;
        
        // Different colors for each particle
        float hue = (i / (float)NUM_PARTICLES) * 360.0f;
        particles[i].color = RGB::fromHSV(hue, 0.8f, 1.0f);
        
        particles[i].trailIndex = 0;
        memset(particles[i].trail, 0, sizeof(particles[i].trail));
    }
}

LorenzAttractor::~LorenzAttractor() {
    delete[] trailBuffer;
}

void LorenzAttractor::begin() {
    Visualization::begin();
}

void LorenzAttractor::reset() {
    Visualization::reset();
    
    // Reset particles
    for (int i = 0; i < NUM_PARTICLES; i++) {
        particles[i].x = 0.1f + (random(100) - 50) * 0.001f;
        particles[i].y = 0.1f + (random(100) - 50) * 0.001f;
        particles[i].z = 0.1f + (random(100) - 50) * 0.001f;
        particles[i].vx = particles[i].vy = particles[i].vz = 0;
        particles[i].trailIndex = 0;
        memset(particles[i].trail, 0, sizeof(particles[i].trail));
    }
    
    memset(trailBuffer, 0, width * height);
}

void LorenzAttractor::updateParticle(Particle3D& p, float dt) {
    // REAL AUDIO-DRIVEN attractor - use FFT data to drive particle motion
    
    // Get audio data for this particle's frequency band
    int particleIndex = (&p - particles);
    int freqBin = constrain((particleIndex * FFT_BINS) / NUM_PARTICLES, 0, FFT_BINS - 1);
    
    float magnitude = 0.0f;
    if (fftMagnitudes && freqBin < FFT_BINS) {
        magnitude = fftMagnitudes[freqBin] * sensitivity * 10.0f;
    }
    
    // Use audio magnitude to drive movement instead of chaos equations
    float audioX = magnitude * cos(particleIndex * 2.0f * PI / NUM_PARTICLES);
    float audioY = magnitude * sin(particleIndex * 2.0f * PI / NUM_PARTICLES);
    float audioZ = magnitude * 0.5f;
    
    // Update position based on REAL audio data
    p.x += audioX * dt * 2.0f;
    p.y += audioY * dt * 2.0f;
    p.z += audioZ * dt;
    
    // Apply damping to prevent runaway
    p.x *= 0.98f;
    p.y *= 0.98f;
    p.z *= 0.95f;
    
    // Store velocity for motion blur
    p.vx = audioX;
    p.vy = audioY;
    p.vz = audioZ;
    
    // Add to trail
    p.trail[p.trailIndex][0] = p.x;
    p.trail[p.trailIndex][1] = p.y;
    p.trail[p.trailIndex][2] = p.z;
    p.trailIndex = (p.trailIndex + 1) % 16;
}

void LorenzAttractor::project3Dto2D(float x3d, float y3d, float z3d, float& x2d, float& y2d) {
    // Apply 3D rotation
    float cosX = cos(rotationX);
    float sinX = sin(rotationX);
    float cosY = cos(rotationY);
    float sinY = sin(rotationY);
    float cosZ = cos(rotationZ);
    float sinZ = sin(rotationZ);
    
    // Rotate around X axis
    float y1 = y3d * cosX - z3d * sinX;
    float z1 = y3d * sinX + z3d * cosX;
    
    // Rotate around Y axis
    float x2 = x3d * cosY + z1 * sinY;
    float z2 = -x3d * sinY + z1 * cosY;
    
    // Rotate around Z axis
    float x3 = x2 * cosZ - y1 * sinZ;
    float y3 = x2 * sinZ + y1 * cosZ;
    
    // Perspective projection
    float perspective = 1.0f / (1.0f + (z2 + zOffset) * 0.01f);
    
    // Project to 2D
    x2d = centerX + x3 * scale * perspective;
    y2d = centerY + y3 * scale * perspective;
}

RGB LorenzAttractor::depthColor(float z, const RGB& baseColor) {
    // Adjust brightness based on Z depth
    float depthFactor = 1.0f - (z + 30.0f) / 60.0f;
    depthFactor = constrain(depthFactor, 0.2f, 1.0f);
    
    return RGB(
        baseColor.r * depthFactor,
        baseColor.g * depthFactor,
        baseColor.b * depthFactor
    );
}

void LorenzAttractor::update(const float* fftMags, const float* bandMags,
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
    
    // Use REAL audio data to modulate display parameters
    if (beatDetector) {
        float bassEnergy = beatDetector->getEnergy(BEAT_BAND_BASS);
        float midEnergy = beatDetector->getEnergy(BEAT_BAND_MID);
        float trebleEnergy = beatDetector->getEnergy(BEAT_BAND_TREBLE);
        
        // Use audio to control rotation - NO fake parameters
        rotationSpeedX = bassEnergy * 0.05f;
        rotationSpeedY = midEnergy * 0.04f;
        rotationSpeedZ = trebleEnergy * 0.03f;
        
        // Scale particles based on overall audio level
        scale = 0.5f + audioLevel * 1.0f;
        
        // On beat, reset particles to center for burst effect
        if (beatDetector->isBeat(BEAT_BAND_BASS)) {
            for (int i = 0; i < NUM_PARTICLES; i++) {
                particles[i].x *= 0.5f; // Pull toward center
                particles[i].y *= 0.5f;
                particles[i].z *= 0.5f;
            }
        }
    }
    
    // No fake parameter smoothing - use real audio directly
    
    // Update rotation
    rotationX += rotationSpeedX * sensitivity;
    rotationY += rotationSpeedY * sensitivity;
    rotationZ += rotationSpeedZ * sensitivity;
    
    // Update particles
    float dt = 0.01f;  // Time step for integration
    for (int i = 0; i < NUM_PARTICLES; i++) {
        updateParticle(particles[i], dt);
    }
    
    // Fade trail buffer
    for (int i = 0; i < width * height; i++) {
        if (trailBuffer[i] > 0) {
            trailBuffer[i] = trailBuffer[i] * 0.9f;
        }
    }
}

void LorenzAttractor::render() {
    // Clear with trail fade
    for (uint16_t y = 0; y < height; y++) {
        for (uint16_t x = 0; x < width; x++) {
            uint8_t trail = trailBuffer[y * width + x];
            if (trail > 0) {
                // Draw fading trail
                uint8_t fade = trail / 4;
                setPixel(x, y, RGB(fade, fade, fade));
            } else {
                setPixel(x, y, RGB(0, 0, 0));
            }
        }
    }
    
    // Draw particles and trails
    for (int i = 0; i < NUM_PARTICLES; i++) {
        Particle3D& p = particles[i];
        
        // Draw trail
        for (int t = 0; t < 16; t++) {
            int trailIdx = (p.trailIndex + t) % 16;
            float x2d, y2d;
            project3Dto2D(p.trail[trailIdx][0], p.trail[trailIdx][1], 
                         p.trail[trailIdx][2], x2d, y2d);
            
            if (x2d >= 0 && x2d < width && y2d >= 0 && y2d < height) {
                float trailBrightness = (t / 16.0f) * 0.5f;
                RGB trailColor = depthColor(p.trail[trailIdx][2], p.color);
                
                setPixelAA(x2d, y2d, RGB(
                    trailColor.r * trailBrightness,
                    trailColor.g * trailBrightness,
                    trailColor.b * trailBrightness
                ));
                
                // Update trail buffer
                int bufIdx = (int)y2d * width + (int)x2d;
                if (bufIdx >= 0 && bufIdx < width * height) {
                    trailBuffer[bufIdx] = min(255, trailBuffer[bufIdx] + 50);
                }
            }
        }
        
        // Draw particle
        float x2d, y2d;
        project3Dto2D(p.x, p.y, p.z, x2d, y2d);
        
        if (x2d >= 0 && x2d < width && y2d >= 0 && y2d < height) {
            // Calculate velocity-based brightness
            float velocity = sqrtf(p.vx * p.vx + p.vy * p.vy + p.vz * p.vz);
            float velocityBrightness = min(1.0f, velocity * 0.05f);
            
            RGB particleColor = depthColor(p.z, p.color);
            
            // Draw particle with glow
            for (int dy = -1; dy <= 1; dy++) {
                for (int dx = -1; dx <= 1; dx++) {
                    float dist = sqrtf(dx * dx + dy * dy);
                    float glow = (1.0f - dist / 2.0f) * velocityBrightness;
                    
                    if (glow > 0) {
                        setPixel(x2d + dx, y2d + dy, RGB(
                            particleColor.r * glow,
                            particleColor.g * glow,
                            particleColor.b * glow
                        ));
                    }
                }
            }
        }
    }
    
    // Add beat flash
    if (beatDetector && beatDetector->isAnyBeat()) {
        float intensity = beatDetector->getOverallIntensity() * 0.3f;
        
        // Flash corners
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                setPixel(i, j, RGB(255 * intensity, 255 * intensity, 255 * intensity));
                setPixel(width - 1 - i, j, RGB(255 * intensity, 255 * intensity, 255 * intensity));
                setPixel(i, height - 1 - j, RGB(255 * intensity, 255 * intensity, 255 * intensity));
                setPixel(width - 1 - i, height - 1 - j, RGB(255 * intensity, 255 * intensity, 255 * intensity));
            }
        }
    }
}

void LorenzAttractor::onButtonPress(uint8_t button) {
    if (button == BUTTON_UP_PIN) {
        // Reset particles with new random positions
        reset();
    } else if (button == BUTTON_DOWN_PIN) {
        // Change color scheme
        for (int i = 0; i < NUM_PARTICLES; i++) {
            float hue = random(360);
            particles[i].color = RGB::fromHSV(hue, 0.8f, 1.0f);
        }
    }
}