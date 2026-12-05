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

// ================= ΑΡΧΙΚΕΣ ΡΥΘΜΙΣΕΙΣ (ΠΡΟΕΠΙΛΟΓΕΣ) =================
struct Config {
  char ssid[LEN_SSID]         = "set your SSID";
  char password[LEN_PASS]     = "password";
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

  // Ρυθμίσεις Static IP (Προσαρμοσμένες για το 192.168.2.x)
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

String lastSentTimeStr = "Δεν έχει σταλεί ακόμα";
String lastAprsStatus = "Αναμονή...";
String lastCwopStatus = "Ανενεργό";
unsigned long bootMillis = 0, apModeStartMillis = 0;
const unsigned long AP_REBOOT_TIMEOUT = 300000; 

const char* aprsServer = "euro.aprs2.net";
const int aprsPort = 14580;

const char* cwopServer = "cwop.aprs.net";
const int cwopPort = 14580;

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
      } else if (f.size() == sizeof(ConfigV35)) {
        ConfigV35 old;
        f.read((uint8_t*)&old, sizeof(old));
        f.close();
        memcpy(cfg.ssid, old.ssid, LEN_SSID);
        memcpy(cfg.password, old.password, LEN_PASS);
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
  
  if (!sensorFound) {
    if (!sensorAlertSent) {
      sendTelegramMessage("⚠️ [" + String(cfg.callsign) + "] ΠΡΟΣΟΧΗ: Δεν εντοπίστηκε αισθητήρας BME280 κατά την εκκίνηση!");
      sensorAlertSent = true;
    }
    return;
  }

  if (!isBmeConnected()) {
    if (!sensorAlertSent) {
      sendTelegramMessage("⚠️ [" + String(cfg.callsign) + "] ΣΦΑΛΜΑ: Απώλεια επικοινωνίας I2C με τον αισθητήρα BME280!");
      sensorAlertSent = true;
    }
    return;
  }

  float t = bme.readTemperature() + cfg.tempOffset;
  if (isnan(t) || t < -60.0 || t > 85.0) {
    if (!sensorAlertSent) {
      sendTelegramMessage("⚠️ [" + String(cfg.callsign) + "] ΣΦΑΛΜΑ: Ο αισθητήρας BME280 στέλνει μη έγκυρες μετρήσεις!");
      sensorAlertSent = true;
    }
    return;
  } else if (sensorAlertSent) {
    bme.begin(bmeAddr, &Wire);
    t = bme.readTemperature() + cfg.tempOffset;
    sendTelegramMessage("✅ [" + String(cfg.callsign) + "] ΕΠΑΝΑΦΟΡΑ: Ο αισθητήρας BME280 λειτουργεί ξανά (" + String(t, 1) + " °C).");
    sensorAlertSent = false;
  }

  if (t <= cfg.frostTempAlert && !frostAlertSent) {
    sendTelegramMessage("❄️ [" + String(cfg.callsign) + "] ΕΙΔΟΠΟΙΗΣΗ ΠΑΓΕΤΟΥ: Η θερμοκρασία έπεσε στους " + String(t, 1) + " °C (Όριο: " + String(cfg.frostTempAlert, 1) + " °C).");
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
void sendCwopPacket(String cwopTs, String wxPayload, String fullComment) {
  if (!cfg.enableCwop || strlen(cfg.cwopId) < 3) {
    lastCwopStatus = "Ανενεργό / Χωρίς ID";
    return;
  }
  WiFiClient client;
  client.setTimeout(5000);
  if (client.connect(cwopServer, cwopPort)) {
    delay(300);
    while (client.available()) client.read();
    client.print("user " + String(cfg.cwopId) + " pass -1 vers ESP8266-WX 3.7\r\n");
    unsigned long to = millis();
    while (client.available() == 0) {
      if (millis() - to > 5000) { lastCwopStatus = "Timeout Login"; client.stop(); return; }
      ArduinoOTA.handle();
      yield();
    }
    while (client.available()) client.readStringUntil('\n');
    client.print(String(cfg.cwopId) + ">APRS,TCPIP*:@" + cwopTs + "z" + String(cfg.latitude) + "/" + String(cfg.longitude) + "_" + wxPayload + fullComment + "\r\n");
    lastCwopStatus = "Επιτυχής Αποστολή";
    client.flush(); delay(200);
    while (client.available()) client.read();
    client.stop();
  } else {
    lastCwopStatus = "Αποτυχία CWOP Server";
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
  
  // 1. Αποστολή στο APRS-IS (HHMMSSz) + Ένδειξη σήματος Wi-Fi
  WiFiClient client;
  client.setTimeout(5000);
  if (client.connect(aprsServer, aprsPort)) {
    delay(300);
    while (client.available()) client.read();
    client.print("user " + String(cfg.callsign) + " pass " + String(cfg.passcode) + " vers ESP8266-WX 3.7\r\n");
    unsigned long to = millis();
    bool loggedIn = true;
    while (client.available() == 0) {
      if (millis() - to > 5000) { lastAprsStatus = "Timeout Login"; loggedIn = false; break; }
      ArduinoOTA.handle();
      yield();
    }
    if (loggedIn) {
      while (client.available()) client.readStringUntil('\n');
      client.print(String(cfg.callsign) + ">APRS,TCPIP*:@" + aprsTs + "z" + String(cfg.latitude) + "/" + String(cfg.longitude) + "_" + wxPayload + fullComment + note + "\r\n");
      lastSentTimeStr = aprsTs.substring(0,2) + ":" + aprsTs.substring(2,4) + ":" + aprsTs.substring(4,6) + " UTC";
      lastAprsStatus  = "Επιτυχής Αποστολή";
      client.flush(); delay(200);
      while (client.available()) client.read();
    }
    client.stop();
  } else {
    lastAprsStatus = "Αποτυχία Server";
  }

  // 2. Αποστολή στο CWOP (DDHHMMz)
  if (cfg.enableCwop) {
    sendCwopPacket(cwopTs, wxPayload, fullComment);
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
  String cdStr = "Αναμονή συγχρονισμού ώρας...";
  if (ti->tm_year + 1900 >= 2025) {
    int mLeft = cfg.intervalMinutes - (ti->tm_min % cfg.intervalMinutes) - 1;
    int sLeft = 60 - ti->tm_sec;
    if (sLeft == 60) { sLeft = 0; mLeft++; }
    cdStr = String(mLeft) + " λεπτά και " + String(sLeft) + " δευτ.";
  }

  String h;
  h.reserve(3500);
  h = "<!DOCTYPE html><html lang='el'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>";
  if (!apModeActive) h += "<meta http-equiv='refresh' content='10'>";
  h += "<title>" + htmlEscape(cfg.callsign) + "</title><style>body{font-family:Arial;background:#121212;color:#e0e0e0;margin:20px;text-align:center;}";
  h += ".card{background:#1e1e1e;max-width:420px;margin:auto;padding:20px;border-radius:12px;}.row{display:flex;justify-content:space-between;padding:10px 0;border-bottom:1px solid #333;}";
  h += ".val{font-weight:bold;color:#81c784;}.warn{background:#b71c1c;color:#fff;padding:10px;border-radius:6px;margin-bottom:15px;font-size:14px;}";
  h += ".btn-grp{display:flex;gap:8px;justify-content:center;margin-top:16px;flex-wrap:wrap;}";
  h += ".btn{padding:10px 14px;background:#0288d1;color:#fff;text-decoration:none;border-radius:6px;font-weight:bold;border:none;cursor:pointer;font-size:14px;}";
  h += ".btn-send{background:#388e3c;}.btn-reb{background:#d32f2f;}</style></head><body>";
  h += "<div class='card'><h2 style='color:#4fc3f7;margin-top:0'>📡 Σταθμός " + htmlEscape(cfg.callsign) + "</h2>";

  if (apModeActive) {
    unsigned long el = millis() - apModeStartMillis;
    unsigned long sReb = (el < AP_REBOOT_TIMEOUT) ? ((AP_REBOOT_TIMEOUT - el) / 1000) : 0;
    h += "<div class='warn'>⚠️ <b>Hotspot Mode</b><br>Δεν βρέθηκε Wi-Fi. Πατήστε «Ρυθμίσεις» ή περιμένετε " + String(sReb) + " δευτ.</div>";
  }
  if (validRead) {
    h += "<div class='row'><span>🌡️ Θερμοκρασία:</span><span class='val'>" + String(temp, 1) + " °C</span></div>";
    h += "<div class='row'><span>💧 Υγρασία:</span><span class='val'>" + String(hum, 0) + " %</span></div>";
    h += "<div class='row'><span>⏲️ Βαρομετρικό:</span><span class='val'>" + String(pres, 1) + " hPa</span></div>";
  } else {
    h += "<div class='row'><span>⚠️ BME280:</span><span style='color:#e57373'>Σφάλμα / Δεν βρέθηκε</span></div>";
  }
  if (!apModeActive) {
    h += "<div class='row'><span>⏱️ Επόμενη αποστολή:</span><span class='val'>" + cdStr + "</span></div>";
    h += "<div class='row'><span>📤 Τελευταία (UTC):</span><span>" + lastSentTimeStr + "</span></div>";
    h += "<div class='row'><span>✅ Κατάσταση APRS:</span><span>" + lastAprsStatus + "</span></div>";
    if (cfg.enableCwop) {
      h += "<div class='row'><span>🌐 Κατάσταση CWOP:</span><span>" + lastCwopStatus + "</span></div>";
    }
    h += "<div class='row'><span>📶 Σήμα Wi-Fi:</span><span>" + String(WiFi.RSSI()) + " dBm (" + WiFi.localIP().toString() + ")</span></div>";
  }
  h += "<div class='row'><span>🔌 Λειτουργία:</span><span>" + String(upSec/86400) + "μ " + String((upSec%86400)/3600) + "ω " + String((upSec%3600)/60) + "λ</span></div>";
  
  if (cfg.autoRestartHours > 0) {
    unsigned long totalTargetSec = (unsigned long)cfg.autoRestartHours * 3600UL;
    unsigned long remSec = (upSec < totalTargetSec) ? (totalTargetSec - upSec) : 0;
    h += "<div class='row'><span>🔄 Auto-Restart σε:</span><span>" + String(remSec/3600) + "ω " + String((remSec%3600)/60) + "λ</span></div>";
  }

  h += "<div class='btn-grp'>";
  if (!apModeActive) {
    h += "<form action='/sendnow' method='POST' style='margin:0;'><button type='submit' class='btn btn-send'>📤 Send Now</button></form>";
  }
  h += "<a href='/config' class='btn'>⚙️ Ρυθμίσεις</a>";
  h += "<form action='/reboot' method='POST' style='margin:0;' onsubmit=\"return confirm('Να γίνει επανεκκίνηση του σταθμού;');\">";
  h += "<button type='submit' class='btn btn-reb'>🔄 Reboot</button></form></div>";
  h += "</div></body></html>";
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
      lastAprsStatus = "Αναμονή NTP ώρας";
    }
  }
  server.sendHeader("Location", "/");
  server.send(303);
}

void handleReboot() {
  server.send(200, "text/html", "<html><head><meta charset='UTF-8'><meta http-equiv='refresh' content='6;url=/'></head><body style='background:#121212;color:#ffb74d;text-align:center;font-family:Arial;margin-top:50px'><h2>🔄 Επανεκκίνηση συσκευής...</h2><p>Αναμονή επανασύνδεσης...</p></body></html>");
  safeRestart(1000);
}
void handleConfig() {
  String h;
  h.reserve(6000);
  h = "<!DOCTYPE html><html lang='el'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>";
  h += "<style>body{font-family:Arial;background:#121212;color:#e0e0e0;margin:20px;}.card{background:#1e1e1e;max-width:420px;margin:auto;padding:20px;border-radius:12px;}";
  h += "label{display:block;margin-top:10px;font-size:14px;color:#bbb;}input[type=text],input[type=password],input[type=number]{width:100%;padding:8px;margin-top:4px;border-radius:5px;border:1px solid #444;background:#2c2c2c;color:#fff;box-sizing:border-box;}";
  h += ".chk-row{display:flex;align-items:center;margin-top:16px;background:#252525;padding:8px;border-radius:5px;}.chk-row input{width:auto;margin-right:10px;transform:scale(1.2);}.chk-row label{margin:0;color:#4fc3f7;font-weight:bold;}";
  h += ".btn{width:100%;padding:12px;margin-top:20px;background:#4caf50;color:#fff;border:none;border-radius:6px;font-size:16px;font-weight:bold;cursor:pointer;}</style></head><body>";
  h += "<div class='card'><h2 style='color:#4fc3f7;text-align:center'>⚙️ Ρυθμίσεις</h2><form action='/save' method='POST'>";
  
  h += "<label>Wi-Fi (SSID):</label><input type='text' name='ssid' value='" + htmlEscape(cfg.ssid) + "' maxlength='32' required>";
  h += "<label>Κωδικός Wi-Fi:</label><input type='password' name='pass' value='" + htmlEscape(cfg.password) + "' maxlength='64'>";

  h += "<div class='chk-row'><input type='checkbox' id='use_sip' name='use_sip' value='1'" + String(cfg.useStaticIp ? " checked" : "") + "><label for='use_sip'>Χρήση Σταθερής IP (Static IP)</label></div>";
  h += "<label>Static IP:</label><input type='text' name='sip' value='" + htmlEscape(cfg.staticIp) + "' maxlength='15' placeholder='192.168.2.200'>";
  h += "<label>Gateway (Router IP):</label><input type='text' name='gw' value='" + htmlEscape(cfg.gateway) + "' maxlength='15' placeholder='192.168.2.1'>";
  h += "<label>Subnet Mask:</label><input type='text' name='sub' value='" + htmlEscape(cfg.subnet) + "' maxlength='15' placeholder='255.255.255.0'>";
  h += "<label>DNS Server:</label><input type='text' name='dns' value='" + htmlEscape(cfg.dns) + "' maxlength='15' placeholder='192.168.2.1'>";

  h += "<label>Callsign:</label><input type='text' name='call' value='" + htmlEscape(cfg.callsign) + "' maxlength='15' required>";
  h += "<label>APRS Passcode:</label><input type='text' name='apass' value='" + htmlEscape(cfg.passcode) + "' maxlength='9' required>";
  h += "<label>Latitude (8 χαρ.):</label><input type='text' name='lat' value='" + htmlEscape(cfg.latitude) + "' maxlength='11' required>";
  h += "<label>Longitude (9 χαρ.):</label><input type='text' name='lon' value='" + htmlEscape(cfg.longitude) + "' maxlength='11' required>";
  
  h += "<label>Σχόλιο 1 (Λατινικά):</label><input type='text' name='txt' value='" + htmlEscape(cfg.customText) + "' maxlength='49'>";
  h += "<div class='chk-row'><input type='checkbox' id='en_txt2' name='en_txt2' value='1'" + String(cfg.enableText2 ? " checked" : "") + "><label for='en_txt2'>Ενεργοποίηση 2ου Σχολίου APRS</label></div>";
  h += "<label>Σχόλιο 2 (Κάτω γραμμή):</label><input type='text' name='txt2' value='" + htmlEscape(cfg.customText2) + "' maxlength='49' placeholder='π.χ. Alt: 50m | Solar Powered'>";

  h += "<div class='chk-row'><input type='checkbox' id='en_cwop' name='en_cwop' value='1'" + String(cfg.enableCwop ? " checked" : "") + "><label for='en_cwop'>Αποστολή δεδομένων στο CWOP</label></div>";
  h += "<label>CWOP Station ID (π.χ. FW1234):</label><input type='text' name='cwopid' value='" + htmlEscape(cfg.cwopId) + "' maxlength='15' placeholder='Αφήστε κενό αν είναι ανενεργό'>";

  h += "<div class='chk-row'><input type='checkbox' id='en_tg' name='en_tg' value='1'" + String(cfg.enableTelegram ? " checked" : "") + "><label for='en_tg'>Ειδοποιήσεις Telegram</label></div>";
  h += "<label>Telegram Bot Token:</label><input type='text' name='tgtok' value='" + htmlEscape(cfg.tgToken) + "' maxlength='54' placeholder='123456789:ABCdef...'>";
  h += "<label>Telegram Chat ID:</label><input type='text' name='tgid' value='" + htmlEscape(cfg.tgChatId) + "' maxlength='19' placeholder='π.χ. 987654321'>";
  h += "<label>Όριο Ειδοποίησης Παγετού (°C):</label><input type='number' step='0.5' name='frost' value='" + String(cfg.frostTempAlert, 1) + "'>";

  h += "<label>Offset Θερμ. (°C):</label><input type='number' step='0.1' name='toff' value='" + String(cfg.tempOffset, 1) + "'>";
  h += "<label>Offset Υγρ. (%):</label><input type='number' step='0.1' name='hoff' value='" + String(cfg.humOffset, 1) + "'>";
  h += "<label>Offset Πίεσης (hPa):</label><input type='number' step='0.1' name='poff' value='" + String(cfg.presOffset, 1) + "'>";
  h += "<label>Αποστολή κάθε (λεπτά):</label><input type='number' min='1' max='60' name='intv' value='" + String(cfg.intervalMinutes) + "'>";
  h += "<label>Auto-Restart κάθε (ώρες, 0 = Ανενεργό):</label><input type='number' min='0' max='720' name='arst' value='" + String(cfg.autoRestartHours) + "'>";
  
  h += "<button type='submit' class='btn'>💾 Αποθήκευση & Restart</button></form><p style='text-align:center'><a href='/' style='color:#4fc3f7'>← Πίσω</a></p></div></body></html>";
  server.send(200, "text/html", h);
}

void handleSave() {
  if (server.hasArg("ssid")) server.arg("ssid").toCharArray(cfg.ssid, sizeof(cfg.ssid));
  if (server.hasArg("pass")) server.arg("pass").toCharArray(cfg.password, sizeof(cfg.password));
  
  cfg.useStaticIp = server.hasArg("use_sip");
  if (server.hasArg("sip")) { String s = server.arg("sip"); s.trim(); s.toCharArray(cfg.staticIp, sizeof(cfg.staticIp)); }
  if (server.hasArg("gw"))  { String s = server.arg("gw");  s.trim(); s.toCharArray(cfg.gateway, sizeof(cfg.gateway)); }
  if (server.hasArg("sub")) { String s = server.arg("sub"); s.trim(); s.toCharArray(cfg.subnet, sizeof(cfg.subnet)); }
  if (server.hasArg("dns")) { String s = server.arg("dns"); s.trim(); s.toCharArray(cfg.dns, sizeof(cfg.dns)); }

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
  server.send(200, "text/html", "<html><head><meta charset='UTF-8'><meta http-equiv='refresh' content='5;url=/'></head><body style='background:#121212;color:#81c784;text-align:center;font-family:Arial;margin-top:50px'><h2>✅ Αποθηκεύτηκε! Επανεκκίνηση...</h2></body></html>");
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


