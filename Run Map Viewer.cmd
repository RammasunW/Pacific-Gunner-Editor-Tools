@echo off
cd /d "%~dp0"
python "%~dp0mapview.py"
if errorlevel 1 pause
