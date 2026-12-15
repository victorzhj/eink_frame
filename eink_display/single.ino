#include <SPI.h>
#include <SD.h>

#define BOARD_XIAO 0

#define IMAGE_FILE  "/001.bin"

#define EPD_WIDTH    800
#define EPD_HEIGHT   480
#define ROW_BYTES    (EPD_WIDTH / 2) // 400
#define IMAGE_BYTES  (ROW_BYTES * EPD_HEIGHT) // 192 000

#define PIN_SCK    6
#define PIN_MOSI   5
#define PIN_MISO   7
#define SD_CS      4
#define EPD_CS     18
#define EPD_RST    3
#if BOARD_XIAO
  #define EPD_DC    8
  #define EPD_BUSY  44
#else
  #define EPD_DC    8
  #define EPD_BUSY  46
#endif

#define SD_FREQ    10000000

RTC_DATA_ATTR int lastCount = -1;


bool checkImage(File file) {
  if (file.isDirectory() || file.size() != IMAGE_BYTES || !file.name().endsWith(".bin")) {
    return false;
  }
  return true;
}

int countImage() {
  uint16_t count = 0;
  File root = SD.open("/");
  while(true) {
    File f = root.openNextFile();
    if (isImageFile(f)) {
      count++;
    }
    if (!f) {
      break;
    }
    f.close();
  }
  root.close();
  return count;
}

File selectImage(uint8 count) {
  uint16_t random = random(1, count + 1);
  while (true) {
    if (random != lastCount) {
      break;
    }
    random = random(1, count + 1);
  }
  uint16_t current = 1;
  File root = SD.open("/");
  while (current != random) {
    File f = root.openNextFile();
    if (current == count) {
      root.close();
      return f;
    }
    current++
    f.close();
  }
}

bool fetchImage(File& file) {
  file.close();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Starting");

  pinMode(PIN_SCK, OUTPUT);
  pinMode(PIN_MOSI, OUTPUT);
  pinMode(PIN_MISO, OUTPUT);
  pinMode(SD_CS, OUTPUT);

  uint8 SD_begin = SD.begin(SD_SC, SPI, SD_FREQ);
  if (!SD_begin) {
    Serial.println("FAILED TO INTIALIZE SD CARD");
    return;
  }

}

void loop() {}