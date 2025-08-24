/**
 * @file USBDescriptors.h
 * @brief USB Audio Class 1.0 descriptors for Matrix Portal M4
 * 
 * Defines USB descriptors to make the device enumerate as USB headphones
 * Device Name: "Matrix Portal Visualizer"
 * Audio Format: 16-bit, 44.1kHz, Stereo
 */

#ifndef USB_DESCRIPTORS_H
#define USB_DESCRIPTORS_H

#include <stdint.h>

// ============================================================================
// USB Device Configuration
// ============================================================================

#define USB_VID                 0x239A  // Adafruit VID
#define USB_PID                 0x8100  // Custom PID for this project
#define USB_MANUFACTURER        "Adafruit Industries"
#define USB_PRODUCT             "Matrix Portal Visualizer"
#define USB_SERIAL              "MP4-AUDIO-001"

// ============================================================================
// Audio Configuration
// ============================================================================

#define AUDIO_SAMPLE_RATE       44100
#define AUDIO_SAMPLE_SIZE       2       // 16-bit = 2 bytes
#define AUDIO_NUM_CHANNELS      2       // Stereo
#define AUDIO_FRAME_SIZE        (AUDIO_SAMPLE_SIZE * AUDIO_NUM_CHANNELS)
#define AUDIO_BIT_RESOLUTION    16

// ============================================================================
// USB Endpoint Configuration
// ============================================================================

#define EP_AUDIO_IN             0x01    // Endpoint 1 for audio streaming
#define EP_AUDIO_IN_SIZE        256     // Max packet size for Full-Speed USB
#define EP_AUDIO_FEEDBACK       0x81    // Feedback endpoint (if using async)

// ============================================================================
// Interface and String Indices
// ============================================================================

#define ITF_NUM_AUDIO_CONTROL   0x00    // Audio Control Interface
#define ITF_NUM_AUDIO_STREAMING 0x01    // Audio Streaming Interface

#define STRID_LANGUAGE          0x00
#define STRID_MANUFACTURER      0x01
#define STRID_PRODUCT          0x02
#define STRID_SERIAL           0x03
#define STRID_AUDIO_CONTROL    0x04
#define STRID_AUDIO_STREAMING  0x05

// ============================================================================
// Audio Class Specific Descriptor Types
// ============================================================================

#define AUDIO_CLASS_REQ_GET_CUR         0x81
#define AUDIO_CLASS_REQ_GET_MIN         0x82
#define AUDIO_CLASS_REQ_GET_MAX         0x83
#define AUDIO_CLASS_REQ_GET_RES         0x84
#define AUDIO_CLASS_REQ_SET_CUR         0x01
#define AUDIO_CLASS_REQ_SET_MIN         0x02
#define AUDIO_CLASS_REQ_SET_MAX         0x03
#define AUDIO_CLASS_REQ_SET_RES         0x04

// ============================================================================
// Audio Terminal Types
// ============================================================================

#define AUDIO_TERM_TYPE_USB_STREAMING   0x0101
#define AUDIO_TERM_TYPE_HEADPHONES      0x0302

// ============================================================================
// Audio Control Interface Descriptor Subtypes
// ============================================================================

#define AUDIO_CTRL_SUBTYPE_HEADER       0x01
#define AUDIO_CTRL_SUBTYPE_INPUT_TERM   0x02
#define AUDIO_CTRL_SUBTYPE_OUTPUT_TERM  0x03
#define AUDIO_CTRL_SUBTYPE_FEATURE_UNIT 0x06

// ============================================================================
// Audio Streaming Interface Descriptor Subtypes
// ============================================================================

#define AUDIO_STREAM_SUBTYPE_GENERAL    0x01
#define AUDIO_STREAM_SUBTYPE_FORMAT     0x02

// ============================================================================
// Audio Feature Unit Controls
// ============================================================================

#define AUDIO_CTRL_NONE                 0x00
#define AUDIO_CTRL_MUTE                 0x01
#define AUDIO_CTRL_VOLUME               0x02
#define AUDIO_CTRL_BASS                 0x03
#define AUDIO_CTRL_MID                  0x04
#define AUDIO_CTRL_TREBLE              0x05
#define AUDIO_CTRL_AUTO_GAIN            0x07
#define AUDIO_CTRL_DELAY                0x08
#define AUDIO_CTRL_BASS_BOOST          0x09
#define AUDIO_CTRL_LOUDNESS            0x0A

// ============================================================================
// Audio Format Type
// ============================================================================

#define AUDIO_FORMAT_TYPE_I             0x01  // PCM format
#define AUDIO_FORMAT_TYPE_II            0x02  // Non-PCM
#define AUDIO_FORMAT_TYPE_III           0x03  // Non-PCM with format info

// ============================================================================
// USB Audio Class Descriptor Structure Definitions
// ============================================================================

// Audio Control Interface Header Descriptor
typedef struct __attribute__((packed)) {
    uint8_t  bLength;
    uint8_t  bDescriptorType;
    uint8_t  bDescriptorSubtype;
    uint16_t bcdADC;              // Audio Device Class version (1.00)
    uint16_t wTotalLength;         // Total length of class-specific descriptors
    uint8_t  bInCollection;        // Number of streaming interfaces
    uint8_t  baInterfaceNr[1];    // Interface numbers
} audio_control_header_desc_t;

// Input Terminal Descriptor
typedef struct __attribute__((packed)) {
    uint8_t  bLength;
    uint8_t  bDescriptorType;
    uint8_t  bDescriptorSubtype;
    uint8_t  bTerminalID;
    uint16_t wTerminalType;
    uint8_t  bAssocTerminal;
    uint8_t  bNrChannels;
    uint16_t wChannelConfig;
    uint8_t  iChannelNames;
    uint8_t  iTerminal;
} audio_input_terminal_desc_t;

// Output Terminal Descriptor
typedef struct __attribute__((packed)) {
    uint8_t  bLength;
    uint8_t  bDescriptorType;
    uint8_t  bDescriptorSubtype;
    uint8_t  bTerminalID;
    uint16_t wTerminalType;
    uint8_t  bAssocTerminal;
    uint8_t  bSourceID;
    uint8_t  iTerminal;
} audio_output_terminal_desc_t;

// Feature Unit Descriptor
typedef struct __attribute__((packed)) {
    uint8_t  bLength;
    uint8_t  bDescriptorType;
    uint8_t  bDescriptorSubtype;
    uint8_t  bUnitID;
    uint8_t  bSourceID;
    uint8_t  bControlSize;
    uint8_t  bmaControls[3];      // Master + L + R channel controls
    uint8_t  iFeature;
} audio_feature_unit_desc_t;

// Audio Streaming Interface Descriptor
typedef struct __attribute__((packed)) {
    uint8_t  bLength;
    uint8_t  bDescriptorType;
    uint8_t  bDescriptorSubtype;
    uint8_t  bTerminalLink;
    uint8_t  bDelay;
    uint16_t wFormatTag;           // Audio data format (PCM = 0x0001)
} audio_stream_general_desc_t;

// Type I Format Descriptor
typedef struct __attribute__((packed)) {
    uint8_t  bLength;
    uint8_t  bDescriptorType;
    uint8_t  bDescriptorSubtype;
    uint8_t  bFormatType;
    uint8_t  bNrChannels;
    uint8_t  bSubframeSize;
    uint8_t  bBitResolution;
    uint8_t  bSamFreqType;         // Number of sample frequencies
    uint8_t  tSamFreq[3];          // Sample frequency in Hz (3 bytes)
} audio_format_type_i_desc_t;

// ============================================================================
// Audio Control Functions
// ============================================================================

// Volume control range
#define VOLUME_MIN_DB          -90     // -90 dB
#define VOLUME_MAX_DB          0       // 0 dB
#define VOLUME_RES_DB          1       // 1 dB steps
#define VOLUME_DEFAULT_DB      -10     // -10 dB default

// Convert dB to USB volume units (1/256 dB units)
#define DB_TO_USB_VOLUME(db)   ((int16_t)((db) * 256))

// Feature Unit Control Bits
#define FU_CTRL_MUTE           (1 << 0)
#define FU_CTRL_VOLUME         (1 << 1)
#define FU_CTRL_BASS           (1 << 2)
#define FU_CTRL_MID            (1 << 3)
#define FU_CTRL_TREBLE        (1 << 4)
#define FU_CTRL_AUTO_GAIN     (1 << 7)

// ============================================================================
// Terminal and Unit IDs
// ============================================================================

#define TERMINAL_ID_USB_IN      0x01    // USB Streaming Input Terminal
#define TERMINAL_ID_SPEAKER_OUT 0x02    // Speaker Output Terminal  
#define UNIT_ID_FEATURE        0x03    // Feature Unit

// ============================================================================
// Channel Configuration
// ============================================================================

#define CHANNEL_CONFIG_MONO     0x0000
#define CHANNEL_CONFIG_STEREO   0x0003  // Left Front + Right Front
#define CHANNEL_CONFIG_5_1      0x003F  // 5.1 Surround

// ============================================================================
// Utility Macros
// ============================================================================

// Calculate audio data rate in bytes/second
#define AUDIO_DATA_RATE        (AUDIO_SAMPLE_RATE * AUDIO_FRAME_SIZE)

// Calculate number of samples per USB frame (1ms)
#define SAMPLES_PER_FRAME      (AUDIO_SAMPLE_RATE / 1000)

// Calculate bytes per USB frame
#define BYTES_PER_FRAME        (SAMPLES_PER_FRAME * AUDIO_FRAME_SIZE)

// ============================================================================
// TinyUSB Configuration Helpers
// ============================================================================

#ifdef USE_TINYUSB

// TinyUSB audio configuration
#define CFG_TUD_AUDIO                   1
#define CFG_TUD_AUDIO_FUNC_1_DESC_LEN   TUD_AUDIO_HEADSET_STEREO_DESC_LEN
#define CFG_TUD_AUDIO_FUNC_1_N_AS_INT   1
#define CFG_TUD_AUDIO_FUNC_1_CTRL_BUF_SZ 64

// Audio buffer configuration
#define CFG_TUD_AUDIO_FUNC_1_EP_OUT_SW_BUF_SZ  (BYTES_PER_FRAME * 4)
#define CFG_TUD_AUDIO_FUNC_1_EP_OUT_SZ_MAX     EP_AUDIO_IN_SIZE

// Enable audio feedback endpoint for async mode (optional)
// #define CFG_TUD_AUDIO_ENABLE_FEEDBACK_EP  1

#endif // USE_TINYUSB

#endif // USB_DESCRIPTORS_H