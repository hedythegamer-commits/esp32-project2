#include "relay_control.h"
#include "sensor_handlers.h"  
#include "../include/config.h"
#include <EEPROM.h>

// Relay state variables (defined here)
int fanState = 0;
int fogState = 0;
int tankState = 0;
int exhaustState = 0;
bool tankActive = false;
bool fogActive = false;

// Auto fan control variables
bool autoFanEnabled = true;
float fanTempThresholdOn = 28.0;
float fanTempThresholdOff = 26.0;
unsigned long lastFanCheck = 0;

// Forward declaration
void updateValveSystem();

// ========== EEPROM Functions ==========
void saveSetpointsToEEPROM() {
  Serial.println("Saving setpoints to EEPROM...");
  
  EEPROM.begin(EEPROM_SIZE);
  
  // Write magic number to indicate EEPROM is initialized
  EEPROM.write(EEPROM_ADDR_MAGIC, EEPROM_MAGIC_NUMBER);
  
  // Write ON temperature value as bytes
  byte* p = (byte*)(void*)&fanTempThresholdOn;
  for (unsigned int i = 0; i < sizeof(fanTempThresholdOn); i++) {
    EEPROM.write(EEPROM_ADDR_ON_TEMP + i, *p++);
  }
  
  // Write OFF temperature value as bytes
  p = (byte*)(void*)&fanTempThresholdOff;
  for (unsigned int i = 0; i < sizeof(fanTempThresholdOff); i++) {
    EEPROM.write(EEPROM_ADDR_OFF_TEMP + i, *p++);
  }
  
  EEPROM.commit();
  EEPROM.end();
  
  Serial.println("Setpoints saved to EEPROM");
}

void loadSetpointsFromEEPROM() {
  Serial.println("Loading setpoints from EEPROM...");
  
  EEPROM.begin(EEPROM_SIZE);
  
  // Check if EEPROM has been initialized
  byte magic = EEPROM.read(EEPROM_ADDR_MAGIC);
  
  if (magic != EEPROM_MAGIC_NUMBER) {
    Serial.println("No saved setpoints found. Using defaults.");
    EEPROM.end();
    return;
  }
  
  // Load ON temperature
  byte* p = (byte*)(void*)&fanTempThresholdOn;
  for (unsigned int i = 0; i < sizeof(fanTempThresholdOn); i++) {
    *p++ = EEPROM.read(EEPROM_ADDR_ON_TEMP + i);
  }
  
  // Load OFF temperature
  p = (byte*)(void*)&fanTempThresholdOff;
  for (unsigned int i = 0; i < sizeof(fanTempThresholdOff); i++) {
    *p++ = EEPROM.read(EEPROM_ADDR_OFF_TEMP + i);
  }
  
  EEPROM.end();
  
  Serial.print("Loaded setpoints: ON at ");
  Serial.print(fanTempThresholdOn);
  Serial.print("°C, OFF at ");
  Serial.print(fanTempThresholdOff);
  Serial.println("°C");
  
  // Validate loaded values (prevent garbage data)
  if (fanTempThresholdOn <= fanTempThresholdOff || 
      fanTempThresholdOn < 0 || fanTempThresholdOn > 50 ||
      fanTempThresholdOff < 0 || fanTempThresholdOff > 50) {
    Serial.println("Loaded setpoints invalid! Using defaults.");
    fanTempThresholdOn = 28.0;
    fanTempThresholdOff = 26.0;
  }
}

// ========== Relay Functions ==========
void setPump(bool on) {
  digitalWrite(RELAY_WATER_PUMP, on ? LOW : HIGH);
  Serial.print("Water Pump: ");
  Serial.println(on ? "ON" : "OFF");
}

void setValveTank(bool on) {
  digitalWrite(RELAY_VALVE_TANK, on ? LOW : HIGH);
  Serial.print("Tank Valve: ");
  Serial.println(on ? "ON" : "OFF");
}

void setValveFog(bool on) {
  digitalWrite(RELAY_VALVE_FOG, on ? LOW : HIGH);
  Serial.print("Fog Valve: ");
  Serial.println(on ? "ON" : "OFF");
}

void setFan(bool on) {
  digitalWrite(RELAY_FAN, on ? LOW : HIGH);
  Serial.print("Fan: ");
  Serial.println(on ? "ON" : "OFF");
}

void setExhaust(bool on) {
  digitalWrite(RELAY_EXHAUST, on ? LOW : HIGH);
  Serial.print("Exhaust Fan: ");
  Serial.println(on ? "ON" : "OFF");
}

void changeRelay(int &state, int newState, int pin, const String& name) {
  if (state != newState) {
    state = newState;
    digitalWrite(pin, state ? LOW : HIGH);
    Serial.print(name);
    Serial.print(": ");
    Serial.println(state ? "ON" : "OFF");
  }
}

// ========== Tank Fill Mode ==========
void startTank() {
  Serial.println(">>> startTank() called");
  changeRelay(tankState, 1, RELAY_VALVE_TANK, "TANK FILL");
  tankActive = true;
  updateValveSystem();
}

void stopTank() {
  Serial.println(">>> stopTank() called");
  changeRelay(tankState, 0, RELAY_VALVE_TANK, "TANK FILL");
  tankActive = false;
  updateValveSystem();
}

// ========== Fog Mode ==========
void startFog() {
  Serial.println(">>> startFog() called");
  changeRelay(fogState, 1, RELAY_VALVE_FOG, "FOG SYSTEM");
  fogActive = true;
  updateValveSystem();
}

void stopFog() {
  Serial.println(">>> stopFog() called");
  changeRelay(fogState, 0, RELAY_VALVE_FOG, "FOG SYSTEM");
  fogActive = false;
  updateValveSystem();
}

// ========== Central Valve System Update ==========
void updateValveSystem() {
  Serial.print("updateValveSystem: tankActive="); Serial.print(tankActive);
  Serial.print(", fogActive="); Serial.println(fogActive);
  setValveTank(tankActive);
  setValveFog(fogActive);
  setPump(tankActive || fogActive);
}

// ========== Initialize Relays ==========
void initRelays() {
  pinMode(RELAY_FAN, OUTPUT);
  pinMode(RELAY_EXHAUST, OUTPUT);
  pinMode(RELAY_VALVE_TANK, OUTPUT);
  pinMode(RELAY_VALVE_FOG, OUTPUT);
  pinMode(RELAY_WATER_PUMP, OUTPUT);
  
  digitalWrite(RELAY_FAN, HIGH);
  digitalWrite(RELAY_EXHAUST, HIGH);
  digitalWrite(RELAY_VALVE_TANK, HIGH);
  digitalWrite(RELAY_VALVE_FOG, HIGH);
  digitalWrite(RELAY_WATER_PUMP, HIGH);
  
  Serial.println("Relays initialized");
}

// ========== Auto Fan Functions ==========
void initAutoFan() {
  Serial.println("Auto Fan Control initialized");
  Serial.print(" - Fan ON at: ");
  Serial.print(fanTempThresholdOn);
  Serial.println("°C");
  Serial.print(" - Fan OFF at: ");
  Serial.print(fanTempThresholdOff);
  Serial.println("°C");
  Serial.print(" - Auto Fan: ");
  Serial.println(autoFanEnabled ? "ENABLED" : "DISABLED");
}

void updateAutoFan(float currentTemp) {
  // Only check every 5 seconds to avoid constant toggling
  if (millis() - lastFanCheck < 5000) {
    return;
  }
  lastFanCheck = millis();
  
  // If auto fan is disabled, do NOT automatically control the fan
  if (!autoFanEnabled) {
    // Just print status without changing fan
    static unsigned long lastDebug = 0;
    if (millis() - lastDebug > 30000) {
      Serial.println("Auto Fan: DISABLED (manual mode)");
      lastDebug = millis();
    }
    return; // Exit - don't change fan state
  }
  
  // Check if temperature is valid
  if (isnan(currentTemp)) {
    return;
  }
  
  Serial.print("Auto Fan Check - Temp: ");
  Serial.print(currentTemp);
  Serial.print("°C, Fan State: ");
  Serial.print(fanState ? "ON" : "OFF");
  Serial.print(", Auto Enabled: ");
  Serial.println(autoFanEnabled ? "YES" : "NO");
  
  // Logic: Turn ON when temperature reaches thresholdOn
  if (currentTemp >= fanTempThresholdOn && fanState == 0) {
    Serial.print("Auto Fan: Temperature reached ");
    Serial.print(fanTempThresholdOn);
    Serial.println("°C - Turning Fan ON");
    fanState = 1;
    setFan(true);
  }
  // Logic: Turn OFF when temperature drops below thresholdOff
  else if (currentTemp <= fanTempThresholdOff && fanState == 1) {
    Serial.print("Auto Fan: Temperature dropped to ");
    Serial.print(fanTempThresholdOff);
    Serial.println("°C - Turning Fan OFF");
    fanState = 0;
    setFan(false);
  }
}

void setFanManual(bool on) {
  // This bypasses auto control
  fanState = on ? 1 : 0;
  setFan(on);
  Serial.print("Manual Fan control: ");
  Serial.println(on ? "ON" : "OFF");
}

void setAutoFanEnabled(bool enabled) {
  autoFanEnabled = enabled;
  Serial.print("Auto Fan Control: ");
  Serial.println(autoFanEnabled ? "ENABLED" : "DISABLED");
}

bool isAutoFanEnabled() {
  return autoFanEnabled;
}

// ========== Setpoint Functions (with EEPROM save) ==========
void setTemperatureThresholds(float onTemp, float offTemp) {
  // Validate thresholds (prevent invalid values)
  if (onTemp <= offTemp) {
    Serial.println("ERROR: ON temperature must be greater than OFF temperature");
    return;
  }
  if (onTemp < 0 || onTemp > 50 || offTemp < 0 || offTemp > 50) {
    Serial.println("ERROR: Temperature thresholds must be between 0 and 50°C");
    return;
  }
  
  fanTempThresholdOn = onTemp;
  fanTempThresholdOff = offTemp;
  
  Serial.print("Temperature thresholds updated: ON at ");
  Serial.print(fanTempThresholdOn);
  Serial.print("°C, OFF at ");
  Serial.print(fanTempThresholdOff);
  Serial.println("°C");
  
  // Save to EEPROM so it persists after reboot
  saveSetpointsToEEPROM();
  
  // Force immediate fan state check based on current temperature
  float currentTemp = getTemperature();
  if (!isnan(currentTemp)) {
    if (currentTemp >= fanTempThresholdOn && fanState == 0) {
      Serial.println("Auto Fan: Immediate check - Turning Fan ON");
      fanState = 1;
      setFan(true);
    } else if (currentTemp <= fanTempThresholdOff && fanState == 1) {
      Serial.println("Auto Fan: Immediate check - Turning Fan OFF");
      fanState = 0;
      setFan(false);
    }
  }
}

float getTemperatureThresholdOn() {
  return fanTempThresholdOn;
}

float getTemperatureThresholdOff() {
  return fanTempThresholdOff;
}