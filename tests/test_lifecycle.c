/**
 * @file test_lifecycle.c
 * @brief Tests of efsm_init(), the queries, efsm_reset() and efsm_deinit().
 *
 * @details A two-state machine without callbacks; the tests check the instance
 * only through the queries.
 *
 * @author Fabiano D'Acunti
 */

#include "efsm.h"

#include "test_check.h"

/** States of the test machine. */
enum
{
    state_off = 1,
    state_on
};

/** Events of the test machine. */
enum
{
    event_toggle = 1
};

/** Two states without callbacks. */
static const efsm_state_def_t states[] = {
    {state_off, NULL, NULL},
    {state_on,  NULL, NULL},
};

/** The toggle switches between the two states. */
static const efsm_transition_def_t transitions[] = {
    {state_off, event_toggle, NULL, state_on,  NULL},
    {state_on,  event_toggle, NULL, state_off, NULL},
};

/** Definition of the test machine. */
static const efsm_definition_t definition =
    EFSM_DEFINITION(states, transitions, state_off);

/** Toggle event, without payload. */
static const efsm_event_data_t toggle = {event_toggle, NULL, 0u};

/** @brief efsm_init() makes the initial state current. */
static void init_enters_initial_state(void)
{
    efsm_t fsm = {0};
    efsm_state_t state = 0u;

    CHECK(efsm_init(&fsm, &definition, NULL) == efsm_result_ok);
    CHECK(efsm_is_initialized(&fsm));
    CHECK(efsm_is_in_state(&fsm, state_off));
    CHECK(!efsm_is_in_state(&fsm, state_on));
    CHECK(efsm_get_state(&fsm, &state) == efsm_result_ok);
    CHECK(state == state_off);
}

/** @brief efsm_init() rejects `NULL` pointers. */
static void init_null_fails(void)
{
    efsm_t fsm = {0};

    CHECK(efsm_init(NULL, &definition, NULL) == efsm_result_invalid_argument);
    CHECK(efsm_init(&fsm, NULL, NULL) == efsm_result_invalid_argument);
    CHECK(!efsm_is_initialized(&fsm));
}

/** @brief efsm_init() rejects an invalid definition. */
static void init_bad_definition_fails(void)
{
    const efsm_definition_t bad = EFSM_DEFINITION(states, transitions, 99u);
    efsm_t fsm = {0};

    CHECK(efsm_init(&fsm, &bad, NULL) == efsm_result_invalid_definition);
    CHECK(!efsm_is_initialized(&fsm));
}

/** @brief A second efsm_init() fails and keeps the instance. */
static void init_twice_fails(void)
{
    efsm_t fsm = {0};

    CHECK(efsm_init(&fsm, &definition, NULL) == efsm_result_ok);
    CHECK(efsm_init(&fsm, &definition, NULL) == efsm_result_already_initialized);
    CHECK(efsm_is_in_state(&fsm, state_off));
}

/** @brief The queries report an uninitialized or `NULL` instance. */
static void queries_without_instance(void)
{
    efsm_t fsm = {0};
    efsm_state_t state = 7u;

    CHECK(efsm_get_state(&fsm, &state) == efsm_result_not_initialized);
    CHECK(state == 7u);
    CHECK(efsm_get_state(NULL, &state) == efsm_result_invalid_argument);
    CHECK(efsm_get_state(&fsm, NULL) == efsm_result_invalid_argument);
    CHECK(!efsm_is_initialized(&fsm));
    CHECK(!efsm_is_initialized(NULL));
    CHECK(!efsm_is_in_state(NULL, state_off));
}

/** @brief efsm_reset() returns to the initial state. */
static void reset_returns_to_initial(void)
{
    efsm_t fsm = {0};

    CHECK(efsm_init(&fsm, &definition, NULL) == efsm_result_ok);
    CHECK(efsm_dispatch(&fsm, &toggle) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, state_on));
    CHECK(efsm_reset(&fsm) == efsm_result_ok);
    CHECK(efsm_is_in_state(&fsm, state_off));
}

/** @brief efsm_deinit() ends the instance, which can be initialized again. */
static void deinit_allows_new_init(void)
{
    efsm_t fsm = {0};

    CHECK(efsm_init(&fsm, &definition, NULL) == efsm_result_ok);
    CHECK(efsm_deinit(&fsm) == efsm_result_ok);
    CHECK(!efsm_is_initialized(&fsm));
    CHECK(efsm_init(&fsm, &definition, NULL) == efsm_result_ok);
}

/** @brief efsm_reset() and efsm_deinit() need an initialized instance. */
static void reset_and_deinit_need_init(void)
{
    efsm_t fsm = {0};

    CHECK(efsm_reset(NULL) == efsm_result_invalid_argument);
    CHECK(efsm_deinit(NULL) == efsm_result_invalid_argument);
    CHECK(efsm_reset(&fsm) == efsm_result_not_initialized);
    CHECK(efsm_deinit(&fsm) == efsm_result_not_initialized);
}

/**
 * @brief Runs the lifecycle tests.
 * @return `EXIT_SUCCESS` if every check passed, `EXIT_FAILURE` otherwise.
 */
int main(void)
{
    RUN_TEST(init_enters_initial_state);
    RUN_TEST(init_null_fails);
    RUN_TEST(init_bad_definition_fails);
    RUN_TEST(init_twice_fails);
    RUN_TEST(queries_without_instance);
    RUN_TEST(reset_returns_to_initial);
    RUN_TEST(deinit_allows_new_init);
    RUN_TEST(reset_and_deinit_need_init);
    return test_report();
}
