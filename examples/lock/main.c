/**
 * @file main.c
 * @brief Electronic lock demo: runs a scenario and prints the events, the
 *        results and the platform operations.
 *
 * @details Scenario: a wrong code, the right code and the end of the open
 * time, then three wrong codes that block the keypad, a key ignored while
 * blocked and the end of the block.
 *
 * @author Fabiano D'Acunti
 */

#include <stdio.h>
#include <stdlib.h>

#include "lock.h"

/** @brief Prints energize_solenoid. */
static void energize_solenoid(void)
{
    printf("      platform: energize_solenoid\n");
}

/** @brief Prints release_solenoid. */
static void release_solenoid(void)
{
    printf("      platform: release_solenoid\n");
}

/**
 * @brief Prints start_timer.
 * @param seconds Timer duration.
 */
static void start_timer(uint16_t seconds)
{
    printf("      platform: start_timer(%u s)\n", (unsigned)seconds);
}

/** @brief Prints cancel_timer. */
static void cancel_timer(void)
{
    printf("      platform: cancel_timer\n");
}

/** @brief Prints show_blocked. */
static void show_blocked(void)
{
    printf("      platform: show_blocked\n");
}

/** @brief Prints hide_blocked. */
static void hide_blocked(void)
{
    printf("      platform: hide_blocked\n");
}

/** Platform that prints every operation. */
static const lock_platform_t console_platform = {
    energize_solenoid, release_solenoid, start_timer,
    cancel_timer,      show_blocked,     hide_blocked,
};

/**
 * @brief Returns a readable name for a lock state.
 * @param state State identifier.
 * @return The name.
 */
static const char *state_name(efsm_state_t state)
{
    switch (state)
    {
    case lock_state_locked:
        return "LOCKED";
    case lock_state_entering:
        return "ENTERING";
    case lock_state_unlocked:
        return "UNLOCKED";
    case lock_state_blocked:
        return "BLOCKED";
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
 * @brief Dispatches an event and prints it and the resulting state.
 * @param fsm   Lock instance.
 * @param event Event identifier.
 * @param name  Text printed for the event.
 * @param data  Payload, or `NULL`.
 * @param size  Payload size in bytes.
 */
static void send(efsm_t *fsm, lock_event_t event, const char *name, const void *data, size_t size)
{
    const efsm_event_data_t event_data = {(efsm_event_t)event, data, size};
    efsm_result_t result;
    efsm_state_t state = 0u;

    printf("%s\n", name);
    result = efsm_dispatch(fsm, &event_data);
    (void)efsm_get_state(fsm, &state);
    printf("  -> %s, state %s\n", result_name(result), state_name(state));
}

/**
 * @brief Types a code and presses enter.
 * @param fsm  Lock instance.
 * @param code LOCK_CODE_LENGTH digits.
 */
static void type_code(efsm_t *fsm, const lock_digit_t code[])
{
    static const char *const names[] = {"KEY 0", "KEY 1", "KEY 2", "KEY 3", "KEY 4",
                                        "KEY 5", "KEY 6", "KEY 7", "KEY 8", "KEY 9"};
    size_t i;

    for (i = 0u; i < LOCK_CODE_LENGTH; ++i)
    {
        send(fsm, lock_event_key, names[code[i]], &code[i], sizeof(code[i]));
    }
    send(fsm, lock_event_enter, "ENTER", NULL, 0u);
}

/**
 * @brief Runs the scenario.
 * @return `EXIT_SUCCESS`, or `EXIT_FAILURE` if an operation fails.
 */
int main(void)
{
    static const lock_digit_t secret[LOCK_CODE_LENGTH] = {1u, 9u, 8u, 7u};
    static const lock_digit_t wrong[LOCK_CODE_LENGTH] = {1u, 2u, 3u, 4u};
    efsm_t lock = {0};
    lock_context_t context = {0};
    efsm_state_t state = 0u;

    context.code = secret;
    context.platform = &console_platform;

    printf("init\n");
    if (efsm_init(&lock, &lock_definition, &context) != efsm_result_ok)
    {
        return EXIT_FAILURE;
    }
    (void)efsm_get_state(&lock, &state);
    printf("  -> ok, state %s\n", state_name(state));

    type_code(&lock, wrong);
    type_code(&lock, secret);
    send(&lock, lock_event_timeout, "TIMEOUT (open time over)", NULL, 0u);

    type_code(&lock, wrong);
    type_code(&lock, wrong);
    type_code(&lock, wrong);
    send(&lock, lock_event_key, "KEY 1 (keypad blocked)", &secret[0], sizeof(secret[0]));
    send(&lock, lock_event_timeout, "TIMEOUT (block time over)", NULL, 0u);

    printf("deinit\n");
    if (efsm_deinit(&lock) != efsm_result_ok)
    {
        return EXIT_FAILURE;
    }
    printf("  -> ok\n");
    return EXIT_SUCCESS;
}
