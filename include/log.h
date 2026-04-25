/**
 * @file log.h
 * @brief Lightweight logging with severity levels and module tags
 */
#ifndef LOG_H
#define LOG_H

#include <stdint.h>

typedef enum {
    LOG_DEBUG = 0,
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR
} log_level_t;

void log_init(log_level_t min_level);
void log_set_level(log_level_t min_level);
void log_write(log_level_t level, const char *module, const char *fmt, ...);

#define LOG_D(mod, ...) log_write(LOG_DEBUG, mod, __VA_ARGS__)
#define LOG_I(mod, ...) log_write(LOG_INFO,  mod, __VA_ARGS__)
#define LOG_W(mod, ...) log_write(LOG_WARN,  mod, __VA_ARGS__)
#define LOG_E(mod, ...) log_write(LOG_ERROR, mod, __VA_ARGS__)

#endif /* LOG_H */
