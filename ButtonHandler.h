/**
 * @file ButtonHandler.h
 * @brief Button input handling with debouncing and event detection
 * 
 * Provides robust button input handling with debouncing, multiple
 * event types (press, long press, double press), and combined button support.
 */

#ifndef BUTTON_HANDLER_H
#define BUTTON_HANDLER_H

#include <Arduino.h>
#include "Config.h"

/**
 * @enum ButtonType
 * @brief Available button types
 */
enum ButtonType {
    BUTTON_UP,
    BUTTON_DOWN,
    BUTTON_RESET,
    BUTTON_COUNT
};

/**
 * @enum ButtonEvent
 * @brief Types of button events
 */
enum ButtonEvent {
    BUTTON_NONE,
    BUTTON_PRESS,
    BUTTON_RELEASE,
    BUTTON_LONG_PRESS,
    BUTTON_DOUBLE_PRESS,
    BUTTON_TRIPLE_PRESS,
    BUTTON_HOLD
};

/**
 * @struct ButtonState
 * @brief Internal state for a single button
 */
struct ButtonState {
    uint8_t pin;                      // GPIO pin number
    bool pressed;                     // Current pressed state
    bool lastState;                    // Previous state for edge detection
    uint32_t lastDebounceTime;        // Last state change time
    uint32_t pressTime;                // When button was pressed
    uint32_t releaseTime;              // When button was released
    uint32_t lastClickTime;            // Time of last click
    uint8_t clickCount;                // Click counter for multi-click
    bool longPressTriggered;          // Long press already triggered
    bool holdTriggered;                // Hold event already triggered
    ButtonEvent pendingEvent;          // Pending event to report
};

/**
 * @class ButtonHandler
 * @brief Manages multiple buttons with advanced event detection
 */
class ButtonHandler {
public:
    /**
     * @brief Constructor
     */
    ButtonHandler();
    
    /**
     * @brief Initialize button handler
     * @return true if initialization successful
     */
    bool begin();
    
    /**
     * @brief Update button states (call in loop)
     * 
     * Must be called regularly (ideally every loop iteration)
     * to properly detect button events.
     */
    void update();
    
    // ========================================================================
    // Simple State Queries
    // ========================================================================
    
    /**
     * @brief Check if button is currently pressed
     * @param button Button to check
     * @return true if button is pressed
     */
    bool isPressed(ButtonType button) const;
    
    /**
     * @brief Check if button was just pressed (edge detection)
     * @param button Button to check
     * @return true if button was just pressed
     */
    bool wasPressed(ButtonType button);
    
    /**
     * @brief Check if button was just released (edge detection)
     * @param button Button to check
     * @return true if button was just released
     */
    bool wasReleased(ButtonType button);
    
    // ========================================================================
    // Event Detection
    // ========================================================================
    
    /**
     * @brief Get the latest event for a button
     * @param button Button to check
     * @return Button event (consumes the event)
     */
    ButtonEvent getEvent(ButtonType button);
    
    /**
     * @brief Check if a specific event occurred
     * @param button Button to check
     * @param event Event type to check for
     * @return true if event occurred (consumes the event)
     */
    bool checkEvent(ButtonType button, ButtonEvent event);
    
    /**
     * @brief Get how long button has been pressed
     * @param button Button to check
     * @return Press duration in milliseconds (0 if not pressed)
     */
    uint32_t getPressedDuration(ButtonType button) const;
    
    /**
     * @brief Get click count for multi-click detection
     * @param button Button to check
     * @return Number of clicks (1-3)
     */
    uint8_t getClickCount(ButtonType button) const;
    
    // ========================================================================
    // Combined Button Detection
    // ========================================================================
    
    /**
     * @brief Check if both UP and DOWN are pressed
     * @return true if both buttons pressed
     */
    bool areBothPressed() const;
    
    /**
     * @brief Check if both buttons were just pressed together
     * @return true if both buttons just pressed
     */
    bool wereBothPressed();
    
    /**
     * @brief Check for specific button combinations
     * @param buttons Array of buttons to check
     * @param count Number of buttons in array
     * @return true if all specified buttons are pressed
     */
    bool arePressed(const ButtonType* buttons, uint8_t count) const;
    
    // ========================================================================
    // Configuration
    // ========================================================================
    
    /**
     * @brief Set debounce time
     * @param ms Debounce time in milliseconds
     */
    void setDebounceTime(uint32_t ms);
    
    /**
     * @brief Set long press time
     * @param ms Long press threshold in milliseconds
     */
    void setLongPressTime(uint32_t ms);
    
    /**
     * @brief Set double click time
     * @param ms Maximum time between clicks for double-click
     */
    void setDoubleClickTime(uint32_t ms);
    
    /**
     * @brief Set hold time
     * @param ms Time before hold event triggers
     */
    void setHoldTime(uint32_t ms);
    
    /**
     * @brief Enable/disable button
     * @param button Button to enable/disable
     * @param enabled true to enable, false to disable
     */
    void setEnabled(ButtonType button, bool enabled);
    
    // ========================================================================
    // Callbacks (Optional)
    // ========================================================================
    
    /**
     * @brief Set callback for button events
     * @param callback Function to call on button event
     */
    void setEventCallback(void (*callback)(ButtonType button, ButtonEvent event));
    
    /**
     * @brief Set callback for press events only
     * @param button Button to monitor
     * @param callback Function to call on press
     */
    void setPressCallback(ButtonType button, void (*callback)());
    
    /**
     * @brief Set callback for long press events
     * @param button Button to monitor
     * @param callback Function to call on long press
     */
    void setLongPressCallback(ButtonType button, void (*callback)());
    
    // ========================================================================
    // Utility Functions
    // ========================================================================
    
    /**
     * @brief Reset all button states
     */
    void reset();
    
    /**
     * @brief Reset specific button state
     * @param button Button to reset
     */
    void resetButton(ButtonType button);
    
    /**
     * @brief Get button name as string
     * @param button Button type
     * @return Button name
     */
    static const char* getButtonName(ButtonType button);
    
    /**
     * @brief Get event name as string
     * @param event Event type
     * @return Event name
     */
    static const char* getEventName(ButtonEvent event);
    
    /**
     * @brief Print button states for debugging
     */
    void printDebug() const;

private:
    // Button states
    ButtonState _buttons[BUTTON_COUNT];
    bool _enabled[BUTTON_COUNT];
    
    // Timing configuration
    uint32_t _debounceTime;           // Debounce period in ms
    uint32_t _longPressTime;          // Long press threshold in ms
    uint32_t _doubleClickTime;        // Double click window in ms
    uint32_t _holdTime;               // Hold threshold in ms
    
    // Callbacks
    void (*_eventCallback)(ButtonType, ButtonEvent);
    void (*_pressCallbacks[BUTTON_COUNT])();
    void (*_longPressCallbacks[BUTTON_COUNT])();
    
    // Combined button state
    bool _bothPressed;
    bool _bothPressedFlag;
    
    // Helper functions
    void _updateButton(ButtonType button);
    void _checkForEvents(ButtonType button);
    void _triggerEvent(ButtonType button, ButtonEvent event);
    bool _readButton(uint8_t pin) const;
    void _initButton(ButtonType button, uint8_t pin);
};

/**
 * @class ButtonSequence
 * @brief Detects button press sequences for hidden features
 */
class ButtonSequence {
public:
    static const uint8_t MAX_SEQUENCE = 10;
    
    /**
     * @brief Constructor
     */
    ButtonSequence();
    
    /**
     * @brief Add button press to sequence
     * @param button Button that was pressed
     */
    void addPress(ButtonType button);
    
    /**
     * @brief Check if sequence matches pattern
     * @param pattern Array of button types
     * @param length Length of pattern
     * @return true if sequence matches
     */
    bool matches(const ButtonType* pattern, uint8_t length) const;
    
    /**
     * @brief Clear the sequence
     */
    void clear();
    
    /**
     * @brief Get sequence length
     * @return Number of presses in sequence
     */
    uint8_t getLength() const { return _length; }
    
    /**
     * @brief Set timeout for sequence
     * @param ms Timeout in milliseconds
     */
    void setTimeout(uint32_t ms) { _timeout = ms; }

private:
    ButtonType _sequence[MAX_SEQUENCE];
    uint8_t _length;
    uint32_t _lastPressTime;
    uint32_t _timeout;
};

#endif // BUTTON_HANDLER_H