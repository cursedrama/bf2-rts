@echo off
setlocal
cd /d "%~dp0" || exit /b 1
where node.exe >nul 2>&1 || (
 echo Install Node.js LTS, then reopen Setup.bat. See SETUP.md.
 pause
 exit /b 1
)
node.exe setup.mjs
if errorlevel 1 (
 echo Setup stopped. See SETUP.md for help.
 pause
 exit /b 1
)
echo Ready. Double-click Play-Commander.bat to play.
pause
