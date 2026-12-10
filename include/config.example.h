/**
 * @file config.example.h
 * @brief Configuration template for ESP8266 SK6812 RGBW LED strip controller
 * 
 * Copy this file to config.h and fill in your values.
 * config.h is gitignored and will not be committed.
 */

#ifndef CONFIG_H
#define CONFIG_H

// ==================== WiFi Configuration ====================
#define WIFI_SSID        "VOTRE_SSID"
#define WIFI_PASSWORD    "VOTRE_MOT_DE_PASSE"

// ==================== MQTT Configuration ====================
#define MQTT_BROKER_IP   "192.168.1.xxx"   // IP or hostname of MQTT broker
#define MQTT_BROKER_PORT 1883              // Default MQTT port
#define MQTT_CLIENT_ID   "esp8266-led-strip-01"
#define MQTT_USERNAME    ""                // Optional, leave empty if not used
#define MQTT_PASSWORD    ""                // Optional, leave empty if not used

// MQTT Topic prefix (must end with /)
#define MQTT_TOPIC_PREFIX "maison/bande1/"

// ==================== LED Strip Configuration ====================
// These can be overridden in platformio.ini build_flags
#ifndef LED_PIN
#define LED_PIN 5        // GPIO5 = D1 on NodeMCU
#endif

#ifndef LED_COUNT
#define LED_COUNT 60     // Number of LEDs in the strip
#endif

#ifndef LED_TYPE
#define LED_TYPE NEO_GRBW  // SK6812 RGBW color order
#endif

#ifndef LED_FREQ
#define LED_FREQ NEO_KHZ800  // 800 kHz timing
#endif

// Default brightness at boot (0-100%)
#define DEFAULT_BRIGHTNESS 50

// Default white channel value at boot (0-255)
#define DEFAULT_WHITE_VALUE 255

// Default mode at boot: "static" or "rainbow"
#define DEFAULT_MODE "static"

// Default rainbow speed (1-100, higher = faster)
#define DEFAULT_RAINBOW_SPEED 20

// ==================== Web Server Configuration ====================
#define WEB_SERVER_PORT 80

// ==================== Timing Configuration ====================
// WiFi reconnection interval (ms)
#define WIFI_RECONNECT_INTERVAL 30000

// MQTT reconnection interval (ms)
#define MQTT_RECONNECT_INTERVAL 5000

// State publish interval (ms) - for periodic state updates
#define STATE_PUBLISH_INTERVAL 10000

// Rainbow animation update interval (ms)
#define RAINBOW_UPDATE_INTERVAL 50

#endif // CONFIG_H