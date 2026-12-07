#define USE_HSPI_PORT

#include "tft_handler.h"
#include "sensor_handlers.h"
#include "weather_forecast.h"
#include "relay_control.h"
#include "blynk_handler.h"
#include "sd_card_handler.h"
#include "rtc_handler.h"
#include "../include/config.h"
#include <SPI.h>

TFT_eSPI tft = TFT_eSPI();

unsigned long lastTFTUpdate = 0;
const unsigned long TFT_UPDATE_INTERVAL = 500;

// Track last states to avoid unnecessary redraws
float lastTemp = -999, lastHum = -999, lastPress = -999;
float lastExtTemp = -999, lastExtHum = -999, lastExtPress = -999;
int   lastFanState = -1, lastExhaustState = -1;
int   lastTankState = -1, lastFogState = -1;
bool  lastAutoFanState = false;
float lastSetpointOn = -1, lastSetpointOff = -1;
bool  lastWifiState = false;
bool  lastBlynkState = false;
bool  lastSdCardState = false;
unsigned long lastUptime = 0;
String lastIpAddr = "";
String lastWeatherDesc = "";
String lastWeatherIcon = "";
float  lastTrend3h = 0;
String lastRTCTime = "";  // ← dedicated clock change detection

// Button dimensions
const int BTN_W = 85;
const int BTN_H = 35;

// Fixed Y boundaries
const int HEADER_END   = 25;
const int INTERNAL_Y   = 32;
const int EXTERNAL_Y   = 77;
const int WEATHER_Y    = 122;
const int ROW1_Y       = 157;
const int ROW2_Y       = 197;
const int FOOTER_START = 285;
const int FOOTER_Y     = 290;

// ============================================
// HEADER
// ============================================
void drawHeader() {
    tft.fillRect(0, 0, TFT_WIDTH, HEADER_END, TFT_DARKGREEN);
    tft.setTextColor(TFT_WHITE, TFT_DARKGREEN);
    tft.setTextSize(2);
    tft.drawString("HydroHedy PRO", 10, 3);
    tft.setTextSize(1);
    tft.drawString(FIRMWARE_VERSION, 390, 8);
    tft.drawLine(0, HEADER_END, TFT_WIDTH, HEADER_END, TFT_NAVY);
}

// ============================================
// FOOTER — update ONLY what changed (no flicker)
// ============================================
void drawFooter() {
    bool wifiConnected = (WiFi.status() == WL_CONNECTED);
    bool blynkConn     = isBlynkConnected();
    bool sdReady       = isSDCardReady();
    String ipAddr      = wifiConnected ? WiFi.localIP().toString() : "";
    unsigned long uptime = millis() / 60000;
    String currentTime = getRTCTime();

    // ===== CLOCK - update every second, small area only =====
    if (currentTime != lastRTCTime) {
        // Only clear the clock area (not the whole footer!)
        tft.fillRect(425, FOOTER_Y - 1, 50, 13, TFT_DARKGREEN);
        tft.setTextColor(TFT_WHITE, TFT_DARKGREEN);
        tft.setTextSize(1);
        tft.drawString(currentTime, 430, FOOTER_Y);
        lastRTCTime = currentTime;
    }

    // ===== SD Card status =====
    if (sdReady != lastSdCardState) {
        tft.fillRect(5, FOOTER_Y - 1, 45, 13, TFT_DARKGREEN);
        tft.setTextColor(sdReady ? TFT_GREEN : TFT_RED, TFT_DARKGREEN);
        tft.drawString(sdReady ? "SD:OK" : "SD:NO", 5, FOOTER_Y);
        lastSdCardState = sdReady;
    }

    // ===== WiFi status =====
    if (wifiConnected != lastWifiState) {
        tft.fillRect(55, FOOTER_Y - 1, 50, 13, TFT_DARKGREEN);
        tft.setTextColor(wifiConnected ? TFT_GREEN : TFT_RED, TFT_DARKGREEN);
        tft.drawString(wifiConnected ? "WiFi:ON" : "WiFi:OFF", 55, FOOTER_Y);
        lastWifiState = wifiConnected;
    }

    // ===== Blynk status =====
    if (blynkConn != lastBlynkState) {
        tft.fillRect(120, FOOTER_Y - 1, 55, 13, TFT_DARKGREEN);
        tft.setTextColor(blynkConn ? TFT_GREEN : TFT_RED, TFT_DARKGREEN);
        tft.drawString(blynkConn ? "Blynk:ON" : "Blynk:OFF", 120, FOOTER_Y);
        lastBlynkState = blynkConn;
    }

    // ===== IP address (only if changed) =====
    if (ipAddr != lastIpAddr) {
        tft.fillRect(185, FOOTER_Y - 1, 100, 13, TFT_DARKGREEN);
        if (wifiConnected) {
            tft.setTextColor(TFT_WHITE, TFT_DARKGREEN);
            tft.drawString(ipAddr, 185, FOOTER_Y);
        }
        lastIpAddr = ipAddr;
    }

    // ===== Uptime (check if minute changed) =====
    if (uptime != lastUptime) {
        tft.fillRect(340, FOOTER_Y - 1, 70, 13, TFT_DARKGREEN);
        tft.setTextColor(TFT_WHITE, TFT_DARKGREEN);
        tft.drawString("Up:" + String(uptime) + "m", 350, FOOTER_Y);
        lastUptime = uptime;
    }
}

// ============================================
// INTERNAL SENSOR
// ============================================
void drawSensorData(float temp, float hum, float pressure) {
    int y    = INTERNAL_Y;
    int boxW = 150;
    int boxH = 40;

    if (abs(temp - lastTemp) > 0.1 || lastTemp == -999) {
        tft.fillRect(5, y, boxW, boxH, TFT_DARKGREY);
        tft.drawRect(5, y, boxW, boxH, TFT_WHITE);
        tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
        tft.setTextSize(1);
        tft.drawString("INT TEMP", 50, y + 3);
        tft.setTextColor(TFT_CYAN, TFT_DARKGREY);
        tft.setTextSize(2);
        if (isnan(temp)) {
            tft.drawString("---", 45, y + 18);
        } else {
            tft.drawFloat(temp, 1, 25, y + 18);
            tft.setTextSize(1);
            tft.drawString("C", 110, y + 28);
        }
        lastTemp = temp;
    }

    if (abs(hum - lastHum) > 0.1 || lastHum == -999) {
        tft.fillRect(160, y, boxW, boxH, TFT_DARKGREY);
        tft.drawRect(160, y, boxW, boxH, TFT_WHITE);
        tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
        tft.setTextSize(1);
        tft.drawString("INT HUM", 205, y + 3);
        tft.setTextColor(TFT_CYAN, TFT_DARKGREY);
        tft.setTextSize(2);
        if (isnan(hum)) {
            tft.drawString("---", 215, y + 18);
        } else {
            tft.drawFloat(hum, 0, 200, y + 18);
            tft.setTextSize(1);
            tft.drawString("%", 280, y + 28);
        }
        lastHum = hum;
    }

    if (abs(pressure - lastPress) > 0.5 || lastPress == -999) {
        tft.fillRect(315, y, boxW, boxH, TFT_DARKGREY);
        tft.drawRect(315, y, boxW, boxH, TFT_WHITE);
        tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
        tft.setTextSize(1);
        tft.drawString("INT PRESS", 360, y + 3);
        tft.setTextColor(TFT_CYAN, TFT_DARKGREY);
        tft.setTextSize(1);
        if (isnan(pressure)) {
            tft.drawString("---", 375, y + 22);
        } else {
            tft.drawFloat(pressure, 1, 330, y + 22);
            tft.drawString("hPa", 420, y + 22);
        }
        lastPress = pressure;
    }
}

// ============================================
// EXTERNAL SENSOR
// ============================================
void drawExternalSensorData(float temp, float hum, float pressure) {
    int y    = EXTERNAL_Y;
    int boxW = 150;
    int boxH = 40;

    if (abs(temp - lastExtTemp) > 0.1 || lastExtTemp == -999) {
        tft.fillRect(5, y, boxW, boxH, TFT_DARKGREY);
        tft.drawRect(5, y, boxW, boxH, TFT_WHITE);
        tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
        tft.setTextSize(1);
        tft.drawString("EXT TEMP", 50, y + 3);
        tft.setTextColor(TFT_YELLOW, TFT_DARKGREY);
        tft.setTextSize(2);
        if (isnan(temp)) {
            tft.drawString("---", 45, y + 18);
        } else {
            tft.drawFloat(temp, 1, 25, y + 18);
            tft.setTextSize(1);
            tft.drawString("C", 110, y + 28);
        }
        lastExtTemp = temp;
    }

    if (abs(hum - lastExtHum) > 0.1 || lastExtHum == -999) {
        tft.fillRect(160, y, boxW, boxH, TFT_DARKGREY);
        tft.drawRect(160, y, boxW, boxH, TFT_WHITE);
        tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
        tft.setTextSize(1);
        tft.drawString("EXT HUM", 205, y + 3);
        tft.setTextColor(TFT_YELLOW, TFT_DARKGREY);
        tft.setTextSize(2);
        if (isnan(hum)) {
            tft.drawString("---", 215, y + 18);
        } else {
            tft.drawFloat(hum, 0, 200, y + 18);
            tft.setTextSize(1);
            tft.drawString("%", 280, y + 28);
        }
        lastExtHum = hum;
    }

    if (abs(pressure - lastExtPress) > 0.5 || lastExtPress == -999) {
        tft.fillRect(315, y, boxW, boxH, TFT_DARKGREY);
        tft.drawRect(315, y, boxW, boxH, TFT_WHITE);
        tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
        tft.setTextSize(1);
        tft.drawString("EXT PRESS", 360, y + 3);
        tft.setTextColor(TFT_YELLOW, TFT_DARKGREY);
        tft.setTextSize(1);
        if (isnan(pressure)) {
            tft.drawString("---", 375, y + 22);
        } else {
            tft.drawFloat(pressure, 1, 330, y + 22);
            tft.drawString("hPa", 420, y + 22);
        }
        lastExtPress = pressure;
    }
}

// ============================================
// WEATHER FORECAST
// ============================================
void drawWeatherForecast() {
    int y    = WEATHER_Y;
    int boxH = 30;

    String weatherDesc = getWeatherDescription();
    String weatherIcon = getWeatherIcon();
    float  trend3h     = getPressureTrend3h();

    bool needsUpdate = (weatherDesc != lastWeatherDesc) ||
                       (weatherIcon != lastWeatherIcon) ||
                       (abs(trend3h - lastTrend3h) > 0.3);

    if (needsUpdate) {
        tft.fillRect(5, y, TFT_WIDTH - 10, boxH, TFT_DARKGREY);
        tft.drawRect(5, y, TFT_WIDTH - 10, boxH, TFT_WHITE);

        tft.setTextColor(TFT_YELLOW, TFT_DARKGREY);
        tft.setTextSize(2);
        tft.drawString(weatherIcon, 12, y + 3);

        tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
        tft.setTextSize(1);

        String shortWeather = weatherDesc;
        if      (shortWeather == "Storm approaching!") shortWeather = "STORM!";
        else if (shortWeather == "Bad weather soon")   shortWeather = "BAD WX";
        else if (shortWeather == "Worsening")          shortWeather = "WORSE";
        else if (shortWeather == "Improving")          shortWeather = "BETTER";
        else if (shortWeather == "Stable")             shortWeather = "STABLE";

        tft.drawString("Weather: " + shortWeather, 55, y + 5);

        String trendSymbol = (trend3h > 0) ? "+" : "";
        char trendBuf[30];
        snprintf(trendBuf, sizeof(trendBuf), "Trend 3h: %.1f hPa", trend3h);
        tft.drawString(String(trendBuf), 55, y + 19);

        lastWeatherDesc = weatherDesc;
        lastWeatherIcon = weatherIcon;
        lastTrend3h     = trend3h;
    }
}

// ============================================
// RELAY BUTTONS + AUTO FAN
// ============================================
void drawRelayAndAutoFan() {
    int row1Y    = ROW1_Y;
    int row2Y    = ROW2_Y;
    int autoFanX = 210;
    int autoFanW = 260;
    int autoFanH = 35;

    // FAN button
    if (fanState != lastFanState) {
        uint16_t fanColor = fanState ? TFT_GREEN : TFT_RED;
        tft.fillRect(5, row1Y, BTN_W, BTN_H, fanColor);
        tft.drawRect(5, row1Y, BTN_W, BTN_H, TFT_WHITE);
        tft.setTextColor(TFT_WHITE, fanColor);
        tft.setTextSize(2);
        tft.drawString("FAN", 28, row1Y + 8);
        lastFanState = fanState;
    }

    // EXHAUST button
    if (exhaustState != lastExhaustState) {
        uint16_t exhColor = exhaustState ? TFT_GREEN : TFT_RED;
        tft.fillRect(5 + BTN_W + 10, row1Y, BTN_W, BTN_H, exhColor);
        tft.drawRect(5 + BTN_W + 10, row1Y, BTN_W, BTN_H, TFT_WHITE);
        tft.setTextColor(TFT_WHITE, exhColor);
        tft.setTextSize(2);
        tft.drawString("EXH", 28 + BTN_W + 10 + 18, row1Y + 8);
        lastExhaustState = exhaustState;
    }

    // AUTO FAN panel
    if (autoFanEnabled != lastAutoFanState ||
        abs(fanTempThresholdOn  - lastSetpointOn)  > 0.1 ||
        abs(fanTempThresholdOff - lastSetpointOff) > 0.1) {

        tft.fillRect(autoFanX, row1Y, autoFanW, autoFanH, TFT_DARKGREY);
        tft.drawRect(autoFanX, row1Y, autoFanW, autoFanH, TFT_WHITE);

        tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
        tft.setTextSize(1);
        tft.drawString("AUTO FAN:", autoFanX + 5, row1Y + 5);

        tft.setTextColor(autoFanEnabled ? TFT_GREEN : TFT_RED, TFT_DARKGREY);
        tft.drawString(autoFanEnabled ? "ENABLED" : "DISABLED", autoFanX + 75, row1Y + 5);

        tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
        tft.drawString("ON:" + String(fanTempThresholdOn, 1) + "C",
                        autoFanX + 5, row1Y + 22);
        tft.drawString("OFF:" + String(fanTempThresholdOff, 1) + "C",
                        autoFanX + 110, row1Y + 22);

        lastAutoFanState = autoFanEnabled;
        lastSetpointOn   = fanTempThresholdOn;
        lastSetpointOff  = fanTempThresholdOff;
    }

    // TANK button
    if ((int)tankActive != lastTankState) {
        uint16_t tankColor = tankActive ? TFT_GREEN : TFT_RED;
        tft.fillRect(5, row2Y, BTN_W, BTN_H, tankColor);
        tft.drawRect(5, row2Y, BTN_W, BTN_H, TFT_WHITE);
        tft.setTextColor(TFT_WHITE, tankColor);
        tft.setTextSize(2);
        tft.drawString("TANK", 20, row2Y + 8);
        lastTankState = (int)tankActive;
    }

    // FOG button
    if ((int)fogActive != lastFogState) {
        uint16_t fogColor = fogActive ? TFT_GREEN : TFT_RED;
        tft.fillRect(5 + BTN_W + 10, row2Y, BTN_W, BTN_H, fogColor);
        tft.drawRect(5 + BTN_W + 10, row2Y, BTN_W, BTN_H, TFT_WHITE);
        tft.setTextColor(TFT_WHITE, fogColor);
        tft.setTextSize(2);
        tft.drawString("FOG", 28 + BTN_W + 10 + 20, row2Y + 8);
        lastFogState = (int)fogActive;
    }
}

// ============================================
// INIT TFT
// ============================================
void initTFT() {
    Serial.println("Initializing TFT display...");

    tft.init();
    tft.setRotation(1);
    tft.fillScreen(TFT_BLACK);
    delay(100);

    #ifdef TFT_BL
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);
    #endif

    drawHeader();
    drawFooter();

    Serial.println("TFT initialized");
    Serial.printf("Resolution: %dx%d\n", tft.width(), tft.height());
}

// ============================================
// UPDATE TFT — called from loop()
// ============================================
void updateTFTDisplay() {
    if (millis() - lastTFTUpdate < TFT_UPDATE_INTERVAL) return;
    lastTFTUpdate = millis();

    drawSensorData(getTemperature(), getHumidity(), getPressure());
    drawExternalSensorData(getExternalTemperature(), getExternalHumidity(), getExternalPressure());
    drawWeatherForecast();
    drawRelayAndAutoFan();
    drawFooter();
}

// ============================================
// TOUCH HANDLER
// ============================================
void handleTouch() {
    uint16_t rawX, rawY;

    if (tft.getTouch(&rawX, &rawY, 200)) {
        static unsigned long lastTouchTime = 0;
        if (millis() - lastTouchTime < 300) return;
        lastTouchTime = millis();

        int x = map(rawX, 34, 459, 0, 480);
        int y = map(rawY, 26, 274, 320, 0);
        x = constrain(x, 0, 479);
        y = constrain(y, 0, 319);

        Serial.printf("Touch: X=%d, Y=%d\n", x, y);

        // Fan button (5-90, 157-192)
        if (x >= 5 && x <= 90 && y >= 157 && y <= 192) {
            Serial.println("Touch: Fan toggled");
            if (autoFanEnabled) setAutoFanEnabled(false);
            setFanManual(fanState == 0);
            updateTFTDisplay();
        }
        // Exhaust button (100-185, 157-192)
        else if (x >= 100 && x <= 185 && y >= 157 && y <= 192) {
            Serial.println("Touch: Exhaust toggled");
            setExhaust(exhaustState == 0);
            updateTFTDisplay();
        }
        // Tank button (5-90, 197-232)
        else if (x >= 5 && x <= 90 && y >= 197 && y <= 232) {
            Serial.println("Touch: Tank toggled");
            if (tankActive) stopTank(); else startTank();
            updateTFTDisplay();
        }
        // Fog button (100-185, 197-232)
        else if (x >= 100 && x <= 185 && y >= 197 && y <= 232) {
            Serial.println("Touch: Fog toggled");
            if (fogActive) stopFog(); else startFog();
            updateTFTDisplay();
        }
        // Auto Fan area (210-470, 157-192)
        else if (x >= 210 && x <= 470 && y >= 157 && y <= 192) {
            Serial.println("Touch: Auto Fan toggled");
            setAutoFanEnabled(!autoFanEnabled);
            updateTFTDisplay();
        }
        // Blynk toggle — bottom right corner (400-470, 290-319)
        else if (x >= 400 && x <= 470 && y >= 290 && y <= 319) {
            Serial.println("Touch: Blynk toggled");
            if (isBlynkConnected()) blynkDisconnect();
            else blynkConnect();
            updateTFTDisplay();
        }
    }
}