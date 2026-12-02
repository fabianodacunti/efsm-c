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

/**
 * @brief Guard that always enables its transition.
 * @param context Unused.
 * @param event   Unused.
 * @return `true`.
 */
static bool always(const void *context, const efsm_event_data_t *event)
{
    (void)context;
    (void)event;
    return true;
}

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

/** @brief A valid definition passes and the issue reports no problem. */
static void valid_definition_passes(void)
{
    const efsm_definition_t definition = EFSM_DEFINITION(states, transitions, state_a);
    efsm_validation_issue_t issue;

    CHECK(efsm_validate_definition(&definition, &issue) == efsm_result_ok);
    CHECK(issue.code == efsm_validation_none);
    CHECK(issue.index == SIZE_MAX);
    CHECK(issue.related_index == SIZE_MAX);
}

/** @brief A `NULL` definition is an invalid argument. */
static void null_definition_fails(void)
{
    efsm_validation_issue_t issue;

    CHECK(efsm_validate_definition(NULL, &issue) == efsm_result_invalid_argument);
    CHECK(issue.code == efsm_validation_invalid_argument);
}

/** @brief A definition without states is rejected. */
static void no_states_fails(void)
{
    efsm_definition_t definition = EFSM_DEFINITION(states, transitions, state_a);
    efsm_validation_issue_t issue;

    definition.state_count = 0u;
    CHECK(efsm_validate_definition(&definition, &issue) == efsm_result_invalid_definition);
    CHECK(issue.code == efsm_validation_no_states);
}

/** @brief A missing table is rejected; no transitions at all is fine. */
static void missing_table_fails(void)
{
    efsm_definition_t definition = EFSM_DEFINITION(states, transitions, state_a);
    efsm_validation_issue_t issue;

    definition.transitions = NULL;
    CHECK(efsm_validate_definition(&definition, &issue) == efsm_result_invalid_definition);
    CHECK(issue.code == efsm_validation_missing_table);

    definition.transition_count = 0u;
    CHECK(efsm_validate_definition(&definition, NULL) == efsm_result_ok);
}

/** @brief A repeated state identifier is reported with both indexes. */
static void duplicate_state_fails(void)
{
    static const efsm_state_def_t repeated[] = {
        {state_a, NULL, NULL},
        {state_b, NULL, NULL},
        {state_a, NULL, NULL},
    };
    const efsm_definition_t definition = {repeated, 3u, NULL, 0u, state_a};
    efsm_validation_issue_t issue;

    CHECK(efsm_validate_definition(&definition, &issue) == efsm_result_invalid_definition);
    CHECK(issue.code == efsm_validation_duplicate_state);
    CHECK(issue.index == 2u);
    CHECK(issue.related_index == 0u);
}

/** @brief An initial state that is not in the state table is rejected. */
static void unknown_initial_fails(void)
{
    const efsm_definition_t definition = EFSM_DEFINITION(states, transitions, 99u);
    efsm_validation_issue_t issue;

    CHECK(efsm_validate_definition(&definition, &issue) == efsm_result_invalid_definition);
    CHECK(issue.code == efsm_validation_initial_state_missing);
}

/** @brief A transition from an unknown state is reported with its index. */
static void unknown_source_fails(void)
{
    static const efsm_transition_def_t bad[] = {
        {state_a, event_go, NULL, state_b, NULL},
        {99u,     event_go, NULL, state_a, NULL},
    };
    const efsm_definition_t definition = EFSM_DEFINITION(states, bad, state_a);
    efsm_validation_issue_t issue;

    CHECK(efsm_validate_definition(&definition, &issue) == efsm_result_invalid_definition);
    CHECK(issue.code == efsm_validation_source_missing);
    CHECK(issue.index == 1u);
}

/** @brief A transition to an unknown state is rejected. */
static void unknown_target_fails(void)
{
    static const efsm_transition_def_t bad[] = {
        {state_a, event_go, NULL, 99u, NULL},
    };
    const efsm_definition_t definition = EFSM_DEFINITION(states, bad, state_a);
    efsm_validation_issue_t issue;

    CHECK(efsm_validate_definition(&definition, &issue) == efsm_result_invalid_definition);
    CHECK(issue.code == efsm_validation_target_missing);
    CHECK(issue.index == 0u);
}

/** @brief A transition hidden by an earlier unguarded one is rejected. */
static void hidden_transition_fails(void)
{
    static const efsm_transition_def_t bad[] = {
        {state_a, event_go, NULL,   state_b, NULL},
        {state_a, event_go, always, state_c, NULL},
    };
    const efsm_definition_t definition = EFSM_DEFINITION(states, bad, state_a);
    efsm_validation_issue_t issue;

    CHECK(efsm_validate_definition(&definition, &issue) == efsm_result_invalid_definition);
    CHECK(issue.code == efsm_validation_unreachable_transition);
    CHECK(issue.index == 1u);
    CHECK(issue.related_index == 0u);
}

/** @brief A guarded transition followed by an unguarded default is valid. */
static void guarded_then_default_passes(void)
{
    static const efsm_transition_def_t good[] = {
        {state_a, event_go, always, state_c, NULL},
        {state_a, event_go, NULL,   state_b, NULL},
    };
    const efsm_definition_t definition = EFSM_DEFINITION(states, good, state_a);

    CHECK(efsm_validate_definition(&definition, NULL) == efsm_result_ok);
}

/**
 * @brief Runs the definition tests.
 * @return `EXIT_SUCCESS` if every check passed, `EXIT_FAILURE` otherwise.
 */
int main(void)
{
    RUN_TEST(count_gives_elements);
    RUN_TEST(definition_fills_members);
    RUN_TEST(valid_definition_passes);
    RUN_TEST(null_definition_fails);
    RUN_TEST(no_states_fails);
    RUN_TEST(missing_table_fails);
    RUN_TEST(duplicate_state_fails);
    RUN_TEST(unknown_initial_fails);
    RUN_TEST(unknown_source_fails);
    RUN_TEST(unknown_target_fails);
    RUN_TEST(hidden_transition_fails);
    RUN_TEST(guarded_then_default_passes);
    return test_report();
}
