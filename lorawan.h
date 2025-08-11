#ifndef LORAWAN_H
#define LORAWAN_H

extern uint8_t appPort;

bool isLoRaWANJoined();
void prepareDataFrameLoRaWAN(uint8_t port);
void prepareLocationFrameLoRaWAN(uint8_t port);
void lorawanLoop();

#endif