/**
 * @file BeatDetector.h
 * @brief Beat detection algorithm for audio visualization
 */

#ifndef BEAT_DETECTOR_H
#define BEAT_DETECTOR_H

#include <Arduino.h>
#include "Config.h"

// Beat detection configuration
#define BEAT_HISTORY_SIZE 43      // ~1 second at 43 FPS (44100/1024)
#define BEAT_THRESHOLD_FACTOR 1.5f // Energy must be 1.5x average to trigger beat
#define BEAT_MIN_INTERVAL_MS 150   // Minimum time between beats (400 BPM max)
#define BEAT_DECAY_RATE 0.95f      // Beat intensity decay per frame

// Frequency bands for beat detection
enum BeatBand {
    BEAT_BAND_BASS = 0,    // 20-250 Hz (kick drum, bass)
    BEAT_BAND_MID,         // 250-4000 Hz (snare, vocals)
    BEAT_BAND_TREBLE,      // 4000-20000 Hz (hi-hats, cymbals)
    BEAT_BAND_COUNT
};

class BeatDetector {
private:
    // Energy history for each band
    float energyHistory[BEAT_BAND_COUNT][BEAT_HISTORY_SIZE];
    uint8_t historyIndex;
    
    // Current and average energy
    float currentEnergy[BEAT_BAND_COUNT];
    float averageEnergy[BEAT_BAND_COUNT];
    float variance[BEAT_BAND_COUNT];
    
    // Beat detection state
    bool beatDetected[BEAT_BAND_COUNT];
    float beatIntensity[BEAT_BAND_COUNT];
    uint32_t lastBeatTime[BEAT_BAND_COUNT];
    
    // Beat pattern tracking
    uint32_t beatIntervals[8];  // Last 8 beat intervals for BPM calculation
    uint8_t intervalIndex;
    float currentBPM;
    
    // Configuration
    float sensitivity;
    bool adaptiveThreshold;
    
    // Private methods
    float calculateEnergy(const float* magnitudes, uint16_t startBin, uint16_t endBin);
    void updateHistory(BeatBand band, float energy);
    float calculateAverage(BeatBand band);
    float calculateVariance(BeatBand band, float avg);
    bool checkBeat(BeatBand band);
    
public:
    BeatDetector();
    ~BeatDetector();
    
    // Initialize beat detector
    void begin();
    
    // Process FFT magnitudes and detect beats
    void process(const float* fftMagnitudes, uint16_t binCount);
    
    // Get beat detection results
    bool isBeat(BeatBand band = BEAT_BAND_BASS) const { return beatDetected[band]; }
    float getBeatIntensity(BeatBand band = BEAT_BAND_BASS) const { return beatIntensity[band]; }
    float getEnergy(BeatBand band = BEAT_BAND_BASS) const { return currentEnergy[band]; }
    
    // Get overall beat (any band)
    bool isAnyBeat() const;
    float getOverallIntensity() const;
    
    // Get BPM estimate
    float getBPM() const { return currentBPM; }
    
    // Configuration
    void setSensitivity(float sens) { sensitivity = constrain(sens, 0.001f, 2.0f); }
    void setAdaptiveThreshold(bool enable) { adaptiveThreshold = enable; }
    
    // Update beat intensity (call each frame)
    void update();
    
    // Get band frequency ranges (for reference)
    static void getBandFrequencyRange(BeatBand band, float& minFreq, float& maxFreq);
};

#endif // BEAT_DETECTOR_H