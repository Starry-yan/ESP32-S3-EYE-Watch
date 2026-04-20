@echo off
echo ========================================
echo ESP32-S3-EYE Watch - Set Target Script
echo ========================================
echo.

REM Activate ESP-IDF environment
call "G:\Espressif\esp-idf-v5.4.3\export.bat"

REM Change to project directory
cd /d "G:\vs_code\RepoSpark\ESP32-S3-EYE-Watch\biaopan_77eb1f0\examples\display"

REM Clean previous build artifacts
echo Cleaning previous build artifacts...
idf.py fullclean

REM Set target to ESP32-S3
echo Setting target to ESP32-S3...
idf.py set-target esp32s3

echo.
echo ========================================
echo Set target completed!
echo ========================================
pause