/**
 * @file FastADCAudio.h
 * @brief Ultra-fast ADC-based audio input for Matrix Portal M4
 * 
 * Achieves <30ms latency by using SAMD51's high-speed ADC with interrupt-driven
 * circular buffering and on-chip FFT processing.
 */

#ifndef FAST_ADC_AUDIO_H
#define FAST_ADC_AUDIO_H

#include <Arduino.h>
#include <arm_math.h>

// Audio configuration for ultra-low latency
#define ADC_SAMPLE_RATE 22050      // 22.05kHz - sufficient for music visualization
#define ADC_BUFFER_SIZE 512        // Power of 2 for FFT efficiency
#define FFT_SIZE 256               // 256-point FFT for 128 frequency bins
#define ADC_PIN A0                 // Microphone input pin
#define ADC_RESOLUTION 12          // 12-bit resolution for good SNR
#define ADC_PRESCALER 2            // Minimum prescaler for maximum speed

// Audio processing constants
#define SAMPLE_WINDOW_MS 11        // ~11ms window at 22kHz (256 samples)
#define NYQUIST_FREQ 11025         // Half of sample rate
#define BIN_WIDTH 86.1             // Hz per FFT bin (22050/256)

class FastADCAudio {
private:
    // Circular buffer for ADC samples
    static volatile int16_t audioBuffer[ADC_BUFFER_SIZE];
    static volatile uint16_t bufferHead;
    static volatile uint16_t bufferTail;
    static volatile uint16_t samplesReady;
    
    // FFT processing buffers (ARM CMSIS-DSP optimized)
    static float32_t fftInput[FFT_SIZE];
    static float32_t fftOutput[FFT_SIZE];
    static float32_t fftMagnitudes[FFT_SIZE/2];  // 128 frequency bins
    static arm_rfft_fast_instance_f32 fftInstance;
    
    // Audio level and peak detection
    static float audioLevel;
    static float peakLevel;
    static uint32_t lastPeakTime;
    
    // Calibration and auto-gain
    static float dcOffset;
    static float gainFactor;
    static bool autoGainEnabled;
    
    // Timing and performance
    static uint32_t lastProcessTime;
    static uint16_t processingTime;
    
    // Private methods
    static void configureADC();
    static void configureTCC();  // Timer/Counter for precise sampling
    static void startSampling();
    static void stopSampling();
    static void processFFT();
    static void updateAutoGain();
    static void calibrateDCOffset();
    
public:
    FastADCAudio();
    ~FastADCAudio();
    
    // Initialization and control
    bool begin(uint8_t micPin = ADC_PIN);
    void end();
    bool isActive();
    
    // Audio data access
    bool hasNewData();
    uint16_t getAvailableSamples();
    bool getAudioSamples(int16_t* buffer, uint16_t samples);
    bool getFFTMagnitudes(float* magnitudes, uint16_t bins = FFT_SIZE/2);
    
    // Audio level monitoring
    float getAudioLevel();
    float getPeakLevel();
    float getRMS();
    bool isClipping();
    
    // Configuration
    void setSampleRate(uint16_t rate);
    uint16_t getSampleRate();
    void setGain(float gain);
    float getGain();
    void enableAutoGain(bool enable);
    bool isAutoGainEnabled();
    
    // Calibration
    void startCalibration();
    bool isCalibrated();
    void resetCalibration();
    
    // Performance monitoring
    uint16_t getProcessingTime();  // Microseconds
    float getCPUUsage();           // Percentage
    uint16_t getBufferLevel();     // Percentage
    
    // Interrupt handlers (must be public for ISR access)
    static void FAST_CODE adcInterruptHandler();
    static void FAST_CODE tccInterruptHandler();
};

// Global instance for interrupt access
extern FastADCAudio fastAudio;

// Inline functions for performance-critical operations
inline bool FastADCAudio::hasNewData() {
    return samplesReady >= FFT_SIZE;
}

inline float FastADCAudio::getAudioLevel() {
    return audioLevel;
}

inline float FastADCAudio::getPeakLevel() {
    return peakLevel;
}

inline uint16_t FastADCAudio::getAvailableSamples() {
    return samplesReady;
}

inline uint16_t FastADCAudio::getBufferLevel() {
    return (samplesReady * 100) / ADC_BUFFER_SIZE;
}

#endif // FAST_ADC_AUDIO_H