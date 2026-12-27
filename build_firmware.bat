@echo off
setlocal EnableExtensions EnableDelayedExpansion

set "SCRIPT_DIR=%~dp0"
set "SKETCH_NAME=mmdvm-display"
set "FIRMWARE_DIR=%SCRIPT_DIR%firmware"
set "WORK_ROOT=%SCRIPT_DIR%_build_work"
set "STAGE_ROOT=%WORK_ROOT%\stage"
set "SKETCH_DIR=%STAGE_ROOT%\%SKETCH_NAME%"
set "BUILD_ROOT=%WORK_ROOT%\arduino-builds"
set "TEMP_OUT_ROOT=%WORK_ROOT%\arduino-output"
set "ORIGINAL_PARTITIONS=%WORK_ROOT%\partitions-original.csv"
set "LFS_CSV=%SCRIPT_DIR%partitions_littlefs.csv"
set "LFS_IMAGE=%SCRIPT_DIR%littlefs-ota16mb_8048.bin"
set "PARTITIONS_OTA_CSV=%SCRIPT_DIR%partitions_ota.csv"
set "PARTITIONS_CSV=%SCRIPT_DIR%partitions_huge.csv"

if not defined ARDUINO_PORTABLE_ROOT set "ARDUINO_PORTABLE_ROOT=C:\ArduinoIDE"
if not defined ARDUINO_PORTABLE_DATA set "ARDUINO_PORTABLE_DATA=%ARDUINO_PORTABLE_ROOT%\Data"
if not defined MINGW_BIN set "MINGW_BIN=C:\w64devkit\bin"

if not defined ESP32_FQBN set "ESP32_FQBN=esp32:esp32:esp32:PartitionScheme=custom,FlashSize=4M"
if not defined ESP32S3_FQBN set "ESP32S3_FQBN=esp32:esp32:esp32s3:PartitionScheme=custom,FlashSize=16M,FlashMode=qio,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc,UploadMode=default"
if not defined ESP32S3_8M_FQBN set "ESP32S3_8M_FQBN=esp32:esp32:esp32s3:PartitionScheme=custom,FlashSize=8M,FlashMode=qio,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc,UploadMode=default"
if not defined ESP32S3_4M_FQBN set "ESP32S3_4M_FQBN=esp32:esp32:esp32s3:PartitionScheme=custom,FlashSize=4M,FlashMode=qio,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc,UploadMode=default"

if not defined ENABLE_PISTAR_TOUCH_SSH set "ENABLE_PISTAR_TOUCH_SSH=1"
if not defined CYD_OTA_SQUEEZE set "CYD_OTA_SQUEEZE=1"
if not defined MMDVM_CYD_OTA_KEEP_SSH set "MMDVM_CYD_OTA_KEEP_SSH=0"
if not defined TARGET_LIST_AUTO_DOWNLOAD set "TARGET_LIST_AUTO_DOWNLOAD=0"
if not defined ESP32_PARTITION_MODE set "ESP32_PARTITION_MODE=ota"

call :ResetModes
call :RefreshCommonFlags
call :SetupPortablePaths

if "%~1"=="" goto :MainMenu
if /I "%~1"=="--menu" goto :MainMenu

call :ParseArgs %*
if errorlevel 1 exit /b 1
if "%EXIT_NOW%"=="1" exit /b %EXIT_CODE%

call :RunRequestedActions
exit /b %ERRORLEVEL%

:MainMenu
cls
echo ================================================================
echo MMDVM-Display build tool
echo ================================================================
echo.
echo Project folder:
echo   %SCRIPT_DIR%
echo.
echo Current build options:
echo   ESP32 partition:     %ESP32_PARTITION_MODE% ^(ota or factory^)
echo.
echo  1^) Build firmware for all displays
echo  2^) Build Windows desktop version only
echo  3^) Build firmware for all displays + desktop
echo  4^) Build factory/OTA and LittleFS variants
echo  5^) Install/update Arduino ESP32 core and libraries
echo  6^) Check paths/configuration
echo  7^) Toggle ESP32 partition: OTA / Factory
echo  8^) Show Help
echo  0^) Exit
echo.
set "MENU_CHOICE="
set /p "MENU_CHOICE=Choose: "

if "%MENU_CHOICE%"=="1" (
  call :ResetModes
  set "DO_FIRMWARE=1"
  set "DO_DESKTOP=0"
  call :RunRequestedActions
  pause
  goto :MainMenu
)

if "%MENU_CHOICE%"=="2" (
  call :ResetModes
  set "DO_FIRMWARE=0"
  set "DO_DESKTOP=1"
  call :RunRequestedActions
  pause
  goto :MainMenu
)

if "%MENU_CHOICE%"=="3" (
  call :ResetModes
  set "DO_FIRMWARE=1"
  set "DO_DESKTOP=1"
  call :RunRequestedActions
  pause
  goto :MainMenu
)

if "%MENU_CHOICE%"=="4" (
  call :ResetModes
  set "DO_FIRMWARE=1"
  set "DO_DESKTOP=0"
  set "BUILD_VARIANTS=1"
  call :RunRequestedActions
  pause
  goto :MainMenu
)

if "%MENU_CHOICE%"=="5" (
  call :ResetModes
  set "DO_FIRMWARE=0"
  set "DO_DESKTOP=0"
  set "INSTALL_DEPS=1"
  call :RunRequestedActions
  pause
  goto :MainMenu
)

if "%MENU_CHOICE%"=="6" (
  call :ResetModes
  set "DO_FIRMWARE=0"
  set "DO_DESKTOP=0"
  set "CHECK_ONLY=1"
  call :RunRequestedActions
  pause
  goto :MainMenu
)

if "%MENU_CHOICE%"=="7" (
  call :ToggleEsp32Partition
  goto :MainMenu
)

if "%MENU_CHOICE%"=="8" (
  call :ShowHelp
  pause
  goto :MainMenu
)

if "%MENU_CHOICE%"=="0" exit /b 0

echo.
echo Unknown choice.
pause
goto :MainMenu

:ResetModes
set "DO_FIRMWARE=1"
set "DO_DESKTOP=1"
set "INSTALL_DEPS=0"
set "CHECK_ONLY=0"
set "KEEP_BUILD=0"
set "BUILD_VARIANTS=0"
set "ONLY_TARGET="
set "FAILED=0"
set "EXIT_NOW=0"
set "EXIT_CODE=0"
exit /b 0

:RefreshCommonFlags
set "COMMON_FLAGS=-DENABLE_PISTAR_TOUCH_SSH=%ENABLE_PISTAR_TOUCH_SSH% -DMMDVM_DEFAULT_DESKTOP_ONLY=0 -DMMDVM_CYD_OTA_SQUEEZE=%CYD_OTA_SQUEEZE% -DMMDVM_CYD_OTA_KEEP_SSH=%MMDVM_CYD_OTA_KEEP_SSH% -DCORE_DEBUG_LEVEL=0"
if "%CYD_OTA_SQUEEZE%"=="1" set "COMMON_FLAGS=%COMMON_FLAGS% -DFILE_MANAGER_ENABLE_ZIP=0 -DENABLE_TARGET_LIST_SD_LOOKUP=1 -DENABLE_TARGET_LIST_AUTO_DOWNLOAD=%TARGET_LIST_AUTO_DOWNLOAD% -DCONFIG_JSON_DOC_CAPACITY=24576"
set "FULL_COMMON_FLAGS=-DENABLE_PISTAR_TOUCH_SSH=%ENABLE_PISTAR_TOUCH_SSH% -DMMDVM_DEFAULT_DESKTOP_ONLY=0 -DMMDVM_CYD_OTA_SQUEEZE=0 -DMMDVM_CYD_OTA_KEEP_SSH=1 -DCORE_DEBUG_LEVEL=0 -DFILE_MANAGER_ENABLE_ZIP=1 -DENABLE_TARGET_LIST_SD_LOOKUP=1 -DENABLE_TARGET_LIST_AUTO_DOWNLOAD=%TARGET_LIST_AUTO_DOWNLOAD% -DCONFIG_JSON_DOC_CAPACITY=32768"
exit /b 0

:ToggleEsp32Partition
if /I "%ESP32_PARTITION_MODE%"=="ota" (
  set "ESP32_PARTITION_MODE=factory"
  set "CYD_OTA_SQUEEZE=0"
) else (
  set "ESP32_PARTITION_MODE=ota"
  set "CYD_OTA_SQUEEZE=1"
)
exit /b 0

:SetEsp32PartitionOption
set "REQ_PART=%~1"
if /I "%REQ_PART%"=="ota" (
  set "ESP32_PARTITION_MODE=ota"
  exit /b 0
)
if /I "%REQ_PART%"=="4m-ota" (
  set "ESP32_PARTITION_MODE=ota"
  exit /b 0
)
if /I "%REQ_PART%"=="huge" (
  set "ESP32_PARTITION_MODE=factory"
  exit /b 0
)
if /I "%REQ_PART%"=="factory" (
  set "ESP32_PARTITION_MODE=factory"
  exit /b 0
)
if /I "%REQ_PART%"=="factory" (
  set "ESP32_PARTITION_MODE=factory"
  exit /b 0
)
if /I "%REQ_PART%"=="no-ota" (
  set "ESP32_PARTITION_MODE=factory"
  exit /b 0
)
echo ERROR: Unknown ESP32 partition mode "%REQ_PART%".
echo Valid modes: ota, factory
exit /b 1

:RunRequestedActions
set "FAILED=0"

if "%DO_FIRMWARE%"=="1" call :FindCli || exit /b 1
if "%INSTALL_DEPS%"=="1" call :FindCli || exit /b 1
if "%CHECK_ONLY%"=="1" call :FindCli || exit /b 1

if "%CHECK_ONLY%"=="1" (
  call :ShowConfig
  exit /b !ERRORLEVEL!
)

if "%INSTALL_DEPS%"=="1" (
  call :InstallDeps
  exit /b !ERRORLEVEL!
)

if "%DO_FIRMWARE%"=="1" (
  call :PrepareSketch || exit /b 1
  if "%BUILD_VARIANTS%"=="1" (
    call :BuildFirmwareVariants
  ) else (
    call :BuildFirmwareSet
  )
  call :CleanFirmwareFolders
)

if "%DO_DESKTOP%"=="1" (
  call :BuildDesktop
  if errorlevel 1 set "FAILED=1"
)

if "%KEEP_BUILD%"=="0" call :CleanupWork

if "%FAILED%"=="0" (
  echo.
  echo ================================================================
  echo Build completed.
  if "%DO_FIRMWARE%"=="1" echo Firmware files are in: %FIRMWARE_DIR%
  if "%DO_DESKTOP%"=="1" echo Desktop build was run from: %SCRIPT_DIR%
  echo ================================================================
  exit /b 0
) else (
  echo.
  echo ================================================================
  echo One or more builds failed. Scroll up to the first error message.
  if "%DO_FIRMWARE%"=="1" echo Successful firmware files are in: %FIRMWARE_DIR%
  echo ================================================================
  exit /b 1
)

:ParseArgs
if "%~1"=="" exit /b 0
if /I "%~1"=="--help" (
  call :ShowHelp
  set "EXIT_NOW=1"
  set "EXIT_CODE=0"
  exit /b 0
)
if /I "%~1"=="-h" (
  call :ShowHelp
  set "EXIT_NOW=1"
  set "EXIT_CODE=0"
  exit /b 0
)
if /I "%~1"=="--check" (
  set "DO_FIRMWARE=0"
  set "DO_DESKTOP=0"
  set "CHECK_ONLY=1"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--install" (
  set "DO_FIRMWARE=0"
  set "DO_DESKTOP=0"
  set "INSTALL_DEPS=1"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--firmware-only" (
  set "DO_FIRMWARE=1"
  set "DO_DESKTOP=0"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--desktop-only" (
  set "DO_FIRMWARE=0"
  set "DO_DESKTOP=1"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--all" (
  set "DO_FIRMWARE=1"
  set "DO_DESKTOP=1"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--firmware-desktop" (
  set "DO_FIRMWARE=1"
  set "DO_DESKTOP=1"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--no-desktop" (
  set "DO_DESKTOP=0"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--no-firmware" (
  set "DO_FIRMWARE=0"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--keep-build" (
  set "KEEP_BUILD=1"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--variants" (
  set "BUILD_VARIANTS=1"
  set "DO_FIRMWARE=1"
  set "DO_DESKTOP=0"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--cyd-ota" (
  set "ESP32_PARTITION_MODE=ota"
  set "CYD_OTA_SQUEEZE=0"
  call :RefreshCommonFlags
  shift
  goto :ParseArgs
)
if /I "%~1"=="--target-auto-download" (
  set "TARGET_LIST_AUTO_DOWNLOAD=1"
  call :RefreshCommonFlags
  shift
  goto :ParseArgs
)
if /I "%~1"=="--no-target-auto-download" (
  set "TARGET_LIST_AUTO_DOWNLOAD=0"
  call :RefreshCommonFlags
  shift
  goto :ParseArgs
)
if /I "%~1"=="--cyd-ota-targetlist" (
  set "ESP32_PARTITION_MODE=ota"
  set "CYD_OTA_SQUEEZE=1"
  call :RefreshCommonFlags
  shift
  goto :ParseArgs
)
if /I "%~1"=="--cyd-ota-squeeze" (
  set "ESP32_PARTITION_MODE=ota"
  set "CYD_OTA_SQUEEZE=1"
  call :RefreshCommonFlags
  shift
  goto :ParseArgs
)
if /I "%~1"=="--ota-squeeze" (
  set "ESP32_PARTITION_MODE=ota"
  set "CYD_OTA_SQUEEZE=1"
  call :RefreshCommonFlags
  shift
  goto :ParseArgs
)
if /I "%~1"=="--ota" (
  set "ESP32_PARTITION_MODE=ota"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--factory" (
  set "ESP32_PARTITION_MODE=factory"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--no-ota" (
  set "ESP32_PARTITION_MODE=factory"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--factory" (
  set "ESP32_PARTITION_MODE=factory"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--partition" (
  if "%~2"=="" (
    echo ERROR: --partition needs ota or factory.
    exit /b 1
  )
  call :SetEsp32PartitionOption "%~2" || exit /b 1
  shift
  shift
  goto :ParseArgs
)
if /I "%~1"=="--target" (
  if "%~2"=="" (
    echo ERROR: --target needs a value, for example EC8048S070B.
    exit /b 1
  )
  if defined ONLY_TARGET (
    echo ERROR: Only one firmware target can be specified.
    echo.
    call :ShowHelp
    exit /b 1
  )
  set "ONLY_TARGET=%~2"
  set "DO_FIRMWARE=1"
  set "DO_DESKTOP=0"
  shift
  shift
  goto :ParseArgs
)
if defined ONLY_TARGET (
  echo ERROR: Only one firmware target can be specified.
  echo.
  call :ShowHelp
  exit /b 1
)
set "ONLY_TARGET=%~1"
set "DO_FIRMWARE=1"
set "DO_DESKTOP=0"
shift
goto :ParseArgs

:ShowHelp
echo.
echo Usage:
echo   build_firmware.bat
echo   build_firmware.bat --firmware-only
echo   build_firmware.bat --desktop-only
echo   build_firmware.bat --all
echo   build_firmware.bat --install
echo   build_firmware.bat --check
echo   build_firmware.bat --ota CYD_ST7789
echo   build_firmware.bat --ota --target EC8048S070B
echo   build_firmware.bat --cyd-ota CYD_ST7789
echo   build_firmware.bat --cyd-ota-targetlist CYD_ST7789
echo   build_firmware.bat --cyd-ota-squeeze CYD_ST7789
echo   build_firmware.bat --factory CYD_ST7789
echo   build_firmware.bat --variants
echo   build_firmware.bat --variants --target EC8048S070B
echo   build_firmware.bat WS8048S070C
echo.
echo Options:
echo   --install        Install/update ESP32 core and required Arduino libraries.
echo   --check          Show Arduino CLI and portable data configuration.
echo   --firmware-only  Build only the firmware .bin files.
echo   --target NAME     Build one display target, for example EC8048S070B.
echo   --desktop-only   Build only the Windows desktop version with MinGW.
echo   --all            Build firmware and desktop.
echo   --keep-build     Keep temporary _build_work folder for debugging.
echo   --variants       Build factory/OTA and LittleFS artifacts for supported 4MB, 8MB and 16MB layouts.
echo   --cyd-ota        4MB CYD OTA build: keeps SSH and target lists.
echo   --cyd-ota-targetlist 4MB CYD OTA build: keeps SSH and target-list SD lookup/manual update, disables ZIP extraction.
echo   --cyd-ota-squeeze Same as --cyd-ota-targetlist. Target-list lookup/download stays enabled.
echo   --target-auto-download Enable compile-time automatic target-list download loop ^(larger build^).
echo   --ota            Use 4MB ESP32 OTA layout: app0/app1, max app 0x1F0000.
echo   --factory        Use 4MB ESP32 factory layout: one huge app, no OTA.
echo   --partition MODE Same as --ota or --factory. MODE: ota, factory.
echo.
echo Firmware output:
echo   firmware\esp32-2432S028R-ILI9341.bin
echo   firmware\esp32-2432S028R-ILI9341.boot.bin
echo   firmware\esp32-2432S028R-ILI9341.bootloader.bin
echo   firmware\esp32-2432S028R-ILI9341.partitions.bin
echo   firmware\esp32-2432S028R-ILI9341-TOUCH-NO-NAV.bin
echo   firmware\esp32-2432S028R-ILI9341-NO-TOUCH.bin
echo   ...same pattern for the other displays.
echo   --variants adds -factory, -ota, -factory8mb, -ota8mb,
echo   -factory16mb and -ota16mb where the target flash supports them.
echo   Unsuffixed files remain aliases of the target's native OTA build.
echo.
echo Valid firmware targets:
echo   CYD_ST7789, CYD_ILI9341, CYD_ILI9341_TOUCH_NO_NAV, CYD_ILI9341_V2, CYD_ILI9341_NO_TOUCH
echo   JC3248W535C, WS8048S043C, WS8048S070C, CYD8048S070C
echo   EC8048S070C, EC8048S070B, EC8048S070CT, WSTOUCHLCD28
echo.
echo Flashing is separate:
echo   flash_firmware.bat
echo.
exit /b 0

:SetupPortablePaths
if exist "%ARDUINO_PORTABLE_DATA%" (
  if not defined ARDUINO_DATA_DIR set "ARDUINO_DATA_DIR=%ARDUINO_PORTABLE_DATA%\Arduino15"
  if not defined ARDUINO_USER_DIR set "ARDUINO_USER_DIR=%ARDUINO_PORTABLE_DATA%\Sketchbook"
)
if defined ARDUINO_DATA_DIR if not defined ARDUINO_DOWNLOADS_DIR set "ARDUINO_DOWNLOADS_DIR=%ARDUINO_DATA_DIR%\staging"

if defined ARDUINO_DATA_DIR set "ARDUINO_DIRECTORIES_DATA=%ARDUINO_DATA_DIR%"
if defined ARDUINO_USER_DIR set "ARDUINO_DIRECTORIES_USER=%ARDUINO_USER_DIR%"
if defined ARDUINO_DOWNLOADS_DIR set "ARDUINO_DIRECTORIES_DOWNLOADS=%ARDUINO_DOWNLOADS_DIR%"

if not defined ARDUINO_BOARD_MANAGER_ADDITIONAL_URLS set "ARDUINO_BOARD_MANAGER_ADDITIONAL_URLS=https://espressif.github.io/arduino-esp32/package_esp32_index.json"

set "LIBRARY_ARGS="
if not defined ARDUINO_EXTRA_LIBS (
  if exist "%ARDUINO_PORTABLE_DATA%\Lib" set "ARDUINO_EXTRA_LIBS=%ARDUINO_PORTABLE_DATA%\Lib"
)
if defined ARDUINO_EXTRA_LIBS set LIBRARY_ARGS=--libraries "%ARDUINO_EXTRA_LIBS%"
exit /b 0

:FindCli
if defined ARDUINO_CLI (
  "%ARDUINO_CLI%" version >nul 2>&1
  if not errorlevel 1 exit /b 0
  echo WARNING: ARDUINO_CLI was set but could not be run:
  echo   %ARDUINO_CLI%
)

set "ARDUINO_CLI="

for %%P in (
  "%ARDUINO_PORTABLE_ROOT%\resources\app\lib\backend\resources\arduino-cli.exe"
  "%ARDUINO_PORTABLE_ROOT%\App\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
  "%ARDUINO_PORTABLE_ROOT%\App\arduino-ide\resources\app\lib\backend\resources\arduino-cli.exe"
  "%ARDUINO_PORTABLE_ROOT%\App\ArduinoIDE\resources\app\lib\backend\resources\arduino-cli.exe"
  "%ProgramFiles%\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
  "%LocalAppData%\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
) do (
  if exist "%%~P" (
    set "ARDUINO_CLI=%%~P"
    goto :TestCli
  )
)

for /f "delims=" %%P in ('where arduino-cli.exe 2^>nul') do (
  set "ARDUINO_CLI=%%P"
  goto :TestCli
)

echo ERROR: Arduino CLI was not found.
echo I checked portable Arduino IDE paths under:
echo   %ARDUINO_PORTABLE_ROOT%
echo and also checked PATH.
echo.
echo Set it manually, for example:
echo   set "ARDUINO_CLI=C:\ArduinoIDE\resources\app\lib\backend\resources\arduino-cli.exe"
echo   build_firmware.bat --check
exit /b 1

:TestCli
"%ARDUINO_CLI%" version >nul 2>&1
if errorlevel 1 (
  echo ERROR: Found Arduino CLI but it could not be run:
  echo   %ARDUINO_CLI%
  exit /b 1
)
exit /b 0

:DetectSketch
set "SOURCE_SKETCH_DIR="
if exist "%SCRIPT_DIR%%SKETCH_NAME%\%SKETCH_NAME%.ino" set "SOURCE_SKETCH_DIR=%SCRIPT_DIR%%SKETCH_NAME%"
if not defined SOURCE_SKETCH_DIR if exist "%SCRIPT_DIR%%SKETCH_NAME%.ino" set "SOURCE_SKETCH_DIR=%SCRIPT_DIR%"
if defined SOURCE_SKETCH_DIR exit /b 0
exit /b 1

:ShowConfig
call :DetectSketch
if errorlevel 1 set "SOURCE_SKETCH_DIR=NOT FOUND"

echo.
echo ================================================================
echo Build configuration
echo ================================================================
echo Project folder:    %SCRIPT_DIR%
echo Sketch source:     %SOURCE_SKETCH_DIR%
echo Firmware output:   %FIRMWARE_DIR%
echo Work folder:       %WORK_ROOT%
echo.
echo Arduino CLI:       %ARDUINO_CLI%
echo Portable root:     %ARDUINO_PORTABLE_ROOT%
echo Portable data:     %ARDUINO_PORTABLE_DATA%
echo Arduino15/data:    %ARDUINO_DIRECTORIES_DATA%
echo Sketchbook/user:   %ARDUINO_DIRECTORIES_USER%
echo Downloads/staging: %ARDUINO_DIRECTORIES_DOWNLOADS%
if defined ARDUINO_EXTRA_LIBS echo Extra libraries:   %ARDUINO_EXTRA_LIBS%
echo Board URL:         %ARDUINO_BOARD_MANAGER_ADDITIONAL_URLS%
echo Common flags:      %COMMON_FLAGS%
echo CYD OTA squeeze:   %CYD_OTA_SQUEEZE% ^(1=enabled, 0=disabled^)
echo Target auto DL:   %TARGET_LIST_AUTO_DOWNLOAD% ^(1=enabled, 0=disabled^)
echo ESP32 partition:   %ESP32_PARTITION_MODE% ^(ota or factory^)
echo Native 16MB:       %LFS_CSV%
echo LittleFS image:    %LFS_IMAGE%
echo OTA CSV:           %PARTITIONS_OTA_CSV%
echo Huge app CSV:      %PARTITIONS_CSV%
echo ESP32 FQBN:        %ESP32_FQBN%
echo ESP32-S3 FQBN:     %ESP32S3_FQBN%
echo ESP32-S3 8MB FQBN: %ESP32S3_8M_FQBN%
echo ESP32-S3 4MB FQBN: %ESP32S3_4M_FQBN%
echo Build variants:    %BUILD_VARIANTS% ^(1=factory/OTA flash-size matrix^)
echo Partitions:        custom 4MB, 8MB and 16MB factory/OTA layouts
echo.
echo MinGW bin:         %MINGW_BIN%
echo.
if defined ARDUINO_CLI "%ARDUINO_CLI%" config dump --verbose
exit /b %ERRORLEVEL%

:InstallDeps
echo.
echo Installing/updating ESP32 core and required libraries into the portable data folders...
call :ShowConfig || exit /b 1
"%ARDUINO_CLI%" core update-index || exit /b 1
"%ARDUINO_CLI%" core install esp32:esp32 || exit /b 1
"%ARDUINO_CLI%" lib update-index || exit /b 1
"%ARDUINO_CLI%" lib install ArduinoJson || exit /b 1
"%ARDUINO_CLI%" lib install TFT_eSPI || exit /b 1
"%ARDUINO_CLI%" lib install XPT2046_Touchscreen || exit /b 1
"%ARDUINO_CLI%" lib install LovyanGFX || exit /b 1
"%ARDUINO_CLI%" lib install WebSockets || exit /b 1
"%ARDUINO_CLI%" lib install TJpg_Decoder || exit /b 1
"%ARDUINO_CLI%" lib install LibSSH-ESP32 || exit /b 1
"%ARDUINO_CLI%" lib install "GFX Library for Arduino" || exit /b 1
"%ARDUINO_CLI%" lib install PNGdec || exit /b 1
"%ARDUINO_CLI%" lib install lvgl || exit /b 1
echo Dependency install completed.
exit /b 0

:PrepareSketch
call :DetectSketch
if errorlevel 1 (
  echo ERROR: Could not find the Arduino sketch.
  echo Expected one of these:
  echo   %SCRIPT_DIR%%SKETCH_NAME%\%SKETCH_NAME%.ino
  echo   %SCRIPT_DIR%%SKETCH_NAME%.ino
  exit /b 1
)

if exist "%WORK_ROOT%" rmdir /s /q "%WORK_ROOT%"
mkdir "%SKETCH_DIR%" || exit /b 1
mkdir "%BUILD_ROOT%" || exit /b 1
mkdir "%TEMP_OUT_ROOT%" || exit /b 1
if not exist "%FIRMWARE_DIR%" mkdir "%FIRMWARE_DIR%" || exit /b 1

xcopy "%SOURCE_SKETCH_DIR%\*" "%SKETCH_DIR%" /E /I /Y /Q >nul
if errorlevel 2 (
  echo ERROR: Could not copy sketch files from:
  echo   %SOURCE_SKETCH_DIR%
  exit /b 1
)

if exist "%SKETCH_DIR%\partitions.csv" (
  copy /y "%SKETCH_DIR%\partitions.csv" "%ORIGINAL_PARTITIONS%" >nul
) else (
  call :WritePartitions4MOTA "%ORIGINAL_PARTITIONS%"
)

if not exist "%SKETCH_DIR%\%SKETCH_NAME%.ino" (
  echo ERROR: Staged sketch is missing:
  echo   %SKETCH_DIR%\%SKETCH_NAME%.ino
  exit /b 1
)
exit /b 0

:BuildFirmwareSet
if defined ONLY_TARGET (
  call :BuildNamed "%ONLY_TARGET%"
) else (
  call :DeleteAllKnownArtifacts
  call :Build "CYD_ILI9341"      "esp32-2432S028R-ILI9341"    "%ESP32_FQBN%"   "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=0 -DMMDVM_CYD_BUTTON_NAV=1" "%ESP32_PARTITION_MODE%"
  call :Build "CYD_ILI9341_TOUCH_NO_NAV" "esp32-2432S028R-ILI9341-TOUCH-NO-NAV" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=0 -DMMDVM_CYD_BUTTON_NAV=0 -DMMDVM_CYD_DEEP_SLEEP=1" "%ESP32_PARTITION_MODE%"
  call :Build "CYD_ILI9341_NO_TOUCH" "esp32-2432S028R-ILI9341-NO-TOUCH" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=0 -DMMDVM_CYD_BUTTON_NAV=1 -DMMDVM_CYD_NO_TOUCH=1" "%ESP32_PARTITION_MODE%"
  call :Build "CYD_ILI9341_V2"   "esp32-2432S028R-ILI9341-V2" "%ESP32_FQBN%"   "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=1" "%ESP32_PARTITION_MODE%"
  call :Build "CYD_ST7789"       "esp32-2432S028R-ST7789"     "%ESP32_FQBN%"   "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=2 -DMMDVM_CYD_BUTTON_NAV=0 -DMMDVM_CYD_DEEP_SLEEP=1" "%ESP32_PARTITION_MODE%"
  call :Build "EC8048S070B"      "esp32s3-EC8048S070B"     "%ESP32S3_4M_FQBN%" "-DDISPLAY_BACKEND=5" "%ESP32_PARTITION_MODE%"
  call :Build "EC8048S070C"      "esp32s3-EC8048S070C"     "%ESP32S3_FQBN%" "-DDISPLAY_BACKEND=4" "16M"
  call :Build "EC8048S070CT"     "esp32s3-EC8048S070CT"    "%ESP32S3_FQBN%" "-DDISPLAY_BACKEND=6" "16M"
  call :Build "JC3248W535C"      "esp32s3-JC3248W535C"     "%ESP32S3_FQBN%" "-DDISPLAY_BACKEND=1" "16M"
  call :Build "WS8048S043C"      "esp32s3-WS8048S043C"     "%ESP32S3_FQBN%" "-DDISPLAY_BACKEND=2" "16M"
  call :Build "WS8048S070C"      "esp32s3-WS8048S070C"     "%ESP32S3_FQBN%" "-DDISPLAY_BACKEND=3" "16M"
  call :Build "CYD8048S070C"      "esp32s3-CYD8048S070C"     "%ESP32S3_FQBN%" "-DDISPLAY_BACKEND=8" "16M"
  call :Build "WSTOUCHLCD28"     "esp32s3-WSTOUCHLCD28"    "%ESP32S3_FQBN%" "-DDISPLAY_BACKEND=7" "16M"
)
exit /b 0

:BuildFirmwareVariants
if defined ONLY_TARGET (
  call :BuildVariantNamed "%ONLY_TARGET%"
) else (
  call :DeleteAllKnownArtifacts
  call :Build4MVariants "CYD_ILI9341" "esp32-2432S028R-ILI9341" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=0 -DMMDVM_CYD_BUTTON_NAV=1"
  call :Build4MVariants "CYD_ILI9341_TOUCH_NO_NAV" "esp32-2432S028R-ILI9341-TOUCH-NO-NAV" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=0 -DMMDVM_CYD_BUTTON_NAV=0 -DMMDVM_CYD_DEEP_SLEEP=1"
  call :Build4MVariants "CYD_ILI9341_NO_TOUCH" "esp32-2432S028R-ILI9341-NO-TOUCH" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=0 -DMMDVM_CYD_BUTTON_NAV=1 -DMMDVM_CYD_NO_TOUCH=1"
  call :Build4MVariants "CYD_ILI9341_V2" "esp32-2432S028R-ILI9341-V2" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=1"
  call :Build4MVariants "CYD_ST7789" "esp32-2432S028R-ST7789" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=2 -DMMDVM_CYD_BUTTON_NAV=0 -DMMDVM_CYD_DEEP_SLEEP=1"
  call :Build4MVariants "EC8048S070B" "esp32s3-EC8048S070B" "%ESP32S3_4M_FQBN%" "-DDISPLAY_BACKEND=5"
  call :BuildLargeFlashVariants "EC8048S070C" "esp32s3-EC8048S070C" "-DDISPLAY_BACKEND=4"
  call :BuildLargeFlashVariants "EC8048S070CT" "esp32s3-EC8048S070CT" "-DDISPLAY_BACKEND=6"
  call :BuildLargeFlashVariants "JC3248W535C" "esp32s3-JC3248W535C" "-DDISPLAY_BACKEND=1"
  call :BuildLargeFlashVariants "WS8048S043C" "esp32s3-WS8048S043C" "-DDISPLAY_BACKEND=2"
  call :BuildLargeFlashVariants "WS8048S070C" "esp32s3-WS8048S070C" "-DDISPLAY_BACKEND=3"
  call :BuildLargeFlashVariants "CYD8048S070C" "esp32s3-CYD8048S070C" "-DDISPLAY_BACKEND=8"
  call :BuildLargeFlashVariants "WSTOUCHLCD28" "esp32s3-WSTOUCHLCD28" "-DDISPLAY_BACKEND=7"
)
exit /b 0

:Build4MVariants
set "VAR_TARGET=%~1"
set "VAR_PREFIX=%~2"
set "VAR_FQBN=%~3"
set "VAR_FLAGS=%~4"
set "SAVED_COMMON_FLAGS=%COMMON_FLAGS%"
set "COMMON_FLAGS=%FULL_COMMON_FLAGS%"
call :Build "%VAR_TARGET%_FACTORY" "%VAR_PREFIX%-factory" "%VAR_FQBN%" "%VAR_FLAGS%" "factory"
set "COMMON_FLAGS=%SAVED_COMMON_FLAGS%"
call :Build "%VAR_TARGET%_OTA" "%VAR_PREFIX%-ota" "%VAR_FQBN%" "%VAR_FLAGS%" "ota"
call :CopyArtifactSet "%VAR_PREFIX%-ota" "%VAR_PREFIX%"
exit /b 0

:BuildLargeFlashVariants
set "VAR_TARGET=%~1"
set "VAR_PREFIX=%~2"
set "VAR_FLAGS=%~3"
set "SAVED_COMMON_FLAGS=%COMMON_FLAGS%"
set "COMMON_FLAGS=%FULL_COMMON_FLAGS%"
call :Build "%VAR_TARGET%_FACTORY8" "%VAR_PREFIX%-factory8mb" "%ESP32S3_8M_FQBN%" "%VAR_FLAGS%" "factory8mb"
call :Build "%VAR_TARGET%_OTA8" "%VAR_PREFIX%-ota8mb" "%ESP32S3_8M_FQBN%" "%VAR_FLAGS%" "ota8mb"
call :Build "%VAR_TARGET%_FACTORY16" "%VAR_PREFIX%-factory16mb" "%ESP32S3_FQBN%" "%VAR_FLAGS%" "factory16mb"
call :Build "%VAR_TARGET%_OTA16" "%VAR_PREFIX%-ota16mb" "%ESP32S3_FQBN%" "%VAR_FLAGS%" "ota16mb"
set "COMMON_FLAGS=%SAVED_COMMON_FLAGS%"
call :CopyArtifactSet "%VAR_PREFIX%-factory16mb" "%VAR_PREFIX%-factory"
call :CopyArtifactSet "%VAR_PREFIX%-ota16mb" "%VAR_PREFIX%-ota"
call :Build "%VAR_TARGET%_LITTLEFS" "%VAR_PREFIX%-littlefs" "%ESP32S3_FQBN%" "%VAR_FLAGS%" "16M"
if errorlevel 1 exit /b 1
call :CopyArtifactSet "%VAR_PREFIX%-littlefs" "%VAR_PREFIX%"
exit /b 0

:BuildVariantNamed
set "TARGET=%~1"
if /I "%TARGET%"=="ST7789" set "TARGET=CYD_ST7789"
if /I "%TARGET%"=="ILI9341" set "TARGET=CYD_ILI9341"
if /I "%TARGET%"=="ILI9341_V2" set "TARGET=CYD_ILI9341_V2"
if /I "%TARGET%"=="ILI9341_NO_TOUCH" set "TARGET=CYD_ILI9341_NO_TOUCH"
if /I "%TARGET%"=="ILI9341_TOUCH_NO_NAV" set "TARGET=CYD_ILI9341_TOUCH_NO_NAV"
if /I "%TARGET%"=="CYD_ST7789" (
  call :Build4MVariants "CYD_ST7789" "esp32-2432S028R-ST7789" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=2 -DMMDVM_CYD_BUTTON_NAV=0 -DMMDVM_CYD_DEEP_SLEEP=1"
  exit /b
)
if /I "%TARGET%"=="CYD_ILI9341" (
  call :Build4MVariants "CYD_ILI9341" "esp32-2432S028R-ILI9341" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=0 -DMMDVM_CYD_BUTTON_NAV=1"
  exit /b
)
if /I "%TARGET%"=="CYD_ILI9341_TOUCH_NO_NAV" (
  call :Build4MVariants "CYD_ILI9341_TOUCH_NO_NAV" "esp32-2432S028R-ILI9341-TOUCH-NO-NAV" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=0 -DMMDVM_CYD_BUTTON_NAV=0 -DMMDVM_CYD_DEEP_SLEEP=1"
  exit /b
)
if /I "%TARGET%"=="CYD_ILI9341_NO_TOUCH" (
  call :Build4MVariants "CYD_ILI9341_NO_TOUCH" "esp32-2432S028R-ILI9341-NO-TOUCH" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=0 -DMMDVM_CYD_BUTTON_NAV=1 -DMMDVM_CYD_NO_TOUCH=1"
  exit /b
)
if /I "%TARGET%"=="CYD_ILI9341_V2" (
  call :Build4MVariants "CYD_ILI9341_V2" "esp32-2432S028R-ILI9341-V2" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=1"
  exit /b
)
if /I "%TARGET%"=="EC8048S070B" (
  call :Build4MVariants "EC8048S070B" "esp32s3-EC8048S070B" "%ESP32S3_4M_FQBN%" "-DDISPLAY_BACKEND=5"
  exit /b
)
if /I "%TARGET%"=="EC8048S070C" (
  call :BuildLargeFlashVariants "EC8048S070C" "esp32s3-EC8048S070C" "-DDISPLAY_BACKEND=4"
  exit /b
)
if /I "%TARGET%"=="EC8048S070CT" (
  call :BuildLargeFlashVariants "EC8048S070CT" "esp32s3-EC8048S070CT" "-DDISPLAY_BACKEND=6"
  exit /b
)
if /I "%TARGET%"=="JC3248W535C" (
  call :BuildLargeFlashVariants "JC3248W535C" "esp32s3-JC3248W535C" "-DDISPLAY_BACKEND=1"
  exit /b
)
if /I "%TARGET%"=="WS8048S043C" (
  call :BuildLargeFlashVariants "WS8048S043C" "esp32s3-WS8048S043C" "-DDISPLAY_BACKEND=2"
  exit /b
)
if /I "%TARGET%"=="WS8048S070C" (
  call :BuildLargeFlashVariants "WS8048S070C" "esp32s3-WS8048S070C" "-DDISPLAY_BACKEND=3"
  exit /b
)
if /I "%TARGET%"=="CYD8048S070C" (
  call :BuildLargeFlashVariants "CYD8048S070C" "esp32s3-CYD8048S070C" "-DDISPLAY_BACKEND=8"
  exit /b
)
if /I "%TARGET%"=="WSTOUCHLCD28" (
  call :BuildLargeFlashVariants "WSTOUCHLCD28" "esp32s3-WSTOUCHLCD28" "-DDISPLAY_BACKEND=7"
  exit /b
)
echo ERROR: Unknown target "%TARGET%" for --variants.
set "FAILED=1"
exit /b 1

:BuildNamed
set "TARGET=%~1"
if /I "%TARGET%"=="CYD_ST7789" (
  call :Build "CYD_ST7789" "esp32-2432S028R-ST7789" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=2 -DMMDVM_CYD_BUTTON_NAV=0 -DMMDVM_CYD_DEEP_SLEEP=1" "%ESP32_PARTITION_MODE%"
  exit /b
)
if /I "%TARGET%"=="ST7789" (
  call :Build "CYD_ST7789" "esp32-2432S028R-ST7789" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=2 -DMMDVM_CYD_BUTTON_NAV=0 -DMMDVM_CYD_DEEP_SLEEP=1" "%ESP32_PARTITION_MODE%"
  exit /b
)
if /I "%TARGET%"=="CYD_ILI9341" (
  call :Build "CYD_ILI9341" "esp32-2432S028R-ILI9341" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=0 -DMMDVM_CYD_BUTTON_NAV=1" "%ESP32_PARTITION_MODE%"
  exit /b
)
if /I "%TARGET%"=="CYD_ILI9341_TOUCH_NO_NAV" (
  call :Build "CYD_ILI9341_TOUCH_NO_NAV" "esp32-2432S028R-ILI9341-TOUCH-NO-NAV" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=0 -DMMDVM_CYD_BUTTON_NAV=0 -DMMDVM_CYD_DEEP_SLEEP=1" "%ESP32_PARTITION_MODE%"
  exit /b
)
if /I "%TARGET%"=="CYD_ILI9341_NO_TOUCH" (
  call :Build "CYD_ILI9341_NO_TOUCH" "esp32-2432S028R-ILI9341-NO-TOUCH" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=0 -DMMDVM_CYD_BUTTON_NAV=1 -DMMDVM_CYD_NO_TOUCH=1" "%ESP32_PARTITION_MODE%"
  exit /b
)
if /I "%TARGET%"=="ILI9341_NO_TOUCH" (
  call :Build "CYD_ILI9341_NO_TOUCH" "esp32-2432S028R-ILI9341-NO-TOUCH" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=0 -DMMDVM_CYD_BUTTON_NAV=1 -DMMDVM_CYD_NO_TOUCH=1" "%ESP32_PARTITION_MODE%"
  exit /b
)
if /I "%TARGET%"=="ILI9341" (
  call :Build "CYD_ILI9341" "esp32-2432S028R-ILI9341" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=0 -DMMDVM_CYD_BUTTON_NAV=1" "%ESP32_PARTITION_MODE%"
  exit /b
)
if /I "%TARGET%"=="CYD_ILI9341_V2" (
  call :Build "CYD_ILI9341_V2" "esp32-2432S028R-ILI9341-V2" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=1" "%ESP32_PARTITION_MODE%"
  exit /b
)
if /I "%TARGET%"=="ILI9341_V2" (
  call :Build "CYD_ILI9341_V2" "esp32-2432S028R-ILI9341-V2" "%ESP32_FQBN%" "-DDISPLAY_BACKEND=0 -DCYD_TFT_CONTROLLER=1 -DCYD_ILI9341_V2=1" "%ESP32_PARTITION_MODE%"
  exit /b
)
if /I "%TARGET%"=="JC3248W535C" (
  call :Build "JC3248W535C" "esp32s3-JC3248W535C" "%ESP32S3_FQBN%" "-DDISPLAY_BACKEND=1" "16M"
  exit /b
)
if /I "%TARGET%"=="WS8048S043C" (
  call :Build "WS8048S043C" "esp32s3-WS8048S043C" "%ESP32S3_FQBN%" "-DDISPLAY_BACKEND=2" "16M"
  exit /b
)
if /I "%TARGET%"=="WS8048S070C" (
  call :Build "WS8048S070C" "esp32s3-WS8048S070C" "%ESP32S3_FQBN%" "-DDISPLAY_BACKEND=3" "16M"
  exit /b
)
if /I "%TARGET%"=="CYD8048S070C" (
  call :Build "CYD8048S070C" "esp32s3-CYD8048S070C" "%ESP32S3_FQBN%" "-DDISPLAY_BACKEND=8" "16M"
  exit /b
)
if /I "%TARGET%"=="EC8048S070C" (
  call :Build "EC8048S070C" "esp32s3-EC8048S070C" "%ESP32S3_FQBN%" "-DDISPLAY_BACKEND=4" "16M"
  exit /b
)
if /I "%TARGET%"=="EC8048S070B" (
  call :Build "EC8048S070B" "esp32s3-EC8048S070B" "%ESP32S3_4M_FQBN%" "-DDISPLAY_BACKEND=5" "%ESP32_PARTITION_MODE%"
  exit /b
)
if /I "%TARGET%"=="EC8048S070CT" (
  call :Build "EC8048S070CT" "esp32s3-EC8048S070CT" "%ESP32S3_FQBN%" "-DDISPLAY_BACKEND=6" "16M"
  exit /b
)
if /I "%TARGET%"=="WSTOUCHLCD28" (
  call :Build "WSTOUCHLCD28" "esp32s3-WSTOUCHLCD28" "%ESP32S3_FQBN%" "-DDISPLAY_BACKEND=7" "16M"
  exit /b
)

echo ERROR: Unknown target "%TARGET%".
echo Valid targets: CYD_ST7789, CYD_ILI9341, CYD_ILI9341_TOUCH_NO_NAV, CYD_ILI9341_V2, CYD_ILI9341_NO_TOUCH, JC3248W535C, WS8048S043C, WS8048S070C, CYD8048S070C, EC8048S070C, EC8048S070B, EC8048S070CT, WSTOUCHLCD28
set "FAILED=1"
exit /b 1

:Build
set "TARGET_NAME=%~1"
set "OUTPUT_PREFIX=%~2"
set "TARGET_FQBN=%~3"
rem GPIO19 and GPIO20 are used for GT911 on Sunton boards.
if /I "%TARGET_NAME:~0,12%"=="CYD8048S070C" set "TARGET_FQBN=%TARGET_FQBN:cdc,UploadMode=default,UploadMode%"
set "TARGET_FLAGS=%~4"
set "PARTITION_MODE=%~5"
if not defined PARTITION_MODE set "PARTITION_MODE=4M"
set "BUILD_COMMON_FLAGS=%COMMON_FLAGS%"
if /I "%PARTITION_MODE%"=="factory" set "BUILD_COMMON_FLAGS=%FULL_COMMON_FLAGS%"
if /I "%PARTITION_MODE%"=="huge" set "BUILD_COMMON_FLAGS=%FULL_COMMON_FLAGS%"
if /I "%PARTITION_MODE%"=="16M" set "BUILD_COMMON_FLAGS=%FULL_COMMON_FLAGS% -DMMDVM_USE_LITTLEFS=1"
if /I "%PARTITION_MODE%"=="ota8mb" set "BUILD_COMMON_FLAGS=%FULL_COMMON_FLAGS%"
if /I "%PARTITION_MODE%"=="factory8mb" set "BUILD_COMMON_FLAGS=%FULL_COMMON_FLAGS%"
if /I "%PARTITION_MODE%"=="ota16mb" set "BUILD_COMMON_FLAGS=%FULL_COMMON_FLAGS%"
if /I "%PARTITION_MODE%"=="factory16mb" set "BUILD_COMMON_FLAGS=%FULL_COMMON_FLAGS%"
set "TARGET_BUILD=%BUILD_ROOT%\%TARGET_NAME%"
set "TARGET_OUT=%TEMP_OUT_ROOT%\%TARGET_NAME%"

echo.
echo ================================================================
echo Building firmware %TARGET_NAME%
echo Output prefix: %OUTPUT_PREFIX%
echo FQBN:          %TARGET_FQBN%
echo Flags:         %BUILD_COMMON_FLAGS% %TARGET_FLAGS%
echo Partition CSV: %PARTITION_MODE%
if defined LIBRARY_ARGS echo Extra libs:     %ARDUINO_EXTRA_LIBS%
echo ================================================================

del /q "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.bin" "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.boot.bin" "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.bootloader.bin" "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.partitions.bin" "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.filesystem.bin" >nul 2>&1
if exist "%TARGET_OUT%" rmdir /s /q "%TARGET_OUT%"
if exist "%TARGET_BUILD%" rmdir /s /q "%TARGET_BUILD%"
mkdir "%TARGET_OUT%" >nul 2>&1
mkdir "%TARGET_BUILD%" >nul 2>&1

call :SetPartitions "%PARTITION_MODE%"
if errorlevel 1 (
  echo FAILED: could not prepare partitions.csv for %TARGET_NAME%.
  set "FAILED=1"
  exit /b 1
)

if defined LIBRARY_ARGS (
  "%ARDUINO_CLI%" compile --export-binaries --fqbn "%TARGET_FQBN%" --build-path "%TARGET_BUILD%" --output-dir "%TARGET_OUT%" %LIBRARY_ARGS% --build-property "compiler.cpp.extra_flags=%BUILD_COMMON_FLAGS% %TARGET_FLAGS%" --build-property "compiler.c.extra_flags=%BUILD_COMMON_FLAGS% %TARGET_FLAGS%" "%SKETCH_DIR%"
) else (
  "%ARDUINO_CLI%" compile --export-binaries --fqbn "%TARGET_FQBN%" --build-path "%TARGET_BUILD%" --output-dir "%TARGET_OUT%" --build-property "compiler.cpp.extra_flags=%BUILD_COMMON_FLAGS% %TARGET_FLAGS%" --build-property "compiler.c.extra_flags=%BUILD_COMMON_FLAGS% %TARGET_FLAGS%" "%SKETCH_DIR%"
)

if errorlevel 1 (
  echo FAILED: %TARGET_NAME%
  set "FAILED=1"
  exit /b 1
)

call :CopyArtifacts "%TARGET_OUT%" "%TARGET_BUILD%" "%OUTPUT_PREFIX%"
if errorlevel 1 (
  echo FAILED: Could not collect firmware files for %TARGET_NAME%.
  set "FAILED=1"
  exit /b 1
)

call :CheckAppSize "%OUTPUT_PREFIX%" "%PARTITION_MODE%"
if errorlevel 1 (
  echo FAILED: %TARGET_NAME% firmware is too large for the selected app partition.
  set "FAILED=1"
  exit /b 1
)

if "%KEEP_BUILD%"=="0" (
  if exist "%TARGET_OUT%" rmdir /s /q "%TARGET_OUT%"
  if exist "%TARGET_BUILD%" rmdir /s /q "%TARGET_BUILD%"
)

if /I "%PARTITION_MODE%"=="16M" (
  echo LittleFS: %LFS_IMAGE% at 0x790000
  copy /y /b "%LFS_IMAGE%" "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.filesystem.bin" >nul || (
    echo FAILED: Could not copy LittleFS image.
    set "FAILED=1"
    exit /b 1
  )
)
echo OK: %TARGET_NAME%
exit /b 0

:CheckAppSize
set "CHECK_PREFIX=%~1"
set "CHECK_PARTITION_MODE=%~2"
set "CHECK_BIN=%FIRMWARE_DIR%\%CHECK_PREFIX%.bin"
set "MAX_APP_BYTES=2031616"
if /I "%CHECK_PARTITION_MODE%"=="4M" set "MAX_APP_BYTES=2031616"
if /I "%CHECK_PARTITION_MODE%"=="ota" set "MAX_APP_BYTES=2031616"
if /I "%CHECK_PARTITION_MODE%"=="huge" set "MAX_APP_BYTES=4063232"
if /I "%CHECK_PARTITION_MODE%"=="factory" set "MAX_APP_BYTES=4063232"
if /I "%CHECK_PARTITION_MODE%"=="16M" set "MAX_APP_BYTES=7864320"
if /I "%CHECK_PARTITION_MODE%"=="ota8mb" set "MAX_APP_BYTES=4063232"
if /I "%CHECK_PARTITION_MODE%"=="factory8mb" set "MAX_APP_BYTES=8126464"
if /I "%CHECK_PARTITION_MODE%"=="ota16mb" set "MAX_APP_BYTES=7864320"
if /I "%CHECK_PARTITION_MODE%"=="factory16mb" set "MAX_APP_BYTES=15728640"
if not exist "%CHECK_BIN%" (
  echo ERROR: Cannot check app size because firmware bin is missing: %CHECK_BIN%
  exit /b 1
)
for %%F in ("%CHECK_BIN%") do set "APP_BYTES=%%~zF"
echo App size:       !APP_BYTES! bytes / max !MAX_APP_BYTES! bytes
if !APP_BYTES! GTR !MAX_APP_BYTES! (
  echo ERROR: !CHECK_PREFIX!.bin is too large for OTA partition !CHECK_PARTITION_MODE!.
  exit /b 1
)
exit /b 0

:DeleteTargetArtifacts
set "PREFIX=%~1"
del /q "%FIRMWARE_DIR%\%PREFIX%*.bin" >nul 2>&1
exit /b 0

:CopyArtifactSet
set "COPY_SOURCE=%~1"
set "COPY_DEST=%~2"
for %%E in (.bin .boot.bin .bootloader.bin .partitions.bin .filesystem.bin) do (
  if exist "%FIRMWARE_DIR%\%COPY_SOURCE%%%E" (
    copy /y "%FIRMWARE_DIR%\%COPY_SOURCE%%%E" "%FIRMWARE_DIR%\%COPY_DEST%%%E" >nul || set "FAILED=1"
  ) else (
    if exist "%FIRMWARE_DIR%\%COPY_DEST%%%E" del /q "%FIRMWARE_DIR%\%COPY_DEST%%%E"
  )
)
exit /b 0

:DeleteAllKnownArtifacts
for %%P in (
  esp32-2432S028R-ILI9341
  esp32-2432S028R-ILI9341-TOUCH-NO-NAV
  esp32-2432S028R-ILI9341-NO-TOUCH
  esp32-2432S028R-ST7789
  esp32-2432S028R-ILI9341-V2
  esp32s3-EC8048S070B
  esp32s3-EC8048S070C
  esp32s3-EC8048S070CT
  esp32s3-JC3248W535C
  esp32s3-WS8048S043C
  esp32s3-WS8048S070C
  esp32s3-CYD8048S070C
  esp32s3-WSTOUCHLCD28
) do call :DeleteTargetArtifacts "%%P"
exit /b 0

:CopyArtifacts
set "ART_DIR=%~1"
set "BLD_DIR=%~2"
set "PREFIX=%~3"

call :FindAndCopy "%ART_DIR%" "%BLD_DIR%" "%PREFIX%.bin" "%SKETCH_NAME%.ino.bin" "%SKETCH_NAME%.bin" "*.ino.bin"
if errorlevel 1 exit /b 1

call :FindAndCopy "%ART_DIR%" "%BLD_DIR%" "%PREFIX%.bootloader.bin" "%SKETCH_NAME%.ino.bootloader.bin" "%SKETCH_NAME%.bootloader.bin" "bootloader.bin" "*bootloader*.bin"
if errorlevel 1 exit /b 1

call :FindAndCopy "%ART_DIR%" "%BLD_DIR%" "%PREFIX%.partitions.bin" "%SKETCH_NAME%.ino.partitions.bin" "%SKETCH_NAME%.partitions.bin" "partitions.bin" "*partitions*.bin"
if errorlevel 1 exit /b 1

call :FindAndCopy "%ART_DIR%" "%BLD_DIR%" "%PREFIX%.boot.bin" "%SKETCH_NAME%.ino.boot_app0.bin" "%SKETCH_NAME%.boot_app0.bin" "boot_app0.bin" "%SKETCH_NAME%.ino.boot.bin" "%SKETCH_NAME%.boot.bin"
if errorlevel 1 (
  call :FindCoreBootApp0 "%PREFIX%.boot.bin"
  if errorlevel 1 exit /b 1
)

exit /b 0

:FindAndCopy
set "FIND_ART=%~1"
set "FIND_BLD=%~2"
set "FIND_DEST=%~3"
shift
shift
shift
:FindAndCopyLoop
if "%~1"=="" (
  echo ERROR: Missing artifact for %FIND_DEST%.
  echo Searched recursively in:
  echo   %FIND_ART%
  echo   %FIND_BLD%
  if exist "%SKETCH_DIR%" echo   %SKETCH_DIR%
  call :DumpBinFiles "%FIND_ART%" "%FIND_BLD%"
  exit /b 1
)
call :FindPatternInRoot "%FIND_ART%" "%~1" "%FIND_DEST%"
if not errorlevel 1 exit /b 0
call :FindPatternInRoot "%FIND_BLD%" "%~1" "%FIND_DEST%"
if not errorlevel 1 exit /b 0
call :FindPatternInRoot "%SKETCH_DIR%" "%~1" "%FIND_DEST%"
if not errorlevel 1 exit /b 0
shift
goto :FindAndCopyLoop

:FindPatternInRoot
set "SEARCH_ROOT=%~1"
set "SEARCH_PATTERN=%~2"
set "SEARCH_DEST=%~3"
if not exist "%SEARCH_ROOT%" exit /b 1
for /R "%SEARCH_ROOT%" %%F in (%SEARCH_PATTERN%) do (
  if exist "%%~fF" (
    copy /y "%%~fF" "%FIRMWARE_DIR%\%SEARCH_DEST%" >nul
    echo Copied: %SEARCH_DEST%  ^<- %%~fF
    exit /b 0
  )
)
exit /b 1

:FindCoreBootApp0
set "BOOT_DEST=%~1"
echo boot_app0 was not exported by Arduino CLI. Searching installed ESP32 core...
call :FindPatternInRoot "%ARDUINO_DIRECTORIES_DATA%\packages\esp32" "boot_app0.bin" "%BOOT_DEST%"
if not errorlevel 1 exit /b 0
if exist "%ARDUINO_PORTABLE_DATA%\Arduino15\packages\esp32" (
  call :FindPatternInRoot "%ARDUINO_PORTABLE_DATA%\Arduino15\packages\esp32" "boot_app0.bin" "%BOOT_DEST%"
  if not errorlevel 1 exit /b 0
)
if exist "%LocalAppData%\Arduino15\packages\esp32" (
  call :FindPatternInRoot "%LocalAppData%\Arduino15\packages\esp32" "boot_app0.bin" "%BOOT_DEST%"
  if not errorlevel 1 exit /b 0
)
echo ERROR: Could not find boot_app0.bin in the installed ESP32 core.
echo Expected location is usually similar to:
echo   C:\ArduinoIDE\Data\Arduino15\packages\esp32\hardware\esp32\VERSION\tools\partitions\boot_app0.bin
echo.
echo Run this once, then build again:
echo   build_firmware.bat --install
exit /b 1

:DumpBinFiles
set "DUMP_A=%~1"
set "DUMP_B=%~2"
echo.
echo Found .bin files in build folders:
set "DUMP_COUNT=0"
for %%R in ("%DUMP_A%" "%DUMP_B%") do (
  if exist "%%~R" (
    for /R "%%~R" %%F in (*.bin) do (
      if !DUMP_COUNT! LSS 80 (
        echo   %%~fF
        set /a DUMP_COUNT+=1
      )
    )
  )
)
if "%DUMP_COUNT%"=="0" echo   none
exit /b 0

:CleanFirmwareFolders
if not exist "%FIRMWARE_DIR%" exit /b 0
for %%D in (
  build tmp .build_stage _build_work arduino-builds arduino-output
  CYD_ST7789 CYD_ILI9341 CYD_ILI9341_TOUCH_NO_NAV CYD_ILI9341_NO_TOUCH CYD_ILI9341_V2
  JC3248W535C WS8048S043C WS8048S070C CYD8048S070C
  EC8048S070C EC8048S070B EC8048S070CT WSTOUCHLCD28
  esp32-2432S028R-ST7789 esp32-2432S028R-ILI9341 esp32-2432S028R-ILI9341-TOUCH-NO-NAV esp32-2432S028R-ILI9341-NO-TOUCH esp32-2432S028R-ILI9341-V2
  esp32s3-JC3248W535C esp32s3-WS8048S043C esp32s3-WS8048S070C esp32s3-CYD8048S070C
  esp32s3-EC8048S070C esp32s3-EC8048S070B esp32s3-EC8048S070CT esp32s3-WSTOUCHLCD28
) do (
  if exist "%FIRMWARE_DIR%\%%D" rmdir /s /q "%FIRMWARE_DIR%\%%D"
)
exit /b 0


:SetPartitions
set "PARTITION_MODE=%~1"
if /I "%PARTITION_MODE%"=="16M" (
  echo Using %LFS_CSV%
  if not exist "%LFS_IMAGE%" (
    echo ERROR: Missing %LFS_IMAGE%
    exit /b 1
  )
  for %%F in ("%LFS_IMAGE%") do if not "%%~zF"=="8781824" (
    echo ERROR: Expected 8781824 bytes in %LFS_IMAGE%
    exit /b 1
  )
  copy /y "%LFS_CSV%" "%SKETCH_DIR%\partitions.csv" >nul || exit /b 1
  exit /b 0
)
if /I "%PARTITION_MODE%"=="ota16mb" (
  call :WritePartitions16MB "%SKETCH_DIR%\partitions.csv"
  exit /b !ERRORLEVEL!
)
if /I "%PARTITION_MODE%"=="factory16mb" (
  call :WritePartitions16MBFactory "%SKETCH_DIR%\partitions.csv"
  exit /b !ERRORLEVEL!
)
if /I "%PARTITION_MODE%"=="ota8mb" (
  call :WritePartitions8MBOTA "%SKETCH_DIR%\partitions.csv"
  exit /b !ERRORLEVEL!
)
if /I "%PARTITION_MODE%"=="factory8mb" (
  call :WritePartitions8MBFactory "%SKETCH_DIR%\partitions.csv"
  exit /b !ERRORLEVEL!
)
if /I "%PARTITION_MODE%"=="ota" (
  if exist "%PARTITIONS_OTA_CSV%" (
    copy /y "%PARTITIONS_OTA_CSV%" "%SKETCH_DIR%\partitions.csv" >nul
    exit /b 0
  )
  call :WritePartitions4MOTA "%SKETCH_DIR%\partitions.csv"
  exit /b !ERRORLEVEL!
)
if /I "%PARTITION_MODE%"=="4M" (
  if exist "%PARTITIONS_OTA_CSV%" (
    copy /y "%PARTITIONS_OTA_CSV%" "%SKETCH_DIR%\partitions.csv" >nul
    exit /b 0
  )
  call :WritePartitions4MOTA "%SKETCH_DIR%\partitions.csv"
  exit /b !ERRORLEVEL!
)
if /I "%PARTITION_MODE%"=="factory" (
  if exist "%PARTITIONS_CSV%" (
    copy /y "%PARTITIONS_CSV%" "%SKETCH_DIR%\partitions.csv" >nul
    exit /b 0
  )
  call :WritePartitions4MHugeApp "%SKETCH_DIR%\partitions.csv"
  exit /b !ERRORLEVEL!
)
if /I "%PARTITION_MODE%"=="huge" (
  if exist "%PARTITIONS_CSV%" (
    copy /y "%PARTITIONS_CSV%" "%SKETCH_DIR%\partitions.csv" >nul
    exit /b 0
  )
  call :WritePartitions4MHugeApp "%SKETCH_DIR%\partitions.csv"
  exit /b !ERRORLEVEL!
)
echo ERROR: Unsupported partition mode "%PARTITION_MODE%".
echo Valid modes: ota, factory, ota8mb, factory8mb, ota16mb, factory16mb, 16M
exit /b 1

:WritePartitions4MOTA
set "PART_FILE=%~1"
> "%PART_FILE%" echo # Name,    Type, SubType, Offset,   Size,      Flags
>>"%PART_FILE%" echo nvs,       data, nvs,     0x9000,   0x5000,
>>"%PART_FILE%" echo otadata,   data, ota,     0xe000,   0x2000,
>>"%PART_FILE%" echo app0,      app,  ota_0,   0x10000,  0x1F0000,
>>"%PART_FILE%" echo app1,      app,  ota_1,   0x200000, 0x1F0000,
>>"%PART_FILE%" echo spiffs,    data, spiffs,  0x3F0000, 0x10000,
exit /b 0

:WritePartitions4MHugeApp
set "PART_FILE=%~1"
> "%PART_FILE%" echo # Name,    Type, SubType, Offset,   Size,      Flags
>>"%PART_FILE%" echo nvs,       data, nvs,     0x9000,   0x5000,
>>"%PART_FILE%" echo otadata,   data, ota,     0xe000,   0x2000,
>>"%PART_FILE%" echo factory,   app,  factory, 0x10000,  0x3E0000,
>>"%PART_FILE%" echo spiffs,    data, spiffs,  0x3F0000, 0x10000,
exit /b 0

:WritePartitions8MBOTA
set "PART_FILE=%~1"
> "%PART_FILE%" echo # Name,    Type, SubType, Offset,   Size,      Flags
>>"%PART_FILE%" echo nvs,       data, nvs,     0x9000,   0x5000,
>>"%PART_FILE%" echo otadata,   data, ota,     0xe000,   0x2000,
>>"%PART_FILE%" echo app0,      app,  ota_0,   0x10000,  0x3E0000,
>>"%PART_FILE%" echo app1,      app,  ota_1,   0x3F0000, 0x3E0000,
>>"%PART_FILE%" echo spiffs,    data, spiffs,  0x7D0000, 0x30000,
exit /b 0

:WritePartitions8MBFactory
set "PART_FILE=%~1"
> "%PART_FILE%" echo # Name,    Type, SubType, Offset,   Size,      Flags
>>"%PART_FILE%" echo nvs,       data, nvs,     0x9000,   0x5000,
>>"%PART_FILE%" echo otadata,   data, ota,     0xe000,   0x2000,
>>"%PART_FILE%" echo factory,   app,  factory, 0x10000,  0x7C0000,
>>"%PART_FILE%" echo spiffs,    data, spiffs,  0x7D0000, 0x30000,
exit /b 0

:WritePartitions16MB
set "PART_FILE=%~1"
> "%PART_FILE%" echo # Name,    Type, SubType, Offset,   Size,      Flags
>>"%PART_FILE%" echo nvs,       data, nvs,     0x9000,   0x5000,
>>"%PART_FILE%" echo otadata,   data, ota,     0xe000,   0x2000,
>>"%PART_FILE%" echo app0,      app,  ota_0,   0x10000,  0x780000,
>>"%PART_FILE%" echo app1,      app,  ota_1,   0x790000, 0x780000,
>>"%PART_FILE%" echo spiffs,    data, spiffs,  0xF10000, 0xF0000,
exit /b 0

:WritePartitions16MBFactory
set "PART_FILE=%~1"
> "%PART_FILE%" echo # Name,    Type, SubType, Offset,   Size,      Flags
>>"%PART_FILE%" echo nvs,       data, nvs,     0x9000,   0x5000,
>>"%PART_FILE%" echo otadata,   data, ota,     0xe000,   0x2000,
>>"%PART_FILE%" echo factory,   app,  factory, 0x10000,  0xF00000,
>>"%PART_FILE%" echo spiffs,    data, spiffs,  0xF10000, 0xF0000,
exit /b 0

:BuildDesktop
echo.
echo ================================================================
echo Building Windows desktop version
echo ================================================================

if not exist "%SCRIPT_DIR%Makefile" (
  echo WARNING: Makefile was not found in:
  echo   %SCRIPT_DIR%
  echo Skipping desktop build.
  exit /b 0
)

if exist "%MINGW_BIN%\mingw32-make.exe" set "PATH=%MINGW_BIN%;%PATH%"
where mingw32-make.exe >nul 2>&1
if errorlevel 1 (
  echo ERROR: mingw32-make.exe was not found.
  echo I checked:
  echo   %MINGW_BIN%
  echo.
  echo Set MINGW_BIN before running if your MinGW is somewhere else, for example:
  echo   set "MINGW_BIN=C:\w64devkit\bin"
  echo   build_firmware.bat --desktop-only
  exit /b 1
)

pushd "%SCRIPT_DIR%" || exit /b 1
mingw32-make -f Makefile
set "DESKTOP_RC=%ERRORLEVEL%"
popd

if not "%DESKTOP_RC%"=="0" (
  echo FAILED: desktop build
  exit /b %DESKTOP_RC%
)

echo OK: build done
exit /b 0

:CleanupWork
if exist "%WORK_ROOT%" rmdir /s /q "%WORK_ROOT%"
exit /b 0
