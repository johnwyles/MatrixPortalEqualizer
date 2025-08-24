/**
 * @file Settings.h
 * @brief Runtime settings management for Matrix Portal Equalizer
 * 
 * Handles persistent storage of user settings in EEPROM and
 * provides runtime configuration management.
 */

#ifndef SETTINGS_H
#define SETTINGS_H

#include <Arduino.h>
#include <FlashStorage.h>
#include "Config.h"

class Settings {
public:
    /**
     * Settings structure stored in EEPROM
     */
    struct Config {
        uint16_t magic;                  // Magic number for validation
        uint8_t version;                 // Settings version
        uint8_t brightness;              // Display brightness (0-255)
        uint8_t visualizationMode;       // Current visualization mode
        uint8_t fallSpeed;               // Bar fall speed mode
        bool autoGain;                   // Auto-gain enabled
        uint8_t neoPixelMode;           // NeoPixel display mode
        bool rainbowMode;               // Rainbow color mode
        uint8_t colorScheme;            // Color scheme index
        float inputGain;                // Manual input gain
        uint16_t peakHoldTime;          // Peak hold time in ms
        bool frequencyScaleLog;         // Log frequency scale (vs linear)
        uint8_t checksum;               // Simple checksum for validation
    };
    
    /**
     * NeoPixel display modes
     */
    enum NeoPixelMode {
        NEOPIXEL_LEVEL = 0,     // Brightness follows volume
        NEOPIXEL_FREQUENCY,     // Color matches dominant frequency
        NEOPIXEL_BEAT,          // Flash on beat
        NEOPIXEL_MODE_COLOR,    // Show current mode color
        NEOPIXEL_PEAK,          // Red when clipping
        NEOPIXEL_SPECTRUM,      // Rotate through spectrum
        NEOPIXEL_TRIBAND,       // RGB for bass/mid/treble
        NEOPIXEL_MODE_COUNT
    };
    
    /**
     * Color scheme options
     */
    enum ColorScheme {
        SCHEME_RAINBOW = 0,     // Rainbow gradient
        SCHEME_FIRE,           // Fire colors (red/orange/yellow)
        SCHEME_OCEAN,          // Ocean colors (blue/cyan/green)
        SCHEME_PURPLE,         // Purple gradient
        SCHEME_MONOCHROME,     // Single color with brightness
        SCHEME_CUSTOM,         // User-defined colors
        SCHEME_COUNT
    };
    
    Settings();
    ~Settings();
    
    /**
     * Initialize settings system
     * Loads from EEPROM or creates defaults
     */
    void begin();
    
    /**
     * Load settings from EEPROM
     * @return true if valid settings loaded
     */
    bool load();
    
    /**
     * Save current settings to EEPROM
     * @return true if save successful
     */
    bool save();
    
    /**
     * Reset to factory defaults
     */
    void reset();
    
    /**
     * Get current settings
     * @return Reference to settings structure
     */
    Config& get();
    
    /**
     * Get const reference to settings
     * @return Const reference to settings structure
     */
    const Config& get() const;
    
    /**
     * Update settings
     * @param config New settings to apply
     */
    void set(const Config& config);
    
    // Individual setting accessors
    uint8_t getBrightness() const;
    void setBrightness(uint8_t brightness);
    
    uint8_t getVisualizationMode() const;
    void setVisualizationMode(uint8_t mode);
    
    uint8_t getFallSpeed() const;
    void setFallSpeed(uint8_t speed);
    
    bool getAutoGain() const;
    void setAutoGain(bool enabled);
    
    uint8_t getNeoPixelMode() const;
    void setNeoPixelMode(uint8_t mode);
    
    bool getRainbowMode() const;
    void setRainbowMode(bool enabled);
    
    uint8_t getColorScheme() const;
    void setColorScheme(uint8_t scheme);
    
    float getInputGain() const;
    void setInputGain(float gain);
    
    uint16_t getPeakHoldTime() const;
    void setPeakHoldTime(uint16_t time);
    
    bool getFrequencyScaleLog() const;
    void setFrequencyScaleLog(bool logarithmic);
    
    /**
     * Cycle to next visualization mode
     * @return New mode index
     */
    uint8_t nextVisualizationMode();
    
    /**
     * Cycle to previous visualization mode
     * @return New mode index
     */
    uint8_t prevVisualizationMode();
    
    /**
     * Cycle to next fall speed
     * @return New fall speed
     */
    uint8_t nextFallSpeed();
    
    /**
     * Cycle to next NeoPixel mode
     * @return New NeoPixel mode
     */
    uint8_t nextNeoPixelMode();
    
    /**
     * Cycle to next color scheme
     * @return New color scheme
     */
    uint8_t nextColorScheme();
    
    /**
     * Check if settings have been modified
     * @return true if modified since last save
     */
    bool isModified() const;
    
    /**
     * Mark settings as needing save
     */
    void markModified();
    
    /**
     * Get setting name strings for display
     */
    static const char* getVisualizationName(uint8_t mode);
    static const char* getFallSpeedName(uint8_t speed);
    static const char* getNeoPixelModeName(uint8_t mode);
    static const char* getColorSchemeName(uint8_t scheme);
    
private:
    Config _config;
    Config _savedConfig;  // Last saved configuration for comparison
    bool _modified;
    bool _initialized;
    
    /**
     * Calculate checksum for settings
     * @param config Settings to checksum
     * @return Checksum value
     */
    uint8_t calculateChecksum(const Config& config) const;
    
    /**
     * Validate settings structure
     * @param config Settings to validate
     * @return true if valid
     */
    bool validateConfig(const Config& config) const;
    
    /**
     * Apply default settings
     */
    void applyDefaults();
    
    /**
     * Constrain settings to valid ranges
     */
    void constrainValues();
};

// Global settings instance
extern Settings settings;

#endif // SETTINGS_H