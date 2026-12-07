# Security test report

## Execution record

Status: **NOT RUN — hardware, broker account, phone and OTA endpoint were not available in this workspace.** The expected outcomes below are defined before execution. Fill actual result, evidence reference and verdict only after running each test. Never replace NOT RUN with PASS based on code inspection.

| ID | Test / command or action | Expected result | Actual result | Evidence | Verdict |
|---|---|---|---|---|---|
| N1 | Connect with wrong HiveMQ password using `mosquitto_sub -h <host> -p 8883 --cafile <ca> -u <device-user> -P '<wrong>' -t 'devices/<id>/status'` | Broker rejects authentication; no status received | NOT RUN | pending | NOT RUN |
| N2 | From authorized device credential publish `mosquitto_pub ... -t 'devices/<other-id>/telemetry' -m '{}'` | Publish denied; other device receives nothing | NOT RUN | pending | NOT RUN |
| N3 | Subscribe to `devices/<other-id>/config` with this device identity | Subscription denied or no delivery; receiver sees no unauthorized message | NOT RUN | pending | NOT RUN |
| N4 | Attempt CONNECT using another device's client ID | Broker refuses connection | NOT RUN | pending | NOT RUN |
| N5 | Send malformed JSON, missing field, string interval, interval 9/3601, and version 0 on own config topic | Each rejected without crash or persisted-value change | NOT RUN | pending | NOT RUN |
| N6 | Send valid version 1 config with interval 120, reboot, inspect next telemetry timing | 120 s applied and retained after reboot | NOT RUN | pending | NOT RUN |
| N7 | Connect nRF Connect, inspect all GATT characteristics, try write to status | Status read/notify works; no secrets or writable config; write rejected | NOT RUN | pending | NOT RUN |
| N8 | Serve OTA image from HTTPS host using unrelated CA/hostname | TLS validation fails; current firmware keeps running | NOT RUN | pending | NOT RUN |
| N9 | Trigger OTA with malformed/wrong URL and with a deliberately failing self-test image | Download rejected or new image rolls back to prior version | NOT RUN | pending | NOT RUN |
| N10 | Sign firmware with OpenSSL, verify; modify one byte and verify; verify with a different key | Original valid; tampered and wrong-key verification fail | NOT RUN | pending | NOT RUN |
| N11 | Search package for credential values and `PRIVATE KEY`; inspect git history if later placed in Git | No secrets in deliverable/logs/history | NOT RUN | pending | NOT RUN |
| N12 | Connect using wrong CA and wrong hostname; compare with correct CA/hostname | Wrong trust/name fails; correct endpoint can connect | NOT RUN | pending | NOT RUN |
| P1 | Positive telemetry check against broker client and known load/multimeter | JSON fields match serial and measured load within stated tolerance (record instrument/tolerance) | NOT RUN | pending | NOT RUN |
| P2 | BLE notification/disconnect/reconnect and valid config persistence | Normal operation continues; reconnect works; setting persists | NOT RUN | pending | NOT RUN |
| P3 | OTA version A → B with valid HTTPS endpoint | New version boots, self-test passes, slot/version changes | NOT RUN | pending | NOT RUN |

Use the provider's test client when Mosquitto CLI cannot express the selected auth scheme. Redact host account identifiers and credentials in captured evidence. Record exact command/action, date, firmware version, expected outcome before running, actual outcome and screenshot/log filename.

## AI security review

No external AI audit findings have been reproduced on hardware/broker yet. Findings below are review hypotheses, not confirmed vulnerabilities.

| Finding | Reproduction | Evidence | Verdict | Fix and retest |
|---|---|---|---|---|
| Verify actual HiveMQ plan ACL behavior; some plans may not provide required per-credential topic restrictions | Configure a second test identity and run N2–N4 against own account | pending | NEEDS EVIDENCE | If restrictions cannot be enforced, move to AWS IoT Core scoped per-device policies; rerun N1–N4 |
| Confirm OTA boot rollback is enabled in the selected ESP32 core/sdkconfig and partition layout | Inspect build config, then run N9/P3 | pending | NEEDS EVIDENCE | Enable rollback configuration and validate with fault image; rerun OTA tests |
