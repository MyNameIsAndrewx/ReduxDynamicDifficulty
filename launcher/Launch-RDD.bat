@echo off
setlocal
cd /d "%~dp0"

if not exist ".venv\Scripts\python.exe" (
    echo Python environment not found.
    pause
    exit /b 1
)

".venv\Scripts\python.exe" "RDD_Runtime\RDD_Configurator_v257.py"

if errorlevel 1 pause
