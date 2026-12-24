@echo off
rem Runs app.ps1 without changing the PowerShell execution policy.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0app.ps1" %*
exit /b %ERRORLEVEL%
