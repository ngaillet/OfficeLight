/**
 * @file mqtt_control.cpp
 * @brief MQTT client implementation for LED strip control
 */

#include "mqtt_control.h"

// Static instance pointer for callback
MqttControl* MqttControl::instance = nullptr;

MqttControl::MqttControl(LedControl& led, WiFiClient& wifi) 
    : ledControl(led), wifiClient(wifi) {
    instance = this;
}

MqttControl::~MqttControl() {
    if (mqttClient) {
        // Publish offline status before disconnecting
        if (mqttClient->connected()) {
            mqttClient->publish(topicStatus, "offline", true);
        }
        mqttClient->disconnect();
        delete mqttClient;
        mqttClient = nullptr;
    }
    instance = nullptr;
}

void MqttControl::begin() {
    buildTopics();
    
    mqttClient = new PubSubClient(wifiClient);
    mqttClient->setServer(MQTT_BROKER_IP, MQTT_BROKER_PORT);
    mqttClient->setCallback(mqttCallbackStatic);
    mqttClient->setBufferSize(512);
    
    // Set Last Will Testament - PubSubClient uses different API
    // Will be set in connect() call
    
    Serial.println(F("MQTT client initialized"));
}

void MqttControl::loop() {
    if (!mqttClient) return;
    
    // Check WiFi connection first
    if (WiFi.status() != WL_CONNECTED) {
        if (wasConnected) {
            Serial.println(F("WiFi disconnected, MQTT will reconnect when WiFi returns"));
            wasConnected = false;
        }
        return;
    }
    
    // Handle MQTT connection
    if (!mqttClient->connected()) {
        unsigned long now = millis();
        if (now - lastReconnectAttempt >= MQTT_RECONNECT_INTERVAL) {
            lastReconnectAttempt = now;
            
            Serial.print(F("MQTT connecting to "));
            Serial.print(MQTT_BROKER_IP);
            Serial.print(F("..."));
            
            bool connected = false;
            // Connect with Last Will Testament
            if (strlen(MQTT_USERNAME) > 0) {
                connected = mqttClient->connect(MQTT_CLIENT_ID, MQTT_USERNAME, MQTT_PASSWORD, topicStatus, 1, true, "offline");
            } else {
                connected = mqttClient->connect(MQTT_CLIENT_ID, topicStatus, 1, true, "offline");
            }
            
            if (connected) {
                Serial.println(F(" connected!"));
                wasConnected = true;
                
                // Publish online status
                mqttClient->publish(topicStatus, "online", true);
                
                // Subscribe to command topics
                subscribeTopics();
                
                // Publish current state
                publishState(true);
            } else {
                Serial.print(F(" failed, rc="));
                Serial.print(mqttClient->state());
                Serial.println(F(" retrying..."));
            }
        }
    } else {
        // Connected - process messages
        mqttClient->loop();
        wasConnected = true;
        
        // Periodic state publish
        unsigned long now = millis();
        if (now - lastStatePublish >= STATE_PUBLISH_INTERVAL) {
            lastStatePublish = now;
            publishState(false);
        }
    }
}

void MqttControl::publishState(bool force) {
    if (!mqttClient || !mqttClient->connected()) return;
    
    String json = ledControl.stateToJson();
    bool result = mqttClient->publish(topicState, json.c_str(), true);
    
    if (!result) {
        Serial.println(F("MQTT publish failed"));
    } else if (force) {
        Serial.println(F("MQTT state published (forced)"));
    }
}

void MqttControl::buildTopics() {
    const char* prefix = MQTT_TOPIC_PREFIX;
    
    snprintf(topicSetPower, sizeof(topicSetPower), "%sset/power", prefix);
    snprintf(topicSetBrightness, sizeof(topicSetBrightness), "%sset/brightness", prefix);
    snprintf(topicSetWhite, sizeof(topicSetWhite), "%sset/white", prefix);
    snprintf(topicSetColor, sizeof(topicSetColor), "%sset/color", prefix);
    snprintf(topicSetMode, sizeof(topicSetMode), "%sset/mode", prefix);
    snprintf(topicSetSpeed, sizeof(topicSetSpeed), "%sset/speed", prefix);
    snprintf(topicState, sizeof(topicState), "%sstate", prefix);
    snprintf(topicStatus, sizeof(topicStatus), "%sstatus", prefix);
    snprintf(topicAvailability, sizeof(topicAvailability), "%savailability", prefix);
}

void MqttControl::subscribeTopics() {
    if (!mqttClient || !mqttClient->connected()) return;
    
    mqttClient->subscribe(topicSetPower);
    mqttClient->subscribe(topicSetBrightness);
    mqttClient->subscribe(topicSetWhite);
    mqttClient->subscribe(topicSetColor);
    mqttClient->subscribe(topicSetMode);
    mqttClient->subscribe(topicSetSpeed);
    
    Serial.println(F("MQTT subscribed to command topics"));
}

void MqttControl::mqttCallbackStatic(char* topic, byte* payload, unsigned int length) {
    if (instance) {
        instance->mqttCallback(topic, payload, length);
    }
}

void MqttControl::mqttCallback(char* topic, byte* payload, unsigned int length) {
    String topicStr = String(topic);
    String payloadStr = cleanPayload(payload, length);
    payloadStr.trim();
    
    Serial.print(F("MQTT received: "));
    Serial.print(topicStr);
    Serial.print(F(" = "));
    Serial.println(payloadStr);
    
    // Route to appropriate handler
    if (topicStr == topicSetPower) {
        handleSetPower(payloadStr);
    } else if (topicStr == topicSetBrightness) {
        handleSetBrightness(payloadStr);
    } else if (topicStr == topicSetWhite) {
        handleSetWhite(payloadStr);
    } else if (topicStr == topicSetColor) {
        handleSetColor(payloadStr);
    } else if (topicStr == topicSetMode) {
        handleSetMode(payloadStr);
    } else if (topicStr == topicSetSpeed) {
        handleSetSpeed(payloadStr);
    }
    
    // Publish updated state after any change
    publishState(true);
}

String MqttControl::cleanPayload(byte* payload, unsigned int length) {
    String result;
    result.reserve(length);
    for (unsigned int i = 0; i < length; i++) {
        char c = (char)payload[i];
        if (c >= 32 && c <= 126) {  // Printable ASCII only
            result += c;
        }
    }
    return result;
}

bool MqttControl::parseBool(const String& payload) {
    String p = payload;
    p.trim();
    p.toUpperCase();
    return p == "ON" || p == "TRUE" || p == "1" || p == "YES";
}

int MqttControl::parseInt(const String& payload, int minVal, int maxVal) {
    String p = payload;
    p.trim();
    int value = p.toInt();
    return constrain(value, minVal, maxVal);
}

void MqttControl::handleSetPower(const String& payload) {
    bool on = parseBool(payload);
    ledControl.setPower(on);
    Serial.print(F("MQTT: Power set to "));
    Serial.println(on ? "ON" : "OFF");
}

void MqttControl::handleSetBrightness(const String& payload) {
    int value = parseInt(payload, 0, 100);
    ledControl.setBrightness((uint8_t)value);
    Serial.print(F("MQTT: Brightness set to "));
    Serial.println(value);
}

void MqttControl::handleSetWhite(const String& payload) {
    int value = parseInt(payload, 0, 255);
    ledControl.setWhiteValue((uint8_t)value);
    Serial.print(F("MQTT: White channel set to "));
    Serial.println(value);
}

void MqttControl::handleSetColor(const String& payload) {
    uint32_t color;
    if (LedControl::parseColor(payload, color)) {
        ledControl.setRgbColor(color);
        Serial.print(F("MQTT: Color set to "));
        Serial.println(payload);
    } else {
        Serial.print(F("MQTT: Invalid color format: "));
        Serial.println(payload);
    }
}

void MqttControl::handleSetMode(const String& payload) {
    String p = payload;
    p.trim();
    p.toLowerCase();
    
    if (p == "static") {
        ledControl.setMode(LedMode::STATIC);
        Serial.println(F("MQTT: Mode set to STATIC"));
    } else if (p == "rainbow") {
        ledControl.setMode(LedMode::RAINBOW);
        Serial.println(F("MQTT: Mode set to RAINBOW"));
    } else {
        Serial.print(F("MQTT: Invalid mode: "));
        Serial.println(payload);
    }
}

void MqttControl::handleSetSpeed(const String& payload) {
    int value = parseInt(payload, 1, 100);
    ledControl.setRainbowSpeed((uint8_t)value);
    Serial.print(F("MQTT: Rainbow speed set to "));
    Serial.println(value);
}