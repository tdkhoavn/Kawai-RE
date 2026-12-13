@echo off
title Kawai test - close this window to stop
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0agent.ps1"
pause
