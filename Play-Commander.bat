@echo off
setlocal
set "BF2_RTS_RESERVES=1"
set "mission=kas2c_con"
if /i "%~1"=="geo" set "mission=geo1c_con"
pushd "%~dp0..\OpenSWBF2\bin\Win64\Release" 2>nul || goto missing
if not exist BF2CommanderC31.exe goto missing
if not exist data\_lvl_pc\mission.lvl goto missing
start "" "BF2CommanderC31.exe" %mission% -win -resolution 1280 720 -log c31-play.log
popd
exit /b 0
:missing
echo Build the sibling OpenSWBF2 checkout using the README first.
pause
exit /b 1
