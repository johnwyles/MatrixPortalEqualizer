/**
 * @file BeatDetector.cpp
 * @brief Beat detection algorithm implementation
 */

#include "BeatDetector.h"
#include <math.h>

BeatDetector::BeatDetector() 
    : historyIndex(0),
      intervalIndex(0),
      currentBPM(0.0f),
      sensitivity(1.0f),
      adaptiveThreshold(true) {
    
    // Clear arrays
    memset(energyHistory, 0, sizeof(energyHistory));
    memset(currentEnergy, 0, sizeof(currentEnergy));
    memset(averageEnergy, 0, sizeof(averageEnergy));
    memset(variance, 0, sizeof(variance));
    memset(beatDetected, 0, sizeof(beatDetected));
    memset(beatIntensity, 0, sizeof(beatIntensity));
    memset(lastBeatTime, 0, sizeof(lastBeatTime));
    memset(beatIntervals, 0, sizeof(beatIntervals));
}

BeatDetector::~BeatDetector() {
}

void BeatDetector::begin() {
    // Initialize with some baseline energy to avoid false triggers at start
    for (int band = 0; band < BEAT_BAND_COUNT; band++) {
        for (int i = 0; i < BEAT_HISTORY_SIZE; i++) {
            energyHistory[band][i] = 0.01f;
        }
    }
}

void BeatDetector::process(const float* fftMagnitudes, uint16_t binCount) {
    if (!fftMagnitudes || binCount == 0) {
        return;
    }
    
    // Calculate frequency bin ranges for each band
    // Assuming 44100 Hz sample rate and 512 FFT size
    // Frequency resolution = 44100 / 512 = 86.13 Hz per bin
    const float freqPerBin = SAMPLE_RATE / (float)(binCount * 2);  // binCount is FFT_SIZE/2
    
    // Define bin ranges for each band
    uint16_t bassStartBin = 0;                                      // 0 Hz
    uint16_t bassEndBin = (uint16_t)(250.0f / freqPerBin);         // 250 Hz
    uint16_t midStartBin = bassEndBin + 1;
    uint16_t midEndBin = (uint16_t)(4000.0f / freqPerBin);         // 4000 Hz
    uint16_t trebleStartBin = midEndBin + 1;
    uint16_t trebleEndBin = binCount - 1;                          // Nyquist
    
    // Clamp bin indices
    bassEndBin = min(bassEndBin, (uint16_t)(binCount - 1));
    midEndBin = min(midEndBin, (uint16_t)(binCount - 1));
    
    // Calculate energy for each band
    currentEnergy[BEAT_BAND_BASS] = calculateEnergy(fftMagnitudes, bassStartBin, bassEndBin);
    currentEnergy[BEAT_BAND_MID] = calculateEnergy(fftMagnitudes, midStartBin, midEndBin);
    currentEnergy[BEAT_BAND_TREBLE] = calculateEnergy(fftMagnitudes, trebleStartBin, trebleEndBin);
    
    // Process each band
    for (int band = 0; band < BEAT_BAND_COUNT; band++) {
        // Update energy history
        updateHistory((BeatBand)band, currentEnergy[band]);
        
        // Calculate statistics
        averageEnergy[band] = calculateAverage((BeatBand)band);
        variance[band] = calculateVariance((BeatBand)band, averageEnergy[band]);
        
        // Check for beat
        bool wasBeat = beatDetected[band];
        beatDetected[band] = checkBeat((BeatBand)band);
        
        // Track beat timing for BPM calculation
        if (beatDetected[band] && !wasBeat && band == BEAT_BAND_BASS) {
            uint32_t now = millis();
            if (lastBeatTime[band] > 0) {
                uint32_t interval = now - lastBeatTime[band];
                beatIntervals[intervalIndex] = interval;
                intervalIndex = (intervalIndex + 1) % 8;
                
                // Calculate BPM from average interval
                uint32_t avgInterval = 0;
                uint8_t validIntervals = 0;
                for (int i = 0; i < 8; i++) {
                    if (beatIntervals[i] > 0) {
                        avgInterval += beatIntervals[i];
                        validIntervals++;
                    }
                }
                
                if (validIntervals > 0) {
                    avgInterval /= validIntervals;
                    if (avgInterval > 0) {
                        currentBPM = 60000.0f / avgInterval;
                        // Clamp to reasonable BPM range
                        currentBPM = constrain(currentBPM, 60.0f, 200.0f);
                    }
                }
            }
            lastBeatTime[band] = now;
        }
        
        // Set beat intensity
        if (beatDetected[band]) {
            // Intensity based on how much energy exceeds threshold
            float threshold = averageEnergy[band] * BEAT_THRESHOLD_FACTOR * sensitivity;
            if (adaptiveThreshold && variance[band] > 0) {
                // Adjust threshold based on variance
                threshold *= (1.0f + sqrtf(variance[band]));
            }
            
            if (threshold > 0) {
                beatIntensity[band] = (currentEnergy[band] - threshold) / threshold;
                beatIntensity[band] = constrain(beatIntensity[band], 0.0f, 1.0f);
            } else {
                beatIntensity[band] = 1.0f;
            }
        }
    }
}

float BeatDetector::calculateEnergy(const float* magnitudes, uint16_t startBin, uint16_t endBin) {
    float energy = 0.0f;
    
    for (uint16_t i = startBin; i <= endBin; i++) {
        // Sum of squared magnitudes
        energy += magnitudes[i] * magnitudes[i];
    }
    
    // Normalize by number of bins
    uint16_t binCount = endBin - startBin + 1;
    if (binCount > 0) {
        energy /= binCount;
    }
    
    return sqrtf(energy);  // Return RMS
}

void BeatDetector::updateHistory(BeatBand band, float energy) {
    energyHistory[band][historyIndex] = energy;
    
    // Update index for next frame (shared across all bands)
    if (band == BEAT_BAND_COUNT - 1) {
        historyIndex = (historyIndex + 1) % BEAT_HISTORY_SIZE;
    }
}

float BeatDetector::calculateAverage(BeatBand band) {
    float sum = 0.0f;
    
    for (int i = 0; i < BEAT_HISTORY_SIZE; i++) {
        sum += energyHistory[band][i];
    }
    
    return sum / BEAT_HISTORY_SIZE;
}

float BeatDetector::calculateVariance(BeatBand band, float avg) {
    float sum = 0.0f;
    
    for (int i = 0; i < BEAT_HISTORY_SIZE; i++) {
        float diff = energyHistory[band][i] - avg;
        sum += diff * diff;
    }
    
    return sum / BEAT_HISTORY_SIZE;
}

bool BeatDetector::checkBeat(BeatBand band) {
    // Check minimum interval between beats
    uint32_t now = millis();
    if (now - lastBeatTime[band] < BEAT_MIN_INTERVAL_MS) {
        return false;
    }
    
    // Calculate dynamic threshold
    float threshold = averageEnergy[band] * BEAT_THRESHOLD_FACTOR * sensitivity;
    
    if (adaptiveThreshold && variance[band] > 0) {
        // Adjust threshold based on variance (more dynamic music = higher threshold)
        float stdDev = sqrtf(variance[band]);
        threshold += stdDev * 0.5f;
    }
    
    // Check if current energy exceeds threshold
    return currentEnergy[band] > threshold && currentEnergy[band] > 0.01f;
}

bool BeatDetector::isAnyBeat() const {
    for (int band = 0; band < BEAT_BAND_COUNT; band++) {
        if (beatDetected[band]) {
            return true;
        }
    }
    return false;
}

float BeatDetector::getOverallIntensity() const {
    float maxIntensity = 0.0f;
    
    for (int band = 0; band < BEAT_BAND_COUNT; band++) {
        if (beatIntensity[band] > maxIntensity) {
            maxIntensity = beatIntensity[band];
        }
    }
    
    return maxIntensity;
}

void BeatDetector::update() {
    // Decay beat intensity over time
    for (int band = 0; band < BEAT_BAND_COUNT; band++) {
        if (beatIntensity[band] > 0) {
            beatIntensity[band] *= BEAT_DECAY_RATE;
            
            // Clear beat flag when intensity is too low
            if (beatIntensity[band] < 0.01f) {
                beatIntensity[band] = 0.0f;
                beatDetected[band] = false;
            }
        }
    }
}

void BeatDetector::getBandFrequencyRange(BeatBand band, float& minFreq, float& maxFreq) {
    switch (band) {
        case BEAT_BAND_BASS:
            minFreq = 20.0f;
            maxFreq = 250.0f;
            break;
        case BEAT_BAND_MID:
            minFreq = 250.0f;
            maxFreq = 4000.0f;
            break;
        case BEAT_BAND_TREBLE:
            minFreq = 4000.0f;
            maxFreq = 20000.0f;
            break;
        default:
            minFreq = 0.0f;
            maxFreq = 0.0f;
            break;
    }
}