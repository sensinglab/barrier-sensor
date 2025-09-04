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
const char* wifi_ssids[] = { "Management_Network", "ThomsonE4C3FA" };
const char* wifi_passwords[] = { "kalikali", "EMMA9667DIPI" };
const int wifi_networks_count = sizeof(wifi_ssids) / sizeof(wifi_ssids[0]);  // DON'T CHANGE IT

// Cloud server's public IP or domain
const char* mqtt_server = "95.111.244.162";

// MQTT credentials (as configured in Mosquitto)
const char* mqtt_user = "tfava1";
const char* mqtt_pass = "tiagovieira00";

// Upload interval
//const unsigned int uplink_interval = 90 * 1000;  // Time in milliseconds

// Node Sensor Information
const char* influxdb_bucket = "DefaultDB";
const char* sensor_name = "HeltecNode01";
float sensor_latitude = 38.749164;   // Sensor Latitude (with 6 decimal places)
float sensor_longitude = -9.153542;  // Sensor Longitude (with 6 decimal places)

// LoRaWAN OTAA parameters
uint8_t devEui[] = { 0x00, 0x00, 0xA0, 0xC9, 0xB3, 0x60, 0x62, 0xEC };
uint8_t appEui[] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
uint8_t appKey[] = { 0x5F, 0xBD, 0x69, 0x84, 0x5F, 0x38, 0x10, 0x88, 0x54, 0x93, 0xBF, 0x3F, 0x7E, 0xB4, 0x53, 0x06 };