#include "statistics.h"

void resetStats(MoistureStats &stats) {
  stats.initialized = false;
  stats.count = 0;
  stats.sum = 0;
  stats.minimum = 100;
  stats.maximum = 0;
  stats.first = 0;
  stats.previous = 0;
  stats.current = 0;
  stats.dryCount = 0;
}

void updateStats(MoistureStats &stats, int humidityPercent, bool isDry) {
  if (!stats.initialized) {
    stats.initialized = true;
    stats.first = humidityPercent;
    stats.previous = humidityPercent;
    stats.current = humidityPercent;
    stats.minimum = humidityPercent;
    stats.maximum = humidityPercent;
  } else {
    stats.previous = stats.current;
    stats.current = humidityPercent;

    if (humidityPercent < stats.minimum) {
      stats.minimum = humidityPercent;
    }

    if (humidityPercent > stats.maximum) {
      stats.maximum = humidityPercent;
    }
  }

  stats.sum += humidityPercent;
  stats.count++;

  if (isDry) {
    stats.dryCount++;
  }
}

int getAverageHumidity(const MoistureStats &stats) {
  if (stats.count == 0) {
    return 0;
  }

  return (int)(stats.sum / (long)stats.count);
}

int getDeltaFromFirst(const MoistureStats &stats) {
  if (!stats.initialized) {
    return 0;
  }

  return stats.current - stats.first;
}

const char* getTrend(const MoistureStats &stats) {
  if (!stats.initialized || stats.count < 2) {
    return "STABIL";
  }

  int diff = stats.current - stats.previous;

  if (diff > 2) {
    return "CRESTERE";
  }

  if (diff < -2) {
    return "SCADERE";
  }

  return "STABIL";
}
