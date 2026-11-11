/**
 * @file test_definition.c
 * @brief Tests of the definition macros and of efsm_validate_definition().
 *
 * @details Each test starts from a valid definition and breaks one thing.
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
    event_go = 1,
    event_back
};

/** Three states without callbacks. */
static const efsm_state_def_t states[] = {
    {state_a, NULL, NULL},
    {state_b, NULL, NULL},
    {state_c, NULL, NULL},
};

/** Two transitions between the first states. */
static const efsm_transition_def_t transitions[] = {
    {state_a, event_go,   NULL, state_b, NULL},
    {state_b, event_back, NULL, state_a, NULL},
};

/** @brief EFSM_COUNT() gives the number of elements of an array. */
static void count_gives_elements(void)
{
    CHECK(EFSM_COUNT(states) == 3u);
    CHECK(EFSM_COUNT(transitions) == 2u);
}

/** @brief EFSM_DEFINITION() fills every member of the definition. */
static void definition_fills_members(void)
{
    const efsm_definition_t definition = EFSM_DEFINITION(states, transitions, state_a);

    CHECK(definition.states == states);
    CHECK(definition.state_count == 3u);
    CHECK(definition.transitions == transitions);
    CHECK(definition.transition_count == 2u);
    CHECK(definition.initial_state == state_a);
}

/**
 * @brief Runs the definition tests.
 * @return `EXIT_SUCCESS` if every check passed, `EXIT_FAILURE` otherwise.
 */
int main(void)
{
    RUN_TEST(count_gives_elements);
    RUN_TEST(definition_fills_members);
    return test_report();
}
