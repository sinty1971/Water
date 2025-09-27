#pragma once

#include <Arduino.h>
#include "config.h"

class PumpController {
 public:
  enum class State {
    Idle,
    Filling,
    Holding,
    Fault
  };

  struct Status {
    State state;
    bool pumpOn;
    bool dataTimedOut;
    bool faultActive;
  };

  PumpController(uint8_t pumpPin, const ControlConfig& cfg);

  void begin();
  Status update(bool hasAverage,
                float averageLiters,
                unsigned long lastDataMs,
                unsigned long nowMs);
  void clearFault();

 private:
  void transitionTo(State next, unsigned long nowMs, const char* reason = nullptr);
  void requestPump(bool on, unsigned long nowMs);

  const ControlConfig& cfg_;
  const uint8_t pumpPin_;
  State state_ = State::Idle;
  bool pumpOn_ = false;
  unsigned long lastSwitchMs_ = 0;
  unsigned long lastPumpOnMs_ = 0;
  bool lastDataTimedOut_ = false;
};

const __FlashStringHelper* toString(PumpController::State state);
