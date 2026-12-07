#ifndef CONFIG_H
#define CONFIG_H

// ========== WiFi Credentials ==========
extern const char* ssid;
extern const char* password;
extern const char* hostname;

// ========== OTA Security ==========
extern const char* adminUser;
extern const char* adminPass;

// ========== Firmware Info ==========
#define FIRMWARE_VERSION "2.3.0"
#define FIRMWARE_DATE "2026-05-14"
#define FIRMWARE_FEATURES "BME280,Relays,OTA,Blynk,Dual_BME280"

// EEPROM addresses for storing setpoints
#define EEPROM_SIZE 64
#define EEPROM_ADDR_ON_TEMP 0
#define EEPROM_ADDR_OFF_TEMP 4
#define EEPROM_MAGIC_NUMBER 0xAA
#define EEPROM_ADDR_MAGIC 8

// ========== Pin Definitions for ESP32 ==========
// Internal BME280 (Greenhouse) - I2C Bus 0
#define I2C_SDA 21    // GPIO21 - Green wire
#define I2C_SCL 22    // GPIO22 - Yellow wire

// External BME280 (Outdoor) - I2C Bus 1
#define I2C2_SDA 25      // GPIO25 - Green wire
#define I2C2_SCL 16      // GPIO16 - Yellow wire

// Relay pins
#define RELAY_FAN 17
#define RELAY_EXHAUST 5
#define RELAY_VALVE_TANK 26
#define RELAY_VALVE_FOG 27
#define RELAY_WATER_PUMP 14

// ========== SD Card Pins ==========
#define SD_CS 13

// ========== Timing ==========
const unsigned long OTA_SESSION_TIMEOUT = 3600000;
const unsigned long SD_LOG_INTERVAL = 300000;

#endif