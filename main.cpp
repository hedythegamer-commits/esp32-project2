#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <EEPROM.h>
#include <Wire.h>
#include "../include/config.h"
#include "relay_control.h"
#include "sensor_handlers.h"
#include "web_handlers.h"
#include "blynk_handler.h"
#include "wifi_handler.h"
#include "tft_handler.h"
#include "sd_card_handler.h"
#include "rtc_handler.h"

extern bool otaInProgress;

void setup() {
    Serial.begin(9600);
    Serial.println();
    Serial.println("========================================");
    Serial.println("  HedyHydro PRO Control System");
    Serial.print("  Firmware: ");
    Serial.println(FIRMWARE_VERSION);
    Serial.println("========================================");

    // ===== EEPROM =====
    EEPROM.begin(EEPROM_SIZE);

    // ===== Relays =====
    initRelays();
    loadSetpointsFromEEPROM();
    initAutoFan();

    // ===== I2C Bus 0 — start ONCE here =====
    // Shared by: Internal BME280 (0x76) + DS3231 RTC (0x68)
    Wire.begin(I2C_SDA, I2C_SCL);
    Wire.setClock(100000);
    delay(100);

    // ===== Internal BME280 — I2C bus 0 =====
    initSensors();
    delay(200); // Wait for I2C scan to finish and release bus lock

    // ===== DS3231 RTC — I2C bus 0 =====
    initRTC();
    delay(100);

    // ===== External BME280 — I2C bus 1 (GPIO25/16) =====
    // Also initialises weather forecast system
    initExternalSensor();
    delay(100);

    // ===== TFT Display =====
    initTFT();

    // ===== SD Card =====
    initSDCard();

    // ===== WiFi =====
    connectWiFi();

    // ===== mDNS =====
    if (MDNS.begin(hostname)) {
        Serial.println("mDNS started — http://" + String(hostname) + ".local");
    }

    // ===== Web Server =====
    setupWebServer();

    // ===== Blynk =====
    initBlynk();

    // ===== Boot summary =====
    Serial.println("========================================");
    Serial.println("  System Ready!");
    Serial.println("  I2C Bus 0 (GPIO21/22): Internal BME280 + DS3231");
    Serial.println("  I2C Bus 1 (GPIO25/16): External BME280");
    Serial.print("  RTC: ");
    Serial.println(isRTCReady() ? getRTCDateTime() : "NOT READY");
    Serial.print("  Auto Fan ON:  "); Serial.print(fanTempThresholdOn);  Serial.println("°C");
    Serial.print("  Auto Fan OFF: "); Serial.print(fanTempThresholdOff); Serial.println("°C");
    Serial.print("  Web: http://"); Serial.println(WiFi.localIP().toString());
    Serial.println("========================================");
}

void loop() {
    // Web server always runs first
    server.handleClient();

    // Skip everything during OTA flash
    if (otaInProgress) {
        delay(1);
        return;
    }

    runBlynk();

    // Internal sensor (greenhouse)
    updateSensors();

    // External sensor (outside) — also feeds weather forecast
    updateExternalSensor();

    // Auto fan uses internal temperature
    updateAutoFan(getTemperature());

    // TFT display
    updateTFTDisplay();

    // Touch input
    handleTouch();

    // SD card logging
    logSensorData();

    delay(10);
}