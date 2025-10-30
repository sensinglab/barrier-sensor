#include <Arduino.h>
#include "config.h"
#include "display.h"

uint64_t sensor_uuid;

unsigned int count_A = 0;  // Beam break count A
unsigned int count_B = 0;  // Beam break count B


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
volatile unsigned long a2_on_us = 0, a2_off_us = 0, b2_on_us = 0, b2_off_us = 0;
volatile bool a2_blocked = false, b2_blocked = false;
volatile bool finalizePending = false;

float last_length_cm = 0.0f;
float last_v_front = 0.0f, last_v_rear = 0.0f, last_v_avg = 0.0f;
unsigned long last_tauA_us = 0, last_tauB_us = 0;

// Filtering / window
static const unsigned long MIN_PULSE_US = 2000;     // debounce for IR chatter
static const unsigned long MAX_WINDOW_MS = 2000;    // cancel if 2nd beam doesn't arrive in time
static const float V_MIN = 0.20f;                   // 0.2 m/s
static const float V_MAX = 7.00f;                   // 7 m/s
static const unsigned long TAU_MIN_US = 5'000;      // 5 ms
static const unsigned long TAU_MAX_US = 2'000'000;  // 2 s

bool uploadTriggered = false;
bool countsUploaded = false;

// Sensor dependent variables
int pinModeSetting, value_Interrupted, value_Uninterrupted;

static inline void promoteSecondaryToPrimary();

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
  a_on_us = 0;
  a_off_us = 0;
  b_on_us = 0;
  b_off_us = 0;
  a_blocked = false;
  b_blocked = false;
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
  unsigned long A_on = a_on_us, A_off = a_off_us, B_on = b_on_us, B_off = b_off_us;

  if (!A_on || !B_on || !A_off || !B_off) return;

  bool ok = true;

  // Monotonicity per beam (reject wraps/stale pairs)
  if (A_off <= A_on || B_off <= B_on) ok = false;

  // Per-beam dwell times
  unsigned long tauA_us = 0, tauB_us = 0;
  if (ok) {
    tauA_us = A_off - A_on;
    tauB_us = B_off - B_on;
    if (!tau_ok(tauA_us) || !tau_ok(tauB_us)) ok = false;
  }

  // ON→ON and OFF→OFF gaps
  unsigned long dlead = 0, dtrail = 0;
  if (ok) {
    dlead = (A_on > B_on) ? (A_on - B_on) : (B_on - A_on);
    dtrail = (A_off > B_off) ? (A_off - B_off) : (B_off - A_off);
    if (dlead == 0 || dtrail == 0) ok = false;
  }

  // Direction from ON→ON order + plausibility vs beam spacing
  if (ok) {
    const float beams_distance_m = ((float)beams_distance) / 1000.0f;
    if (!dt_on_ok(dlead, beams_distance_m)) ok = false;
  }

  bool dirA = false, dirB = false;
  if (ok) {
    dirA = (B_on < A_on);  // B then A  -> Count_A
    dirB = (A_on < B_on);  // A then B  -> Count_B
    if (!dirA && !dirB) ok = false;
  }

  if (ok) {
    if (dirA) {
      ++count_A;
      displayCounts(count_A, count_B);
      if (serialConnected) {
        Serial.println("****************************************************");
        Serial.print("⬅️ Count_A: ");
        Serial.print(count_A);
      }
    } else {
      ++count_B;
      displayCounts(count_A, count_B);
      if (serialConnected) {
        Serial.println("****************************************************");
        Serial.print("➡️ Count_B: ");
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
  }


  resetPassageTimes();
  promoteSecondaryToPrimary();
  finalizePending = false;
}

void updateBeamCycle() {
  if (phase != IDLE && (millis() - cycleStartMs) > MAX_WINDOW_MS) {
    phase = IDLE;  // timeout without counting
    resetPassageTimes();
    promoteSecondaryToPrimary();
  }
}

void sensorPoll() {
  if (finalizePending) {
    finalizePending = false;
    maybeFinalizePassage();  // now runs outside the interrupt
  }
}

static inline void resetSecondaryTimes() {
  a2_on_us = 0;
  a2_off_us = 0;
  b2_on_us = 0;
  b2_off_us = 0;
  a2_blocked = false;
  b2_blocked = false;
}

static inline void promoteSecondaryToPrimary() {
  // Promote A if secondary exists
  if (a2_on_us || a2_off_us || a2_blocked) {
    a_on_us = a2_on_us;
    a_off_us = a2_off_us;
    a_blocked = a2_blocked;
    a2_on_us = 0;
    a2_off_us = 0;
    a2_blocked = false;
  }
  // Promote B if secondary exists
  if (b2_on_us || b2_off_us || b2_blocked) {
    b_on_us = b2_on_us;
    b_off_us = b2_off_us;
    b_blocked = b2_blocked;
    b2_on_us = 0;
    b2_off_us = 0;
    b2_blocked = false;
  }

  if (a_on_us && !b_on_us) {  // A arrived first (waiting for B)
    phase = A_PRIMED;
    cycleStartMs = millis();
  } else if (b_on_us && !a_on_us) {  // B arrived first (waiting for A)
    phase = B_PRIMED;
    cycleStartMs = millis();
  } else {
    phase = IDLE;
  }
}

void handleCHANGE_A() {
  const bool current = digitalRead(interruptPin_A);
  const unsigned long nowUs = micros();

  // Debounce
  if (nowUs - lastEdgeA < MIN_PULSE_US) return;
  lastEdgeA = nowUs;

  if (current == value_Interrupted) {
    // A went BLOCKED (ON)
    if (!a_blocked && !a2_blocked) {
      a_blocked = true;
      if (a_on_us == 0) {
        a_on_us = nowUs;
      } else {
        a2_blocked = true;
        a2_on_us = nowUs;
      }
    } else if (!a2_blocked) {
      // Primary already used → start secondary
      a2_blocked = true;
      a2_on_us = nowUs;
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
      promoteSecondaryToPrimary();
    }
  } else {
    // A went CLEAR (OFF)
    if (a2_blocked) {
      a2_blocked = false;
      a2_off_us = nowUs;
    } else if (a_blocked) {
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
    // B went BLOCKED (ON)
    if (!b_blocked && !b2_blocked) {
      b_blocked = true;
      if (b_on_us == 0) {
        b_on_us = nowUs;
      } else {
        b2_blocked = true;
        b2_on_us = nowUs;
      }
    } else if (!b2_blocked) {
      // Primary already used → start secondary
      b2_blocked = true;
      b2_on_us = nowUs;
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
      promoteSecondaryToPrimary();
    }
  } else {
    // B went CLEAR (OFF)
    if (b2_blocked) {
      b2_blocked = false;
      b2_off_us = nowUs;
    } else if (b_blocked) {
      b_blocked = false;
      b_off_us = nowUs;
    }
    finalizePending = true;
  }
}