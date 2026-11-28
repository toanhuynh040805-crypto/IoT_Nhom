@echo off
title IoT People Counter - Result App
cd /d "%~dp0"
start "" "http://127.0.0.1:5500"
py -m http.server 5500
pause
