#pragma once
#include <Arduino.h>

#define SD_FREQ 4000000
#define EPD_WIDTH 800
#define EPD_HEIGHT 480
#define ROW_BYTES (EPD_WIDTH / 2)             // 400
#define IMAGE_BYTES (ROW_BYTES * EPD_HEIGHT)  // 192 000
#define SLEEP_MINUTES 5

#define EPD_BLACK  0x0
#define EPD_WHITE  0x1
#define EPD_YELLOW 0x2 // No images in sd card
#define EPD_RED    0x3 // No sd card
#define EPD_BLUE   0x5 // Unused
#define EPD_GREEN  0x6 // Unused