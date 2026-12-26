#include <Arduino.h>
#include "config.h"

// Use case dependent constants
const bool serialConnected = true;
const int detectorID = 3;
const int interruptPin_A = 32;
const int interruptPin_B = 33;
const int wakeupPin = 2;
const int beams_distance = 150;  // Variable in millimeters

// Replace with your network credentials
const char* wifi_ssids[] = { "" };
const char* wifi_passwords[] = { "" };
const int wifi_networks_count = sizeof(wifi_ssids) / sizeof(wifi_ssids[0]);

// Cloud server's public IP or domain
const char* mqtt_server = "0.0.0.0";

// MQTT credentials (as configured in Mosquitto)
const char* mqtt_user = "";
const char* mqtt_pass = "";

// Upload interval
//const unsigned int uplink_interval = 90 * 1000;  // Time in milliseconds

// Node Sensor Information
const char* influxdb_bucket = "DefaultDB";
const char* sensor_name = "HeltecNode01";
float sensor_latitude = 38.123456;   // Sensor Latitude (with 6 decimal places)
float sensor_longitude = -9.123456;  // Sensor Longitude (with 6 decimal places)

// LoRaWAN OTAA parameters
uint8_t devEui[] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
uint8_t appEui[] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
uint8_t appKey[] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
