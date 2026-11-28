# ESP32 Rainbow

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](./LICENSE)
[![Build Firmware](https://github.com/atomic14/esp32-zxspectrum/actions/workflows/build_firmware.yml/badge.svg)](https://github.com/atomic14/esp32-zxspectrum/actions/workflows/build_firmware.yml) [![Build Emscripten Apps](https://github.com/atomic14/esp32-zxspectrum/actions/workflows/build_emscripten.yml/badge.svg)](https://github.com/atomic14/esp32-zxspectrum/actions/workflows/build_emscripten.yml) [![Build Desktop App](https://github.com/atomic14/esp32-zxspectrum/actions/workflows/build_desktop.yml/badge.svg)](https://github.com/atomic14/esp32-zxspectrum/actions/workflows/build_desktop.yml)

This repository contains the software for the [ESP32 Rainbow project](https://www.crowdsupply.com/atomic14/esp32-rainbow).

![ESP32 Rainbow](docs/images/esp32-rainbow.jpg)

The code is designed for my board, but will run on pretty much any ESP32 board.

This is currently a work in progress and is under active development. So, I can't guarantee that the code will be stable.

## Building the firmware

You will need to install [Visual Studio Code](https://code.visualstudio.com/download) and [PlatformIO](https://platformio.org/install) to build the code.

The firmware lives in the `firmware` directory. Open this folder in [Visual Studio Code](https://code.visualstudio.com/download) and PlatformIO will take care of the rest.

## Supported boards

Check the [`platformio.ini` file](firmware/platformio.ini) for the complete list of supported boards.

To add a new board make a copy of an existing board section in the file and modify the pins to match your board.

- Lilka

Pretty much any ESP32 board should work, you just need a supported landscape TFT display (Lilka uses 280x240) and either an I2S amplifier or speaker driven with a transistor. If you don't have any sound output options, then just specify a dummy pin for the buzzer.

## Input

My board (the [ESP32 Rainbow](https://www.crowdsupply.com/atomic14/esp32-rainbow) has a built-in keyboard and has 2 x QWIIC connectors which can be used to connect a wide range of controllers (e.g. Wii Nunchucks).

The LilyGo T-Deck has a keyboard, but the firmware for the keyboard is pretty terrible making it very hard to use.

The CYD has no keyboard, but you should be able to hook up I2C devices to it.

Alternatively, you can use some python code in the `keyboard-server` directory to use your desktop keyboard to type. This has only been tested on a Mac - I've no idea if it will work on Windows.

```sh
cd keyboard-server
python3 -m venv venv
source venv/bin/activate
pip install -r requirements.txt
python serial_keyboard.py
```

## SD Card/Flash Storage

The LilyGo T-Deck has an SD card on the same SPI bus as the TFT display. I have not managed to get both of them to work simultaneously.

If you can't use the SD card then drop games into the `data` folder and upload the filesystem to the device.

For SD-card games, use a FAT/FAT32-formatted card and copy `.z80` snapshots into its root directory. Select **SD Card** from the firmware's main menu to browse and launch them. Load `.tap` or `.tzx` tapes from the in-game tape loader.

## Help Support Development

If you find this project useful and want to help support further development then please consider buying a board from my [Crowd Supply](https://www.crowdsupply.com/atomic14) page.

Or you can back me on [Patreon](https://www.patreon.com/atomic14).
