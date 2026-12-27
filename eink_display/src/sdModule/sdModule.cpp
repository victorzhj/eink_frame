#include "sdModule.h"

RTC_DATA_ATTR static int lastCount = -1;

SdModule::SdModule(uint8_t pin_sck, uint8_t pin_miso, uint8_t pin_mosi, uint8_t sd_cs, SPIClass& spi) : 
_pinSck(pin_sck), _pinMiso(pin_miso), _pinMosi(pin_mosi), _sdCs(sd_cs), _spi(spi)
{

}

bool SdModule::initSD() 
{
  _SdBegin = SD.begin(_SD_CS, _SPI, SD_FREQ);
  LOG("VALUE OF SD BEGIN: %u\n", _SdBegin);
 
  if (!_SdBegin) {
    LOG("FAILED TO INTIALIZE SD CARD\n");
    return false;
    /**transferWarningColor(EPD_RED);
    goToSleep();**/
  }
  return true;
}

String SdModule::selectImage(uint16_t count) 
{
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
  root.close();
  return name;
}

File SdModule::fetchImage(String& path) 
{
  File f = SD.open("/" + path);
  if (!f) {
    LOG("Could not open %s\n", path.c_str());
    f.close();
    return File();
  }
  LOG("File name %s and size %u\n", f.name(), (unsigned)f.size());
  return f;
}

bool SdModule::loadImage(File &f) 
{
  if (!_imageBuf) {
    _imageBuf = (uint8_t *)(psramFound() ? ps_malloc(IMAGE_BYTES) : malloc(IMAGE_BYTES));
  }
  if (!_imageBuf) {
    LOG("Not enough memory for the image\n");
    f.close();
    return false;
  }
  size_t n = f.read(_imageBuf, IMAGE_BYTES);
  f.close();
  LOG("Loaded %u bytes\n", (unsigned)n);
  return n == IMAGE_BYTES;
}

uint16_t SdModule::countImage() 
{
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

uint8_t* SdModule::getImageBuff() 
{
  return _imageBuf;
}

bool SdModule::checkImage(File file) 
{
  if (file.isDirectory() || file.size() != IMAGE_BYTES || !String(file.name()).endsWith(".bin")) {
    LOG("File %s wasn't a correct file\n", file.name());
    return false;
  }
  return true;
}