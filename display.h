#pragma once
#include <stdint.h>

// Call once at boot
void displayInit();

// High-level helpers for your statuses
void displayBoot(const char* l1, const char* l2 = nullptr);
void displayWiFiAttempt(const char* ssid);
void displayWiFiOK(const char* ip);
void displayMQTTSent(unsigned int countA, unsigned int countB);
void displayMQTTFail(int stateCode, const char* note);
void displayCounts(unsigned int countA, unsigned int countB);
void displayLocationSent(float lat, float lon);
void displayLoRaState(const char* state);
void displaySleep();
