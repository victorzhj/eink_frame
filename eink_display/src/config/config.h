#pragma once
#include <Arduino.h>

#define SD_FREQ 4000000
#define EPD_WIDTH 800
#define EPD_HEIGHT 480
#define ROW_BYTES (EPD_WIDTH / 2)             // 400
#define IMAGE_BYTES (ROW_BYTES * EPD_HEIGHT)  // 192 000