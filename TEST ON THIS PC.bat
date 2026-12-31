@echo off
rem Takes in update.zip if there is one, compiles the game, builds and measures the maps in Tools\test_plan.txt and lets the bots play.
rem The report is in Saved\Workflow\report.txt
cd /d "%~dp0"
title Testing Frames
tasklist /FI "IMAGENAME eq UnrealEditor.exe" 2>nul | find /I "UnrealEditor.exe" >nul
if not errorlevel 1 (
  echo Unreal is still open. Save your work, close it, then run this again.
  pause
  exit /b 1
)
if exist "update.zip" (
  tar -xf "update.zip"
  if errorlevel 1 (
    echo Could not unpack update.zip.
    pause
    exit /b 1
  )
  del "update.zip"
)
powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\test_all.ps1"
