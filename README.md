# eink_frame
![](readmeImg/assembled.jpg)
![](readmeImg/noBackPlate.jpg)

This is a simple project for displaying images on an e-ink display using a esp32 microcontroller. The project is designed to be easy to use and customizable. Wifi support is deliberately left out to maximize battery life but I imagine it could be added in the future if desired. It's powered by three AA batteries and could last for months depending on the refresh rate.

The images are stored on a microSD card and the images must be in .bin format. The images can be generated using the provided image converter or any other method that produces the correct format.

Custom PCB was originally planned but didn't have time to design one so I used a perfboard instead. The frame is designed to be 3D printed and the STL files are included in the repository.

The included frame design differs from the images due to a design change. The old design magnet holes were too tight so backplate's magnets didn't fill well. I didn't have time to reprint the frame due to time constraints and I realized a flaw in the original design after printing it. The new design should have fixed the flaw. 

## Features
- By default update every day
- Includes a image converter to convert images to the correct format
- Low power consumption
- Easy to customize
- Frame is designed to be 3D printed

## Table of Contents
- [Components](#components)
- [Installation](#installation)
- [Usage](#usage)
- [Converting Images](#converting-images)
- [License](#license)

## Components
### Hardware
![](readmeImg/hardware.jpg)
- [Seeed Studio XIAO-ESP32S3](https://eckstein-shop.de/Seeed-Studio-XIAO-ESP32S3-Dual-Core-24GHz-Wi-Fi-BLE50-Battery-Charge-Supported)
- [7.3inch E Ink Spectra 6 (E6) Full Color E-Paper Display Module + HAT](https://eckstein-shop.de/WaveShare-73inch-6-Color-E-Paper-Display-800x480-with-Driver-HAT-SPI)
- [MicroSD card module](https://eckstein-shop.de/MicroSDBreakoutBoardfC3BCrSD2FTFKartefC3BCrArduino32C3V6Pin)
- 3 × AA battery holder (4.5 V)
- [MCP1700-3302E 3.3 V LDO regulator](https://ww1.microchip.com/downloads/en/DeviceDoc/MCP1700-Low-Quiescent-Current-LDO-20001826E.pdf)
- [BC327-25 PNP transistor](https://www.onsemi.com/download/data-sheet/pdf/bc327-d.pdf) (switches power to the display and SD card)
- microSD card
- 2 × 10 µF capacitors (regulator input and output)
- 1 kΩ resistor (transistor base)
- 20 kΩ resistor (base to emitter, keeps the transistor off)
- 2 × 1 MΩ resistors (battery voltage divider)
- Perfboard (or custom PCB)
- Wire and solder
### Frame
![](readmeImg/everything.jpg)
- 3D printed frame (STL files included in the repository)
- Acrylic glass for display cover
- Button magnets (8 mm diameter, 3 mm height)
- Felt for padding

## Installation
1. Clone the repository to your local machine.
2. Upload the code to your Seeed Studio XIAO-ESP32S3 using the Arduino IDE or other compatible software.
3. Convert your images to .bin format using the provided image converter or any other method that produces the correct format.
4. Copy the .bin images to a microSD card and insert it into the microSD card module.

## Usage
1. Power the device using three AA batteries.
2. The device will automatically update the display every day with a new image from the microSD card.

## Converting Images
The image converter can be found inside the imageConverter folder. Run it by executing the following:

```bash
pip install -r requirements.txt
python gui.py
```
In the GUI, select the images you want to convert and choose the output folder. The converted images will be saved in .bin format.

If you desire an .exe file for Windows, you can use pyinstaller to create one. Run the following command in the imageConverter folder:

```bash
pip install pyinstaller
pyinstaller --onefile --windowed gui.py
```

## License
This project is licensed under the GNU GENERAL PUBLIC LICENSE Version 3.0 (GPLv3). See the LICENSE file for more details.