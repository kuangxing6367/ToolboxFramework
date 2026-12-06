@echo off
setlocal
where make >nul 2>nul
if errorlevel 1 (
    echo GNU make not found in PATH. Open an MSYS2 shell in this folder and run: make
    exit /b 1
)
make %*
