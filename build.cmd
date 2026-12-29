@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
if not exist dist\mods mkdir dist\mods
for /f "tokens=*" %%I in ('"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "DEV=%%I"
if not defined DEV exit /b 1
call "%DEV%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set "CXX=/nologo /std:c++20 /utf-8 /permissive- /W4 /WX /O2 /MT /EHsc /guard:cf /Isrc /Fobuild\"
set "LNK=/INCREMENTAL:NO /DYNAMICBASE /NXCOMPAT /GUARD:CF /OPT:REF /OPT:ICF /Brepro"
rc.exe /nologo /fo build\version.res src\version.rc || exit /b 1
lib /nologo /machine:x64 /def:src\vicehook.def /out:build\host_api.lib || exit /b 1
cl %CXX% /LD src\plugin.cpp build\host_api.lib build\version.res user32.lib /link /OUT:build\RouteGuide.asi %LNK% || exit /b 1
if not exist build\mock mkdir build\mock
cl %CXX% /LD tests\host.cpp /link /OUT:build\mock\ViceHook.dll /IMPLIB:build\mock\host.lib %LNK% || exit /b 1
copy /Y src\RouteGuide.ini build\mock\RouteGuide.ini >nul || exit /b 1
cl %CXX% tests\test.cpp user32.lib /Fe:build\tests.exe /link %LNK% || exit /b 1
build\tests.exe || exit /b 1
copy /Y build\RouteGuide.asi dist\mods\RouteGuide.asi >nul || exit /b 1
copy /Y src\RouteGuide.ini dist\mods\RouteGuide.ini >nul || exit /b 1
