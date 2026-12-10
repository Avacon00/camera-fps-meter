@echo off
setlocal EnableExtensions
chcp 65001 >nul
cd /d "%~dp0"

set "IS_DE=0"
for /f "tokens=3" %%A in ('reg query "HKCU\Control Panel\International" /v LocaleName 2^>nul ^| find /I "LocaleName"') do (
    echo %%A | findstr /I /B "de" >nul && set "IS_DE=1"
)

echo ============================================================================
if "%IS_DE%"=="1" (
    echo   Camera FPS Meter - Installation fuer OBS Studio 33 ^(Windows 64-Bit^)
) else (
    echo   Camera FPS Meter - Installer for OBS Studio 33 ^(Windows 64-bit^)
)
echo ============================================================================
echo.

REM 1. Pruefen, ob die ZIP-Datei wirklich komplett entpackt wurde
if not exist "%~dp0camera-fps-meter\bin\64bit\camera-fps-meter.dll" (
    if "%IS_DE%"=="1" (
        echo [FEHLER] Die Plugin-Dateien wurden neben install.bat nicht gefunden!
        echo.
        echo Du hast install.bat wahrscheinlich direkt in der ZIP-Vorschau gestartet.
        echo Bitte mache zuerst einen Rechtsklick auf die heruntergeladene ZIP-Datei,
        echo waehle "Alle extrahieren..." und starte install.bat im neuen Ordner.
    ) else (
        echo [ERROR] Plugin files were not found next to install.bat!
        echo.
        echo You probably double-clicked install.bat directly inside the ZIP preview.
        echo Please right-click the downloaded ZIP file first, choose "Extract All...",
        echo and run install.bat from the extracted folder.
    )
    echo.
    pause
    exit /b 1
)

REM 2. Pruefen, ob Microsoft Visual C++ 2015-2022 Runtime (x64) vorhanden ist
set "MISSING_VCREDIST=0"
if not exist "%SystemRoot%\System32\msvcp140.dll" set "MISSING_VCREDIST=1"
if not exist "%SystemRoot%\System32\vcruntime140_1.dll" set "MISSING_VCREDIST=1"

if "%MISSING_VCREDIST%"=="1" (
    if "%IS_DE%"=="1" (
        echo [ACHTUNG] Auf deinem Windows fehlt die Microsoft Visual C++ Runtime ^(x64^)!
        echo Ohne diese offizielle Microsoft-Komponente kann OBS das Plugin nicht laden
        echo ^(passiert meist auf ganz frischem Windows mit OBS als Portable-ZIP^).
        echo.
        echo Offizieller Microsoft-Download:
        echo   https://aka.ms/vs/17/release/vc_redist.x64.exe
        echo.
        choice /C JN /M "Soll die offizielle Microsoft-Downloadseite jetzt geoeffnet werden"
        if errorlevel 1 if not errorlevel 2 start "" "https://aka.ms/vs/17/release/vc_redist.x64.exe"
    ) else (
        echo [WARNING] Microsoft Visual C++ Redistributable ^(x64^) is missing on this PC!
        echo Without this official Microsoft runtime, OBS cannot load the plugin
        echo ^(this usually happens on a fresh Windows install using portable OBS^).
        echo.
        echo Official Microsoft download:
        echo   https://aka.ms/vs/17/release/vc_redist.x64.exe
        echo.
        choice /C YN /M "Open the official Microsoft download in your browser now"
        if errorlevel 1 if not errorlevel 2 start "" "https://aka.ms/vs/17/release/vc_redist.x64.exe"
    )
    echo.
)

REM 3. Pruefen, ob OBS Studio gerade laeuft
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

REM 4. Administrator-Rechte fuer C:\ProgramData anfordern, falls noch nicht aktiv
net session >nul 2>&1
if not "%ERRORLEVEL%"=="0" (
    if "%IS_DE%"=="1" (
        echo Fordere Administrator-Rechte fuer C:\ProgramData\obs-studio\plugins an...
        echo Bitte bestaetige das Windows-Fenster mit "Ja".
    ) else (
        echo Requesting administrator rights for C:\ProgramData\obs-studio\plugins...
        echo Please click "Yes" in the Windows prompt.
    )
    powershell -NoProfile -ExecutionPolicy Bypass -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    if not "%ERRORLEVEL%"=="0" (
        echo.
        if "%IS_DE%"=="1" (
            echo [ABGEBROCHEN] Keine Administrator-Rechte erhalten.
            echo Tipp: Rechtsklick auf install.bat -^> "Als Administrator ausfuehren".
        ) else (
            echo [CANCELLED] Administrator rights were not granted.
            echo Tip: Right-click install.bat -^> "Run as administrator".
        )
        echo.
        pause
        exit /b 1
    )
    exit /b 0
)

REM 5. Dateien nach C:\ProgramData\obs-studio\plugins\camera-fps-meter kopieren
set "DEST=%ALLUSERSPROFILE%\obs-studio\plugins\camera-fps-meter"
if not exist "%DEST%" mkdir "%DEST%"
xcopy "%~dp0camera-fps-meter\*" "%DEST%\" /E /I /Y >nul
if not "%ERRORLEVEL%"=="0" (
    echo.
    if "%IS_DE%"=="1" (
        echo [FEHLER] Kopieren nach "%DEST%" ist fehlgeschlagen.
    ) else (
        echo [ERROR] Copying files to "%DEST%" failed.
    )
    echo.
    pause
    exit /b 1
)

if not exist "%DEST%\bin\64bit\camera-fps-meter.dll" (
    echo.
    if "%IS_DE%"=="1" (
        echo [FEHLER] camera-fps-meter.dll wurde am Zielort nicht gefunden.
    ) else (
        echo [ERROR] camera-fps-meter.dll was not found in the target folder.
    )
    echo.
    pause
    exit /b 1
)

echo.
echo ============================================================================
if "%IS_DE%"=="1" (
    echo   [FERTIG] Camera FPS Meter wurde erfolgreich installiert!
    echo   Zielort: %DEST%
    echo ============================================================================
    echo.
    if not exist "%ProgramFiles%\obs-studio\bin\64bit\obs64.exe" (
        echo   Hinweis: OBS wurde nicht unter "%ProgramFiles%\obs-studio" gefunden.
        echo   Falls du OBS Studio 33 noch nicht installiert hast: https://obsproject.com
        echo   ^(Falls du OBS im Portable-Modus nutzt, lies bitte ANLEITUNG-WINDOWS.txt^)
        echo.
    )
    echo   So aktivierst du das Plugin jetzt in OBS Studio 33:
    echo     1. OBS Studio starten.
    echo     2. Rechtsklick auf deine Kameraquelle -^> "Filter"
    echo        -^> unter "Audio-/Videofilter" auf "+" -^> "Camera FPS Meter".
    echo     3. Oben im Menue "Docks" -^> "Camera FPS Meter" einschalten.
) else (
    echo   [DONE] Camera FPS Meter was installed successfully!
    echo   Location: %DEST%
    echo ============================================================================
    echo.
    if not exist "%ProgramFiles%\obs-studio\bin\64bit\obs64.exe" (
        echo   Note: OBS was not found in "%ProgramFiles%\obs-studio".
        echo   If OBS Studio 33 is not installed yet, get it at: https://obsproject.com
        echo   ^(If you run OBS in portable mode, please see ANLEITUNG-WINDOWS.txt^)
        echo.
    )
    echo   How to use the plugin in OBS Studio 33:
    echo     1. Start OBS Studio.
    echo     2. Right-click your camera source -^> "Filters"
    echo        -^> under "Audio/Video Filters" click "+" -^> "Camera FPS Meter".
    echo     3. In the top menu click "Docks" -^> "Camera FPS Meter".
)
echo.
pause
exit /b 0
