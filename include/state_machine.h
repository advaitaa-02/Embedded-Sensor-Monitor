/**
 * @file state_machine.h
 * @brief Table-driven hierarchical state machine engine
 *
 * Supports guard conditions, entry/exit actions, and
 * transition actions. Commonly used in firmware for
 * managing device modes and protocol states.
 */
#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <stdint.h>
#include <stdbool.h>

#define SM_MAX_STATES       8
#define SM_MAX_TRANSITIONS  32

typedef uint8_t sm_state_t;
typedef uint8_t sm_event_t;

typedef void (*sm_action_fn)(void *context);
typedef bool (*sm_guard_fn)(void *context);

typedef struct {
    sm_state_t   from_state;
    sm_event_t   event;
    sm_state_t   to_state;
    sm_guard_fn  guard;     /* NULL = always allow */
    sm_action_fn action;    /* NULL = no action    */
} sm_transition_t;

typedef struct {
    sm_action_fn on_enter;
    sm_action_fn on_exit;
    const char  *name;
} sm_state_def_t;

typedef struct {
    sm_state_t              current_state;
    const sm_state_def_t   *states;
    uint8_t                 num_states;
    const sm_transition_t  *transitions;
    uint8_t                 num_transitions;
    void                   *context;
    uint32_t                transition_count;
} state_machine_t;

bool        sm_init(state_machine_t *sm,
                    const sm_state_def_t *states, uint8_t num_states,
                    const sm_transition_t *transitions, uint8_t num_transitions,
                    sm_state_t initial_state, void *context);
bool        sm_process_event(state_machine_t *sm, sm_event_t event);
sm_state_t  sm_get_state(const state_machine_t *sm);
const char *sm_get_state_name(const state_machine_t *sm);

#endif /* STATE_MACHINE_H */
