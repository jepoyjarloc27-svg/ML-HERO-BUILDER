@echo off
setlocal
where gcc >nul 2>nul
if errorlevel 1 (
  echo GCC was not found. Install MSYS2 UCRT64 and add its bin folder to PATH.
  pause
  exit /b 1
)
gcc -O2 -Wall -Wextra -std=c11 server.c -o server.exe -lws2_32
if errorlevel 1 (
  echo Build failed.
  pause
  exit /b 1
)
echo Build successful: server.exe
pause
