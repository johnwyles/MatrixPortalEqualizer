/**
 * @file PlasmaVortex.h
 * @brief Audio-reactive plasma effect with vortex center
 */

#ifndef PLASMA_VORTEX_H
#define PLASMA_VORTEX_H

#include "Visualization.h"

class PlasmaVortex : public Visualization {
private:
    // Plasma parameters
    float phase1, phase2, phase3;
    float phaseSpeed1, phaseSpeed2, phaseSpeed3;
    
    // Vortex center
    float vortexX, vortexY;
    float vortexTargetX, vortexTargetY;
    float vortexRadius;
    
    // Audio modulation
    float bassEnergy;
    float midEnergy;
    float trebleEnergy;
    
    // Color palette
    RGB palette[256];
    uint8_t paletteOffset;
    
    // Plasma buffer for smooth animation
    uint8_t* plasmaBuffer;
    
    // Helper methods
    void generatePalette();
    float calculatePlasma(float x, float y);
    void updateVortexPosition();
    
public:
    PlasmaVortex(Adafruit_Protomatter* m);
    ~PlasmaVortex();
    
    void begin() override;
    void reset() override;
    void update(const float* fftMags, const float* bandMags, 
               const BeatDetector* beat, float level) override;
    void render() override;
    
    const char* getName() const override { return "Plasma Vortex"; }
    
    void onButtonPress(uint8_t button) override;
};

#endif // PLASMA_VORTEX_H