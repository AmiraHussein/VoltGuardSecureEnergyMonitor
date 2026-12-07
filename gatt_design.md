# BLE GATT design (designed before firmware implementation)

Advertised name: `VoltGuard-<last 6 hex of device ID>`. One custom primary service uses generated UUID `8b7e6d4c-1a2b-4c3d-9e5f-60718293a4b5`.

| Characteristic | UUID | Properties | Payload | Security rationale |
|---|---|---|---|---|
| Status | `8b7e6d4d-1a2b-4c3d-9e5f-60718293a4b5` | Read, Notify | UTF-8 compact JSON: firmware, Wi-Fi/MQTT connected booleans, voltage/current/power | Operational status only; no credentials, SSID, broker host or configuration secrets |

There are no writable characteristics, descriptors for configuration, or OTA control over BLE. Remote configuration is accepted only through the device's authenticated MQTT config topic. BLE is unauthenticated in this lab, so status is deliberately non-sensitive. A phone should discover, connect, read, enable notifications and reconnect after disconnection using nRF Connect. Validate payload length and JSON serialization before notify.
