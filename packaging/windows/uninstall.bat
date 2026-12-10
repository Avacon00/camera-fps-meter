@echo off
setlocal EnableExtensions
chcp 65001 >nul
cd /d "%~dp0"

set "IS_DE=0"
for /f "tokens=3" %%A in ('reg query "HKCU\Control Panel\International" /v LocaleName 2^>nul ^| find /I "LocaleName"') do (
    echo %%A | findstr /I /B "de" >nul && set "IS_DE=1"
)

set "DEST=%ALLUSERSPROFILE%\obs-studio\plugins\camera-fps-meter"

if not exist "%DEST%" (
    if "%IS_DE%"=="1" (
        echo Camera FPS Meter ist unter "%DEST%" nicht installiert.
    ) else (
        echo Camera FPS Meter is not installed at "%DEST%".
    )
    echo.
    pause
    exit /b 0
)

:CHECK_OBS
tasklist /FI "IMAGENAME eq obs64.exe" 2>nul | find /I "obs64.exe" >nul
if "%ERRORLEVEL%"=="0" (
    if "%IS_DE%"=="1" (
        echo [BITTE SCHLIESSEN] OBS Studio laeuft gerade noch.
        echo Bitte schliesse OBS komplett und druecke danach eine Taste...
    ) else (
        echo [PLEASE CLOSE OBS] OBS Studio is currently running.
        echo Please close OBS completely and press any key to continue...
    )
    pause >nul
    echo.
    goto CHECK_OBS
)

net session >nul 2>&1
if not "%ERRORLEVEL%"=="0" (
    powershell -NoProfile -ExecutionPolicy Bypass -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b 0
)

rmdir /S /Q "%DEST%"
echo.
if exist "%DEST%" (
    if "%IS_DE%"=="1" (
        echo [FEHLER] Ordner "%DEST%" konnte nicht vollstaendig entfernt werden.
    ) else (
        echo [ERROR] Could not completely remove "%DEST%".
    )
    pause
    exit /b 1
) else (
    if "%IS_DE%"=="1" (
        echo [FERTIG] Camera FPS Meter wurde entfernt.
    ) else (
        echo [DONE] Camera FPS Meter has been uninstalled.
    )
    pause
    exit /b 0
)
