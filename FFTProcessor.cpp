/**
 * @file FFTProcessor.cpp
 * @brief FFT processing implementation using CMSIS-DSP
 */

#include "FFTProcessor.h"
#include <math.h>

FFTProcessor::FFTProcessor() 
    : fftInstance(&arm_cfft_sR_f32_len512),  // Use pre-defined 512-point FFT instance
      gainFactor(1.0f),
      smoothingFactor(0.8f),
      useLogScale(true) {
    
    // Clear buffers
    memset(fftInput, 0, sizeof(fftInput));
    memset(fftOutput, 0, sizeof(fftOutput));
    memset(magnitudes, 0, sizeof(magnitudes));
    memset(bandMagnitudes, 0, sizeof(bandMagnitudes));
}

FFTProcessor::~FFTProcessor() {
}

bool FFTProcessor::begin() {
    // Generate window function
    generateHammingWindow();
    
    // Map frequency bands for visualization
    mapFrequencyBands();
    
    return true;
}

void FFTProcessor::generateHammingWindow() {
    // Generate Hamming window coefficients
    for (uint16_t i = 0; i < FFT_POINTS; i++) {
        window[i] = 0.54f - 0.46f * cosf(2.0f * PI * i / (FFT_POINTS - 1));
    }
}

void FFTProcessor::mapFrequencyBands() {
    // Map FFT bins to frequency bands using logarithmic scale
    // This gives better resolution for lower frequencies which are more important for music
    
    float minFreq = 20.0f;    // 20 Hz
    float maxFreq = 20000.0f; // 20 kHz
    
    if (useLogScale) {
        // Logarithmic frequency bands
        float logMin = log10f(minFreq);
        float logMax = log10f(maxFreq);
        float logStep = (logMax - logMin) / FFT_BINS;
        
        for (uint16_t band = 0; band < FFT_BINS; band++) {
            float freqLow = powf(10.0f, logMin + band * logStep);
            float freqHigh = powf(10.0f, logMin + (band + 1) * logStep);
            
            bandStartBins[band] = frequencyToBin(freqLow);
            bandEndBins[band] = frequencyToBin(freqHigh);
            
            // Ensure at least one bin per band
            if (bandEndBins[band] <= bandStartBins[band]) {
                bandEndBins[band] = bandStartBins[band] + 1;
            }
            
            // Clamp to valid range
            if (bandEndBins[band] >= FFT_POINTS_HALF) {
                bandEndBins[band] = FFT_POINTS_HALF - 1;
            }
        }
    } else {
        // Linear frequency bands
        float freqStep = (maxFreq - minFreq) / FFT_BINS;
        
        for (uint16_t band = 0; band < FFT_BINS; band++) {
            float freqLow = minFreq + band * freqStep;
            float freqHigh = minFreq + (band + 1) * freqStep;
            
            bandStartBins[band] = frequencyToBin(freqLow);
            bandEndBins[band] = frequencyToBin(freqHigh);
        }
    }
}

float FFTProcessor::binToFrequency(uint16_t bin) const {
    return (float)bin * getFrequencyResolution();
}

uint16_t FFTProcessor::frequencyToBin(float frequency) const {
    uint16_t bin = (uint16_t)(frequency / getFrequencyResolution());
    return min(bin, (uint16_t)(FFT_POINTS_HALF - 1));
}

bool FFTProcessor::process(const int16_t* samples, size_t sampleCount) {
    if (!samples || sampleCount < FFT_POINTS) {
        return false;
    }
    
    // Convert int16 samples to float32 and apply window
    // CMSIS-DSP expects complex input with interleaved real/imaginary parts
    for (uint16_t i = 0; i < FFT_POINTS; i++) {
        // Apply window and normalize to [-1, 1]
        float32_t sample = (samples[i] / 32768.0f) * window[i] * gainFactor;
        
        // Store as complex number (real, imaginary)
        fftInput[i * 2] = sample;      // Real part
        fftInput[i * 2 + 1] = 0.0f;    // Imaginary part (zero for real input)
    }
    
    // Perform FFT using CMSIS-DSP
    // Note: arm_cfft_f32 performs in-place FFT
    memcpy(fftOutput, fftInput, sizeof(fftInput));
    arm_cfft_f32(fftInstance, fftOutput, 0, 1);  // Forward FFT, bit-reversal
    
    // Calculate magnitude spectrum
    // Only need first half due to symmetry of real signal FFT
    for (uint16_t i = 0; i < FFT_POINTS_HALF; i++) {
        float32_t real = fftOutput[i * 2];
        float32_t imag = fftOutput[i * 2 + 1];
        
        // Calculate magnitude with smoothing
        float32_t newMag = sqrtf(real * real + imag * imag);
        magnitudes[i] = magnitudes[i] * smoothingFactor + newMag * (1.0f - smoothingFactor);
    }
    
    // Map to frequency bands
    for (uint16_t band = 0; band < FFT_BINS; band++) {
        float32_t bandMag = 0.0f;
        uint16_t binCount = 0;
        
        // Average magnitude across bins in this band
        for (uint16_t bin = bandStartBins[band]; bin <= bandEndBins[band] && bin < FFT_POINTS_HALF; bin++) {
            bandMag += magnitudes[bin];
            binCount++;
        }
        
        if (binCount > 0) {
            bandMag /= binCount;
        }
        
        // Apply smoothing to band magnitudes
        bandMagnitudes[band] = bandMagnitudes[band] * smoothingFactor + bandMag * (1.0f - smoothingFactor);
    }
    
    return true;
}

float32_t FFTProcessor::getMagnitude(uint16_t bin) const {
    if (bin >= FFT_POINTS_HALF) {
        return 0.0f;
    }
    return magnitudes[bin];
}

float32_t FFTProcessor::getBandMagnitude(uint16_t band) const {
    if (band >= FFT_BINS) {
        return 0.0f;
    }
    return bandMagnitudes[band];
}

float FFTProcessor::getDominantFrequency() const {
    uint16_t dominantBin = getDominantBin();
    return binToFrequency(dominantBin);
}

uint16_t FFTProcessor::getDominantBin() const {
    float32_t maxMag = 0.0f;
    uint16_t maxBin = 0;
    
    // Skip DC component (bin 0) and find peak
    for (uint16_t i = 1; i < FFT_POINTS_HALF; i++) {
        if (magnitudes[i] > maxMag) {
            maxMag = magnitudes[i];
            maxBin = i;
        }
    }
    
    return maxBin;
}