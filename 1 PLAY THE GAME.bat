@echo off
set GAME=%~dp0Saved\Package\Windows\Frames.exe
if not exist "%GAME%" (echo The finished game is not built yet. This takes a few minutes the first time. & call "%~dp0Tools\frames.bat" package)
if exist "%GAME%" (start "" "%GAME%") else pause
