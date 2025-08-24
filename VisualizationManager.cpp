/**
 * @file VisualizationManager.cpp
 * @brief Visualization manager implementation
 */

#include "VisualizationManager.h"
#include "src/Visualization.h"
#include "src/SpectrumBars.h"
#include "src/PlasmaVortex.h"
#include "src/LorenzAttractor.h"
#include "src/MatrixRain.h"

VisualizationManager::VisualizationManager(Adafruit_Protomatter* m)
    : matrix(m),
      visualizations(nullptr),
      numVisualizations(0),
      currentVisualization(0),
      fftProcessor(nullptr),
      beatDetector(nullptr),
      transitioning(false),
      transitionStartTime(0),
      transitionDuration(500),
      nextVisualizationIndex(0),
      autoCycleEnabled(false),
      autoCycleInterval(30000),
      lastCycleTime(0),
      frameCount(0),
      fpsStartTime(0),
      currentFPS(0) {
    
    fftProcessor = new FFTProcessor();
    beatDetector = new BeatDetector();
}

VisualizationManager::~VisualizationManager() {
    if (visualizations) {
        for (uint8_t i = 0; i < numVisualizations; i++) {
            delete visualizations[i];
        }
        delete[] visualizations;
    }
    
    delete fftProcessor;
    delete beatDetector;
}

bool VisualizationManager::begin() {
    // Initialize audio processors
    if (!fftProcessor->begin()) {
        return false;
    }
    
    beatDetector->begin();
    
    // Create visualizations
    createVisualizations();
    
    // Initialize first visualization
    if (numVisualizations > 0 && visualizations[0]) {
        visualizations[0]->begin();
    }
    
    fpsStartTime = millis();
    lastCycleTime = millis();
    
    return true;
}

void VisualizationManager::createVisualizations() {
    // Create array of visualizations
    numVisualizations = 4;  // Starting with 4 implemented visualizations
    visualizations = new Visualization*[numVisualizations];
    
    // Create each visualization
    visualizations[0] = new SpectrumBars(matrix);
    visualizations[1] = new PlasmaVortex(matrix);
    visualizations[2] = new LorenzAttractor(matrix);
    visualizations[3] = new MatrixRain(matrix);
    
    // Additional visualizations can be added here as they're implemented:
    // visualizations[4] = new Waveform(matrix);
    // visualizations[5] = new VUMeter(matrix);
    // visualizations[6] = new Waterfall(matrix);
    // visualizations[7] = new ReactionDiffusion(matrix);
    // visualizations[8] = new JuliaSet(matrix);
    // visualizations[9] = new ParticleFlow(matrix);
    
    // Initialize all visualizations
    for (uint8_t i = 0; i < numVisualizations; i++) {
        if (visualizations[i]) {
            visualizations[i]->begin();
        }
    }
}

void VisualizationManager::update(const int16_t* audioSamples, size_t sampleCount) {
    // Process FFT
    if (fftProcessor && audioSamples && sampleCount >= 512) {
        fftProcessor->process(audioSamples, sampleCount);
        
        // Update beat detector with FFT magnitudes
        beatDetector->process(fftProcessor->getMagnitudes(), 256);
    }
    
    // Calculate audio level (RMS)
    float audioLevel = 0;
    if (audioSamples && sampleCount > 0) {
        float sum = 0;
        for (size_t i = 0; i < sampleCount; i++) {
            float sample = audioSamples[i] / 32768.0f;
            sum += sample * sample;
        }
        audioLevel = sqrtf(sum / sampleCount);
    }
    
    // Update beat detector
    beatDetector->update();
    
    // Update current visualization
    if (currentVisualization < numVisualizations && visualizations[currentVisualization]) {
        visualizations[currentVisualization]->update(
            fftProcessor->getMagnitudes(),
            fftProcessor->getBandMagnitudes(),
            beatDetector,
            audioLevel
        );
    }
    
    // Handle auto-cycle
    if (autoCycleEnabled && !transitioning) {
        uint32_t now = millis();
        if (now - lastCycleTime > autoCycleInterval) {
            nextVisualization();
            lastCycleTime = now;
        }
    }
    
    // Update transition if active
    if (transitioning) {
        updateTransition();
    }
    
    // Update performance stats
    updatePerformanceStats();
}

void VisualizationManager::render() {
    if (transitioning) {
        // During transition, could implement cross-fade or other effects
        // For now, just render the current visualization
        if (currentVisualization < numVisualizations && visualizations[currentVisualization]) {
            visualizations[currentVisualization]->render();
        }
    } else {
        // Normal rendering
        if (currentVisualization < numVisualizations && visualizations[currentVisualization]) {
            visualizations[currentVisualization]->render();
        }
    }
    
    // Show the display
    matrix->show();
    frameCount++;
}

void VisualizationManager::nextVisualization() {
    if (numVisualizations <= 1) return;
    
    nextVisualizationIndex = (currentVisualization + 1) % numVisualizations;
    
    // Start transition
    transitioning = true;
    transitionStartTime = millis();
    
    // Initialize next visualization
    if (visualizations[nextVisualizationIndex]) {
        visualizations[nextVisualizationIndex]->reset();
    }
}

void VisualizationManager::previousVisualization() {
    if (numVisualizations <= 1) return;
    
    nextVisualizationIndex = (currentVisualization == 0) ? numVisualizations - 1 : currentVisualization - 1;
    
    // Start transition
    transitioning = true;
    transitionStartTime = millis();
    
    // Initialize next visualization
    if (visualizations[nextVisualizationIndex]) {
        visualizations[nextVisualizationIndex]->reset();
    }
}

void VisualizationManager::setVisualization(uint8_t index) {
    if (index >= numVisualizations || index == currentVisualization) return;
    
    nextVisualizationIndex = index;
    
    // Start transition
    transitioning = true;
    transitionStartTime = millis();
    
    // Initialize next visualization
    if (visualizations[nextVisualizationIndex]) {
        visualizations[nextVisualizationIndex]->reset();
    }
}

const char* VisualizationManager::getCurrentName() const {
    if (currentVisualization < numVisualizations && visualizations[currentVisualization]) {
        return visualizations[currentVisualization]->getName();
    }
    return "Unknown";
}

void VisualizationManager::onButtonPress(uint8_t button) {
    // Pass to current visualization first
    if (currentVisualization < numVisualizations && visualizations[currentVisualization]) {
        visualizations[currentVisualization]->onButtonPress(button);
    }
    
    // Handle manager-level button presses
    if (button == BUTTON_UP_PIN) {
        // UP button cycles through visualizations
        nextVisualization();
    }
}

void VisualizationManager::setBrightness(float brightness) {
    // Set brightness for all visualizations
    for (uint8_t i = 0; i < numVisualizations; i++) {
        if (visualizations[i]) {
            visualizations[i]->setBrightness(brightness);
        }
    }
}

void VisualizationManager::setSensitivity(float sensitivity) {
    // Set sensitivity for all visualizations
    for (uint8_t i = 0; i < numVisualizations; i++) {
        if (visualizations[i]) {
            visualizations[i]->setSensitivity(sensitivity);
        }
    }
    
    // Also set for audio processors
    if (fftProcessor) {
        fftProcessor->setGain(sensitivity);
    }
    if (beatDetector) {
        beatDetector->setSensitivity(sensitivity);
    }
}

void VisualizationManager::setAutoCycle(bool enable, uint32_t intervalMs) {
    autoCycleEnabled = enable;
    autoCycleInterval = intervalMs;
    lastCycleTime = millis();
}

void VisualizationManager::updateTransition() {
    uint32_t now = millis();
    uint32_t elapsed = now - transitionStartTime;
    
    if (elapsed >= transitionDuration) {
        // Transition complete
        currentVisualization = nextVisualizationIndex;
        transitioning = false;
    }
    
    // Could implement fade effects here
    // float progress = elapsed / (float)transitionDuration;
}

void VisualizationManager::updatePerformanceStats() {
    uint32_t now = millis();
    uint32_t elapsed = now - fpsStartTime;
    
    if (elapsed >= 1000) {  // Update FPS every second
        currentFPS = (frameCount * 1000.0f) / elapsed;
        frameCount = 0;
        fpsStartTime = now;
        
        // Debug output
        Serial.print(F("FPS: "));
        Serial.print(currentFPS);
        Serial.print(F(" | Viz: "));
        Serial.println(getCurrentName());
    }
}