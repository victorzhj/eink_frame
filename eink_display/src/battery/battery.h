#pragma once
#include <Arduino.h>
#include "../debug/debug.h"
#include "../config/config.h"

#define BATTERY_SAMPLING_COUNT 32

class Battery
{
    public:
        Battery(uint8_t pin_battery_voltage);
        uint8_t batteryPercent(uint32_t mv);
        
    private:
        uint8_t _pinBatteryVoltage;
    };