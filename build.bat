@echo off
set CMAKE="C:\Program Files\CMake\bin\cmake.exe"
cd /d "%~dp0"

if not exist build (
    %CMAKE% -B build
)
%CMAKE% --build build --config Release
if %ERRORLEVEL% equ 0 (
    echo.
    echo Запуск: build\Release\vpld_demo.exe
    chcp 65001 >nul
    build\Release\vpld_demo.exe
)
