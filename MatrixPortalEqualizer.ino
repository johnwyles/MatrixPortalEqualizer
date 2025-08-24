/**
 * @file MatrixPortalEqualizer.ino
 * @brief Main sketch for Matrix Portal M4 USB Audio Spectrum Analyzer
 * 
 * This is the main Arduino sketch that initializes all subsystems and
 * coordinates the audio visualization pipeline.
 */

#include "Config.h"
#include "Settings.h"
// #include "USBDescriptors.h"  // Disabled to avoid conflicts
#include "USBAudio.h"
#include "AudioBuffer.h"
#include "Display.h"
#include "ButtonHandler.h"
#include "NeoPixelController.h"
#include "VisualizationManager.h"
#include <Adafruit_NeoPixel.h>

// ============================================================================
// Global Objects
// ============================================================================

USBAudio usbAudio;
AudioBuffer audioBuffer;
Display display;
ButtonHandler buttons;
NeoPixelController neoPixel(NEOPIXEL_PIN, NEOPIXEL_COUNT);
VisualizationManager* vizManager = nullptr;
// Settings settings; // Declared in Settings.cpp

// USB Audio handled by USBAudio class

// ============================================================================
// Audio Processing Variables
// ============================================================================

int16_t audioSamples[AUDIO_BUFFER_SIZE];
float audioLevel = 0.0f;
uint32_t lastAudioUpdate = 0;
float fftMagnitudes[FFT_BINS];

// ============================================================================
// Visualization Variables
// ============================================================================

uint8_t currentMode = 0;
float* barHeights = nullptr;
float* barVelocities = nullptr;
float* peakHeights = nullptr;
uint32_t* peakTimers = nullptr;
uint8_t numBands = 0;

// ============================================================================
// Frame Timing
// ============================================================================

uint32_t lastFrameTime = 0;
uint32_t frameCount = 0;
float currentFPS = 0.0f;
uint32_t fpsUpdateTime = 0;

// ============================================================================
// Setup Function
// ============================================================================

void setup() {
    // Initialize serial for audio streaming at 2Mbps
    // Note: Serial is used for audio data, not debugging
    // Serial.begin is handled by USBAudio class
    
    // For initial debugging before USB audio starts
    Serial.begin(2000000);
    delay(100);  // Short delay for serial
    
    Serial.println(F("MATRIX_PORTAL_AUDIO_V1"));  // Handshake for Python script
    
    // Initialize settings
    settings.begin();
    currentMode = settings.getVisualizationMode();
    
    // Initialize display
    if (!display.begin()) {
        errorBlink(COLOR_RED);
        while (1) delay(100);
    }
    display.setBrightness(settings.getBrightness());
    
    // Get display configuration
    numBands = display.getNumBands();
    
    // Allocate visualization arrays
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
        neoPixel.setColor(0, 255, 0);  // Green
    }
    
    // Initialize buttons
    buttons.begin();
    
    // Initialize audio buffer
    audioBuffer.begin();
    
    // Initialize USB Audio Interface (handles serial setup)
    if (!usbAudio.begin()) {
        errorBlink(COLOR_ORANGE);
    }
    
    // Initialize Visualization Manager
    vizManager = new VisualizationManager(display.getMatrix());
    if (!vizManager->begin()) {
        errorBlink(COLOR_RED);
        while (1) delay(100);
    }
    vizManager->setBrightness(settings.getBrightness() / 255.0f);
    vizManager->setSensitivity(0.3f);  // Much higher sensitivity - 6x more
    
    // Initialize USB Audio
    Serial.print(F("Initializing USB Audio... "));
    if (!usbAudio.begin()) {
        Serial.println(F("FAILED!"));
        errorBlink(COLOR_ORANGE);
        // Continue anyway - can still show test patterns
    } else {
        // Set audio callback
        usbAudio.setAudioCallback(audioCallback);
        Serial.println(F("OK"));
    }
    
    // Display startup animation
    startupAnimation();
    
    Serial.println(F("Setup complete!"));
    Serial.println();
    
    lastFrameTime = micros();
    fpsUpdateTime = millis();
}

// ============================================================================
// Audio Callback Function
// ============================================================================

void audioCallback(int16_t* buffer, size_t samples) {
    // Audio data received from USB - add to audio buffer for processing
    if (buffer && samples > 0) {
        audioBuffer.write(buffer, samples);
    }
}

// ============================================================================
// Main Loop
// ============================================================================

void loop() {
    // Update USB audio
    usbAudio.update();
    
    // Get audio data if available
    bool hasAudio = false;
    if (usbAudio.available() > 0) {  // ANY audio data available
        hasAudio = usbAudio.getAudioBuffer(audioSamples, min((size_t)AUDIO_BUFFER_SIZE, usbAudio.available()));
        lastAudioUpdate = millis();
        
        // DEBUG: Check if we're getting real audio data
        if (hasAudio && millis() % 1000 < 50) {  // Print once per second
            float maxSample = 0;
            for (size_t i = 0; i < min((size_t)64, usbAudio.available()); i++) {
                float sample = abs(audioSamples[i]) / 32768.0f;
                if (sample > maxSample) maxSample = sample;
            }
            Serial.print("Audio: ");
            Serial.print(usbAudio.available());
            Serial.print(" samples, max: ");
            Serial.println(maxSample, 4);
        }
    }
    
    // Check if audio is stale (no data for >100ms)
    if (millis() - lastAudioUpdate > 100) {
        // Fade out visualization
        audioLevel *= 0.95f;
        for (uint8_t i = 0; i < numBands; i++) {
            barHeights[i] *= 0.95f;
        }
    }
    
    // Update button states
    buttons.update();
    
    // Handle button actions
    handleButtonEvents();
    
    // Update and render visualization using the manager
    if (vizManager) {
        // Pass audio samples to visualization manager
        if (hasAudio) {
            vizManager->update(audioSamples, AUDIO_BUFFER_SIZE);
        } else {
            // Update with no audio (will use test patterns)
            vizManager->update(nullptr, 0);
        }
        
        // Render the current visualization
        vizManager->render();
    }
    
    // Update NeoPixel
    updateNeoPixel();
    
    // Update frame timing
    updateFrameTiming();
    
    // Save settings if modified
    if (settings.isModified() && millis() % 5000 < 10) {
        settings.save();
    }
}

// ============================================================================
// Audio Processing
// ============================================================================

void processAudio() {
    // For now, simulate audio processing until USB audio is working
    // Generate fake audio level for testing
    audioLevel = sin(millis() * 0.005f) * 0.5f + 0.5f;
    
    // Apply input gain
    audioLevel *= settings.getInputGain();
    
    // Auto-gain control
    if (settings.getAutoGain()) {
        static float targetLevel = 0.5f;
        static float currentGain = 1.0f;
        
        if (audioLevel > 0.01f) {
            float desiredGain = targetLevel / audioLevel;
            desiredGain = constrain(desiredGain, 0.5f, 5.0f);
            currentGain = currentGain * 0.95f + desiredGain * 0.05f;
            audioLevel *= currentGain;
        }
    }
    
    // Simple frequency band simulation (until FFT is implemented)
    // For now, create fake spectrum data based on audio level
    for (uint8_t i = 0; i < numBands; i++) {
        float bandLevel = audioLevel;
        
        // Add some variation across bands
        float variation = sin((float)i * 0.5f + millis() * 0.001f) * 0.3f + 0.7f;
        bandLevel *= variation;
        
        // Add some randomness
        bandLevel += random(-50, 50) / 1000.0f;
        
        // Constrain to valid range
        bandLevel = constrain(bandLevel, 0.0f, 1.0f);
        
        // Update bar heights with physics
        updateBarPhysics(i, bandLevel);
    }
}

// ============================================================================
// Bar Physics
// ============================================================================

void updateBarPhysics(uint8_t band, float targetHeight) {
    float& height = barHeights[band];
    float& velocity = barVelocities[band];
    float& peak = peakHeights[band];
    uint32_t& peakTimer = peakTimers[band];
    
    uint8_t fallSpeed = settings.getFallSpeed();
    
    switch (fallSpeed) {
        case FALL_SPEED_INSTANT:
            height = targetHeight;
            velocity = 0;
            break;
            
        case FALL_SPEED_FAST:
            if (targetHeight > height) {
                height = targetHeight;
                velocity = 0;
            } else {
                height *= 0.85f;
            }
            break;
            
        case FALL_SPEED_MEDIUM:
            if (targetHeight > height) {
                height = targetHeight;
                velocity = 0;
            } else {
                height *= 0.92f;
            }
            break;
            
        case FALL_SPEED_SLOW:
            if (targetHeight > height) {
                height = targetHeight;
                velocity = 0;
            } else {
                height *= 0.96f;
            }
            break;
            
        case FALL_SPEED_GRAVITY:
            if (targetHeight > height) {
                height = targetHeight;
                velocity = 0;
            } else {
                velocity += 0.02f;  // Gravity
                height -= velocity;
                if (height < 0) {
                    height = 0;
                    velocity = 0;
                }
            }
            break;
            
        case FALL_SPEED_ELASTIC:
            if (targetHeight > height) {
                height = targetHeight;
                velocity = -0.1f;  // Bounce up
            } else {
                velocity += 0.015f;  // Gravity
                velocity *= 0.95f;   // Damping
                height -= velocity;
                if (height < 0) {
                    height = -height * 0.5f;  // Bounce
                    velocity = -velocity * 0.7f;
                }
            }
            break;
    }
    
    // Update peak
    if (height > peak) {
        peak = height;
        peakTimer = millis();
    } else if (millis() - peakTimer > settings.getPeakHoldTime()) {
        peak *= 0.95f;
    }
}

// ============================================================================
// Visualization Updates
// ============================================================================

void updateVisualization() {
    // Visualization-specific updates will go here
    // For now, the bar heights are updated in processAudio
}

void renderVisualization() {
    display.clear();
    
    switch (currentMode) {
        case 0:  // Spectrum Bars
            renderSpectrumBars();
            break;
            
        case 1:  // Waveform
            renderWaveform();
            break;
            
        case 2:  // VU Meter
            renderVUMeter();
            break;
            
        default:
            // Other modes will be implemented in later phases
            renderSpectrumBars();  // Default to spectrum
            break;
    }
}

void renderSpectrumBars() {
    for (uint8_t i = 0; i < numBands; i++) {
        uint32_t color;
        
        if (settings.getRainbowMode()) {
            color = Display::getRainbow((i * 255) / numBands);
        } else {
            // Use color scheme
            switch (settings.getColorScheme()) {
                case Settings::SCHEME_FIRE:
                    color = Display::HSVtoRGB(60 - (barHeights[i] * 60), 255, 255);
                    break;
                case Settings::SCHEME_OCEAN:
                    color = Display::HSVtoRGB(180 + (barHeights[i] * 60), 255, 255);
                    break;
                case Settings::SCHEME_PURPLE:
                    color = Display::HSVtoRGB(270, 255, barHeights[i] * 255);
                    break;
                default:
                    color = COLOR_GREEN;
                    break;
            }
        }
        
        // Draw the bar
        display.drawBar(i, barHeights[i], color);
        
        // Draw peak dot
        if (peakHeights[i] > 0.01f) {
            uint8_t peakY = display.getHeight() - (peakHeights[i] * display.getHeight());
            uint8_t barWidth = display.getWidth() / numBands;
            uint8_t x = i * barWidth + barWidth / 2;
            display.drawPixel(x, peakY, COLOR_WHITE);
        }
    }
}

void renderWaveform() {
    // Simple waveform display
    uint8_t midY = display.getHeight() / 2;
    uint8_t lastY = midY;
    
    for (uint8_t x = 0; x < display.getWidth(); x++) {
        // Simulate waveform for testing
        float phase = (x * TWO_PI) / display.getWidth() + millis() * 0.01f;
        int16_t sample = sin(phase * 4) * audioLevel * 16384;
        
        // Scale sample to display height
        int8_t offset = (sample * display.getHeight() / 2) / 32768;
        uint8_t y = midY + offset;
        
        // Draw line from last point
        if (x > 0) {
            display.drawLine(x - 1, lastY, x, y, COLOR_CYAN);
        }
        
        lastY = y;
    }
}

void renderVUMeter() {
    // Simple VU meter display
    uint8_t barHeight = display.getHeight() - 4;
    uint8_t barWidth = (display.getWidth() - 6) / 2;
    
    // Left channel
    uint8_t leftLevel = audioLevel * barHeight;
    display.fillRect(2, display.getHeight() - leftLevel - 2, barWidth, leftLevel, COLOR_GREEN);
    
    // Right channel (same as left for now)
    uint8_t rightLevel = audioLevel * barHeight;
    display.fillRect(4 + barWidth, display.getHeight() - rightLevel - 2, barWidth, rightLevel, COLOR_GREEN);
    
    // Peak indicators
    if (audioLevel > 0.9f) {
        display.fillRect(2, 2, barWidth, 2, COLOR_RED);
        display.fillRect(4 + barWidth, 2, barWidth, 2, COLOR_RED);
    }
}

// ============================================================================
// NeoPixel Updates
// ============================================================================

void updateNeoPixel() {
    uint32_t color = 0;
    uint8_t brightness = 255;
    
    switch (settings.getNeoPixelMode()) {
        case Settings::NEOPIXEL_LEVEL:
            // Brightness follows audio level
            brightness = audioLevel * 255;
            color = COLOR_GREEN;
            break;
            
        case Settings::NEOPIXEL_FREQUENCY:
            // Color based on dominant frequency (simplified)
            color = Display::getRainbow(millis() / 10 % 256);
            break;
            
        case Settings::NEOPIXEL_BEAT:
            // Flash on beat (simplified beat detection)
            if (audioLevel > 0.7f) {
                color = COLOR_WHITE;
            } else {
                color = 0;
            }
            break;
            
        case Settings::NEOPIXEL_MODE_COLOR:
            // Show current mode color
            color = Display::getRainbow((currentMode * 255) / NUM_VISUALIZATIONS);
            break;
            
        case Settings::NEOPIXEL_PEAK:
            // Red when clipping
            if (audioLevel > 0.95f) {
                color = COLOR_RED;
            } else {
                color = COLOR_GREEN;
                brightness = audioLevel * 255;
            }
            break;
            
        case Settings::NEOPIXEL_SPECTRUM:
            // Rotate through spectrum
            color = Display::getRainbow(millis() / 20 % 256);
            brightness = 128 + (audioLevel * 127);
            break;
            
        case Settings::NEOPIXEL_TRIBAND:
            // RGB for bass/mid/treble (simplified)
            {
                uint8_t r = barHeights[0] * 255;  // Bass
                uint8_t g = barHeights[numBands/2] * 255;  // Mid
                uint8_t b = barHeights[numBands-1] * 255;  // Treble
                color = Display::Color(r, g, b);
            }
            break;
    }
    
    // Apply brightness scaling
    color = Display::fadeColor(color, brightness);
    
    neoPixel.setColor(color);
}

// ============================================================================
// Button Handling
// ============================================================================

void handleButtonEvents() {
    // UP button - cycle visualization mode
    if (buttons.checkEvent(BUTTON_UP, BUTTON_PRESS)) {
        // Short press - next visualization
        if (vizManager) {
            vizManager->nextVisualization();
            currentMode = vizManager->getCurrentIndex();
            settings.setVisualizationMode(currentMode);
            Serial.print(F("Mode: "));
            Serial.println(vizManager->getCurrentName());
            neoPixel.showModeIndicator(currentMode);
        }
    } else if (buttons.checkEvent(BUTTON_UP, BUTTON_LONG_PRESS)) {
        // Long press - toggle auto-cycle
        if (vizManager) {
            static bool autoCycle = false;
            autoCycle = !autoCycle;
            vizManager->setAutoCycle(autoCycle, 15000);  // 15 second intervals
            Serial.print(F("Auto-cycle: "));
            Serial.println(autoCycle ? F("ON") : F("OFF"));
        }
    }
    
    // DOWN button - pass to current visualization
    if (buttons.checkEvent(BUTTON_DOWN, BUTTON_PRESS)) {
        // Short press - pass to visualization for mode-specific action
        if (vizManager) {
            vizManager->onButtonPress(BUTTON_DOWN);
        }
    } else if (buttons.checkEvent(BUTTON_DOWN, BUTTON_LONG_PRESS)) {
        // Long press - toggle auto-gain
        settings.setAutoGain(!settings.getAutoGain());
        Serial.print(F("Auto-gain: "));
        Serial.println(settings.getAutoGain() ? F("ON") : F("OFF"));
    }
    
    // Combined buttons - cycle NeoPixel mode
    if (buttons.wereBothPressed()) {
        uint8_t mode = settings.nextNeoPixelMode();
        neoPixel.setMode((NeoPixelMode)mode);
        Serial.print(F("NeoPixel: "));
        Serial.println(NeoPixelController::getModeName((NeoPixelMode)mode));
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
        
        #if ENABLE_FPS_COUNTER
        // Serial.print(F("FPS: "));
        // Serial.print(currentFPS);
        // Serial.print(F(" | Audio: "));
        // Serial.print(usbAudio.isConnected() ? F("Connected") : F("Disconnected"));
        // Serial.print(F(" | Buffer: "));
        // Serial.print(usbAudio.getBufferLevel());
        // Serial.println(F("%"));
        #endif
    }
    
    // Frame rate limiting
    uint32_t targetFrameTime = 1000000 / FRAME_RATE;
    while (micros() - lastFrameTime < targetFrameTime) {
        // Wait for target frame time
    }
    lastFrameTime = micros();
}

void startupAnimation() {
    // Simple startup animation
    for (uint8_t i = 0; i < numBands; i++) {
        display.clear();
        display.drawBar(i, 1.0f, Display::getRainbow((i * 255) / numBands));
        display.show();
        delay(30);
    }
    
    delay(200);
    
    // Fade out
    for (uint8_t brightness = 255; brightness > 0; brightness -= 5) {
        display.setBrightness(brightness);
        display.show();
        delay(10);
    }
    
    display.setBrightness(settings.getBrightness());
    display.clear();
    display.show();
}

void errorBlink(uint32_t color) {
    // Blink NeoPixel to indicate error
    for (int i = 0; i < 10; i++) {
        neoPixel.setColor(color);
        delay(250);
        neoPixel.setColor(0);
        delay(250);
    }
}