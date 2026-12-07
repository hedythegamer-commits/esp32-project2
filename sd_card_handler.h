#ifndef SD_CARD_HANDLER_H
#define SD_CARD_HANDLER_H

#include <FS.h>
#include <SD.h>
#include <SPI.h>

// Function declarations
void initSDCard();
void logSensorData();
void createCSVHeader();
void listSDCardFiles();
void deleteOldLogs(int daysToKeep);
String getFormattedTimestamp();
bool isSDCardReady();        // Make sure this is declared
void writeToFile(const char* path, const char* data);
String readFile(const char* path);
void appendToFile(const char* path, const char* data);

// SD Card status
extern bool sdCardMounted;

#endif