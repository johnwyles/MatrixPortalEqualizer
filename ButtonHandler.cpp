/**
 * @file ButtonHandler.cpp
 * @brief Button input handling implementation
 */

#include "ButtonHandler.h"

// ============================================================================
// ButtonHandler Implementation
// ============================================================================

ButtonHandler::ButtonHandler()
    : _debounceTime(BUTTON_DEBOUNCE_MS)
    , _longPressTime(BUTTON_LONG_PRESS_MS)
    , _doubleClickTime(BUTTON_DOUBLE_CLICK_MS)
    , _holdTime(BUTTON_HOLD_MS)
    , _eventCallback(nullptr)
    , _bothPressed(false)
    , _bothPressedFlag(false) {
    
    // Initialize callback arrays
    for (int i = 0; i < BUTTON_COUNT; i++) {
        _pressCallbacks[i] = nullptr;
        _longPressCallbacks[i] = nullptr;
        _enabled[i] = true;
    }
}

bool ButtonHandler::begin() {
    // Initialize UP button
    _initButton(BUTTON_UP, BUTTON_UP_PIN);
    pinMode(BUTTON_UP_PIN, INPUT_PULLUP);
    
    // Initialize DOWN button
    _initButton(BUTTON_DOWN, BUTTON_DOWN_PIN);
    pinMode(BUTTON_DOWN_PIN, INPUT_PULLUP);
    
    // Initialize RESET button (if available)
    // Note: RESET button is usually handled by hardware
    _initButton(BUTTON_RESET, 0);  // Pin 0 as placeholder
    _enabled[BUTTON_RESET] = false;  // Disabled by default
    
    return true;
}

void ButtonHandler::update() {
    // Update each enabled button
    for (int i = 0; i < BUTTON_COUNT; i++) {
        if (_enabled[i]) {
            _updateButton((ButtonType)i);
        }
    }
    
    // Check for combined button presses
    bool bothNow = isPressed(BUTTON_UP) && isPressed(BUTTON_DOWN);
    if (bothNow && !_bothPressed) {
        _bothPressedFlag = true;
    }
    _bothPressed = bothNow;
}

bool ButtonHandler::isPressed(ButtonType button) const {
    if (button >= BUTTON_COUNT || !_enabled[button]) {
        return false;
    }
    return _buttons[button].pressed;
}

bool ButtonHandler::wasPressed(ButtonType button) {
    if (button >= BUTTON_COUNT || !_enabled[button]) {
        return false;
    }
    
    ButtonEvent event = getEvent(button);
    return (event == BUTTON_PRESS);
}

bool ButtonHandler::wasReleased(ButtonType button) {
    if (button >= BUTTON_COUNT || !_enabled[button]) {
        return false;
    }
    
    ButtonEvent event = getEvent(button);
    return (event == BUTTON_RELEASE);
}

ButtonEvent ButtonHandler::getEvent(ButtonType button) {
    if (button >= BUTTON_COUNT || !_enabled[button]) {
        return BUTTON_NONE;
    }
    
    ButtonEvent event = _buttons[button].pendingEvent;
    _buttons[button].pendingEvent = BUTTON_NONE;
    return event;
}

bool ButtonHandler::checkEvent(ButtonType button, ButtonEvent event) {
    if (button >= BUTTON_COUNT || !_enabled[button]) {
        return false;
    }
    
    if (_buttons[button].pendingEvent == event) {
        _buttons[button].pendingEvent = BUTTON_NONE;
        return true;
    }
    return false;
}

uint32_t ButtonHandler::getPressedDuration(ButtonType button) const {
    if (button >= BUTTON_COUNT || !_enabled[button]) {
        return 0;
    }
    
    if (_buttons[button].pressed) {
        return millis() - _buttons[button].pressTime;
    }
    return 0;
}

uint8_t ButtonHandler::getClickCount(ButtonType button) const {
    if (button >= BUTTON_COUNT || !_enabled[button]) {
        return 0;
    }
    return _buttons[button].clickCount;
}

bool ButtonHandler::areBothPressed() const {
    return _bothPressed;
}

bool ButtonHandler::wereBothPressed() {
    bool result = _bothPressedFlag;
    _bothPressedFlag = false;
    return result;
}

bool ButtonHandler::arePressed(const ButtonType* buttons, uint8_t count) const {
    for (uint8_t i = 0; i < count; i++) {
        if (!isPressed(buttons[i])) {
            return false;
        }
    }
    return true;
}

void ButtonHandler::setDebounceTime(uint32_t ms) {
    _debounceTime = ms;
}

void ButtonHandler::setLongPressTime(uint32_t ms) {
    _longPressTime = ms;
}

void ButtonHandler::setDoubleClickTime(uint32_t ms) {
    _doubleClickTime = ms;
}

void ButtonHandler::setHoldTime(uint32_t ms) {
    _holdTime = ms;
}

void ButtonHandler::setEnabled(ButtonType button, bool enabled) {
    if (button < BUTTON_COUNT) {
        _enabled[button] = enabled;
        if (!enabled) {
            resetButton(button);
        }
    }
}

void ButtonHandler::setEventCallback(void (*callback)(ButtonType, ButtonEvent)) {
    _eventCallback = callback;
}

void ButtonHandler::setPressCallback(ButtonType button, void (*callback)()) {
    if (button < BUTTON_COUNT) {
        _pressCallbacks[button] = callback;
    }
}

void ButtonHandler::setLongPressCallback(ButtonType button, void (*callback)()) {
    if (button < BUTTON_COUNT) {
        _longPressCallbacks[button] = callback;
    }
}

void ButtonHandler::reset() {
    for (int i = 0; i < BUTTON_COUNT; i++) {
        resetButton((ButtonType)i);
    }
    _bothPressed = false;
    _bothPressedFlag = false;
}

void ButtonHandler::resetButton(ButtonType button) {
    if (button >= BUTTON_COUNT) return;
    
    ButtonState& btn = _buttons[button];
    btn.pressed = false;
    btn.lastState = false;
    btn.lastDebounceTime = 0;
    btn.pressTime = 0;
    btn.releaseTime = 0;
    btn.lastClickTime = 0;
    btn.clickCount = 0;
    btn.longPressTriggered = false;
    btn.holdTriggered = false;
    btn.pendingEvent = BUTTON_NONE;
}

const char* ButtonHandler::getButtonName(ButtonType button) {
    switch (button) {
        case BUTTON_UP:    return "UP";
        case BUTTON_DOWN:  return "DOWN";
        case BUTTON_RESET: return "RESET";
        default:           return "UNKNOWN";
    }
}

const char* ButtonHandler::getEventName(ButtonEvent event) {
    switch (event) {
        case BUTTON_NONE:         return "NONE";
        case BUTTON_PRESS:        return "PRESS";
        case BUTTON_RELEASE:      return "RELEASE";
        case BUTTON_LONG_PRESS:   return "LONG_PRESS";
        case BUTTON_DOUBLE_PRESS: return "DOUBLE_PRESS";
        case BUTTON_TRIPLE_PRESS: return "TRIPLE_PRESS";
        case BUTTON_HOLD:         return "HOLD";
        default:                  return "UNKNOWN";
    }
}

void ButtonHandler::printDebug() const {
    Serial.println("Button States:");
    for (int i = 0; i < BUTTON_COUNT; i++) {
        if (_enabled[i]) {
            Serial.print("  ");
            Serial.print(getButtonName((ButtonType)i));
            Serial.print(": ");
            Serial.print(_buttons[i].pressed ? "PRESSED" : "RELEASED");
            Serial.print(", clicks=");
            Serial.print(_buttons[i].clickCount);
            Serial.print(", event=");
            Serial.println(getEventName(_buttons[i].pendingEvent));
        }
    }
}

// Private helper functions

void ButtonHandler::_initButton(ButtonType button, uint8_t pin) {
    ButtonState& btn = _buttons[button];
    btn.pin = pin;
    btn.pressed = false;
    btn.lastState = false;
    btn.lastDebounceTime = 0;
    btn.pressTime = 0;
    btn.releaseTime = 0;
    btn.lastClickTime = 0;
    btn.clickCount = 0;
    btn.longPressTriggered = false;
    btn.holdTriggered = false;
    btn.pendingEvent = BUTTON_NONE;
}

void ButtonHandler::_updateButton(ButtonType button) {
    ButtonState& btn = _buttons[button];
    
    // Read current state (active LOW with pullup)
    bool currentState = !_readButton(btn.pin);
    uint32_t now = millis();
    
    // Debouncing
    if (currentState != btn.lastState) {
        btn.lastDebounceTime = now;
    }
    
    // Check if debounce time has passed
    if ((now - btn.lastDebounceTime) > _debounceTime) {
        // State has been stable for debounce period
        
        if (currentState != btn.pressed) {
            btn.pressed = currentState;
            
            if (btn.pressed) {
                // Button was just pressed
                btn.pressTime = now;
                btn.longPressTriggered = false;
                btn.holdTriggered = false;
                
                // Check for multi-click
                if ((now - btn.lastClickTime) < _doubleClickTime) {
                    btn.clickCount++;
                    if (btn.clickCount == 2) {
                        _triggerEvent(button, BUTTON_DOUBLE_PRESS);
                    } else if (btn.clickCount == 3) {
                        _triggerEvent(button, BUTTON_TRIPLE_PRESS);
                        btn.clickCount = 0;  // Reset after triple
                    }
                } else {
                    btn.clickCount = 1;
                    _triggerEvent(button, BUTTON_PRESS);
                }
                btn.lastClickTime = now;
                
                // Call press callback if set
                if (_pressCallbacks[button]) {
                    _pressCallbacks[button]();
                }
                
            } else {
                // Button was just released
                btn.releaseTime = now;
                _triggerEvent(button, BUTTON_RELEASE);
            }
        }
        
        // Check for long press and hold while pressed
        if (btn.pressed) {
            uint32_t pressDuration = now - btn.pressTime;
            
            if (!btn.longPressTriggered && pressDuration >= _longPressTime) {
                btn.longPressTriggered = true;
                _triggerEvent(button, BUTTON_LONG_PRESS);
                
                // Call long press callback if set
                if (_longPressCallbacks[button]) {
                    _longPressCallbacks[button]();
                }
            }
            
            if (!btn.holdTriggered && pressDuration >= _holdTime) {
                btn.holdTriggered = true;
                _triggerEvent(button, BUTTON_HOLD);
            }
        }
    }
    
    btn.lastState = currentState;
    
    // Clear click count if timeout exceeded
    if (btn.clickCount > 0 && (now - btn.lastClickTime) > _doubleClickTime) {
        if (!btn.pressed) {
            btn.clickCount = 0;
        }
    }
}

void ButtonHandler::_triggerEvent(ButtonType button, ButtonEvent event) {
    _buttons[button].pendingEvent = event;
    
    // Call event callback if set
    if (_eventCallback) {
        _eventCallback(button, event);
    }
}

bool ButtonHandler::_readButton(uint8_t pin) const {
    return digitalRead(pin);
}

// ============================================================================
// ButtonSequence Implementation
// ============================================================================

ButtonSequence::ButtonSequence()
    : _length(0)
    , _lastPressTime(0)
    , _timeout(2000) {  // 2 second default timeout
}

void ButtonSequence::addPress(ButtonType button) {
    uint32_t now = millis();
    
    // Check for timeout
    if (_length > 0 && (now - _lastPressTime) > _timeout) {
        clear();
    }
    
    // Add to sequence if not full
    if (_length < MAX_SEQUENCE) {
        _sequence[_length++] = button;
        _lastPressTime = now;
    } else {
        // Shift sequence and add new press
        for (uint8_t i = 0; i < MAX_SEQUENCE - 1; i++) {
            _sequence[i] = _sequence[i + 1];
        }
        _sequence[MAX_SEQUENCE - 1] = button;
        _lastPressTime = now;
    }
}

bool ButtonSequence::matches(const ButtonType* pattern, uint8_t length) const {
    if (length != _length) {
        return false;
    }
    
    for (uint8_t i = 0; i < length; i++) {
        if (_sequence[i] != pattern[i]) {
            return false;
        }
    }
    
    return true;
}

void ButtonSequence::clear() {
    _length = 0;
    _lastPressTime = 0;
}