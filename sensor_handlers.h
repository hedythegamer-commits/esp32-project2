#ifndef SENSOR_HANDLERS_H
#define SENSOR_HANDLERS_H

#include <Adafruit_BME280.h>
#include <Wire.h>

// Internal sensor (Greenhouse) - I2C Bus 0
extern Adafruit_BME280 bme;
extern float latestTemperature;
extern float latestHumidity;
extern float latestPressure;

// External sensor (Outdoor) - I2C Bus 1
extern Adafruit_BME280 bmeExternal;
extern float externalTemperature;
extern float externalHumidity;
extern float externalPressure;

// Function declarations
void initSensors();
void updateSensors();
void initExternalSensor();
void updateExternalSensor();

// Internal sensor getters
float getTemperature();
float getHumidity();
float getPressure();

// External sensor getters
float getExternalTemperature();
float getExternalHumidity();
float getExternalPressure();

bool isSensorHealthy();
bool isExternalSensorHealthy();

#endif