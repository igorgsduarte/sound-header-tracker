@echo off
:: stage-artifacts.bat — copy WDK build output to out\driver\ for CPack/NSIS packaging.
:: Usage: stage-artifacts.bat [debug|release]  (default: release)
setlocal

set CONFIG=Release
if /i "%1"=="debug"   set CONFIG=Debug
if /i "%1"=="release" set CONFIG=Release

set SRCDIR=%~dp0SHTVirtualAudio\x64\%CONFIG%\package
set DSTDIR=%~dp0..\out\driver

if not exist "%SRCDIR%" (
    echo ERROR: Build output not found at "%SRCDIR%"
    echo Run "build.bat %CONFIG% x64" first.
    exit /b 1
)

if not exist "%DSTDIR%" mkdir "%DSTDIR%"

echo Staging %CONFIG% driver artifacts to %DSTDIR% ...
copy /y "%SRCDIR%\shtvaudio.sys"        "%DSTDIR%\" >nul
copy /y "%SRCDIR%\SHTVirtualAudio.inf"  "%DSTDIR%\" >nul

:: .cat is present only after signing; skip if missing (dev builds).
if exist "%SRCDIR%\shtvaudio.cat" (
    copy /y "%SRCDIR%\shtvaudio.cat"    "%DSTDIR%\" >nul
) else (
    echo WARNING: shtvaudio.cat not found -- driver is unsigned.
)

echo Done. Files in %DSTDIR%:
dir /b "%DSTDIR%"
endlocal
