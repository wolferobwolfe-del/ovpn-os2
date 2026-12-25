@echo off
rem Builds openvpn.exe (32-bit OS/2) from Windows with Open Watcom.
setlocal
if "%WATCOM%"=="" set WATCOM=C:\WATCOM
set PATH=%WATCOM%\binnt64;%WATCOM%\binnt;%PATH%
cd /d "%~dp0"
if not exist build\mbedtls mkdir build\mbedtls
if not exist build\openvpn mkdir build\openvpn
if not exist build\driver mkdir build\driver
rem Objects from before the .d files existed: compile everything again
if not exist build\openvpn\*.d del build\mbedtls\*.obj build\openvpn\*.obj 2>nul
rem Which headers each file used when it was last compiled
type build\mbedtls\*.d build\openvpn\*.d > build\deps.mk 2>nul
wmake -h %*
