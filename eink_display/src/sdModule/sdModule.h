#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include "../debug/debug.h"
#include "../config/config.h"

class SdModule
{
    public:
        SdModule(uint8_t sd_cs, SPIClass& spi);
        bool initSD();
        String selectImage(uint16_t count);
        File fetchImage(String& path);
        bool loadImage(File& f);
        uint16_t countImage();
        uint8_t* getImageBuff();

    private:
        bool checkImage(File file);
        uint8_t _sdCs;
        SPIClass& _spi;
        uint8_t *_imageBuf = nullptr;
};