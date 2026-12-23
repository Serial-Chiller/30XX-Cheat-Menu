@echo off
rem Builds both files of the mod: "build\Mod Cheat Menu.dll" and the mod loader, build\dinput8.dll.
rem Copy both next to 30XX.exe.
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist build mkdir build
rem /Brepro: the same source always gives the same dinput8.dll
cl /nologo /std:c++17 /EHsc /O2 /W4 /MT /LD /Brepro /Fobuild\ /Febuild\dinput8.dll ModLoader\src\loader.cpp /link /Brepro /DEF:ModLoader\src\dinput8.def /IMPLIB:build\dinput8.lib || exit /b 1
cl /nologo /std:c++17 /EHsc /O2 /W4 /MT /LD /Fobuild\ "/Febuild\Mod Cheat Menu.dll" src\cheatmenu.cpp || exit /b 1
