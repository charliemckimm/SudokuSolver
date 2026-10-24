@echo off
setlocal

cd /d "%~dp0"
if errorlevel 1 exit /b %errorlevel%

g++ -std=c++14 -Wall -Wextra -pedantic main.cpp puzzle.cpp solver_algorithms.cpp -o main.exe
if errorlevel 1 exit /b %errorlevel%

echo Build succeeded: main.exe

main.exe
if errorlevel 1 exit /b %errorlevel%