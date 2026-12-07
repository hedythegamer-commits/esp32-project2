#include "../include/secrets.h"

// Blynk definitions MUST come before any Blynk includes
#define BLYNK_TEMPLATE_ID   SECRET_BLYNK_TEMPLATE_ID
#define BLYNK_TEMPLATE_NAME SECRET_BLYNK_TEMPLATE_NAME
#define BLYNK_AUTH_TOKEN    SECRET_BLYNK_TOKEN
#define BLYNK_PRINT Serial

// Now include Blynk library - ESP32 version
#include <BlynkSimpleEsp32.h> 

// Other includes
#include "blynk_handler.h"
#include "relay_control.h"
#include "sensor_handlers.h"

// Define Blynk Timer
BlynkTimer blynkTimer;

// Track Blynk connection status
static bool timerRegistered = false;
bool blynkConnected = false;
bool blynkManuallyDisabled = false;
unsigned long lastBlynkAttempt = 0;
const unsigned long BLYNK_RETRY_INTERVAL = 30000; // Retry every 30 seconds

void initBlynk() {
  Serial.println("Initializing Blynk...");
  Serial.print("Template ID: ");
  Serial.println(BLYNK_TEMPLATE_ID);
  Serial.print("Template Name: ");
  Serial.println(BLYNK_TEMPLATE_NAME);
  
  // Configure Blynk (non-blocking)
  Blynk.config(BLYNK_AUTH_TOKEN);
  
  // Don't auto-connect - wait for user or timer
  blynkConnected = false;
  blynkManuallyDisabled = false;
  lastBlynkAttempt = millis();
  
  Serial.println("Blynk configured. Use web interface to connect.");
}

void blynkConnect() {
  Serial.println("blynkConnect() called");
  if (blynkConnected) {
    Serial.println("Blynk already connected");
    return;
  }
  
  blynkManuallyDisabled = false;
  Serial.println("Manual Blynk connection requested...");
  
  // Make sure we have WiFi
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("ERROR: WiFi not connected! Cannot connect to Blynk.");
    return;
  }
  
  // Configure and connect
  Serial.print("Connecting to Blynk server...");
  Blynk.config(BLYNK_AUTH_TOKEN);
  Blynk.connect();
  
  // Wait for connection (non-blocking with timeout)
  unsigned long startAttempt = millis();
  const unsigned long BLYNK_CONNECT_TIMEOUT = 5000; // 5 second timeout
  
 while (millis() - startAttempt < BLYNK_CONNECT_TIMEOUT) {
    Blynk.run();
    if (Blynk.connected()) {
        blynkConnected = true;
        Serial.println(" CONNECTED!");
        Serial.println("Blynk connected successfully!");

        if (!timerRegistered) {                              // ← guard
            blynkTimer.setInterval(2000L, sendSensorData);  // ← only runs once
            timerRegistered = true;
        }

        delay(50);
        Blynk.syncAll();
        return;
    }
    delay(50);
}
  
  Serial.println(" FAILED!");
  Serial.println("Blynk connection failed - check token and internet");
}

void blynkDisconnect() {
  Serial.println("blynkDisconnect() called");
  Serial.println("Manual Blynk disconnect requested");
  Blynk.disconnect();
  blynkConnected = false;
  blynkManuallyDisabled = true;
  Serial.println("Blynk disconnected");
}

bool isBlynkConnected() {
  return blynkConnected && Blynk.connected();
}

void runBlynk() {
  // If manually disabled, don't try to reconnect
  if (blynkManuallyDisabled) {
    return;
  }
  
  // Always run Blynk to maintain connection
  Blynk.run();
  
  // Check if Blynk is connected
  if (Blynk.connected()) {
    if (!blynkConnected) {
        blynkConnected = true;
        Serial.println("Blynk connected!");

        if (!timerRegistered) {                              // ← guard
            blynkTimer.setInterval(2000L, sendSensorData);  // ← only runs once
            timerRegistered = true;
        }

        Blynk.syncAll();
    }
    blynkTimer.run();
    lastBlynkAttempt = millis();
} else {
    if (blynkConnected) {
        blynkConnected = false;
        Serial.println("Blynk connection lost!");
    }

    // Attempt to reconnect periodically (if not manually disabled)
    if (!blynkManuallyDisabled && (millis() - lastBlynkAttempt > BLYNK_RETRY_INTERVAL)) {
      lastBlynkAttempt = millis();
      Serial.print("Auto-reconnecting to Blynk...");
      Blynk.connect();
    }
  }
}

void sendSensorData() {
    if (!blynkConnected) return;
    
    // Internal sensor data (Greenhouse)
    float temperature = getTemperature();
    float humidity = getHumidity();
    float pressure = getPressure();
    
    Blynk.virtualWrite(BLYNK_VIRTUAL_TEMP, temperature);
    Blynk.virtualWrite(BLYNK_VIRTUAL_HUMIDITY, humidity);
    Blynk.virtualWrite(BLYNK_VIRTUAL_PRESSURE, pressure);
    
    // External sensor data (Outdoor)
    float extTemp = getExternalTemperature();
    float extHum = getExternalHumidity();
    float extPress = getExternalPressure();
    
    Blynk.virtualWrite(BLYNK_VIRTUAL_EXT_TEMP, extTemp);
    Blynk.virtualWrite(BLYNK_VIRTUAL_EXT_HUMIDITY, extHum);
    Blynk.virtualWrite(BLYNK_VIRTUAL_EXT_PRESSURE, extPress);
    
    // Send relay states to Blynk
    Blynk.virtualWrite(BLYNK_VIRTUAL_FAN, fanState);
    Blynk.virtualWrite(BLYNK_VIRTUAL_EXHAUST, exhaustState);
    Blynk.virtualWrite(BLYNK_VIRTUAL_TANK, tankActive ? 1 : 0);
    Blynk.virtualWrite(BLYNK_VIRTUAL_FOG, fogActive ? 1 : 0);
    
    // Debug output
    static unsigned long lastDebug = 0;
    if (millis() - lastDebug > 10000) {
        Serial.print("Blynk - Int Temp: ");
        Serial.print(temperature);
        Serial.print("°C, Ext Temp: ");
        Serial.print(extTemp);
        Serial.println("°C");
        lastDebug = millis();
    }
}

void syncBlynkDevices() {
  // Only sync if Blynk is connected
  if (!blynkConnected) return;
  
  // Force sync all virtual pins from Blynk cloud
  Blynk.syncVirtual(BLYNK_VIRTUAL_FAN);
  Blynk.syncVirtual(BLYNK_VIRTUAL_EXHAUST);
  Blynk.syncVirtual(BLYNK_VIRTUAL_TANK);
  Blynk.syncVirtual(BLYNK_VIRTUAL_FOG);
}

// ========== Blynk Widget Handlers ==========
BLYNK_WRITE(V9) { // Fog System
  int value = param.asInt();
  Serial.print("Blynk - Fog System: ");
  Serial.println(value ? "ON" : "OFF");
  
  if (value == 1) {
    startFog();
  } else {
    stopFog();
  }
}

BLYNK_WRITE(V11) { // Exhaust Fan
  int value = param.asInt();
  Serial.print("Blynk - Exhaust Fan: ");
  Serial.println(value ? "ON" : "OFF");
  
  if (value == 1) {
    exhaustState = 1;
    setExhaust(true);
  } else {
    exhaustState = 0;
    setExhaust(false);
  }
}

BLYNK_WRITE(V12) { // Circulation Fan
  int value = param.asInt();
  Serial.print("Blynk - Circulation Fan: ");
  Serial.println(value ? "ON" : "OFF");
  
  if (value == 1) {
    fanState = 1;
    setFan(true);
  } else {
    fanState = 0;
    setFan(false);
  }
}

BLYNK_WRITE(V15) { // Tank Fill
  int value = param.asInt();
  Serial.print("Blynk - Tank Fill: ");
  Serial.println(value ? "ON" : "OFF");
  
  if (value == 1) {
    startTank();
  } else {
    stopTank();
  }
}