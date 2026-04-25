/**
 * @file main.c
 * @brief Entry point - initializes HAL, registers tasks, runs scheduler
 */
#include "hal.h"
#include "scheduler.h"
#include "app.h"
#include "log.h"
#include <stdio.h>

#define SIMULATION_CYCLES  200
#define TAG "MAIN"

static void print_banner(void) {
    printf("\n\033[1;36m"
    "+======================================================+\n"
    "|   Embedded Sensor Monitor - Firmware Simulation       |\n"
    "|   Cooperative RTOS | Ring Buffer | State Machine      |\n"
    "|   UART Protocol (CRC8) | Watchdog | HAL Abstraction   |\n"
    "+======================================================+\n"
    "\033[0m\n");
}

static void print_summary(void) {
    sched_stats_t       s = sched_get_stats();
    const app_context_t *a = app_get_context();

    printf("\n\033[1;36m"
    "+======================================================+\n"
    "|                 Simulation Summary                    |\n"
    "+------------------------------------------------------+\n");
    printf("|  Scheduler cycles  : %-10u                      |\n", s.total_cycles);
    printf("|  Tasks executed    : %-10u                      |\n", s.tasks_executed);
    printf("|  Idle cycles       : %-10u                      |\n", s.idle_cycles);
    printf("|  Sensor readings   : %-10u                      |\n", a->readings_count);
    printf("|  Alerts triggered  : %-10u                      |\n", a->alert_count);
    printf("|  Last temperature  : %-10u                      |\n", a->last_temp);
    printf("|  Last humidity     : %-10u                      |\n", a->last_humidity);
    printf(
    "+======================================================+\n"
    "\033[0m\n");
}

int main(void) {
    print_banner();

    /* ---- HAL bring-up ---- */
    hal_timer_init();
    log_init(LOG_DEBUG);

    LOG_I(TAG, "Initialising HAL peripherals...");
    hal_gpio_init();
    hal_adc_init();
    hal_uart_init(UART_BAUD_115200);
    hal_wdt_init(WDT_TIMEOUT_TICKS);

    hal_gpio_set_direction(GPIO_PIN_LED_STATUS, true);
    hal_gpio_set_direction(GPIO_PIN_LED_ALERT,  true);
    hal_gpio_set_direction(GPIO_PIN_BUTTON,     false);
    LOG_I(TAG, "HAL ready");

    /* ---- Application ---- */
    app_init();

    /* ---- Scheduler ---- */
    sched_init();
    sched_add_task("sensor",    task_sensor_read, NULL,  50, TASK_PRIORITY_HIGH);
    sched_add_task("monitor",   task_monitor,     NULL, 100, TASK_PRIORITY_HIGH);
    sched_add_task("comm",      task_comm,        NULL, 100, TASK_PRIORITY_MEDIUM);
    sched_add_task("watchdog",  task_watchdog,    NULL, 200, TASK_PRIORITY_CRITICAL);
    sched_add_task("heartbeat", task_heartbeat,   NULL, 500, TASK_PRIORITY_LOW);

    LOG_I(TAG, "Scheduler: %u tasks registered", sched_get_task_count());
    LOG_I(TAG, "Starting main loop (%d cycles)...\n", SIMULATION_CYCLES);

    /* ---- Main loop ---- */
    for (int i = 0; i < SIMULATION_CYCLES; i++)
        sched_run_cycle();

    /* ---- Done ---- */
    LOG_I(TAG, "Simulation finished");
    print_summary();

    return 0;
}
