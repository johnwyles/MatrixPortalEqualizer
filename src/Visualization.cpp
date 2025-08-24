/**
 * @file Visualization.cpp
 * @brief Base visualization implementation
 */

#include "Visualization.h"
#include <math.h>

// HSV to RGB conversion
RGB RGB::fromHSV(float h, float s, float v) {
    h = fmod(h, 360.0f);
    if (h < 0) h += 360.0f;
    
    float c = v * s;
    float x = c * (1.0f - fabs(fmod(h / 60.0f, 2.0f) - 1.0f));
    float m = v - c;
    
    float r, g, b;
    
    if (h < 60) {
        r = c; g = x; b = 0;
    } else if (h < 120) {
        r = x; g = c; b = 0;
    } else if (h < 180) {
        r = 0; g = c; b = x;
    } else if (h < 240) {
        r = 0; g = x; b = c;
    } else if (h < 300) {
        r = x; g = 0; b = c;
    } else {
        r = c; g = 0; b = x;
    }
    
    return RGB((r + m) * 255, (g + m) * 255, (b + m) * 255);
}

// Blend two colors
RGB RGB::blend(const RGB& a, const RGB& b, float factor) {
    factor = constrain(factor, 0.0f, 1.0f);
    return RGB(
        a.r + (b.r - a.r) * factor,
        a.g + (b.g - a.g) * factor,
        a.b + (b.b - a.b) * factor
    );
}

// Visualization constructor
Visualization::Visualization(Adafruit_Protomatter* m) 
    : matrix(m),
      width(m ? m->width() : 32),
      height(m ? m->height() : 32),
      isPortrait(height > width),
      fftMagnitudes(nullptr),
      bandMagnitudes(nullptr),
      beatDetector(nullptr),
      audioLevel(0.0f),
      frameTime(0),
      deltaTime(0),
      lastFrameTime(0),
      brightness(1.0f),
      sensitivity(1.0f),
      colorScheme(0) {
}

void Visualization::begin() {
    reset();
    lastFrameTime = millis();
}

void Visualization::reset() {
    clear();
}

// Drawing helpers
void Visualization::setPixel(int16_t x, int16_t y, const RGB& color) {
    if (x >= 0 && x < width && y >= 0 && y < height) {
        uint8_t r = color.r * brightness;
        uint8_t g = color.g * brightness;
        uint8_t b = color.b * brightness;
        matrix->drawPixel(x, y, matrix->color565(r, g, b));
    }
}

void Visualization::setPixel(int16_t x, int16_t y, uint8_t r, uint8_t g, uint8_t b) {
    if (x >= 0 && x < width && y >= 0 && y < height) {
        r = r * brightness;
        g = g * brightness;
        b = b * brightness;
        matrix->drawPixel(x, y, matrix->color565(r, g, b));
    }
}

void Visualization::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, const RGB& color) {
    uint8_t r = color.r * brightness;
    uint8_t g = color.g * brightness;
    uint8_t b = color.b * brightness;
    matrix->drawLine(x0, y0, x1, y1, matrix->color565(r, g, b));
}

void Visualization::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, const RGB& color) {
    uint8_t r = color.r * brightness;
    uint8_t g = color.g * brightness;
    uint8_t b = color.b * brightness;
    matrix->fillRect(x, y, w, h, matrix->color565(r, g, b));
}

void Visualization::clear() {
    matrix->fillScreen(0);
}

// Anti-aliased pixel drawing
void Visualization::setPixelAA(float x, float y, const RGB& color) {
    // Get integer coordinates
    int16_t ix = (int16_t)x;
    int16_t iy = (int16_t)y;
    
    // Get fractional parts
    float fx = x - ix;
    float fy = y - iy;
    
    // Calculate weights for 4 surrounding pixels
    float w00 = (1.0f - fx) * (1.0f - fy);
    float w10 = fx * (1.0f - fy);
    float w01 = (1.0f - fx) * fy;
    float w11 = fx * fy;
    
    // Draw weighted pixels
    if (w00 > 0.01f) setPixel(ix, iy, RGB(color.r * w00, color.g * w00, color.b * w00));
    if (w10 > 0.01f) setPixel(ix + 1, iy, RGB(color.r * w10, color.g * w10, color.b * w10));
    if (w01 > 0.01f) setPixel(ix, iy + 1, RGB(color.r * w01, color.g * w01, color.b * w01));
    if (w11 > 0.01f) setPixel(ix + 1, iy + 1, RGB(color.r * w11, color.g * w11, color.b * w11));
}

// Anti-aliased line drawing (Xiaolin Wu's algorithm)
void Visualization::drawLineAA(float x0, float y0, float x1, float y1, const RGB& color) {
    float dx = fabs(x1 - x0);
    float dy = fabs(y1 - y0);
    
    bool steep = dy > dx;
    
    if (steep) {
        float temp = x0; x0 = y0; y0 = temp;
        temp = x1; x1 = y1; y1 = temp;
    }
    
    if (x0 > x1) {
        float temp = x0; x0 = x1; x1 = temp;
        temp = y0; y0 = y1; y1 = temp;
    }
    
    dx = x1 - x0;
    dy = y1 - y0;
    float gradient = dy / dx;
    
    // Handle first endpoint
    float xend = round(x0);
    float yend = y0 + gradient * (xend - x0);
    float xgap = 1.0f - (x0 + 0.5f - floor(x0 + 0.5f));
    int16_t xpxl1 = (int16_t)xend;
    int16_t ypxl1 = (int16_t)yend;
    
    if (steep) {
        setPixel(ypxl1, xpxl1, RGB(color.r * xgap * (1.0f - (yend - ypxl1)), 
                                   color.g * xgap * (1.0f - (yend - ypxl1)),
                                   color.b * xgap * (1.0f - (yend - ypxl1))));
        setPixel(ypxl1 + 1, xpxl1, RGB(color.r * xgap * (yend - ypxl1),
                                       color.g * xgap * (yend - ypxl1),
                                       color.b * xgap * (yend - ypxl1)));
    } else {
        setPixel(xpxl1, ypxl1, RGB(color.r * xgap * (1.0f - (yend - ypxl1)),
                                   color.g * xgap * (1.0f - (yend - ypxl1)),
                                   color.b * xgap * (1.0f - (yend - ypxl1))));
        setPixel(xpxl1, ypxl1 + 1, RGB(color.r * xgap * (yend - ypxl1),
                                       color.g * xgap * (yend - ypxl1),
                                       color.b * xgap * (yend - ypxl1)));
    }
    
    float intery = yend + gradient;
    
    // Handle second endpoint
    xend = round(x1);
    yend = y1 + gradient * (xend - x1);
    xgap = x1 + 0.5f - floor(x1 + 0.5f);
    int16_t xpxl2 = (int16_t)xend;
    int16_t ypxl2 = (int16_t)yend;
    
    // Main loop
    for (int16_t x = xpxl1 + 1; x < xpxl2; x++) {
        int16_t y = (int16_t)intery;
        float fpart = intery - y;
        
        if (steep) {
            setPixel(y, x, RGB(color.r * (1.0f - fpart),
                              color.g * (1.0f - fpart),
                              color.b * (1.0f - fpart)));
            setPixel(y + 1, x, RGB(color.r * fpart,
                                  color.g * fpart,
                                  color.b * fpart));
        } else {
            setPixel(x, y, RGB(color.r * (1.0f - fpart),
                              color.g * (1.0f - fpart),
                              color.b * (1.0f - fpart)));
            setPixel(x, y + 1, RGB(color.r * fpart,
                                  color.g * fpart,
                                  color.b * fpart));
        }
        
        intery += gradient;
    }
}