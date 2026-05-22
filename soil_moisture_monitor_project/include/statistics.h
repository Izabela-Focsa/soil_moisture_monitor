#pragma once

#include <Arduino.h>

struct MoistureStats {
  bool initialized;
  unsigned long count;
  long sum;
  int minimum;
  int maximum;
  int first;
  int previous;
  int current;
  unsigned long dryCount;
};

void resetStats(MoistureStats &stats);
void updateStats(MoistureStats &stats, int humidityPercent, bool isDry);
int getAverageHumidity(const MoistureStats &stats);
int getDeltaFromFirst(const MoistureStats &stats);
const char* getTrend(const MoistureStats &stats);
