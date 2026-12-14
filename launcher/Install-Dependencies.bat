@echo off
setlocal
cd /d "%~dp0"

echo === Redux Dynamic Difficulty ===
echo Installing Python dependencies...

python -m venv .venv
if errorlevel 1 goto failed

".venv\Scripts\python.exe" -m pip install PySide6-Essentials==6.12.1 shiboken6==6.12.1
if errorlevel 1 goto failed

echo.
echo Installation successful.
echo Open Launch-RDD.bat to start the configurator.
pause
exit /b 0

:failed
echo Installation failed. Check Python and your internet connection.
pause
exit /b 1
