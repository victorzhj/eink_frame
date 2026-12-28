#pragma once
#include <Arduino.h>

#define DEBUG 1

#if DEBUG
  #define LOG(...) Serial.printf(__VA_ARGS__)
#else
  #define LOG(...)
#endif