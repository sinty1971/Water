#include "PumpController.h"

PumpController::PumpController(uint8_t pumpPin, const ControlConfig& cfg)
    : cfg_(cfg), pumpPin_(pumpPin) {}

void PumpController::begin() {
  pinMode(pumpPin_, OUTPUT);
  digitalWrite(pumpPin_, LOW);
  state_ = State::Idle;
  pumpOn_ = false;
  lastSwitchMs_ = millis();
  lastPumpOnMs_ = 0;
  lastDataTimedOut_ = false;
}

void PumpController::clearFault() {
  if (state_ == State::Fault) {
    state_ = State::Idle;
    SerialUSB.println(F("FAULT cleared"));
  }
}

PumpController::Status PumpController::update(bool hasAverage,
                                              float averageLiters,
                                              unsigned long lastDataMs,
                                              unsigned long nowMs) {
  bool dataTimedOut = (nowMs - lastDataMs) > cfg_.dataTimeoutMs;

  if (pumpOn_ && cfg_.maxOnMs > 0 && (nowMs - lastPumpOnMs_) > cfg_.maxOnMs) {
    transitionTo(State::Fault, nowMs, "max on time");
    requestPump(false, nowMs);
  }

  if (dataTimedOut && !lastDataTimedOut_) {
    SerialUSB.println(F("WARNING: scale data timeout"));
  }
  lastDataTimedOut_ = dataTimedOut;

  if (state_ == State::Fault) {
    requestPump(false, nowMs);
  }

  if (dataTimedOut && state_ != State::Fault) {
    if (pumpOn_) {
      requestPump(false, nowMs);
    }
    if (state_ != State::Idle) {
      transitionTo(State::Idle, nowMs, "data timeout");
    }
  }

  if (state_ != State::Fault && hasAverage && !dataTimedOut) {
    float onThreshold = cfg_.targetLiters - cfg_.hysteresisLow;
    float offThreshold = cfg_.targetLiters + cfg_.hysteresisHigh;

    switch (state_) {
      case State::Idle:
        if (averageLiters < onThreshold) {
          transitionTo(State::Filling, nowMs, "below lower threshold");
          requestPump(true, nowMs);
        }
        break;
      case State::Filling:
        if (averageLiters > offThreshold) {
          transitionTo(State::Holding, nowMs, "reached upper threshold");
          requestPump(false, nowMs);
        }
        break;
      case State::Holding:
        if (averageLiters < onThreshold) {
          transitionTo(State::Filling, nowMs, "below lower threshold");
          requestPump(true, nowMs);
        }
        break;
      case State::Fault:
        break;
    }
  }

  Status status{};
  status.state = state_;
  status.pumpOn = pumpOn_;
  status.dataTimedOut = dataTimedOut;
  status.faultActive = (state_ == State::Fault);
  return status;
}

void PumpController::transitionTo(State next, unsigned long nowMs, const char* reason) {
  if (state_ == next) {
    return;
  }
  SerialUSB.print(F("STATE "));
  SerialUSB.print(toString(state_));
  SerialUSB.print(F(" -> "));
  SerialUSB.print(toString(next));
  if (reason) {
    SerialUSB.print(F(" ("));
    SerialUSB.print(reason);
    SerialUSB.print(F(")"));
  }
  SerialUSB.println();
  state_ = next;
  if (next == State::Fault) {
    SerialUSB.println(F("FAULT: pump locked out"));
  }
}

void PumpController::requestPump(bool on, unsigned long nowMs) {
  if (on == pumpOn_) {
    return;
  }
  unsigned long elapsed = nowMs - lastSwitchMs_;
  if (on && elapsed < cfg_.minOffMs) {
    return;
  }
  if (!on && elapsed < cfg_.minOnMs) {
    return;
  }

  pumpOn_ = on;
  digitalWrite(pumpPin_, pumpOn_ ? HIGH : LOW);
  lastSwitchMs_ = nowMs;
  if (pumpOn_) {
    lastPumpOnMs_ = nowMs;
  }
  SerialUSB.print(F("PUMP "));
  SerialUSB.println(pumpOn_ ? F("ON") : F("OFF"));
}

const __FlashStringHelper* toString(PumpController::State state) {
  switch (state) {
    case PumpController::State::Idle:
      return F("IDLE");
    case PumpController::State::Filling:
      return F("FILLING");
    case PumpController::State::Holding:
      return F("HOLDING");
    case PumpController::State::Fault:
      return F("FAULT");
  }
  return F("UNKNOWN");
}
