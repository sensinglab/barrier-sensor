#include "esp32-hal.h"
#include <Arduino.h>
#include "LoRaWan_APP.h"
#include "config.h"
#include "sensor.h"
#include "display.h"

bool lorawanJoined = false;

/* ABP para*/
uint8_t nwkSKey[] = { 0x15, 0xb1, 0xd0, 0xef, 0xa4, 0x63, 0xdf, 0xbe, 0x3d, 0x11, 0x18, 0x1e, 0x1e, 0xc7, 0xda, 0x85 };
uint8_t appSKey[] = { 0xd7, 0x2c, 0x78, 0x75, 0x8c, 0xdc, 0xca, 0xbf, 0x55, 0xee, 0x4a, 0x77, 0x8d, 0x16, 0xef, 0x67 };
uint32_t devAddr = (uint32_t)0x007e6ae1;

/*LoraWan channelsmask, default channels 0-7*/
uint16_t userChannelsMask[6] = { 0x00FF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000 };

/*LoraWan region, select in arduino IDE tools*/
LoRaMacRegion_t loraWanRegion = ACTIVE_REGION;

/*LoraWan Class, Class A and Class C are supported*/
DeviceClass_t loraWanClass = CLASS_C;

/*the application data transmission duty cycle.  value in [ms].*/
uint32_t appTxDutyCycle = 3600 * 24 * 1000;

/*OTAA or ABP*/
bool overTheAirActivation = true;

/*ADR enable*/
bool loraWanAdr = true;

/* Indicates if the node is sending confirmed or unconfirmed messages */
bool isTxConfirmed = true;

/* Application port */
uint8_t appPort = 1;  // appPort = 1 for Location and appPort = 2 for Data | Note: DO NOT CHANGE IT (code do that)

/*!
* Number of trials to transmit the frame, if the LoRaMAC layer did not
* receive an acknowledgment. The MAC performs a datarate adaptation,
* according to the LoRaWAN Specification V1.0.2, chapter 18.4, according
* to the following table:
*
* Transmission nb | Data Rate
* ----------------|-----------
* 1 (first)       | DR
* 2               | DR
* 3               | max(DR-1,0)
* 4               | max(DR-1,0)
* 5               | max(DR-2,0)
* 6               | max(DR-2,0)
* 7               | max(DR-3,0)
* 8               | max(DR-3,0)
*
* Note, that if NbTrials is set to 1 or 2, the MAC will not decrease
* the datarate, in case the LoRaMAC layer did not receive an acknowledgment
*/
uint8_t confirmedNbTrials = 8;

bool isLoRaWANJoined() {
  MibRequestConfirm_t mibReq;
  mibReq.Type = MIB_NETWORK_JOINED;
  LoRaMacMibGetRequestConfirm(&mibReq);
  return mibReq.Param.IsNetworkJoined;
}

/* Prepares the payload of the frame */
void prepareDataFrameLoRaWAN(uint8_t port) {
  /*appData size is LORAWAN_APP_DATA_MAX_SIZE which is defined in "commissioning.h".
  *appDataSize max value is LORAWAN_APP_DATA_MAX_SIZE.
  *if enabled AT, don't modify LORAWAN_APP_DATA_MAX_SIZE, it may cause system hanging or failure.
  *if disabled AT, LORAWAN_APP_DATA_MAX_SIZE can be modified, the max value is reference to lorawan region and SF.
  *for example, if use REGION_CN470, 
  *the max value for different DR can be found in MaxPayloadOfDatarateCN470 refer to DataratesCN470 and BandwidthsCN470 in "RegionCN470.h".
  */

  // appDataSize = 4;
  // appData[0] = 0x00;
  // appData[1] = 0x01;
  // appData[2] = 0x02;
  // appData[3] = 0xFF;

  // Convert UUID to hex string
  char uuidString[17];
  sprintf(uuidString, "%012llX", sensor_uuid);

  // Calculate lengths
  size_t sensorNameLen = strlen(sensor_name);
  size_t bucketLen = strlen(influxdb_bucket);
  size_t uuidLen = strlen(uuidString);

  // Total appDataSize = 1 (count_A) + 1 (count_B) + sensor_name + delimiter (:) + influxdb_bucket + delimiter (:) + sensor_uuid
  appDataSize = 1 + 1 + sensorNameLen + 1 + bucketLen + 1 + uuidLen;

  if (appDataSize > LORAWAN_APP_DATA_MAX_SIZE) {
    Serial.println("Payload too large!");
    return;
  }

  appData[0] = (uint8_t)count_A;
  appData[1] = (uint8_t)count_B;
  memcpy(&appData[2], sensor_name, sensorNameLen);
  appData[2 + sensorNameLen] = ':';  // delimiter
  memcpy(&appData[3 + sensorNameLen], influxdb_bucket, bucketLen);
  appData[3 + sensorNameLen + bucketLen] = ':';  // second delimiter
  memcpy(&appData[4 + sensorNameLen + bucketLen], uuidString, uuidLen);

  Serial.print("🔢 Sending DATA via LoRaWAN -> Count A: ");
  Serial.print(count_A);
  Serial.print(" | Count B: ");
  Serial.print(count_B);
  Serial.print("; appDataSize: ");
  Serial.println(appDataSize);
}

void prepareLocationFrameLoRaWAN(uint8_t port) {
  // Convert UUID to hex string
  char uuidString[17];
  sprintf(uuidString, "%012llX", sensor_uuid);

  // Calculate lengths
  size_t sensorNameLen = strlen(sensor_name);
  size_t bucketLen = strlen(influxdb_bucket);
  size_t uuidLen = strlen(uuidString);

  // Total payload = 4 (Latitude) + 4 (Longitude) + sensor_name + delimiter (:) + influxdb_bucket + delimiter (:) + sensor_uuid
  appDataSize = 4 + 4 + sensorNameLen + 1 + bucketLen + 1 + uuidLen;

  if (appDataSize > LORAWAN_APP_DATA_MAX_SIZE) {
    Serial.println("Payload too large!");
    return;
  }

  // Write latitude (4 bytes)
  memcpy(&appData[0], &sensor_latitude, sizeof(float));
  // Write longitude (4 bytes)
  memcpy(&appData[4], &sensor_longitude, sizeof(float));
  // Write sensor_name
  memcpy(&appData[8], sensor_name, sensorNameLen);
  // Write delimiter (:)
  appData[8 + sensorNameLen] = ':';  // first delimiter
  // Write influxdb_bucket after sensor_name
  memcpy(&appData[9 + sensorNameLen], influxdb_bucket, bucketLen);
  // Write delimiter (:)
  appData[9 + sensorNameLen + bucketLen] = ':';  // second delimiter
  // Write influxdb_bucket after sensor_name
  memcpy(&appData[10 + sensorNameLen + bucketLen], uuidString, uuidLen);

  Serial.print("📍 Sending LOCATION via LoRaWAN -> Latitude: ");
  Serial.print(sensor_latitude);
  Serial.print(" | Longitude: ");
  Serial.print(sensor_longitude);
  Serial.print("; appDataSize: ");
  Serial.println(appDataSize);
}

void lorawanLoop() {
  switch (deviceState) {
    case DEVICE_STATE_INIT:
      {
        //Serial.println("Inside DEVICE_STATE_INIT");
#if (LORAWAN_DEVEUI_AUTO)
        LoRaWAN.generateDeveuiByChipID();
#endif
        LoRaWAN.init(loraWanClass, loraWanRegion);
        // both set join DR and DR when ADR off
        LoRaWAN.setDefaultDR(3);
        break;
      }
    case DEVICE_STATE_JOIN:
      {
        //Serial.println("Inside DEVICE_STATE_JOIN");
        LoRaWAN.join();

        break;
      }
    case DEVICE_STATE_SEND:
      {
        //Serial.println("Inside DEVICE_STATE_SEND");
        displayLoRaWANJoined();
        // appPort = 1 -> Location and appPort = 2 -> Data
        if (appPort == 1) {
          //Serial.println("Preparing Location Frame...");
          prepareLocationFrameLoRaWAN(appPort);
        } else if (appPort == 2) {
          //Serial.println("Preparing Data Frame...");
          prepareDataFrameLoRaWAN(appPort);
        }
        LoRaWAN.send();
        if (appPort == 2) {
          countsUploaded = true;  // only if counts uploaded and not location
        }

        deviceState = DEVICE_STATE_CYCLE;
        break;
      }
    case DEVICE_STATE_CYCLE:
      {
        //Serial.println("Inside DEVICE_STATE_CYCLE");
        // Schedule next packet transmission
        txDutyCycleTime = appTxDutyCycle + randr(-APP_TX_DUTYCYCLE_RND, APP_TX_DUTYCYCLE_RND);
        LoRaWAN.cycle(txDutyCycleTime);
        deviceState = DEVICE_STATE_SLEEP;
        break;
      }
    case DEVICE_STATE_SLEEP:
      {
        LoRaWAN.sleep(loraWanClass);
        break;
      }
    default:
      {
        //Serial.println("Inside DEFAULT");
        deviceState = DEVICE_STATE_INIT;
        break;
      }
  }
}