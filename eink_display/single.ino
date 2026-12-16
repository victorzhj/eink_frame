#include <SPI.h>
#include <SD.h>

#define BOARD_XIAO 0

#define IMAGE_FILE "/001.bin"

#define EPD_WIDTH 800
#define EPD_HEIGHT 480
#define ROW_BYTES (EPD_WIDTH / 2)             // 400
#define IMAGE_BYTES (ROW_BYTES * EPD_HEIGHT)  // 192 000

#define PIN_SCK 6
#define PIN_MOSI 5
#define PIN_MISO 7
#define SD_CS 4
#define EPD_CS 18
#define EPD_RST 3
#if BOARD_XIAO
  #define EPD_DC 8
  #define EPD_BUSY 44
#else
  #define EPD_DC 8
  #define EPD_BUSY 17
#endif

#define SD_FREQ 10000000

RTC_DATA_ATTR int lastCount = -1;

#define WHITE_PAIR 0x11

SPISettings epdSpi(4000000, MSBFIRST, SPI_MODE0);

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
  Serial.printf("Waiting for BUSY (%s)...\n", what);
  unsigned long start = millis();
  while (digitalRead(EPD_BUSY) == LOW) {
    if (millis() - start > 60000) {
      Serial.println("TIMEOUT");
      return false;
    }
    delay(10);
  }
  Serial.printf("done in %lu ms\n", millis() - start);
  delay(200);  // TODO REMOVE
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
    Serial.printf("File %s wasn't a correct file\n", file.name());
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
  Serial.printf("There are %u files in the SD card.\n", count);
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
    Serial.printf("Could not open %s\n", path.c_str());
    f.close();
    return File();
  }
  Serial.printf("File name %s and size %u\n", f.name(), (unsigned)f.size());
  return f;
}

bool transferImageToEPD(File& f) {
  static uint8_t rowBuff[ROW_BYTES];
  unsigned long t0 = millis();
  bool readErr = false;

  epdCommand(0x10);
  for (int row = 0; row < EPD_HEIGHT; row++) {
    size_t n = f.read(rowBuff, ROW_BYTES);
    if (n != ROW_BYTES) {
      Serial.printf("Read error at row %d - filling the rest with white\n", row);
      memset(rowBuff + n, WHITE_PAIR, ROW_BYTES - n);
      readErr = true;
    }
    // TODO add battery level indicator
    epdDataBlock(rowBuff, ROW_BYTES);
  }
  Serial.printf("Sent %s to panel in %lu ms\n", f.name(), millis() - t0);
  f.close();
  return !readErr;
}

bool SD_begin = false;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Starting");

  pinMode(EPD_CS, OUTPUT);
  digitalWrite(EPD_CS, HIGH);
  pinMode(EPD_DC, OUTPUT);
  pinMode(EPD_RST, OUTPUT);
  pinMode(EPD_BUSY, INPUT);

  pinMode(PIN_SCK, OUTPUT);
  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);

  SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI, -1);

  SD_begin = SD.begin(SD_CS, SPI, SD_FREQ);
  Serial.printf("VALUE OF SD BEGIN: %u\n", SD_begin);
  if (!SD_begin) {
    Serial.println("FAILED TO INTIALIZE SD CARD");
    return;
  }
}

void loop() {
  if (!SD_begin) {
    return;
  }
  uint16_t count = countImage();
  if (count < 1) {
    Serial.println("NO IMAGES IN THE SD CARD");
    return;
  }
  String path = selectImage(count);
  File f = fetchImage(path);
  if (f) {
    epdInit();
    if (transferImageToEPD(f)) {
      epdRefresh();
    }
    epdSleep();
  }
  delay(300000);
}