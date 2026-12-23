@echo off
rem Builds "build\Mod Cheat Menu.dll". Copy it next to 30XX.exe, together with the mod loader (dinput8.dll).
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist build mkdir build
cl /nologo /std:c++17 /EHsc /O2 /W4 /MT /LD /Fobuild\ "/Febuild\Mod Cheat Menu.dll" src\cheatmenu.cpp
