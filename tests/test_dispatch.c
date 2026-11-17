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
    event_pick,
    event_load,
    event_unused
};

/** Application context of the test machine. */
typedef struct
{
    int actions;  /**< Number of actions run. */
    bool go_left; /**< Read by the guard of event_pick. */
    int loaded;   /**< Value received by the last event_load. */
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

/**
 * @brief Guard of event_pick: true when the context asks to go left.
 * @param context Pointer to the test_context_t.
 * @param event   Unused.
 * @return test_context_t::go_left.
 */
static bool go_left(const void *context, const efsm_event_data_t *event)
{
    (void)event;
    return ((const test_context_t *)context)->go_left;
}

/**
 * @brief Action of event_load: stores the `int` carried by the event.
 * @param context Pointer to the test_context_t.
 * @param event   Event with an `int` payload.
 */
static void load(void *context, const efsm_event_data_t *event)
{
    if (event->data_size == sizeof(int))
    {
        ((test_context_t *)context)->loaded = *(const int *)event->data;
    }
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
    {state_a, event_pick, go_left, state_b, NULL},
    {state_a, event_pick, NULL,    state_c, NULL},
    {state_a, event_load, NULL,    state_b, load},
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

/** @brief The first enabled transition wins; the unguarded one is the default. */
static void guard_selects_transition(void)
{
    const efsm_event_data_t pick = {event_pick, NULL, 0u};
    efsm_t left = {0};
    efsm_t right = {0};
    test_context_t go = {0};
    test_context_t stay = {0};

    go.go_left = true;
    CHECK(efsm_init(&left, &definition, &go) == efsm_result_ok);
    CHECK(efsm_dispatch(&left, &pick) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&left, state_b));

    CHECK(efsm_init(&right, &definition, &stay) == efsm_result_ok);
    CHECK(efsm_dispatch(&right, &pick) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&right, state_c));
}

/** @brief The action receives the payload of the event. */
static void action_reads_payload(void)
{
    const int value = 42;
    const efsm_event_data_t loaded = {event_load, &value, sizeof(value)};
    efsm_t fsm = {0};
    test_context_t context = {0};

    CHECK(efsm_init(&fsm, &definition, &context) == efsm_result_ok);
    CHECK(efsm_dispatch(&fsm, &loaded) == efsm_result_transitioned);
    CHECK(context.loaded == 42);
}

/** @brief A size without data is an invalid argument. */
static void payload_without_data_fails(void)
{
    const efsm_event_data_t broken = {event_load, NULL, sizeof(int)};
    efsm_t fsm = {0};
    test_context_t context = {0};

    CHECK(efsm_init(&fsm, &definition, &context) == efsm_result_ok);
    CHECK(efsm_dispatch(&fsm, &broken) == efsm_result_invalid_argument);
    CHECK(efsm_is_in_state(&fsm, state_a));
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
    RUN_TEST(guard_selects_transition);
    RUN_TEST(action_reads_payload);
    RUN_TEST(payload_without_data_fails);
    return test_report();
}
