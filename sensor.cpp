#include <Arduino.h>
#include "config.h"
#include "display.h"

uint64_t sensor_uuid;

volatile unsigned int count_A = 0;  // Beam break count A
volatile unsigned int count_B = 0;  // Beam break count B


// State machine to track which beam started
enum Phase : uint8_t { IDLE,
                       A_PRIMED,
                       B_PRIMED };
volatile Phase phase = IDLE;

// Timing helpers
volatile unsigned long cycleStartMs = 0;
volatile unsigned long lastEdgeA = 0, lastEdgeB = 0;

// Timing storage for one passage window
volatile unsigned long a_on_us = 0, a_off_us = 0, b_on_us = 0, b_off_us = 0;
volatile bool a_blocked = false, b_blocked = false;
volatile bool finalizePending = false;

float last_length_cm = 0.0f;
float last_v_front = 0.0f, last_v_rear = 0.0f, last_v_avg = 0.0f;
unsigned long last_tauA_us = 0, last_tauB_us = 0;

// Filtering / window (tune if needed)
static const unsigned long MIN_PULSE_US = 2000;     // 2 ms debounce for IR chatter
static const unsigned long MAX_WINDOW_MS = 1200;    // cancel if 2nd beam doesn't arrive in time
static const float V_MIN = 0.20f;                   // 0.2 m/s
static const float V_MAX = 7.00f;                   // 7 m/s
static const unsigned long TAU_MIN_US = 5'000;      // 5 ms
static const unsigned long TAU_MAX_US = 2'000'000;  // 2 s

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

static inline void resetPassageTimes() {
  a_on_us = a_off_us = b_on_us = b_off_us = 0;
  a_blocked = b_blocked = false;
}

static inline bool tau_ok(unsigned long tau) {
  return tau >= TAU_MIN_US && tau <= TAU_MAX_US;
}

static inline bool dt_on_ok(unsigned long dt_us, float beams_distance_m) {
  const unsigned long dt_min_us = (unsigned long)(1e6f * (beams_distance_m / V_MAX));
  const unsigned long dt_max_us = (unsigned long)(1e6f * (beams_distance_m / V_MIN));
  return dt_us >= dt_min_us && dt_us <= dt_max_us;
}

// Called after any OFF edge; if we have A_on/off and B_on/off, finalize
static inline void maybeFinalizePassage() {
  if (!a_on_us || !b_on_us || !a_off_us || !b_off_us) return;

  // Monotonicity per beam (reject wraps/stale pairs)
  if (a_off_us <= a_on_us || b_off_us <= b_on_us) {
    resetPassageTimes();
    return;
  }

  // Per-beam dwell times
  const unsigned long tauA_us = a_off_us - a_on_us;
  const unsigned long tauB_us = b_off_us - b_on_us;
  if (!tau_ok(tauA_us) || !tau_ok(tauB_us)) {
    resetPassageTimes();
    return;
  }

  // ON→ON and OFF→OFF gaps
  const unsigned long dlead = (a_on_us > b_on_us) ? (a_on_us - b_on_us) : (b_on_us - a_on_us);
  const unsigned long dtrail = (a_off_us > b_off_us) ? (a_off_us - b_off_us) : (b_off_us - a_off_us);
  if (dlead == 0 || dtrail == 0) {
    resetPassageTimes();
    return;
  }

  // Direction from ON→ON order + plausibility vs beam spacing
  const float beams_distance_m = ((float)beams_distance) / 1000.0f;
  if (!dt_on_ok(dlead, beams_distance_m)) {
    resetPassageTimes();
    return;
  }

  bool dirA = (b_on_us < a_on_us);  // B then A  -> Count_A
  bool dirB = (a_on_us < b_on_us);  // A then B  -> Count_B
  if (!dirA && !dirB) {
    resetPassageTimes();
    return;
  }


  if (dirA) {
    ++count_A;
    if (serialConnected) {
      Serial.println("****************************************************");
      Serial.print("Count_A: ");
      Serial.print(count_A);
    }
  } else {
    ++count_B;
    if (serialConnected) {
      Serial.println("****************************************************");
      Serial.print("Count_B: ");
      Serial.print(count_B);
    }
  }

  const float Smm = (float)beams_distance;         // mm
  const float vf = Smm * 1000.0f / (float)dlead;   // m/s  (mm/us -> m/s multiply by 1000)
  const float vr = Smm * 1000.0f / (float)dtrail;  // m/s
  const float vavg = 0.5f * (vf + vr);

  const float tauA_s = (float)tauA_us * 1e-6f;
  const float tauB_s = (float)tauB_us * 1e-6f;

  const float L_cm = (vavg * 0.5f * (tauA_s + tauB_s)) * 100.0f;  // cm

  // Save results for your existing print/telemetry path
  last_v_front = vf;
  last_v_rear = vr;
  last_v_avg = vavg;
  last_tauA_us = tauA_us;
  last_tauB_us = tauB_us;
  last_length_cm = L_cm;

  if (serialConnected) {
    Serial.print(" -> L: ");
    Serial.print(last_length_cm, 3);
    Serial.print(" cm");
    Serial.print(" | v_front: ");
    Serial.print(last_v_front, 2);
    Serial.print(" m/s | v_rear: ");
    Serial.print(last_v_rear, 2);
    Serial.print(" m/s | v_avg: ");
    Serial.print(last_v_avg, 2);
    Serial.print(" m/s | tauA: ");
    Serial.print(last_tauA_us / 1000.0f, 1);
    Serial.print(" ms | tauB: ");
    Serial.print(last_tauB_us / 1000.0f, 1);
    Serial.println(" ms");
    Serial.println("****************************************************");
  }

  resetPassageTimes();
}

void updateBeamCycle() {
  if (phase != IDLE && (millis() - cycleStartMs) > MAX_WINDOW_MS) {
    phase = IDLE;  // timeout without counting
    resetPassageTimes();
  }
}

void sensorPoll() {
  if (finalizePending) {
    finalizePending = false;
    maybeFinalizePassage();  // now runs outside the interrupt
  }
}

void handleCHANGE_A() {
  const bool current = digitalRead(interruptPin_A);
  const unsigned long nowUs = micros();

  // Debounce
  if (nowUs - lastEdgeA < MIN_PULSE_US) return;
  lastEdgeA = nowUs;

  if (current == value_Interrupted) {
    // A went BLOCKED (ON edge)
    if (!a_blocked) {
      a_blocked = true;
      a_on_us = nowUs;
    }
    if (phase == IDLE) {
      cycleStartMs = millis();
      phase = A_PRIMED;
    } else if (phase == B_PRIMED) {
      // Sequence B -> A  => Direction A
      phase = IDLE;  // lead resolved; wait for OFFs to finish L
    } else if (phase == A_PRIMED) {
      // A -> A (U-turn / cancel)
      phase = IDLE;
      resetPassageTimes();
    }
  } else {
    // A went CLEAR (OFF edge)
    if (a_blocked) {
      a_blocked = false;
      a_off_us = nowUs;
    }
    finalizePending = true;
  }
}

void handleCHANGE_B() {
  const bool current = digitalRead(interruptPin_B);
  const unsigned long nowUs = micros();

  // Debounce
  if (nowUs - lastEdgeB < MIN_PULSE_US) return;
  lastEdgeB = nowUs;

  if (current == value_Interrupted) {
    // B went BLOCKED (ON edge)
    if (!b_blocked) {
      b_blocked = true;
      b_on_us = nowUs;
    }
    if (phase == IDLE) {
      cycleStartMs = millis();
      phase = B_PRIMED;
    } else if (phase == A_PRIMED) {
      // Sequence A -> B  => Direction B
      phase = IDLE;  // lead resolved; wait for OFFs to finish L
    } else if (phase == B_PRIMED) {
      // B -> B (U-turn / cancel)
      phase = IDLE;
      resetPassageTimes();
    }
  } else {
    // B went CLEAR (OFF edge)
    if (b_blocked) {
      b_blocked = false;
      b_off_us = nowUs;
    }
    finalizePending = true;
  }
}