#include "ScaleReader.h"

#include <math.h>
#include <stdlib.h>

ScaleReader::ScaleReader(const ControlConfig& cfg) : cfg_(cfg) {}

ScaleReading ScaleReader::parseLine(const String& line) {
  String payload = line;
  payload.trim();
  if (payload.length() == 0) {
    return {};
  }

  int lastComma = payload.lastIndexOf(',');
  if (lastComma >= 0) {
    payload = payload.substring(lastComma + 1);
    payload.trim();
  }

  return parsePayload(payload);
}

ScaleReading ScaleReader::parsePayload(String payload) {
  payload.trim();
  if (payload.length() == 0) {
    return {};
  }

  String unit;
  int lastSpace = payload.lastIndexOf(' ');
  if (lastSpace >= 0) {
    unit = payload.substring(lastSpace + 1);
    payload = payload.substring(0, lastSpace);
  }
  unit.trim();
  payload.trim();

  bool ok = false;
  float value = extractValue(payload, ok);
  if (!ok || !isfinite(value)) {
    return {};
  }

  unit.toLowerCase();
  float liters = value;
  if (unit == "g") {
    liters = value / 1000.0f;
  } else if (unit == "kg" || unit.length() == 0) {
    liters = value;
  } else if (unit == "t") {
    liters = value * 1000.0f;
  } else {
    return {};
  }

  if (liters < cfg_.minValidLiters || liters > cfg_.maxValidLiters) {
    return {};
  }

  ScaleReading reading;
  reading.valid = true;
  reading.liters = liters;
  return reading;
}

float ScaleReader::extractValue(const String& token, bool& ok) const {
  ok = false;
  if (token.length() == 0) {
    return 0.0f;
  }

  char* endPtr = nullptr;
  float value = strtof(token.c_str(), &endPtr);
  if (endPtr == token.c_str()) {
    return 0.0f;
  }
  while (*endPtr == ' ') {
    ++endPtr;
  }
  if (*endPtr != '\0') {
    return 0.0f;
  }
  ok = true;
  return value;
}

float ScaleReader::pushSample(float liters) {
  if (cfg_.movingAverageSamples == 0) {
    return liters;
  }
  if (cfg_.movingAverageSamples > kMaxSamples) {
    return liters;
  }

  if (sampleCount_ < cfg_.movingAverageSamples) {
    buffer_[sampleCount_] = liters;
    sum_ += liters;
    sampleCount_++;
  } else {
    float old = buffer_[index_];
    sum_ -= old;
    buffer_[index_] = liters;
    sum_ += liters;
    index_ = (index_ + 1) % cfg_.movingAverageSamples;
  }

  if (sampleCount_ == cfg_.movingAverageSamples) {
    index_ %= cfg_.movingAverageSamples;
  }

  return currentAverage();
}

float ScaleReader::currentAverage() const {
  if (sampleCount_ == 0) {
    return NAN;
  }
  return sum_ / static_cast<float>(sampleCount_);
}

void ScaleReader::reset() {
  sampleCount_ = 0;
  index_ = 0;
  sum_ = 0.0f;
}
