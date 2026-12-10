/**
 * @file led_control.h
 * @brief LED strip control for SK6812 RGBW
 * 
 * Handles LED state management, static color, and rainbow chase animation.
 * All timing is non-blocking using millis().
 */

#ifndef LED_CONTROL_H
#define LED_CONTROL_H

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "config.h"

// Forward declaration
class LedControl;

// LED operating modes
enum class LedMode {
    STATIC,
    RAINBOW
};

// LED state structure
struct LedState {
    bool powerOn = true;
    uint8_t brightness = DEFAULT_BRIGHTNESS;  // 0-100%
    uint8_t whiteValue = DEFAULT_WHITE_VALUE; // 0-255 (W channel)
    uint32_t rgbColor = 0x000000;             // RGB color (packed 0xRRGGBB)
    LedMode mode = LedMode::STATIC;
    uint8_t rainbowSpeed = DEFAULT_RAINBOW_SPEED; // 1-100
    
    // Internal animation state
    uint16_t rainbowOffset = 0;
    unsigned long lastRainbowUpdate = 0;
};

class LedControl {
public:
    LedControl();
    ~LedControl();
    
    // Initialization
    void begin();
    
    // Main update loop - call frequently from loop()
    void update();
    
    // State getters/setters
    const LedState& getState() const { return state; }
    void setState(const LedState& newState);
    
    // Individual setters (validate and clamp values)
    void setPower(bool on);
    void setBrightness(uint8_t brightness);  // 0-100
    void setWhiteValue(uint8_t value);       // 0-255
    void setRgbColor(uint32_t color);        // 0xRRGGBB
    void setRgbColor(uint8_t r, uint8_t g, uint8_t b);
    void setMode(LedMode mode);
    void setRainbowSpeed(uint8_t speed);     // 1-100
    
    // Parse color from hex string (#RRGGBB or RRGGBB)
    static bool parseColor(const String& colorStr, uint32_t& outColor);
    
    // Convert state to JSON string
    String stateToJson() const;
    
    // Apply state from JSON (partial update)
    bool applyJson(const String& json);

private:
    Adafruit_NeoPixel* strip = nullptr;
    LedState state;
    
    // Animation helpers
    void updateStatic();
    void updateRainbow();
    void showColor(uint32_t color);
    uint32_t applyBrightness(uint32_t color) const;
    uint32_t wheel(uint16_t pos) const;
    
    // Validation helpers
    static uint8_t clampBrightness(uint8_t value) { return min(value, (uint8_t)100); }
    static uint8_t clampWhite(uint8_t value) { return value; } // 0-255 already
    static uint8_t clampSpeed(uint8_t value) { return max((uint8_t)1, min(value, (uint8_t)100)); }
};

#endif // LED_CONTROL_H