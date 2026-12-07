# VoltGuard Secure Energy Monitor

ESP32-S3 + INA219 reference implementation for secure energy telemetry, BLE local status, validated remote reporting interval and HTTPS OTA with rollback. This folder is a project package, not a Git repository.

## Current state and evidence integrity

The source and engineering documents are prepared as a reproducible starting point. Hardware, HiveMQ account, phone, OTA server and test execution have not been supplied or run in this workspace. Accordingly, the security test report marks actual results as **NOT RUN**; do not present them as passing evidence. Complete the evidence checklist and record your own serial, broker and nRF Connect observations before submission. No demo video, wiring photo, cloud screenshot, or real credentials are fabricated or included.

## Architecture

```mermaid
flowchart LR
  INA[INA219 over I2C] --> ESP[ESP32-S3 firmware]
  ESP -->|MQTTS 8883, device credentials| HM[HiveMQ Cloud]
  HM -->|devices/<device_id>/config| ESP
  PHONE[Technician phone / nRF Connect] <-->|BLE GATT, read + notify status| ESP
  ESP -->|HTTPS OTA, CA and hostname verified| OTA[HTTPS firmware host]
  ESP --> NVS[Nonvolatile config: report interval and version]
```

## Hardware and wiring

Use an ESP32-S3 development board and INA219 breakout. Connect board 3V3 to INA219 VCC, GND to GND, SDA to SDA (default GPIO 8), and SCL to SCL (default GPIO 9). Put the low-voltage DC source and load through the INA219 screw terminals with polarity matching the sensor board markings. Verify your exact board pinout and INA219 module ratings first. **Never connect mains voltage.**

The firmware uses an Adafruit INA219-compatible API. Install Arduino IDE 2, ESP32 Arduino core 3.x, Adafruit INA219, PubSubClient, ArduinoJson 7, and NimBLE-Arduino 2.x. The HTTPS OTA code uses ESP32 core `HTTPUpdate` and a trusted root certificate.

## Build and provision

1. In `firmware/include/secrets.example.h`, copy the template to `secrets.h` in the same directory. Set Wi-Fi SSID/password, HiveMQ host/username/password and the chosen broker CA PEM. `secrets.h` is ignored. Never paste real values in a chat, log, screenshot, or source control.
2. Set `VG_OTA_URL` to an HTTPS URL that serves a firmware binary. The server must present a certificate chaining to `VG_OTA_ROOT_CA` and match its hostname. Do not disable verification.
3. Build from the `firmware` directory with PlatformIO (`pio run`, then `pio run -t upload`) or open `firmware/src/VoltGuardSecureEnergyMonitor.ino`, select the correct ESP32-S3 board and port, compile and flash. This lab uses the brief's development-only fallback: credentials are compiled locally from the ignored header. The report interval is stored in NVS. A production deployment should use a dedicated provisioning channel and per-device credentials.
4. Open Serial Monitor at 115200 baud. Logs intentionally avoid printing passwords, private material, or full Wi-Fi SSID. Wait for SNTP time sync before expecting TLS.
5. Configure the broker account with the sanitized example ACL in `cloud/hivemq-acl.example.txt`, replacing the placeholder device ID in the provider UI. HiveMQ plan capabilities differ; confirm whether the selected plan enforces per-credential topic ACLs. If it cannot, use an AWS IoT Core per-device certificate and scoped policy before claiming least privilege.

Default telemetry interval: 60 seconds. This reduces broker/network overhead while remaining useful for a slowly changing equipment supply; remote values are bounded from 10 to 3600 seconds.

## Identity and topics

The client ID is `em-` followed by the 12 lowercase hexadecimal factory MAC digits. Topics are exactly:

* `devices/<device_id>/telemetry` (publish)
* `devices/<device_id>/status` (publish)
* `devices/<device_id>/config` (subscribe)

Config payload schema: `{"version":1,"report_interval_s":60}`. The firmware rejects invalid JSON, missing or incorrectly typed fields, unsupported version, and intervals outside 10–3600 seconds. A valid higher version is persisted in Preferences/NVS. MQTT reconnect attempts are scheduled with backoff; sensor sampling and BLE remain available when Wi-Fi is down.

Telemetry fields: `device_id`, `fw`, `voltage_V`, `current_mA`, `power_mW`. Values are sensor readings; see [PRIVACY.md](PRIVACY.md).

## BLE

The custom service and characteristics are documented in [gatt_design.md](gatt_design.md). Only non-sensitive status is readable/notifiable. This implementation defines no writable GATT characteristic; configuration remains broker-authenticated and validated. Use nRF Connect to inspect every characteristic, read status, subscribe to notifications, then disconnect/reconnect.

## OTA and rollback

Two OTA app slots are defined in [firmware/partitions.csv](firmware/partitions.csv). The image is fetched through HTTPS with root-CA verification. On first boot, a pending image is marked valid only after Wi-Fi and INA219 self-tests; otherwise the ESP-IDF rollback mechanism is invoked. The OTA trigger in this lab is a debounced BOOT button press (GPIO 0). ESP-IDF rollback must be enabled in the board's SDK configuration. OpenSSL signing is a demonstration of artifact integrity and is **not** enforced by the bootloader in this project. Secure Boot and flash encryption remain production controls and are not enabled.

## Security testing and submission

Follow [SECURITY_TEST_REPORT.md](SECURITY_TEST_REPORT.md) in order; it records expected results before execution and leaves actual results/evidence blank until run. Use only your own device, broker, phone and account. Record a 3–5 minute demo after all hardware tests pass. Do not claim certification or tests that were not performed. See [THREAT_MODEL.md](THREAT_MODEL.md), [SECURITY_CHECKLIST.md](SECURITY_CHECKLIST.md) and [PRIVACY.md](PRIVACY.md).

## Known limitations

The selected HiveMQ plan and its ACL/mTLS support are not known until configured. Firmware has not been compiled or flashed against the user's board. OTA server setup, certificate chain, broker credentials and all physical test results must be supplied by the operator. OpenSSL image signatures are not device-enforced. Development boards can be USB-flashed and physically stolen; no eFuses are burned. This is a low-voltage DC educational monitor, not a mains meter.
