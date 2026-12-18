@echo off
setlocal
set "mission=kas2c_con"
if /i "%~1"=="geo" set "mission=geo1c_con"
pushd "%~dp0..\OpenSWBF2\bin\Win64\Release" 2>nul || goto missing
if not exist BF2CommanderC42.exe goto missing
if not exist data\_lvl_pc\mission.lvl goto missing
start "" "BF2CommanderC42.exe" %mission% -win -resolution 1280 720 -log c42-play.log
popd
exit /b 0
:missing
echo Run Setup.bat first. See SETUP.md for help.
pause
exit /b 1
