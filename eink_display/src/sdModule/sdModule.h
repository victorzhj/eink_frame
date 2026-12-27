#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include "../debug/debug.h"
#include "../config/config.h"

class SdModule
{
    public:
        SdModule(uint8_t pin_sck, uint8_t pin_miso, uint8_t pin_mosi, uint8_t sd_cs, SPIClass& spi);
        bool initSD();
        String selectImage(uint16_t count);
        File fetchImage(String& path);
        bool loadImage(File& f);
        uint16_t countImage();
        uint8_t* getImageBuff();

    private:
        bool checkImage(File file);
        uint8_t _pinSck;
        uint8_t _pinMiso;
        uint8_t _pinMosi;
        uint8_t _sdCs;
        SPIClass& _spi;
        bool _SdBegin = false;
        uint8_t *_imageBuf = nullptr;
};