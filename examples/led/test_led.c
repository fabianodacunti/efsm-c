/**
 * @file test_led.c
 * @brief Tests of the LED example.
 *
 * @details Each test initializes its own LED and checks the state and the
 * context.
 *
 * @author Fabiano D'Acunti
 */

#include "led.h"

#include "test_check.h"

/** Button event, without payload. */
static const efsm_event_data_t button = {led_event_button_pressed, NULL, 0u};

/**
 * @brief Initializes an LED with its context.
 * @param fsm     Zero-initialized instance.
 * @param context Context to prepare.
 */
static void start(efsm_t *fsm, led_context_t *context)
{
    context->light_on = true; /* the initial entry must switch it off */
    CHECK(efsm_init(fsm, &led_definition, context) == efsm_result_ok);
}

/**
 * @brief Verifies that the definition of the LED is valid.
 */
static void led_definition_is_valid(void)
{
    efsm_validation_issue_t issue;

    CHECK(efsm_validate_definition(&led_definition, &issue) == efsm_result_ok);
    CHECK(issue.code == efsm_validation_none);
}

/**
 * @brief Verifies that the LED starts off, with the light switched off by
 *        the initial entry.
 */
static void led_starts_off(void)
{
    efsm_t fsm = {0};
    led_context_t context;

    start(&fsm, &context);
    CHECK(efsm_is_in_state(&fsm, led_state_off));
    CHECK(!context.light_on);
}

/**
 * @brief Verifies that the button toggles the LED and the light.
 */
static void button_toggles_led(void)
{
    efsm_t fsm = {0};
    led_context_t context;

    start(&fsm, &context);
    CHECK(efsm_dispatch(&fsm, &button) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, led_state_on));
    CHECK(context.light_on);
    CHECK(efsm_dispatch(&fsm, &button) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, led_state_off));
    CHECK(!context.light_on);
}

/**
 * @brief Runs the LED tests.
 * @return `EXIT_SUCCESS` if every check passed, `EXIT_FAILURE` otherwise.
 */
int main(void)
{
    RUN_TEST(led_definition_is_valid);
    RUN_TEST(led_starts_off);
    RUN_TEST(button_toggles_led);
    return test_report();
}
