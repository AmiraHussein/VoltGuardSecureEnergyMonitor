#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Adafruit_INA219.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <HTTPUpdate.h>
#include <esp_ota_ops.h>
#include <esp_system.h>
#include <time.h>
#include "../include/config.h"
#include "../include/secrets.h"

namespace {
Adafruit_INA219 ina219;
Preferences prefs;
WiFiClientSecure tls;
PubSubClient mqtt(tls);
NimBLECharacteristic* statusCharacteristic = nullptr;
String deviceId;
String telemetryTopic, statusTopic, configTopic;
uint32_t reportIntervalS = kDefaultIntervalS;
uint32_t configVersion = 0;
uint32_t lastSampleMs = 0, lastPublishMs = 0, nextReconnectMs = 0;
uint32_t reconnectDelayMs = 1000;
bool sensorReady = false, wifiReady = false, otaPending = false;
float voltageV = 0, currentMa = 0, powerMw = 0;

void makeIdentity() {
  uint64_t mac = ESP.getEfuseMac();
  char id[16];
  snprintf(id, sizeof(id), "em-%012llx", static_cast<unsigned long long>(mac & 0xFFFFFFFFFFFFULL));
  deviceId = id;
  telemetryTopic = "devices/" + deviceId + "/telemetry";
  statusTopic = "devices/" + deviceId + "/status";
  configTopic = "devices/" + deviceId + "/config";
}

void updateBleStatus() {
  if (!statusCharacteristic) return;
  JsonDocument doc;
  doc["fw"] = kFirmwareVersion;
  doc["wifi"] = WiFi.status() == WL_CONNECTED;
  doc["mqtt"] = mqtt.connected();
  doc["voltage_V"] = voltageV;
  doc["current_mA"] = currentMa;
  doc["power_mW"] = powerMw;
  String payload;
  serializeJson(doc, payload);
  statusCharacteristic->setValue(payload.c_str());
  if (statusCharacteristic->getSubscribedCount()) statusCharacteristic->notify();
}

void publishStatus() {
  if (!mqtt.connected()) return;
  JsonDocument doc;
  doc["device_id"] = deviceId;
  doc["fw"] = kFirmwareVersion;
  doc["wifi"] = WiFi.status() == WL_CONNECTED;
  doc["mqtt"] = mqtt.connected();
  String payload;
  serializeJson(doc, payload);
  mqtt.publish(statusTopic.c_str(), payload.c_str(), false);
}

void configCallback(char* topic, byte* payload, unsigned int length) {
  if (String(topic) != configTopic || length == 0 || length > 256) return;
  JsonDocument doc;
  if (deserializeJson(doc, payload, length)) return;
  if (!doc["version"].is<uint32_t>() || !doc["report_interval_s"].is<uint32_t>()) return;
  uint32_t version = doc["version"].as<uint32_t>();
  uint32_t interval = doc["report_interval_s"].as<uint32_t>();
  if (version <= configVersion || interval < kMinIntervalS || interval > kMaxIntervalS) return;
  configVersion = version;
  reportIntervalS = interval;
  prefs.putUInt("interval", reportIntervalS);
  prefs.putUInt("cfgver", configVersion);
  Serial.printf("Config accepted: interval=%lu s version=%lu\n", (unsigned long)reportIntervalS, (unsigned long)configVersion);
}

void mqttCallback(char* topic, byte* payload, unsigned int length) { configCallback(topic, payload, length); }

void startBle() {
  String name = "VoltGuard-" + deviceId.substring(deviceId.length() - 6);
  NimBLEDevice::init(name.c_str());
  NimBLEServer* server = NimBLEDevice::createServer();
  NimBLEService* service = server->createService(kBleServiceUuid);
  statusCharacteristic = service->createCharacteristic(kBleStatusUuid, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
  statusCharacteristic->setValue("{}");
  service->start();
  NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
  advertising->addServiceUUID(kBleServiceUuid);
  advertising->start();
}

void sampleSensor() {
  voltageV = ina219.getBusVoltage_V();
  currentMa = ina219.getCurrent_mA();
  powerMw = ina219.getPower_mW();
}

bool ensureWifi() {
  if (WiFi.status() == WL_CONNECTED) return true;
  WiFi.mode(WIFI_STA);
  WiFi.begin(VG_WIFI_SSID, VG_WIFI_PASSWORD);
  return false;
}

bool connectMqtt() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return mqtt.connected();
  tls.setCACert(VG_MQTT_ROOT_CA);
  mqtt.setServer(VG_MQTT_HOST, 8883);
  mqtt.setCallback(mqttCallback);
  mqtt.setBufferSize(512);
  if (mqtt.connect(deviceId.c_str(), VG_MQTT_USERNAME, VG_MQTT_PASSWORD)) {
    mqtt.subscribe(configTopic.c_str(), 1);
    mqtt.publish(statusTopic.c_str(), "{\"online\":true}", false);
    reconnectDelayMs = 1000;
    return true;
  }
  return false;
}

void publishTelemetry() {
  if (!mqtt.connected()) return;
  JsonDocument doc;
  doc["device_id"] = deviceId;
  doc["fw"] = kFirmwareVersion;
  doc["voltage_V"] = serialized(String(voltageV, 3));
  doc["current_mA"] = serialized(String(currentMa, 2));
  doc["power_mW"] = serialized(String(powerMw, 2));
  String payload;
  serializeJson(doc, payload);
  if (!mqtt.publish(telemetryTopic.c_str(), payload.c_str(), false)) Serial.println("Telemetry publish failed");
}

void performOta() {
  Serial.println("OTA requested");
  tls.setCACert(VG_OTA_ROOT_CA);
  httpUpdate.rebootOnUpdate(false);
  t_httpUpdate_return result = httpUpdate.update(tls, VG_OTA_URL);
  if (result == HTTP_UPDATE_OK) {
    Serial.println("OTA image downloaded; restarting");
    ESP.restart();
  } else {
    Serial.printf("OTA failed: code=%d\n", httpUpdate.getLastError());
  }
}

void checkPendingImage() {
  const esp_partition_t* running = esp_ota_get_running_partition();
  esp_ota_img_states_t state;
  if (esp_ota_get_state_partition(running, &state) != ESP_OK || state != ESP_OTA_IMG_PENDING_VERIFY) return;
  bool selfTest = WiFi.status() == WL_CONNECTED && ina219.begin();
  if (selfTest) {
    if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) Serial.println("OTA self-test passed; image marked valid");
  } else {
    Serial.println("OTA self-test failed; rolling back");
    esp_ota_mark_app_invalid_rollback_and_reboot();
  }
}

void logBootSlot() {
  const esp_partition_t* p = esp_ota_get_running_partition();
  Serial.printf("Boot fw=%s slot=%s\n", kFirmwareVersion, p ? p->label : "unknown");
}
} // namespace

void setup() {
  Serial.begin(115200);
  delay(100);
  makeIdentity();
  logBootSlot();
  prefs.begin("voltguard", false);
  reportIntervalS = prefs.getUInt("interval", kDefaultIntervalS);
  if (reportIntervalS < kMinIntervalS || reportIntervalS > kMaxIntervalS) reportIntervalS = kDefaultIntervalS;
  configVersion = prefs.getUInt("cfgver", 0);
  Wire.begin(kSdaPin, kSclPin);
  sensorReady = ina219.begin();
  startBle();
  pinMode(kOtaButtonPin, INPUT_PULLUP);
  WiFi.mode(WIFI_STA);
  WiFi.begin(VG_WIFI_SSID, VG_WIFI_PASSWORD);
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  checkPendingImage();
  lastSampleMs = millis();
}

void loop() {
  uint32_t now = millis();
  if (now - lastSampleMs >= kSensorPeriodMs) {
    lastSampleMs = now;
    if (sensorReady) sampleSensor();
    updateBleStatus();
  }
  if (WiFi.status() == WL_CONNECTED) {
    wifiReady = true;
    if (time(nullptr) > 1700000000 && !mqtt.connected() && now >= nextReconnectMs) {
      if (!connectMqtt()) {
        nextReconnectMs = now + reconnectDelayMs;
        reconnectDelayMs = min<uint32_t>(reconnectDelayMs * 2, 60000);
      }
    }
    mqtt.loop();
  } else {
    wifiReady = false;
    static uint32_t wifiRetryAt = 0;
    if (now >= wifiRetryAt) { ensureWifi(); wifiRetryAt = now + 15000; }
  }
  uint32_t intervalMs = reportIntervalS * 1000UL;
  if (mqtt.connected() && now - lastPublishMs >= intervalMs) {
    lastPublishMs = now;
    publishTelemetry();
    publishStatus();
  }
  static uint32_t buttonSince = 0;
  if (digitalRead(kOtaButtonPin) == LOW) {
    if (!buttonSince) buttonSince = now;
    if (now - buttonSince > 1200 && !otaPending) { otaPending = true; performOta(); }
  } else { buttonSince = 0; otaPending = false; }
  delay(5);
}
