@echo off
setlocal
cd /d "%~dp0"
call build_windows.bat
if errorlevel 1 exit /b 1
python app\gui.py
if errorlevel 1 (
  echo Unable to start the application. Check Python and Tkinter.
  pause
  exit /b 1
)
