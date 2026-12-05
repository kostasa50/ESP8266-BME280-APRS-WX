# 📡 ESP8266 APRS / CWOP Weather Station with BME280 & Telegram Alerts

🇬🇧 **English** | 🇬🇷 [Ελληνικά](#-μετεωρολογικός-σταθμός-esp8266-aprs--cwop-με-bme280--ειδοποιήσεις-telegram)

A feature-rich Wi-Fi weather station built on the **ESP8266** and **BME280** sensor. It automatically transmits weather telemetry to **APRS-IS** and **CWOP**, hosts a dark-mode web dashboard with a built-in configuration portal (`LittleFS`), supports Static IP & OTA updates, and sends real-time Telegram alerts for frost or sensor failures.

## 📖 User Manuals (PDF)

## 📖 User Manuals (PDF)

- 🇬🇧 [Installation & User Manual (English - PDF)](https://github.com/kostasa50/ESP8266-BME280-APRS-WX/blob/main/ESP8266_APRS_CWOP_Manual_EN%20v.3.9.pdf)
- 🇬🇷 [Οδηγός Εγκατάστασης & Λειτουργίας (Ελληνικά - PDF)](https://github.com/kostasa50/ESP8266-BME280-APRS-WX/blob/main/ESP8266_APRS_CWOP_Manual%20v.3.9.pdf)


## ✨ Key Features
* **APRS-IS & CWOP Telemetry:** Formats and sends standard APRS weather packets (`euro.aprs2.net` & `cwop.aprs.net`) at customizable intervals.
* **Web Dashboard & Captive Setup Portal:** 
  * Live readings (Temperature, Humidity, Pressure), Wi-Fi RSSI, uptime, and countdown to next transmission.
  * Built-in `/config` page to set all parameters via browser (saved permanently in `LittleFS`).
  * **Fallback Hotspot Mode:** Automatically creates an `APRS-WX-Setup` Wi-Fi access point if no known network is found.
* **Smart Telegram Alerts (HTTPS):**
  * **Frost Alert:** Notifies you when the temperature drops below a configurable threshold (with hysteresis to prevent spam).
  * **Sensor Health Monitoring:** Alerts you if the BME280 disconnects or sends invalid readings, and notifies you upon recovery.
* **Network & Maintenance:** Optional Static IP configuration, NTP time synchronization, manual "Send Now" button, scheduled Auto-Restart, and wireless OTA firmware updates.
* **Bilingual Interface & Alerts (v3.9):** Independent language selection (English / Greek) for both the **Web Dashboard/Config Portal** and **Telegram Notifications**.
* **Flexible Telemetry Control:** Independent toggles to enable or disable **APRS-IS** and **CWOP** transmissions separately (supports CWOP-only mode).
* **Automatic Config Migration:** Seamless upgrade from older firmware versions (`v3.4` – `v3.8`) without losing saved LittleFS settings.



## 🛠️ Hardware Required
* ESP8266 Board (e.g., NodeMCU or Wemos D1 Mini)
* BME280 Environmental Sensor (I2C - supports both `0x76` and `0x77` addresses)
* Jumper wires & 5V Power Supply

## 🔌 Wiring (I2C)

| BME280 Pin | ESP8266 Pin |
| :--- | :--- |
| VCC | 3.3V |
| GND | GND |
| SCL | D1 (GPIO 5) |
| SDA | D2 (GPIO 4) |

## 📚 Libraries Needed
Install the following libraries via the Arduino IDE Library Manager:
* `Adafruit BME280 Library`
* `Adafruit Unified Sensor`

*(All other required libraries—`ESP8266WiFi`, `WiFiClientSecure`, `ESP8266WebServer`, `ArduinoOTA`, `Wire`, `time`, and `LittleFS`—are built into the ESP8266 board core).*

## 🚀 Setup & First Boot
1. In Arduino IDE **Boards Manager**, install **ESP8266 version `3.0.2`**.
2. Flash the `.ino` sketch to your ESP8266 via USB (make sure to select a **LittleFS** flash size partition in Arduino IDE, e.g., `4MB (FS:2MB OTA:~1019KB)`).
3. On first boot, the ESP8266 will start in Hotspot Mode:
   * Connect to the Wi-Fi network **`APRS-WX-Setup`** (Password: `12345678`).
   * Open your browser and go to **`http://192.168.4.1`**.
4. Click **⚙️ Ρυθμίσεις (Settings)** to configure your Wi-Fi, Static IP, APRS Callsign/Passcode, Coordinates, CWOP ID, Telegram Bot Token/Chat ID, and sensor offsets.
5. Click **Save & Restart**. Future firmware updates can be uploaded wirelessly via **ArduinoOTA**.

---

# 📡 Μετεωρολογικός Σταθμός ESP8266 APRS / CWOP με BME280 & Ειδοποιήσεις Telegram

Ένας πλήρης μετεωρολογικός σταθμός Wi-Fi βασισμένος στον μικροελεγκτή **ESP8266** και τον αισθητήρα **BME280**. Αποστέλλει αυτόματα μετεωρολογικά δεδομένα στα δίκτυα **APRS-IS** και **CWOP**, διαθέτει ενσωματωμένο Web Dashboard (dark-mode) για εύκολη παραμετροποίηση μέσω browser (`LittleFS`), υποστηρίζει Static IP & ασύρματες αναβαθμίσεις OTA, και στέλνει ειδοποιήσεις σε πραγματικό χρόνο μέσω Telegram για παγετό ή βλάβη του αισθητήρα.

## 📖 Εγχειρίδια Χρήσης (PDF)

## 📖 Εγχειρίδια Χρήσης (PDF)

- 🇬🇷 [Οδηγός Εγκατάστασης & Λειτουργίας (Ελληνικά - PDF)](https://github.com/kostasa50/ESP8266-BME280-APRS-WX/blob/main/ESP8266_APRS_CWOP_Manual%20v.3.9.pdf)
- 🇬🇧 [Installation & User Manual (English - PDF)](https://github.com/kostasa50/ESP8266-BME280-APRS-WX/blob/main/ESP8266_APRS_CWOP_Manual_EN%20v.3.9.pdf)


## ✨ Βασικά Χαρακτηριστικά
* **Τηλεμετρία APRS-IS & CWOP:** Μορφοποιεί και στέλνει τυπικά πακέτα καιρού APRS (`euro.aprs2.net` & `cwop.aprs.net`) σε προσαρμόσιμα χρονικά διαστήματα.
* **Web Dashboard & Πύλη Ρυθμίσεων:**
  * Ζωντανές ενδείξεις (Θερμοκρασία, Υγρασία, Βαρομετρική Πίεση), σήμα Wi-Fi (RSSI), χρόνος λειτουργίας (uptime) και αντίστροφη μέτρηση μέχρι την επόμενη αποστολή.
  * Ενσωματωμένη σελίδα `/config` για ρύθμιση όλων των παραμέτρων από τον browser (αποθηκεύονται μόνιμα στο `LittleFS`).
  * **Λειτουργία Hotspot (Fallback Mode):** Δημιουργεί αυτόματα ένα σημείο πρόσβασης Wi-Fi με όνομα `APRS-WX-Setup` αν δεν βρεθεί αποθηκευμένο δίκτυο.
* **Έξυπνες Ειδοποιήσεις Telegram (HTTPS):**
  * **Ειδοποίηση Παγετού:** Σας ειδοποιεί όταν η θερμοκρασία πέσει κάτω από το καθορισμένο όριο (με υστέρηση για αποφυγή συνεχόμενων μηνυμάτων).
  * **Έλεγχος Υγείας Αισθητήρα:** Σας ειδοποιεί αν αποσυνδεθεί ο BME280 ή στείλει μη έγκυρες μετρήσεις, καθώς και μόλις επανέλθει.
* **Δίκτυο & Συντήρηση:** Προαιρετική ρύθμιση Static IP, συγχρονισμός ώρας NTP, κουμπί άμεσης αποστολής ("Send Now"), προγραμματισμένο Auto-Restart και ασύρματες αναβαθμίσεις firmware μέσω OTA.
* **Δίγλωσσο Περιβάλλον & Ειδοποιήσεις (v3.9):** Ξεχωριστή επιλογή γλώσσας (Ελληνικά / English) για το **Web Dashboard** και τις **ειδοποιήσεις Telegram**.
* **Ανεξάρτητος Έλεγχος Τηλεμετρίας:** Ξεχωριστοί διακόπτες ενεργοποίησης/απενεργοποίησης για **APRS-IS** και **CWOP** (υποστηρίζει λειτουργία αποκλειστικά ως CWOP).
* **Αυτόματη Μεταφορά Ρυθμίσεων (Migration):** Αυτόματη αναβάθμιση των αποθηκευμένων ρυθμίσεων στο `LittleFS` από παλαιότερες εκδόσεις (`v3.4` – `v3.8`) χωρίς απώλεια δεδομένων.



## 🛠️ Απαιτούμενο Υλικό (Hardware)
* Πλακέτα ESP8266 (π.χ. NodeMCU ή Wemos D1 Mini)
* Αισθητήρας Περιβάλλοντος BME280 (I2C - υποστηρίζει τις διευθύνσεις `0x76` και `0x77`)
* Καλώδια σύνδεσης (Jumper wires) & Τροφοδοτικό 5V

## 🔌 Συνδεσμολογία (I2C)

| BME280 Pin | ESP8266 Pin |
| :--- | :--- |
| VCC | 3.3V |
| GND | GND |
| SCL | D1 (GPIO 5) |
| SDA | D2 (GPIO 4) |

## 📚 Απαιτούμενες Βιβλιοθήκες
Εγκαταστήστε τις παρακάτω βιβλιοθήκες μέσω του Library Manager του Arduino IDE:
* `Adafruit BME280 Library`
* `Adafruit Unified Sensor`

*(Όλες οι υπόλοιπες βιβλιοθήκες — `ESP8266WiFi`, `WiFiClientSecure`, `ESP8266WebServer`, `ArduinoOTA`, `Wire`, `time` και `LittleFS` — περιλαμβάνονται ήδη στον πυρήνα του ESP8266).*

## 🚀 Εγκατάσταση & Πρώτη Εκκίνηση
1. Στο **Boards Manager** του Arduino IDE, εγκαταστήστε την έκδοση **ESP8266 `3.0.2`**.
2. Περάστε τον κώδικα (`.ino`) στο ESP8266 μέσω USB (βεβαιωθείτε ότι έχετε επιλέξει partition με **LittleFS** στο Arduino IDE, π.χ. `4MB (FS:2MB OTA:~1019KB)`).
3. Στην πρώτη εκκίνηση, το ESP8266 θα ξεκινήσει σε λειτουργία Hotspot:
   * Συνδεθείτε στο δίκτυο Wi-Fi **`APRS-WX-Setup`** (Κωδικός: `12345678`).
   * Ανοίξτε τον browser σας και πληκτρολογήστε **`http://192.168.4.1`**.
4. Πατήστε **⚙️ Ρυθμίσεις** για να ρυθμίσετε το Wi-Fi, Static IP, APRS Callsign/Passcode, Συντεταγμένες, CWOP ID, Telegram Bot Token/Chat ID και τα offsets του αισθητήρα.
5. Πατήστε **Αποθήκευση & Restart**. Οι μελλοντικές αναβαθμίσεις κώδικα μπορούν να γίνονται ασύρματα μέσω **ArduinoOTA**.
