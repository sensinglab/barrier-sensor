#ifndef WIFI_MQTT_H
#define WIFI_MQTT_H

#include <WiFi.h>
#include <PubSubClient.h>

extern PubSubClient client;
extern const int mqtt_port;
extern IPAddress ip_address;
extern unsigned long lastMsg;

void setup_wifi();
void reconnect();
void publishCountsWiFi();
void publishLocationWiFi();
void printMqttError(int state);

#endif