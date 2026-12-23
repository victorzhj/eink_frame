#include <SPI.h>
#include <SD.h>
 
#define BOARD_XIAO 1
#define DEBUG 1
#define NO_WARNING 0xFF
 
#define EPD_WIDTH 800
#define EPD_HEIGHT 480
#define ROW_BYTES (EPD_WIDTH / 2)             // 400
#define IMAGE_BYTES (ROW_BYTES * EPD_HEIGHT)  // 192 000
 
#if BOARD_XIAO
  #define PIN_SCK                7   // D8 
  #define PIN_MISO               8   // D9 
  #define PIN_MOSI               9   // D10
  #define SD_CS                  4   // D3
  
  #define EPD_CS                43   // D6
  #define EPD_RST                3   // D2
  #define EPD_DC                 5   // D4
  #define EPD_BUSY              44   // D7
  
  #define PIN_BATTERY_VOLTAGE    6   // D5
  #define PIN_POWER              1   // D0
#else
  #define PIN_BATTERY_VOLTAGE 9
  #define PIN_POWER 10
  #define PIN_SCK 5
  #define PIN_MOSI 4 // SAME AS DIN
  #define PIN_MISO 14
  #define SD_CS 13
  #define EPD_CS 6
  #define EPD_RST 15
  #define EPD_DC 7
  #define EPD_BUSY 17
#endif
 
#define SD_FREQ 4000000
#define WHITE_PAIR 0x11
#define SLEEP_MINUTES 5
#define BATTERY_SAMPLING_COUNT 32
// Colors
#define EPD_BLACK  0x0
#define EPD_WHITE  0x1
#define EPD_YELLOW 0x2 // No images in sd card
#define EPD_RED    0x3 // No sd card
#define EPD_BLUE   0x5 // Unused
#define EPD_GREEN  0x6 // Unused
// Battery related
#define ICON_MARGIN 16
 
 
#define ICON_W 48         
#define ICON_H 24         
#define ICON_NX ICON_MARGIN                            
#define ICON_NY (EPD_HEIGHT - ICON_MARGIN - ICON_W)     
 
#if DEBUG
  #define LOG(...) Serial.printf(__VA_ARGS__)
#else
  #define LOG(...)
#endif
 
RTC_DATA_ATTR int lastCount = -1;
RTC_DATA_ATTR uint8_t shownWarning = NO_WARNING;
RTC_DATA_ATTR uint8_t shownLevel = 100;
 
SPISettings epdSpi(4000000, MSBFIRST, SPI_MODE0);
 
bool SD_begin = false;
 
void powerOn() {
  pinMode(PIN_POWER, OUTPUT);
  digitalWrite(PIN_POWER, LOW);
  delay(200);                    
  LOG("Peripheral power on\n");
}
 
void powerOff() {
  SPI.end();
  const int busPins[] = { PIN_SCK, PIN_MOSI, PIN_MISO, SD_CS, EPD_CS, EPD_DC, EPD_RST };
  for (int p : busPins) {
    pinMode(p, INPUT);            
  }
  digitalWrite(PIN_POWER, HIGH);   
  pinMode(PIN_POWER, INPUT);       
  LOG("Peripheral power off\n");
}
 
uint32_t readBatteryMv() {
  uint32_t sum = 0;
  for (int i = 0; i < BATTERY_SAMPLING_COUNT; i++) {
    sum += analogReadMilliVolts(PIN_BATTERY_VOLTAGE);
  }
  return (sum / BATTERY_SAMPLING_COUNT) * 2;
}
 
uint8_t batteryPercent(uint32_t mv) {
  if (mv >= 4350) return 100;
  if (mv >= 4050) return 75;
  if (mv >= 3850) return 50;
  if (mv >= 3650) return 25;
  return 5;
}
 
void setPixel(uint8_t *buf, int x, uint8_t color) {
  uint8_t &b = buf[x / 2];
  if (x % 2 == 0) {
    b = (b & 0x0F) | (color << 4);
  } else {
    b = (b & 0xF0) | color;
  }
}
 
uint8_t iconPixel(int x, int y, uint8_t level) {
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
 
void goToSleep() {
  LOG("Sleeping for %d minutes\n", SLEEP_MINUTES);
  SD.end();
  powerOff();
  #if DEBUG
    Serial.flush();
  #endif
  esp_sleep_enable_timer_wakeup(SLEEP_MINUTES * 60ULL * 1000000ULL);
  esp_deep_sleep_start();
}
 
void epdCommand(const uint8_t cmd) {
  digitalWrite(EPD_DC, LOW);
  digitalWrite(EPD_CS, LOW);
  SPI.beginTransaction(epdSpi);
  SPI.transfer(cmd);
  SPI.endTransaction();
  digitalWrite(EPD_CS, HIGH);
}
 
void epdData(const uint8_t data) {
  digitalWrite(EPD_DC, HIGH);
  digitalWrite(EPD_CS, LOW);
  SPI.beginTransaction(epdSpi);
  SPI.transfer(data);
  SPI.endTransaction();
  digitalWrite(EPD_CS, HIGH);
}
 
void epdDataBlock(uint8_t* buff, size_t len) {
  digitalWrite(EPD_DC, HIGH);
  digitalWrite(EPD_CS, LOW);
  SPI.beginTransaction(epdSpi);
  SPI.writeBytes(buff, len);
  SPI.endTransaction();
  digitalWrite(EPD_CS, HIGH);
}
 
bool epdWaitBusy(const char* what) {
  LOG("Waiting for BUSY (%s)...\n", what);
  unsigned long start = millis();
  while (digitalRead(EPD_BUSY) == LOW) {
    if (millis() - start > 60000) {
      LOG("TIMEOUT\n");
      return false;
    }
    delay(10);
  }
  LOG("done in %lu ms\n", millis() - start);
  return true;
}
 
void epdReset() {
  digitalWrite(EPD_RST, HIGH);
  delay(20);
  digitalWrite(EPD_RST, LOW);
  delay(2);
  digitalWrite(EPD_RST, HIGH);
  delay(20);
}
 
void epdInit() {
  epdReset();
  epdWaitBusy("reset");
  delay(30);
  // Unlock controllers settings
  epdCommand(0xAA);
  epdData(0x49);
  epdData(0x55);
  epdData(0x20);
  epdData(0x08);
  epdData(0x09);
  epdData(0x18);
  // Power setting
  epdCommand(0x01);
  epdData(0x3F);
  // Basic panel configuration
  epdCommand(0x00);
  epdData(0x5F);
  epdData(0x69);
  // Power off sequence
  epdCommand(0x03);
  epdData(0x00);
  epdData(0x54);
  epdData(0x00);
  epdData(0x44);
  // Booster setting
  epdCommand(0x05);
  epdData(0x40);
  epdData(0x1F);
  epdData(0x1F);
  epdData(0x2C);
 
  epdCommand(0x06);
  epdData(0x6F);
  epdData(0x1F);
  epdData(0x17);
  epdData(0x49);
 
  epdCommand(0x08);
  epdData(0x6F);
  epdData(0x1F);
  epdData(0x1F);
  epdData(0x22);
  // Frame rate
  epdCommand(0x30);
  epdData(0x03);
  // Border and data interval
  epdCommand(0x50);
  epdData(0x3F);
  // TCON
  epdCommand(0x60);
  epdData(0x02);
  epdData(0x00);
  // Resolution
  epdCommand(0x61);
  epdData(0x03);
  epdData(0x20);
  epdData(0x01);
  epdData(0xE0);
  // No clue, from waveshare's code
  epdCommand(0x84);
  epdData(0x01);
  // Powersaving
  epdCommand(0xE3);
  epdData(0x2F);
 
  epdCommand(0x04);
  epdWaitBusy("power on");
}
 
void epdRefresh() {
  epdCommand(0x04);
  epdWaitBusy("power on");
 
  epdCommand(0x06);
  epdData(0x6F);
  epdData(0x1F);
  epdData(0x17);
  epdData(0x49);
 
  epdCommand(0x12);
  epdData(0x00);
  epdWaitBusy("refresh (~25 s)");
 
  epdCommand(0x02);
  epdData(0x00);
  epdWaitBusy("power off");
}
 
void epdSleep() {
  epdCommand(0x02);
  epdData(0x00);
  epdWaitBusy("power off");
  epdCommand(0x07);
  epdData(0xA5);
}
 
bool checkImage(File file) {
  if (file.isDirectory() || file.size() != IMAGE_BYTES || !String(file.name()).endsWith(".bin")) {
    LOG("File %s wasn't a correct file\n", file.name());
    return false;
  }
  return true;
}
 
uint16_t countImage() {
  uint16_t count = 0;
  File root = SD.open("/");
  while (true) {
    File f = root.openNextFile();
    if (!f) {
      break;
    }
    if (checkImage(f)) {
      count++;
    }
    f.close();
  }
  root.close();
  LOG("There are %u files in the SD card.\n", count);
  return count;
}
 
String selectImage(uint16_t count) {
  uint16_t r = random(1, count + 1);
  while (true) {
    if (r != lastCount) {
      break;
    }
    r = random(1, count + 1);
  }
  if (count != 1) {
    lastCount = r;
  }
 
  File root = SD.open("/");
  File f;
  String name;
  for (uint16_t i = 1; i < r + 1; i++) {
    f = root.openNextFile();
    if (!f) {
      break;
    }
    if (!checkImage(f)) {
      i = i - 1;
      f.close();
      continue;
    }
    name = f.name();
    f.close();
  }
  return name;
}
 
File fetchImage(String& path) {
  File f = SD.open("/" + path);
  if (!f) {
    LOG("Could not open %s\n", path.c_str());
    f.close();
    return File();
  }
  LOG("File name %s and size %u\n", f.name(), (unsigned)f.size());
  return f;
}
 
void transferWarningColor(uint8_t color) {
  if (shownWarning == color) {
    LOG("Warning already shown\n");
    return;
  }
 
  LOG("Showing warning\n");
  epdInit();
  epdCommand(0x10);
  static uint8_t rowBuff[ROW_BYTES];
  memset(rowBuff, (color << 4) | color, ROW_BYTES);
  for (int row = 0; row < EPD_HEIGHT; row++) {
    epdDataBlock(rowBuff, ROW_BYTES);
  }
  epdRefresh();
  epdSleep();
  shownWarning = color;
}

uint8_t *imageBuf = nullptr;

bool loadImage(File &f) {
  if (!imageBuf) {
    imageBuf = (uint8_t *)(psramFound() ? ps_malloc(IMAGE_BYTES) : malloc(IMAGE_BYTES));
  }
  if (!imageBuf) {
    LOG("Not enough memory for the image\n");
    f.close();
    return false;
  }
  size_t n = f.read(imageBuf, IMAGE_BYTES);
  f.close();
  LOG("Loaded %u bytes\n", (unsigned)n);
  return n == IMAGE_BYTES;
}

void sendImageToEPD(uint8_t level) {
  static uint8_t rowBuff[ROW_BYTES];
  epdCommand(0x10);
  for (int row = 0; row < EPD_HEIGHT; row++) {
    memcpy(rowBuff, imageBuf + row * ROW_BYTES, ROW_BYTES);
    if (row >= ICON_NY && row < ICON_NY + ICON_W) {
      int ix = (ICON_NY + ICON_W - 1) - row;
      for (int iy = 0; iy < ICON_H; iy++) {
        setPixel(rowBuff, ICON_NX + iy, iconPixel(ix, iy, level));
      }
    }
    epdDataBlock(rowBuff, ROW_BYTES);
  }
}

bool transferImageToEPD(File& f, uint8_t level) {
  static uint8_t rowBuff[ROW_BYTES];
  unsigned long t0 = millis();
  bool readErr = false;
 
  epdCommand(0x10);
  for (int row = 0; row < EPD_HEIGHT; row++) {
    size_t n = f.read(rowBuff, ROW_BYTES);
    if (n != ROW_BYTES) {
      LOG("Read error at row %d (%u bytes) - filling the rest with white\n", row, (unsigned)n);
      memset(rowBuff + n, WHITE_PAIR, ROW_BYTES - n);
      readErr = true;
    }
    if (row >= ICON_NY && row < ICON_NY + ICON_W) {
      int ix = (ICON_NY + ICON_W - 1) - row;   
      for (int iy = 0; iy < ICON_H; iy++) {    
        setPixel(rowBuff, ICON_NX + iy, iconPixel(ix, iy, level));
      }
    }
    epdDataBlock(rowBuff, ROW_BYTES);
  }
  LOG("Sent %s to panel in %lu ms\n", f.name(), millis() - t0);
  f.close();
  return !readErr;
}
 
void setPins() {
  pinMode(EPD_CS, OUTPUT);
  digitalWrite(EPD_CS, HIGH);
  pinMode(EPD_DC, OUTPUT);
  pinMode(EPD_RST, OUTPUT);
  pinMode(EPD_BUSY, INPUT);
  // Setting SD pins
  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);
}
 
void initSD() {
  SD_begin = SD.begin(SD_CS, SPI, SD_FREQ);
  LOG("VALUE OF SD BEGIN: %u\n", SD_begin);
 
  if (!SD_begin) {
    LOG("FAILED TO INTIALIZE SD CARD\n");
    transferWarningColor(EPD_RED);
    goToSleep();
  }
}
 
void setup() {
  bool timerWake = (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER);
  #if DEBUG
    Serial.begin(115200);
    if (!timerWake) {
      while (!Serial && millis() < 3000) delay(10);
    }
  #endif
  LOG("Starting\n");
  LOG("Pins: SCK %d MOSI %d MISO %d SD_CS %d EPD_CS %d POWER %d\n",
    PIN_SCK, PIN_MOSI, PIN_MISO, SD_CS, EPD_CS, PIN_POWER);
  LOG(timerWake ? "Woke up from timer\n" : "Fresh start\n");
  uint32_t batteryMv = readBatteryMv();
  uint8_t level = batteryPercent(batteryMv);
  if (level > shownLevel) {
    level = shownLevel;
  }
  shownLevel = level;
  LOG("Battery %u mV, level %u%%\n", batteryMv, level);
  // Setting EPD pins
  powerOn();
  setPins();
 
  SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI, -1);
  // Checking SD card
  initSD();
  uint16_t count = countImage();
  if (count < 1) {
    LOG("NO IMAGES IN THE SD CARD\n");
    transferWarningColor(EPD_YELLOW);
    goToSleep(); 
  }
  
  String path = selectImage(count);
  File f = fetchImage(path);
  if (f && loadImage(f)) {  
    epdInit();              
    sendImageToEPD(level);
    epdRefresh();
    shownWarning = NO_WARNING;
    epdSleep();
  } else {
    LOG("Image could not be loaded - keeping the old picture\n");
  }
  goToSleep();
}
 
void loop() {
 
}