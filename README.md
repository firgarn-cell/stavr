# VPLD — Virtual Production Line Drivers

Учебный программный комплекс для дипломной работы по теме **«Системное программирование драйверов оборудования для производственных линий»**.

## Графический пульт (Python) — рекомендуется

Окно не закрывается само, кириллица отображается корректно, есть пульт управления и Modbus-инструменты.

```powershell
cd c:\Stavr
.\start.bat
```

(или `run_gui.bat` — то же самое)

Или вручную:

```powershell
pip install -r python\requirements.txt
python python\run_gui.py
```

**Возможности GUI:** старт/стоп/E-STOP, скорость конвейера, датчики, привод, авто-цикл детали, регистры Modbus, HEX-кадры, журнал, экспорт JSON.

---

## Состав (C, консоль)

| Модуль | Назначение |
|--------|------------|
| `hal_gpio`, `hal_timer` | Аппаратно-независимый слой (GPIO, таймер) |
| `drv_conveyor`, `drv_sensor`, `drv_actuator` | Драйверы устройств линии |
| `io_dispatch` | Диспетчер IOCTL (модель `DeviceIoControl`) |
| `line_controller` | Автомат управления линией |
| `modbus_slave` | Промышленный протокол Modbus RTU |
| `vpld_demo` | Демонстрационное консольное приложение |

Полная **справка для написания диплома** — в файле [`docs/SPRAVKA.md`](docs/SPRAVKA.md).

## Сборка (Windows)

Если `cmake` не в PATH, используйте полный путь или `build.bat`:

```powershell
cd c:\Stavr
.\build.bat
```

Вручную (Visual Studio 2022):

```powershell
& "C:\Program Files\CMake\bin\cmake.exe" -B build
& "C:\Program Files\CMake\bin\cmake.exe" --build build --config Release
.\build\Release\vpld_demo.exe
```

Либо с MinGW:

```powershell
cmake -B build -G "MinGW Makefiles"
cmake --build build
.\build\vpld_demo.exe
```

## Сборка (Linux)

```bash
cmake -B build && cmake --build build
./build/vpld_demo
```

## Лицензия

Учебный проект — свободное использование в рамках дипломной работы.
