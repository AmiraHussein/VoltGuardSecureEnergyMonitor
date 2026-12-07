# Security checklist

State key: **READY** means defined in package; **VERIFY** means physical/account evidence is still required. No item is marked tested without evidence.

| Area | Check | State / evidence |
|---|---|---|
| Transport | MQTT uses TLS port 8883 and trusted broker root CA | VERIFY — N12 |
| Transport | Certificate and hostname validation remain enabled; no insecure mode | READY in source; inspect built core behavior and run N12 |
| Identity | ID derives from factory MAC and is consistent in client ID/topics | READY in source; capture sanitized boot log |
| Permissions | Per-device CONNECT/PUBLISH/SUBSCRIBE restrictions; no wildcard grants | VERIFY actual broker plan/policy and N2–N4 |
| Secrets | Credentials are supplied through ignored local header, absent from tracked templates/logs; development fallback limitation is documented | READY pattern; run N11 before submission |
| Input | Config validates JSON, field types, version and [10,3600] bounds | READY in source; run N5/N6 |
| Reliability | Retry/backoff is scheduled without blocking primary loop | READY in source; verify during broker outage |
| BLE | Only non-sensitive status characteristic is exposed, read/notify | READY in source/design; inspect all characteristics with nRF Connect |
| BLE writes | No writable GATT characteristic is defined | READY; attempt write and record N7 |
| OTA | HTTPS endpoint CA and hostname checked | READY in source; run N8/N12 |
| OTA | A/B layout and rollback self-test are enabled | VERIFY build config and N9/P3 |
| Integrity | OpenSSL sign/verify, tamper and wrong-key workflow documented | VERIFY N10; image signature is not enforced by bootloader |
| Logging | No passwords, private keys or full SSID logged | READY in source; inspect captured serial output |
| Privacy | Payload has purpose and retention documented | READY in PRIVACY.md; confirm broker retention settings |
| Physical | USB flashing/theft residual risk and production controls documented | READY in THREAT_MODEL.md |
| Safety | DC-only within INA219 rating; no mains testing | MUST FOLLOW |
