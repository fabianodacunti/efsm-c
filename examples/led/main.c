/**
 * @file main.c
 * @brief LED demo: presses the button a few times and prints the state and
 *        the light after each press.
 *
 * @details Each line shows the event, the result of efsm_dispatch(), the state
 * and the light.
 *
 * @author Fabiano D'Acunti
 */

#include <stdio.h>
#include <stdlib.h>

#include "led.h"

/**
 * @brief Returns a readable name for an LED state.
 * @param state State identifier.
 * @return The name, or "?" for an unknown identifier.
 */
static const char *state_name(efsm_state_t state)
{
    switch (state)
    {
    case led_state_off:
        return "OFF";
    case led_state_on:
        return "ON";
    default:
        return "?";
    }
}

/**
 * @brief Returns a readable name for a result.
 * @param result Result of a library function.
 * @return The name.
 */
static const char *result_name(efsm_result_t result)
{
    switch (result)
    {
    case efsm_result_ok:
        return "ok";
    case efsm_result_transitioned:
        return "transitioned";
    case efsm_result_no_transition:
        return "no transition";
    default:
        return "error";
    }
}

/**
 * @brief Dispatches an event and prints the result, the state and the light.
 * @param fsm     LED instance.
 * @param context LED context.
 * @param event   Event identifier.
 * @param name    Event name to print.
 */
static void send(efsm_t *fsm, const led_context_t *context, led_event_t event, const char *name)
{
    const efsm_event_data_t data = {(efsm_event_t)event, NULL, 0u};
    efsm_result_t result = efsm_dispatch(fsm, &data);
    efsm_state_t state = 0u;

    (void)efsm_get_state(fsm, &state);
    printf("%-16s -> %-13s state %-3s light %s\n", name, result_name(result), state_name(state),
           context->light_on ? "on" : "off");
}

/**
 * @brief Runs the demo.
 * @return `EXIT_SUCCESS`, or `EXIT_FAILURE` if the LED cannot be initialized.
 */
int main(void)
{
    efsm_t led = {0};
    led_context_t context = {0};
    efsm_state_t state = 0u;

    if (efsm_init(&led, &led_definition, &context) != efsm_result_ok)
    {
        return EXIT_FAILURE;
    }
    (void)efsm_get_state(&led, &state);
    printf("%-16s -> %-13s state %-3s light %s\n", "init", "ok", state_name(state),
           context.light_on ? "on" : "off");

    send(&led, &context, led_event_button_pressed, "BUTTON_PRESSED");
    send(&led, &context, led_event_button_pressed, "BUTTON_PRESSED");
    send(&led, &context, led_event_button_pressed, "BUTTON_PRESSED");

    return (efsm_deinit(&led) == efsm_result_ok) ? EXIT_SUCCESS : EXIT_FAILURE;
}
