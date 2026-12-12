#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>

// ---- Identitas Firmware ----
#define FW_TITLE   "ESP32S3 Node 2"
#define FW_VERSION "1.0.0"
#define FW_BOARD   "esp32s3"

// ---- Wi-Fi, MQTT Broker & Device Token Configuration ----
// Copy secrets.h.example to secrets.h before compiling.
#include "secrets.h"

const uint16_t MQTT_PORT  = 8883;
const char* TOPIC_PREFIX  = "iot";

#define USE_TLS 1

const char* ROOT_CA = R"PEM(
-----BEGIN CERTIFICATE-----
MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw
TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh
cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4
WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJu
ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY
MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHP0FDfzm54rVygc
h77ct984kIxuPOZXoHj3dcKi/vVqbvYATyjb3miGbESTtrFj/RQSa78f0uoxmyF+
0TM8ukj13Xnfs7j/EvEhmkvBioZxaUpmZmyPfjxwv60pIgbz5MDmgK7iS4+3mX6U
A5/TR5d8mUgjU+g4rk8Kb4Mu0UlXjIB0ttov0DiNewNwIRt18jA8+o+u3dpjq+sW
T8KOEUt+zwvo/7V3LvSye0rgTBIlDHCNAymg4VMk7BPZ7hm/ELNKjD+Jo2FR3qyH
B5T0Y3HsLuJvW5iB4YlcNHlsdu87kGJ55tukmi8mxdAQ4Q7e2RCOFvu396j3x+UC
B5iPNgiV5+I3lg02dZ77DnKxHZu8A/lJBdiB3QW0KtZB6awBdpUKD9jf1b0SHzUv
KBds0pjBqAlkd25HN7rOrFleaJ1/ctaJxQZBKT5ZPt0m9STJEadao0xAH0ahmbWn
OlFuhjuefXKnEgV4We0+UXgVCwOPjdAvBbI+e0ocS3MFEvzG6uBQE3xDk3SzynTn
jh8BCNAw1FtxNrQHusEwMFxIt4I7mKZ9YIqioymCzLq9gwQbooMDQaHWBfEbwrbw
qHyGO0aoSCqI3Haadr8faqU9GY/rOPNk3sgrDQoo//fb4hVC1CLQJ13hef4Y53CI
rU7m2Ys6xt0nUW7/vGT1M0NPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNV
HRMBAf8EBTADAQH/MB0GA1UdDgQWBBR5tFnme7bl5AFzgAiIyBpY9umbbjANBgkq
hkiG9w0BAQsFAAOCAgEAVR9YqbyyqFDQDLHYGmkgJykIrGF1XIpu+ILlaS/V9lZL
ubhzEFnTIZd+50xx+7LSYK05qAvqFyFWhfFQDlnrzuBZ6brJFe+GnY+EgPbk6ZGQ
3BebYhtF8GaV0nxvwuo77x/Py9auJ/GpsMiu/X1+mvoiBOv/2X/qkSsisRcOj/KK
NFtY2PwByVS5uCbMiogziUwthDyC3+6WVwW6LLv3xLfHTjuCvjHIInNzktHCgKQ5
ORAzI4JMPJ+GslWYHb4phowim57iaztXOoJwTdwJx4nLCgdNbOhdjsnvzqvHu7Ur
TkXWStAmzOVyyghqpZXjFaH3pO3JLF+l+/+sKAIuvtd7u+Nxe5AW0wdeRlN8NwdC
jNPElpzVmbUq4JUagEiuTDkHzsxHpFKVK7q4+63SM1N95R1NbdWhscdCb+ZAJzVc
oyi3B43njTOQ5yOf+1CceWxG1bQVs5ZufpsMljq4Ui0/1lvh+wjChP4kqKOJ2qxq
4RgqsahDYVvTH9w7jXbyLeiNdd8XM2w9U/t7y0Ff/9yi0GE44Za4rF2LN9d11TPA
mRGunUHBcnWEvgJBQl9nJEiU0Zsnvgc/ubhPgXRR4Xq37Z0j4r7g1SgEEzwxA57d
emyPxgcYxn/eR44/KJ4EBs+lVDR3veyJm+kXQ99b21/+jh5Xos1AnX5iItreGCc=
-----END CERTIFICATE-----
)PEM";

// ---- Definisi Pin Hardware XIAO ESP32S3 ----
const int BUZZER_PIN = 1;    // D0 (GPIO 1) - Active Buzzer (HIGH = Bunyi, LOW = Mati)
const int LAMP_PIN   = 21;   // LED_BUILTIN (GPIO 21) - Active LOW (LOW = Nyala, HIGH = Mati)

const unsigned long STATUS_EVERY_MS = 5UL * 60 * 1000; // Heartbeat online tiap 5 menit

#if USE_TLS
WiFiClientSecure network;
#else
WiFiClient network;
#endif
PubSubClient mqtt(network);

bool buzzerOn = false;
bool lampOn = false;

String topicTelemetry, topicDesired, topicCommands, topicErrors, topicFirmware, topicStatus, topicRules;
unsigned long lastStatus = 0;
unsigned long connectedAtMs = 0;
bool initialSyncSent = false;

// State OTA
long otaUpdateId = 0;
long lastOtaUpdateId = 0;
String otaUrl;
int otaLastPercent = -1;

void publishJsonMsg(const String& topic, JsonDocument& doc) {
  String text;
  serializeJson(doc, text);
  mqtt.publish(topic.c_str(), text.c_str());
  Serial.printf("-> %s  %s\n", topic.c_str(), text.c_str());
}

// ---- Pelaporan Firmware & Progres OTA ----

void reportFirmwareVersion() {
  JsonDocument doc;
  doc["title"]   = FW_TITLE;
  doc["version"] = FW_VERSION;
  doc["board"]   = FW_BOARD;
  doc["mac"]     = WiFi.macAddress();
  publishJsonMsg(topicFirmware, doc);
}

void reportOtaState(const char* state, int progress = -1, const String& error = "") {
  JsonDocument doc;
  doc["update"] = otaUpdateId;
  doc["state"]  = state;
  if (progress >= 0) doc["progress"] = progress;
  if (error.length()) doc["error"] = error;
  publishJsonMsg(topicFirmware, doc);
  mqtt.loop();
}

void onOtaProgress(int current, int total) {
  int percent = total > 0 ? (int)((long long)current * 100 / total) : 0;
  if (percent >= otaLastPercent + 10 || percent == 100) {
    otaLastPercent = percent;
    reportOtaState("DOWNLOADING", percent);
  }
}

void runOta() {
  Serial.printf("OTA: mengunduh %s\n", otaUrl.c_str());
  otaLastPercent = -1;
  reportOtaState("DOWNLOADING", 0);

  httpUpdate.rebootOnUpdate(false);
  httpUpdate.onProgress(onOtaProgress);

  t_httpUpdate_return result;
  if (otaUrl.startsWith("https://")) {
    WiFiClientSecure https;
    https.setCACert(ROOT_CA);
    result = httpUpdate.update(https, otaUrl);
  } else {
#if USE_TLS
    reportOtaState("FAILED", -1, "Refusing http:// download in TLS mode");
    otaUpdateId = 0;
    return;
#else
    WiFiClient http;
    result = httpUpdate.update(http, otaUrl);
#endif
  }

  if (result == HTTP_UPDATE_OK) {
    reportOtaState("DOWNLOADED");
    reportOtaState("VERIFIED");
    reportOtaState("UPDATING");
    for (int i = 0; i < 10; i++) { mqtt.loop(); delay(50); }
    Serial.println("OTA: berhasil, me-restart ke firmware baru...");
    ESP.restart();
  } else {
    String error = result == HTTP_UPDATE_NO_UPDATES ? String("Server sent no update")
                                                    : httpUpdate.getLastErrorString();
    Serial.printf("OTA gagal: %s\n", error.c_str());
    reportOtaState("FAILED", -1, error);
  }
  otaUpdateId = 0;
}

// ---- Kontrol Aktuator Buzzer & LED Built-in ----

void setBuzzer(bool on) {
  buzzerOn = on;
  digitalWrite(BUZZER_PIN, on ? HIGH : LOW);
}

void setLamp(bool on) {
  lampOn = on;
  digitalWrite(LAMP_PIN, on ? LOW : HIGH); // XIAO ESP32S3 LED built-in Active LOW
}

void reportActuators() {
  JsonDocument doc;
  doc["buzzer"] = buzzerOn ? 1 : 0;
  doc["lamp"]   = lampOn ? 1 : 0;
  publishJsonMsg(topicTelemetry, doc);
}

void handleDesired(JsonDocument& desired) {
  bool updated = false;
  if (!desired["buzzer"].isNull()) {
    setBuzzer(desired["buzzer"].as<float>() >= 0.5f);
    updated = true;
  }
  if (!desired["lamp"].isNull()) {
    setLamp(desired["lamp"].as<float>() >= 0.5f);
    updated = true;
  }
  if (updated) {
    initialSyncSent = true;
    reportActuators();
  }
}

// ---- Handler Command RPC (ota, blink, beep, ping) ----

const long CLOCK_TOLERANCE_S = 2;

bool clockIsSet() {
  return time(nullptr) > 1700000000;
}

template <typename T>
long secondsExpired(const T& command) {
  long expiresAt = command["expires_at"] | 0L;
  if (expiresAt <= 0 || !clockIsSet()) return 0;
  long late = (long)time(nullptr) - expiresAt;
  return late > CLOCK_TOLERANCE_S ? late : 0;
}

void handleCommand(const String& id, JsonDocument& command) {
  const char* method = command["method"] | "";
  long late = secondsExpired(command);
  if (late > 0) {
    Serial.printf("   command %s (%s) expired %ld s ago: not run\n", id.c_str(), method, late);
    return;
  }

  JsonDocument result;
  if (strcmp(method, "ota") == 0) {
    long update         = command["params"]["update"] | 0L;
    const char* version = command["params"]["version"] | "";
    const char* title   = command["params"]["title"] | "";
    if (update == lastOtaUpdateId) return;
    if (strcmp(version, FW_VERSION) == 0 && strcasecmp(title, FW_TITLE) == 0) {
      result["success"] = false;
      result["error"]   = String("Already running ") + FW_TITLE + " " + FW_VERSION;
    } else if (otaUpdateId != 0) {
      result["success"] = false;
      result["error"]   = "Another update is running";
    } else {
      otaUpdateId = lastOtaUpdateId = update;
      otaUrl = String(command["params"]["url"] | "");
      result["success"] = true;
      result["message"] = "Update accepted";
    }
  } else if (strcmp(method, "blink") == 0) {
    int times = command["params"]["times"] | 3;
    bool prevLamp = lampOn;
    for (int i = 0; i < times; i++) {
      setLamp(true);  delay(150);
      setLamp(false); delay(150);
    }
    setLamp(prevLamp);
    result["success"] = true;
    result["blinked"] = times;
  } else if (strcmp(method, "beep") == 0) {
    int times = command["params"]["times"] | 3;
    bool prevBuzzer = buzzerOn;
    for (int i = 0; i < times; i++) {
      setBuzzer(true);  delay(150);
      setBuzzer(false); delay(150);
    }
    setBuzzer(prevBuzzer);
    result["success"] = true;
    result["beeped"]  = times;
  } else if (strcmp(method, "ping") == 0) {
    result["success"]   = true;
    result["uptime_ms"] = millis();
    result["version"]   = FW_VERSION;
  } else {
    result["success"] = false;
    result["error"]   = String("Unknown method: ") + method;
  }
  publishJsonMsg(topicCommands + id + "/response", result);
}

void handleRule(const String& ruleId, byte* payload, unsigned int length) {
  if (length == 0) {
    Serial.printf("   rule %s withdrawn\n", ruleId.c_str());
    return;
  }
  JsonDocument doc;
  JsonDocument reply;
  DeserializationError error = deserializeJson(doc, payload, length);
  reply["publish"] = error ? 0 : (long)(doc["publish"]["id"] | 0);
  reply["size"]    = length;
  if (error) {
    reply["ok"]    = false;
    reply["error"] = String("JSON error: ") + error.c_str();
  } else {
    JsonArray devices = doc["devices"].as<JsonArray>();
    String mine = WiFi.macAddress();
    int self = -1;
    bool anyMac = false;
    for (size_t i = 0; i < devices.size(); i++) {
      const char* mac = devices[i]["mac"] | "";
      if (*mac) anyMac = true;
      if (mine.equalsIgnoreCase(mac)) self = (int)i;
    }
    if (anyMac && self < 0) {
      reply["ok"]    = false;
      reply["error"] = "MAC " + mine + " is not in the rule";
    } else {
      reply["ok"]   = true;
      reply["rule"] = (const char*)(doc["name"] | "");
      Serial.printf("   rule %s \"%s\" diterima (%u bytes)\n", ruleId.c_str(),
                    (const char*)(doc["name"] | "?"), length);
    }
  }
  publishJsonMsg(topicRules + ruleId + "/ack", reply);
}

void onMessage(char* topic, byte* payload, unsigned int length) {
  String t(topic);
  if (t.startsWith(topicRules)) {
    Serial.printf("<- %s  (%u bytes)\n", topic, length);
    handleRule(t.substring(topicRules.length()), payload, length);
    return;
  }
  Serial.printf("<- %s  %.*s\n", topic, (int)length, (const char*)payload);
  JsonDocument doc;
  if (deserializeJson(doc, payload, length)) {
    Serial.println("   (JSON tidak valid, diabaikan)");
    return;
  }
  if (t == topicDesired) {
    handleDesired(doc);
  } else if (t.startsWith(topicCommands)) {
    handleCommand(t.substring(topicCommands.length()), doc);
  } else if (t == topicErrors) {
    Serial.printf("   PLATFORM REJECTED MESSAGE: %s\n", (const char*)(doc["error"] | "?"));
  }
}

void connectWifi() {
  Serial.printf("Menghubungkan ke WiFi %s", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\nWiFi terhubung! IP: %s | MAC: %s\n",
                WiFi.localIP().toString().c_str(), WiFi.macAddress().c_str());
}

void connectMqtt() {
  while (!mqtt.connected()) {
    String clientId = "esp32s3-n2-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    Serial.printf("Menghubungkan ke MQTT %s:%u sebagai %s ... ", MQTT_HOST, MQTT_PORT, clientId.c_str());
    if (mqtt.connect(clientId.c_str(), ACCESS_TOKEN, ACCESS_TOKEN,
                     topicStatus.c_str(), 1, true, "offline")) {
      Serial.println("OK!");
      mqtt.subscribe(topicDesired.c_str(), 1);
      mqtt.subscribe((topicCommands + "+").c_str(), 1);
      mqtt.subscribe(topicErrors.c_str(), 0);
      mqtt.subscribe((topicRules + "+").c_str(), 1);
      mqtt.publish(topicStatus.c_str(), "online", true);
      lastStatus = millis();
      connectedAtMs = millis();
      initialSyncSent = false;
      reportFirmwareVersion();
    } else {
      Serial.printf("gagal (state=%d), coba lagi 5 detik...\n", mqtt.state());
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("\n=== Firmware %s %s (%s) ===\n", FW_TITLE, FW_VERSION, FW_BOARD);

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LAMP_PIN, OUTPUT);
  setBuzzer(false);
  setLamp(false);

  // Tanda singkat board nyala saat mode baterai
  setBuzzer(true); delay(80); setBuzzer(false);

  String base = String(TOPIC_PREFIX) + "/" + ACCESS_TOKEN;
  topicTelemetry = base + "/telemetry";
  topicDesired   = base + "/desired";
  topicCommands  = base + "/commands/";
  topicErrors    = base + "/errors";
  topicFirmware  = base + "/firmware";
  topicStatus    = base + "/status";
  topicRules     = base + "/rules/";

  connectWifi();
  configTime(0, 0, "pool.ntp.org", "time.google.com");

#if USE_TLS
  network.setCACert(ROOT_CA);
#endif
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
  mqtt.setBufferSize(8192);
  mqtt.setKeepAlive(60);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWifi();
  if (!mqtt.connected()) connectMqtt();
  mqtt.loop();

  if (otaUpdateId != 0) {
    runOta();
    return;
  }

  // Tunggu 2 detik setelah konek agar retained "desired" diterima dulu sebelum kirim status awal
  if (!initialSyncSent && millis() - connectedAtMs >= 2000) {
    initialSyncSent = true;
    reportActuators();
  }

  if (millis() - lastStatus >= STATUS_EVERY_MS) {
    lastStatus = millis();
    mqtt.publish(topicStatus.c_str(), "online", true);
  }
}
