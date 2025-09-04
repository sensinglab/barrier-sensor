#include <Arduino.h>
#include "esp_sleep.h"
#include "config.h"
#include "display.h"

void enterDeepSleep() {
  esp_sleep_enable_ext0_wakeup((gpio_num_t)wakeupPin, 0); // 0 = Wake up on LOW

  Serial.println("Going to deep sleep now...");
  delay(500);

  displaySleep();
  
  esp_deep_sleep_start();
}