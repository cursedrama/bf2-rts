@echo off
setlocal
pushd "%~dp0..\OpenSWBF2\bin\Win64\Release" 2>nul || goto missing
if not exist BF2CommanderC2.exe goto missing
if not exist data\_lvl_pc\mission.lvl goto missing
start "" "BF2CommanderC2.exe" geo1c_con -win -resolution 1280 720 -log c2-play.log
popd
exit /b 0
:missing
echo Build the sibling OpenSWBF2 checkout using the README first.
pause
exit /b 1
