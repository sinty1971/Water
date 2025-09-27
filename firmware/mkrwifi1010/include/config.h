#pragma once

#include <Arduino.h>

struct ControlConfig {
  float targetLiters = 15.0f;
  float hysteresisLow = 0.2f;
  float hysteresisHigh = 0.2f;
  unsigned long minOnMs = 2000UL;
  unsigned long minOffMs = 2000UL;
  unsigned long dataTimeoutMs = 2000UL;
  unsigned long maxOnMs = 120000UL;  // 2分連続運転上限
  float minValidLiters = 0.0f;
  float maxValidLiters = 30.0f;
  uint8_t movingAverageSamples = 15;
};

struct PinConfig {
  uint8_t pumpSsrPin = 5;  // デジタル5番
};
