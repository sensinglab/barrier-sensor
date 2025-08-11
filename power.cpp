#include <Arduino.h>
#include "esp_sleep.h"
#include "config.h"

void enterDeepSleep() {
  esp_sleep_enable_ext0_wakeup((gpio_num_t)wakeupPin, 1); // 1 = Wake up on HIGH

  Serial.println("Going to deep sleep now...");
  delay(500);

  esp_deep_sleep_start();
}