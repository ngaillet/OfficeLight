/**
 * @file main.cpp
 * @brief ESP8266 SK6812 RGBW LED Strip Controller
 * 
 * Main entry point: initializes hardware, WiFi, web server, and MQTT.
 * Runs non-blocking loop for all components.
 * 
 * Hardware: NodeMCU ESP8266 (ESP-12E) + SK6812 RGBW 60 LEDs on GPIO5 (D1)
 * 
 * Features:
 * - Boot: immediate white on W channel (no WiFi/MQTT wait)
 * - Web server: responsive HTML page with REST API
 * - MQTT: command topics + state publishing with retain
 * - Rainbow chase animation: non-blocking millis()-based
 */

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include "config.h"
#include "led_control.h"
#include "web_server.h"
#include "mqtt_control.h"

// Global instances
LedControl ledControl;
WiFiClient wifiClient;
WebServerControl webServer(ledControl);
MqttControl mqttControl(ledControl, wifiClient);

// WiFi reconnection timing
unsigned long lastWifiReconnectAttempt = 0;
bool wifiWasConnected = false;

// Forward declaration
void handleWiFi();

void setup() {
    // Serial for debugging
    Serial.begin(115200);
    Serial.println();
    Serial.println(F("========================================"));
    Serial.println(F("ESP8266 SK6812 RGBW LED Strip Controller"));
    Serial.println(F("========================================"));
    Serial.printf("LED_PIN: %d (D1), LED_COUNT: %d, TYPE: GRBW\n", LED_PIN, LED_COUNT);
    
    // Initialize LED strip FIRST - immediate white at boot
    ledControl.begin();
    Serial.println(F("LED strip initialized - white on W channel"));
    
    // Initialize WiFi (non-blocking, runs in background)
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print(F("Connecting to WiFi: "));
    Serial.println(WIFI_SSID);
    
    // Initialize web server
    webServer.begin();
    
    // Initialize MQTT
    mqttControl.begin();
    
    Serial.println(F("Setup complete - entering main loop"));
}

void loop() {
    // Handle WiFi reconnection (non-blocking)
    handleWiFi();
    
    // Update LED animations (non-blocking)
    ledControl.update();
    
    // Handle web server clients
    webServer.handleClient();
    
    // Handle MQTT (reconnection + message processing)
    mqttControl.loop();
    
    // Small yield for ESP8266 background tasks
    yield();
}

void handleWiFi() {
    if (WiFi.status() == WL_CONNECTED) {
        if (!wifiWasConnected) {
            wifiWasConnected = true;
            Serial.print(F("WiFi connected! IP: "));
            Serial.println(WiFi.localIP());
            Serial.print(F("RSSI: "));
            Serial.print(WiFi.RSSI());
            Serial.println(F(" dBm"));
        }
    } else {
        if (wifiWasConnected) {
            wifiWasConnected = false;
            Serial.println(F("WiFi disconnected"));
        }
        
        // Non-blocking reconnection attempt
        unsigned long now = millis();
        if (now - lastWifiReconnectAttempt >= WIFI_RECONNECT_INTERVAL) {
            lastWifiReconnectAttempt = now;
            Serial.println(F("WiFi reconnecting..."));
            WiFi.reconnect();
        }
    }
}