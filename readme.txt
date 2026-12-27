MMDVM Display by 13MAD86 / Martin - Use at your own risk.

A touchscreen ESP32 dashboard for monitoring an MMDVM hotspot running Pi-Star, WPSD or Pi-Star OS.

See UPDATE.md for Pi-Star OS helper setup, LovyanGFX and the CYD 7-inch build.

This project connects to your hotspot over Wi-Fi and shows live radio activity, last-heard stations, status information, frequencies, signal quality, and basic device stats on a small TFT display.

This software is intended for amateur radio hotspot monitoring and display use.

Changelog
Version-Number 0.2.4.9 /OE7BOE/Robert

Added:
- No-touch CYD firmware option, with the touchscreen disabled.
- Short BOOT-button presses cycle through the display pages.
- Hold BOOT for 3 seconds to enter deep sleep; while asleep, hold BOOT for another 3 seconds to wake and resume startup.
- Blue standby indication: a brief blue flash about every two seconds using timer wakeups; Wi-Fi stays off during standby.

Modified:
- The RGB indicator uses separate active-low outputs (red GPIO4, green GPIO16, blue GPIO17).
- Wi-Fi-connected status gives a 200 ms green flash followed by a 9-second pause; disconnected status flashes red slowly.
- Red and green remain off between blue standby flashes; new heard stations still trigger three short green flashes.
- Documented CYD touch, no-touch, BOOT-navigation, and partition/build-flash options.




***** Features *****
- Live and last-heard view for hotspot traffic
- Support for Pi-Star, WPSD and Pi-Star OS (read-only helper)
- Touchscreen interface with multiple pages
- Wi-Fi setup fallback with local AP/web configuration
- Theme color, brightness, and screen rotation options
- Screensaver support
- SD card support for config and flag images
- ESP32 CYD OTA or huge-app/factory partition mode, selectable at build time
- Windows desktop version support
- Windows batch tools for building and flashing
- and many more...

The repository includes `sdcard/config.example.json` as a starting point. Copy it
to `sdcard/config.json` and enter your own settings. The device-specific
`sdcard/config.json` is ignored by Git so local credentials are not committed.


***** Supported hardware / firmware targets *****

Default firmware build targets:
- ESP32-2432S028R ILI9341       Target: CYD_ILI9341      Firmware prefix: esp32-2432S028R-ILI9341
- ESP32-2432S028R ILI9341 touch/no-nav Target: CYD_ILI9341_TOUCH_NO_NAV Firmware prefix: esp32-2432S028R-ILI9341-TOUCH-NO-NAV
- ESP32-2432S028R ILI9341 no-touch Target: CYD_ILI9341_NO_TOUCH Firmware prefix: esp32-2432S028R-ILI9341-NO-TOUCH
- ESP32-2432S028R ILI9341 V2    Target: CYD_ILI9341_V2   Firmware prefix: esp32-2432S028R-ILI9341-V2
- ESP32-2432S028R ST7789 touch/no-nav Target: CYD_ST7789  Firmware prefix: esp32-2432S028R-ST7789
- JC3248W535C                   Target: JC3248W535C      Firmware prefix: esp32s3-JC3248W535C
- Sunton ESP32-8048S070C         Target: CYD8048S070C     Firmware prefix: esp32s3-CYD8048S070C
- WS8048S043C                   Target: WS8048S043C      Firmware prefix: esp32s3-WS8048S043C
- WS8048S070C                   Target: WS8048S070C      Firmware prefix: esp32s3-WS8048S070C
- EC8048S070C                   Target: EC8048S070C      Firmware prefix: esp32s3-EC8048S070C
- EC8048S070B                   Target: EC8048S070B      Firmware prefix: esp32s3-EC8048S070B
- EC8048S070CT                  Target: EC8048S070CT     Firmware prefix: esp32s3-EC8048S070CT
- WSTOUCHLCD28                  Target: WSTOUCHLCD28     Firmware prefix: esp32s3-WSTOUCHLCD28

Each target can also be built manually by passing the target name to build_firmware.bat.

CYD_ILI9341_TOUCH_NO_NAV and CYD_ST7789 enable touchscreen operation and 3-second BOOT sleep/wake without BOOT page navigation.
CYD_ILI9341 enables touchscreen and BOOT-button page navigation;
CYD_ILI9341_NO_TOUCH has the same navigation and sleep/wake functions but does not initialize or read the touchscreen.
On navigation-enabled targets, a short BOOT press cycles through display pages.
On targets with deep sleep enabled,
  hold BOOT for at least 3 seconds and release to enter deep sleep,
  then hold it for at least 3 seconds and release to wake the board.
CYD_ILI9341_V2 selects the alternate ILI9341 display revision.

On the CYD ILI9341 and ST7789 targets,
  the onboard RGB indicator uses separate active-low outputs:
  red on GPIO4, green on GPIO16, and blue on GPIO17.
  When connected to Wi-Fi, it gives a brief green flash followed by a 9-second pause;
  while disconnected, it flashes red slowly.
  It gives three short green flashes when a new callsign appears in
    MMDVM, SvxLink, or APRS heard data, regardless of the current page.
  During standby, the ESP32 wakes about every two seconds for a brief blue flash,
    then returns to deep sleep without starting Wi-Fi.
  Green and red remain off during standby.
  These timer wakeups use more power than uninterrupted deep sleep.

The default 4 MB OTA builds for CYD_ILI9341 and CYD_ILI9341_NO_TOUCH omit
  the optional Pi-Star touch-SSH feature so the firmware fits the OTA app partition.
  Factory builds retain touch-SSH.
  Windows desktop support is built separately and is not included in ESP32 firmware.


***** Building and flashing CYD with PlatformIO / pioarduino *****

Open this project folder in VS Code with the PlatformIO IDE extension installed.
The default PlatformIO environment is cyd_ili9341_touch_no_nav (ILI9341
touchscreen, OTA partition, LEDs and deep sleep enabled, BOOT page navigation
disabled).

Available CYD environments:
- cyd_ili9341_touch_no_nav: touchscreen, OTA, LEDs and deep sleep; no BOOT page navigation.
- cyd_ili9341: touchscreen, OTA, LEDs, deep sleep and BOOT page navigation.
- cyd_ili9341_no_touch: no touchscreen, OTA, LEDs, deep sleep and BOOT page navigation.
- cyd_ili9341_v2: ILI9341 V2 display controller.
- cyd_st7789: ST7789 touchscreen, OTA, RGB status and deep sleep; no BOOT page navigation.
- cyd_ili9341_factory: ILI9341 factory/huge-app partition without OTA.
- cyd_ili9341_touch_no_nav_factory: touch/no-nav factory/huge-app partition without OTA.

PlatformIO stages the Arduino sketch and its headers into platformio-src
using pio_prepare.py. Build output is placed under .pio/build/<environment>.
Build the default target from the PlatformIO toolbar or run:

pio run -e cyd_ili9341_touch_no_nav

To flash it from the PlatformIO GUI, connect the matching display, select
cyd_ili9341_touch_no_nav in Project Tasks, and run General > Upload. Use
cyd_ili9341_no_touch for the no-touch board. PlatformIO uses esptool and the
selected environment's partition table; do not select a factory environment
for an OTA device. Pi-Star touch-SSH is disabled in PlatformIO builds because
its wrapper/library is not included in this project.


***** Recommended Windows project layout *****

The batch files are designed for this portable Arduino IDE 2 layout:

C:\ArduinoIDE\Data\Arduino15
C:\ArduinoIDE\Data\Sketchbook
C:\ArduinoIDE\Data\Lib

Recommended project folder:

C:\ArduinoIDE\Project\MMDVM-Display\content

Inside the content folder:

content\build_firmware.bat
content\flash_firmware.bat
content\esptool.exe
content\Makefile
content\partitions.csv
content\partitions_ota.csv
content\mmdvm-display\mmdvm-display.ino
content\firmware\
content\sdcard\
content\svxlink\

Partition files:

content\partitions_ota.csv
  ESP32 CYD 4 MB OTA layout. This creates app0/app1 OTA slots.

content\partitions.csv
  ESP32 CYD 4 MB factory/huge-app layout. This creates one large app partition and does not support OTA.

The Arduino CLI is expected from Arduino IDE 2. The batch file will search common locations, including:

C:\ArduinoIDE\resources\app\lib\backend\resources\arduino-cli.exe

If your Arduino CLI is somewhere else, set it before running the build file:

set "ARDUINO_CLI=C:\path\to\arduino-cli.exe"
build_firmware.bat --check


***** Building on Windows *****

Use build_firmware.bat for building only. Flashing is done with the separate flash_firmware.bat file.

Double-click:

build_firmware.bat

Menu:

1) Build firmware for all displays
2) Build Windows desktop version only
3) Build firmware for all displays + desktop
4) Build factory/OTA and LittleFS variants
5) Install/update Arduino ESP32 core and libraries
6) Check paths/configuration
7) Toggle ESP32 partition: OTA / Factory
8) Show Help
0) Exit

Default build options:

ESP32 partition: ota

First-time setup:

build_firmware.bat --install

Check paths/configuration:

build_firmware.bat --check

Build firmware for all default display targets:

build_firmware.bat --firmware-only

Build Windows desktop version only:

build_firmware.bat --desktop-only

Build firmware and desktop version:

build_firmware.bat --all

Build one display target only:

build_firmware.bat WS8048S070C
build_firmware.bat CYD_ILI9341
build_firmware.bat CYD_ILI9341_NO_TOUCH
build_firmware.bat CYD_ILI9341_V2
build_firmware.bat CYD_ST7789
build_firmware.bat EC8048S070B

Build CYD for OTA:

build_firmware.bat --ota CYD_ST7789
build_firmware.bat --ota CYD_ILI9341

Build CYD with the huge-app/factory partition, no OTA:

build_firmware.bat --factory CYD_ST7789
build_firmware.bat --factory CYD_ILI9341

The full-feature CYD_ILI9341 factory image for version 0.2.4.9_noOTA is saved separately as:

firmware\esp32-2432S028R-ILI9341-0.2.4.9_noOTA.bin

It includes touch, BOOT navigation, sleep/wake, RGB status, and Pi-Star touch-SSH, but does not support OTA updates. The original 2.4.9 OTA image remains unchanged. To flash this separately named factory image without a full-chip erase (preserving NVS settings), use:

esptool.exe --chip esp32 --port COM5 --baud 460800 write-flash -z ^
  0x1000 firmware\esp32-2432S028R-ILI9341-0.2.4.9_noOTA.bootloader.bin ^
  0x8000 firmware\esp32-2432S028R-ILI9341-0.2.4.9_noOTA.partitions.bin ^
  0xe000 firmware\esp32-2432S028R-ILI9341-0.2.4.9_noOTA.boot.bin ^
  0x10000 firmware\esp32-2432S028R-ILI9341-0.2.4.9_noOTA.bin

Alternative partition option syntax:

build_firmware.bat --partition ota CYD_ST7789
build_firmware.bat --partition factory CYD_ST7789

Temporary Arduino build folders are created under:

content\_build_work

The script removes temporary build folders after a successful build so the firmware folder stays clean.

Firmware output goes here:

content\firmware

Example output files:

content\firmware\esp32s3-WS8048S070C.bin
content\firmware\esp32s3-WS8048S070C.boot.bin
content\firmware\esp32s3-WS8048S070C.bootloader.bin
content\firmware\esp32s3-WS8048S070C.partitions.bin

For the ESP32-S3 targets, some builds may not generate a .boot.bin file. The flash tool handles this automatically.


***** ESP32 CYD partition modes *****

The original ESP32 CYD boards use 4 MB flash. Because of this, OTA and huge firmware builds need different partition layouts.

OTA mode:

build_firmware.bat --ota CYD_ST7789
build_firmware.bat --ota CYD_ILI9341

Uses:

content\partitions_ota.csv

OTA mode creates two app slots:

app0 / ota_0
app1 / ota_1

Maximum app size in OTA mode:

0x1F0000 bytes = 2,031,616 bytes = about 1.94 MiB

Use this mode if you want OTA updates. If the firmware .bin is bigger than this limit, OTA will not work; build with the factory partition instead.

CYD OTA-squeeze builds keep the fonts used by the display UI and omit unused TFT_eSPI smooth/free-font support and built-in fonts 6 and 8 to reduce flash usage. The screensaver's font 7 and all regular UI fonts remain enabled.

Factory / huge-app mode:

build_firmware.bat --factory CYD_ST7789
build_firmware.bat --factory CYD_ILI9341

Uses:

content\partitions.csv

Factory mode creates one large app partition.

Maximum app size in factory mode:

0x3E0000 bytes = 4,063,232 bytes = about 3.88 MiB

Use this mode when the firmware is too large for OTA. This mode is for serial flashing and does not support OTA updates.

The build tool checks the generated .bin size after every firmware build. If the .bin is too large for the selected partition mode, the build will fail with a clear size error.

Important partition notes:

- --ota and --factory affect the original ESP32 CYD targets.
- ESP32-S3 targets use the generated 16 MB custom OTA layout from the build tool.
- Rebuild before flashing if you change the partition mode.
- Flash the matching .partitions.bin together with the matching firmware .bin.
- OTA and factory/huge-app partition binaries are not interchangeable.


***** Windows desktop version build *****

The desktop version is built with MinGW using the Makefile in the content folder.

Default MinGW path used by build_firmware.bat:

C:\devcpp\i686-w64-mingw32\bin

The desktop build is equivalent to:

set PATH=C:\devcpp\i686-w64-mingw32\bin;%PATH%
mingw32-make -f Makefile

If MinGW is installed somewhere else, set MINGW_BIN before running:

set "MINGW_BIN=C:\path\to\i686-w64-mingw32\bin"
build_firmware.bat --desktop-only


***** Flashing on Windows - recommended method *****

Use the separate flash tool:

flash_firmware.bat

Put it in the content folder next to esptool.exe and the firmware folder:

content\flash_firmware.bat
content\esptool.exe
content\firmware\

Double-click:

flash_firmware.bat

Menu:

1) Flash firmware to a display
2) List serial COM ports
3) Check paths and firmware folder
0) Exit

When flashing, the tool will:

1. List detected COM ports.
2. Ask which COM port to use.
3. Ask which display/device you have.
4. Check that the needed .bin files exist in content\firmware.
5. Ask for confirmation.
6. Erase flash and write the selected firmware.

Command-line examples:

flash_firmware.bat --target WS8048S070C --port COM5
flash_firmware.bat --target EC8048S070B --port COM7
flash_firmware.bat CYD_ILI9341 COM5
flash_firmware.bat CYD_ILI9341_NO_TOUCH COM5
flash_firmware.bat CYD_ST7789 COM5
flash_firmware.bat WS8048S070C COM5

Skip erase-flash if needed:

flash_firmware.bat --target WS8048S070C --port COM5 --no-erase

List COM ports:

flash_firmware.bat --list-ports

Check flash tool paths:

flash_firmware.bat --check

If flashing fails at "Connecting...", hold the BOOT button while connecting or while the flash starts, then release after the connection begins.


***** Manual flashing with esptool.exe on Windows *****

The flash_firmware.bat tool is recommended. These commands are only for manual flashing.

Replace COM7 with the correct serial port for your device.

2432S028R - ILI9341:

esptool.exe --chip esp32 --port COM7 --baud 460800 write-flash -z 0x1000 firmware\esp32-2432S028R-ILI9341.bootloader.bin 0x8000 firmware\esp32-2432S028R-ILI9341.partitions.bin 0xe000 firmware\esp32-2432S028R-ILI9341.boot.bin 0x10000 firmware\esp32-2432S028R-ILI9341.bin

2432S028R - ILI9341 V2:

esptool.exe --chip esp32 --port COM7 --baud 460800 write-flash -z 0x1000 firmware\esp32-2432S028R-ILI9341-V2.bootloader.bin 0x8000 firmware\esp32-2432S028R-ILI9341-V2.partitions.bin 0xe000 firmware\esp32-2432S028R-ILI9341-V2.boot.bin 0x10000 firmware\esp32-2432S028R-ILI9341-V2.bin

2432S028R - ST7789:

esptool.exe --chip esp32 --port COM7 --baud 460800 write-flash -z 0x1000 firmware\esp32-2432S028R-ST7789.bootloader.bin 0x8000 firmware\esp32-2432S028R-ST7789.partitions.bin 0xe000 firmware\esp32-2432S028R-ST7789.boot.bin 0x10000 firmware\esp32-2432S028R-ST7789.bin

ESP32-S3 display with boot.bin file, example WS8048S070C:

esptool.exe --chip esp32s3 --port COM7 --baud 460800 write-flash -z 0x0000 firmware\esp32s3-WS8048S070C.bootloader.bin 0x8000 firmware\esp32s3-WS8048S070C.partitions.bin 0xe000 firmware\esp32s3-WS8048S070C.boot.bin 0x10000 firmware\esp32s3-WS8048S070C.bin

ESP32-S3 display without boot.bin file, example JC3248W535C:

esptool.exe --chip esp32s3 --port COM7 --baud 460800 write-flash -z 0x0000 firmware\esp32s3-JC3248W535C.bootloader.bin 0x8000 firmware\esp32s3-JC3248W535C.partitions.bin 0x10000 firmware\esp32s3-JC3248W535C.bin

Use the matching firmware prefix for your display:

esp32-2432S028R-ILI9341
esp32-2432S028R-ILI9341-V2
esp32-2432S028R-ST7789
esp32s3-JC3248W535C
esp32s3-WS8048S043C
esp32s3-WS8048S070C
esp32s3-EC8048S070C
esp32s3-EC8048S070B
esp32s3-EC8048S070CT
esp32s3-WSTOUCHLCD28


***** Flashing with Python / Linux *****

First install esptool:

pip install esptool

On Linux, your device will usually appear as something like /dev/ttyUSB0 or /dev/ttyACM0.

Replace /dev/ttyUSB0 with the correct serial device for your system.

2432S028R - ILI9341:

python -m esptool --chip esp32 --port /dev/ttyUSB0 --baud 460800 write-flash -z 0x1000 firmware/esp32-2432S028R-ILI9341.bootloader.bin 0x8000 firmware/esp32-2432S028R-ILI9341.partitions.bin 0xe000 firmware/esp32-2432S028R-ILI9341.boot.bin 0x10000 firmware/esp32-2432S028R-ILI9341.bin

2432S028R - ILI9341 V2:

python -m esptool --chip esp32 --port /dev/ttyUSB0 --baud 460800 write-flash -z 0x1000 firmware/esp32-2432S028R-ILI9341-V2.bootloader.bin 0x8000 firmware/esp32-2432S028R-ILI9341-V2.partitions.bin 0xe000 firmware/esp32-2432S028R-ILI9341-V2.boot.bin 0x10000 firmware/esp32-2432S028R-ILI9341-V2.bin

2432S028R - ST7789:

python -m esptool --chip esp32 --port /dev/ttyUSB0 --baud 460800 write-flash -z 0x1000 firmware/esp32-2432S028R-ST7789.bootloader.bin 0x8000 firmware/esp32-2432S028R-ST7789.partitions.bin 0xe000 firmware/esp32-2432S028R-ST7789.boot.bin 0x10000 firmware/esp32-2432S028R-ST7789.bin

ESP32-S3 display with boot.bin file, example WS8048S070C:

python -m esptool --chip esp32s3 --port /dev/ttyUSB0 --baud 460800 write-flash -z 0x0000 firmware/esp32s3-WS8048S070C.bootloader.bin 0x8000 firmware/esp32s3-WS8048S070C.partitions.bin 0xe000 firmware/esp32s3-WS8048S070C.boot.bin 0x10000 firmware/esp32s3-WS8048S070C.bin

ESP32-S3 display without boot.bin file, example JC3248W535C:

python -m esptool --chip esp32s3 --port /dev/ttyUSB0 --baud 460800 write-flash -z 0x0000 firmware/esp32s3-JC3248W535C.bootloader.bin 0x8000 firmware/esp32s3-JC3248W535C.partitions.bin 0x10000 firmware/esp32s3-JC3248W535C.bin


***** Notes *****

- Use build_firmware.bat only for building.
- Use flash_firmware.bat only for flashing.
- Firmware files must exist in content\firmware before flashing.
- Run build_firmware.bat --install once before the first Arduino CLI build.
- Use --ota if you need OTA updates on ESP32 CYD.
- Use --factory if you need the larger ESP32 CYD app partition and do not need OTA.
- This source version has no WAV/audio playback support or sound build option.
- CYD OTA-squeeze builds use a compact RGB LED signal driver and remove only unused TFT_eSPI fonts.
- Rebuild and reflash after changing partition mode.
- If Arduino CLI cannot find libraries, check C:\ArduinoIDE\Data\Lib and C:\ArduinoIDE\Data\Sketchbook\libraries.
- If Pi-Star SSH support is enabled, the required SSH library must also be available in your Arduino libraries.
- Use at your own risk.
