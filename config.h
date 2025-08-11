#ifndef CONFIG_H
#define CONFIG_H

extern const bool serialConnected;
extern const int detectorID;
extern const int interruptPin_A;
extern const int interruptPin_B;
extern const int wakeupPin;
extern const int beams_distance;

extern const char* wifi_ssids[];
extern const char* wifi_passwords[];
extern const int wifi_networks_count;

extern const char* mqtt_server;
extern const char* mqtt_user;
extern const char* mqtt_pass;

extern const unsigned int uplink_interval;

extern const char* influxdb_bucket;
extern const char* sensor_name;
extern float sensor_latitude;
extern float sensor_longitude;

extern uint8_t devEui[];
extern uint8_t appEui[];
extern uint8_t appKey[];

#endif