/**
 * @file app.h
 * @brief Application layer - sensor monitor tasks and system states
 */
#ifndef APP_H
#define APP_H

#include <stdint.h>
#include <stdbool.h>

/* System state machine states */
#define SYS_STATE_INIT        0
#define SYS_STATE_IDLE        1
#define SYS_STATE_MONITORING  2
#define SYS_STATE_ALERT       3
#define SYS_STATE_FAULT       4

/* System events */
#define SYS_EVT_INIT_DONE    0
#define SYS_EVT_START        1
#define SYS_EVT_THRESHOLD    2
#define SYS_EVT_CLEAR        3
#define SYS_EVT_FAULT        4
#define SYS_EVT_RESET        5

/* Sensor thresholds (12-bit ADC scale, 0-4095) */
#define TEMP_THRESHOLD_HIGH   3200  /* ~78 C scaled */
#define TEMP_THRESHOLD_LOW    2800
#define HUMIDITY_THRESHOLD    3000

typedef struct {
    uint16_t temperature;
    uint16_t humidity;
    uint32_t timestamp_ms;
} sensor_reading_t;

typedef struct {
    uint32_t alert_count;
    uint32_t readings_count;
    uint16_t last_temp;
    uint16_t last_humidity;
    bool     threshold_exceeded;
} app_context_t;

void app_init(void);
void task_sensor_read(void *ctx);
void task_monitor(void *ctx);
void task_comm(void *ctx);
void task_watchdog(void *ctx);
void task_heartbeat(void *ctx);
const app_context_t *app_get_context(void);

#endif /* APP_H */
