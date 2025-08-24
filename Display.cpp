/**
 * @file Display.cpp
 * @brief LED Matrix display control implementation
 */

#include "Display.h"

// Matrix Portal M4 pin definitions
uint8_t Display::rgbPins[6] = {7, 8, 9, 10, 11, 12};
uint8_t Display::addrPins[5] = {17, 18, 19, 20, 21};
const uint8_t Display::clockPin = 14;
const uint8_t Display::latchPin = 15;
const uint8_t Display::oePin = 16;

Display::Display() :
    _matrix(nullptr),
    _width(MATRIX_WIDTH),
    _height(MATRIX_HEIGHT),
    _brightness(DEFAULT_BRIGHTNESS),
    _orientation(LANDSCAPE),
    _doubleBuffer(true),
    _lastFrameTime(0),
    _fps(0),
    _frameCount(0),
    _fpsUpdateTime(0) {
}

Display::~Display() {
    if (_matrix) {
        delete _matrix;
        _matrix = nullptr;
    }
}

bool Display::begin() {
    // Detect orientation based on matrix dimensions
    detectOrientation();
    
    // Calculate address lines needed
    uint8_t addrCount = 4;  // Default for 32 pixel high matrices
    if (_height == 16) addrCount = 3;
    else if (_height == 64) addrCount = 5;
    
    // Create matrix object
    _matrix = new Adafruit_Protomatter(
        _width,
        6,           // Bit depth
        1,           // Number of parallel chains
        rgbPins,
        addrCount,
        addrPins,
        clockPin,
        latchPin,
        oePin,
        _doubleBuffer
    );
    
    if (!_matrix) {
        return false;
    }
    
    // Initialize matrix
    ProtomatterStatus status = _matrix->begin();
    if (status != PROTOMATTER_OK) {
        delete _matrix;
        _matrix = nullptr;
        return false;
    }
    
    // Brightness is controlled via color values in Protomatter
    
    // Clear display
    clear();
    show();
    
    _lastFrameTime = millis();
    _fpsUpdateTime = millis();
    
    return true;
}

void Display::clear() {
    if (_matrix) {
        _matrix->fillScreen(0);
    }
}

void Display::show() {
    if (_matrix) {
        _matrix->show();
        updateFPS();
    }
}

void Display::setBrightness(uint8_t level) {
    _brightness = level;
    // Note: Protomatter doesn't have setBrightness - brightness is controlled via color values
}

uint8_t Display::getBrightness() const {
    return _brightness;
}

void Display::drawPixel(uint8_t x, uint8_t y, uint32_t color) {
    if (_matrix && x < _width && y < _height) {
        // Extract RGB components
        uint8_t r = (color >> 16) & 0xFF;
        uint8_t g = (color >> 8) & 0xFF;
        uint8_t b = color & 0xFF;
        
        // Convert to 16-bit color for Protomatter
        uint16_t color16 = _matrix->color565(r, g, b);
        _matrix->drawPixel(x, y, color16);
    }
}

void Display::drawPixelWithBrightness(uint8_t x, uint8_t y, uint32_t color, uint8_t brightness) {
    if (_matrix && x < _width && y < _height) {
        // Extract RGB components
        uint8_t r = (color >> 16) & 0xFF;
        uint8_t g = (color >> 8) & 0xFF;
        uint8_t b = color & 0xFF;
        
        // Scale by brightness
        r = scaleByBrightness(r, brightness);
        g = scaleByBrightness(g, brightness);
        b = scaleByBrightness(b, brightness);
        
        // Convert to 16-bit color for Protomatter
        uint16_t color16 = _matrix->color565(r, g, b);
        _matrix->drawPixel(x, y, color16);
    }
}

void Display::drawLine(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint32_t color) {
    if (_matrix) {
        uint8_t r = (color >> 16) & 0xFF;
        uint8_t g = (color >> 8) & 0xFF;
        uint8_t b = color & 0xFF;
        uint16_t color16 = _matrix->color565(r, g, b);
        _matrix->drawLine(x0, y0, x1, y1, color16);
    }
}

void Display::fillRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint32_t color) {
    if (_matrix) {
        uint8_t r = (color >> 16) & 0xFF;
        uint8_t g = (color >> 8) & 0xFF;
        uint8_t b = color & 0xFF;
        uint16_t color16 = _matrix->color565(r, g, b);
        _matrix->fillRect(x, y, w, h, color16);
    }
}

void Display::drawBar(uint8_t band, float height, uint32_t color) {
    if (!_matrix) return;
    
    uint8_t numBands = getNumBands();
    if (band >= numBands) return;
    
    // Calculate bar dimensions based on orientation
    uint8_t barWidth, maxHeight, x, y;
    
    if (_orientation == LANDSCAPE) {
        barWidth = _width / numBands;
        maxHeight = _height;
        x = band * barWidth;
        y = _height - 1;
    } else {
        barWidth = _width / numBands;
        maxHeight = _height;
        x = band * barWidth;
        y = _height - 1;
    }
    
    // Calculate actual bar height
    uint8_t barHeight = (uint8_t)(height * maxHeight);
    if (barHeight > maxHeight) barHeight = maxHeight;
    
    // Draw the bar
    for (uint8_t i = 0; i < barHeight; i++) {
        // Apply gradient effect - brighter at top
        uint8_t brightness = 255 - (i * 128 / maxHeight);
        
        for (uint8_t j = 0; j < barWidth - 1; j++) {
            drawPixelWithBrightness(x + j, y - i, color, brightness);
        }
    }
}

Display::Orientation Display::getOrientation() const {
    return _orientation;
}

uint8_t Display::getWidth() const {
    return _width;
}

uint8_t Display::getHeight() const {
    return _height;
}

uint8_t Display::getNumBands() const {
    if (_orientation == LANDSCAPE) {
        return (_width >= 64) ? 32 : 16;
    } else {
        return 16;
    }
}

uint32_t Display::HSVtoRGB(uint16_t h, uint8_t s, uint8_t v) {
    uint8_t r, g, b;
    
    h = h % 360;
    uint8_t region = h / 60;
    uint8_t remainder = (h % 60) * 255 / 60;
    
    uint8_t p = (v * (255 - s)) / 255;
    uint8_t q = (v * (255 - ((s * remainder) / 255))) / 255;
    uint8_t t = (v * (255 - ((s * (255 - remainder)) / 255))) / 255;
    
    switch (region) {
        case 0: r = v; g = t; b = p; break;
        case 1: r = q; g = v; b = p; break;
        case 2: r = p; g = v; b = t; break;
        case 3: r = p; g = q; b = v; break;
        case 4: r = t; g = p; b = v; break;
        default: r = v; g = p; b = q; break;
    }
    
    return Color(r, g, b);
}

uint32_t Display::Color(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
}

uint32_t Display::fadeColor(uint32_t color, uint8_t amount) {
    uint8_t r = ((color >> 16) & 0xFF) * amount / 255;
    uint8_t g = ((color >> 8) & 0xFF) * amount / 255;
    uint8_t b = (color & 0xFF) * amount / 255;
    return Color(r, g, b);
}

uint32_t Display::blendColors(uint32_t color1, uint32_t color2, uint8_t blend) {
    uint8_t r1 = (color1 >> 16) & 0xFF;
    uint8_t g1 = (color1 >> 8) & 0xFF;
    uint8_t b1 = color1 & 0xFF;
    
    uint8_t r2 = (color2 >> 16) & 0xFF;
    uint8_t g2 = (color2 >> 8) & 0xFF;
    uint8_t b2 = color2 & 0xFF;
    
    uint8_t r = r1 + ((r2 - r1) * blend / 255);
    uint8_t g = g1 + ((g2 - g1) * blend / 255);
    uint8_t b = b1 + ((b2 - b1) * blend / 255);
    
    return Color(r, g, b);
}

uint32_t Display::getRainbow(uint8_t pos) {
    // Use HSV color wheel
    uint16_t hue = (pos * 360) / 256;
    return HSVtoRGB(hue, 255, 255);
}

void Display::setDoubleBuffer(bool enable) {
    _doubleBuffer = enable;
    // Note: Changing double buffer requires reinitializing the matrix
}

float Display::getFPS() const {
    return _fps;
}

// Private methods

void Display::detectOrientation() {
    if (_width > _height) {
        _orientation = LANDSCAPE;
    } else if (_height > _width) {
        _orientation = PORTRAIT;
    } else {
        // Square matrix, default to landscape
        _orientation = LANDSCAPE;
    }
}

void Display::updateFPS() {
    _frameCount++;
    uint32_t now = millis();
    
    if (now - _fpsUpdateTime >= 1000) {
        _fps = (float)_frameCount * 1000.0f / (now - _fpsUpdateTime);
        _frameCount = 0;
        _fpsUpdateTime = now;
    }
    
    _lastFrameTime = now;
}

uint8_t Display::scaleByBrightness(uint8_t value, uint8_t brightness) {
    return (uint16_t)value * brightness / 255;
}