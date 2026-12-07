#include "wifi_handler.h"
#include "../include/config.h"

void connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.setHostname(hostname); 
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.println("WiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    Serial.print("Hostname: ");
    Serial.println(hostname);
  } else {
    Serial.println();
    Serial.println("WiFi connection failed!");
  }
}

bool isWiFiConnected() {
  return WiFi.status() == WL_CONNECTED;
}