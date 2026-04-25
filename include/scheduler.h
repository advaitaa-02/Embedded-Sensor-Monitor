/**
 * @file scheduler.h
 * @brief Cooperative round-robin task scheduler with priorities
 *
 * Mimics a real-time cooperative scheduler found in bare-metal
 * and simple RTOS firmware. Tasks are dispatched by priority,
 * each running to completion before yielding.
 */
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>
#include <stdbool.h>

#define SCHED_MAX_TASKS  16

typedef enum {
    TASK_PRIORITY_LOW = 0,
    TASK_PRIORITY_MEDIUM,
    TASK_PRIORITY_HIGH,
    TASK_PRIORITY_CRITICAL
} task_priority_t;

typedef void (*task_fn)(void *context);

typedef struct {
    const char      *name;
    task_fn          func;
    void            *context;
    uint32_t         period_ms;
    uint32_t         last_run_ms;
    task_priority_t  priority;
    bool             enabled;
    uint32_t         run_count;
    uint32_t         max_duration_ms;
} sched_task_t;

typedef struct {
    uint32_t total_cycles;
    uint32_t idle_cycles;
    uint32_t tasks_executed;
} sched_stats_t;

void          sched_init(void);
int8_t        sched_add_task(const char *name, task_fn func, void *context,
                             uint32_t period_ms, task_priority_t priority);
bool          sched_enable_task(int8_t task_id);
bool          sched_disable_task(int8_t task_id);
uint8_t       sched_run_cycle(void);
sched_stats_t sched_get_stats(void);
uint8_t       sched_get_task_count(void);

#endif /* SCHEDULER_H */
