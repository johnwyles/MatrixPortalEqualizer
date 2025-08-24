/**
 * @file FastADCAudio.cpp
 * @brief Ultra-fast ADC audio implementation using SAMD51 hardware optimization
 */

#include "FastADCAudio.h"

// Static member definitions
volatile int16_t FastADCAudio::audioBuffer[ADC_BUFFER_SIZE];
volatile uint16_t FastADCAudio::bufferHead = 0;
volatile uint16_t FastADCAudio::bufferTail = 0;
volatile uint16_t FastADCAudio::samplesReady = 0;

float32_t FastADCAudio::fftInput[FFT_SIZE];
float32_t FastADCAudio::fftOutput[FFT_SIZE];
float32_t FastADCAudio::fftMagnitudes[FFT_SIZE/2];
arm_rfft_fast_instance_f32 FastADCAudio::fftInstance;

float FastADCAudio::audioLevel = 0.0f;
float FastADCAudio::peakLevel = 0.0f;
uint32_t FastADCAudio::lastPeakTime = 0;

float FastADCAudio::dcOffset = 2048.0f;  // 12-bit midpoint
float FastADCAudio::gainFactor = 1.0f;
bool FastADCAudio::autoGainEnabled = true;

uint32_t FastADCAudio::lastProcessTime = 0;
uint16_t FastADCAudio::processingTime = 0;

// Global instance
FastADCAudio fastAudio;

FastADCAudio::FastADCAudio() {
    // Initialize buffers
    memset((void*)audioBuffer, 0, sizeof(audioBuffer));
    memset(fftInput, 0, sizeof(fftInput));
    memset(fftOutput, 0, sizeof(fftOutput));
    memset(fftMagnitudes, 0, sizeof(fftMagnitudes));
}

FastADCAudio::~FastADCAudio() {
    end();
}

bool FastADCAudio::begin(uint8_t micPin) {
    // Initialize ARM CMSIS-DSP FFT
    arm_status fftStatus = arm_rfft_fast_init_f32(&fftInstance, FFT_SIZE);
    if (fftStatus != ARM_MATH_SUCCESS) {
        return false;
    }
    
    // Configure ADC for maximum speed
    configureADC();
    
    // Configure timer for precise sampling
    configureTCC();
    
    // Calibrate DC offset
    calibrateDCOffset();
    
    // Start sampling
    startSampling();
    
    return true;
}

void FastADCAudio::end() {
    stopSampling();
}

bool FastADCAudio::isActive() {
    return samplesReady > 0;
}

bool FastADCAudio::getAudioSamples(int16_t* buffer, uint16_t samples) {
    if (!buffer || samples == 0 || samplesReady < samples) {
        return false;
    }
    
    // Copy samples from circular buffer
    for (uint16_t i = 0; i < samples; i++) {
        buffer[i] = audioBuffer[bufferTail];
        bufferTail = (bufferTail + 1) % ADC_BUFFER_SIZE;
        samplesReady--;
    }
    
    return true;
}

bool FastADCAudio::getFFTMagnitudes(float* magnitudes, uint16_t bins) {
    if (!hasNewData() || !magnitudes || bins > FFT_SIZE/2) {
        return false;
    }
    
    uint32_t startTime = micros();
    
    // Copy samples to FFT input buffer with DC offset removal
    for (uint16_t i = 0; i < FFT_SIZE; i++) {
        int16_t sample = audioBuffer[bufferTail];
        fftInput[i] = ((float)sample - dcOffset) * gainFactor;
        bufferTail = (bufferTail + 1) % ADC_BUFFER_SIZE;
        samplesReady--;
    }
    
    // Process FFT using ARM CMSIS-DSP optimized functions
    arm_rfft_fast_f32(&fftInstance, fftInput, fftOutput, 0);
    
    // Calculate magnitude spectrum
    arm_cmplx_mag_f32(fftOutput, fftMagnitudes, FFT_SIZE/2);
    
    // Apply scaling and copy to output
    float scale = 2.0f / FFT_SIZE;  // Normalize FFT output
    for (uint16_t i = 0; i < bins; i++) {
        magnitudes[i] = fftMagnitudes[i] * scale;
    }
    
    // Update audio level (RMS calculation)
    float rmsSum = 0;
    for (uint16_t i = 1; i < FFT_SIZE/2; i++) {  // Skip DC component
        rmsSum += fftMagnitudes[i] * fftMagnitudes[i];
    }
    audioLevel = sqrtf(rmsSum / (FFT_SIZE/2 - 1));
    
    // Update peak detection
    if (audioLevel > peakLevel) {
        peakLevel = audioLevel;
        lastPeakTime = millis();
    } else if (millis() - lastPeakTime > 1000) {  // Peak hold for 1 second
        peakLevel *= 0.95f;  // Gradual peak decay
    }
    
    // Auto-gain control
    if (autoGainEnabled) {
        updateAutoGain();
    }
    
    processingTime = micros() - startTime;
    return true;
}

float FastADCAudio::getRMS() {
    return audioLevel;
}

bool FastADCAudio::isClipping() {
    return peakLevel > 0.95f;  // Consider 95% as clipping threshold
}

void FastADCAudio::setSampleRate(uint16_t rate) {
    // Reconfigure TCC for new sample rate
    // This would require stopping and restarting sampling
    stopSampling();
    configureTCC();
    startSampling();
}

uint16_t FastADCAudio::getSampleRate() {
    return ADC_SAMPLE_RATE;
}

void FastADCAudio::setGain(float gain) {
    gainFactor = constrain(gain, 0.1f, 10.0f);
}

float FastADCAudio::getGain() {
    return gainFactor;
}

void FastADCAudio::enableAutoGain(bool enable) {
    autoGainEnabled = enable;
}

bool FastADCAudio::isAutoGainEnabled() {
    return autoGainEnabled;
}

void FastADCAudio::startCalibration() {
    // Collect samples for DC offset calibration
    calibrateDCOffset();
}

bool FastADCAudio::isCalibrated() {
    return abs(dcOffset - 2048.0f) > 10.0f;  // Calibrated if offset differs from default
}

void FastADCAudio::resetCalibration() {
    dcOffset = 2048.0f;
    gainFactor = 1.0f;
}

uint16_t FastADCAudio::getProcessingTime() {
    return processingTime;
}

float FastADCAudio::getCPUUsage() {
    // Estimate CPU usage based on processing time vs sample period
    float samplePeriod = 1000000.0f / ADC_SAMPLE_RATE * FFT_SIZE;  // Period in microseconds
    return ((float)processingTime / samplePeriod) * 100.0f;
}

void FAST_CODE FastADCAudio::adcInterruptHandler() {
    // Read ADC result and store in circular buffer
    uint16_t adcValue = ADC->RESULT.reg;
    
    audioBuffer[bufferHead] = (int16_t)adcValue;
    bufferHead = (bufferHead + 1) % ADC_BUFFER_SIZE;
    
    if (samplesReady < ADC_BUFFER_SIZE) {
        samplesReady++;
    } else {
        // Buffer overflow - advance tail
        bufferTail = (bufferTail + 1) % ADC_BUFFER_SIZE;
    }
    
    // Start next conversion immediately
    ADC->SWTRIG.bit.START = 1;
}

void FAST_CODE FastADCAudio::tccInterruptHandler() {
    // Timer-triggered sampling for precise timing
    // Trigger ADC conversion
    ADC->SWTRIG.bit.START = 1;
}

void FastADCAudio::configureADC() {
    // Enable ADC clock
    MCLK->APBDMASK.bit.ADC0_ = 1;
    GCLK->PCHCTRL[ADC0_GCLK_ID].reg = GCLK_PCHCTRL_GEN_GCLK1_Val | GCLK_PCHCTRL_CHEN;
    
    // Reset ADC
    ADC->CTRLA.bit.SWRST = 1;
    while(ADC->CTRLA.bit.SWRST || ADC->SYNCBUSY.bit.SWRST);
    
    // Configure ADC for maximum speed
    ADC->CTRLA.reg = ADC_CTRLA_PRESCALER_DIV2;  // Minimum prescaler for max speed
    ADC->CTRLB.reg = ADC_CTRLB_RESSEL_12BIT;    // 12-bit resolution
    ADC->REFCTRL.reg = ADC_REFCTRL_REFSEL_INTVCC1;  // VCC/2 reference
    
    // Configure input pin
    ADC->INPUTCTRL.reg = ADC_INPUTCTRL_MUXPOS_AIN0;  // A0 pin
    
    // Configure sampling time for maximum speed
    ADC->SAMPCTRL.reg = ADC_SAMPCTRL_SAMPLEN(0);  // Minimum sampling time
    
    // Enable ADC
    ADC->CTRLA.bit.ENABLE = 1;
    while(ADC->SYNCBUSY.bit.ENABLE);
    
    // Enable interrupt
    ADC->INTENSET.bit.RESRDY = 1;
    NVIC_EnableIRQ(ADC0_0_IRQn);
    NVIC_SetPriority(ADC0_0_IRQn, 0);  // Highest priority
}

void FastADCAudio::configureTCC() {
    // Configure TCC0 for precise sampling timing
    MCLK->APBCMASK.bit.TCC0_ = 1;
    GCLK->PCHCTRL[TCC0_GCLK_ID].reg = GCLK_PCHCTRL_GEN_GCLK0_Val | GCLK_PCHCTRL_CHEN;
    
    // Reset TCC0
    TCC0->CTRLA.bit.SWRST = 1;
    while (TCC0->CTRLA.bit.SWRST);
    
    // Configure for 22.05kHz sample rate
    uint32_t compare = SystemCoreClock / ADC_SAMPLE_RATE;
    TCC0->PER.reg = compare;
    TCC0->CC[0].reg = compare / 2;
    
    // Enable compare interrupt
    TCC0->INTENSET.bit.MC0 = 1;
    NVIC_EnableIRQ(TCC0_0_IRQn);
    NVIC_SetPriority(TCC0_0_IRQn, 1);  // High priority
}

void FastADCAudio::startSampling() {
    // Clear buffers
    bufferHead = bufferTail = samplesReady = 0;
    
    // Start TCC timer
    TCC0->CTRLA.bit.ENABLE = 1;
    while (TCC0->SYNCBUSY.bit.ENABLE);
}

void FastADCAudio::stopSampling() {
    // Stop TCC timer
    TCC0->CTRLA.bit.ENABLE = 0;
    while (TCC0->SYNCBUSY.bit.ENABLE);
    
    // Disable ADC
    ADC->CTRLA.bit.ENABLE = 0;
    while(ADC->SYNCBUSY.bit.ENABLE);
}

void FastADCAudio::updateAutoGain() {
    static float targetLevel = 0.5f;  // Target 50% of full scale
    static uint32_t lastUpdate = 0;
    
    uint32_t now = millis();
    if (now - lastUpdate < 100) return;  // Update every 100ms
    lastUpdate = now;
    
    if (audioLevel > 0.01f) {  // Avoid division by zero
        float desiredGain = targetLevel / audioLevel;
        desiredGain = constrain(desiredGain, 0.1f, 10.0f);
        
        // Smooth gain changes
        gainFactor = gainFactor * 0.9f + desiredGain * 0.1f;
    }
}

void FastADCAudio::calibrateDCOffset() {
    // Collect 1000 samples for DC offset calculation
    uint32_t sum = 0;
    uint16_t samples = 0;
    
    while (samples < 1000) {
        if (samplesReady > 0) {
            sum += audioBuffer[bufferTail];
            bufferTail = (bufferTail + 1) % ADC_BUFFER_SIZE;
            samplesReady--;
            samples++;
        }
        delayMicroseconds(50);  // Wait between samples
    }
    
    dcOffset = (float)sum / samples;
}

// Interrupt Service Routines
extern "C" void ADC0_0_Handler() {
    FastADCAudio::adcInterruptHandler();
}

extern "C" void TCC0_0_Handler() {
    FastADCAudio::tccInterruptHandler();
    TCC0->INTFLAG.bit.MC0 = 1;  // Clear interrupt flag
}