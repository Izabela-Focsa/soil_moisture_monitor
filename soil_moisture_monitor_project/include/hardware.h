#pragma once

#include <Arduino.h>
#include <RTClib.h>
#include "statistics.h"

void initHardware();

bool isSdReady();
bool buttonPressedEvent();

int readSoilAdc();
int convertAdcToHumidityPercent(int adcValue);

void setAlerts(bool systemActive, bool isDry);

void showStartupScreen();
void showStandbyScreen();
void updateLcd(int humidityPercent, const char* status, const MoistureStats &stats);

void logMeasurementToSd(
  const DateTime &now,
  int adcValue,
  int humidityPercent,
  const char* status,
  const MoistureStats &stats
);

void sendBluetoothReport(
  const DateTime &now,
  int adcValue,
  int humidityPercent,
  const char* status,
  const MoistureStats &stats
);

DateTime getCurrentTime();
