@echo off
:: Target the exact directory where the batch file is running
cd /d "%~dp0"

:: Start Git Bash
start "" "C:\Program Files\Git\git-bash.exe"