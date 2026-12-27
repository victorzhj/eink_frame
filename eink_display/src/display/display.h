#pragma once
#include <Arduino.h>
#include <SPI.h>
#include "../config/config.h"
#include "../debug/debug.h"

#define NO_WARNING 0xFF

#define EPD_BLACK  0x0
#define EPD_WHITE  0x1
#define EPD_YELLOW 0x2 // No images in sd card
#define EPD_RED    0x3 // No sd card
#define EPD_BLUE   0x5 // Unused
#define EPD_GREEN  0x6 // Unused

#define ICON_MARGIN 16
#define ICON_W 48         
#define ICON_H 24         
#define ICON_NX ICON_MARGIN                            
#define ICON_NY (EPD_HEIGHT - ICON_MARGIN - ICON_W)   

class Display {
    public:
        Display(uint8_t epd_cs, uint8_t epd_rst, uint8_t epd_dc, uint8_t epd_busy, SPIClass& spi);
        void showImage(uint8_t* imageBuf, uint8_t level);
        void transferWarningColor(uint8_t color);
        
    private:
        SPIClass& _spi;
        uint8_t _epdCs;
        uint8_t _epdRst;
        uint8_t _epdDc;
        uint8_t _epdBusy;
        
        void sendImageToEPD(uint8_t level, uint8_t* imageBuf);
        void command(const uint8_t cmd);
        void data(const uint8_t value);
        void dataBlock(uint8_t* buff, size_t len);
        bool waitBusy(const char* what);
        void reset();
        void init();
        void refresh();
        void sleep();
        void setPixel(uint8_t *buf, int x, uint8_t color);
        uint8_t iconPixel(int x, int y, uint8_t level);

};