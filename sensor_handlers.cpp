#include "sensor_handlers.h"
#include "weather_forecast.h"
#include "../include/config.h"
#include <Wire.h>

// ============================================
// INTERNAL SENSOR (Greenhouse) - I2C Bus 0
// ============================================
Adafruit_BME280 bme;
float latestTemperature = 0;
float latestHumidity = 0;
float latestPressure = 0;
bool sensorInitialized = false;

// ============================================
// EXTERNAL SENSOR (Outdoor) - I2C Bus 1
// ============================================
Adafruit_BME280 bmeExternal;
float externalTemperature = 0;
float externalHumidity = 0;
float externalPressure = 0;
bool externalSensorInitialized = false;

// Separate I2C bus for external sensor
TwoWire I2C_External = TwoWire(1);

unsigned long lastSensorRead = 0;

// ============================================
// I2C SCANNER (for debugging)
// ============================================
void scanI2C(TwoWire &wire, const char* busName, int sda, int scl) {
    Serial.printf("Scanning I2C bus %s (SDA=%d, SCL=%d)...\n", busName, sda, scl);
    byte error, address;
    int nDevices = 0;
    
    for(address = 1; address < 127; address++) {
        wire.beginTransmission(address);
        error = wire.endTransmission();
        if (error == 0) {
            Serial.printf("  I2C device found at address 0x%02X\n", address);
            nDevices++;
            if (address == 0x76 || address == 0x77) {
                Serial.printf("  *** This is a BME280 on bus %s! ***\n", busName);
            }
        }
    }
    if (nDevices == 0) {
        Serial.printf("  No I2C devices found on bus %s - check wiring!\n", busName);
    }
}

// ============================================
// INTERNAL SENSOR INITIALIZATION
// ============================================
void initSensors() {
    Serial.println("\n========================================");
    Serial.println("Initializing INTERNAL BME280 Sensor");
    Serial.println("========================================");
    
    // I2C bus 0 is already initialized in main.cpp with pins 21,22
    // Wire.begin() is called in main.cpp, so we don't call it again
    
    delay(100);
    scanI2C(Wire, "INTERNAL", I2C_SDA, I2C_SCL);
    
    if (bme.begin(0x76, &Wire)) {
        sensorInitialized = true;
        bme.setSampling(Adafruit_BME280::MODE_NORMAL,
                       Adafruit_BME280::SAMPLING_X2,
                       Adafruit_BME280::SAMPLING_X1,
                       Adafruit_BME280::SAMPLING_X1,
                       Adafruit_BME280::FILTER_X2);
        
        delay(100);
        latestTemperature = bme.readTemperature();
        latestHumidity = bme.readHumidity();
        latestPressure = bme.readPressure() / 100.0F;
        
        Serial.printf(" ✅ INTERNAL BME280 initialized!\n");
        Serial.printf("    Temp: %.1f°C, Humidity: %.1f%%, Pressure: %.1f hPa\n", 
                     latestTemperature, latestHumidity, latestPressure);
    } else {
        Serial.println(" ❌ INTERNAL BME280 NOT found on bus 0!");
        sensorInitialized = false;
    }
}

// ============================================
// EXTERNAL SENSOR INITIALIZATION
// ============================================
void initExternalSensor() {
    Serial.println("\n========================================");
    Serial.println("Initializing EXTERNAL BME280 Sensor");
    Serial.println("========================================");
    
    // Initialize I2C bus 1 with pins from config.h
    I2C_External.begin(I2C2_SDA, I2C2_SCL, 100000);
    delay(100);
    
    scanI2C(I2C_External, "EXTERNAL", I2C2_SDA, I2C2_SCL);
    
    if (bmeExternal.begin(0x76, &I2C_External)) {
        externalSensorInitialized = true;
        bmeExternal.setSampling(Adafruit_BME280::MODE_NORMAL,
                               Adafruit_BME280::SAMPLING_X2,
                               Adafruit_BME280::SAMPLING_X1,
                               Adafruit_BME280::SAMPLING_X1,
                               Adafruit_BME280::FILTER_X2);
        
        delay(100);
        externalTemperature = bmeExternal.readTemperature();
        externalHumidity = bmeExternal.readHumidity();
        externalPressure = bmeExternal.readPressure() / 100.0F;
        
        Serial.printf(" ✅ EXTERNAL BME280 initialized!\n");
        Serial.printf("    Temp: %.1f°C, Humidity: %.1f%%, Pressure: %.1f hPa\n", 
                     externalTemperature, externalHumidity, externalPressure);
        
        // Initialize weather forecasting using EXTERNAL sensor pressure
        initWeatherForecast();
        Serial.println("\n✅ Weather forecasting initialized using EXTERNAL sensor!");
    } else {
        Serial.println(" ❌ EXTERNAL BME280 NOT found on bus 1!");
        externalSensorInitialized = false;
    }
}

// ============================================
// UPDATE SENSORS
// ============================================
void updateSensors() {
    if (millis() - lastSensorRead >= 2000) {
        lastSensorRead = millis();
        
        // Update INTERNAL sensor
        if (sensorInitialized) {
            float temp = bme.readTemperature();
            float hum = bme.readHumidity();
            float pres = bme.readPressure() / 100.0F;
            
            if (!isnan(temp) && temp > -40 && temp < 85) {
                latestTemperature = temp;
            }
            if (!isnan(hum) && hum >= 0 && hum <= 100) {
                latestHumidity = hum;
            }
            if (!isnan(pres) && pres >= 300 && pres <= 1100) {
                latestPressure = pres;
            }
        }
    }
}

void updateExternalSensor() {
    if (!externalSensorInitialized) return;
    
    // Independent timing for external sensor (every 2 seconds)
    static unsigned long lastExternalRead = 0;
    if (millis() - lastExternalRead >= 2000) {
        lastExternalRead = millis();
        
        float temp = bmeExternal.readTemperature();
        float hum = bmeExternal.readHumidity();
        float pres = bmeExternal.readPressure() / 100.0F;
        
        if (!isnan(temp) && temp > -40 && temp < 85) {
            externalTemperature = temp;
        }
        if (!isnan(hum) && hum >= 0 && hum <= 100) {
            externalHumidity = hum;
        }
        if (!isnan(pres) && pres >= 300 && pres <= 1100) {
            externalPressure = pres;
            // Add pressure reading for weather forecast
            extern void addPressureReading(float pressure);
            addPressureReading(pres);
        }
        
        // Debug output every 10 readings
        static int debugCounter = 0;
        if (++debugCounter >= 10) {
            debugCounter = 0;
            Serial.print("External BME280 - Temp: ");
            Serial.print(externalTemperature);
            Serial.print("°C, Humidity: ");
            Serial.print(externalHumidity);
            Serial.print("%, Pressure: ");
            Serial.print(externalPressure);
            Serial.println(" hPa");
        }
    }
}

// ============================================
// INTERNAL SENSOR GETTERS
// ============================================
float getTemperature() {
    return latestTemperature;
}

float getHumidity() {
    return latestHumidity;
}

float getPressure() {
    return latestPressure;
}

// ============================================
// EXTERNAL SENSOR GETTERS
// ============================================
float getExternalTemperature() {
    return externalTemperature;
}

float getExternalHumidity() {
    return externalHumidity;
}

float getExternalPressure() {
    return externalPressure;
}

bool isSensorHealthy() {
    return sensorInitialized;
}

bool isExternalSensorHealthy() {
    return externalSensorInitialized;
}