#ifndef SENSOR_H
#define SENSOR_H

extern uint64_t sensor_uuid;
extern unsigned int count_A;
extern unsigned int count_B;
extern int pinModeSetting;
extern bool uploadTriggered;
extern bool countsUploaded;

void detector_Config(int sensorID);
void getDevEUI();
void updateBeamCycle();
void sensorPoll();
void handleCHANGE_A();
void handleCHANGE_B();

#endif