# Threat model — VoltGuard Secure Energy Monitor

## Scope and status

One ESP32-S3 development board with INA219, HiveMQ Cloud MQTT over TLS, a nearby BLE technician client, HTTPS firmware host, and local credential provisioning. The model is updated for the implemented interfaces. Broker and device deployment evidence remains pending.

## System and trust boundaries

Sensor/I2C → firmware → Wi-Fi/TLS → public broker → operator tooling. A separate local BLE boundary connects a phone to status. OTA crosses the public network to a firmware server and writes the inactive flash slot. NVS stores credentials/configuration. Trust boundaries: physical access/USB; I2C wiring; BLE radio; Wi-Fi/LAN; internet/broker authentication; OTA server certificate; firmware signing workstation.

## Assets

| Asset | Security property | Storage/flow |
|---|---|---|
| Wi-Fi and broker credentials | Confidentiality, revocability | ignored local header compiled into lab firmware; broker revocation |
| Broker CA trust anchor | Integrity | local firmware configuration |
| Device identity/MAC | Correct attribution | factory eFuse MAC, MQTT client ID/topics |
| Telemetry and config interval | Integrity, availability | sensor, MQTT, NVS |
| Running firmware and OTA slots | Integrity, availability | flash |
| BLE status | Limited confidentiality | local GATT read/notify |
| Account/broker policy | Least privilege | HiveMQ account console |

## Attackers and entry points

Attackers include an internet user probing the public broker, a malicious or compromised broker account, a nearby BLE user, a person with physical/USB access, a compromised OTA host/DNS path, and an operator who accidentally exposes secrets. Entry points: MQTT CONNECT/PUBLISH/SUBSCRIBE/config JSON, TLS endpoint and trust configuration, BLE advertising/GATT, BOOT OTA trigger, HTTPS URL/image, I2C sensor data, provisioning header/NVS, serial logs and package files.

## STRIDE and risk ranking

Likelihood and impact use 1 (low) to 5 (high); risk = product. Residual risks are explicit.

| ID | STRIDE / threat | L | I | Score | Mitigation / validation | Residual risk |
|---|---|---:|---:|---:|---|---|
| T1 | Spoofing: copied credential/device impersonates this monitor | 3 | 4 | 12 | Unique broker credential per device; rotate/revoke; test wrong credential | HiveMQ password can be copied from a physically compromised development device |
| T2 | Tampering: MITM alters telemetry/config | 3 | 4 | 12 | TLS 8883, CA validation, hostname verification; config schema/version/range validation | Compromised trusted CA/broker account remains in scope |
| T3 | Repudiation: device/operator disputes commands or updates | 2 | 3 | 6 | Timestamped sanitized serial/broker evidence and versioned test report | Lab logs are not tamper-proof audit records |
| T4 | Information disclosure: secrets leak through repo/log/BLE | 3 | 5 | 15 | ignored local credentials, no secret logging, status allowlist, repository/history scans | Physical extraction/USB debug not prevented on dev board |
| T5 | Denial of service: malformed MQTT config or reconnect storm | 3 | 4 | 12 | bounded parser, reject invalid input, nonblocking retry backoff, fixed payload cap | Radio jamming and broker outage cannot be prevented by firmware |
| T6 | Elevation: device credential accesses another device topic | 3 | 5 | 15 | per-device ACL resources only; cross-topic/client-ID negative tests | ACL enforcement depends on selected HiveMQ plan; verify before claiming |
| T7 | Tampering/elevation: hostile BLE client writes a control value | 2 | 4 | 8 | No writable characteristics; status is read/notify only | Nearby clients can observe non-sensitive operational status |
| T8 | Tampering: malicious OTA image or wrong endpoint | 3 | 5 | 15 | HTTPS CA + hostname check, inactive slot, boot self-test and rollback | Image signature is not enforced on device; stolen DNS/account trust remains |
| T9 | Denial: failed image bricks device | 2 | 5 | 10 | A/B slots, pending-verify state, rollback on failed self-test | Flash/partition corruption or power loss can still require physical recovery |
| T10 | Physical theft/USB flashing extracts or replaces firmware | 3 | 5 | 15 | Document residual; production plan includes Secure Boot + flash encryption | Accepted for educational development board; eFuses intentionally not burned |
| T11 | Sensor spoofing/fault causes misleading readings | 2 | 3 | 6 | INA219 presence/self-test, stated tolerance and calibration test | Physical tampering with low-voltage wiring remains possible |
| T12 | Privacy: telemetry reveals equipment usage patterns | 2 | 3 | 6 | Minimize payload; no user/location/SSID; broker retention limits | Power measurements can imply operational schedules |

## Security assumptions and production controls

Use only low-voltage DC within module ratings; TLS time is synchronized before connection. Device credentials are unique and revocable. HiveMQ topic-level restrictions must be verified for the actual plan; if unavailable, choose AWS IoT Core with per-device X.509 policy. Secure Boot and flash encryption are concept-level production controls only. They are intentionally not enabled because irreversible eFuse changes are outside this educational scope.
