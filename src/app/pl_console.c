/**
 * @file pl_console.c
 * @brief Кодировка консоли Windows для UTF-8.
 */
#include "pl_console.h"

#ifdef _WIN32
#  include <windows.h>
#  include <locale.h>
#  include <stdio.h>
#endif

void pl_console_init(void)
{
#ifdef _WIN32
    /* UTF-8 для cmd, PowerShell и встроенного терминала IDE. */
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    setlocale(LC_ALL, ".UTF-8");

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(hOut, &mode))
            (void)SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }

    /* Сброс буфера stdio после смены кодовой страницы. */
    (void)fflush(stdout);
    (void)fflush(stderr);
#endif
}
