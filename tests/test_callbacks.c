/**
 * @file test_callbacks.c
 * @brief Tests of the `entry` and `exit` callbacks and of their order.
 *
 * @details Every callback appends its name to a log in the context, so a test
 * compares the log with the expected sequence.
 *
 * @author Fabiano D'Acunti
 */

#include <string.h>

#include "efsm.h"

#include "test_check.h"

/** States of the test machine. */
enum
{
    state_a = 1,
    state_b
};

/** Events of the test machine. */
enum
{
    event_go = 1,
    event_stay,
    event_back
};

/** Application context: the log of the callbacks. */
typedef struct
{
    char log[64];                         /**< Names of the callbacks, separated by spaces. */
    const efsm_event_data_t *last_event;  /**< Event received by the last callback. */
} test_context_t;

/**
 * @brief Appends a name to the log and records the event.
 * @param context Pointer to the test_context_t.
 * @param name    Name of the callback.
 * @param event   Event received by the callback.
 */
static void record(void *context, const char *name, const efsm_event_data_t *event)
{
    test_context_t *test = (test_context_t *)context;

    strcat(test->log, name);
    strcat(test->log, " ");
    test->last_event = event;
}

/** @brief Entry of A. @param context Context. @param event Event. */
static void entry_a(void *context, const efsm_event_data_t *event)
{
    record(context, "entry_a", event);
}

/** @brief Exit of A. @param context Context. @param event Event. */
static void exit_a(void *context, const efsm_event_data_t *event)
{
    record(context, "exit_a", event);
}

/** @brief Entry of B. @param context Context. @param event Event. */
static void entry_b(void *context, const efsm_event_data_t *event)
{
    record(context, "entry_b", event);
}

/** @brief Exit of B. @param context Context. @param event Event. */
static void exit_b(void *context, const efsm_event_data_t *event)
{
    record(context, "exit_b", event);
}

/** @brief Transition action. @param context Context. @param event Event. */
static void action(void *context, const efsm_event_data_t *event)
{
    record(context, "action", event);
}

/** Both states have `entry` and `exit`. */
static const efsm_state_def_t states[] = {
    {state_a, entry_a, exit_a},
    {state_b, entry_b, exit_b},
};

/** Transitions between A and B, all with an action. */
static const efsm_transition_def_t transitions[] = {
    {state_a, event_go,   NULL, state_b, action},
    {state_a, event_stay, NULL, state_a, action},
    {state_b, event_back, NULL, state_a, action},
};

/** Definition of the test machine. */
static const efsm_definition_t definition = EFSM_DEFINITION(states, transitions, state_a);

/** event_go, without payload. */
static const efsm_event_data_t go = {event_go, NULL, 0u};

/** @brief efsm_init() runs the `entry` of the initial state with no event. */
static void init_runs_entry(void)
{
    efsm_t fsm = {0};
    test_context_t context = {"", &go};

    CHECK(efsm_init(&fsm, &definition, &context) == efsm_result_ok);
    CHECK(strcmp(context.log, "entry_a ") == 0);
    CHECK(context.last_event == NULL);
}

/** @brief A transition runs `exit`, action and `entry`, in this order. */
static void transition_order(void)
{
    efsm_t fsm = {0};
    test_context_t context = {"", NULL};

    CHECK(efsm_init(&fsm, &definition, &context) == efsm_result_ok);
    context.log[0] = '\0';
    CHECK(efsm_dispatch(&fsm, &go) == efsm_result_transitioned);
    CHECK(strcmp(context.log, "exit_a action entry_b ") == 0);
    CHECK(context.last_event == &go);
}

/** @brief efsm_reset() runs `exit` and the initial `entry`, with no event. */
static void reset_runs_exit_and_entry(void)
{
    efsm_t fsm = {0};
    test_context_t context = {"", NULL};

    CHECK(efsm_init(&fsm, &definition, &context) == efsm_result_ok);
    CHECK(efsm_dispatch(&fsm, &go) == efsm_result_transitioned);
    context.log[0] = '\0';
    CHECK(efsm_reset(&fsm) == efsm_result_ok);
    CHECK(strcmp(context.log, "exit_b entry_a ") == 0);
    CHECK(context.last_event == NULL);
}

/** @brief efsm_deinit() runs the `exit` of the current state. */
static void deinit_runs_exit(void)
{
    efsm_t fsm = {0};
    test_context_t context = {"", NULL};

    CHECK(efsm_init(&fsm, &definition, &context) == efsm_result_ok);
    context.log[0] = '\0';
    CHECK(efsm_deinit(&fsm) == efsm_result_ok);
    CHECK(strcmp(context.log, "exit_a ") == 0);
}

/** @brief An internal transition runs only its action. */
static void internal_skips_exit(void)
{
    const efsm_event_data_t stay = {event_stay, NULL, 0u};
    efsm_t fsm = {0};
    test_context_t context = {"", NULL};

    CHECK(efsm_init(&fsm, &definition, &context) == efsm_result_ok);
    context.log[0] = '\0';
    CHECK(efsm_dispatch(&fsm, &stay) == efsm_result_transitioned);
    CHECK(strcmp(context.log, "action ") == 0);
    CHECK(efsm_is_in_state(&fsm, state_a));
}

/**
 * @brief Runs the callback tests.
 * @return `EXIT_SUCCESS` if every check passed, `EXIT_FAILURE` otherwise.
 */
int main(void)
{
    RUN_TEST(init_runs_entry);
    RUN_TEST(transition_order);
    RUN_TEST(reset_runs_exit_and_entry);
    RUN_TEST(deinit_runs_exit);
    RUN_TEST(internal_skips_exit);
    return test_report();
}
