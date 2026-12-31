@echo off
rem Compiles the game, builds the maps that have no file yet, measures them and lets the bots play. The report is in Saved\Workflow\report.txt
cd /d "%~dp0"
title Testing Frames
powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\test_all.ps1"
