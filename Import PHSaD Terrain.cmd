@echo off
cd /d "%~dp0"
python "%~dp0terrain_importer_gui.py"
if errorlevel 1 pause
