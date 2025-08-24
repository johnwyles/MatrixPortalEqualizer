/**
 * @file UltraFastEqualizer.ino
 * @brief Ultra-fast Matrix Portal M4 Audio Spectrum Analyzer
 * 
 * Achieves <50ms latency using either:
 * - Phase 1: Direct ADC microphone input with on-chip FFT
 * - Phase 2: Optimized serial protocol with pre-computed FFT bins
 * 
 * Switch between modes using #define ULTRA_FAST_MODE
 */

#include "Config.h"
#include "Settings.h"
#include "Display.h"
#include "ButtonHandler.h"
#include "NeoPixelController.h"
#include "VisualizationManager.h"

// Ultra-fast mode selection - Phase 2 only for now
#define ULTRA_FAST_MODE 2  // 2 = Optimized serial protocol

#include "src/UltraFastReceiver.h"

// ============================================================================
// Global Objects
// ============================================================================

Display display;
ButtonHandler buttons;
NeoPixelController neoPixel(NEOPIXEL_PIN, NEOPIXEL_COUNT);
VisualizationManager* vizManager = nullptr;

// Audio processing variables
float frequencyBands[16];  // 16 frequency bands for ultra-fast processing
float audioLevel = 0.0f;
float peakLevel = 0.0f;
uint32_t lastAudioUpdate = 0;

// Visualization variables
uint8_t currentMode = 0;
float* barHeights = nullptr;
float* barVelocities = nullptr;
float* peakHeights = nullptr;
uint32_t* peakTimers = nullptr;
uint8_t numBands = 16;  // Fixed to 16 for ultra-fast mode

// Performance timing
uint32_t lastFrameTime = 0;
uint32_t frameCount = 0;
float currentFPS = 0.0f;
uint32_t fpsUpdateTime = 0;

// Latency measurement
uint32_t audioProcessTime = 0;
uint32_t visualizationTime = 0;
uint32_t totalLatency = 0;

// ============================================================================
// Setup Function
// ============================================================================

void setup() {
    // Initialize serial for debugging
    Serial.begin(115200);
    while (!Serial && millis() < 3000);  // Wait up to 3 seconds
    
    Serial.println(F("Matrix Portal Ultra-Fast Audio Visualizer"));
    Serial.println(F("Mode: Optimized Serial Protocol"));
    
    // Initialize settings
    settings.begin();
    currentMode = settings.getVisualizationMode();
    
    // Initialize display
    if (!display.begin()) {
        Serial.println(F("Display initialization failed!"));
        errorBlink(COLOR_RED);
        while (1) delay(100);
    }
    display.setBrightness(settings.getBrightness());
    
    // Allocate visualization arrays for 16 bands
    barHeights = new float[numBands];
    barVelocities = new float[numBands];
    peakHeights = new float[numBands];
    peakTimers = new uint32_t[numBands];
    
    // Initialize arrays
    for (uint8_t i = 0; i < numBands; i++) {
        barHeights[i] = 0.0f;
        barVelocities[i] = 0.0f;
        peakHeights[i] = 0.0f;
        peakTimers[i] = 0;
    }
    
    // Initialize NeoPixel
    if (neoPixel.begin()) {
        neoPixel.setBrightness(settings.getBrightness());
        neoPixel.setColor(0, 255, 0);  // Green for ready
    }
    
    // Initialize buttons
    buttons.begin();
    
    // Initialize Visualization Manager with ultra-fast settings
    vizManager = new VisualizationManager(display.getMatrix());
    if (!vizManager->begin()) {
        Serial.println(F("VisualizationManager initialization failed!"));
        errorBlink(COLOR_RED);
        while (1) delay(100);
    }
    vizManager->setBrightness(settings.getBrightness() / 255.0f);
    vizManager->setSensitivity(1.0f);  // Maximum sensitivity for ultra-fast response
    
    // Initialize UltraFastReceiver for optimized serial protocol
    Serial.println(F("Initializing UltraFastReceiver..."));
    if (!ultraReceiver.begin()) {
        Serial.println(F("Serial audio receiver initialization failed!"));
        errorBlink(COLOR_ORANGE);
    } else {
        Serial.println(F("Serial audio receiver initialized"));
        Serial.println(F("Waiting for Python audio streamer connection..."));
        ultraReceiver.setDebugOutput(true);
    }
    
    // Display startup animation
    startupAnimation();
    
    Serial.println(F("Setup complete - Ultra-fast mode active!"));
    Serial.println(F("Target latency: <50ms"));
    Serial.println();
    
    lastFrameTime = micros();
    fpsUpdateTime = millis();
}

// ============================================================================
// Main Loop - Optimized for minimal latency
// ============================================================================

void loop() {
    uint32_t loopStart = micros();
    
    // Process audio data - Optimized serial protocol mode
    bool hasNewAudio = false;
    
    // Process incoming packets
    ultraReceiver.update();
    
    if (ultraReceiver.hasNewData()) {
        uint32_t audioStart = micros();
        
        // Get frequency bands from received packet
        hasNewAudio = ultraReceiver.getFrequencyBands(frequencyBands, numBands);
        if (hasNewAudio) {
            audioLevel = ultraReceiver.getAudioLevel();
            peakLevel = ultraReceiver.getPeakLevel();
            lastAudioUpdate = millis();
        }
        
        audioProcessTime = micros() - audioStart;
    }
    
    // Update button states
    buttons.update();
    handleButtonEvents();
    
    // Process visualization with new audio data
    if (hasNewAudio || (millis() - lastAudioUpdate < 50)) {  // Continue for 50ms after last audio
        uint32_t vizStart = micros();
        
        // Update bar physics for all bands
        for (uint8_t i = 0; i < numBands; i++) {
            float bandLevel = hasNewAudio ? frequencyBands[i] : barHeights[i] * 0.95f;  // Fade if no new data
            updateBarPhysics(i, bandLevel);
        }
        
        // Update visualization manager
        if (vizManager) {
            // Convert frequency bands to format expected by visualization manager
            static int16_t audioSamples[256];  // Dummy array for compatibility
            
            if (hasNewAudio) {
                // Create pseudo-audio samples from frequency bands for compatibility
                for (int i = 0; i < 256; i++) {
                    int bandIndex = (i * numBands) / 256;
                    audioSamples[i] = (int16_t)(frequencyBands[bandIndex] * 16384);
                }
                vizManager->update(audioSamples, 256);
            } else {
                vizManager->update(nullptr, 0);  // Fade mode
            }
            
            vizManager->render();
        }
        
        visualizationTime = micros() - vizStart;
    }
    
    // Update NeoPixel
    updateNeoPixel();
    
    // Update frame timing
    updateFrameTiming();
    
    // Calculate total loop latency
    totalLatency = micros() - loopStart;
    
    // Print performance stats periodically
    static uint32_t lastStatsTime = 0;
    if (millis() - lastStatsTime > 2000) {  // Every 2 seconds
        printPerformanceStats();
        lastStatsTime = millis();
    }
    
    // Save settings if modified
    if (settings.isModified() && millis() % 5000 < 10) {
        settings.save();
    }
}

// ============================================================================
// Performance Monitoring
// ============================================================================

void printPerformanceStats() {
    Serial.print(F("Serial Mode - Pkts: "));
    Serial.print(ultraReceiver.getPacketsReceived());
    Serial.print(F(" | Drops: "));
    Serial.print(ultraReceiver.getDropRate(), 1);
    Serial.print(F("% | Latency: "));
    Serial.print(ultraReceiver.getAverageLatency() / 1000.0f, 1);
    Serial.print(F("ms | Connected: "));
    Serial.print(ultraReceiver.isConnected() ? F("YES") : F("NO"));
    
    Serial.print(F(" | FPS: "));
    Serial.print(currentFPS, 1);
    Serial.print(F(" | Audio: "));
    Serial.print(audioProcessTime);
    Serial.print(F("μs | Viz: "));
    Serial.print(visualizationTime);
    Serial.print(F("μs | Total: "));
    Serial.print(totalLatency);
    Serial.println(F("μs"));
}

// ============================================================================
// Bar Physics (Optimized)
// ============================================================================

void updateBarPhysics(uint8_t band, float targetHeight) {
    float& height = barHeights[band];
    float& velocity = barVelocities[band];
    float& peak = peakHeights[band];
    uint32_t& peakTimer = peakTimers[band];
    
    // Ultra-fast response mode - simplified physics
    if (targetHeight > height) {
        height = targetHeight;  // Instant rise
        velocity = 0;
    } else {
        height *= 0.88f;  // Fast decay for responsiveness
    }
    
    // Update peak
    if (height > peak) {
        peak = height;
        peakTimer = millis();
    } else if (millis() - peakTimer > 500) {  // 500ms peak hold
        peak *= 0.92f;
    }
}

// ============================================================================
// NeoPixel Updates (Optimized)
// ============================================================================

void updateNeoPixel() {
    // Ultra-fast NeoPixel updates - show audio activity
    uint32_t color = 0;
    
    if (audioLevel > 0.1f) {
        // Show audio level as brightness
        uint8_t brightness = (uint8_t)(audioLevel * 255);
        color = Display::Color(0, brightness, 0);  // Green for activity
        
        // Flash red on peaks
        if (peakLevel > 0.8f) {
            color = Display::Color(brightness, 0, 0);  // Red for peaks
        }
    }
    
    neoPixel.setColor(color);
}

// ============================================================================
// Button Handling (Simplified)
// ============================================================================

void handleButtonEvents() {
    // UP button - cycle visualization mode
    if (buttons.checkEvent(BUTTON_UP, BUTTON_PRESS)) {
        if (vizManager) {
            vizManager->nextVisualization();
            currentMode = vizManager->getCurrentIndex();
            settings.setVisualizationMode(currentMode);
            neoPixel.showModeIndicator(currentMode);
        }
    }
    
    // DOWN button - receiver status/debug
    if (buttons.checkEvent(BUTTON_DOWN, BUTTON_PRESS)) {
        Serial.println(F("UltraFastReceiver Status:"));
        ultraReceiver.printStatus();
    }
}

// ============================================================================
// Utility Functions
// ============================================================================

void updateFrameTiming() {
    frameCount++;
    
    // Update FPS every second
    if (millis() - fpsUpdateTime >= 1000) {
        currentFPS = (float)frameCount * 1000.0f / (millis() - fpsUpdateTime);
        frameCount = 0;
        fpsUpdateTime = millis();
    }
    
    // Target 60 FPS for ultra-responsive visuals
    uint32_t targetFrameTime = 1000000 / 60;  // 16.67ms
    while (micros() - lastFrameTime < targetFrameTime) {
        // Minimal delay
        delayMicroseconds(100);
    }
    lastFrameTime = micros();
}

void startupAnimation() {
    // Quick startup animation
    for (uint8_t i = 0; i < 3; i++) {
        neoPixel.setColor(COLOR_GREEN);
        delay(100);
        neoPixel.setColor(0);
        delay(100);
    }
    
    // Brief display sweep
    display.clear();
    for (uint8_t x = 0; x < display.getWidth(); x++) {
        display.drawLine(x, 0, x, display.getHeight() - 1, COLOR_CYAN);
        display.show();
        delay(20);
    }
    
    display.clear();
    display.show();
}

void errorBlink(uint32_t color) {
    for (int i = 0; i < 5; i++) {
        neoPixel.setColor(color);
        delay(200);
        neoPixel.setColor(0);
        delay(200);
    }
}