/**
 * @file Config.h
 * @brief Compile-time configuration for Matrix Portal Equalizer
 * 
 * Central configuration file containing all compile-time constants
 * and settings for the Matrix Portal M4 USB Audio Spectrum Analyzer.
 */

#ifndef CONFIG_H
#define CONFIG_H

// ============================================================================
// Display Configuration
// ============================================================================

// Matrix dimensions (adjust based on your LED matrix)
#define MATRIX_WIDTH          64
#define MATRIX_HEIGHT         32

// Display settings
#define DEFAULT_BRIGHTNESS    128    // Default brightness (0-255)
#define MAX_BRIGHTNESS        255    // Maximum brightness
#define MIN_BRIGHTNESS        16     // Minimum brightness
#define FRAME_RATE           60      // Target frame rate in FPS

// ============================================================================
// Audio Configuration
// ============================================================================

// USB Audio settings
#define SAMPLE_RATE           44100  // Audio sample rate in Hz
#define AUDIO_CHANNELS        2       // Number of audio channels (stereo)
#define AUDIO_BITS            16      // Bits per sample
#define AUDIO_BUFFER_SIZE     512     // Audio buffer size in samples

// FFT Configuration
#define FFT_SIZE              256     // FFT size (must be power of 2)
#define FFT_BINS              (FFT_SIZE / 2)  // Number of frequency bins

// Frequency bands
#define BASS_FREQ_MIN         20      // Bass frequency range minimum (Hz)
#define BASS_FREQ_MAX         250     // Bass frequency range maximum (Hz)
#define MID_FREQ_MIN          250     // Mid frequency range minimum (Hz)
#define MID_FREQ_MAX          4000    // Mid frequency range maximum (Hz)
#define TREBLE_FREQ_MIN       4000    // Treble frequency range minimum (Hz)
#define TREBLE_FREQ_MAX       20000   // Treble frequency range maximum (Hz)

// Audio processing
#define AUTO_GAIN_DEFAULT     true    // Enable auto-gain by default
#define NOISE_FLOOR          0.01f    // Noise floor threshold
#define PEAK_HOLD_TIME       500      // Peak hold time in milliseconds

// Audio buffer configuration
#define AUDIO_RING_BUFFER_SIZE 4096   // Ring buffer size for audio streaming (must be power of 2)

// ============================================================================
// Visualization Configuration
// ============================================================================

#define NUM_VISUALIZATIONS    10      // Total number of visualization modes

// Spectrum analyzer settings
#define MAX_BANDS_LANDSCAPE   32      // Maximum frequency bands in landscape
#define MAX_BANDS_PORTRAIT    16      // Maximum frequency bands in portrait
#define BAR_GAP              1        // Gap between bars in pixels

// Physics settings for bar animations
#define FALL_SPEED_INSTANT   0        // Instant fall
#define FALL_SPEED_FAST      1        // Fast fall (50ms)
#define FALL_SPEED_MEDIUM    2        // Medium fall (100ms)
#define FALL_SPEED_SLOW      3        // Slow fall (200ms)
#define FALL_SPEED_GRAVITY   4        // Gravity simulation
#define FALL_SPEED_ELASTIC   5        // Elastic/bounce effect
#define DEFAULT_FALL_SPEED   FALL_SPEED_FAST

// Waterfall settings
#define WATERFALL_HISTORY    32       // History depth for waterfall display

// Particle system settings
#define MAX_PARTICLES        128      // Maximum particles for flow field
#define LORENZ_PARTICLES     16       // Number of Lorenz attractor particles

// ============================================================================
// Hardware Configuration
// ============================================================================

// Button pins (Matrix Portal M4)
#define BUTTON_UP_PIN        2        // UP button pin
#define BUTTON_DOWN_PIN      3        // DOWN button pin
#define NEOPIXEL_PIN        4        // NeoPixel pin
#define NEOPIXEL_COUNT      1        // Number of NeoPixels

// Button settings
#define BUTTON_DEBOUNCE_MS   50       // Button debounce time in milliseconds
#define BUTTON_LONG_PRESS_MS 1000     // Long press threshold in milliseconds
#define BUTTON_DOUBLE_CLICK_MS 500    // Double click window in milliseconds
#define BUTTON_HOLD_MS       2000     // Hold threshold in milliseconds

// ============================================================================
// System Configuration
// ============================================================================

// Memory management
#define HEAP_RESERVE         8192     // Reserved heap space in bytes
#define STACK_SIZE           8192     // Stack size in bytes

// Serial debug
#define SERIAL_BAUD_RATE     115200   // Serial communication baud rate
#define DEBUG_ENABLED        0        // Enable debug output (0=off, 1=on)

// Performance monitoring
#define ENABLE_FPS_COUNTER   1        // Enable FPS counter
#define FPS_UPDATE_INTERVAL  1000     // FPS update interval in milliseconds

// EEPROM settings storage
#define EEPROM_MAGIC         0xAB42   // Magic number for EEPROM validation
#define EEPROM_VERSION       1        // EEPROM data version
#define SETTINGS_ADDRESS     0        // EEPROM address for settings

// ============================================================================
// USB Configuration  
// ============================================================================

#ifndef USB_VID
#define USB_VID              0x239A   // USB Vendor ID (Adafruit)
#endif
#ifndef USB_PID
#define USB_PID              0x8100   // USB Product ID (Custom)
#endif

// ============================================================================
// Color Schemes
// ============================================================================

// Default colors (24-bit RGB)
#define COLOR_RED            0xFF0000
#define COLOR_GREEN          0x00FF00
#define COLOR_BLUE           0x0000FF
#define COLOR_YELLOW         0xFFFF00
#define COLOR_CYAN           0x00FFFF
#define COLOR_MAGENTA        0xFF00FF
#define COLOR_WHITE          0xFFFFFF
#define COLOR_BLACK          0x000000
#define COLOR_ORANGE         0xFF8000
#define COLOR_PURPLE         0x8000FF

// ============================================================================
// Math Constants
// ============================================================================

// Arduino already defines these constants, so we don't need to redefine them
// They are available from Arduino.h: PI, TWO_PI, HALF_PI

// ============================================================================
// Timing Configuration
// ============================================================================

#define FRAME_TIME_US        (1000000 / FRAME_RATE)  // Frame time in microseconds
#define AUDIO_UPDATE_MS      10                      // Audio update interval

// ============================================================================
// Debug Macros
// ============================================================================

#if DEBUG_ENABLED
  #define DEBUG_PRINT(x)     Serial.print(x)
  #define DEBUG_PRINTLN(x)   Serial.println(x)
  #define DEBUG_PRINTF(...)  Serial.printf(__VA_ARGS__)
#else
  #define DEBUG_PRINT(x)
  #define DEBUG_PRINTLN(x)
  #define DEBUG_PRINTF(...)
#endif

#endif // CONFIG_H