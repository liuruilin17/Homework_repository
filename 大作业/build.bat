@echo off
setlocal
cd /d "%~dp0"
set "FLAGS=-std=c++17 -O2 -Wall -Wextra -Wpedantic -static -s -finput-charset=UTF-8 -fexec-charset=UTF-8"
set "CORE=src\pet.cpp src\storage.cpp src\analysis.cpp src\experiment.cpp"
g++ %FLAGS% %CORE% src\main.cpp src\console.cpp -o VirtualPet.exe
if errorlevel 1 exit /b 1
g++ %FLAGS% %CORE% tests\check.cpp -o Check.exe
if errorlevel 1 exit /b 1
echo Build complete.
exit /b 0
