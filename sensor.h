#ifndef SENSOR_H
#define SENSOR_H

extern uint64_t sensor_uuid;
extern volatile unsigned int count_A;
extern volatile unsigned int count_B;
extern float speed_A;
extern float speed_B;
extern float avg_speed_A;
extern float avg_speed_B;
extern volatile bool update_A;
extern volatile bool update_B;
extern int pinModeSetting;
extern bool uploadTriggered;
extern bool countsUploaded;

void detector_Config(int sensorID);
void getDevEUI();
void updateDirection_A();
void updateDirection_B();
void handleCHANGE_A();
void handleCHANGE_B();
void updateBeamCycle();

#endif