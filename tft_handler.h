#ifndef TFT_HANDLER_H
#define TFT_HANDLER_H

#include <Arduino.h>
#include <WiFi.h>
#include <TFT_eSPI.h>

// Display dimensions (force to 480x320)
#undef TFT_WIDTH
#undef TFT_HEIGHT
#define TFT_WIDTH 480
#define TFT_HEIGHT 320

// Color definitions
#define COLOR_BACKGROUND TFT_BLACK
#define COLOR_TEXT TFT_WHITE
#define COLOR_VALUE TFT_CYAN
#define COLOR_EXTERNAL TFT_YELLOW

// External declarations
extern TFT_eSPI tft;

// Function declarations
void initTFT();
void updateTFTDisplay();
void drawSensorData(float temp, float hum, float pressure);
void drawExternalSensorData(float temp, float hum, float pressure);
void drawRelayStatus(int fan, int exhaust, int tank, int fog);
void drawAutoFanStatus(bool enabled, float setpointOn, float setpointOff);
void drawWeatherForecast();
void drawSDCardStatus();
void drawHeader();
void drawFooter();
void handleTouch();

#endif