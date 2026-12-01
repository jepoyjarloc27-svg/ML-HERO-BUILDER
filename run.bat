@echo off
if not exist server.exe call build.bat
if not exist server.exe exit /b 1
server.exe
pause
