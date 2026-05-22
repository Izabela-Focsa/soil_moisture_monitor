#include <Arduino.h>

#include "config.h"
#include "statistics.h"
#include "hardware.h"

static bool systemActive = SYSTEM_STARTS_ACTIVE;

static MoistureStats stats;

static int currentAdc = 0;
static int currentHumidity = 0;
static bool currentDry = false;
static const char* currentStatus = "OK";

static unsigned long lastMeasureMs = 0;
static unsigned long lastLcdMs = 0;
static unsigned long lastSdLogMs = 0;
static unsigned long lastBtSendMs = 0;

static void takeMeasurement() {
  currentAdc = readSoilAdc();
  currentHumidity = convertAdcToHumidityPercent(currentAdc);

  currentDry = currentHumidity < HUMIDITY_THRESHOLD_PERCENT;
  currentStatus = currentDry ? "USCAT" : "OK";

  updateStats(stats, currentHumidity, currentDry);
  setAlerts(systemActive, currentDry);
}

void setup() {
  resetStats(stats);
  initHardware();

  unsigned long now = millis();
  lastMeasureMs = now - MEASURE_INTERVAL_MS;
  lastLcdMs = now - LCD_INTERVAL_MS;
  lastSdLogMs = now - SD_LOG_INTERVAL_MS;
  lastBtSendMs = now - BT_SEND_INTERVAL_MS;

  if (!systemActive) {
    showStandbyScreen();
  }
}

void loop() {
  if (buttonPressedEvent()) {
    systemActive = !systemActive;

    if (systemActive) {
      resetStats(stats);
      Serial.println(F("System ON"));
    } else {
      setAlerts(false, false);
      showStandbyScreen();
      Serial.println(F("System OFF"));
    }
  }

  if (!systemActive) {
    return;
  }

  unsigned long nowMs = millis();

  if (nowMs - lastMeasureMs >= MEASURE_INTERVAL_MS) {
    lastMeasureMs = nowMs;
    takeMeasurement();
  }

  if (nowMs - lastLcdMs >= LCD_INTERVAL_MS) {
    lastLcdMs = nowMs;
    updateLcd(currentHumidity, currentStatus, stats);
  }

  if (nowMs - lastSdLogMs >= SD_LOG_INTERVAL_MS) {
    lastSdLogMs = nowMs;
    DateTime now = getCurrentTime();
    logMeasurementToSd(now, currentAdc, currentHumidity, currentStatus, stats);
  }

  if (nowMs - lastBtSendMs >= BT_SEND_INTERVAL_MS) {
    lastBtSendMs = nowMs;
    DateTime now = getCurrentTime();
    sendBluetoothReport(now, currentAdc, currentHumidity, currentStatus, stats);
  }
}
