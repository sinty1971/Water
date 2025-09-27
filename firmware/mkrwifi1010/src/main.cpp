#include <Arduino.h>
#include <stdlib.h>

#include "PumpController.h"
#include "ScaleReader.h"
#include "config.h"

namespace {
ControlConfig g_config;
PinConfig g_pins;
ScaleReader g_scale(g_config);
PumpController g_controller(g_pins.pumpSsrPin, g_config);

unsigned long g_lastDataMs = 0;
float g_lastAverage = NAN;
bool g_averageValid = false;

void printStatus(const PumpController::Status& status) {
  SerialUSB.print(F("STATE="));
  SerialUSB.print(toString(status.state));
  SerialUSB.print(F(" PUMP="));
  SerialUSB.print(status.pumpOn ? F("ON") : F("OFF"));
  SerialUSB.print(F(" AVG="));
  if (g_averageValid && isfinite(g_lastAverage)) {
    SerialUSB.print(g_lastAverage, 3);
    SerialUSB.print(F(" L"));
  } else {
    SerialUSB.print(F("---"));
  }
  SerialUSB.print(F(" TARGET="));
  SerialUSB.print(g_config.targetLiters, 3);
  if (status.dataTimedOut) {
    SerialUSB.print(F(" TIMEOUT"));
  }
  if (status.faultActive) {
    SerialUSB.print(F(" FAULT"));
  }
  SerialUSB.println();
}

float parseUsbFloat(const String& token, bool& ok) {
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

void handleUsbCommand(const String& line, const PumpController::Status& status) {
  String cmd = line;
  cmd.trim();
  if (cmd.length() == 0) {
    return;
  }

  if (cmd.equalsIgnoreCase("status")) {
    printStatus(status);
    return;
  }

  if (cmd.equalsIgnoreCase("reset avg")) {
    g_scale.reset();
    g_averageValid = false;
    SerialUSB.println(F("Average buffer cleared"));
    return;
  }

  if (cmd.equalsIgnoreCase("clear fault")) {
    g_controller.clearFault();
    return;
  }

  if (cmd.startsWith("set target")) {
    String valueToken = cmd.substring(String("set target").length());
    valueToken.trim();
    bool ok = false;
    float value = parseUsbFloat(valueToken, ok);
    if (ok && value >= g_config.minValidLiters && value <= g_config.maxValidLiters) {
      g_config.targetLiters = value;
      SerialUSB.print(F("Target updated to "));
      SerialUSB.print(value, 3);
      SerialUSB.println(F(" L"));
    } else {
      SerialUSB.println(F("Invalid target"));
    }
    return;
  }

  SerialUSB.println(F("Unknown command"));
}
}  // namespace

void setup() {
  SerialUSB.begin(115200);
  while (!SerialUSB) {
    ;
  }

  SerialUSB.println(F("Water Auto-Measure (MKR WiFi 1010)"));
  SerialUSB.println(F("Commands: status | set target <L> | reset avg | clear fault"));

  Serial1.begin(2400, SERIAL_7E2);
  g_controller.begin();
  g_lastDataMs = millis();
}

void loop() {
  bool newAverage = false;
  unsigned long now = millis();

  while (Serial1.available()) {
    String line = Serial1.readStringUntil('\n');
    unsigned long lineTs = millis();
    g_lastDataMs = lineTs;

    ScaleReading reading = g_scale.parseLine(line);
    if (reading.valid) {
      float avg = g_scale.pushSample(reading.liters);
      g_lastAverage = avg;
      g_averageValid = isfinite(avg);
      newAverage = true;

      SerialUSB.print(F("L="));
      SerialUSB.print(reading.liters, 3);
      SerialUSB.print(F(" Avg="));
      if (g_averageValid) {
        SerialUSB.print(g_lastAverage, 3);
      } else {
        SerialUSB.print(F("---"));
      }
      SerialUSB.println(F(" L"));
    } else {
      SerialUSB.print(F("Invalid line: "));
      SerialUSB.println(line);
    }
  }

  now = millis();
  PumpController::Status status =
      g_controller.update(g_averageValid && newAverage, g_lastAverage, g_lastDataMs, now);

  if (SerialUSB.available()) {
    String cmd = SerialUSB.readStringUntil('\n');
    handleUsbCommand(cmd, status);
  }

  if (!newAverage && (now - g_lastDataMs) > g_config.dataTimeoutMs) {
    // ループ遅延調整用に短い休止
    delay(10);
  }
}
