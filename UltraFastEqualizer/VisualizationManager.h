/**
 * @file VisualizationManager.h
 * @brief Manages all visualizations and transitions
 */

#ifndef VISUALIZATION_MANAGER_H
#define VISUALIZATION_MANAGER_H

#include <Arduino.h>
#include <Adafruit_Protomatter.h>
#include "Config.h"
#include "FFTProcessor.h"
#include "BeatDetector.h"

// Forward declarations
class Visualization;

class VisualizationManager {
private:
    // Display
    Adafruit_Protomatter* matrix;
    
    // Visualizations array
    Visualization** visualizations;
    uint8_t numVisualizations;
    uint8_t currentVisualization;
    
    // Audio processors
    FFTProcessor* fftProcessor;
    BeatDetector* beatDetector;
    
    // Transition effect
    bool transitioning;
    uint32_t transitionStartTime;
    uint32_t transitionDuration;
    uint8_t nextVisualizationIndex;
    
    // Auto-cycle mode
    bool autoCycleEnabled;
    uint32_t autoCycleInterval;
    uint32_t lastCycleTime;
    
    // Performance monitoring
    uint32_t frameCount;
    uint32_t fpsStartTime;
    float currentFPS;
    
public:
    VisualizationManager(Adafruit_Protomatter* m);
    ~VisualizationManager();
    
    // Initialize manager
    bool begin();
    
    // Process audio and update current visualization
    void update(const int16_t* audioSamples, size_t sampleCount);
    
    // Render current visualization
    void render();
    
    // Switch visualizations
    void nextVisualization();
    void previousVisualization();
    void setVisualization(uint8_t index);
    
    // Get current visualization info
    uint8_t getCurrentIndex() const { return currentVisualization; }
    const char* getCurrentName() const;
    uint8_t getVisualizationCount() const { return numVisualizations; }
    
    // Handle button input
    void onButtonPress(uint8_t button);
    
    // Configuration
    void setBrightness(float brightness);
    void setSensitivity(float sensitivity);
    void setAutoCycle(bool enable, uint32_t intervalMs = 30000);
    
    // Performance
    float getFPS() const { return currentFPS; }
    
private:
    void createVisualizations();
    void updateTransition();
    void updatePerformanceStats();
};

#endif // VISUALIZATION_MANAGER_H