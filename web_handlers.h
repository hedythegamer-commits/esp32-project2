#ifndef WEB_HANDLERS_H
#define WEB_HANDLERS_H

#include <WebServer.h> 

// Declare the server as extern (defined in web_handlers.cpp)
extern WebServer server;
extern bool otaLoggedIn;
extern bool otaInProgress;
extern unsigned long otaLoginTime;


// Main control handlers
void setupWebServer();
void handleRoot();
void handleData();
void handleFan();
void handleExhaust();
void handleTank();
void handleFog();
void handleAutoFan();
void handleSetpoints();
void handleGetSetpoints();
void handleBlynkToggle();
void handleNotFound();

// OTA handlers
void handleOTARoot();
void handleOTALogin();
void handleOTADashboard();
void handleOTASystemInfo();
void handleOTAUpdate();
void handleOTALogout();

// External declarations from relay_control.h
#include "relay_control.h"

#endif