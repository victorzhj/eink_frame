#include "battery.h"

Battery::Battery(uint8_t pin_battery_voltage)
    : _pinBatteryVoltage(pin_battery_voltage)
{
}

uint8_t Battery::batteryPercent() {
  uint32_t sum = 0;
  for (int i = 0; i < BATTERY_SAMPLING_COUNT; i++) {
    sum += analogReadMilliVolts(_pinBatteryVoltage);
  }
  uint32_t mv =  (sum / BATTERY_SAMPLING_COUNT) * 2;
  LOG("Battery voltage: %lu mV\n", mv);
  if (mv >= 4350) return 100;
  if (mv >= 4050) return 75;
  if (mv >= 3850) return 50;
  if (mv >= 3650) return 25;
  return 5;
}