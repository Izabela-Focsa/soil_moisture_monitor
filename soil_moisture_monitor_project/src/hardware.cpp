#include "hardware.h"

#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <SoftwareSerial.h>
#include <LiquidCrystal_I2C.h>
#include <RTClib.h>

#include "config.h"

static LiquidCrystal_I2C lcd(LCD_I2C_ADDRESS, LCD_COLUMNS, LCD_ROWS);
static RTC_DS3231 rtc;
static SoftwareSerial bluetooth(PIN_BT_RX, PIN_BT_TX);

static bool sdReady = false;

static void lcdPrintLine(uint8_t row, const char* text) {
  char buffer[17];
  uint8_t i = 0;

  for (; i < 16 && text[i] != '\0'; i++) {
    buffer[i] = text[i];
  }

  for (; i < 16; i++) {
    buffer[i] = ' ';
  }

  buffer[16] = '\0';

  lcd.setCursor(0, row);
  lcd.print(buffer);
}

static void print2Digits(Stream &out, int value) {
  if (value < 10) {
    out.print('0');
  }
  out.print(value);
}

static void printDateTime(Stream &out, const DateTime &now) {
  out.print(now.year());
  out.print('-');
  print2Digits(out, now.month());
  out.print('-');
  print2Digits(out, now.day());
  out.print(' ');
  print2Digits(out, now.hour());
  out.print(':');
  print2Digits(out, now.minute());
  out.print(':');
  print2Digits(out, now.second());
}

static void writeCsvHeaderIfNeeded() {
  if (!sdReady) {
    return;
  }

  if (!SD.exists(LOG_FILE_NAME)) {
    File file = SD.open(LOG_FILE_NAME, FILE_WRITE);
    if (file) {
      file.println(F("date,time,adc,humidity,status,average,min,max,trend,delta_from_first,dry_count,count"));
      file.close();
    }
  }
}

void initHardware() {
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);

  digitalWrite(PIN_LED, LOW);
  digitalWrite(PIN_BUZZER, LOW);

  Serial.begin(9600);
  bluetooth.begin(9600);

  Wire.begin();

  lcd.init();
  lcd.backlight();

  if (!rtc.begin()) {
    Serial.println(F("ERROR: RTC DS3231 not found."));
  } else {
    if (rtc.lostPower()) {
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
  }

  sdReady = SD.begin(PIN_SD_CS);
  if (!sdReady) {
    Serial.println(F("WARNING: SD card not ready."));
  } else {
    writeCsvHeaderIfNeeded();
  }

  showStartupScreen();
}

bool isSdReady() {
  return sdReady;
}

bool buttonPressedEvent() {
  static bool lastReading = HIGH;
  static bool stableState = HIGH;
  static unsigned long lastDebounceTime = 0;

  bool reading = digitalRead(PIN_BUTTON);

  if (reading != lastReading) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > BUTTON_DEBOUNCE_MS) {
    if (reading != stableState) {
      stableState = reading;

      if (stableState == LOW) {
        lastReading = reading;
        return true;
      }
    }
  }

  lastReading = reading;
  return false;
}

int readSoilAdc() {
  return analogRead(PIN_SOIL_SENSOR);
}

int convertAdcToHumidityPercent(int adcValue) {
  long humidity = map(adcValue, SENSOR_DRY_ADC, SENSOR_WET_ADC, 0, 100);
  humidity = constrain(humidity, 0, 100);
  return (int)humidity;
}

void setAlerts(bool systemActive, bool isDry) {
  if (systemActive && isDry) {
    digitalWrite(PIN_LED, HIGH);
    digitalWrite(PIN_BUZZER, HIGH);
  } else {
    digitalWrite(PIN_LED, LOW);
    digitalWrite(PIN_BUZZER, LOW);
  }
}

void showStartupScreen() {
  lcdPrintLine(0, "Monitor planta");
  lcdPrintLine(1, "Pornire...");
  delay(1000);
}

void showStandbyScreen() {
  lcdPrintLine(0, "Sistem oprit");
  lcdPrintLine(1, "Apasa buton");
}

void updateLcd(int humidityPercent, const char* status, const MoistureStats &stats) {
  char line1[17];
  char line2[17];

  snprintf(line1, sizeof(line1), "Umid:%3d%% %s", humidityPercent, status);

  if (stats.count > 0) {
    snprintf(line2, sizeof(line2), "Med:%3d Min:%3d", getAverageHumidity(stats), stats.minimum);
  } else {
    snprintf(line2, sizeof(line2), "Astept date...");
  }

  lcdPrintLine(0, line1);
  lcdPrintLine(1, line2);
}

void logMeasurementToSd(
  const DateTime &now,
  int adcValue,
  int humidityPercent,
  const char* status,
  const MoistureStats &stats
) {
  if (!sdReady) {
    return;
  }

  File file = SD.open(LOG_FILE_NAME, FILE_WRITE);
  if (!file) {
    Serial.println(F("WARNING: Could not open CSV file."));
    return;
  }

  file.print(now.year());
  file.print('-');
  if (now.month() < 10) file.print('0');
  file.print(now.month());
  file.print('-');
  if (now.day() < 10) file.print('0');
  file.print(now.day());
  file.print(',');

  if (now.hour() < 10) file.print('0');
  file.print(now.hour());
  file.print(':');
  if (now.minute() < 10) file.print('0');
  file.print(now.minute());
  file.print(':');
  if (now.second() < 10) file.print('0');
  file.print(now.second());
  file.print(',');

  file.print(adcValue);
  file.print(',');
  file.print(humidityPercent);
  file.print(',');
  file.print(status);
  file.print(',');
  file.print(getAverageHumidity(stats));
  file.print(',');
  file.print(stats.minimum);
  file.print(',');
  file.print(stats.maximum);
  file.print(',');
  file.print(getTrend(stats));
  file.print(',');
  file.print(getDeltaFromFirst(stats));
  file.print(',');
  file.print(stats.dryCount);
  file.print(',');
  file.println(stats.count);

  file.close();
}

void sendBluetoothReport(
  const DateTime &now,
  int adcValue,
  int humidityPercent,
  const char* status,
  const MoistureStats &stats
) {
  Stream* outputs[2] = { &Serial, &bluetooth };

  for (uint8_t i = 0; i < 2; i++) {
    Stream &out = *outputs[i];

    out.println(F("----------------"));
    out.print(F("Timp: "));
    printDateTime(out, now);
    out.println();

    out.print(F("ADC: "));
    out.println(adcValue);

    out.print(F("Umiditate: "));
    out.print(humidityPercent);
    out.println(F("%"));

    out.print(F("Status: "));
    out.println(status);

    out.print(F("Media: "));
    out.print(getAverageHumidity(stats));
    out.println(F("%"));

    out.print(F("Minim: "));
    out.print(stats.minimum);
    out.println(F("%"));

    out.print(F("Maxim: "));
    out.print(stats.maximum);
    out.println(F("%"));

    out.print(F("Tendinta: "));
    out.println(getTrend(stats));

    out.print(F("Diferenta fata de start: "));
    out.print(getDeltaFromFirst(stats));
    out.println(F(" pct"));

    out.print(F("Masuratori sol uscat: "));
    out.println(stats.dryCount);

    out.print(F("SD: "));
    out.println(sdReady ? F("OK") : F("EROARE"));
  }
}

DateTime getCurrentTime() {
  return rtc.now();
}
