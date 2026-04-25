/**
 * @file scheduler.c
 * @brief Cooperative task scheduler implementation
 *
 * Dispatches tasks in priority order (CRITICAL -> LOW).
 * Each cycle advances the simulated system clock by 10 ms.
 */
#include "scheduler.h"
#include "hal.h"
#include <string.h>

static sched_task_t tasks[SCHED_MAX_TASKS];
static uint8_t      task_count;
static sched_stats_t stats;

void sched_init(void) {
    memset(tasks, 0, sizeof(tasks));
    memset(&stats, 0, sizeof(stats));
    task_count = 0;
}

int8_t sched_add_task(const char *name, task_fn func, void *context,
                      uint32_t period_ms, task_priority_t priority) {
    if (!func || task_count >= SCHED_MAX_TASKS)
        return -1;

    sched_task_t *t = &tasks[task_count];
    t->name         = name;
    t->func         = func;
    t->context      = context;
    t->period_ms    = period_ms;
    t->last_run_ms  = 0;
    t->priority     = priority;
    t->enabled      = true;
    t->run_count    = 0;
    t->max_duration_ms = 0;

    return (int8_t)task_count++;
}

bool sched_enable_task(int8_t task_id) {
    if (task_id < 0 || task_id >= (int8_t)task_count) return false;
    tasks[task_id].enabled = true;
    return true;
}

bool sched_disable_task(int8_t task_id) {
    if (task_id < 0 || task_id >= (int8_t)task_count) return false;
    tasks[task_id].enabled = false;
    return true;
}

uint8_t sched_run_cycle(void) {
    uint32_t now     = hal_timer_get_tick_ms();
    uint8_t  executed = 0;

    /* Walk priorities high-to-low */
    for (int prio = TASK_PRIORITY_CRITICAL; prio >= TASK_PRIORITY_LOW; prio--) {
        for (uint8_t i = 0; i < task_count; i++) {
            sched_task_t *t = &tasks[i];

            if (!t->enabled)                          continue;
            if ((int)t->priority != prio)             continue;

            bool due = (t->period_ms == 0) ||
                       ((now - t->last_run_ms) >= t->period_ms);
            if (!due) continue;

            uint32_t t0 = hal_timer_get_tick_ms();
            t->func(t->context);
            uint32_t dur = hal_timer_get_tick_ms() - t0;

            t->last_run_ms = now;
            t->run_count++;
            if (dur > t->max_duration_ms) t->max_duration_ms = dur;

            executed++;
            stats.tasks_executed++;
        }
    }

    stats.total_cycles++;
    if (executed == 0) stats.idle_cycles++;

    /* Advance simulation clock */
    hal_timer_tick(10);

    return executed;
}

sched_stats_t sched_get_stats(void) {
    return stats;
}

uint8_t sched_get_task_count(void) {
    return task_count;
}
