/**
 * @file USBAudio.h  
 * @brief TinyUSB Audio implementation for Matrix Portal M4
 */

#ifndef USB_AUDIO_H
#define USB_AUDIO_H

#include <Arduino.h>
#include "Config.h"

// Audio configuration
#define AUDIO_SAMPLE_RATE    44100
#define AUDIO_CHANNELS       2
#define AUDIO_BITS_PER_SAMPLE 16
// Use buffer size from Config.h
// #define AUDIO_BUFFER_SIZE    1024
#define AUDIO_FRAME_SIZE     (AUDIO_CHANNELS * (AUDIO_BITS_PER_SAMPLE / 8))

class USBAudio {
private:
    static int16_t audioBuffer[AUDIO_BUFFER_SIZE];
    static volatile size_t bufferHead;
    static volatile size_t bufferTail;
    static volatile size_t bufferCount;
    static bool deviceConnected;
    static void (*audioCallback)(int16_t* buffer, size_t samples);
    
    // Internal methods
    bool processCDCStream();
    void generateTestPattern();
    void sendStatus();
    
public:
    USBAudio();
    ~USBAudio();
    
    bool begin();
    bool isConnected() const;
    uint16_t getSampleRate() const;
    bool getAudioBuffer(int16_t* buffer, size_t samples);
    void setAudioCallback(void (*callback)(int16_t* buffer, size_t samples));
    size_t available() const;
    void clearBuffer();
    uint8_t getBufferLevel() const;
    void update();
};

#endif // USB_AUDIO_H