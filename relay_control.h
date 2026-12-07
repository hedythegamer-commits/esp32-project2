#ifndef RELAY_CONTROL_H
#define RELAY_CONTROL_H

#include <Arduino.h>

// Relay state variables (declared as extern)
extern int fanState;
extern int fogState;
extern int tankState;
extern int exhaustState;
extern bool tankActive;
extern bool fogActive;

// Auto fan control variables
extern bool autoFanEnabled;
extern float fanTempThresholdOn;
extern float fanTempThresholdOff;
extern unsigned long lastFanCheck;

// Relay functions (declarations)
void initRelays();
void setPump(bool on);
void setValveTank(bool on);
void setValveFog(bool on);
void setFan(bool on);
void setExhaust(bool on);
void changeRelay(int &state, int newState, int pin, const String& name);
void startTank();
void stopTank();
void startFog();
void stopFog();
void updateValveSystem();

// Auto fan functions
void initAutoFan();
void updateAutoFan(float currentTemp);
void setAutoFanEnabled(bool enabled);
void setFanManual(bool on);
bool isAutoFanEnabled();

// Setpoint functions
void setTemperatureThresholds(float onTemp, float offTemp);
float getTemperatureThresholdOn();
float getTemperatureThresholdOff();

// EEPROM functions for saving setpoints
void saveSetpointsToEEPROM();
void loadSetpointsFromEEPROM();

// Getter functions for Blynk
inline int getFanState() { return fanState; }
inline int getExhaustState() { return exhaustState; }
inline bool isTankActive() { return tankActive; }
inline bool isFogActive() { return fogActive; }

#endif