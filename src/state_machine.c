/**
 * @file state_machine.c
 * @brief Table-driven state machine engine with guard/action callbacks
 */
#include "state_machine.h"
#include <stddef.h>

bool sm_init(state_machine_t *sm,
             const sm_state_def_t *states, uint8_t num_states,
             const sm_transition_t *transitions, uint8_t num_transitions,
             sm_state_t initial_state, void *context) {

    if (!sm || !states || !transitions)        return false;
    if (initial_state >= num_states)            return false;
    if (num_states > SM_MAX_STATES)             return false;
    if (num_transitions > SM_MAX_TRANSITIONS)   return false;

    sm->states           = states;
    sm->num_states       = num_states;
    sm->transitions      = transitions;
    sm->num_transitions  = num_transitions;
    sm->current_state    = initial_state;
    sm->context          = context;
    sm->transition_count = 0;

    if (states[initial_state].on_enter)
        states[initial_state].on_enter(context);

    return true;
}

bool sm_process_event(state_machine_t *sm, sm_event_t event) {
    if (!sm) return false;

    for (uint8_t i = 0; i < sm->num_transitions; i++) {
        const sm_transition_t *t = &sm->transitions[i];

        if (t->from_state != sm->current_state) continue;
        if (t->event != event)                   continue;
        if (t->guard && !t->guard(sm->context))  continue;

        /* Exit current state */
        if (sm->states[sm->current_state].on_exit)
            sm->states[sm->current_state].on_exit(sm->context);

        /* Transition action */
        if (t->action)
            t->action(sm->context);

        /* Enter new state */
        sm->current_state = t->to_state;
        sm->transition_count++;

        if (sm->states[sm->current_state].on_enter)
            sm->states[sm->current_state].on_enter(sm->context);

        return true;
    }
    return false;
}

sm_state_t sm_get_state(const state_machine_t *sm) {
    return sm ? sm->current_state : 0;
}

const char *sm_get_state_name(const state_machine_t *sm) {
    if (!sm || sm->current_state >= sm->num_states) return "UNKNOWN";
    return sm->states[sm->current_state].name;
}
