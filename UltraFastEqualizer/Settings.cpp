/**
 * @file Settings.cpp
 * @brief Runtime settings management implementation
 */

#include "Settings.h"

// Create a FlashStorage object for settings
FlashStorage(flash_store, Settings::Config);

// Global settings instance
Settings settings;

// Visualization mode names
const char* const VISUALIZATION_NAMES[] = {
    "Spectrum Bars",
    "Waveform",
    "VU Meter",
    "Waterfall",
    "Plasma Vortex",
    "Lorenz Attractor",
    "Reaction-Diffusion",
    "Julia Set",
    "Particle Flow",
    "Matrix Rain"
};

// Fall speed names
const char* const FALL_SPEED_NAMES[] = {
    "Instant",
    "Fast",
    "Medium",
    "Slow",
    "Gravity",
    "Elastic"
};

// NeoPixel mode names
const char* const NEOPIXEL_MODE_NAMES[] = {
    "Level Meter",
    "Frequency Color",
    "Beat Flash",
    "Mode Indicator",
    "Peak Warning",
    "Spectrum Rotate",
    "Tri-Band"
};

// Color scheme names
const char* const COLOR_SCHEME_NAMES[] = {
    "Rainbow",
    "Fire",
    "Ocean",
    "Purple",
    "Monochrome",
    "Custom"
};

Settings::Settings() :
    _modified(false),
    _initialized(false) {
    applyDefaults();
}

Settings::~Settings() {
    // Save if modified
    if (_modified && _initialized) {
        save();
    }
}

void Settings::begin() {
    // Initialize Flash storage
    // SAMD51 uses flash storage instead of EEPROM
    // FlashStorage is initialized automatically
    
    // Try to load settings from EEPROM
    if (!load()) {
        // No valid settings found, use defaults
        applyDefaults();
        save();  // Save defaults to EEPROM
    }
    
    _initialized = true;
    _modified = false;
}

bool Settings::load() {
    // Read settings from Flash storage
    Config tempConfig = flash_store.read();
    
    // Validate loaded settings
    if (!validateConfig(tempConfig)) {
        return false;
    }
    
    // Apply loaded settings
    _config = tempConfig;
    _savedConfig = tempConfig;
    constrainValues();
    _modified = false;
    
    return true;
}

bool Settings::save() {
    // Update checksum
    _config.checksum = calculateChecksum(_config);
    
    // Write to Flash storage
    flash_store.write(_config);
    
    _savedConfig = _config;
    _modified = false;
    
    return true;
}

void Settings::reset() {
    applyDefaults();
    _modified = true;
    if (_initialized) {
        save();
    }
}

Settings::Config& Settings::get() {
    return _config;
}

const Settings::Config& Settings::get() const {
    return _config;
}

void Settings::set(const Config& config) {
    _config = config;
    constrainValues();
    markModified();
}

// Individual accessors

uint8_t Settings::getBrightness() const {
    return _config.brightness;
}

void Settings::setBrightness(uint8_t brightness) {
    if (_config.brightness != brightness) {
        _config.brightness = constrain(brightness, MIN_BRIGHTNESS, MAX_BRIGHTNESS);
        markModified();
    }
}

uint8_t Settings::getVisualizationMode() const {
    return _config.visualizationMode;
}

void Settings::setVisualizationMode(uint8_t mode) {
    if (_config.visualizationMode != mode) {
        _config.visualizationMode = mode % NUM_VISUALIZATIONS;
        markModified();
    }
}

uint8_t Settings::getFallSpeed() const {
    return _config.fallSpeed;
}

void Settings::setFallSpeed(uint8_t speed) {
    if (_config.fallSpeed != speed) {
        _config.fallSpeed = speed % 6;  // 6 fall speed modes
        markModified();
    }
}

bool Settings::getAutoGain() const {
    return _config.autoGain;
}

void Settings::setAutoGain(bool enabled) {
    if (_config.autoGain != enabled) {
        _config.autoGain = enabled;
        markModified();
    }
}

uint8_t Settings::getNeoPixelMode() const {
    return _config.neoPixelMode;
}

void Settings::setNeoPixelMode(uint8_t mode) {
    if (_config.neoPixelMode != mode) {
        _config.neoPixelMode = mode % NEOPIXEL_MODE_COUNT;
        markModified();
    }
}

bool Settings::getRainbowMode() const {
    return _config.rainbowMode;
}

void Settings::setRainbowMode(bool enabled) {
    if (_config.rainbowMode != enabled) {
        _config.rainbowMode = enabled;
        markModified();
    }
}

uint8_t Settings::getColorScheme() const {
    return _config.colorScheme;
}

void Settings::setColorScheme(uint8_t scheme) {
    if (_config.colorScheme != scheme) {
        _config.colorScheme = scheme % SCHEME_COUNT;
        markModified();
    }
}

float Settings::getInputGain() const {
    return _config.inputGain;
}

void Settings::setInputGain(float gain) {
    if (_config.inputGain != gain) {
        _config.inputGain = constrain(gain, 0.1f, 10.0f);
        markModified();
    }
}

uint16_t Settings::getPeakHoldTime() const {
    return _config.peakHoldTime;
}

void Settings::setPeakHoldTime(uint16_t time) {
    if (_config.peakHoldTime != time) {
        _config.peakHoldTime = constrain(time, 0, 5000);
        markModified();
    }
}

bool Settings::getFrequencyScaleLog() const {
    return _config.frequencyScaleLog;
}

void Settings::setFrequencyScaleLog(bool logarithmic) {
    if (_config.frequencyScaleLog != logarithmic) {
        _config.frequencyScaleLog = logarithmic;
        markModified();
    }
}

// Cycling methods

uint8_t Settings::nextVisualizationMode() {
    _config.visualizationMode = (_config.visualizationMode + 1) % NUM_VISUALIZATIONS;
    markModified();
    return _config.visualizationMode;
}

uint8_t Settings::prevVisualizationMode() {
    if (_config.visualizationMode == 0) {
        _config.visualizationMode = NUM_VISUALIZATIONS - 1;
    } else {
        _config.visualizationMode--;
    }
    markModified();
    return _config.visualizationMode;
}

uint8_t Settings::nextFallSpeed() {
    _config.fallSpeed = (_config.fallSpeed + 1) % 6;
    markModified();
    return _config.fallSpeed;
}

uint8_t Settings::nextNeoPixelMode() {
    _config.neoPixelMode = (_config.neoPixelMode + 1) % NEOPIXEL_MODE_COUNT;
    markModified();
    return _config.neoPixelMode;
}

uint8_t Settings::nextColorScheme() {
    _config.colorScheme = (_config.colorScheme + 1) % SCHEME_COUNT;
    markModified();
    return _config.colorScheme;
}

// Status methods

bool Settings::isModified() const {
    return _modified;
}

void Settings::markModified() {
    _modified = true;
}

// Static name getters

const char* Settings::getVisualizationName(uint8_t mode) {
    if (mode < NUM_VISUALIZATIONS) {
        return VISUALIZATION_NAMES[mode];
    }
    return "Unknown";
}

const char* Settings::getFallSpeedName(uint8_t speed) {
    if (speed < 6) {
        return FALL_SPEED_NAMES[speed];
    }
    return "Unknown";
}

const char* Settings::getNeoPixelModeName(uint8_t mode) {
    if (mode < NEOPIXEL_MODE_COUNT) {
        return NEOPIXEL_MODE_NAMES[mode];
    }
    return "Unknown";
}

const char* Settings::getColorSchemeName(uint8_t scheme) {
    if (scheme < SCHEME_COUNT) {
        return COLOR_SCHEME_NAMES[scheme];
    }
    return "Unknown";
}

// Private methods

uint8_t Settings::calculateChecksum(const Config& config) const {
    const uint8_t* data = (const uint8_t*)&config;
    uint8_t checksum = 0;
    
    // Calculate XOR checksum, excluding the checksum field itself
    for (size_t i = 0; i < sizeof(Config) - 1; i++) {
        checksum ^= data[i];
    }
    
    return checksum;
}

bool Settings::validateConfig(const Config& config) const {
    // Check magic number
    if (config.magic != EEPROM_MAGIC) {
        return false;
    }
    
    // Check version
    if (config.version != EEPROM_VERSION) {
        return false;
    }
    
    // Verify checksum
    uint8_t checksum = calculateChecksum(config);
    if (checksum != config.checksum) {
        return false;
    }
    
    // Validate ranges
    if (config.visualizationMode >= NUM_VISUALIZATIONS) {
        return false;
    }
    
    if (config.fallSpeed >= 6) {
        return false;
    }
    
    if (config.neoPixelMode >= NEOPIXEL_MODE_COUNT) {
        return false;
    }
    
    if (config.colorScheme >= SCHEME_COUNT) {
        return false;
    }
    
    return true;
}

void Settings::applyDefaults() {
    _config.magic = EEPROM_MAGIC;
    _config.version = EEPROM_VERSION;
    _config.brightness = DEFAULT_BRIGHTNESS;
    _config.visualizationMode = 0;  // Start with Spectrum Bars
    _config.fallSpeed = DEFAULT_FALL_SPEED;
    _config.autoGain = AUTO_GAIN_DEFAULT;
    _config.neoPixelMode = NEOPIXEL_LEVEL;
    _config.rainbowMode = false;
    _config.colorScheme = SCHEME_RAINBOW;
    _config.inputGain = 1.0f;
    _config.peakHoldTime = PEAK_HOLD_TIME;
    _config.frequencyScaleLog = true;
    _config.checksum = calculateChecksum(_config);
}

void Settings::constrainValues() {
    _config.brightness = constrain(_config.brightness, MIN_BRIGHTNESS, MAX_BRIGHTNESS);
    _config.visualizationMode = _config.visualizationMode % NUM_VISUALIZATIONS;
    _config.fallSpeed = _config.fallSpeed % 6;
    _config.neoPixelMode = _config.neoPixelMode % NEOPIXEL_MODE_COUNT;
    _config.colorScheme = _config.colorScheme % SCHEME_COUNT;
    _config.inputGain = constrain(_config.inputGain, 0.1f, 10.0f);
    _config.peakHoldTime = constrain(_config.peakHoldTime, 0, 5000);
}