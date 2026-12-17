@echo off
setlocal
if not exist build mkdir build
cl /nologo /EHsc /std:c++17 tests\rig.cpp /Fobuild\rig.obj /Febuild\rig.exe || exit /b 1
build\rig.exe || exit /b 1
echo Commander rig checks passed
