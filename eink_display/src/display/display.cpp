#include "display.h"

static SPISettings epdSpi(4000000, MSBFIRST, SPI_MODE0);

RTC_DATA_ATTR static uint8_t shownWarning = NO_WARNING; 

Display::Display(uint8_t epd_cs, 
            uint8_t epd_rst, uint8_t epd_dc, uint8_t epd_busy, SPIClass& spi) :
    _spi(spi), _epdCs(epd_cs), _epdRst(epd_rst), _epdDc(epd_dc), _epdBusy(epd_busy)
{ 
}

void Display::showImage(uint8_t* imageBuf, uint8_t level) {
  LOG("Showing image\n");
  init();
  sendImageToEPD(level, imageBuf);
  refresh();
  sleep();
  shownWarning = NO_WARNING;
}

void Display::transferWarningColor(uint8_t color) {
  if (shownWarning == color) {
    LOG("Warning already shown\n");
    return;
  }
 
  LOG("Showing warning\n");
  init();
  command(0x10);
  static uint8_t rowBuff[ROW_BYTES];
  memset(rowBuff, (color << 4) | color, ROW_BYTES);
  for (int row = 0; row < EPD_HEIGHT; row++) {
    dataBlock(rowBuff, ROW_BYTES);
  }
  refresh();
  sleep();
  shownWarning = color;
}

void Display::command(const uint8_t cmd) {
  digitalWrite(_epdDc, LOW);
  digitalWrite(_epdCs, LOW);
  _spi.beginTransaction(epdSpi);
  _spi.transfer(cmd);
  _spi.endTransaction();
  digitalWrite(_epdCs, HIGH);
}

void Display::data(const uint8_t value) {
  digitalWrite(_epdDc, HIGH);
  digitalWrite(_epdCs, LOW);
  _spi.beginTransaction(epdSpi);
  _spi.transfer(value);
  _spi.endTransaction();
  digitalWrite(_epdCs, HIGH);
}
 
void Display::dataBlock(uint8_t* buff, size_t len) {
  digitalWrite(_epdDc, HIGH);
  digitalWrite(_epdCs, LOW);
  _spi.beginTransaction(epdSpi);
  _spi.writeBytes(buff, len);
  _spi.endTransaction();
  digitalWrite(_epdCs, HIGH);
}
 
bool Display::waitBusy(const char* what) {
  LOG("Waiting for BUSY (%s)...\n", what);
  unsigned long start = millis();
  while (digitalRead(_epdBusy) == LOW) {
    if (millis() - start > 60000) {
      LOG("TIMEOUT\n");
      return false;
    }
    delay(10);
  }
  LOG("done in %lu ms\n", millis() - start);
  return true;
}
 
void Display::reset() {
  digitalWrite(_epdRst, HIGH);
  delay(20);
  digitalWrite(_epdRst, LOW);
  delay(2);
  digitalWrite(_epdRst, HIGH);
  delay(20);
}
 
void Display::init() {
  reset();
  waitBusy("reset");
  delay(30);
  // Unlock controllers settings
  command(0xAA);
  data(0x49);
  data(0x55);
  data(0x20);
  data(0x08);
  data(0x09);
  data(0x18);
  // Power setting
  command(0x01);
  data(0x3F);
  // Basic panel configuration
  command(0x00);
  data(0x5F);
  data(0x69);
  // Power off sequence
  command(0x03);
  data(0x00);
  data(0x54);
  data(0x00);
  data(0x44);
  // Booster setting
  command(0x05);
  data(0x40);
  data(0x1F);
  data(0x1F);
  data(0x2C);
 
  command(0x06);
  data(0x6F);
  data(0x1F);
  data(0x17);
  data(0x49);
 
  command(0x08);
  data(0x6F);
  data(0x1F);
  data(0x1F);
  data(0x22);
  // Frame rate
  command(0x30);
  data(0x03);
  // Border and data interval
  command(0x50);
  data(0x3F);
  // TCON
  command(0x60);
  data(0x02);
  data(0x00);
  // Resolution
  command(0x61);
  data(0x03);
  data(0x20);
  data(0x01);
  data(0xE0);
  // No clue, from waveshare's code
  command(0x84);
  data(0x01);
  // Powersaving
  command(0xE3);
  data(0x2F);
 
  command(0x04);
  waitBusy("power on");
}
 
void Display::refresh() {
  command(0x04);
  waitBusy("power on");
 
  command(0x06);
  data(0x6F);
  data(0x1F);
  data(0x17);
  data(0x49);
 
  command(0x12);
  data(0x00);
  waitBusy("refresh (~25 s)");
 
  command(0x02);
  data(0x00);
  waitBusy("power off");
}
 
void Display::sleep() {
  command(0x02);
  data(0x00);
  waitBusy("power off");
  command(0x07);
  data(0xA5);
}

void Display::sendImageToEPD(uint8_t level, uint8_t* imageBuf) {
  static uint8_t rowBuff[ROW_BYTES];
  command(0x10);
  for (int row = 0; row < EPD_HEIGHT; row++) {
    memcpy(rowBuff, imageBuf + row * ROW_BYTES, ROW_BYTES);
    if (row >= ICON_NY && row < ICON_NY + ICON_W) {
      int ix = (ICON_NY + ICON_W - 1) - row;
      for (int iy = 0; iy < ICON_H; iy++) {
        setPixel(rowBuff, ICON_NX + iy, iconPixel(ix, iy, level));
      }
    }
    dataBlock(rowBuff, ROW_BYTES);
  }
}

void Display::setPixel(uint8_t *buf, int x, uint8_t color) {
  uint8_t &b = buf[x / 2];
  if (x % 2 == 0) {
    b = (b & 0x0F) | (color << 4);
  } else {
    b = (b & 0xF0) | color;
  }
}
 
uint8_t Display::iconPixel(int x, int y, uint8_t level) {
  bool inBody   = x >= 2 && x <= 41 && y >= 2 && y <= 21;
  bool inTip    = x >= 42 && x <= 45 && y >= 8 && y <= 15;
  bool inBorder = inBody && (x <= 3 || x >= 40 || y <= 3 || y >= 20);
  if (inTip || inBorder) return EPD_BLACK;
 
  if (x >= 6 && x <= 37 && y >= 6 && y <= 17) {
    int bars = level / 25;                 
    int filledTo = 6 + bars * 8;
    if (level <= 5) {
      filledTo = 8;
    }
    if (x < filledTo && (x - 6) % 8 != 7) {
      return bars >= 3 ? EPD_GREEN : (bars == 2 ? EPD_YELLOW : EPD_RED);
    }
  }
  return EPD_WHITE;
}