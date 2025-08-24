/**
 * @file Display.h
 * @brief LED Matrix display control for Matrix Portal M4
 * 
 * Manages the RGB LED matrix display including orientation detection,
 * per-pixel brightness control, and efficient rendering.
 */

#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include <Adafruit_Protomatter.h>
#include "Config.h"

class Display {
public:
    enum Orientation {
        LANDSCAPE,  // 64x32 or 32x32
        PORTRAIT    // 32x64
    };
    
    Display();
    ~Display();
    
    /**
     * Initialize the LED matrix display
     * @return true if initialization successful
     */
    bool begin();
    
    /**
     * Clear the display buffer
     */
    void clear();
    
    /**
     * Update the physical display with buffer contents
     */
    void show();
    
    /**
     * Set global brightness level
     * @param level Brightness 0-255
     */
    void setBrightness(uint8_t level);
    
    /**
     * Get current brightness level
     * @return Brightness 0-255
     */
    uint8_t getBrightness() const;
    
    /**
     * Draw a pixel with full brightness
     * @param x X coordinate
     * @param y Y coordinate
     * @param color 24-bit RGB color
     */
    void drawPixel(uint8_t x, uint8_t y, uint32_t color);
    
    /**
     * Draw a pixel with specific brightness
     * @param x X coordinate
     * @param y Y coordinate
     * @param color 24-bit RGB color
     * @param brightness Per-pixel brightness 0-255
     */
    void drawPixelWithBrightness(uint8_t x, uint8_t y, uint32_t color, uint8_t brightness);
    
    /**
     * Draw a line
     * @param x0 Start X
     * @param y0 Start Y
     * @param x1 End X
     * @param y1 End Y
     * @param color 24-bit RGB color
     */
    void drawLine(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint32_t color);
    
    /**
     * Draw a filled rectangle
     * @param x X coordinate
     * @param y Y coordinate
     * @param w Width
     * @param h Height
     * @param color 24-bit RGB color
     */
    void fillRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint32_t color);
    
    /**
     * Draw a vertical bar (for spectrum analyzer)
     * @param band Band index
     * @param height Bar height (0.0-1.0)
     * @param color 24-bit RGB color
     */
    void drawBar(uint8_t band, float height, uint32_t color);
    
    /**
     * Get detected orientation
     * @return Current orientation
     */
    Orientation getOrientation() const;
    
    /**
     * Get display width
     * @return Width in pixels
     */
    uint8_t getWidth() const;
    
    /**
     * Get display height
     * @return Height in pixels
     */
    uint8_t getHeight() const;
    
    /**
     * Get number of frequency bands for current orientation
     * @return Number of bands
     */
    uint8_t getNumBands() const;
    
    /**
     * Convert HSV to RGB color
     * @param h Hue (0-360)
     * @param s Saturation (0-255)
     * @param v Value/brightness (0-255)
     * @return 24-bit RGB color
     */
    static uint32_t HSVtoRGB(uint16_t h, uint8_t s, uint8_t v);
    
    /**
     * Create color from RGB components
     * @param r Red (0-255)
     * @param g Green (0-255)
     * @param b Blue (0-255)
     * @return 24-bit RGB color
     */
    static uint32_t Color(uint8_t r, uint8_t g, uint8_t b);
    
    /**
     * Fade color by amount
     * @param color Original color
     * @param amount Fade amount (0-255, 0=black, 255=original)
     * @return Faded color
     */
    static uint32_t fadeColor(uint32_t color, uint8_t amount);
    
    /**
     * Blend two colors
     * @param color1 First color
     * @param color2 Second color
     * @param blend Blend amount (0=color1, 255=color2)
     * @return Blended color
     */
    static uint32_t blendColors(uint32_t color1, uint32_t color2, uint8_t blend);
    
    /**
     * Get rainbow color for position
     * @param pos Position (0-255)
     * @return Rainbow color
     */
    static uint32_t getRainbow(uint8_t pos);
    
    /**
     * Enable/disable double buffering
     * @param enable true to enable
     */
    void setDoubleBuffer(bool enable);
    
    /**
     * Get current frame rate
     * @return FPS
     */
    float getFPS() const;
    
    /**
     * Get the underlying Protomatter matrix object
     * @return Pointer to Adafruit_Protomatter
     */
    Adafruit_Protomatter* getMatrix() { return _matrix; }
    
private:
    // Display object
    Adafruit_Protomatter* _matrix;
    
    // Display properties
    uint8_t _width;
    uint8_t _height;
    uint8_t _brightness;
    Orientation _orientation;
    bool _doubleBuffer;
    
    // Frame rate tracking
    uint32_t _lastFrameTime;
    float _fps;
    uint32_t _frameCount;
    uint32_t _fpsUpdateTime;
    
    // Pin definitions for Matrix Portal M4
    static uint8_t rgbPins[6];
    static uint8_t addrPins[5];
    static const uint8_t clockPin;
    static const uint8_t latchPin;
    static const uint8_t oePin;
    
    // Internal methods
    void detectOrientation();
    void updateFPS();
    uint8_t scaleByBrightness(uint8_t value, uint8_t brightness);
};

#endif // DISPLAY_H