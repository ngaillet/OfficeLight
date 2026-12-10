/**
 * @file led_control.cpp
 * @brief LED strip control implementation for SK6812 RGBW
 */

#include "led_control.h"

LedControl::LedControl() {
    // Constructor - initialization in begin()
}

LedControl::~LedControl() {
    if (strip) {
        delete strip;
        strip = nullptr;
    }
}

void LedControl::begin() {
    // Initialize LED strip
    strip = new Adafruit_NeoPixel(LED_COUNT, LED_PIN, LED_TYPE + LED_FREQ);
    strip->begin();
    strip->setBrightness(map(state.brightness, 0, 100, 0, 255));
    strip->clear();
    strip->show();
    
    // Set initial state: white channel only at boot
    state.powerOn = true;
    state.brightness = DEFAULT_BRIGHTNESS;
    state.whiteValue = DEFAULT_WHITE_VALUE;
    state.rgbColor = 0x000000;
    state.mode = (strcmp(DEFAULT_MODE, "rainbow") == 0) ? LedMode::RAINBOW : LedMode::STATIC;
    state.rainbowSpeed = DEFAULT_RAINBOW_SPEED;
    state.rainbowOffset = 0;
    state.lastRainbowUpdate = 0;
    
    // Show initial white
    updateStatic();
}

void LedControl::update() {
    if (!strip) return;
    
    if (!state.powerOn) {
        strip->clear();
        strip->show();
        return;
    }
    
    switch (state.mode) {
        case LedMode::STATIC:
            updateStatic();
            break;
        case LedMode::RAINBOW:
            updateRainbow();
            break;
        }
}

void LedControl::setState(const LedState& newState) {
    state = newState;
    // Validate and clamp
    state.brightness = clampBrightness(state.brightness);
    state.whiteValue = clampWhite(state.whiteValue);
    state.rainbowSpeed = clampSpeed(state.rainbowSpeed);
    
    if (strip) {
        strip->setBrightness(map(state.brightness, 0, 100, 0, 255));
    }
}

void LedControl::setPower(bool on) {
    state.powerOn = on;
    if (!on && strip) {
        strip->clear();
        strip->show();
    }
}

void LedControl::setBrightness(uint8_t brightness) {
    state.brightness = clampBrightness(brightness);
    if (strip) {
        strip->setBrightness(map(state.brightness, 0, 100, 0, 255));
        // Re-apply current color with new brightness
        if (state.powerOn) {
            if (state.mode == LedMode::STATIC) {
                updateStatic();
            }
        }
    }
}

void LedControl::setWhiteValue(uint8_t value) {
    state.whiteValue = clampWhite(value);
    // Auto-switch to static mode if setting white while in rainbow mode
    if (state.mode == LedMode::RAINBOW) {
        state.mode = LedMode::STATIC;
    }
    if (state.powerOn && state.mode == LedMode::STATIC) {
        updateStatic();
    }
}

void LedControl::setRgbColor(uint32_t color) {
    state.rgbColor = color;
    // Auto-set white to 0 when a non-black RGB color is selected
    uint8_t r = (color >> 16) & 0xFF;
    uint8_t g = (color >> 8) & 0xFF;
    uint8_t b = color & 0xFF;
    if (r != 0 || g != 0 || b != 0) {
        state.whiteValue = 0;
    }
    // Auto-switch to static mode if setting RGB color while in rainbow mode
    if (state.mode == LedMode::RAINBOW) {
        state.mode = LedMode::STATIC;
    }
    if (state.powerOn && state.mode == LedMode::STATIC) {
        updateStatic();
    }
}

void LedControl::setRgbColor(uint8_t r, uint8_t g, uint8_t b) {
    state.rgbColor = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    // Auto-set white to 0 when a non-black RGB color is selected
    if (r != 0 || g != 0 || b != 0) {
        state.whiteValue = 0;
    }
    // Auto-switch to static mode if setting RGB color while in rainbow mode
    if (state.mode == LedMode::RAINBOW) {
        state.mode = LedMode::STATIC;
    }
    if (state.powerOn && state.mode == LedMode::STATIC) {
        updateStatic();
    }
}

void LedControl::setMode(LedMode mode) {
    state.mode = mode;
    state.rainbowOffset = 0;
    state.lastRainbowUpdate = 0;
    // Auto-set white to 0 when switching to rainbow mode
    if (mode == LedMode::RAINBOW) {
        state.whiteValue = 0;
    }
}

void LedControl::setRainbowSpeed(uint8_t speed) {
    state.rainbowSpeed = clampSpeed(speed);
}

bool LedControl::parseColor(const String& colorStr, uint32_t& outColor) {
    String str = colorStr;
    str.trim();
    
    // Remove leading # if present
    if (str.startsWith("#")) {
        str = str.substring(1);
    }
    
    // Must be exactly 6 hex characters
    if (str.length() != 6) {
        return false;
    }
    
    // Parse hex
    char* endPtr;
    long value = strtol(str.c_str(), &endPtr, 16);
    if (*endPtr != '\0') {
        return false;
    }
    
    outColor = (uint32_t)value;
    return true;
}

String LedControl::stateToJson() const {
    String json = "{";
    json += "\"power\":" + String(state.powerOn ? "true" : "false") + ",";
    json += "\"brightness\":" + String(state.brightness) + ",";
    json += "\"white\":" + String(state.whiteValue) + ",";
    
    // Format RGB color as #RRGGBB
    char colorStr[8];
    snprintf(colorStr, sizeof(colorStr), "#%06lX", (unsigned long)state.rgbColor);
    json += "\"color\":\"" + String(colorStr) + "\",";
    
    json += "\"mode\":\"" + String(state.mode == LedMode::STATIC ? "static" : "rainbow") + "\",";
    json += "\"speed\":" + String(state.rainbowSpeed);
    json += "}";
    return json;
}

bool LedControl::applyJson(const String& json) {
    // Simple JSON parsing for our known keys
    bool changed = false;
    
    // Parse power
    int powerIdx = json.indexOf("\"power\"");
    if (powerIdx >= 0) {
        int colonIdx = json.indexOf(':', powerIdx);
        if (colonIdx >= 0) {
            String val = json.substring(colonIdx + 1);
            val.trim();
            if (val.startsWith("true")) {
                setPower(true);
                changed = true;
            } else if (val.startsWith("false")) {
                setPower(false);
                changed = true;
            }
        }
    }
    
    // Parse brightness
    int brightIdx = json.indexOf("\"brightness\"");
    if (brightIdx >= 0) {
        int colonIdx = json.indexOf(':', brightIdx);
        if (colonIdx >= 0) {
            String val = json.substring(colonIdx + 1);
            val.trim();
            int brightness = val.toInt();
            if (brightness >= 0 && brightness <= 100) {
                setBrightness((uint8_t)brightness);
                changed = true;
            }
        }
    }
    
    // Parse white
    int whiteIdx = json.indexOf("\"white\"");
    if (whiteIdx >= 0) {
        int colonIdx = json.indexOf(':', whiteIdx);
        if (colonIdx >= 0) {
            String val = json.substring(colonIdx + 1);
            val.trim();
            int white = val.toInt();
            if (white >= 0 && white <= 255) {
                setWhiteValue((uint8_t)white);
                changed = true;
            }
        }
    }
    
    // Parse color
    int colorIdx = json.indexOf("\"color\"");
    if (colorIdx >= 0) {
        int colonIdx = json.indexOf(':', colorIdx);
        if (colonIdx >= 0) {
            int quoteIdx = json.indexOf('"', colonIdx + 1);
            int endQuoteIdx = json.indexOf('"', quoteIdx + 1);
            if (quoteIdx >= 0 && endQuoteIdx > quoteIdx) {
                String colorStr = json.substring(quoteIdx + 1, endQuoteIdx);
                uint32_t color;
                if (parseColor(colorStr, color)) {
                    setRgbColor(color);
                    changed = true;
                }
            }
        }
    }
    
    // Parse mode
    int modeIdx = json.indexOf("\"mode\"");
    if (modeIdx >= 0) {
        int colonIdx = json.indexOf(':', modeIdx);
        if (colonIdx >= 0) {
            int quoteIdx = json.indexOf('"', colonIdx + 1);
            int endQuoteIdx = json.indexOf('"', quoteIdx + 1);
            if (quoteIdx >= 0 && endQuoteIdx > quoteIdx) {
                String modeStr = json.substring(quoteIdx + 1, endQuoteIdx);
                modeStr.trim();
                modeStr.toLowerCase();
                if (modeStr == "static") {
                    setMode(LedMode::STATIC);
                    changed = true;
                } else if (modeStr == "rainbow") {
                    setMode(LedMode::RAINBOW);
                    changed = true;
                }
            }
        }
    }
    
    // Parse speed
    int speedIdx = json.indexOf("\"speed\"");
    if (speedIdx >= 0) {
        int colonIdx = json.indexOf(':', speedIdx);
        if (colonIdx >= 0) {
            String val = json.substring(colonIdx + 1);
            val.trim();
            int speed = val.toInt();
            if (speed >= 1 && speed <= 100) {
                setRainbowSpeed((uint8_t)speed);
                changed = true;
            }
        }
    }
    
    return changed;
}

void LedControl::updateStatic() {
    if (!strip) return;
    
    // Combine RGB and White channels
    // Adafruit NeoPixel Color() takes (r, g, b, w) and reorders based on pixel type
    // For NEO_GRBW, it outputs G, R, B, W
    uint8_t r = (state.rgbColor >> 16) & 0xFF;
    uint8_t g = (state.rgbColor >> 8) & 0xFF;
    uint8_t b = state.rgbColor & 0xFF;
    uint8_t w = state.whiteValue;
    
    uint32_t color = strip->Color(r, g, b, w);  // Library handles GRBW reordering
    color = applyBrightness(color);
    
    for (uint16_t i = 0; i < LED_COUNT; i++) {
        strip->setPixelColor(i, color);
    }
    strip->show();
}

// HSV to RGB conversion (standard spectrum, like FastLED's hsv2rgb_spectrum / fill_rainbow)
// Hue: 0-255, Sat: 0-255, Val: 0-255
// Returns packed 0xRRGGBB
static uint32_t hsv2rgb_spectrum(uint8_t hue, uint8_t sat, uint8_t val) {
    // Standard HSV color wheel: 6 equal sections of 256/6 ≈ 42.66 values each
    // Section 0: Red -> Yellow (0-42)
    // Section 1: Yellow -> Green (43-85)
    // Section 2: Green -> Cyan (86-128)
    // Section 3: Cyan -> Blue (129-170)
    // Section 4: Blue -> Magenta (171-213)
    // Section 5: Magenta -> Red (214-255)
    
    uint8_t section = hue / 43;  // 0-5 (256/6 ≈ 42.66, so 43 per section)
    uint8_t offset = (hue % 43) * 6;  // Scale to 0-255 within section
    
    uint8_t r = 0, g = 0, b = 0;
    
    switch (section) {
        case 0:  // Red -> Yellow
            r = 255;
            g = offset;
            b = 0;
            break;
        case 1:  // Yellow -> Green
            r = 255 - offset;
            g = 255;
            b = 0;
            break;
        case 2:  // Green -> Cyan
            r = 0;
            g = 255;
            b = offset;
            break;
        case 3:  // Cyan -> Blue
            r = 0;
            g = 255 - offset;
            b = 255;
            break;
        case 4:  // Blue -> Magenta
            r = offset;
            g = 0;
            b = 255;
            break;
        case 5:  // Magenta -> Red
            r = 255;
            g = 0;
            b = 255 - offset;
            break;
    }
    
    // Apply saturation
    if (sat != 255) {
        uint8_t invsat = 255 - sat;
        r = (r * sat + invsat * 255) >> 8;
        g = (g * sat + invsat * 255) >> 8;
        b = (b * sat + invsat * 255) >> 8;
    }
    
    // Apply value (brightness)
    if (val != 255) {
        r = (r * val) >> 8;
        g = (g * val) >> 8;
        b = (b * val) >> 8;
    }
    
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
}

void LedControl::updateRainbow() {
    if (!strip) return;
    
    unsigned long now = millis();
    // Speed 1-100 maps to update interval ~10-500ms
    uint16_t updateInterval = map(state.rainbowSpeed, 1, 100, 500, 10);
    
    if (now - state.lastRainbowUpdate >= updateInterval) {
        state.lastRainbowUpdate = now;
        // Increment hue offset (0-255 for full color wheel)
        state.rainbowOffset = (state.rainbowOffset + 1) & 0xFF;
        
        // Calculate hue step per LED for full rainbow across strip
        // 256 hues / LED_COUNT = step per LED
        uint8_t hueStep = 256 / LED_COUNT;
        if (hueStep == 0) hueStep = 1;
        
        for (uint16_t i = 0; i < LED_COUNT; i++) {
            // Each LED gets a different hue, offset by animation
            uint8_t pixelHue = (state.rainbowOffset + i * hueStep) & 0xFF;
            
            // Full saturation, full value for rainbow
            uint32_t color = hsv2rgb_spectrum(pixelHue, 255, 255);
            
            // Apply white channel as base (mix with white)
            uint8_t w = state.whiteValue;
            uint8_t r = (color >> 16) & 0xFF;
            uint8_t g = (color >> 8) & 0xFF;
            uint8_t b = color & 0xFF;
            
            // Mix rainbow with white channel
            if (w > 0) {
                r = (r * (255 - w) + 255 * w) / 255;
                g = (g * (255 - w) + 255 * w) / 255;
                b = (b * (255 - w) + 255 * w) / 255;
            }
            
            uint32_t mixedColor = strip->Color(r, g, b, w);  // Library handles GRBW reordering
            mixedColor = applyBrightness(mixedColor);
            strip->setPixelColor(i, mixedColor);
        }
        strip->show();
    }
}

void LedControl::showColor(uint32_t color) {
    if (!strip) return;
    color = applyBrightness(color);
    for (uint16_t i = 0; i < LED_COUNT; i++) {
        strip->setPixelColor(i, color);
    }
    strip->show();
}

uint32_t LedControl::applyBrightness(uint32_t color) const {
    // Brightness is already applied via strip->setBrightness()
    // This is kept for potential per-pixel brightness adjustments
    return color;
}