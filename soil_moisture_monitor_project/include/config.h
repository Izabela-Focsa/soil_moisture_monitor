#pragma once

#include <Arduino.h>

// Pini proiect
const uint8_t PIN_SOIL_SENSOR = A0;
const uint8_t PIN_BUTTON = 2;

const uint8_t PIN_BT_RX = 5; // Arduino RX: primeste de la HC-05 TXD
const uint8_t PIN_BT_TX = 6; // Arduino TX: trimite spre HC-05 RXD prin divizor

const uint8_t PIN_LED = 7;
const uint8_t PIN_BUZZER = 8;

const uint8_t PIN_SD_CS = 10;
// Arduino UNO SPI: D11=MOSI, D12=MISO, D13=SCK
// Arduino UNO I2C: A4=SDA, A5=SCL

// LCD
const uint8_t LCD_I2C_ADDRESS = 0x27; // daca nu merge, incearca 0x3F
const uint8_t LCD_COLUMNS = 16;
const uint8_t LCD_ROWS = 2;

// Calibrare senzor - modifica dupa valorile tale reale
const int SENSOR_DRY_ADC = 750; // valoare in sol uscat / aer
const int SENSOR_WET_ADC = 350; // valoare in sol umed

const int HUMIDITY_THRESHOLD_PERCENT = 35;

// Timpi
const unsigned long MEASURE_INTERVAL_MS = 1000;
const unsigned long LCD_INTERVAL_MS = 1000;
const unsigned long SD_LOG_INTERVAL_MS = 10000;
const unsigned long BT_SEND_INTERVAL_MS = 3000;
const unsigned long BUTTON_DEBOUNCE_MS = 250;

const bool SYSTEM_STARTS_ACTIVE = true;

const char LOG_FILE_NAME[] = "umid.csv";
