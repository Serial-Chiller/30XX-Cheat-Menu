@echo off
rem Builds build\dinput8.dll. Copy it next to 30XX.exe to install the mod.
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist build mkdir build
cl /nologo /std:c++17 /EHsc /O2 /W4 /MT /LD /Fobuild\ /Febuild\dinput8.dll src\cheatmenu.cpp /link /DEF:src\dinput8.def /IMPLIB:build\dinput8.lib
