# Privacy and retention

## Data inventory

| Field | Purpose | Personal data? | Collection and retention |
|---|---|---|---|
| `device_id` (factory MAC-derived) | Route telemetry and associate device policy | Persistent device identifier; can be linkable | Sent with every telemetry/status record; retain in broker only as long as operationally needed, target 30 days |
| `fw` | Diagnose deployed firmware and rollback | No | Sent with telemetry/status; target 30 days |
| `voltage_V` | Monitor low-voltage supply | No direct personal data; may reveal equipment state | Sampled locally; publish at configured interval; broker target 30 days |
| `current_mA` | Monitor load current | No direct personal data; may reveal usage | Same as above |
| `power_mW` | Monitor energy use/load behavior | No direct personal data; usage pattern can be sensitive | Same as above |
| `report_interval_s` and config version | Operate and audit remote sampling configuration | No | Store current value in NVS until replaced/reset; broker config history target 30 days |
| Wi-Fi SSID/password and broker username/password | Network and broker authentication | Credentials, sensitive | Development fallback in ignored local `secrets.h` compiled into firmware; never telemetry/log/BLE. Revoke at broker and reflash/erase device when decommissioned. |

No email address, phone identifier, precise location, Wi-Fi SSID or personal profile is transmitted. No audio/video or user tracking is collected. A MAC-derived device ID is treated as pseudonymous and access-controlled, not anonymous.

## Retention and deletion

Use broker-side retention only if operationally required; otherwise publish non-retained telemetry. Configure broker history/log retention to no more than 30 days for this lab. Keep local serial evidence only through assessment and delete it afterward. Delete test credentials and revoke the broker identity when the device is decommissioned. Flash erase removes NVS but does not revoke a copied credential; revoke it at the broker too. Verify the chosen HiveMQ plan's logging/retention controls and record the setting before deployment.
