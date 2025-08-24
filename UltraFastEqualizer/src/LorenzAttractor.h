/**
 * @file LorenzAttractor.h
 * @brief 3D Lorenz strange attractor projected to 2D
 */

#ifndef LORENZ_ATTRACTOR_H
#define LORENZ_ATTRACTOR_H

#include "Visualization.h"

struct Particle3D {
    float x, y, z;
    float vx, vy, vz;
    RGB color;
    float trail[16][3];  // Trail history
    uint8_t trailIndex;
};

class LorenzAttractor : public Visualization {
private:
    // Lorenz parameters
    float sigma;    // Typically 10
    float rho;      // Typically 28
    float beta;     // Typically 8/3
    
    // Audio-modulated parameters
    float targetSigma, targetRho;
    
    // Particles
    static constexpr uint8_t NUM_PARTICLES = 16;
    Particle3D particles[NUM_PARTICLES];
    
    // 3D rotation
    float rotationX, rotationY, rotationZ;
    float rotationSpeedX, rotationSpeedY, rotationSpeedZ;
    
    // Projection parameters
    float scale;
    float centerX, centerY;
    float zOffset;
    
    // Trail effect
    uint8_t* trailBuffer;
    
    // Helper methods
    void updateParticle(Particle3D& p, float dt);
    void project3Dto2D(float x3d, float y3d, float z3d, float& x2d, float& y2d);
    RGB depthColor(float z, const RGB& baseColor);
    
public:
    LorenzAttractor(Adafruit_Protomatter* m);
    ~LorenzAttractor();
    
    void begin() override;
    void reset() override;
    void update(const float* fftMags, const float* bandMags, 
               const BeatDetector* beat, float level) override;
    void render() override;
    
    const char* getName() const override { return "Lorenz Attractor"; }
    
    void onButtonPress(uint8_t button) override;
};

#endif // LORENZ_ATTRACTOR_H