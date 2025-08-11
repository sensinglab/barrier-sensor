#include <Arduino.h>
#include "config.h"

uint64_t sensor_uuid;

volatile unsigned int count_A = 0;  // Beam break count A
volatile unsigned int count_B = 0;  // Beam break count B
volatile unsigned long beamStartTime = 0;
volatile unsigned long beamStopTime = 0;
float speed_A;          // [m/s]
float speed_B;          // [m/s]
float avg_speed_A = 0;  // Average Speed A
float avg_speed_B = 0;  // Average Speed B

volatile bool update_A = false;
volatile bool update_B = false;
volatile bool cycle_Active = false;  // Flag to know if the other Active IR detector was already broken

bool uploadTriggered = false;
bool countsUploaded = false;


// Sensor dependent variables
int pinModeSetting, value_Interrupted, value_Uninterrupted;

// Configure sensor dependent variables
void detector_Config(int detectorID) {
  if (detectorID == 1 || detectorID == 2) {
    pinModeSetting = INPUT_PULLDOWN;
    value_Interrupted = HIGH;
    value_Uninterrupted = LOW;
  } else if (detectorID == 3 || detectorID == 4 || detectorID == 5) {
    pinModeSetting = INPUT_PULLUP;
    value_Interrupted = LOW;
    value_Uninterrupted = HIGH;
  } else if (detectorID == 6) {
    pinModeSetting = INPUT_PULLDOWN;
    value_Interrupted = LOW;
    value_Uninterrupted = HIGH;
  }
}

void getDevEUI() {
  sensor_uuid = ESP.getEfuseMac();  // 64-bit chip ID (MAC)
}

void updateDirection_A() {
  speed_A = (float)(beams_distance * 1000) / (beamStopTime - beamStartTime);
  avg_speed_A += ((speed_A - avg_speed_A) / count_A);

  update_A = false;

  if (serialConnected) {
    // Display text in the Serial
    Serial.print("Count_A: ");
    Serial.print(count_A);
    Serial.print(", Speed_A: ");
    Serial.print(speed_A);
    Serial.print(" m/s, Avg_Speed_A: ");
    Serial.print(avg_speed_A);
    Serial.println(" m/s");
    Serial.println("****************************************************");
  }
}

void updateDirection_B() {
  speed_B = (float)(beams_distance * 1000) / (beamStopTime - beamStartTime);
  avg_speed_B += ((speed_B - avg_speed_B) / count_B);

  update_B = false;

  if (serialConnected) {
    // Display text in the Serial
    Serial.print("Count_B: ");
    Serial.print(count_B);
    Serial.print(", Speed_B: ");
    Serial.print(speed_B);
    Serial.print(" m/s, Avg_Speed_B: ");
    Serial.print(avg_speed_B);
    Serial.println(" m/s");
    Serial.println("****************************************************");
  }
}

void handleCHANGE_A() {
  bool currentState_A = digitalRead(interruptPin_A);

  if (currentState_A == value_Interrupted && !cycle_Active) {
    beamStartTime = micros();
    cycle_Active = true;
    count_A++;
  } else if (currentState_A == value_Interrupted && cycle_Active) {
    beamStopTime = micros();
    cycle_Active = false;
    update_B = true;
  }
}

void handleCHANGE_B() {
  bool currentState_B = digitalRead(interruptPin_B);

  if (currentState_B == value_Interrupted && !cycle_Active) {
    beamStartTime = micros();
    cycle_Active = true;
    count_B++;
  } else if (currentState_B == value_Interrupted && cycle_Active) {
    beamStopTime = micros();
    cycle_Active = false;
    update_A = true;
  }
}