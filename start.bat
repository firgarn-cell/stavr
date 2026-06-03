@echo off
title VPLD - Пульт управления линией
chcp 65001 >nul
cd /d "%~dp0"

set "PY="

if exist "%LocalAppData%\Programs\Python\Python312\python.exe" (
    set "PY=%LocalAppData%\Programs\Python\Python312\python.exe"
)
if not defined PY if exist "%LocalAppData%\Programs\Python\Python313\python.exe" (
    set "PY=%LocalAppData%\Programs\Python\Python313\python.exe"
)
if not defined PY if exist "%LocalAppData%\Programs\Python\Python311\python.exe" (
    set "PY=%LocalAppData%\Programs\Python\Python311\python.exe"
)
if not defined PY (
    where python >nul 2>&1 && for /f "delims=" %%P in ('where python ^| findstr /i "Programs\\Python"') do (
        if not defined PY set "PY=%%P"
    )
)
if not defined PY where py >nul 2>&1 && set "PY=py -3"
if not defined PY where python >nul 2>&1 && set "PY=python"

if not defined PY (
    echo [ОШИБКА] Python не найден.
    echo Установите Python 3.10+ с https://www.python.org/
    echo При установке отметьте "Add python.exe to PATH".
    pause
    exit /b 1
)

echo Python: %PY%
echo.

"%PY%" -c "import customtkinter" 2>nul
if errorlevel 1 (
    echo Первая установка библиотек...
    "%PY%" -m pip install -r "%~dp0python\requirements.txt"
    if errorlevel 1 (
        echo [ОШИБКА] Не удалось установить customtkinter.
        pause
        exit /b 1
    )
    echo.
)

echo Запуск VPLD GUI...
"%PY%" "%~dp0python\run_gui.py"
if errorlevel 1 (
    echo.
    echo [ОШИБКА] Приложение завершилось с кодом %ERRORLEVEL%
    pause
    exit /b 1
)

exit /b 0
