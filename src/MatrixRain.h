/**
 * @file MatrixRain.h
 * @brief Digital rain effect inspired by The Matrix
 */

#ifndef MATRIX_RAIN_H
#define MATRIX_RAIN_H

#include "Visualization.h"

struct RainDrop {
    float y;
    float speed;
    uint8_t brightness;
    uint8_t character;
    bool active;
};

class MatrixRain : public Visualization {
private:
    // Rain columns
    RainDrop* drops;
    uint8_t numColumns;
    
    // Character buffer
    uint8_t* charBuffer;
    uint8_t* brightnessBuffer;
    
    // Audio reactive parameters
    float spawnRate;
    float baseSpeed;
    float speedVariation;
    
    // Color settings
    RGB primaryColor;
    RGB headColor;
    bool classicMode;  // Green phosphor look
    
    // Helper methods
    void spawnDrop(uint8_t column);
    uint8_t getRandomChar();
    void updateColumn(uint8_t col);
    
public:
    MatrixRain(Adafruit_Protomatter* m);
    ~MatrixRain();
    
    void begin() override;
    void reset() override;
    void update(const float* fftMags, const float* bandMags, 
               const BeatDetector* beat, float level) override;
    void render() override;
    
    const char* getName() const override { return "Matrix Rain"; }
    
    void onButtonPress(uint8_t button) override;
};

#endif // MATRIX_RAIN_H