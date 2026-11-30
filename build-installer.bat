@echo off
setlocal
cd /d "%~dp0"

echo Building RiffGrab (the first run downloads JUCE, so it takes a few minutes)...
cmake -B build -A x64 || goto :fail
cmake --build build --config Release || goto :fail

set "ISCC="
if exist "%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe" set "ISCC=%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe"
if exist "%ProgramFiles%\Inno Setup 6\ISCC.exe" set "ISCC=%ProgramFiles%\Inno Setup 6\ISCC.exe"

if "%ISCC%"=="" goto :noinno

"%ISCC%" installer\RiffGrab.iss || goto :fail

echo.
echo Done. Your installer is here: installer\Output\RiffGrab-Setup.exe
pause
exit /b 0

:noinno
echo.
echo Inno Setup 6 isn't installed. Get it from https://jrsoftware.org/isdl.php, then run this file again.
pause
exit /b 1

:fail
echo.
echo The build failed. Scroll up to see the error.
pause
exit /b 1
