@echo off
REM Сборка без CMake (MinGW gcc)
set INC=-Iinclude
set SRC=src\hal\hal_gpio.c src\hal\hal_timer.c ^
 src\drivers\drv_device.c src\drivers\drv_conveyor.c ^
 src\drivers\drv_sensor.c src\drivers\drv_actuator.c ^
 src\core\pl_system.c src\core\io_dispatch.c src\core\line_controller.c ^
 src\protocol\modbus_slave.c src\app\main.c

if not exist build mkdir build
gcc -std=c11 -Wall -Wextra %INC% -o build\vpld_demo.exe %SRC%
if %ERRORLEVEL% equ 0 (
    echo OK: build\vpld_demo.exe
) else (
    echo Ошибка: установите MinGW-w64 и добавьте gcc в PATH
)
