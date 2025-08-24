/**
 * @file Waveform.h
 * @brief Audio waveform visualization - simple and effective
 */

#ifndef WAVEFORM_H
#define WAVEFORM_H

#include "Visualization.h"
#include <stdint.h>

class Waveform : public Visualization {
private:
    uint8_t* waveBuffer;
    uint8_t bufferPos;
    float smoothedLevel;
    float* sampleHistory;
    uint8_t historyPos;
    
    RGB waveColor;
    bool colorMode; // false = mono, true = reactive

public:
    Waveform(Adafruit_Protomatter* matrix);
    virtual ~Waveform();
    
    virtual void begin() override;
    virtual void reset() override;
    virtual void update(const float* fftMags, const float* bandMags, 
                       const BeatDetector* beat, float level) override;
    virtual void render() override;
    virtual void onButtonPress(uint8_t button) override;
    
    virtual const char* getName() const override { return "Waveform"; }
    
    void setColor(RGB color) { waveColor = color; }
    void toggleColorMode() { colorMode = !colorMode; }
};

#endif // WAVEFORM_H