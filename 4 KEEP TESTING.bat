@echo off
rem Waits for update.zip until midnight. Every time one arrives: take it in, compile, build, measure, rest, wait for the next.
rem Close this window to stop. It touches nothing outside this folder.
cd /d "%~dp0"
title Frames: testing until midnight. Close this window to stop.
powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\keep_testing.ps1"
