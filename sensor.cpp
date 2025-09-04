#include <Arduino.h>
#include "config.h"
#include "display.h"

uint64_t sensor_uuid;

volatile unsigned int count_A = 0;  // Beam break count A
volatile unsigned int count_B = 0;  // Beam break count B
volatile unsigned long beamStartTime = 0;
volatile unsigned long beamStopTime = 0;
float speed_A;          // [m/s]
float speed_B;          // [m/s]
float avg_speed_A = 0;  // Average Speed A [m/s]
float avg_speed_B = 0;  // Average Speed B [m/s]

volatile bool update_A = false;
volatile bool update_B = false;

// State machine to track which beam started
enum Phase : uint8_t { IDLE, A_PRIMED, B_PRIMED };
volatile Phase phase = IDLE;

// Timing helpers
volatile unsigned long cycleStartMs = 0;
volatile unsigned long lastEdgeA = 0, lastEdgeB = 0;

// Filtering / window (tune if needed)
static const unsigned long MIN_PULSE_US  = 2000;  // 2 ms debounce for IR chatter
static const unsigned long MAX_WINDOW_MS = 1200;  // cancel if 2nd beam doesn't arrive in time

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

  if (speed_A > 5) return;

  count_A++;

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
  displayCounts(count_A, count_B);
}

void updateDirection_B() {
  speed_B = (float)(beams_distance * 1000) / (beamStopTime - beamStartTime);

  if (speed_B > 5) return;

  count_B++;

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
  displayCounts(count_A, count_B);
}

void updateBeamCycle() {
  if (phase != IDLE && (millis() - cycleStartMs) > MAX_WINDOW_MS) {
    phase = IDLE; // timeout without counting
  }
}

void handleCHANGE_A() {
  /*
  bool currentState_A = digitalRead(interruptPin_A);

  if (currentState_A == value_Interrupted && !cycle_Active) {
    beamStartTime = micros();
    cycle_Active = true;
  } else if (currentState_A == value_Interrupted && cycle_Active) {
    beamStopTime = micros();
    cycle_Active = false;
    update_B = true;
  }
  */

  const bool current = digitalRead(interruptPin_A);
  const unsigned long nowUs = micros();

  // Debounce
  if (nowUs - lastEdgeA < MIN_PULSE_US) return;
  lastEdgeA = nowUs;

  if (current == value_Interrupted) {
    if (phase == IDLE) {
      // First beam is A
      beamStartTime = nowUs;
      cycleStartMs  = millis();
      phase = A_PRIMED;
    } else if (phase == B_PRIMED) {
      // Sequence B -> A  => Direction A
      beamStopTime = nowUs;
      phase = IDLE;
      update_A = true;
    } else if (phase == A_PRIMED) {
      // A -> A (U-turn / cancel)
      phase = IDLE;
    }
  }
}

void handleCHANGE_B() {
  /*
  bool currentState_B = digitalRead(interruptPin_B);

  if (currentState_B == value_Interrupted && !cycle_Active) {
    beamStartTime = micros();
    cycle_Active = true;
  } else if (currentState_B == value_Interrupted && cycle_Active) {
    beamStopTime = micros();
    cycle_Active = false;
    update_A = true;
  }
  */

  const bool current = digitalRead(interruptPin_B);
  const unsigned long nowUs = micros();

  // Debounce
  if (nowUs - lastEdgeB < MIN_PULSE_US) return;
  lastEdgeB = nowUs;

  if (current == value_Interrupted) {
    if (phase == IDLE) {
      // First beam is B
      beamStartTime = nowUs;
      cycleStartMs  = millis();
      phase = B_PRIMED;
    } else if (phase == A_PRIMED) {
      // Sequence A -> B  => Direction B
      beamStopTime = nowUs;
      phase = IDLE;
      update_B = true;
    } else if (phase == B_PRIMED) {
      // B -> B (U-turn / cancel)
      phase = IDLE;
    }
  }
}