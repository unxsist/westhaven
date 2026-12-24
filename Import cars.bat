@echo off
rem Your own rides in Westhaven. Double-click me. Everything I do is in Tools\Importer.
powershell -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File "%~dp0Tools\Importer\start.ps1"
if errorlevel 1 pause
