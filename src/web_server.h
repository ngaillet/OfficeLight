/**
 * @file web_server.h
 * @brief Embedded HTTP web server for LED strip control
 * 
 * Provides a responsive HTML page with REST API endpoints.
 * Uses fetch() for AJAX communication.
 */

#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <Arduino.h>
#include <ESP8266WebServer.h>
#include "led_control.h"

class WebServerControl {
public:
    WebServerControl(LedControl& ledControl);
    ~WebServerControl();
    
    void begin();
    void handleClient();
    
private:
    LedControl& ledControl;
    ESP8266WebServer* server = nullptr;
    
    // HTTP handlers
    void handleRoot();
    void handleApiState();
    void handleApiSet();
    void handleNotFound();
    
    // HTML content
    const char* getHtmlPage();
};

#endif // WEB_SERVER_H