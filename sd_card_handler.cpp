#include "sd_card_handler.h"
#include "sensor_handlers.h"
#include "relay_control.h"
#include "weather_forecast.h"
#include "rtc_handler.h"
#include "../include/config.h"
#include <SD.h>
#include <time.h>


bool sdCardMounted = false;
unsigned long lastLogTime = 0;

void initSDCard() {
    Serial.println("Initializing SD card...");
      
    // Retry up to 3 times
    for (int attempt = 1; attempt <= 3; attempt++) {
        if (SD.begin(SD_CS)) {
            sdCardMounted = true;
            break;
        }
        Serial.printf("Mount attempt %d failed, retrying...\n", attempt);
        delay(500);
    }
    
    if (!sdCardMounted) {
        Serial.println("SD Card Mount Failed after 3 attempts!");
        return;
    }
    
    sdCardMounted = true;
    Serial.println("SD Card mounted successfully!");
    
    // Get card info
    uint8_t cardType = SD.cardType();
    if (cardType == CARD_NONE) {
        Serial.println("No SD card attached");
        sdCardMounted = false;
        return;
    }
    
    Serial.print("SD Card Type: ");
    switch(cardType) {
        case CARD_MMC: Serial.println("MMC"); break;
        case CARD_SD: Serial.println("SDSC"); break;
        case CARD_SDHC: Serial.println("SDHC"); break;
        default: Serial.println("UNKNOWN"); break;
    }
    
    uint64_t cardSize = SD.cardSize() / (1024 * 1024);
    Serial.printf("SD Card Size: %lluMB\n", cardSize);
    
    // Create data directory if it doesn't exist
    if (!SD.exists("/data")) {
        SD.mkdir("/data");
        Serial.println("Created /data directory");
    }
    
    // Create CSV header if log file doesn't exist
    createCSVHeader();
    
    // Delete logs older than 30 days (optional)
    deleteOldLogs(30);
}

void createCSVHeader() {
    if (!sdCardMounted) return;
    const char* logFile = "/data/sensor_log.csv";
    
    if (!SD.exists(logFile)) {
        File file = SD.open(logFile, FILE_WRITE);
        if (file) {
            file.println("DateTime,Int_Temp_C,Int_Humidity_Pct,Int_Pressure_hPa,Ext_Temp_C,Ext_Humidity_Pct,Ext_Pressure_hPa,Fan,Exhaust,Tank,Fog,Auto_Fan,Weather,Pressure_Trend");
            file.close();
            Serial.println("Created CSV header");
        }
    }
}

// This function now uses RTC if available
String getFormattedTimestamp() {
    // If RTC is ready, use it for real timestamps
    if (isRTCReady()) {
        return getRTCDateTime();
    }
    
    // Fallback to millis-based timestamp
    unsigned long uptime = millis() / 1000;
    unsigned long hours = uptime / 3600;
    unsigned long minutes = (uptime % 3600) / 60;
    unsigned long seconds = uptime % 60;
    
    char timestamp[30];
    snprintf(timestamp, sizeof(timestamp), "%02lu:%02lu:%02lu", hours, minutes, seconds);
    return String(timestamp);
}


void logSensorData() {
    if (!sdCardMounted) return;
    if (millis() - lastLogTime < SD_LOG_INTERVAL) return;
    lastLogTime = millis();
    
    // Format CSV line with both sensors
    char logLine[384];
    snprintf(logLine, sizeof(logLine),
        "%s,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%d,%d,%d,%d,%d,%s,%.1f\n",
        getFormattedTimestamp().c_str(),
        getTemperature(), getHumidity(), getPressure(),
        getExternalTemperature(), getExternalHumidity(), getExternalPressure(),
        fanState, exhaustState, tankActive ? 1 : 0, fogActive ? 1 : 0,
        autoFanEnabled ? 1 : 0,
        getWeatherDescription().c_str(),
        getPressureTrend3h()
    );
    
    File file = SD.open("/data/sensor_log.csv", FILE_APPEND);
    if (file) {
        file.print(logLine);
        file.close();
    }
}

void listSDCardFiles() {
    if (!sdCardMounted) {
        Serial.println("SD Card not mounted");
        return;
    }
    
    Serial.println("\n=== SD Card Contents ===");
    File root = SD.open("/");
    if (!root) {
        Serial.println("Failed to open root directory");
        return;
    }
    
    File file = root.openNextFile();
    while (file) {
        if (file.isDirectory()) {
            Serial.print("DIR: ");
            Serial.println(file.name());
        } else {
            Serial.print("FILE: ");
            Serial.print(file.name());
            Serial.print(" (");
            Serial.print(file.size());
            Serial.println(" bytes)");
        }
        file = root.openNextFile();
    }
    file.close();
    root.close();
    Serial.println("=======================\n");
}

void deleteOldLogs(int daysToKeep) {
    if (!sdCardMounted) return;
    
    unsigned long cutoffTime = millis() - (daysToKeep * 86400000UL);
    
    File root = SD.open("/data");
    if (!root) return;
    
    File file = root.openNextFile();
    while (file) {
        if (!file.isDirectory()) {
            // Check file modification time (simplified - ESP32 doesn't track easily)
            // For now, just list files
            Serial.print("Found log file: ");
            Serial.println(file.name());
        }
        file = root.openNextFile();
    }
    file.close();
    root.close();
}

bool isSDCardReady() {
    return sdCardMounted;
}

void writeToFile(const char* path, const char* data) {
    if (!sdCardMounted) return;
    
    File file = SD.open(path, FILE_WRITE);
    if (file) {
        file.print(data);
        file.close();
        Serial.printf("Written to %s\n", path);
    } else {
        Serial.printf("Failed to open %s for writing\n", path);
    }
}

String readFile(const char* path) {
    if (!sdCardMounted) return "";
    
    File file = SD.open(path);
    if (!file) {
        Serial.printf("Failed to open %s\n", path);
        return "";
    }
    
    String content = "";
    while (file.available()) {
        content += (char)file.read();
    }
    file.close();
    return content;
}

void appendToFile(const char* path, const char* data) {
    if (!sdCardMounted) return;
    
    File file = SD.open(path, FILE_APPEND);
    if (file) {
        file.print(data);
        file.close();
    }
}