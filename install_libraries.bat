@echo off
echo ============================================
echo  ESP32 OLED Web Message Display
echo  Library Installer
echo ============================================
echo.

:: Detect Arduino libraries folder
set "ARDUINO_LIB=%USERPROFILE%\Documents\Arduino\libraries"

if not exist "%ARDUINO_LIB%" (
    echo [ERROR] Arduino libraries folder not found at:
    echo   %ARDUINO_LIB%
    echo.
    echo Please install Arduino IDE first, or set ARDUINO_LIB manually.
    pause
    exit /b 1
)

echo [INFO] Arduino libraries folder: %ARDUINO_LIB%
echo.

:: Copy each library
echo [1/3] Installing Adafruit_BusIO...
xcopy "%~dp0lib\Adafruit_BusIO" "%ARDUINO_LIB%\Adafruit_BusIO\" /E /I /Y >nul
echo       Done.

echo [2/3] Installing Adafruit_GFX_Library...
xcopy "%~dp0lib\Adafruit_GFX_Library" "%ARDUINO_LIB%\Adafruit_GFX_Library\" /E /I /Y >nul
echo       Done.

echo [3/3] Installing Adafruit_SSD1306...
xcopy "%~dp0lib\Adafruit_SSD1306" "%ARDUINO_LIB%\Adafruit_SSD1306\" /E /I /Y >nul
echo       Done.

echo.
echo ============================================
echo  All libraries installed successfully!
echo  You can now open ESP32_OLED_WebMessage.ino
echo  in Arduino IDE and compile.
echo ============================================
pause
