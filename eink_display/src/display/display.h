#pragma once
#include <Arduino.h>
#include <SPI.h>
#include "../config/config.h"
#include "../debug/debug.h"

#define NO_WARNING 0xFF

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