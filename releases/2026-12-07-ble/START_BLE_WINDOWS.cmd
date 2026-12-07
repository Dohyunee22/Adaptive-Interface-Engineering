@echo off
cd /d "%~dp0"
py -3 tools/open_studio.py lab
if errorlevel 1 pause
