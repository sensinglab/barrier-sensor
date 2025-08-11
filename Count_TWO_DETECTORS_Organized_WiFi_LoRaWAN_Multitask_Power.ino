#include "LoRaWan_APP.h"
#include "config.h"
#include "sensor.h"
#include "wifi_mqtt.h"
#include "lorawan.h"
#include "power.h"

TaskHandle_t sensorTaskHandle = NULL;
TaskHandle_t commsTaskHandle = NULL;

void sensorTask(void *pvParameters);
void commsTask(void *pvParameters);

void setup() {
  if (serialConnected) Serial.begin(115200);

  detector_Config(detectorID);  // Configure detector dependent variables
  getDevEUI();                  // get sensor_uuid

  pinMode(interruptPin_A, pinModeSetting);
  pinMode(interruptPin_B, pinModeSetting);
  pinMode(wakeupPin, INPUT_PULLDOWN);
  attachInterrupt(digitalPinToInterrupt(interruptPin_A), handleCHANGE_A, CHANGE);
  attachInterrupt(digitalPinToInterrupt(interruptPin_B), handleCHANGE_B, CHANGE);

  xTaskCreatePinnedToCore(sensorTask, "Sensor Task", 4096, NULL, 1, &sensorTaskHandle, 0);
  xTaskCreatePinnedToCore(commsTask, "Comms Task", 4096, NULL, 1, &commsTaskHandle, 1);
}

void loop() {
}

void sensorTask(void *pvParameters) {
  while (true) {
    if (update_A) updateDirection_A();
    if (update_B) updateDirection_B();

    if (!digitalRead(wakeupPin) && !uploadTriggered) {
      // Means that AIR detectors are turned off -> upload counts if bigger than 0
      if (count_A > 0 || count_B > 0) {
        //Serial.println("INSIDE -> count_A > 0 || count_B > 0");
        uploadTriggered = true;
      } else {
        //Serial.println("INSIDE -> sleep with count == 0");
        enterDeepSleep();
      }
    }

    // if (uploadTriggered && countsUploaded && !digitalRead(wakeupPin) ) {
    //   Serial.println("INSIDE -> upload triggered + counts uploaded + wakepin = LOW");
    //   enterDeepSleep();
    // } else if (uploadTriggered) {
    //   Serial.println("INSIDE -> turn uploadTriggered = false;");
    //   uploadTriggered = false;
    // }

    if (uploadTriggered && countsUploaded) {
      //Serial.println("INSIDE -> upload triggered + counts uploaded");
      enterDeepSleep();
    }

    vTaskDelay(100 / portTICK_PERIOD_MS);  // small delay to allow other tasks
  }
}

void commsTask(void *pvParameters) {
  // Wi-Fi
  setup_wifi();
  if (WiFi.status() == WL_CONNECTED) {
    client.setServer(mqtt_server, mqtt_port);  // mqtt
    reconnect();                               // mqtt

    publishLocationWiFi();
  } else {
    // LoRaWAN
    Serial.println("Wi-Fi not available - Using LoRaWAN");
    Mcu.begin(HELTEC_BOARD, SLOW_CLK_TPYE);
    // After joining with (passthroughMode == false -> default) the deviceState is changed to DEVICE_STATE_SEND (used to send the Location)
  }

  while (true) {
    if (WiFi.status() == WL_CONNECTED) {
      if (!client.connected()) reconnect();
      client.loop();  // Ensure the MQTT client stays connected
    } else {
      lorawanLoop();
    }

    if (uploadTriggered && !countsUploaded) {
      //Serial.println("INSIDE -> uploadTriggered (send data)");
      if (WiFi.status() == WL_CONNECTED) {
        publishCountsWiFi();
      } else if (isLoRaWANJoined()) {
        appPort = 2;
        deviceState = DEVICE_STATE_SEND;
      }
    }

    vTaskDelay(10 / portTICK_PERIOD_MS);  // Check every 10ms
  }
}
