#pragma once

#include <Arduino.h>
#include "config.h"

struct ScaleReading {
  bool valid = false;
  float liters = 0.0f;
};

class ScaleReader {
 public:
  explicit ScaleReader(const ControlConfig& cfg);

  ScaleReading parseLine(const String& line);
  float pushSample(float liters);
  bool hasSamples() const { return sampleCount_ > 0; }
  float currentAverage() const; 
  void reset();

 private:
  ScaleReading parsePayload(String payload);
  float extractValue(const String& token, bool& ok) const;

  const ControlConfig& cfg_;
  static constexpr size_t kMaxSamples = 32;
  float buffer_[kMaxSamples];
  size_t index_ = 0;
  size_t sampleCount_ = 0;
  float sum_ = 0.0f;
};
