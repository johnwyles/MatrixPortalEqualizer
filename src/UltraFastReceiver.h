/**
 * @file UltraFastReceiver.h
 * @brief Ultra-fast audio packet receiver for Matrix Portal M4
 * 
 * Receives pre-computed FFT bands from Python streamer for <50ms latency
 */

#ifndef ULTRA_FAST_RECEIVER_H
#define ULTRA_FAST_RECEIVER_H

#include <Arduino.h>

// Packet configuration matching Python streamer
#define AUDIO_PACKET_SIZE 76      // Fixed packet size: 4+4+4+(16*4) bytes
#define NUM_FREQUENCY_BANDS 16    // 16 frequency bands for visualization
#define MAX_PACKET_AGE_MS 100     // Discard packets older than 100ms

struct AudioPacket {
    uint32_t timestamp;           // Microsecond timestamp
    float audioLevel;             // RMS audio level (0-1)
    float peakLevel;              // Peak level (0-1)
    float bands[NUM_FREQUENCY_BANDS];  // Frequency band magnitudes (0-1)
    
    // Timing information
    uint32_t receivedTime;        // When packet was received (micros())
    
    bool isValid() const {
        return audioLevel >= 0.0f && audioLevel <= 1.0f && 
               peakLevel >= 0.0f && peakLevel <= 1.0f;
    }
    
    uint32_t getAge() const {
        return (micros() - receivedTime) / 1000;  // Age in milliseconds
    }
    
    bool isStale() const {
        return getAge() > MAX_PACKET_AGE_MS;
    }
};

class UltraFastReceiver {
private:
    // Packet buffers for double buffering
    AudioPacket currentPacket;
    AudioPacket processingPacket;
    volatile bool newPacketReady;
    
    // Serial receive state
    uint8_t receiveBuffer[AUDIO_PACKET_SIZE];
    uint16_t bytesReceived;
    uint32_t lastReceiveTime;
    
    // Performance metrics
    uint32_t packetsReceived;
    uint32_t packetsDropped;
    uint32_t averageLatency;
    uint16_t maxProcessingTime;
    
    // Configuration
    uint32_t serialBaudRate;
    bool debugOutput;
    
    // Private methods
    bool parsePacket(const uint8_t* data);
    void updateMetrics();
    bool validatePacket(const AudioPacket& packet);
    
public:
    UltraFastReceiver(uint32_t baudRate = 2000000);
    ~UltraFastReceiver();
    
    // Initialization
    bool begin();
    void end();
    
    // Data access
    bool hasNewData();
    bool getAudioPacket(AudioPacket& packet);
    const AudioPacket& getCurrentPacket() const;
    
    // Audio data convenience methods
    float getAudioLevel();
    float getPeakLevel();
    bool getFrequencyBands(float* bands, uint16_t maxBands = NUM_FREQUENCY_BANDS);
    float getBand(uint8_t bandIndex);
    
    // Communication
    void update();  // Call frequently in main loop
    bool isConnected();
    uint32_t getLastReceiveTime();
    
    // Configuration
    void setBaudRate(uint32_t rate);
    void setDebugOutput(bool enable);
    
    // Performance monitoring
    uint32_t getPacketsReceived();
    uint32_t getPacketsDropped();
    float getDropRate();
    uint32_t getAverageLatency();
    uint16_t getMaxProcessingTime();
    void resetMetrics();
    
    // Status
    void printStatus();
    bool isReceivingData();
    uint32_t getDataRate();  // Bytes per second
};

// Global instance
extern UltraFastReceiver ultraReceiver;

// Inline performance-critical methods
inline bool UltraFastReceiver::hasNewData() {
    return newPacketReady;
}

inline float UltraFastReceiver::getAudioLevel() {
    return currentPacket.audioLevel;
}

inline float UltraFastReceiver::getPeakLevel() {
    return currentPacket.peakLevel;
}

inline float UltraFastReceiver::getBand(uint8_t bandIndex) {
    return (bandIndex < NUM_FREQUENCY_BANDS) ? currentPacket.bands[bandIndex] : 0.0f;
}

inline uint32_t UltraFastReceiver::getLastReceiveTime() {
    return lastReceiveTime;
}

inline bool UltraFastReceiver::isConnected() {
    return (millis() - lastReceiveTime) < 1000;  // Connected if data within 1 second
}

#endif // ULTRA_FAST_RECEIVER_H