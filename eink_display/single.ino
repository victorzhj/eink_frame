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
  if (file.isDirectory() || file.size() != IMAGE_BYTES || !String(file.name()).endsWith(".bin")) {
    return false;
  }
  return true;
}

uint16_t countImage() {
  uint16_t count = 0;
  File root = SD.open("/");
  while(true) {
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
  for(uint16_t i = 1; i < r + 1; i++) {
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

void fetchImage(String& path) {
  File f = SD.open("/" + path);
  if (!f) {
    Serial.printf("Could not open %s\n", path.c_str());
    return;
  }
  Serial.printf("File name %s and size %u\n", f.name(), (unsigned)f.size());
  f.close();
}

bool SD_begin = false;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Starting");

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
  delay(5000);
  if (count == 0) {
    Serial.println("NO IMAGES IN THE SD CARD");
    return;
  }
  String path = selectImage(count);
  fetchImage(path);
  
}