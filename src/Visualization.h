/**
 * @file Visualization.h
 * @brief Base class for all visualizations
 */

#ifndef VISUALIZATION_H
#define VISUALIZATION_H

#include <Arduino.h>
#include <Adafruit_Protomatter.h>
#include "../Config.h"
#include "../FFTProcessor.h"
#include "../BeatDetector.h"

// Color utilities
struct RGB {
    uint8_t r, g, b;
    
    RGB(uint8_t red = 0, uint8_t green = 0, uint8_t blue = 0) 
        : r(red), g(green), b(blue) {}
    
    uint16_t to565() const {
        return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
    }
    
    static RGB fromHSV(float h, float s, float v);
    static RGB blend(const RGB& a, const RGB& b, float factor);
};

// Base visualization class
class Visualization {
protected:
    Adafruit_Protomatter* matrix;
    uint16_t width;
    uint16_t height;
    bool isPortrait;
    
    // Audio data
    const float* fftMagnitudes;
    const float* bandMagnitudes;
    const BeatDetector* beatDetector;
    float audioLevel;
    
    // Frame timing
    uint32_t frameTime;
    uint32_t deltaTime;
    uint32_t lastFrameTime;
    
    // Common parameters
    float brightness;
    float sensitivity;
    uint8_t colorScheme;
    
    // Helper methods
    void setPixel(int16_t x, int16_t y, const RGB& color);
    void setPixel(int16_t x, int16_t y, uint8_t r, uint8_t g, uint8_t b);
    void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, const RGB& color);
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, const RGB& color);
    void clear();
    
    // Anti-aliased drawing
    void setPixelAA(float x, float y, const RGB& color);
    void drawLineAA(float x0, float y0, float x1, float y1, const RGB& color);
    
public:
    Visualization(Adafruit_Protomatter* m);
    virtual ~Visualization() {}
    
    // Lifecycle methods
    virtual void begin();
    virtual void reset();
    
    // Update with audio data
    virtual void update(const float* fftMags, const float* bandMags, 
                       const BeatDetector* beat, float level) = 0;
    
    // Render to display
    virtual void render() = 0;
    
    // Configuration
    virtual void setBrightness(float b) { brightness = constrain(b, 0.0f, 1.0f); }
    virtual void setSensitivity(float s) { sensitivity = constrain(s, 0.001f, 2.0f); }
    virtual void setColorScheme(uint8_t scheme) { colorScheme = scheme; }
    
    // Get visualization name
    virtual const char* getName() const = 0;
    
    // Handle button press (optional)
    virtual void onButtonPress(uint8_t button) {}
};

#endif // VISUALIZATION_H