@echo off
setlocal
if "%VSCMD_ARG_TGT_ARCH%"=="x64" goto ready
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "STEEL_VS=%%I"
if not defined STEEL_VS exit /b 2
call "%STEEL_VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 2
:ready
pushd "%~dp0"
if not exist out mkdir out
for %%D in ("..\..\..\..\mining-helmet-always-on\source\src") do set "STEEL_SHARED=%%~fD"
set "MINHOOK=%STEEL_SHARED%\vendor\minhook\src"
cl /nologo /W3 /O2 /MT /guard:cf /c /Fo:out\ "%MINHOOK%\buffer.c" "%MINHOOK%\hook.c" "%MINHOOK%\trampoline.c" "%MINHOOK%\hde\hde64.c"
if errorlevel 1 exit /b 1
rc /nologo /fo out\version.res version.rc
if errorlevel 1 exit /b 1
set "CPPFLAGS=/nologo /std:c++20 /W4 /WX /EHsc /O2 /MT /guard:cf"
cl %CPPFLAGS% /I"%STEEL_SHARED%" /LD plugin.cpp /Fo:out\plugin.obj /Fe:"out\Steelheart Horseshoes - 20 Stamina Regen.asi" out\buffer.obj out\hook.obj out\trampoline.obj out\hde64.obj out\version.res /link /DYNAMICBASE /NXCOMPAT /GUARD:CF /Brepro bcrypt.lib
if errorlevel 1 exit /b 1
cl %CPPFLAGS% /I"%STEEL_SHARED%" tests.cpp /Fo:out\tests.obj /Fe:out\tests.exe /link /DYNAMICBASE /NXCOMPAT /GUARD:CF bcrypt.lib
exit /b %errorlevel%
