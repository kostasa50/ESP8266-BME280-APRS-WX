# ESP8266 APRS / CWOP Weather Station with BME280 & Telegram Alerts

A feature-rich Wi-Fi weather station built on the **ESP8266** and **BME280** sensor. It automatically transmits weather telemetry to **APRS-IS** and **CWOP**, hosts a dark-mode web dashboard with a built-in configuration portal (LittleFS), supports Static IP & OTA updates, and sends real-time Telegram alerts for frost or sensor failures.

## Key Features
* **APRS-IS & CWOP Telemetry:** Formats and sends standard APRS weather packets (`euro.aprs2.net` & `cwop.aprs.net`) at customizable intervals.
* **Web Dashboard & Captive Setup Portal:** 
  * Live readings (Temperature, Humidity, Pressure), Wi-Fi RSSI, uptime, and countdown to next transmission.
  * Built-in `/config` page to set all parameters via browser (saved permanently in `LittleFS`).
  * **Fallback Hotspot Mode:** Automatically creates an `APRS-WX-Setup` Wi-Fi access point if no known network is found.
* **Smart Telegram Alerts (HTTPS):**
  * **Frost Alert:** Notifies you when the temperature drops below a configurable threshold (with hysteresis to prevent spam).
  * **Sensor Health Monitoring:** Alerts you if the BME280 disconnects or sends invalid readings, and notifies you upon recovery.
* **Network & Maintenance:** Optional Static IP configuration, NTP time synchronization, manual "Send Now" button, scheduled Auto-Restart, and wireless OTA firmware updates.

## Hardware Required
* ESP8266 Board (e.g., NodeMCU or Wemos D1 Mini)
* BME280 Environmental Sensor (I2C - supports both `0x76` and `0x77` addresses)
* Jumper wires & 5V Power Supply

## Wiring (I2C)

| BME280 Pin | ESP8266 Pin |
| :--- | :--- |
| VCC | 3.3V |
| GND | GND |
| SCL | D1 (GPIO 5) |
| SDA | D2 (GPIO 4) |

## Libraries Needed
Install the following libraries via the Arduino IDE Library Manager:
* `Adafruit BME280 Library`
* `Adafruit Unified Sensor`

*(All other required libraries—`ESP8266WiFi`, `WiFiClientSecure`, `ESP8266WebServer`, `ArduinoOTA`, `Wire`, `time`, and `LittleFS`—are built into the ESP8266 board core).*

## Setup & First Boot
1. Flash the `.ino` sketch to your ESP8266 via USB (make sure to select a **LittleFS** flash size partition in Arduino IDE, e.g., `4MB (FS:2MB OTA:~1019KB)`).(In boards manager install Esp8266 3.0.2 version)
2. On first boot, the ESP8266 will start in Hotspot Mode:
   * Connect to the Wi-Fi network **`APRS-WX-Setup`** (Password: `12345678`).
   * Open your browser and go to **`http://192.168.4.1`**.
3. Click **⚙️ Ρυθμίσεις (Settings)** to configure your Wi-Fi, Static IP, APRS Callsign/Passcode, Coordinates, CWOP ID, Telegram Bot Token/Chat ID, and sensor offsets.
4. Click **Save & Restart**. Future firmware updates can be uploaded wirelessly via **ArduinoOTA**.


