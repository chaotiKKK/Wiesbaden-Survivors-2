@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0WS2_LAN_Setup.ps1" %*
exit /b %ERRORLEVEL%
