# 📡 Pedestrian Sensor – Dual IR Beam Counting with Wi-Fi & LoRaWAN Upload
This project implements a **low-power pedestrian detection and counting system** using two parallel **active infrared beam detectors**. It detects the **direction of movement**, counts pedestrians in both directions, and calculates **instantaneous and average speeds**.

The system is designed for **remote deployments** and supports **dual communication modes**:

* **Wi-Fi (MQTT)** – Primary method for sending detection counts and GPS location to a cloud server (e.g., InfluxDB via Telegraf).

* **LoRaWAN (OTAA/ABP)** – Automatic fallback when Wi-Fi is unavailable, sending compact payloads to The Things Network (TTN).

### ✨ Features
* **Two-beam direction detection** (Count A & Count B)

* **Speed calculation** for each direction

* **MQTT over Wi-Fi** for sending counts and GPS coordinates

* **LoRaWAN integration** with payload encoding & TTN payload formatter

* **Automatic Wi-Fi to LoRaWAN fallback**

* **Deep sleep mode** for power saving in battery-powered deployments

* **Configurable via** ´config.h´ – Wi-Fi credentials, MQTT server, LoRaWAN keys, sensor name, location, beam distance, etc.

* **Telegraf config provided** for seamless InfluxDB/Grafana integration

### 📂 Repository Contents
* **Main firmware** (´Count_TWO_DETECTORS_Organized_WiFi_LoRaWAN_Multitask_Power.ino`)

* **Wi-Fi MQTT module** (`wifi_mqtt.cpp/.h`)

* **LoRaWAN module** (`lorawan.cpp/.h`)

* **Sensor logic** (`sensor.cpp/.h`)

* **Config file** (`config.cpp/.h`)

* **Power management** (`power.cpp/.h`)

* **TTN Payload Formatter* (`payload_formatter_ttn.js`)

* **Example Telegraf configuration** for data ingestion (`telegraf_config.conf`)

### 📊 Data Flow
1. **Detection** → Counts increment and speed calculated.

2. **Data Upload** → MQTT over Wi-Fi (JSON payloads) or LoRaWAN (binary payloads).

3. **Server Processing** → Telegraf parses topics/payloads and stores metrics in InfluxDB.

4. **Visualization** → Grafana dashboards for real-time monitoring.
