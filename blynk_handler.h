#ifndef BLYNK_HANDLER_H
#define BLYNK_HANDLER_H

// Blynk virtual pins
#define BLYNK_VIRTUAL_TEMP V4
#define BLYNK_VIRTUAL_HUMIDITY V3
#define BLYNK_VIRTUAL_PRESSURE V6

// External sensor virtual pins
#define BLYNK_VIRTUAL_EXT_TEMP V7
#define BLYNK_VIRTUAL_EXT_HUMIDITY V8
#define BLYNK_VIRTUAL_EXT_PRESSURE V39

#define BLYNK_VIRTUAL_FAN V12
#define BLYNK_VIRTUAL_EXHAUST V11
#define BLYNK_VIRTUAL_TANK V15
#define BLYNK_VIRTUAL_FOG V9

// Function declarations
void initBlynk();
void runBlynk();
void sendSensorData();
void syncBlynkDevices();
void blynkConnect();
void blynkDisconnect();
bool isBlynkConnected();

// Variables
extern bool blynkConnected;
extern bool blynkManuallyDisabled;
class BlynkTimer;
extern BlynkTimer blynkTimer;

#endif