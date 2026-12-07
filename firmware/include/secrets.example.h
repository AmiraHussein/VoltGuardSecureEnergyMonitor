#pragma once
// Copy to secrets.h locally. Never commit/share the copied file.
#define VG_WIFI_SSID "CHANGE_ME"
#define VG_WIFI_PASSWORD "CHANGE_ME"
#define VG_MQTT_HOST "your-cluster.s1.eu.hivemq.cloud"
#define VG_MQTT_USERNAME "device-specific-user"
#define VG_MQTT_PASSWORD "CHANGE_ME"

// Paste the broker's trusted root CA PEM. Keep certificate verification enabled.
static const char VG_MQTT_ROOT_CA[] PROGMEM = R"CERT(
-----BEGIN CERTIFICATE-----
REPLACE_WITH_TRUSTED_BROKER_ROOT_CA
-----END CERTIFICATE-----
)CERT";

// HTTPS OTA host certificate chain root. Do not use a self-signed certificate in production.
static const char VG_OTA_ROOT_CA[] PROGMEM = R"CERT(
-----BEGIN CERTIFICATE-----
REPLACE_WITH_TRUSTED_OTA_ROOT_CA
-----END CERTIFICATE-----
)CERT";

#define VG_OTA_URL "https://firmware.example.invalid/voltguard.bin"
