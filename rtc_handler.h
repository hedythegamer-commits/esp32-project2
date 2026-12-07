#ifndef RTC_HANDLER_H
#define RTC_HANDLER_H

#include <Arduino.h>

bool   initRTC();
void   setRTCToCompileTime();
String getRTCTime();
String getRTCDate();
String getRTCDateTime();
bool   isRTCReady();
void   printRTCInfo();

extern bool rtcReady;

#endif