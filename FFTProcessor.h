/**
 * @file FFTProcessor.h
 * @brief FFT processing using CMSIS-DSP for ARM Cortex-M4
 */

#ifndef FFT_PROCESSOR_H
#define FFT_PROCESSOR_H

#include <Arduino.h>
#include "Config.h"
#include "arm_math.h"
#include "arm_const_structs.h"

class FFTProcessor {
private:
    // FFT configuration - use different name to avoid macro conflict
    static constexpr uint16_t FFT_POINTS = 512;
    static constexpr uint16_t FFT_POINTS_HALF = FFT_POINTS / 2;
    
    // FFT buffers - must be aligned for CMSIS-DSP
    float32_t fftInput[FFT_POINTS * 2] __attribute__((aligned(4)));     // Complex input (real, imag pairs)
    float32_t fftOutput[FFT_POINTS * 2] __attribute__((aligned(4)));    // Complex output
    float32_t magnitudes[FFT_POINTS_HALF] __attribute__((aligned(4)));  // Magnitude spectrum
    float32_t window[FFT_POINTS] __attribute__((aligned(4)));           // Hamming window
    
    // Frequency band mapping
    float32_t bandMagnitudes[FFT_BINS];
    uint16_t bandStartBins[FFT_BINS];
    uint16_t bandEndBins[FFT_BINS];
    
    // FFT instance from CMSIS-DSP
    const arm_cfft_instance_f32* fftInstance;
    
    // Processing parameters
    float gainFactor;
    float smoothingFactor;
    bool useLogScale;
    
    // Private methods
    void generateHammingWindow();
    void mapFrequencyBands();
    float binToFrequency(uint16_t bin) const;
    uint16_t frequencyToBin(float frequency) const;
    
public:
    FFTProcessor();
    ~FFTProcessor();
    
    // Initialize FFT processor
    bool begin();
    
    // Process audio samples and compute FFT
    bool process(const int16_t* samples, size_t sampleCount);
    
    // Get results
    const float32_t* getMagnitudes() const { return magnitudes; }
    const float32_t* getBandMagnitudes() const { return bandMagnitudes; }
    float32_t getMagnitude(uint16_t bin) const;
    float32_t getBandMagnitude(uint16_t band) const;
    
    // Get dominant frequency
    float getDominantFrequency() const;
    uint16_t getDominantBin() const;
    
    // Configuration
    void setGain(float gain) { gainFactor = gain; }
    void setSmoothing(float smoothing) { smoothingFactor = constrain(smoothing, 0.0f, 1.0f); }
    void setLogScale(bool enable) { useLogScale = enable; }
    
    // Utility functions
    float getFrequencyResolution() const { return (float)SAMPLE_RATE / FFT_POINTS; }
    float getNyquistFrequency() const { return SAMPLE_RATE / 2.0f; }
};

#endif // FFT_PROCESSOR_H