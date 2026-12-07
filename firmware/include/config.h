#pragma once
#include <Arduino.h>
static constexpr uint32_t kDefaultIntervalS = 60;
static constexpr uint32_t kMinIntervalS = 10;
static constexpr uint32_t kMaxIntervalS = 3600;
static constexpr uint32_t kConfigVersion = 1;
static constexpr uint32_t kSensorPeriodMs = 1000;
static constexpr uint8_t kSdaPin = 8;
static constexpr uint8_t kSclPin = 9;
static constexpr uint8_t kOtaButtonPin = 0;
static constexpr char kFirmwareVersion[] = "1.0.0";
static constexpr char kBleServiceUuid[] = "8b7e6d4c-1a2b-4c3d-9e5f-60718293a4b5";
static constexpr char kBleStatusUuid[] = "8b7e6d4d-1a2b-4c3d-9e5f-60718293a4b5";
