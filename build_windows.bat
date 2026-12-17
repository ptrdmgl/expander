@echo off
rem Run from "Developer PowerShell / Command Prompt for VS".
cd /d "%~dp0"
cmake -B build -A x64 || goto :fail
cmake --build build --config Release --parallel || goto :fail
echo.
echo Built: %~dp0build\DownwardExpander_artefacts\Release\VST3
pause
exit /b 0
:fail
echo Build failed. Copy the error text above.
pause
exit /b 1
