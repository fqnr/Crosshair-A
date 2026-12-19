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

rem Laeuft die Exe noch, kann der Linker sie nicht ersetzen
if exist "%EXE%" del "%EXE%" >nul 2>&1
if exist "%EXE%" goto locked

rc /nologo /fo build\app.res src\app.rc
if errorlevel 1 goto failed

cl /nologo /std:c++17 /utf-8 /O2 /MT /MP /EHsc /W3 /DUNICODE /D_UNICODE /DNOMINMAX /DNDEBUG ^
   /Fobuild\ /Fe"%EXE%" src\*.cpp src\imgui\*.cpp build\app.res ^
   /link /SUBSYSTEM:WINDOWS d3d11.lib dxgi.lib d3dcompiler.lib dwmapi.lib user32.lib gdi32.lib advapi32.lib
if errorlevel 1 goto failed

echo.
echo Fertig: %~dp0%EXE%
set "RC=0"
goto end

:novs
echo Kein C++ Compiler gefunden.
echo Installiere die "Visual Studio Build Tools" mit "Desktopentwicklung mit C++":
echo https://visualstudio.microsoft.com/de/downloads/
goto end

:locked
echo %EXE% laeuft noch. Bitte das Programm schliessen und nochmal starten.
goto end

:failed
echo.
echo Kompilieren fehlgeschlagen, siehe Fehler oben.

:end
rem "build.bat nopause" ueberspringt das Warten am Ende
if /i not "%~1"=="nopause" pause
exit /b %RC%
