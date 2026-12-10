@echo off
rem One-click gromfetch installer: double-click me.
rem "-ExecutionPolicy Bypass" applies to this one run only; it does not change your system setting.
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" %*
echo.
pause
