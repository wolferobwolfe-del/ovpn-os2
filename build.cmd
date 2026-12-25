@echo off
rem Builds openvpn.exe (32-bit OS/2) from Windows with Open Watcom.
setlocal
if "%WATCOM%"=="" set WATCOM=C:\WATCOM
set PATH=%WATCOM%\binnt64;%WATCOM%\binnt;%PATH%
cd /d "%~dp0"
if not exist build\mbedtls mkdir build\mbedtls
if not exist build\openvpn mkdir build\openvpn
if not exist build\driver mkdir build\driver
wmake -h %*
