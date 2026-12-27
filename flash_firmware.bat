@echo off
setlocal EnableExtensions EnableDelayedExpansion

set "SCRIPT_DIR=%~dp0"
set "FIRMWARE_DIR=%SCRIPT_DIR%firmware"
if not defined FLASH_BAUD set "FLASH_BAUD=460800"

set "FLASH_TARGET="
set "FLASH_PORT="
set "FLASH_VARIANT="
set "FLASH_SKIP_ERASE=0"
set "MENU_MODE=0"
set "EXIT_NOW=0"
set "EXIT_CODE=0"

if "%~1"=="" set "MENU_MODE=1"

call :ParseArgs %*
if errorlevel 1 exit /b 1
if "%EXIT_NOW%"=="1" exit /b %EXIT_CODE%
if "%MENU_MODE%"=="1" goto :MainMenu

call :FlashFirmware
exit /b %ERRORLEVEL%

:MainMenu
cls
echo ================================================================
echo MMDVM-Display flash tool
echo ================================================================
echo.
echo Project folder:
echo   %SCRIPT_DIR%
echo Firmware folder:
echo   %FIRMWARE_DIR%
echo.
echo  1^) Flash firmware to a display
echo  2^) List serial COM ports
echo  3^) Check paths and firmware folder
echo  0^) Exit
echo.
set "MENU_CHOICE="
set /p "MENU_CHOICE=Choose: "

if "%MENU_CHOICE%"=="1" (
  set "FLASH_TARGET="
  set "FLASH_PORT="
  call :FlashFirmware
  pause
  goto :MainMenu
)

if "%MENU_CHOICE%"=="2" (
  call :ListComPorts
  pause
  goto :MainMenu
)

if "%MENU_CHOICE%"=="3" (
  call :ShowConfig
  pause
  goto :MainMenu
)

if "%MENU_CHOICE%"=="0" exit /b 0

echo.
echo Unknown choice.
pause
goto :MainMenu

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
if /I "%~1"=="--menu" (
  set "MENU_MODE=1"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--flash" (
  shift
  goto :ParseArgs
)
if /I "%~1"=="--no-erase" (
  set "FLASH_SKIP_ERASE=1"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--list-ports" (
  call :ListComPorts
  set "EXIT_NOW=1"
  set "EXIT_CODE=0"
  exit /b 0
)
if /I "%~1"=="--check" (
  call :ShowConfig
  set "EXIT_NOW=1"
  set "EXIT_CODE=%ERRORLEVEL%"
  exit /b 0
)
if /I "%~1"=="--port" (
  shift
  if "%~2"=="" (
    echo ERROR: --port needs a value, for example COM5.
    exit /b 1
  )
  set "FLASH_PORT=%~2"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--target" (
  shift
  if "%~2"=="" (
    echo ERROR: --target needs a value, for example WS8048S070C.
    exit /b 1
  )
  set "FLASH_TARGET=%~2"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--baud" (
  shift
  if "%~2"=="" (
    echo ERROR: --baud needs a value, for example 460800.
    exit /b 1
  )
  set "FLASH_BAUD=%~2"
  shift
  goto :ParseArgs
)
if /I "%~1"=="--variant" (
  shift
  if "%~2"=="" (
    echo ERROR: --variant needs native, factory, ota, factory8mb, ota8mb, factory16mb, ota16mb or littlefs.
    exit /b 1
  )
  set "FLASH_VARIANT=%~2"
  shift
  goto :ParseArgs
)

if not defined FLASH_TARGET (
  set "FLASH_TARGET=%~1"
) else if not defined FLASH_PORT (
  set "FLASH_PORT=%~1"
) else (
  echo ERROR: Unknown extra argument: %~1
  echo.
  call :ShowHelp
  exit /b 1
)

shift
goto :ParseArgs

:ShowHelp
echo.
echo Usage:
echo   flash_firmware.bat
echo   flash_firmware.bat --flash
echo   flash_firmware.bat --target WS8048S070C --port COM5
echo   flash_firmware.bat --target EC8048S070B --variant factory --port COM5
echo   flash_firmware.bat WS8048S070C COM5
echo.
echo Options:
echo   --menu                 Open the interactive menu.
echo   --flash                Flash existing firmware from firmware\.
echo   --target NAME          Display target to flash.
echo   --port COM5            Serial port to use.
echo   --baud 460800          Flash baud rate.
echo   --variant NAME         native, factory, ota, factory8mb, ota8mb, factory16mb, ota16mb or littlefs.
echo   --no-erase             Skip erase-flash before write-flash.
echo   --list-ports           List detected serial COM ports.
echo   --check                Check paths and firmware folder.
echo.
echo Display targets:
echo   CYD_ILI9341, CYD_ILI9341_TOUCH_NO_NAV, CYD_ST7789, CYD_ILI9341_V2, CYD_ILI9341_NO_TOUCH
echo   JC3248W535C, WS8048S043C, WS8048S070C, CYD8048S070C
echo   EC8048S070C, EC8048S070B, EC8048S070CT, WSTOUCHLCD28
echo.
exit /b 0

:ShowTargets
echo.
echo Displays:
echo   1^) esp32-2432S028R-ILI9341       ^(CYD_ILI9341^)
echo   2^) esp32-2432S028R-ILI9341-NO-TOUCH ^(CYD_ILI9341_NO_TOUCH^)
echo   3^) esp32-2432S028R-ST7789        ^(CYD_ST7789^)
echo   4^) esp32s3-EC8048S070B
echo   5^) esp32s3-EC8048S070C
echo   6^) esp32s3-EC8048S070CT
echo   7^) esp32s3-JC3248W535C
echo   8^) esp32s3-WS8048S043C
echo   9^) esp32s3-WS8048S070C
echo  10^) esp32s3-WSTOUCHLCD28
echo  11^) esp32-2432S028R-ILI9341-V2    ^(optional^)
echo  12^) esp32s3-CYD8048S070C
echo   13^) esp32-2432S028R-ILI9341-TOUCH-NO-NAV ^(CYD_ILI9341_TOUCH_NO_NAV^)
echo.
exit /b 0

:SelectFlashTarget
call :ShowTargets
set "TARGET_CHOICE="
set /p "TARGET_CHOICE=Choose display number or type target name: "

if "%TARGET_CHOICE%"=="1" set "FLASH_TARGET=CYD_ILI9341"
if "%TARGET_CHOICE%"=="2" set "FLASH_TARGET=CYD_ILI9341_NO_TOUCH"
if "%TARGET_CHOICE%"=="3" set "FLASH_TARGET=CYD_ST7789"
if "%TARGET_CHOICE%"=="4" set "FLASH_TARGET=EC8048S070B"
if "%TARGET_CHOICE%"=="5" set "FLASH_TARGET=EC8048S070C"
if "%TARGET_CHOICE%"=="6" set "FLASH_TARGET=EC8048S070CT"
if "%TARGET_CHOICE%"=="7" set "FLASH_TARGET=JC3248W535C"
if "%TARGET_CHOICE%"=="8" set "FLASH_TARGET=WS8048S043C"
if "%TARGET_CHOICE%"=="9" set "FLASH_TARGET=WS8048S070C"
if "%TARGET_CHOICE%"=="10" set "FLASH_TARGET=WSTOUCHLCD28"
if "%TARGET_CHOICE%"=="12" set "FLASH_TARGET=CYD8048S070C"
if "%TARGET_CHOICE%"=="13" set "FLASH_TARGET=CYD_ILI9341_TOUCH_NO_NAV"
if "%TARGET_CHOICE%"=="11" set "FLASH_TARGET=CYD_ILI9341_V2"
if not defined FLASH_TARGET set "FLASH_TARGET=%TARGET_CHOICE%"

call :SetTargetVars "%FLASH_TARGET%"
if errorlevel 1 (
  echo ERROR: Unknown display target "%FLASH_TARGET%".
  call :ShowTargets
  exit /b 1
)

set "FLASH_TARGET=%TARGET_NAME%"
exit /b 0

:SetTargetVars
set "REQ=%~1"
set "TARGET_NAME="
set "OUTPUT_PREFIX="
set "FLASH_CHIP="
set "FLASH_BOOTLOADER_ADDR="
set "FLASH_PARTITIONS_ADDR="
set "FLASH_BOOT_ADDR=0xe000"
set "FLASH_APP_ADDR=0x10000"

if /I "%REQ%"=="ST7789" set "REQ=CYD_ST7789"
if /I "%REQ%"=="ILI9341" set "REQ=CYD_ILI9341"
if /I "%REQ%"=="ILI9341_V2" set "REQ=CYD_ILI9341_V2"
if /I "%REQ%"=="ILI9341_NO_TOUCH" set "REQ=CYD_ILI9341_NO_TOUCH"
if /I "%REQ%"=="ILI9341_TOUCH_NO_NAV" set "REQ=CYD_ILI9341_TOUCH_NO_NAV"
if /I "%REQ%"=="2432S028R-ST7789" set "REQ=CYD_ST7789"
if /I "%REQ%"=="2432S028R-ILI9341" set "REQ=CYD_ILI9341"
if /I "%REQ%"=="esp32-2432S028R-ST7789" set "REQ=CYD_ST7789"
if /I "%REQ%"=="esp32-2432S028R-ILI9341" set "REQ=CYD_ILI9341"
if /I "%REQ%"=="esp32-2432S028R-ILI9341-TOUCH-NO-NAV" set "REQ=CYD_ILI9341_TOUCH_NO_NAV"
if /I "%REQ%"=="esp32-2432S028R-ILI9341-NO-TOUCH" set "REQ=CYD_ILI9341_NO_TOUCH"
if /I "%REQ%"=="esp32-2432S028R-ILI9341-V2" set "REQ=CYD_ILI9341_V2"
if /I "%REQ%"=="esp32s3-JC3248W535C" set "REQ=JC3248W535C"
if /I "%REQ%"=="esp32s3-WS8048S043C" set "REQ=WS8048S043C"
if /I "%REQ%"=="esp32s3-WS8048S070C" set "REQ=WS8048S070C"
if /I "%REQ%"=="esp32s3-CYD8048S070C" set "REQ=CYD8048S070C"
if /I "%REQ%"=="esp32s3-EC8048S070C" set "REQ=EC8048S070C"
if /I "%REQ%"=="esp32s3-EC8048S070B" set "REQ=EC8048S070B"
if /I "%REQ%"=="esp32s3-EC8048S070CT" set "REQ=EC8048S070CT"
if /I "%REQ%"=="esp32s3-WSTOUCHLCD28" set "REQ=WSTOUCHLCD28"

if /I "%REQ%"=="CYD_ST7789" (
  set "TARGET_NAME=CYD_ST7789"
  set "OUTPUT_PREFIX=esp32-2432S028R-ST7789"
  set "FLASH_CHIP=esp32"
  set "FLASH_BOOTLOADER_ADDR=0x1000"
  set "FLASH_PARTITIONS_ADDR=0x8000"
  exit /b 0
)

if /I "%REQ%"=="CYD_ILI9341" (
  set "TARGET_NAME=CYD_ILI9341"
  set "OUTPUT_PREFIX=esp32-2432S028R-ILI9341"
  set "FLASH_CHIP=esp32"
  set "FLASH_BOOTLOADER_ADDR=0x1000"
  set "FLASH_PARTITIONS_ADDR=0x8000"
  exit /b 0
)

if /I "%REQ%"=="CYD_ILI9341_TOUCH_NO_NAV" (
  set "TARGET_NAME=CYD_ILI9341_TOUCH_NO_NAV"
  set "OUTPUT_PREFIX=esp32-2432S028R-ILI9341-TOUCH-NO-NAV"
  set "FLASH_CHIP=esp32"
  set "FLASH_BOOTLOADER_ADDR=0x1000"
  set "FLASH_PARTITIONS_ADDR=0x8000"
  exit /b 0
)

if /I "%REQ%"=="CYD_ILI9341_NO_TOUCH" (
  set "TARGET_NAME=CYD_ILI9341_NO_TOUCH"
  set "OUTPUT_PREFIX=esp32-2432S028R-ILI9341-NO-TOUCH"
  set "FLASH_CHIP=esp32"
  set "FLASH_BOOTLOADER_ADDR=0x1000"
  set "FLASH_PARTITIONS_ADDR=0x8000"
  exit /b 0
)

if /I "%REQ%"=="CYD_ILI9341_V2" (
  set "TARGET_NAME=CYD_ILI9341_V2"
  set "OUTPUT_PREFIX=esp32-2432S028R-ILI9341-V2"
  set "FLASH_CHIP=esp32"
  set "FLASH_BOOTLOADER_ADDR=0x1000"
  set "FLASH_PARTITIONS_ADDR=0x8000"
  exit /b 0
)

if /I "%REQ%"=="JC3248W535C" (
  set "TARGET_NAME=JC3248W535C"
  set "OUTPUT_PREFIX=esp32s3-JC3248W535C"
  set "FLASH_CHIP=esp32s3"
  set "FLASH_BOOTLOADER_ADDR=0x0000"
  set "FLASH_PARTITIONS_ADDR=0x8000"
  exit /b 0
)

if /I "%REQ%"=="WS8048S043C" (
  set "TARGET_NAME=WS8048S043C"
  set "OUTPUT_PREFIX=esp32s3-WS8048S043C"
  set "FLASH_CHIP=esp32s3"
  set "FLASH_BOOTLOADER_ADDR=0x0000"
  set "FLASH_PARTITIONS_ADDR=0x8000"
  exit /b 0
)

if /I "%REQ%"=="WS8048S070C" (
  set "TARGET_NAME=WS8048S070C"
  set "OUTPUT_PREFIX=esp32s3-WS8048S070C"
  set "FLASH_CHIP=esp32s3"
  set "FLASH_BOOTLOADER_ADDR=0x0000"
  set "FLASH_PARTITIONS_ADDR=0x8000"
  exit /b 0
)
if /I "%REQ%"=="CYD8048S070C" (
  set "TARGET_NAME=CYD8048S070C"
  set "OUTPUT_PREFIX=esp32s3-CYD8048S070C"
  set "FLASH_CHIP=esp32s3"
  set "FLASH_BOOTLOADER_ADDR=0x0000"
  set "FLASH_PARTITIONS_ADDR=0x8000"
  exit /b 0
)

if /I "%REQ%"=="EC8048S070C" (
  set "TARGET_NAME=EC8048S070C"
  set "OUTPUT_PREFIX=esp32s3-EC8048S070C"
  set "FLASH_CHIP=esp32s3"
  set "FLASH_BOOTLOADER_ADDR=0x0000"
  set "FLASH_PARTITIONS_ADDR=0x8000"
  exit /b 0
)

if /I "%REQ%"=="EC8048S070B" (
  set "TARGET_NAME=EC8048S070B"
  set "OUTPUT_PREFIX=esp32s3-EC8048S070B"
  set "FLASH_CHIP=esp32s3"
  set "FLASH_BOOTLOADER_ADDR=0x0000"
  set "FLASH_PARTITIONS_ADDR=0x8000"
  exit /b 0
)

if /I "%REQ%"=="EC8048S070CT" (
  set "TARGET_NAME=EC8048S070CT"
  set "OUTPUT_PREFIX=esp32s3-EC8048S070CT"
  set "FLASH_CHIP=esp32s3"
  set "FLASH_BOOTLOADER_ADDR=0x0000"
  set "FLASH_PARTITIONS_ADDR=0x8000"
  exit /b 0
)

if /I "%REQ%"=="WSTOUCHLCD28" (
  set "TARGET_NAME=WSTOUCHLCD28"
  set "OUTPUT_PREFIX=esp32s3-WSTOUCHLCD28"
  set "FLASH_CHIP=esp32s3"
  set "FLASH_BOOTLOADER_ADDR=0x0000"
  set "FLASH_PARTITIONS_ADDR=0x8000"
  exit /b 0
)

exit /b 1

:ApplyFlashVariant
set "LFS_ARGS="
set "REQ_VARIANT=%FLASH_VARIANT%"
if /I "%REQ_VARIANT%"=="default" set "REQ_VARIANT=native"
if not defined REQ_VARIANT set "REQ_VARIANT=native"
set "NATIVE_LFS=0"
for %%T in (JC3248W535C WS8048S043C WS8048S070C CYD8048S070C EC8048S070C EC8048S070CT WSTOUCHLCD28) do if /I "%TARGET_NAME%"=="%%T" set "NATIVE_LFS=1"
if /I "%REQ_VARIANT%"=="littlefs" (
  if "%NATIVE_LFS%"=="0" (
    echo ERROR: LittleFS needs a 16 MB target.
    exit /b 1
  )
  goto :ApplyFlashVariantValid
)
if /I "%REQ_VARIANT%"=="native" exit /b 0
if /I "%REQ_VARIANT%"=="factory" goto :ApplyFlashVariantValid
if /I "%REQ_VARIANT%"=="ota" goto :ApplyFlashVariantValid
if /I "%REQ_VARIANT%"=="factory8mb" goto :ApplyFlashVariantValid
if /I "%REQ_VARIANT%"=="ota8mb" goto :ApplyFlashVariantValid
if /I "%REQ_VARIANT%"=="factory16mb" goto :ApplyFlashVariantValid
if /I "%REQ_VARIANT%"=="ota16mb" goto :ApplyFlashVariantValid
echo ERROR: Unknown firmware variant "%REQ_VARIANT%".
echo Valid variants: native, factory, ota, factory8mb, ota8mb, factory16mb, ota16mb, littlefs
exit /b 1

:ApplyFlashVariantValid
set "OUTPUT_PREFIX=%OUTPUT_PREFIX%-%REQ_VARIANT%"
exit /b 0

:ListComPorts
echo.
echo Detected serial ports:
set "PORT_COUNT=0"
for /f "usebackq delims=" %%P in (`powershell -NoProfile -Command "[System.IO.Ports.SerialPort]::GetPortNames()" 2^>nul`) do (
  set /a PORT_COUNT+=1
  set "PORT_!PORT_COUNT!=%%P"
  echo   !PORT_COUNT!^) %%P
)

if "%PORT_COUNT%"=="0" (
  echo   No COM ports detected by PowerShell.
  echo   You can still type the port manually, for example COM5.
)
echo.
exit /b 0

:SelectPort
call :ListComPorts
set "PORT_CHOICE="
set /p "PORT_CHOICE=Choose port number or type COM port, for example COM5: "
if "%PORT_CHOICE%"=="" (
  echo ERROR: No COM port selected.
  exit /b 1
)

set "FLASH_PORT=%PORT_CHOICE%"
set "PORT_NONNUM="
for /f "delims=0123456789" %%A in ("%PORT_CHOICE%") do set "PORT_NONNUM=%%A"
if not defined PORT_NONNUM (
  if defined PORT_%PORT_CHOICE% set "FLASH_PORT=!PORT_%PORT_CHOICE%!"
)
set "PORT_NONNUM="

echo !FLASH_PORT! | findstr /I /R "^COM[0-9][0-9]*$" >nul
if errorlevel 1 set "FLASH_PORT=!FLASH_PORT!"

exit /b 0

:FindEsptool
if defined ESPTOOL (
  if exist "%ESPTOOL%" exit /b 0
)

set "ESPTOOL="
if exist "%SCRIPT_DIR%esptool.exe" (
  set "ESPTOOL=%SCRIPT_DIR%esptool.exe"
  exit /b 0
)

for /f "delims=" %%P in ('where esptool.exe 2^>nul') do (
  set "ESPTOOL=%%P"
  exit /b 0
)

echo ERROR: esptool.exe was not found.
echo Expected it here:
echo   %SCRIPT_DIR%esptool.exe
echo.
echo Put flash_firmware.bat in the content folder next to esptool.exe.
exit /b 1

:FlashFirmware
call :FindEsptool || exit /b 1

if not defined FLASH_TARGET (
  call :SelectFlashTarget || exit /b 1
) else (
  call :SetTargetVars "%FLASH_TARGET%"
  if errorlevel 1 (
    echo ERROR: Unknown flash target "%FLASH_TARGET%".
    call :ShowTargets
    exit /b 1
  )
  set "FLASH_TARGET=%TARGET_NAME%"
)

call :ApplyFlashVariant || exit /b 1

if not defined FLASH_PORT (
  call :SelectPort || exit /b 1
)

call :CheckFlashFiles || exit /b 1

echo.
echo ================================================================
echo Ready to flash
echo ================================================================
echo Display:       %TARGET_NAME%
echo Firmware:      %OUTPUT_PREFIX%
if defined FLASH_VARIANT echo Variant:       %FLASH_VARIANT%
if defined LFS_ARGS echo Overwriting LittleFS: %LFS_ARGS%
echo Chip:          %FLASH_CHIP%
echo Port:          %FLASH_PORT%
echo Baud:          %FLASH_BAUD%
echo Esptool:       %ESPTOOL%
echo Firmware dir:  %FIRMWARE_DIR%
echo.
if "%FLASH_SKIP_ERASE%"=="1" (
  echo Erase flash:   skipped
) else (
  echo Erase flash:   yes
)
echo.
echo This will write firmware to the connected display.
set "FLASH_CONFIRM="
set /p "FLASH_CONFIRM=Type YES to continue: "
if /I not "%FLASH_CONFIRM%"=="YES" (
  echo Flash cancelled.
  exit /b 1
)

if not "%FLASH_SKIP_ERASE%"=="1" (
  echo.
  echo Erasing flash...
  "%ESPTOOL%" --chip %FLASH_CHIP% --port %FLASH_PORT% erase-flash
  if errorlevel 1 (
    echo FAILED: erase-flash
    echo Tip: hold the BOOT button while connecting or while the flash starts, then release after Connecting...
    exit /b 1
  )
)

echo.
echo Writing firmware...
if exist "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.boot.bin" (
  "%ESPTOOL%" --chip %FLASH_CHIP% --port %FLASH_PORT% --baud %FLASH_BAUD% write-flash -z ^
    %FLASH_BOOTLOADER_ADDR% "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.bootloader.bin" ^
    %FLASH_PARTITIONS_ADDR% "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.partitions.bin" ^
    %FLASH_BOOT_ADDR% "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.boot.bin" ^
    %FLASH_APP_ADDR% "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.bin" %LFS_ARGS%
) else (
  "%ESPTOOL%" --chip %FLASH_CHIP% --port %FLASH_PORT% --baud %FLASH_BAUD% write-flash -z ^
    %FLASH_BOOTLOADER_ADDR% "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.bootloader.bin" ^
    %FLASH_PARTITIONS_ADDR% "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.partitions.bin" ^
    %FLASH_APP_ADDR% "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.bin" %LFS_ARGS%
)

if errorlevel 1 (
  echo FAILED: write-flash
  echo Tip: hold the BOOT button while connecting or while the flash starts, then release after Connecting...
  exit /b 1
)

echo.
echo OK: flashed %TARGET_NAME% on %FLASH_PORT%.
exit /b 0

:CheckFlashFiles
if not exist "%FIRMWARE_DIR%\" (
  echo ERROR: Firmware folder does not exist:
  echo   %FIRMWARE_DIR%
  echo Build firmware first with build_firmware.bat.
  exit /b 1
)

set "MISSING_FLASH_FILE=0"
if not exist "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.bin" (
  echo Missing: %FIRMWARE_DIR%\%OUTPUT_PREFIX%.bin
  set "MISSING_FLASH_FILE=1"
)
if not exist "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.bootloader.bin" (
  echo Missing: %FIRMWARE_DIR%\%OUTPUT_PREFIX%.bootloader.bin
  set "MISSING_FLASH_FILE=1"
)
if not exist "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.partitions.bin" (
  echo Missing: %FIRMWARE_DIR%\%OUTPUT_PREFIX%.partitions.bin
  set "MISSING_FLASH_FILE=1"
)

if "%MISSING_FLASH_FILE%"=="1" (
  echo.
  echo ERROR: Required firmware files are missing.
  echo Build this display first with build_firmware.bat.
  exit /b 1
)

if /I "%REQ_VARIANT%"=="littlefs" goto :CheckLittleFS
if /I "%REQ_VARIANT%"=="native" if "%NATIVE_LFS%"=="1" goto :CheckLittleFS
goto :CheckOptionalBoot

:CheckLittleFS
set "LFS_FILE=%FIRMWARE_DIR%\%OUTPUT_PREFIX%.filesystem.bin"
if not exist "%LFS_FILE%" (
  echo ERROR: Missing %LFS_FILE%. Rebuild this 16 MB target.
  exit /b 1
)
for %%F in ("%LFS_FILE%") do if not "%%~zF"=="8781824" (
  echo ERROR: Invalid LittleFS image size.
  exit /b 1
)
rem Entry four must be the supplied spiffs data partition, never OTA slot 1.
powershell -NoProfile -Command "$ErrorActionPreference='Stop'; $p=[IO.File]::ReadAllBytes((Join-Path $env:FIRMWARE_DIR ($env:OUTPUT_PREFIX+'.partitions.bin'))); if ([BitConverter]::ToString($p,96,19) -ne 'AA-50-01-82-00-00-79-00-00-00-86-00-73-70-69-66-66-73-00') {exit 1}"
if errorlevel 1 (
  echo ERROR: Cannot verify LittleFS layout at 0x790000. Rebuild before flashing.
  exit /b 1
)
set LFS_ARGS=0x790000 "%LFS_FILE%"

:CheckOptionalBoot
if not exist "%FIRMWARE_DIR%\%OUTPUT_PREFIX%.boot.bin" (
  echo Note: %OUTPUT_PREFIX%.boot.bin was not found; flashing without boot_app0 file.
)
exit /b 0

:ShowConfig
echo.
echo ================================================================
echo Flash tool configuration
echo ================================================================
echo Script folder:   %SCRIPT_DIR%
echo Firmware folder: %FIRMWARE_DIR%
echo Flash baud:      %FLASH_BAUD%
call :FindEsptool
if errorlevel 1 exit /b 1
echo Esptool:         %ESPTOOL%
echo.
if exist "%FIRMWARE_DIR%\" (
  echo Firmware folder exists.
  echo.
  dir /b "%FIRMWARE_DIR%\*.bin" 2^>nul
) else (
  echo Firmware folder does not exist.
  exit /b 1
)
echo.
exit /b 0
