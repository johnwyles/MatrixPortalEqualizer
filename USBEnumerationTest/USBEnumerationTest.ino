/**
 * @file USBEnumerationTest.ino
 * @brief Simple test sketch for USB Audio enumeration
 * 
 * This minimal sketch tests if the Matrix Portal M4 can enumerate
 * as a USB audio device. Upload this first to verify USB functionality
 * before using the full MatrixPortalEqualizer sketch.
 */

#include <Adafruit_TinyUSB.h>
#include <Adafruit_NeoPixel.h>

// NeoPixel for status indication
#define NEOPIXEL_PIN    4
#define NEOPIXEL_COUNT  1
Adafruit_NeoPixel pixel(NEOPIXEL_COUNT, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

// USB Audio object
Adafruit_USBD_Audio usb_audio;

// Audio buffer
#define SAMPLE_RATE     44100
#define SAMPLE_BITS     16
#define SAMPLE_CHANNELS 2
#define FRAME_SIZE      (SAMPLE_BITS/8 * SAMPLE_CHANNELS)

// Status variables
bool usbConnected = false;
uint32_t lastBlink = 0;
bool ledState = false;

void setup() {
    // Initialize Serial
    Serial.begin(115200);
    
    // Wait for Serial or timeout
    uint32_t startTime = millis();
    while (!Serial && (millis() - startTime < 3000)) {
        delay(10);
    }
    
    Serial.println("Matrix Portal M4 - USB Audio Enumeration Test");
    Serial.println("==============================================");
    
    // Initialize NeoPixel
    pixel.begin();
    pixel.setBrightness(64);
    pixel.setPixelColor(0, pixel.Color(255, 0, 0));  // Red = initializing
    pixel.show();
    
    // Initialize TinyUSB
    Serial.print("Initializing TinyUSB... ");
    
    // Configure USB audio
    usb_audio.setStringDescriptor("Matrix Portal Visualizer");
    
    // Set audio format
    usb_audio.setSampleRate(SAMPLE_RATE);
    usb_audio.setBitDepth(SAMPLE_BITS);
    usb_audio.setChannels(SAMPLE_CHANNELS);
    
    // Initialize USB
    if (TinyUSBDevice.begin()) {
        Serial.println("OK");
        pixel.setPixelColor(0, pixel.Color(255, 255, 0));  // Yellow = USB initialized
    } else {
        Serial.println("FAILED!");
        pixel.setPixelColor(0, pixel.Color(255, 0, 0));  // Red = failed
        while (1) {
            delay(100);
        }
    }
    pixel.show();
    
    // Start USB audio
    Serial.print("Starting USB Audio... ");
    if (usb_audio.begin()) {
        Serial.println("OK");
    } else {
        Serial.println("FAILED!");
    }
    
    Serial.println("\nUSB Audio Configuration:");
    Serial.print("  Sample Rate: ");
    Serial.print(SAMPLE_RATE);
    Serial.println(" Hz");
    Serial.print("  Bit Depth: ");
    Serial.print(SAMPLE_BITS);
    Serial.println(" bits");
    Serial.print("  Channels: ");
    Serial.println(SAMPLE_CHANNELS);
    Serial.println("\nDevice should now appear as 'Matrix Portal Visualizer' in your audio devices.");
    Serial.println("The NeoPixel will:");
    Serial.println("  - Red: Initializing");
    Serial.println("  - Yellow: USB initialized");
    Serial.println("  - Green: USB enumerated (device recognized)");
    Serial.println("  - Blue pulsing: Receiving audio data");
}

void loop() {
    // Check USB connection status
    bool connected = TinyUSBDevice.connected();
    
    if (connected != usbConnected) {
        usbConnected = connected;
        
        if (usbConnected) {
            Serial.println("USB Connected - Device enumerated!");
            pixel.setPixelColor(0, pixel.Color(0, 255, 0));  // Green = connected
            pixel.show();
        } else {
            Serial.println("USB Disconnected");
            pixel.setPixelColor(0, pixel.Color(255, 255, 0));  // Yellow = waiting
            pixel.show();
        }
    }
    
    // Check for audio data
    if (usb_audio.available()) {
        // We have audio data - pulse blue
        if (millis() - lastBlink > 100) {
            lastBlink = millis();
            ledState = !ledState;
            
            if (ledState) {
                pixel.setPixelColor(0, pixel.Color(0, 0, 255));  // Blue = audio
            } else {
                pixel.setPixelColor(0, pixel.Color(0, 0, 64));   // Dim blue
            }
            pixel.show();
            
            // Read and discard audio data to prevent buffer overflow
            uint8_t buffer[64];
            usb_audio.read(buffer, sizeof(buffer));
            
            static uint32_t lastPrint = 0;
            if (millis() - lastPrint > 1000) {
                lastPrint = millis();
                Serial.println("Receiving audio data...");
            }
        }
    }
    
    // Small delay
    delay(1);
}

/**
 * USB Audio callbacks (optional)
 */

// Called when audio format is set by host
void usb_audio_format_set_handler(uint32_t sample_rate, uint8_t num_channels, uint8_t bit_depth) {
    Serial.print("Audio format set: ");
    Serial.print(sample_rate);
    Serial.print("Hz, ");
    Serial.print(num_channels);
    Serial.print("ch, ");
    Serial.print(bit_depth);
    Serial.println("bit");
}

// Called when volume is changed by host
void usb_audio_volume_set_handler(int8_t volume) {
    Serial.print("Volume set: ");
    Serial.println(volume);
}

// Called when mute state is changed by host
void usb_audio_mute_set_handler(bool mute) {
    Serial.print("Mute: ");
    Serial.println(mute ? "ON" : "OFF");
}