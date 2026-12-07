#include <WebServer.h>  
#include <HTTPUpdate.h>  
#include <ArduinoJson.h>
#include <WiFi.h>  
#include <FS.h>
#include <SD.h>
#include "esp_task_wdt.h"
#include "web_handlers.h"
#include "html_pages.h"
#include "sensor_handlers.h"
#include "weather_forecast.h"
#include "blynk_handler.h"
#include "sd_card_handler.h"
#include "rtc_handler.h"
#include "../include/config.h"


// Define the server here (ONLY ONCE)
WebServer server(80);  
bool otaLoggedIn = false;
bool otaInProgress = false;
unsigned long otaLoginTime = 0;

// ========== Main Control Handlers ==========

void handleRoot() {
    server.sendHeader("Content-Type", "text/html; charset=utf-8");
    server.send(200, "text/html", MAIN_PAGE_HTML);
}

void handleData() {
    updateSensors();
    
    StaticJsonDocument<512> doc;  // Increased size for more data
    
    // Internal sensor data
    doc["temperature"] = latestTemperature;
    doc["humidity"] = latestHumidity;
    doc["pressure"] = latestPressure;
    
    // External sensor data (NEW)
    doc["external_temperature"] = externalTemperature;
    doc["external_humidity"] = externalHumidity;
    doc["external_pressure"] = externalPressure;
    
    // Weather forecast (from external sensor)
    doc["weather"]["forecast"] = getWeatherDescription();
    doc["weather"]["trend1h"] = getPressureTrend1h();
    doc["weather"]["trend3h"] = getPressureTrend3h();
    doc["weather"]["trend6h"] = getPressureTrend6h();
    doc["weather"]["icon"] = getWeatherIcon();
    
    // Relay states
    doc["fan"] = fanState;
    doc["exhaust"] = exhaustState;
    doc["tank"] = tankActive ? 1 : 0;
    doc["fog"] = fogActive ? 1 : 0;
    doc["blynkConnected"] = isBlynkConnected() ? 1 : 0;
    doc["autofan"] = isAutoFanEnabled() ? 1 : 0;
    doc["sdCardReady"] = isSDCardReady();
    
    // Temperature setpoints
    doc["tempOn"] = fanTempThresholdOn;
    doc["tempOff"] = fanTempThresholdOff;

    // RTC time
    doc["rtcReady"] = isRTCReady();
    doc["rtcTime"] = getRTCTime();
    doc["rtcDate"] = getRTCDate();

    String json;
    serializeJson(doc, json);
    server.send(200, "application/json", json);
}

void handleFan() {
    Serial.print("handleFan called - state: ");
    Serial.println(server.arg("state"));
    if (server.hasArg("state")) {
        String state = server.arg("state");
        if (state == "on") {
            fanState = 1;
            setFan(true);
            Serial.println("Fan turned ON");
        } else if (state == "off") {
            fanState = 0;
            setFan(false);
            Serial.println("Fan turned OFF");
        }
    }
    server.send(200, "application/json", "{\"success\":true}");
}

void handleExhaust() {
    Serial.print("handleExhaust called - state: ");
    Serial.println(server.arg("state"));
    if (server.hasArg("state")) {
        String state = server.arg("state");
        if (state == "on") {
            exhaustState = 1;
            setExhaust(true);
            Serial.println("Exhaust turned ON");
        } else if (state == "off") {
            exhaustState = 0;
            setExhaust(false);
            Serial.println("Exhaust turned OFF");
        }
    }
    server.send(200, "application/json", "{\"success\":true}");
}

void handleTank() {
    Serial.print("handleTank called - state: ");
    Serial.println(server.arg("state"));
    if (server.hasArg("state")) {
        String state = server.arg("state");
        if (state == "on") {
            startTank();
            Serial.println("Tank started");
        } else if (state == "off") {
            stopTank();
            Serial.println("Tank stopped");
        }
    }
    server.send(200, "application/json", "{\"success\":true}");
}

void handleFog() {
    Serial.print("handleFog called - state: ");
    Serial.println(server.arg("state"));
    if (server.hasArg("state")) {
        String state = server.arg("state");
        if (state == "on") {
            startFog();
            Serial.println("Fog started");
        } else if (state == "off") {
            stopFog();
            Serial.println("Fog stopped");
        }
    }
    server.send(200, "application/json", "{\"success\":true}");
}

void handleAutoFan() {
    Serial.print("handleAutoFan called - state: ");
    Serial.println(server.arg("state"));
    if (server.hasArg("state")) {
        String state = server.arg("state");
        if (state == "on") {
            setAutoFanEnabled(true);
            Serial.println("Auto Fan ENABLED");
            updateAutoFan(getTemperature());
            server.send(200, "application/json", "{\"success\":true,\"message\":\"Auto Fan ENABLED\",\"autofan\":1}");
        } else if (state == "off") {
            setAutoFanEnabled(false);
            Serial.println("Auto Fan DISABLED");
            server.send(200, "application/json", "{\"success\":true,\"message\":\"Auto Fan DISABLED\",\"autofan\":0}");
        } else {
            server.send(400, "application/json", "{\"success\":false,\"message\":\"Invalid state\"}");
        }
    } else {
        server.send(400, "application/json", "{\"success\":false,\"message\":\"Missing state parameter\"}");
    }
}

void handleSetpoints() {
    if (server.hasArg("on") && server.hasArg("off")) {
        float onTemp  = server.arg("on").toFloat();
        float offTemp = server.arg("off").toFloat();
        setTemperatureThresholds(onTemp, offTemp);
        String response = "{";
        response += "\"success\":true,";
        response += "\"message\":\"Thresholds updated\",";
        response += "\"on\":"  + String(fanTempThresholdOn)  + ",";
        response += "\"off\":" + String(fanTempThresholdOff);
        response += "}";
        server.send(200, "application/json", response);
    } else {
        server.send(400, "application/json", "{\"success\":false,\"message\":\"Missing on or off parameter\"}");
    }
}

void handleGetSetpoints() {
    String response = "{";
    response += "\"on\":"  + String(fanTempThresholdOn)  + ",";
    response += "\"off\":" + String(fanTempThresholdOff);
    response += "}";
    server.send(200, "application/json", response);
}

void handleBlynkToggle() {
    Serial.println("=== Blynk Toggle Handler Called ===");
    if (server.hasArg("action")) {
        String action = server.arg("action");
        Serial.print("Action: ");
        Serial.println(action);
        if (action == "connect") {
            Serial.println("Connecting to Blynk...");
            blynkConnect();
            server.send(200, "application/json", "{\"success\":true,\"message\":\"Blynk connecting...\"}");
        } else if (action == "disconnect") {
            Serial.println("Disconnecting from Blynk...");
            blynkDisconnect();
            server.send(200, "application/json", "{\"success\":true,\"message\":\"Blynk disconnected\"}");
        } else {
            server.send(400, "application/json", "{\"success\":false,\"message\":\"Invalid action\"}");
        }
    } else {
        Serial.println("Missing action parameter");
        server.send(400, "application/json", "{\"success\":false,\"message\":\"Missing action parameter\"}");
    }
}

// ========== SD Card Handler ==========

void handleDownloadLog() {
    if (!isSDCardReady()) {
        server.send(503, "text/plain", "SD Card not ready");
        return;
    }

    File file = SD.open("/data/sensor_log.csv");
    if (!file) {
        server.send(404, "text/plain", "Log file not found");
        return;
    }

    server.sendHeader("Content-Disposition", "attachment; filename=sensor_log.csv");
    server.sendHeader("Content-Length", String(file.size()));
    server.setContentLength(file.size());
    server.send(200, "text/csv", "");

    const size_t CHUNK_SIZE = 1024;
    uint8_t buffer[CHUNK_SIZE];
    while (file.available()) {
        size_t bytesRead = file.read(buffer, CHUNK_SIZE);
        server.sendContent(String((char*)buffer, bytesRead));
    }
    file.close();
}

void handleNotFound() {
    server.send(404, "text/plain", "404: Not Found");
}

// ========== OTA Handlers ==========

void handleOTARoot() {
    server.sendHeader("Content-Type", "text/html; charset=utf-8");
    String html = String(OTA_LOGIN_HTML);
    html.replace("{{STYLE}}", OTA_STYLE_CSS);
    server.send(200, "text/html", html);
}

void handleOTALogin() {
    if (server.method() != HTTP_POST) {
        server.send(405, "text/plain", "Method Not Allowed");
        return;
    }
    String username = server.arg("username");
    String password = server.arg("password");
    if (username == adminUser && password == adminPass) {
        otaLoggedIn  = true;
        otaLoginTime = millis();
        server.sendHeader("Location", "/ota/dashboard", true);
        server.send(302, "text/plain", "Redirecting...");
    } else {
        server.send(401, "text/html", "<html><body><center><h3>Invalid credentials!</h3><a href='/ota'>Try Again</a></center></body></html>");
    }
}

void handleOTADashboard() {
    if (!otaLoggedIn || (millis() - otaLoginTime) > OTA_SESSION_TIMEOUT) {
        otaLoggedIn = false;
        server.sendHeader("Location", "/ota", true);
        server.send(302, "text/plain", "Redirecting...");
        return;
    }
    server.sendHeader("Content-Type", "text/html; charset=utf-8");
    String html = String(OTA_DASHBOARD_HTML);
    html.replace("{{STYLE}}",    OTA_STYLE_CSS);
    html.replace("{{VERSION}}",  FIRMWARE_VERSION);
    html.replace("{{DATE}}",     FIRMWARE_DATE);
    html.replace("{{FEATURES}}", FIRMWARE_FEATURES);
    html.replace("{{HOSTNAME}}", hostname);
    html.replace("{{IP}}",       WiFi.localIP().toString());
    server.send(200, "text/html", html);
}

void handleOTASystemInfo() {
    if (!otaLoggedIn || (millis() - otaLoginTime) > OTA_SESSION_TIMEOUT) {
        server.send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        return;
    }
    StaticJsonDocument<256> json;
    json["freeHeap"]    = ESP.getFreeHeap();
    json["maxHeap"]     = ESP.getMaxAllocHeap();
    json["sketchSpace"] = ESP.getFreeSketchSpace();
    json["uptime"]      = String(millis() / 1000 / 60) + " minutes";
    String response;
    serializeJson(json, response);
    server.send(200, "application/json", response);
}

void handleOTAUpdate() {
    HTTPUpload& upload = server.upload();

    if (upload.status == UPLOAD_FILE_START) {
        otaInProgress = true;

        // Free up as much memory as possible before OTA
        esp_task_wdt_deinit();
        SD.end();
        blynkDisconnect();
        delay(200);

        Serial.printf("Free heap before OTA:    %u bytes\n", ESP.getFreeHeap());
        Serial.printf("Max alloc heap:          %u bytes\n", ESP.getMaxAllocHeap());
        Serial.printf("Free sketch space:       %u bytes\n", ESP.getFreeSketchSpace());
        Serial.printf("OTA Update Started:      %s\n",       upload.filename.c_str());

        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
            Update.printError(Serial);
            otaInProgress = false;
            return;
        }
        Serial.println("Update.begin() OK — writing firmware...");
    }
    else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
            Update.printError(Serial);
            otaInProgress = false;
            return;
        }
        Serial.printf("Written: %u bytes\n", upload.currentSize);
    }
    else if (upload.status == UPLOAD_FILE_END) {
        otaInProgress = false;
        if (Update.end(true)) {
            Serial.printf("OTA Success: %u bytes total\n", upload.totalSize);
        } else {
            Update.printError(Serial);
        }
    }
    else if (upload.status == UPLOAD_FILE_ABORTED) {
        otaInProgress = false;
        Update.abort();
        Serial.println("OTA Aborted by client");
    }
}

void handleOTALogout() {
    otaLoggedIn  = false;
    otaLoginTime = 0;
    server.sendHeader("Location", "/ota", true);
    server.send(302, "text/plain", "Redirecting...");
}

// ========== Web Server Setup ==========

void setupWebServer() {
    server.on("/",            handleRoot);
    server.on("/data",        handleData);
    server.on("/fan",         handleFan);
    server.on("/exhaust",     handleExhaust);
    server.on("/tank",        handleTank);
    server.on("/fog",         handleFog);
    server.on("/autofan",     handleAutoFan);
    server.on("/setpoints",   handleSetpoints);
    server.on("/getsetpoints",handleGetSetpoints);
    server.on("/blynk",       handleBlynkToggle);
    server.on("/download_log",handleDownloadLog);

    server.on("/ota",             handleOTARoot);
    server.on("/ota/login",       HTTP_POST, handleOTALogin);
    server.on("/ota/dashboard",   handleOTADashboard);
    server.on("/ota/api/system",  handleOTASystemInfo);
    server.on("/ota/logout",      handleOTALogout);

    server.on("/ota/update", HTTP_POST, []() {
        if (Update.hasError()) {
            server.send(500, "application/json", "{\"success\":false,\"message\":\"Update failed\"}");
        } else {
            server.send(200, "application/json", "{\"success\":true,\"message\":\"Update successful! Rebooting...\"}");
            delay(500);
            ESP.restart();
        }
    }, handleOTAUpdate);

    server.onNotFound(handleNotFound);

    server.begin();
    Serial.println("HTTP server started");
    Serial.println("Main Control: http://" + WiFi.localIP().toString());
    Serial.println("OTA Update:   http://" + WiFi.localIP().toString() + "/ota");
}