#include <SPI.h>
#include "src/battery/battery.h"
#include "src/display/display.h"
#include "src/sdModule/sdModule.h"
#include "src/config/config.h"
#include "src/debug/debug.h"

#define BOARD_XIAO 1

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

RTC_DATA_ATTR uint8_t shownLevel = 100;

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
    
    Battery battery(PIN_BATTERY_VOLTAGE);
    
    uint8_t level = battery.batteryPercent();
    if (level > shownLevel) {
        level = shownLevel;
    }
    shownLevel = level;
    powerOn();
    setPins();

    SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI, -1);
    SdModule sdModule(SD_CS, SPI);
    Display display(EPD_CS, EPD_RST, EPD_DC, EPD_BUSY, SPI);
    bool sdBegin = sdModule.initSD();
    if (!sdBegin) {
        LOG("FAILED TO INTIALIZE SD CARD\n");
        display.transferWarningColor(EPD_RED);
        goToSleep();
    }
    uint16_t count = sdModule.countImage();
    if (count < 1) {
        LOG("NO IMAGES IN THE SD CARD\n");
        display.transferWarningColor(EPD_YELLOW);
        goToSleep(); 
    }

    String path = sdModule.selectImage(count);
    File f = sdModule.fetchImage(path);
    if (f && sdModule.loadImage(f)) {
        display.showImage(sdModule.getImageBuff(), level);
    } else {
        LOG("Image could not be loaded - keeping the old picture\n");
    }
    goToSleep();
}

void loop() {

}