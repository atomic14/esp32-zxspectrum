# Lilka Firmware

This fork adds a Lilka build of the ESP32 ZX Spectrum emulator, configured for
Lilka's ESP32-S3, 280x240 ST7789 display, buttons, I2S audio, and SD card.

## Features and controls

- Emulates the 48K and 128K ZX Spectrum.
- Browse FAT-formatted SD cards and launch `.z80` snapshots. The in-game tape
  loader supports `.tap` and `.tzx` files.
- D-pad controls the Spectrum joystick; A is fire and B is Enter.
- Start maps to Spectrum key 2 (snapshot action in the menu). Select/GPIO 0
  opens or closes the emulator menu, where C and D controls the volume.
- D toggles the virtual keyboard during gameplay. The virtual keyboard uses the D-pad to select
  keys, A to press a key, B for Enter, and D to close it.
- SD storage shares the display SPI bus.

## Build and flash

On Debian or Ubuntu, run this from the repository root:

```sh
bash ./lilka/build.sh
```

The script builds only the firmware and creates
`firmware/.pio/build/lilka/lilka-zxspectrum-firmware-[version].zip`. The version
comes from `FIRMWARE_VERSION_STRING` in `firmware/src/version_info.h`. The ZIP
contains `lilka-zxspectrum-firmware-[version].bin`, the bootloader, partition
table, `boot_app0.bin`, `flash.sh`, and a flash-layout file with the offsets:

| File | Flash offset |
| --- | --- |
| `bootloader.bin` | `0x0000` |
| `partitions.bin` | `0x8000` |
| `boot_app0.bin` | `0xe000` |
| `lilka-zxspectrum-firmware-[version].bin` | `0x10000` |

The script does not build a LittleFS image or flash the device. For Keira OS,
install `lilka-zxspectrum-firmware-[version].bin` from the archive.

To flash the package over USB from the repository, pass the serial port
explicitly:

```sh
bash ./lilka/flash.sh /dev/ttyACM0
```

The ZIP also contains `flash.sh`; after extracting the archive, run
`bash ./flash.sh /dev/ttyACM0` from its directory.

An alternate archive path and baud rate can be supplied as the second and third
arguments. The script flashes the bootloader, partition table, boot app, and
firmware at the listed offsets; it does not erase or replace LittleFS.

CI publishes the standalone Lilka firmware as
`lilka-zxspectrum-firmware-[version].bin`. The version is generated from the
latest release tag, build number, and commit hash.
