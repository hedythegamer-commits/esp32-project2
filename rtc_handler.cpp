#include "rtc_handler.h"
#include "../include/config.h"
#include <Wire.h>

// DS3231 I2C address — shares bus 0 with internal BME280
#define DS3231_ADDR        0x68
#define DS3231_REG_SEC     0x00
#define DS3231_REG_MIN     0x01
#define DS3231_REG_HOUR    0x02
#define DS3231_REG_DOW     0x03
#define DS3231_REG_DATE    0x04
#define DS3231_REG_MONTH   0x05
#define DS3231_REG_YEAR    0x06
#define DS3231_REG_CONTROL 0x0E
#define DS3231_REG_STATUS  0x0F

bool rtcReady = false;

static uint8_t bcdToDec(uint8_t val) {
    return (val >> 4) * 10 + (val & 0x0F);
}

static uint8_t decToBcd(uint8_t val) {
    return ((val / 10) << 4) + (val % 10);
}

// ============================================
// INIT RTC
// ============================================
bool initRTC() {
    Serial.println("Initializing DS3231 RTC...");

    // Wire is already running from main.cpp — do NOT call Wire.begin() here
    // DS3231 at 0x68 shares I2C bus 0 with internal BME280 at 0x76

    // Check DS3231 is present
    Wire.beginTransmission(DS3231_ADDR);
    uint8_t error = Wire.endTransmission();

    if (error != 0) {
        Serial.printf("ERROR: DS3231 not found! Wire error: %d\n", error);
        Serial.println("Check: SDA=GPIO21, SCL=GPIO22, address=0x68");
        Serial.println("Check: coin cell battery is installed in DS3231 module");
        rtcReady = false;
        return false;
    }
    Serial.println("DS3231 found on I2C bus 0");

    // ===== Read and clear status register =====
    Wire.beginTransmission(DS3231_ADDR);
    Wire.write(DS3231_REG_STATUS);
    Wire.endTransmission();

    Wire.requestFrom((uint8_t)DS3231_ADDR, (uint8_t)1);
    if (Wire.available()) {
        uint8_t status = Wire.read();
        Serial.printf("DS3231 status: 0x%02X\n", status);

        if (status & 0x80) {
            // OSF bit set — RTC lost power, time needs setting
            Serial.println("WARNING: Oscillator Stop Flag set — RTC lost power");
            Wire.beginTransmission(DS3231_ADDR);
            Wire.write(DS3231_REG_STATUS);
            Wire.write(status & 0x7F); // Clear OSF bit
            Wire.endTransmission();
            Serial.println("OSF cleared");
        }
    }

    // ===== Read current time =====
    Wire.beginTransmission(DS3231_ADDR);
    Wire.write(DS3231_REG_SEC);
    Wire.endTransmission();

    Wire.requestFrom((uint8_t)DS3231_ADDR, (uint8_t)7);
    if (Wire.available() < 7) {
        Serial.println("ERROR: DS3231 read failed — not enough bytes");
        rtcReady = false;
        return false;
    }

    uint8_t second = bcdToDec(Wire.read() & 0x7F);
    uint8_t minute = bcdToDec(Wire.read() & 0x7F);
    uint8_t hour   = bcdToDec(Wire.read() & 0x3F);
    Wire.read(); // skip day-of-week
    uint8_t date   = bcdToDec(Wire.read());
    uint8_t month  = bcdToDec(Wire.read() & 0x1F);
    uint8_t year   = bcdToDec(Wire.read());

    Serial.printf("RTC raw read: 20%02d-%02d-%02d %02d:%02d:%02d\n",
                  year, month, date, hour, minute, second);

    // ===== Set time only if completely uninitialized =====
    // year==0 AND month==0 AND date==0 means factory default / dead battery
    if (year == 0 && month == 0 && date == 0) {
        Serial.println("RTC uninitialized — setting to compile time...");
        setRTCToCompileTime();
    } else {
        Serial.println("RTC has valid time — keeping existing time");
    }

    rtcReady = true;
    Serial.println("DS3231 initialized successfully!");
    printRTCInfo();
    return true;
}

// ============================================
// SET RTC TO COMPILE TIME
// ============================================
void setRTCToCompileTime() {
    // __DATE__ format: "May 23 2026"
    // __TIME__ format: "14:30:00"
    const char* compileDate = __DATE__;
    const char* compileTime = __TIME__;

    uint8_t monthNum = 1;
    if      (strncmp(compileDate, "Jan", 3) == 0) monthNum = 1;
    else if (strncmp(compileDate, "Feb", 3) == 0) monthNum = 2;
    else if (strncmp(compileDate, "Mar", 3) == 0) monthNum = 3;
    else if (strncmp(compileDate, "Apr", 3) == 0) monthNum = 4;
    else if (strncmp(compileDate, "May", 3) == 0) monthNum = 5;
    else if (strncmp(compileDate, "Jun", 3) == 0) monthNum = 6;
    else if (strncmp(compileDate, "Jul", 3) == 0) monthNum = 7;
    else if (strncmp(compileDate, "Aug", 3) == 0) monthNum = 8;
    else if (strncmp(compileDate, "Sep", 3) == 0) monthNum = 9;
    else if (strncmp(compileDate, "Oct", 3) == 0) monthNum = 10;
    else if (strncmp(compileDate, "Nov", 3) == 0) monthNum = 11;
    else if (strncmp(compileDate, "Dec", 3) == 0) monthNum = 12;

    // Handle single-digit days e.g. " 5" vs "23"
    uint8_t dayNum    = (compileDate[4] == ' ') ? atoi(compileDate + 5)
                                                 : atoi(compileDate + 4);
    uint8_t yearNum   = atoi(compileDate + 7) % 100;
    uint8_t hourNum   = atoi(compileTime);
    uint8_t minuteNum = atoi(compileTime + 3);
    uint8_t secondNum = atoi(compileTime + 6);

    Serial.printf("Setting RTC to: 20%02d-%02d-%02d %02d:%02d:%02d\n",
                  yearNum, monthNum, dayNum, hourNum, minuteNum, secondNum);

    Wire.beginTransmission(DS3231_ADDR);
    Wire.write(DS3231_REG_SEC);
    Wire.write(decToBcd(secondNum));
    Wire.write(decToBcd(minuteNum));
    Wire.write(decToBcd(hourNum));
    Wire.write(decToBcd(1));          // day of week (1=Monday)
    Wire.write(decToBcd(dayNum));
    Wire.write(decToBcd(monthNum));
    Wire.write(decToBcd(yearNum));
    uint8_t err = Wire.endTransmission();

    if (err == 0) {
        Serial.println("RTC time set successfully!");
    } else {
        Serial.printf("ERROR setting RTC time! Wire error: %d\n", err);
    }
}

// ============================================
// GETTER FUNCTIONS
// ============================================

String getRTCTime() {
    if (!rtcReady) return "--:--:--";

    Wire.beginTransmission(DS3231_ADDR);
    Wire.write(DS3231_REG_SEC);
    if (Wire.endTransmission() != 0) return "--:--:--";

    Wire.requestFrom((uint8_t)DS3231_ADDR, (uint8_t)3);
    if (Wire.available() < 3) return "--:--:--";

    uint8_t second = bcdToDec(Wire.read() & 0x7F);
    uint8_t minute = bcdToDec(Wire.read() & 0x7F);
    uint8_t hour   = bcdToDec(Wire.read() & 0x3F);

    char buffer[10];
    snprintf(buffer, sizeof(buffer), "%02d:%02d:%02d", hour, minute, second);
    return String(buffer);
}

String getRTCDate() {
    if (!rtcReady) return "----/--/--";

    Wire.beginTransmission(DS3231_ADDR);
    Wire.write(DS3231_REG_DATE);
    if (Wire.endTransmission() != 0) return "----/--/--";

    Wire.requestFrom((uint8_t)DS3231_ADDR, (uint8_t)3);
    if (Wire.available() < 3) return "----/--/--";

    uint8_t date  = bcdToDec(Wire.read());
    uint8_t month = bcdToDec(Wire.read() & 0x1F);
    uint8_t year  = bcdToDec(Wire.read());

    char buffer[12];
    snprintf(buffer, sizeof(buffer), "20%02d/%02d/%02d", year, month, date);
    return String(buffer);
}

String getRTCDateTime() {
    if (!rtcReady) {
        unsigned long uptime  = millis() / 1000;
        unsigned long hours   = uptime / 3600;
        unsigned long minutes = (uptime % 3600) / 60;
        unsigned long seconds = uptime % 60;
        char ts[30];
        snprintf(ts, sizeof(ts), "UP_%02lu:%02lu:%02lu", hours, minutes, seconds);
        return String(ts);
    }

    Wire.beginTransmission(DS3231_ADDR);
    Wire.write(DS3231_REG_SEC);
    if (Wire.endTransmission() != 0) return "--:--:--";

    Wire.requestFrom((uint8_t)DS3231_ADDR, (uint8_t)7);
    if (Wire.available() < 7) return "--:--:--";

    uint8_t second = bcdToDec(Wire.read() & 0x7F);
    uint8_t minute = bcdToDec(Wire.read() & 0x7F);
    uint8_t hour   = bcdToDec(Wire.read() & 0x3F);
    Wire.read(); // skip DOW
    uint8_t date   = bcdToDec(Wire.read());
    uint8_t month  = bcdToDec(Wire.read() & 0x1F);
    uint8_t year   = bcdToDec(Wire.read());

    char buffer[25];
    snprintf(buffer, sizeof(buffer), "20%02d-%02d-%02d %02d:%02d:%02d",
             year, month, date, hour, minute, second);
    return String(buffer);
}

bool isRTCReady() {
    return rtcReady;
}

void printRTCInfo() {
    Serial.println("=== DS3231 RTC ===");
    Serial.print("Date: "); Serial.println(getRTCDate());
    Serial.print("Time: "); Serial.println(getRTCTime());
    Serial.println("==================");
}