/**
 * @file USBAudio.cpp
 * @brief High-speed CDC Serial Audio Streaming Implementation
 * 
 * Streams audio data over USB CDC serial at 2Mbps for real-time visualization
 */

#include "USBAudio.h"

// Static member definitions
int16_t USBAudio::audioBuffer[AUDIO_BUFFER_SIZE];
volatile size_t USBAudio::bufferHead = 0;
volatile size_t USBAudio::bufferTail = 0;
volatile size_t USBAudio::bufferCount = 0;
bool USBAudio::deviceConnected = false;
void (*USBAudio::audioCallback)(int16_t* buffer, size_t samples) = nullptr;

// Protocol constants for CDC streaming
#define AUDIO_PACKET_HEADER 0xAA55  // Packet sync header
#define AUDIO_PACKET_FOOTER 0x55AA  // Packet sync footer

USBAudio::USBAudio() {
    memset(audioBuffer, 0, sizeof(audioBuffer));
}

USBAudio::~USBAudio() {
}

bool USBAudio::begin() {
    // Initialize high-speed serial for audio streaming
    // 2Mbps is sufficient for 44.1kHz 16-bit stereo (1.41Mbps required)
    Serial.begin(2000000);
    
    // Wait for serial to be ready
    uint32_t start = millis();
    while (!Serial && (millis() - start < 1000)) {
        delay(10);
    }
    
    // Send initialization handshake
    Serial.println("MATRIX_PORTAL_AUDIO_V1");
    
    return true;
}

bool USBAudio::isConnected() const {
    return Serial && Serial.dtr();
}

uint16_t USBAudio::getSampleRate() const {
    return AUDIO_SAMPLE_RATE;
}

bool USBAudio::getAudioBuffer(int16_t* buffer, size_t samples) {
    if (!buffer || samples == 0 || bufferCount == 0) {
        return false;
    }
    
    size_t samplesToCopy = min(samples, bufferCount);
    
    // Copy samples from circular buffer
    for (size_t i = 0; i < samplesToCopy; i++) {
        buffer[i] = audioBuffer[bufferTail];
        bufferTail = (bufferTail + 1) % AUDIO_BUFFER_SIZE;
        bufferCount--;
    }
    
    return samplesToCopy > 0;
}

void USBAudio::setAudioCallback(void (*callback)(int16_t* buffer, size_t samples)) {
    audioCallback = callback;
}

size_t USBAudio::available() const {
    return bufferCount;
}

void USBAudio::clearBuffer() {
    bufferHead = 0;
    bufferTail = 0;
    bufferCount = 0;
    memset(audioBuffer, 0, sizeof(audioBuffer));
}

uint8_t USBAudio::getBufferLevel() const {
    return (bufferCount * 100) / AUDIO_BUFFER_SIZE;
}

void USBAudio::update() {
    // Check connection status
    bool connected = isConnected();
    
    if (connected && !deviceConnected) {
        // Just connected
        deviceConnected = true;
        clearBuffer();
        // Serial.println("CONNECTED");
    } else if (!connected && deviceConnected) {
        // Just disconnected
        deviceConnected = false;
        clearBuffer();
    }
    
    // Process incoming audio data if connected
    if (deviceConnected) {
        bool dataReceived = processCDCStream();
        
        // INSTANT processing - no delays
        if (!dataReceived && Serial.available() >= 2) {
            while (Serial.available() >= 2 && bufferCount < (AUDIO_BUFFER_SIZE - 1)) {
                uint8_t lowByte = Serial.read();
                uint8_t highByte = Serial.read();
                int16_t sample = (int16_t)(lowByte | (highByte << 8));
                audioBuffer[bufferHead] = sample;
                bufferHead = (bufferHead + 1) % AUDIO_BUFFER_SIZE;
                bufferCount++;
                dataReceived = true;
            }
        }
    }
}

bool USBAudio::processCDCStream() {
    // Simplified: Just read all available data as audio samples
    // No packet headers - direct audio data processing
    
    if (Serial.available() < 2) {  // Need at least one sample - REDUCE LATENCY
        return false;
    }
    
    bool dataProcessed = false;
    
    // Read available data directly as 16-bit samples
    while (Serial.available() >= 2 && bufferCount < (AUDIO_BUFFER_SIZE - 1)) {
        // Read left and right channels (4 bytes total)
        int16_t left = Serial.read() | (Serial.read() << 8);
        int16_t right = Serial.read() | (Serial.read() << 8);
        
        // Add to circular buffer (interleaved stereo)
        audioBuffer[bufferHead] = left;
        bufferHead = (bufferHead + 1) % AUDIO_BUFFER_SIZE;
        bufferCount++;
        
        if (bufferCount < AUDIO_BUFFER_SIZE) {
            audioBuffer[bufferHead] = right;
            bufferHead = (bufferHead + 1) % AUDIO_BUFFER_SIZE;
            bufferCount++;
        }
        
        dataProcessed = true;
    }
    
    return dataProcessed;
}

void USBAudio::generateTestPattern() {
    // NO MORE FAKE BULLSHIT - REAL AUDIO ONLY
}

void USBAudio::sendStatus() {
    // Send status information to host
    if (Serial && deviceConnected) {
        Serial.print("STATUS:");
        Serial.print(bufferCount);
        Serial.print(",");
        Serial.print(getBufferLevel());
        Serial.println();
    }
}