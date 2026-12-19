@echo off
setlocal
cd /d "%~dp0"

set "EXE=dist\Crosshair.exe"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSDIR="
set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
set "RC=1"

if not exist "%VSWHERE%" goto novs
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR goto novs
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 goto novs

if not exist build mkdir build
if not exist dist mkdir dist

if exist "%EXE%" del "%EXE%" >nul 2>&1
if exist "%EXE%" goto locked

rc /nologo /fo build\app.res src\app.rc
if errorlevel 1 goto failed

cl /nologo /std:c++17 /utf-8 /O2 /MT /MP /EHsc /W3 /DUNICODE /D_UNICODE /DNOMINMAX /DNDEBUG ^
   /Fobuild\ /Fe"%EXE%" src\*.cpp src\imgui\*.cpp build\app.res ^
   /link /SUBSYSTEM:WINDOWS d3d11.lib dxgi.lib d3dcompiler.lib dwmapi.lib user32.lib gdi32.lib advapi32.lib
if errorlevel 1 goto failed

echo.
echo Done: %~dp0%EXE%
set "RC=0"
goto end

:novs
echo No C++ compiler found.
echo Install the "Visual Studio Build Tools" with "Desktop development with C++":
echo https://visualstudio.microsoft.com/downloads/
goto end

:locked
echo %EXE% is still running. Close the program and try again.
goto end

:failed
echo.
echo Build failed, see the errors above.

:end
if /i not "%~1"=="nopause" pause
exit /b %RC%
