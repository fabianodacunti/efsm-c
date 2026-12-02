/**
 * @file test_busy.c
 * @brief Tests of calls made from the callbacks of the same instance.
 *
 * @details The action of the test machine calls the library on its own
 * instance, through a pointer kept in the context, and records the results.
 *
 * @author Fabiano D'Acunti
 */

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
    event_go = 1
};

/** Application context: the instance and what the action saw. */
typedef struct
{
    efsm_t *machine;            /**< Instance called by the action. */
    efsm_result_t dispatch;     /**< Result of efsm_dispatch() in the action. */
    efsm_result_t null_event;   /**< Result of efsm_dispatch() with a `NULL` event. */
    efsm_result_t init;         /**< Result of efsm_init() in the action. */
    efsm_result_t reset;        /**< Result of efsm_reset() in the action. */
    efsm_result_t deinit;       /**< Result of efsm_deinit() in the action. */
    efsm_result_t get_state;    /**< Result of efsm_get_state() in the action. */
    efsm_state_t state;         /**< State read by the action. */
    bool processing;            /**< efsm_is_processing() in the action. */
} test_context_t;

/** Definition used by the test machine, declared below. */
static const efsm_definition_t definition;

/** event_go, without payload. */
static const efsm_event_data_t go = {event_go, NULL, 0u};

/**
 * @brief Action of event_go: calls the library on its own instance.
 * @param context Pointer to the test_context_t.
 * @param event   Unused.
 */
static void call_library(void *context, const efsm_event_data_t *event)
{
    test_context_t *test = (test_context_t *)context;

    (void)event;
    test->dispatch = efsm_dispatch(test->machine, &go);
    test->null_event = efsm_dispatch(test->machine, NULL);
    test->init = efsm_init(test->machine, &definition, test);
    test->reset = efsm_reset(test->machine);
    test->deinit = efsm_deinit(test->machine);
    test->get_state = efsm_get_state(test->machine, &test->state);
    test->processing = efsm_is_processing(test->machine);
}

/** Two states without callbacks. */
static const efsm_state_def_t states[] = {
    {state_a, NULL, NULL},
    {state_b, NULL, NULL},
};

/** event_go goes from A to B and calls the library. */
static const efsm_transition_def_t transitions[] = {
    {state_a, event_go, NULL, state_b, call_library},
};

/** Definition of the test machine. */
static const efsm_definition_t definition = EFSM_DEFINITION(states, transitions, state_a);

/** @brief Calls that change the instance return busy inside a callback. */
static void changes_are_busy(void)
{
    efsm_t fsm = {0};
    test_context_t context = {0};

    context.machine = &fsm;
    CHECK(efsm_init(&fsm, &definition, &context) == efsm_result_ok);
    CHECK(efsm_dispatch(&fsm, &go) == efsm_result_transitioned);
    CHECK(context.dispatch == efsm_result_busy);
    CHECK(context.init == efsm_result_busy);
    CHECK(context.reset == efsm_result_busy);
    CHECK(context.deinit == efsm_result_busy);
    CHECK(efsm_is_in_state(&fsm, state_b));
}

/** @brief An invalid argument is reported before busy. */
static void arguments_before_busy(void)
{
    efsm_t fsm = {0};
    test_context_t context = {0};

    context.machine = &fsm;
    CHECK(efsm_init(&fsm, &definition, &context) == efsm_result_ok);
    CHECK(efsm_dispatch(&fsm, &go) == efsm_result_transitioned);
    CHECK(context.null_event == efsm_result_invalid_argument);
}

/** @brief Queries work inside a callback and see the operation running. */
static void queries_are_allowed(void)
{
    efsm_t fsm = {0};
    test_context_t context = {0};

    context.machine = &fsm;
    CHECK(efsm_init(&fsm, &definition, &context) == efsm_result_ok);
    CHECK(!efsm_is_processing(&fsm));
    CHECK(efsm_dispatch(&fsm, &go) == efsm_result_transitioned);
    CHECK(context.get_state == efsm_result_ok);
    CHECK(context.state == state_a);
    CHECK(context.processing);
    CHECK(!efsm_is_processing(&fsm));
}

/**
 * @brief Runs the busy tests.
 * @return `EXIT_SUCCESS` if every check passed, `EXIT_FAILURE` otherwise.
 */
int main(void)
{
    RUN_TEST(changes_are_busy);
    RUN_TEST(arguments_before_busy);
    RUN_TEST(queries_are_allowed);
    return test_report();
}
