/**
 * @file hal_timer.c
 * @brief Программный таймер с опросом из главного цикла.
 */
#include "hal_timer.h"

#ifdef _WIN32
#  include <windows.h>
#else
#  include <time.h>
#endif

static bool           g_initialized;
static bool           g_running;
static uint32_t       g_period_ms;
static uint32_t       g_accum_ms;
static uint32_t       g_tick_count;
static hal_timer_cb_t g_callback;
static void          *g_cb_context;

#ifdef _WIN32
static uint32_t hal_now_ms(void)
{
    return (uint32_t)GetTickCount();
}
#else
static uint32_t hal_now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000u);
}
#endif

static uint32_t g_last_ms;

pl_status_t hal_timer_init(void)
{
    g_initialized = false;
    g_running     = false;
    g_callback    = NULL;
    g_tick_count  = 0;
    g_last_ms     = hal_now_ms();
    g_initialized = true;
    return PL_OK;
}

void hal_timer_shutdown(void)
{
    g_running     = false;
    g_initialized = false;
    g_callback    = NULL;
}

pl_status_t hal_timer_register_callback(hal_timer_cb_t cb, void *context)
{
    if (!g_initialized || !cb)
        return PL_INVALID_PARAM;
    g_callback   = cb;
    g_cb_context = context;
    return PL_OK;
}

pl_status_t hal_timer_start(uint32_t period_ms)
{
    if (!g_initialized || period_ms == 0)
        return PL_INVALID_PARAM;
    g_period_ms = period_ms;
    g_accum_ms  = 0;
    g_running   = true;
    return PL_OK;
}

void hal_timer_stop(void)
{
    g_running = false;
}

uint32_t hal_timer_get_ticks(void)
{
    return g_tick_count;
}

void hal_timer_poll(void)
{
    if (!g_initialized || !g_running)
        return;

    uint32_t now = hal_now_ms();
    uint32_t delta = now - g_last_ms;
    g_last_ms = now;

    g_accum_ms += delta;
    while (g_accum_ms >= g_period_ms) {
        g_accum_ms -= g_period_ms;
        g_tick_count++;
        if (g_callback)
            g_callback(g_period_ms, g_cb_context);
    }
}
