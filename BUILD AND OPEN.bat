@echo off
setlocal
cd /d "%~dp0"
title Building Frames

tasklist /FI "IMAGENAME eq UnrealEditor.exe" 2>nul | find /I "UnrealEditor.exe" >nul
if not errorlevel 1 (
  echo Unreal is still open. Save your work, close it, then run this again.
  pause
  exit /b 1
)

if exist "update.zip" (
  echo Unpacking the update.
  tar -xf "update.zip"
  if errorlevel 1 (
    echo Could not unpack update.zip. Right-click it, choose Extract All, and extract it into this folder.
    pause
    exit /b 1
  )
  del "update.zip"
)

set "ENGINE="
for %%V in (5.8 5.9) do (
  if exist "%ProgramFiles%\Epic Games\UE_%%V\Engine\Build\BatchFiles\Build.bat" set "ENGINE=%ProgramFiles%\Epic Games\UE_%%V"
  if exist "%USERPROFILE%\Epic Games\UE_%%V\Engine\Build\BatchFiles\Build.bat" set "ENGINE=%USERPROFILE%\Epic Games\UE_%%V"
)
if not defined ENGINE (
  echo Could not find Unreal 5.9 or 5.8.
  pause
  exit /b 1
)

echo Using %ENGINE%
echo Compiling. This takes a few minutes the first time.
echo.
call "%ENGINE%\Engine\Build\BatchFiles\Build.bat" FramesEditor Win64 Development -Project="%~dp0Frames.uproject" -WaitMutex > build_log.txt 2>&1
if errorlevel 1 (
  findstr /I /C:"error" build_log.txt > build_errors.txt
  echo THE BUILD FAILED. The errors:
  echo.
  type build_errors.txt
  echo.
  echo They are also saved in build_errors.txt, in this folder.
  pause
  exit /b 1
)

echo Build finished. Opening Unreal.
start "" "%ENGINE%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0Frames.uproject"
