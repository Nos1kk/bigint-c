@echo off
setlocal
cd /d "%~dp0"
python tools\build.py %*
if errorlevel 1 (
  echo Build or tests failed. Check Python and GCC in PATH.
  pause
  exit /b 1
)
