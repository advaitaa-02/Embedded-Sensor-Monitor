/**
 * @file log.c
 * @brief Timestamped, colour-coded logging to stdout
 */
#include "log.h"
#include "hal.h"
#include <stdio.h>
#include <stdarg.h>

static log_level_t current_level = LOG_INFO;

static const char *level_tag[]   = { "DBG", "INF", "WRN", "ERR" };
static const char *level_color[] = {
    "\033[36m",     /* cyan   */
    "\033[32m",     /* green  */
    "\033[33m",     /* yellow */
    "\033[31m"      /* red    */
};

void log_init(log_level_t min_level)  { current_level = min_level; }
void log_set_level(log_level_t min_level) { current_level = min_level; }

void log_write(log_level_t level, const char *module,
               const char *fmt, ...) {
    if (level < current_level) return;

    uint32_t tick = hal_timer_get_tick_ms();

    printf("%s[%6u][%s][%-8s] ",
           level_color[level], tick, level_tag[level], module);

    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);

    printf("\033[0m\n");
}
