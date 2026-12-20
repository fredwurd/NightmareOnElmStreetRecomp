@echo off
rem Fetch the pinned engine, UI and achievements checkouts.
cd /d "%~dp0"
git submodule update --init --recursive
if errorlevel 1 exit /b 1
echo Submodules are ready.
