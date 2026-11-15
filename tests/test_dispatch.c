/**
 * @file test_dispatch.c
 * @brief Tests of efsm_dispatch(): transitions, actions, guards and payload.
 *
 * @details The action of the test machine counts its calls in the context, so a
 * test sees whether a transition ran.
 *
 * @author Fabiano D'Acunti
 */

#include "efsm.h"

#include "test_check.h"

/** States of the test machine. */
enum
{
    state_a = 1,
    state_b,
    state_c
};

/** Events of the test machine. */
enum
{
    event_next = 1,
    event_unused
};

/** Application context of the test machine. */
typedef struct
{
    int actions;  /**< Number of actions run. */
} test_context_t;

/**
 * @brief Action that counts its calls.
 * @param context Pointer to the test_context_t.
 * @param event   Unused.
 */
static void count(void *context, const efsm_event_data_t *event)
{
    (void)event;
    ((test_context_t *)context)->actions++;
}

/** Three states without callbacks. */
static const efsm_state_def_t states[] = {
    {state_a, NULL, NULL},
    {state_b, NULL, NULL},
    {state_c, NULL, NULL},
};

/** event_next goes around A, B, C. */
static const efsm_transition_def_t transitions[] = {
    {state_a, event_next, NULL,    state_b, count},
    {state_b, event_next, NULL,    state_c, count},
    {state_c, event_next, NULL,    state_a, NULL},
};

/** Definition of the test machine. */
static const efsm_definition_t definition = EFSM_DEFINITION(states, transitions, state_a);

/** event_next, without payload. */
static const efsm_event_data_t next = {event_next, NULL, 0u};

/** @brief A transition runs its action and changes the state. */
static void dispatch_changes_state(void)
{
    efsm_t fsm = {0};
    test_context_t context = {0};

    CHECK(efsm_init(&fsm, &definition, &context) == efsm_result_ok);
    CHECK(efsm_dispatch(&fsm, &next) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, state_b));
    CHECK(context.actions == 1);
    CHECK(efsm_dispatch(&fsm, &next) == efsm_result_transitioned);
    CHECK(efsm_dispatch(&fsm, &next) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, state_a));
    CHECK(context.actions == 2);
}

/** @brief An event without a transition is ignored; this is not an error. */
static void unknown_event_is_ignored(void)
{
    const efsm_event_data_t unused = {event_unused, NULL, 0u};
    efsm_t fsm = {0};
    test_context_t context = {0};

    CHECK(efsm_init(&fsm, &definition, &context) == efsm_result_ok);
    CHECK(efsm_dispatch(&fsm, &unused) == efsm_result_no_transition);
    CHECK(efsm_is_in_state(&fsm, state_a));
    CHECK(context.actions == 0);
}

/** @brief efsm_dispatch() rejects bad arguments and an uninitialized instance. */
static void dispatch_errors(void)
{
    efsm_t fsm = {0};

    CHECK(efsm_dispatch(NULL, &next) == efsm_result_invalid_argument);
    CHECK(efsm_dispatch(&fsm, NULL) == efsm_result_invalid_argument);
    CHECK(efsm_dispatch(&fsm, &next) == efsm_result_not_initialized);
}

/**
 * @brief Runs the dispatch tests.
 * @return `EXIT_SUCCESS` if every check passed, `EXIT_FAILURE` otherwise.
 */
int main(void)
{
    RUN_TEST(dispatch_changes_state);
    RUN_TEST(unknown_event_is_ignored);
    RUN_TEST(dispatch_errors);
    return test_report();
}
