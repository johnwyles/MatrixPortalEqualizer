/**
 * @file UltraFastReceiver.cpp
 * @brief Implementation of ultra-fast audio packet receiver
 */

#include "UltraFastReceiver.h"

// Global instance
UltraFastReceiver ultraReceiver;

UltraFastReceiver::UltraFastReceiver(uint32_t baudRate) 
    : serialBaudRate(baudRate), debugOutput(false) {
    
    // Initialize packet buffers
    memset(&currentPacket, 0, sizeof(AudioPacket));
    memset(&processingPacket, 0, sizeof(AudioPacket));
    memset(receiveBuffer, 0, sizeof(receiveBuffer));
    
    // Initialize state
    newPacketReady = false;
    bytesReceived = 0;
    lastReceiveTime = 0;
    
    // Initialize metrics
    packetsReceived = 0;
    packetsDropped = 0;
    averageLatency = 0;
    maxProcessingTime = 0;
}

UltraFastReceiver::~UltraFastReceiver() {
    end();
}

bool UltraFastReceiver::begin() {
    // Initialize high-speed serial
    Serial.begin(serialBaudRate);
    
    // Wait for serial to be ready with timeout
    uint32_t start = millis();
    while (!Serial && (millis() - start < 2000)) {
        delay(10);
    }
    
    if (!Serial) {
        return false;
    }
    
    // Clear receive buffer
    Serial.flush();
    while (Serial.available()) {
        Serial.read();
    }
    
    // Reset state
    bytesReceived = 0;
    newPacketReady = false;
    lastReceiveTime = millis();
    
    if (debugOutput) {
        Serial.println("UltraFastReceiver initialized");
    }
    
    return true;
}

void UltraFastReceiver::end() {
    Serial.end();
}

void UltraFastReceiver::update() {
    uint32_t updateStart = micros();
    
    // Process available serial data
    while (Serial.available() && (micros() - updateStart) < 1000) {  // Max 1ms processing time
        uint8_t byte = Serial.read();
        
        receiveBuffer[bytesReceived++] = byte;
        
        // Check if we have a complete packet
        if (bytesReceived >= AUDIO_PACKET_SIZE) {
            if (parsePacket(receiveBuffer)) {
                packetsReceived++;
                lastReceiveTime = millis();
                newPacketReady = true;
                
                // Update latency metrics
                updateMetrics();
            } else {
                packetsDropped++;
            }
            
            // Reset receive buffer
            bytesReceived = 0;
        }
    }
    
    // Track maximum processing time
    uint16_t processingTime = micros() - updateStart;
    if (processingTime > maxProcessingTime) {
        maxProcessingTime = processingTime;
    }
    
    // Handle buffer overflow
    if (bytesReceived >= AUDIO_PACKET_SIZE) {
        bytesReceived = 0;  // Reset on overflow
        packetsDropped++;
    }
}

bool UltraFastReceiver::parsePacket(const uint8_t* data) {
    if (!data) return false;
    
    // Parse packet data directly from buffer
    AudioPacket newPacket;
    
    // Extract timestamp (4 bytes)
    newPacket.timestamp = *((uint32_t*)&data[0]);
    
    // Extract audio and peak levels (8 bytes)
    newPacket.audioLevel = *((float*)&data[4]);
    newPacket.peakLevel = *((float*)&data[8]);
    
    // Extract frequency bands (64 bytes)
    for (uint8_t i = 0; i < NUM_FREQUENCY_BANDS; i++) {
        newPacket.bands[i] = *((float*)&data[12 + i * 4]);
    }
    
    // Set receive timestamp
    newPacket.receivedTime = micros();
    
    // Validate packet
    if (!validatePacket(newPacket)) {
        return false;
    }
    
    // Copy to current packet (atomic operation)
    memcpy(&currentPacket, &newPacket, sizeof(AudioPacket));
    
    return true;
}

bool UltraFastReceiver::validatePacket(const AudioPacket& packet) {
    // Check audio levels are in valid range
    if (packet.audioLevel < 0.0f || packet.audioLevel > 1.0f) {
        return false;
    }
    
    if (packet.peakLevel < 0.0f || packet.peakLevel > 1.0f) {
        return false;
    }
    
    // Check frequency bands are in valid range
    for (uint8_t i = 0; i < NUM_FREQUENCY_BANDS; i++) {
        if (packet.bands[i] < 0.0f || packet.bands[i] > 10.0f) {  // Allow some headroom for peaks
            return false;
        }
    }
    
    // Check timestamp is reasonable (not too far in the future)
    uint32_t currentTime = micros();
    uint32_t timeDiff = currentTime - packet.timestamp;
    if (timeDiff > 5000000) {  // More than 5 seconds is suspicious
        return false;
    }
    
    return true;
}

void UltraFastReceiver::updateMetrics() {
    // Calculate end-to-end latency
    uint32_t currentTime = micros();
    uint32_t latency = currentTime - currentPacket.timestamp;
    
    // Handle timestamp wraparound
    if (latency > 1000000) {  // More than 1 second suggests wraparound
        latency = 0;
    }
    
    // Update rolling average latency
    static uint8_t sampleCount = 0;
    if (sampleCount < 100) {
        averageLatency = (averageLatency * sampleCount + latency) / (sampleCount + 1);
        sampleCount++;
    } else {
        averageLatency = (averageLatency * 99 + latency) / 100;  // Rolling average
    }
}

bool UltraFastReceiver::getAudioPacket(AudioPacket& packet) {
    if (!newPacketReady) {
        return false;
    }
    
    // Copy current packet
    memcpy(&packet, &currentPacket, sizeof(AudioPacket));
    newPacketReady = false;
    
    return true;
}

const AudioPacket& UltraFastReceiver::getCurrentPacket() const {
    return currentPacket;
}

bool UltraFastReceiver::getFrequencyBands(float* bands, uint16_t maxBands) {
    if (!bands || maxBands == 0) {
        return false;
    }
    
    uint16_t copyBands = min(maxBands, (uint16_t)NUM_FREQUENCY_BANDS);
    
    for (uint16_t i = 0; i < copyBands; i++) {
        bands[i] = currentPacket.bands[i];
    }
    
    // Fill remaining with zeros if needed
    for (uint16_t i = copyBands; i < maxBands; i++) {
        bands[i] = 0.0f;
    }
    
    return true;
}

void UltraFastReceiver::setBaudRate(uint32_t rate) {
    if (rate != serialBaudRate) {
        serialBaudRate = rate;
        Serial.end();
        delay(10);
        begin();
    }
}

void UltraFastReceiver::setDebugOutput(bool enable) {
    debugOutput = enable;
}

uint32_t UltraFastReceiver::getPacketsReceived() {
    return packetsReceived;
}

uint32_t UltraFastReceiver::getPacketsDropped() {
    return packetsDropped;
}

float UltraFastReceiver::getDropRate() {
    uint32_t total = packetsReceived + packetsDropped;
    return (total > 0) ? ((float)packetsDropped / total * 100.0f) : 0.0f;
}

uint32_t UltraFastReceiver::getAverageLatency() {
    return averageLatency;
}

uint16_t UltraFastReceiver::getMaxProcessingTime() {
    return maxProcessingTime;
}

void UltraFastReceiver::resetMetrics() {
    packetsReceived = 0;
    packetsDropped = 0;
    averageLatency = 0;
    maxProcessingTime = 0;
}

bool UltraFastReceiver::isReceivingData() {
    return (millis() - lastReceiveTime) < 500;  // Data within last 500ms
}

uint32_t UltraFastReceiver::getDataRate() {
    static uint32_t lastPacketCount = 0;
    static uint32_t lastTime = 0;
    
    uint32_t now = millis();
    if (now - lastTime >= 1000) {  // Update every second
        uint32_t packetDelta = packetsReceived - lastPacketCount;
        uint32_t bytesPerSecond = packetDelta * AUDIO_PACKET_SIZE;
        
        lastPacketCount = packetsReceived;
        lastTime = now;
        
        return bytesPerSecond;
    }
    
    return 0;
}

void UltraFastReceiver::printStatus() {
    if (!debugOutput) return;
    
    Serial.print("UltraReceiver - Pkts: ");
    Serial.print(packetsReceived);
    Serial.print(" Drops: ");
    Serial.print(packetsDropped);
    Serial.print(" DropRate: ");
    Serial.print(getDropRate(), 1);
    Serial.print("% Latency: ");
    Serial.print(averageLatency / 1000.0f, 1);
    Serial.print("ms ProcTime: ");
    Serial.print(maxProcessingTime);
    Serial.print("us DataRate: ");
    Serial.print(getDataRate() / 1024.0f, 1);
    Serial.println("KB/s");
}