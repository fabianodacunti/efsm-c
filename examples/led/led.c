/**
 * @file led.c
 * @brief State and transition tables of the LED example.
 *
 * @details The entry callback of each state switches the light; the button
 * moves the machine between the two states.
 *
 * @author Fabiano D'Acunti
 */

#include "led.h"

/**
 * @brief Entry of `led_state_off`: switches the light off.
 * @param context Pointer to the led_context_t.
 * @param event   Unused; `NULL` during efsm_init() and efsm_reset().
 */
static void switch_off(void *context, const efsm_event_data_t *event)
{
    led_context_t *led = (led_context_t *)context;

    (void)event;
    led->light_on = false;
}

/**
 * @brief Entry of `led_state_on`: switches the light on.
 * @param context Pointer to the led_context_t.
 * @param event   Unused.
 */
static void switch_on(void *context, const efsm_event_data_t *event)
{
    led_context_t *led = (led_context_t *)context;

    (void)event;
    led->light_on = true;
}

/** States of the LED. */
static const efsm_state_def_t led_states[] = {
    /* Columns: state, entry, exit. */
    {led_state_off, switch_off, NULL},
    {led_state_on,  switch_on,  NULL},
};

/** Transitions of the LED. */
static const efsm_transition_def_t led_transitions[] = {
    /* Columns: source, event, guard, target, action. */
    {led_state_off, led_event_button_pressed, NULL, led_state_on,  NULL},
    {led_state_on,  led_event_button_pressed, NULL, led_state_off, NULL},
};

/** Definition of the LED machine, declared in led.h. */
const efsm_definition_t led_definition =
    EFSM_DEFINITION(led_states, led_transitions, led_state_off);
