@echo off
rem Removes gromfetch, its PATH entry, its startup line and its Windows Terminal profile.
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" -Uninstall
echo.
pause
