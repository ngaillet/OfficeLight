/**
 * @file mqtt_control.h
 * @brief MQTT client for LED strip control
 * 
 * Handles MQTT connection, subscriptions, and state publishing.
 * Non-blocking reconnection logic.
 */

#ifndef MQTT_CONTROL_H
#define MQTT_CONTROL_H

#include <Arduino.h>
#include <PubSubClient.h>
#include <ESP8266WiFi.h>
#include "led_control.h"
#include "config.h"

class MqttControl {
public:
    MqttControl(LedControl& ledControl, WiFiClient& wifiClient);
    ~MqttControl();
    
    void begin();
    void loop();
    void publishState(bool force = false);
    
    // Connection status
    bool isConnected() const { return mqttClient && mqttClient->connected(); }
    
private:
    LedControl& ledControl;
    WiFiClient& wifiClient;
    PubSubClient* mqttClient = nullptr;
    
    // Static instance for callback
    static MqttControl* instance;
    
    // Timing
    unsigned long lastReconnectAttempt = 0;
    unsigned long lastStatePublish = 0;
    bool wasConnected = false;
    
    // Topic buffers
    char topicSetPower[64];
    char topicSetBrightness[64];
    char topicSetWhite[64];
    char topicSetColor[64];
    char topicSetMode[64];
    char topicSetSpeed[64];
    char topicState[64];
    char topicStatus[64];
    char topicAvailability[64];
    
    // MQTT callbacks
    static void mqttCallbackStatic(char* topic, byte* payload, unsigned int length);
    void mqttCallback(char* topic, byte* payload, unsigned int length);
    
    // Helpers
    void buildTopics();
    void subscribeTopics();
    void handleSetPower(const String& payload);
    void handleSetBrightness(const String& payload);
    void handleSetWhite(const String& payload);
    void handleSetColor(const String& payload);
    void handleSetMode(const String& payload);
    void handleSetSpeed(const String& payload);
    
    // Payload parsing
    static String cleanPayload(byte* payload, unsigned int length);
    static bool parseBool(const String& payload);
    static int parseInt(const String& payload, int minVal, int maxVal);
};

#endif // MQTT_CONTROL_H