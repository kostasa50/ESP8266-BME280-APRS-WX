#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <ESP8266WebServer.h>
#include <ArduinoOTA.h>
#include <Wire.h>
#include <time.h>
#include <LittleFS.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

#define LEN_SSID 33
#define LEN_PASS 65
#define LEN_CALL 16
#define LEN_APRS 10
#define LEN_COORD 12
#define LEN_TEXT 50
#define LEN_IP 16
#define LEN_TG_TOK 55
#define LEN_TG_ID 20
#define LEN_BUF 8

struct ConfigV34 {
  char ssid[LEN_SSID];
  char password[LEN_PASS];
  char callsign[LEN_CALL];
  char passcode[LEN_APRS];
  char latitude[LEN_COORD];
  char longitude[LEN_COORD];
  char customText[LEN_TEXT];
  float tempOffset;
  float humOffset;
  float presOffset;
  int intervalMinutes;
};

struct ConfigV35 {
  char ssid[LEN_SSID];
  char password[LEN_PASS];
  char callsign[LEN_CALL];
  char passcode[LEN_APRS];
  char latitude[LEN_COORD];
  char longitude[LEN_COORD];
  char customText[LEN_TEXT];
  bool enableText2;
  char customText2[LEN_TEXT];
  bool enableCwop;
  char cwopId[LEN_CALL];
  float tempOffset;
  float humOffset;
  float presOffset;
  int intervalMinutes;
  int autoRestartHours;
};

struct ConfigV37 {
  char ssid[LEN_SSID];
  char password[LEN_PASS];
  char callsign[LEN_CALL];
  char passcode[LEN_APRS];
  char latitude[LEN_COORD];
  char longitude[LEN_COORD];
  char customText[LEN_TEXT];
  bool enableText2;
  char customText2[LEN_TEXT];
  bool enableCwop;
  char cwopId[LEN_CALL];
  float tempOffset;
  float humOffset;
  float presOffset;
  int intervalMinutes;
  int autoRestartHours;
  bool useStaticIp;
  char staticIp[LEN_IP];
  char gateway[LEN_IP];
  char subnet[LEN_IP];
  char dns[LEN_IP];
  bool enableTelegram;
  char tgToken[LEN_TG_TOK];
  char tgChatId[LEN_TG_ID];
  float frostTempAlert;
};

struct ConfigV38 {
  char ssid[LEN_SSID];
  char password[LEN_PASS];
  char callsign[LEN_CALL];
  char passcode[LEN_APRS];
  char latitude[LEN_COORD];
  char longitude[LEN_COORD];
  char customText[LEN_TEXT];
  bool enableText2;
  char customText2[LEN_TEXT];
  bool enableCwop;
  char cwopId[LEN_CALL];
  float tempOffset;
  float humOffset;
  float presOffset;
  int intervalMinutes;
  int autoRestartHours;
  bool useStaticIp;
  char staticIp[LEN_IP];
  char gateway[LEN_IP];
  char subnet[LEN_IP];
  char dns[LEN_IP];
  bool enableTelegram;
  char tgToken[LEN_TG_TOK];
  char tgChatId[LEN_TG_ID];
  float frostTempAlert;
  uint8_t webLang;
  uint8_t tgLang;
};

// ================= ΑΡΧΙΚΕΣ ΡΥΘΜΙΣΕΙΣ (ΠΡΟΕΠΙΛΟΓΕΣ) =================
struct Config {
  char ssid[LEN_SSID]         = "set your SSID";
  char password[LEN_PASS]     = "password";
  bool enableAprs             = true;
  char callsign[LEN_CALL]     = "callsign";
  char passcode[LEN_APRS]     = "aprs pass";
  char latitude[LEN_COORD]    = "latitude";
  char longitude[LEN_COORD]   = "longitude";
  char customText[LEN_TEXT]   = "type your messege";
  bool enableText2            = false;
  char customText2[LEN_TEXT]  = "";
  bool enableCwop             = false;
  char cwopId[LEN_CALL]       = "";
  float tempOffset            = 0.0;
  float humOffset             = 0.0;
  float presOffset            = 0.0;
  int intervalMinutes         = 15;
  int autoRestartHours        = 0;

  // Ρυθμίσεις Static IP
  bool useStaticIp            = false;
  char staticIp[LEN_IP]       = "192.168.2.200";
  char gateway[LEN_IP]        = "192.168.2.1";
  char subnet[LEN_IP]         = "255.255.255.0";
  char dns[LEN_IP]            = "192.168.2.1";

  // Ρυθμίσεις Telegram
  bool enableTelegram         = false;
  char tgToken[LEN_TG_TOK]    = "";
  char tgChatId[LEN_TG_ID]    = "";
  float frostTempAlert        = 2.0;

  // Ρυθμίσεις Γλώσσας (0 = Ελληνικά, 1 = English)
  uint8_t webLang             = 0;
  uint8_t tgLang              = 0;
} cfg;

const char* otaHostname = "Set a name for ota"; 
const char* otaPassword = "ota pass";
// ===================================================================

#define I2C_SDA 4
#define I2C_SCL 5

Adafruit_BME280 bme;
ESP8266WebServer server(80);

uint8_t bmeAddr = 0;
bool sensorFound = false, firstBootSent = false, ntpConfigured = false, apModeActive = false;
bool frostAlertSent = false;
bool sensorAlertSent = false;
int lastSentMinute = -1;
unsigned long lastSensorCheckMillis = 0;
unsigned long lastNtpRetryMillis = 0;

// 0=Αναμονή, 1=Επιτυχής Αποστολή, 2=Timeout Login, 3=Αποτυχία Server, 4=Αναμονή NTP, 5=Ανενεργό/Χωρίς ID
uint8_t aprsStatusCode = 0;
uint8_t cwopStatusCode = 5;
String lastSentTimeStr = "";

unsigned long bootMillis = 0, apModeStartMillis = 0;
const unsigned long AP_REBOOT_TIMEOUT = 300000; 

const char* aprsServer = "euro.aprs2.net";
const int aprsPort = 14580;

const char* cwopServer = "cwop.aprs.net";
const int cwopPort = 14580;

String tr(const __FlashStringHelper* el, const __FlashStringHelper* en) {
  return (cfg.webLang == 1) ? String(en) : String(el);
}

String getStatusText(uint8_t code) {
  switch (code) {
    case 0: return tr(F("Αναμονή..."), F("Waiting..."));
    case 1: return tr(F("Επιτυχής Αποστολή"), F("Sent Successfully"));
    case 2: return F("Timeout Login");
    case 3: return tr(F("Αποτυχία Server"), F("Server Connection Failed"));
    case 4: return tr(F("Αναμονή NTP ώρας"), F("Waiting for NTP Sync"));
    case 5: return tr(F("Ανενεργό / Χωρίς ID"), F("Disabled / No ID"));
    default: return tr(F("Άγνωστο"), F("Unknown"));
  }
}

String getStationName() {
  if (!cfg.enableAprs && cfg.enableCwop && strlen(cfg.cwopId) >= 3) {
    return String(cfg.cwopId);
  }
  return String(cfg.callsign);
}

void saveConfig() {
  File f = LittleFS.open("/config.dat", "w");
  if (f) { f.write((uint8_t*)&cfg, sizeof(cfg)); f.close(); }
}

void loadConfig() {
  if (LittleFS.exists("/config.dat")) {
    File f = LittleFS.open("/config.dat", "r");
    if (f) {
      if (f.size() == sizeof(cfg)) {
        f.read((uint8_t*)&cfg, sizeof(cfg));
        f.close();
        return;
      } else if (f.size() == sizeof(ConfigV38)) {
        ConfigV38 old;
        f.read((uint8_t*)&old, sizeof(old));
        f.close();
        memcpy(cfg.ssid, old.ssid, LEN_SSID);
        memcpy(cfg.password, old.password, LEN_PASS);
        cfg.enableAprs = true;
        memcpy(cfg.callsign, old.callsign, LEN_CALL);
        memcpy(cfg.passcode, old.passcode, LEN_APRS);
        memcpy(cfg.latitude, old.latitude, LEN_COORD);
        memcpy(cfg.longitude, old.longitude, LEN_COORD);
        memcpy(cfg.customText, old.customText, LEN_TEXT);
        cfg.enableText2 = old.enableText2;
        memcpy(cfg.customText2, old.customText2, LEN_TEXT);
        cfg.enableCwop = old.enableCwop;
        memcpy(cfg.cwopId, old.cwopId, LEN_CALL);
        cfg.tempOffset = old.tempOffset;
        cfg.humOffset = old.humOffset;
        cfg.presOffset = old.presOffset;
        cfg.intervalMinutes = old.intervalMinutes;
        cfg.autoRestartHours = old.autoRestartHours;
        cfg.useStaticIp = old.useStaticIp;
        memcpy(cfg.staticIp, old.staticIp, LEN_IP);
        memcpy(cfg.gateway, old.gateway, LEN_IP);
        memcpy(cfg.subnet, old.subnet, LEN_IP);
        memcpy(cfg.dns, old.dns, LEN_IP);
        cfg.enableTelegram = old.enableTelegram;
        memcpy(cfg.tgToken, old.tgToken, LEN_TG_TOK);
        memcpy(cfg.tgChatId, old.tgChatId, LEN_TG_ID);
        cfg.frostTempAlert = old.frostTempAlert;
        cfg.webLang = old.webLang;
        cfg.tgLang = old.tgLang;
        saveConfig();
        return;
      } else if (f.size() == sizeof(ConfigV37)) {
        ConfigV37 old;
        f.read((uint8_t*)&old, sizeof(old));
        f.close();
        memcpy(cfg.ssid, old.ssid, LEN_SSID);
        memcpy(cfg.password, old.password, LEN_PASS);
        cfg.enableAprs = true;
        memcpy(cfg.callsign, old.callsign, LEN_CALL);
        memcpy(cfg.passcode, old.passcode, LEN_APRS);
        memcpy(cfg.latitude, old.latitude, LEN_COORD);
        memcpy(cfg.longitude, old.longitude, LEN_COORD);
        memcpy(cfg.customText, old.customText, LEN_TEXT);
        cfg.enableText2 = old.enableText2;
        memcpy(cfg.customText2, old.customText2, LEN_TEXT);
        cfg.enableCwop = old.enableCwop;
        memcpy(cfg.cwopId, old.cwopId, LEN_CALL);
        cfg.tempOffset = old.tempOffset;
        cfg.humOffset = old.humOffset;
        cfg.presOffset = old.presOffset;
        cfg.intervalMinutes = old.intervalMinutes;
        cfg.autoRestartHours = old.autoRestartHours;
        cfg.useStaticIp = old.useStaticIp;
        memcpy(cfg.staticIp, old.staticIp, LEN_IP);
        memcpy(cfg.gateway, old.gateway, LEN_IP);
        memcpy(cfg.subnet, old.subnet, LEN_IP);
        memcpy(cfg.dns, old.dns, LEN_IP);
        cfg.enableTelegram = old.enableTelegram;
        memcpy(cfg.tgToken, old.tgToken, LEN_TG_TOK);
        memcpy(cfg.tgChatId, old.tgChatId, LEN_TG_ID);
        cfg.frostTempAlert = old.frostTempAlert;
        saveConfig();
        return;
      } else if (f.size() == sizeof(ConfigV35)) {
        ConfigV35 old;
        f.read((uint8_t*)&old, sizeof(old));
        f.close();
        memcpy(cfg.ssid, old.ssid, LEN_SSID);
        memcpy(cfg.password, old.password, LEN_PASS);
        cfg.enableAprs = true;
        memcpy(cfg.callsign, old.callsign, LEN_CALL);
        memcpy(cfg.passcode, old.passcode, LEN_APRS);
        memcpy(cfg.latitude, old.latitude, LEN_COORD);
        memcpy(cfg.longitude, old.longitude, LEN_COORD);
        memcpy(cfg.customText, old.customText, LEN_TEXT);
        cfg.enableText2 = old.enableText2;
        memcpy(cfg.customText2, old.customText2, LEN_TEXT);
        cfg.enableCwop = old.enableCwop;
        memcpy(cfg.cwopId, old.cwopId, LEN_CALL);
        cfg.tempOffset = old.tempOffset;
        cfg.humOffset = old.humOffset;
        cfg.presOffset = old.presOffset;
        cfg.intervalMinutes = old.intervalMinutes;
        cfg.autoRestartHours = old.autoRestartHours;
        saveConfig();
        return;
      } else if (f.size() == sizeof(ConfigV34)) {
        ConfigV34 old;
        f.read((uint8_t*)&old, sizeof(old));
        f.close();
        memcpy(cfg.ssid, old.ssid, LEN_SSID);
        memcpy(cfg.password, old.password, LEN_PASS);
        cfg.enableAprs = true;
        memcpy(cfg.callsign, old.callsign, LEN_CALL);
        memcpy(cfg.passcode, old.passcode, LEN_APRS);
        memcpy(cfg.latitude, old.latitude, LEN_COORD);
        memcpy(cfg.longitude, old.longitude, LEN_COORD);
        memcpy(cfg.customText, old.customText, LEN_TEXT);
        cfg.tempOffset = old.tempOffset;
        cfg.humOffset = old.humOffset;
        cfg.presOffset = old.presOffset;
        cfg.intervalMinutes = old.intervalMinutes;
        saveConfig();
        return;
      }
      f.close();
    }
  }
  saveConfig();
}

String twoDigits(int n) { return (n < 10) ? "0" + String(n) : String(n); }

String htmlEscape(const char* str) {
  String s = String(str);
  s.replace("&", "&amp;");
  s.replace("'", "&#39;");
  s.replace("\"", "&quot;");
  s.replace("<", "&lt;");
  s.replace(">", "&gt;");
  return s;
}

String urlEncode(String str) {
  String encoded = "";
  encoded.reserve(str.length() * 2);
  char c, code0, code1;
  for (unsigned int i = 0; i < str.length(); i++) {
    c = str.charAt(i);
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += c;
    } else if (c == ' ') {
      encoded += "%20";
    } else {
      code1 = (c & 0xf) + '0';
      if ((c & 0xf) > 9) code1 = (c & 0xf) - 10 + 'A';
      c = (c >> 4) & 0xf;
      code0 = c + '0';
      if (c > 9) code0 = c - 10 + 'A';
      encoded += '%';
      encoded += code0;
      encoded += code1;
    }
  }
  return encoded;
}

bool isBmeConnected() {
  if (!sensorFound || bmeAddr == 0) return false;
  Wire.beginTransmission(bmeAddr);
  return (Wire.endTransmission() == 0);
}

void sendTelegramMessage(String msg) {
  if (!cfg.enableTelegram || strlen(cfg.tgToken) < 15 || strlen(cfg.tgChatId) < 3) return;
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();
  client.setBufferSizes(2048, 512);
  client.setTimeout(5000);

  if (client.connect("api.telegram.org", 443)) {
    String url = "/bot" + String(cfg.tgToken) + "/sendMessage?chat_id=" + String(cfg.tgChatId) + "&text=" + urlEncode(msg);
    client.print("GET " + url + " HTTP/1.1\r\n" +
                 "Host: api.telegram.org\r\n" +
                 "Connection: close\r\n\r\n");
    unsigned long to = millis();
    while (client.connected() && !client.available()) {
      if (millis() - to > 4000) break;
      ArduinoOTA.handle();
      yield();
    }
    while (client.available()) client.read();
    client.stop();
  }
}

void checkAlerts() {
  if (!cfg.enableTelegram) return;
  bool en = (cfg.tgLang == 1);
  String stName = getStationName();

  if (!sensorFound) {
    if (!sensorAlertSent) {
      String msg = en
        ? String(F("⚠️ [")) + stName + F("] WARNING: BME280 sensor not detected at startup!")
        : String(F("⚠️ [")) + stName + F("] ΠΡΟΣΟΧΗ: Δεν εντοπίστηκε αισθητήρας BME280 κατά την εκκίνηση!");
      sendTelegramMessage(msg);
      sensorAlertSent = true;
    }
    return;
  }

  if (!isBmeConnected()) {
    if (!sensorAlertSent) {
      String msg = en
        ? String(F("⚠️ [")) + stName + F("] ERROR: Lost I2C communication with BME280 sensor!")
        : String(F("⚠️ [")) + stName + F("] ΣΦΑΛΜΑ: Απώλεια επικοινωνίας I2C με τον αισθητήρα BME280!");
      sendTelegramMessage(msg);
      sensorAlertSent = true;
    }
    return;
  }

  float t = bme.readTemperature() + cfg.tempOffset;
  if (isnan(t) || t < -60.0 || t > 85.0) {
    if (!sensorAlertSent) {
      String msg = en
        ? String(F("⚠️ [")) + stName + F("] ERROR: BME280 sensor is sending invalid readings!")
        : String(F("⚠️ [")) + stName + F("] ΣΦΑΛΜΑ: Ο αισθητήρας BME280 στέλνει μη έγκυρες μετρήσεις!");
      sendTelegramMessage(msg);
      sensorAlertSent = true;
    }
    return;
  } else if (sensorAlertSent) {
    bme.begin(bmeAddr, &Wire);
    t = bme.readTemperature() + cfg.tempOffset;
    String msg = en
      ? String(F("✅ [")) + stName + F("] RECOVERY: BME280 sensor is back online (") + String(t, 1) + F(" °C).")
      : String(F("✅ [")) + stName + F("] ΕΠΑΝΑΦΟΡΑ: Ο αισθητήρας BME280 λειτουργεί ξανά (") + String(t, 1) + F(" °C).");
    sendTelegramMessage(msg);
    sensorAlertSent = false;
  }

  if (t <= cfg.frostTempAlert && !frostAlertSent) {
    String msg = en
      ? String(F("❄️ [")) + stName + F("] FROST ALERT: Temperature dropped to ") + String(t, 1) + F(" °C (Threshold: ") + String(cfg.frostTempAlert, 1) + F(" °C).")
      : String(F("❄️ [")) + stName + F("] ΕΙΔΟΠΟΙΗΣΗ ΠΑΓΕΤΟΥ: Η θερμοκρασία έπεσε στους ") + String(t, 1) + F(" °C (Όριο: ") + String(cfg.frostTempAlert, 1) + F(" °C).");
    sendTelegramMessage(msg);
    frostAlertSent = true;
  } else if (t >= (cfg.frostTempAlert + 1.5) && frostAlertSent) {
    frostAlertSent = false;
  }
}

void safeRestart(unsigned long waitMs) {
  unsigned long start = millis();
  while (millis() - start < waitMs) {
    server.handleClient();
    ArduinoOTA.handle();
    delay(10);
  }
  ESP.restart();
}

String buildAprsWx(float tempC, float hum, float presHpa) {
  int tempF = round((tempC * 1.8) + 32.0);
  char tBuf[LEN_BUF], hBuf[LEN_BUF], pBuf[LEN_BUF];
  if (tempF < 0) snprintf(tBuf, sizeof(tBuf), "-%02d", abs(tempF));
  else snprintf(tBuf, sizeof(tBuf), "%03d", tempF);
  int hInt = round(hum); if (hInt >= 100) hInt = 0;
  snprintf(hBuf, sizeof(hBuf), "%02d", hInt);
  snprintf(pBuf, sizeof(pBuf), "%05d", (int)round(presHpa * 10.0));
  return ".../...g...t" + String(tBuf) + "r...p...P...h" + String(hBuf) + "b" + String(pBuf);
}

void sendCwopPacket(String aprsTs, String cwopTs, String wxPayload, String fullComment) {
  if (!cfg.enableCwop || strlen(cfg.cwopId) < 3) {
    cwopStatusCode = 5;
    return;
  }
  WiFiClient client;
  client.setTimeout(5000);
  if (client.connect(cwopServer, cwopPort)) {
    delay(300);
    while (client.available()) client.read();
    client.print("user " + String(cfg.cwopId) + " pass -1 vers ESP8266-WX 3.9\r\n");
    unsigned long to = millis();
    while (client.available() == 0) {
      if (millis() - to > 5000) { cwopStatusCode = 2; client.stop(); return; }
      ArduinoOTA.handle();
      yield();
    }
    while (client.available()) client.readStringUntil('\n');
    client.print(String(cfg.cwopId) + ">APRS,TCPIP*:@" + cwopTs + "z" + String(cfg.latitude) + "/" + String(cfg.longitude) + "_" + wxPayload + fullComment + "\r\n");
    cwopStatusCode = 1;
    if (!cfg.enableAprs) {
      lastSentTimeStr = aprsTs.substring(0,2) + ":" + aprsTs.substring(2,4) + ":" + aprsTs.substring(4,6) + " UTC";
    }
    client.flush(); delay(200);
    while (client.available()) client.read();
    client.stop();
  } else {
    cwopStatusCode = 3;
  }
}

void sendAllPackets(String aprsTs, String cwopTs) {
  String wxPayload = "";
  String note = " [RSSI:" + String(WiFi.RSSI()) + "dBm]";
  
  String fullComment = String(cfg.customText);
  if (cfg.enableText2 && strlen(cfg.customText2) > 0) {
    fullComment += " | " + String(cfg.customText2);
  }

  if (isBmeConnected()) {
    float t = bme.readTemperature() + cfg.tempOffset;
    float h = constrain(bme.readHumidity() + cfg.humOffset, 0.0, 100.0);
    float p = (bme.readPressure() / 100.0F) + cfg.presOffset;
    if (!isnan(t) && !isnan(h) && !isnan(p)) wxPayload = buildAprsWx(t, h, p);
  }
  
  if (cfg.enableAprs) {
    if (strlen(cfg.callsign) < 3 || strlen(cfg.passcode) < 1) {
      aprsStatusCode = 5;
    } else {
      WiFiClient client;
      client.setTimeout(5000);
      if (client.connect(aprsServer, aprsPort)) {
        delay(300);
        while (client.available()) client.read();
        client.print("user " + String(cfg.callsign) + " pass " + String(cfg.passcode) + " vers ESP8266-WX 3.9\r\n");
        unsigned long to = millis();
        bool loggedIn = true;
        while (client.available() == 0) {
          if (millis() - to > 5000) { aprsStatusCode = 2; loggedIn = false; break; }
          ArduinoOTA.handle();
          yield();
        }
        if (loggedIn) {
          while (client.available()) client.readStringUntil('\n');
          client.print(String(cfg.callsign) + ">APRS,TCPIP*:@" + aprsTs + "z" + String(cfg.latitude) + "/" + String(cfg.longitude) + "_" + wxPayload + fullComment + note + "\r\n");
          lastSentTimeStr = aprsTs.substring(0,2) + ":" + aprsTs.substring(2,4) + ":" + aprsTs.substring(4,6) + " UTC";
          aprsStatusCode = 1;
          client.flush(); delay(200);
          while (client.available()) client.read();
        }
        client.stop();
      } else {
        aprsStatusCode = 3;
      }
    }
  } else {
    aprsStatusCode = 5;
  }

  if (cfg.enableCwop) {
    sendCwopPacket(aprsTs, cwopTs, wxPayload, fullComment);
  } else {
    cwopStatusCode = 5;
  }
}

void handleRoot() {
  float temp = 0.0, hum = 0.0, pres = 0.0;
  bool validRead = false;
  if (isBmeConnected()) {
    temp = bme.readTemperature() + cfg.tempOffset;
    hum  = constrain(bme.readHumidity() + cfg.humOffset, 0.0, 100.0);
    pres = (bme.readPressure() / 100.0F) + cfg.presOffset;
    if (!isnan(temp) && !isnan(hum) && !isnan(pres)) validRead = true;
  }
  unsigned long upSec = (millis() - bootMillis) / 1000;
  time_t now = time(nullptr);
  struct tm* ti = gmtime(&now);
  String cdStr = tr(F("Αναμονή συγχρονισμού ώρας..."), F("Waiting for time sync..."));
  if (ti->tm_year + 1900 >= 2025) {
    int mLeft = cfg.intervalMinutes - (ti->tm_min % cfg.intervalMinutes) - 1;
    int sLeft = 60 - ti->tm_sec;
    if (sLeft == 60) { sLeft = 0; mLeft++; }
    cdStr = (cfg.webLang == 1)
      ? String(mLeft) + F(" min ") + String(sLeft) + F(" sec")
      : String(mLeft) + F(" λεπτά και ") + String(sLeft) + F(" δευτ.");
  }

  String sentDisp = (lastSentTimeStr.length() > 0)
    ? lastSentTimeStr
    : tr(F("Δεν έχει σταλεί ακόμα"), F("Not sent yet"));

  String stName = getStationName();

  String h;
  h.reserve(4200);
  h = F("<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>");
  if (!apModeActive) h += F("<meta http-equiv='refresh' content='10'>");
  h += F("<title>");
  h += htmlEscape(stName.c_str());
  h += F("</title><style>body{font-family:Arial;background:#121212;color:#e0e0e0;margin:20px;text-align:center;}");
  h += F(".card{background:#1e1e1e;max-width:420px;margin:auto;padding:20px;border-radius:12px;}.row{display:flex;justify-content:space-between;padding:10px 0;border-bottom:1px solid #333;}");
  h += F(".val{font-weight:bold;color:#81c784;}.warn{background:#b71c1c;color:#fff;padding:10px;border-radius:6px;margin-bottom:15px;font-size:14px;}");
  h += F(".btn-grp{display:flex;gap:8px;justify-content:center;margin-top:16px;flex-wrap:wrap;}");
  h += F(".btn{padding:10px 14px;background:#0288d1;color:#fff;text-decoration:none;border-radius:6px;font-weight:bold;border:none;cursor:pointer;font-size:14px;}");
  h += F(".btn-send{background:#388e3c;}.btn-reb{background:#d32f2f;}</style></head><body>");
  h += F("<div class='card'><h2 style='color:#4fc3f7;margin-top:0'>📡 ");
  h += tr(F("Σταθμός "), F("Station "));
  h += htmlEscape(stName.c_str());
  h += F("</h2>");

  if (apModeActive) {
    unsigned long el = millis() - apModeStartMillis;
    unsigned long sReb = (el < AP_REBOOT_TIMEOUT) ? ((AP_REBOOT_TIMEOUT - el) / 1000) : 0;
    h += F("<div class='warn'>⚠️ <b>Hotspot Mode</b><br>");
    h += (cfg.webLang == 1)
      ? String(F("Wi-Fi not found. Click 'Settings' or wait ")) + String(sReb) + F(" sec.")
      : String(F("Δεν βρέθηκε Wi-Fi. Πατήστε «Ρυθμίσεις» ή περιμένετε ")) + String(sReb) + F(" δευτ.");
    h += F("</div>");
  }
  if (validRead) {
    h += F("<div class='row'><span>🌡️ ") + tr(F("Θερμοκρασία:"), F("Temperature:")) + F("</span><span class='val'>") + String(temp, 1) + F(" °C</span></div>");
    h += F("<div class='row'><span>💧 ") + tr(F("Υγρασία:"), F("Humidity:")) + F("</span><span class='val'>") + String(hum, 0) + F(" %</span></div>");
    h += F("<div class='row'><span>⏲️ ") + tr(F("Βαρομετρικό:"), F("Pressure:")) + F("</span><span class='val'>") + String(pres, 1) + F(" hPa</span></div>");
  } else {
    h += F("<div class='row'><span>⚠️ BME280:</span><span style='color:#e57373'>") + tr(F("Σφάλμα / Δεν βρέθηκε"), F("Error / Not Found")) + F("</span></div>");
  }
  if (!apModeActive) {
    h += F("<div class='row'><span>⏱️ ") + tr(F("Επόμενη αποστολή:"), F("Next packet in:")) + F("</span><span class='val'>") + cdStr + F("</span></div>");
    h += F("<div class='row'><span>📤 ") + tr(F("Τελευταία (UTC):"), F("Last Sent (UTC):")) + F("</span><span>") + sentDisp + F("</span></div>");
    if (cfg.enableAprs) {
      h += F("<div class='row'><span>✅ ") + tr(F("Κατάσταση APRS:"), F("APRS Status:")) + F("</span><span>") + getStatusText(aprsStatusCode) + F("</span></div>");
    }
    if (cfg.enableCwop) {
      h += F("<div class='row'><span>🌐 ") + tr(F("Κατάσταση CWOP:"), F("CWOP Status:")) + F("</span><span>") + getStatusText(cwopStatusCode) + F("</span></div>");
    }
    if (!cfg.enableAprs && !cfg.enableCwop) {
      h += F("<div class='row'><span>⚠️ ") + tr(F("Αποστολή:"), F("Telemetry:")) + F("</span><span style='color:#ffb74d'>") + tr(F("APRS & CWOP Ανενεργά"), F("APRS & CWOP Disabled")) + F("</span></div>");
    }
    h += F("<div class='row'><span>📶 ") + tr(F("Σήμα Wi-Fi:"), F("Wi-Fi Signal:")) + F("</span><span>") + String(WiFi.RSSI()) + F(" dBm (") + WiFi.localIP().toString() + F(")</span></div>");
  }
  String dUnit = tr(F("μ "), F("d "));
  String hUnit = tr(F("ω "), F("h "));
  String mUnit = tr(F("λ"), F("m"));
  h += F("<div class='row'><span>🔌 ") + tr(F("Λειτουργία:"), F("Uptime:")) + F("</span><span>") + String(upSec/86400) + dUnit + String((upSec%86400)/3600) + hUnit + String((upSec%3600)/60) + mUnit + F("</span></div>");
  
  if (cfg.autoRestartHours > 0) {
    unsigned long totalTargetSec = (unsigned long)cfg.autoRestartHours * 3600UL;
    unsigned long remSec = (upSec < totalTargetSec) ? (totalTargetSec - upSec) : 0;
    h += F("<div class='row'><span>🔄 ") + tr(F("Auto-Restart σε:"), F("Auto-Restart in:")) + F("</span><span>") + String(remSec/3600) + hUnit + String((remSec%3600)/60) + mUnit + F("</span></div>");
  }

  h += F("<div class='btn-grp'>");
  if (!apModeActive && (cfg.enableAprs || cfg.enableCwop)) {
    h += F("<form action='/sendnow' method='POST' style='margin:0;'><button type='submit' class='btn btn-send'>📤 Send Now</button></form>");
  }
  h += F("<a href='/config' class='btn'>⚙️ ") + tr(F("Ρυθμίσεις"), F("Settings")) + F("</a>");
  h += F("<form action='/reboot' method='POST' style='margin:0;' onsubmit=\"return confirm('") + tr(F("Να γίνει επανεκκίνηση του σταθμού;"), F("Restart the weather station?")) + F("');\">");
  h += F("<button type='submit' class='btn btn-reb'>🔄 Reboot</button></form></div>");
  h += F("</div></body></html>");
  server.send(200, "text/html", h);
}

void handleSendNow() {
  if (!apModeActive && WiFi.status() == WL_CONNECTED) {
    time_t now = time(nullptr);
    struct tm* ti = gmtime(&now);
    int waitNtp = 0;
    while ((ti->tm_year + 1900 < 2025) && waitNtp < 20) {
      delay(100);
      now = time(nullptr);
      ti = gmtime(&now);
      waitNtp++;
    }
    if (ti->tm_year + 1900 >= 2025) {
      String aprsTs = twoDigits(ti->tm_hour) + twoDigits(ti->tm_min) + twoDigits(ti->tm_sec);
      String cwopTs = twoDigits(ti->tm_mday) + twoDigits(ti->tm_hour) + twoDigits(ti->tm_min);
      sendAllPackets(aprsTs, cwopTs);
    } else {
      aprsStatusCode = 4;
      cwopStatusCode = 4;
    }
  }
  server.sendHeader("Location", "/");
  server.send(303);
}

void handleReboot() {
  String msg = String(F("<html><head><meta charset='UTF-8'><meta http-equiv='refresh' content='6;url=/'></head><body style='background:#121212;color:#ffb74d;text-align:center;font-family:Arial;margin-top:50px'><h2>🔄 "))
             + tr(F("Επανεκκίνηση συσκευής..."), F("Restarting device..."))
             + F("</h2><p>")
             + tr(F("Αναμονή επανασύνδεσης..."), F("Waiting to reconnect..."))
             + F("</p></body></html>");
  server.send(200, "text/html", msg);
  safeRestart(1000);
}

void handleConfig() {
  String h;
  h.reserve(7800);
  h = F("<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>");
  h += F("<style>body{font-family:Arial;background:#121212;color:#e0e0e0;margin:20px;}.card{background:#1e1e1e;max-width:420px;margin:auto;padding:20px;border-radius:12px;}");
  h += F("label{display:block;margin-top:10px;font-size:14px;color:#bbb;}input[type=text],input[type=password],input[type=number],select{width:100%;padding:8px;margin-top:4px;border-radius:5px;border:1px solid #444;background:#2c2c2c;color:#fff;box-sizing:border-box;}");
  h += F(".chk-row{display:flex;align-items:center;margin-top:16px;background:#252525;padding:8px;border-radius:5px;}.chk-row input{width:auto;margin-right:10px;transform:scale(1.2);}.chk-row label{margin:0;color:#4fc3f7;font-weight:bold;}");
  h += F(".btn{width:100%;padding:12px;margin-top:20px;background:#4caf50;color:#fff;border:none;border-radius:6px;font-size:16px;font-weight:bold;cursor:pointer;}</style></head><body>");
  h += F("<div class='card'><h2 style='color:#4fc3f7;text-align:center'>⚙️ ") + tr(F("Ρυθμίσεις"), F("Settings")) + F("</h2><form action='/save' method='POST'>");

  // Επιλογές Γλώσσας
  h += F("<label>🌐 ") + tr(F("Γλώσσα Web Interface:"), F("Web Interface Language:")) + F("</label><select name='wlang'>");
  h += F("<option value='0'") + String(cfg.webLang == 0 ? F(" selected") : F("")) + F(">Ελληνικά (Greek)</option>");
  h += F("<option value='1'") + String(cfg.webLang == 1 ? F(" selected") : F("")) + F(">English</option></select>");

  h += F("<label>💬 ") + tr(F("Γλώσσα Ειδοποιήσεων Telegram:"), F("Telegram Alerts Language:")) + F("</label><select name='tlang'>");
  h += F("<option value='0'") + String(cfg.tgLang == 0 ? F(" selected") : F("")) + F(">Ελληνικά (Greek)</option>");
  h += F("<option value='1'") + String(cfg.tgLang == 1 ? F(" selected") : F("")) + F(">English</option></select>");

  // Wi-Fi
  h += F("<label>Wi-Fi (SSID):</label><input type='text' name='ssid' value='") + htmlEscape(cfg.ssid) + F("' maxlength='32' required>");
  h += F("<label>") + tr(F("Κωδικός Wi-Fi:"), F("Wi-Fi Password:")) + F("</label><input type='password' name='pass' value='") + htmlEscape(cfg.password) + F("' maxlength='64'>");

  // Static IP
  h += F("<div class='chk-row'><input type='checkbox' id='use_sip' name='use_sip' value='1'") + String(cfg.useStaticIp ? F(" checked") : F("")) + F("><label for='use_sip'>") + tr(F("Χρήση Σταθερής IP (Static IP)"), F("Use Static IP")) + F("</label></div>");
  h += F("<label>Static IP:</label><input type='text' name='sip' value='") + htmlEscape(cfg.staticIp) + F("' maxlength='15' placeholder='192.168.2.200'>");
  h += F("<label>Gateway (Router IP):</label><input type='text' name='gw' value='") + htmlEscape(cfg.gateway) + F("' maxlength='15' placeholder='192.168.2.1'>");
  h += F("<label>Subnet Mask:</label><input type='text' name='sub' value='") + htmlEscape(cfg.subnet) + F("' maxlength='15' placeholder='255.255.255.0'>");
  h += F("<label>DNS Server:</label><input type='text' name='dns' value='") + htmlEscape(cfg.dns) + F("' maxlength='15' placeholder='192.168.2.1'>");

  // APRS
  h += F("<div class='chk-row'><input type='checkbox' id='en_aprs' name='en_aprs' value='1'") + String(cfg.enableAprs ? F(" checked") : F("")) + F("><label for='en_aprs'>") + tr(F("Αποστολή δεδομένων στο APRS-IS"), F("Send Data to APRS-IS")) + F("</label></div>");
  h += F("<label>Callsign:</label><input type='text' name='call' value='") + htmlEscape(cfg.callsign) + F("' maxlength='15'>");
  h += F("<label>APRS Passcode:</label><input type='text' name='apass' value='") + htmlEscape(cfg.passcode) + F("' maxlength='9'>");

  // CWOP
  h += F("<div class='chk-row'><input type='checkbox' id='en_cwop' name='en_cwop' value='1'") + String(cfg.enableCwop ? F(" checked") : F("")) + F("><label for='en_cwop'>") + tr(F("Αποστολή δεδομένων στο CWOP"), F("Send Data to CWOP")) + F("</label></div>");
  h += F("<label>") + tr(F("CWOP Station ID (π.χ. FW1234):"), F("CWOP Station ID (e.g. FW1234):")) + F("</label><input type='text' name='cwopid' value='") + htmlEscape(cfg.cwopId) + F("' maxlength='15'>");

  // Συντεταγμένες & Σχόλια
  h += F("<label>") + tr(F("Latitude (8 χαρ.):"), F("Latitude (8 chars):")) + F("</label><input type='text' name='lat' value='") + htmlEscape(cfg.latitude) + F("' maxlength='11' required>");
  h += F("<label>") + tr(F("Longitude (9 χαρ.):"), F("Longitude (9 chars):")) + F("</label><input type='text' name='lon' value='") + htmlEscape(cfg.longitude) + F("' maxlength='11' required>");
  
  h += F("<label>") + tr(F("Σχόλιο 1 (Λατινικά):"), F("Comment 1 (Latin chars):")) + F("</label><input type='text' name='txt' value='") + htmlEscape(cfg.customText) + F("' maxlength='49'>");
  h += F("<div class='chk-row'><input type='checkbox' id='en_txt2' name='en_txt2' value='1'") + String(cfg.enableText2 ? F(" checked") : F("")) + F("><label for='en_txt2'>") + tr(F("Ενεργοποίηση 2ου Σχολίου"), F("Enable 2nd Comment")) + F("</label></div>");
  h += F("<label>") + tr(F("Σχόλιο 2 (Κάτω γραμμή):"), F("Comment 2 (2nd line):")) + F("</label><input type='text' name='txt2' value='") + htmlEscape(cfg.customText2) + F("' maxlength='49'>");

  // Telegram
  h += F("<div class='chk-row'><input type='checkbox' id='en_tg' name='en_tg' value='1'") + String(cfg.enableTelegram ? F(" checked") : F("")) + F("><label for='en_tg'>") + tr(F("Ειδοποιήσεις Telegram"), F("Telegram Alerts")) + F("</label></div>");
  h += F("<label>Telegram Bot Token:</label><input type='text' name='tgtok' value='") + htmlEscape(cfg.tgToken) + F("' maxlength='54'>");
  h += F("<label>Telegram Chat ID:</label><input type='text' name='tgid' value='") + htmlEscape(cfg.tgChatId) + F("' maxlength='19'>");
  h += F("<label>") + tr(F("Όριο Ειδοποίησης Παγετού (°C):"), F("Frost Alert Threshold (°C):")) + F("</label><input type='number' step='0.5' name='frost' value='") + String(cfg.frostTempAlert, 1) + F("'>");

  // Offsets & Timers
  h += F("<label>") + tr(F("Offset Θερμ. (°C):"), F("Temp Offset (°C):")) + F("</label><input type='number' step='0.1' name='toff' value='") + String(cfg.tempOffset, 1) + F("'>");
  h += F("<label>") + tr(F("Offset Υγρ. (%):"), F("Humidity Offset (%):")) + F("</label><input type='number' step='0.1' name='hoff' value='") + String(cfg.humOffset, 1) + F("'>");
  h += F("<label>") + tr(F("Offset Πίεσης (hPa):"), F("Pressure Offset (hPa):")) + F("</label><input type='number' step='0.1' name='poff' value='") + String(cfg.presOffset, 1) + F("'>");
  h += F("<label>") + tr(F("Αποστολή κάθε (λεπτά):"), F("Send Interval (minutes):")) + F("</label><input type='number' min='1' max='60' name='intv' value='") + String(cfg.intervalMinutes) + F("'>");
  h += F("<label>") + tr(F("Auto-Restart κάθε (ώρες, 0 = Ανενεργό):"), F("Auto-Restart every (hours, 0 = Off):")) + F("</label><input type='number' min='0' max='720' name='arst' value='") + String(cfg.autoRestartHours) + F("'>");
  
  h += F("<button type='submit' class='btn'>💾 ") + tr(F("Αποθήκευση & Restart"), F("Save & Restart")) + F("</button></form><p style='text-align:center'><a href='/' style='color:#4fc3f7'>← ") + tr(F("Πίσω"), F("Back")) + F("</a></p></div></body></html>");
  server.send(200, "text/html", h);
}

void handleSave() {
  if (server.hasArg("wlang")) cfg.webLang = (server.arg("wlang").toInt() == 1) ? 1 : 0;
  if (server.hasArg("tlang")) cfg.tgLang  = (server.arg("tlang").toInt() == 1) ? 1 : 0;

  if (server.hasArg("ssid")) server.arg("ssid").toCharArray(cfg.ssid, sizeof(cfg.ssid));
  if (server.hasArg("pass")) server.arg("pass").toCharArray(cfg.password, sizeof(cfg.password));
  
  cfg.useStaticIp = server.hasArg("use_sip");
  if (server.hasArg("sip")) { String s = server.arg("sip"); s.trim(); s.toCharArray(cfg.staticIp, sizeof(cfg.staticIp)); }
  if (server.hasArg("gw"))  { String s = server.arg("gw");  s.trim(); s.toCharArray(cfg.gateway, sizeof(cfg.gateway)); }
  if (server.hasArg("sub")) { String s = server.arg("sub"); s.trim(); s.toCharArray(cfg.subnet, sizeof(cfg.subnet)); }
  if (server.hasArg("dns")) { String s = server.arg("dns"); s.trim(); s.toCharArray(cfg.dns, sizeof(cfg.dns)); }

  cfg.enableAprs = server.hasArg("en_aprs");
  if (server.hasArg("call")) { String c = server.arg("call"); c.toUpperCase(); c.trim(); c.toCharArray(cfg.callsign, sizeof(cfg.callsign)); }
  if (server.hasArg("apass")) { String ap = server.arg("apass"); ap.trim(); ap.toCharArray(cfg.passcode, sizeof(cfg.passcode)); }
  if (server.hasArg("lat"))   { String la = server.arg("lat"); la.trim(); la.toCharArray(cfg.latitude, sizeof(cfg.latitude)); }
  if (server.hasArg("lon"))   { String lo = server.arg("lon"); lo.trim(); lo.toCharArray(cfg.longitude, sizeof(cfg.longitude)); }
  if (server.hasArg("txt"))   server.arg("txt").toCharArray(cfg.customText, sizeof(cfg.customText));
  
  cfg.enableText2 = server.hasArg("en_txt2");
  if (server.hasArg("txt2"))  server.arg("txt2").toCharArray(cfg.customText2, sizeof(cfg.customText2));

  cfg.enableCwop = server.hasArg("en_cwop");
  if (server.hasArg("cwopid")) { String cw = server.arg("cwopid"); cw.toUpperCase(); cw.trim(); cw.toCharArray(cfg.cwopId, sizeof(cfg.cwopId)); }

  cfg.enableTelegram = server.hasArg("en_tg");
  if (server.hasArg("tgtok")) { String t = server.arg("tgtok"); t.trim(); t.toCharArray(cfg.tgToken, sizeof(cfg.tgToken)); }
  if (server.hasArg("tgid"))  { String id = server.arg("tgid"); id.trim(); id.toCharArray(cfg.tgChatId, sizeof(cfg.tgChatId)); }
  if (server.hasArg("frost")) cfg.frostTempAlert = server.arg("frost").toFloat();

  if (server.hasArg("toff"))  cfg.tempOffset = server.arg("toff").toFloat();
  if (server.hasArg("hoff"))  cfg.humOffset  = server.arg("hoff").toFloat();
  if (server.hasArg("poff"))  cfg.presOffset = server.arg("poff").toFloat();
  if (server.hasArg("intv"))  cfg.intervalMinutes = constrain(server.arg("intv").toInt(), 1, 60);
  if (server.hasArg("arst"))  cfg.autoRestartHours = constrain(server.arg("arst").toInt(), 0, 720);
  
  saveConfig();
  String msg = String(F("<html><head><meta charset='UTF-8'><meta http-equiv='refresh' content='5;url=/'></head><body style='background:#121212;color:#81c784;text-align:center;font-family:Arial;margin-top:50px'><h2>✅ "))
             + tr(F("Αποθηκεύτηκε! Επανεκκίνηση..."), F("Saved! Restarting..."))
             + F("</h2></body></html>");
  server.send(200, "text/html", msg);
  safeRestart(1000);
}

void connectWiFiInitial() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

  if (cfg.useStaticIp) {
    IPAddress ip, gw, sub, dns1, dns2(8, 8, 8, 8);
    if (ip.fromString(cfg.staticIp) && gw.fromString(cfg.gateway) && sub.fromString(cfg.subnet)) {
      if (!dns1.fromString(cfg.dns) || dns1 == IPAddress(0, 0, 0, 0)) {
        dns1 = gw;
      }
      WiFi.config(ip, gw, sub, dns1, dns2);
    }
  }

  WiFi.begin(cfg.ssid, cfg.password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) { delay(500); attempts++; yield(); }
  if (WiFi.status() == WL_CONNECTED) {
    delay(500);
    configTime(0, 0, "gr.pool.ntp.org", "pool.ntp.org", "time.google.com");
    ntpConfigured = true;
  } else {
    apModeActive = true;
    apModeStartMillis = millis();
    WiFi.mode(WIFI_AP);
    WiFi.softAP("APRS-WX-Setup", "12345678");
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  bootMillis = millis();
  LittleFS.begin();
  loadConfig();
  if (!cfg.enableAprs) aprsStatusCode = 5;
  Wire.begin(I2C_SDA, I2C_SCL);
  if (bme.begin(0x76, &Wire)) {
    sensorFound = true;
    bmeAddr = 0x76;
  } else if (bme.begin(0x77, &Wire)) {
    sensorFound = true;
    bmeAddr = 0x77;
  }
  if (sensorFound) {
    bme.readTemperature(); bme.readHumidity(); bme.readPressure();
  }
  connectWiFiInitial();
  ArduinoOTA.setHostname(otaHostname);
  ArduinoOTA.setPassword(otaPassword);
  ArduinoOTA.begin();
  server.on("/", handleRoot);
  server.on("/config", handleConfig);
  server.on("/save", HTTP_POST, handleSave);
  server.on("/reboot", HTTP_POST, handleReboot);
  server.on("/sendnow", HTTP_POST, handleSendNow);
  server.begin();

  if (!apModeActive && WiFi.status() == WL_CONNECTED) {
    delay(1500);
    checkAlerts();
  }
}

void loop() {
  ArduinoOTA.handle();
  server.handleClient();

  if (cfg.autoRestartHours > 0) {
    unsigned long restartMs = (unsigned long)cfg.autoRestartHours * 3600000UL;
    if (millis() - bootMillis >= restartMs) {
      ESP.restart();
    }
  }

  if (apModeActive) {
    if (millis() - apModeStartMillis > AP_REBOOT_TIMEOUT) ESP.restart();
    delay(20);
    return;
  }

  if (WiFi.status() == WL_CONNECTED) {
    time_t now = time(nullptr);
    struct tm* ti = gmtime(&now);

    if (ti->tm_year + 1900 < 2025) {
      if (!ntpConfigured || (millis() - lastNtpRetryMillis >= 15000UL)) {
        lastNtpRetryMillis = millis();
        configTime(0, 0, "gr.pool.ntp.org", "pool.ntp.org", "time.google.com");
        ntpConfigured = true;
      }
    } else {
      if (millis() - lastSensorCheckMillis >= 60000UL) {
        lastSensorCheckMillis = millis();
        checkAlerts();
      }

      int m = ti->tm_min;
      String aprsTs = twoDigits(ti->tm_hour) + twoDigits(ti->tm_min) + twoDigits(ti->tm_sec);
      String cwopTs = twoDigits(ti->tm_mday) + twoDigits(ti->tm_hour) + twoDigits(ti->tm_min);
      if (!firstBootSent || (m % cfg.intervalMinutes == 0 && m != lastSentMinute)) {
        sendAllPackets(aprsTs, cwopTs);
        firstBootSent = true;
        lastSentMinute = m;
      }
    }
  }
  delay(20);
}
