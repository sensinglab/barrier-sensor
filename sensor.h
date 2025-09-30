#ifndef SENSOR_H
#define SENSOR_H

extern uint64_t sensor_uuid;
extern volatile unsigned int count_A;
extern volatile unsigned int count_B;
extern volatile bool finalizePending;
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