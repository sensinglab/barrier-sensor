#include "HardwareSerial.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include "config.h"
#include "wifi_mqtt.h"
#include "sensor.h"
#include "display.h"

IPAddress ip_address;
const int mqtt_port = 1883;

WiFiClient espClient;
PubSubClient client(espClient);

void setup_wifi() {
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\n📡 No Wi-Fi connection — starting connection attempts...");

    for (int i = 0; i < wifi_networks_count; i++) {
      Serial.print("Attempting to connect to SSID: ");
      Serial.println(wifi_ssids[i]);
      displayWiFiAttempt(wifi_ssids[i]);

      WiFi.disconnect(true);  // Disconnect and wipe credentials
      delay(500);            // Short delay before reconnecting

      WiFi.begin(wifi_ssids[i], wifi_passwords[i]);

      unsigned long startAttemptTime = millis();

      // Wait up to 7 seconds for connection
      while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 7000) {
        delay(500);
        Serial.print(".");
      }

      if (WiFi.status() == WL_CONNECTED) {
        Serial.print("\n✅ WiFi connected - ");
        Serial.println(wifi_ssids[i]);
        ip_address = WiFi.localIP();
        Serial.print("IP address: ");
        Serial.println(ip_address);

        String ip = ip_address.toString();
        displayWiFiOK(ip.c_str());
        return;
      } else {
        Serial.print("\n❌ Failed to connect to ");
        Serial.print(wifi_ssids[i]);
        Serial.println(". Trying next...");
      }
    }
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (client.connect("HeltecClient", mqtt_user, mqtt_pass)) {
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.print(" -> ");
      printMqttError(client.state());
      Serial.println("Trying again in 5 seconds");
      delay(5000);
    }
  }
}

void publishCountsWiFi() {
  // Convert IP to String
  String ipString = ip_address.toString();

  // Convert UUID to hex string
  char uuidString[17];
  sprintf(uuidString, "%012llX", sensor_uuid);

  // Construct MQTT topic
  String topic = "PedestrianSensor/wifi/detections/";
  topic += influxdb_bucket;
  topic += "/";
  topic += ipString;
  topic += "/";
  topic += sensor_name;
  topic += "/";
  topic += uuidString;

  // Payload with count_A and count_B
  String payload = "{";
  payload += "\"count_A\": " + String(count_A) + ", ";
  payload += "\"count_B\": " + String(count_B);
  payload += "}";

  if (client.publish(topic.c_str(), payload.c_str())) {
    Serial.print("✅ MQTT message sent: ");
    Serial.print(topic);
    Serial.print(" → ");
    Serial.println(payload);

    countsUploaded = true;

    displayMQTTSent(count_A, count_B);

    // Reset counters
    count_A = 0;
    count_B = 0;
    speed_A = 0;
    speed_B = 0;
    avg_speed_A = 0;
    avg_speed_B = 0;
    
  } else {
    Serial.println("❌ MQTT message failed to send.");
    Serial.print("MQTT client state: ");
    Serial.println(client.state());

    const char* stateTxt = "MQTT error"; // or map to a short string if you prefer
    displayMQTTFail(client.state(), stateTxt);

    // Interpret the client state code
    printMqttError(client.state());
  }
}

void publishLocationWiFi() {
  String ipString = ip_address.toString();

  // Convert UUID to hex string
  char uuidString[17];
  sprintf(uuidString, "%012llX", sensor_uuid);

  // Construct topic
  String topic = "PedestrianSensor/wifi/location/";
  topic += influxdb_bucket;
  topic += "/";
  topic += ipString;
  topic += "/";
  topic += sensor_name;
  topic += "/";
  topic += uuidString;

  // Construct JSON payload
  String payload = "{";
  payload += "\"latitude\": ";
  payload += String(sensor_latitude, 6);  // 6 decimal places
  payload += ", \"longitude\": ";
  payload += String(sensor_longitude, 6);
  payload += "}";

  if (client.publish(topic.c_str(), payload.c_str())) {
    Serial.print("📍 Location MQTT message sent: ");
    Serial.print(topic);
    Serial.print(" → ");
    Serial.println(payload);

    displayLocationSent(sensor_latitude, sensor_longitude);
  } else {
    Serial.println("❌ Failed to send location MQTT message.");
    Serial.print("MQTT client state: ");
    Serial.println(client.state());
    printMqttError(client.state());
  }
}

void printMqttError(int state) {
  switch (state) {
    case -4:
      Serial.println("Error: MQTT_CONNECTION_TIMEOUT");
      break;
    case -3:
      Serial.println("Error: MQTT_CONNECTION_LOST");
      break;
    case -2:
      Serial.println("Error: MQTT_CONNECT_FAILED");
      break;
    case -1:
      Serial.println("Error: MQTT_DISCONNECTED");
      break;
    case 0:
      Serial.println("MQTT connected");
      break;
    case 1:
      Serial.println("Error: MQTT_CONNECT_BAD_PROTOCOL");
      break;
    case 2:
      Serial.println("Error: MQTT_CONNECT_BAD_CLIENT_ID");
      break;
    case 3:
      Serial.println("Error: MQTT_CONNECT_UNAVAILABLE");
      break;
    case 4:
      Serial.println("Error: MQTT_CONNECT_BAD_CREDENTIALS");
      break;
    case 5:
      Serial.println("Error: MQTT_CONNECT_UNAUTHORIZED");
      break;
    default:
      Serial.println("Error: Unknown MQTT state");
      break;
  }
}