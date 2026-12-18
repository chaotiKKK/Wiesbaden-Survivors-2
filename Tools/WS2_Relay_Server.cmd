@echo off
setlocal
set "EXE=%~dp0..\Dist\WS2-Relay-Server\WS2-Relay-Server.exe"
if exist "%EXE%" goto run_exe
where py >nul 2>nul
if not errorlevel 1 goto run_py
where python >nul 2>nul
if not errorlevel 1 goto run_python
echo Python 3 wurde nicht gefunden.
echo Starte Dist\WS2-Relay-Server\WS2-Relay-Server.exe oder installiere Python 3.
pause
exit /b 1

:run_exe
"%EXE%" %*
exit /b %ERRORLEVEL%

:run_py
py -3 "%~dp0ws2_relay_server.py" %*
exit /b %ERRORLEVEL%

:run_python
python "%~dp0ws2_relay_server.py" %*
exit /b %ERRORLEVEL%
