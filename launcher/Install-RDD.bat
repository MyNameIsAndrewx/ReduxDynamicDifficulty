@echo off
setlocal
cd /d "%~dp0"

python RDD_Setup_Lite.py

if errorlevel 1 pause
