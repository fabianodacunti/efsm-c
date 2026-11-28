/**
 * @file test_door.c
 * @brief Tests of the automatic door example.
 *
 * @details A fake platform records the name of each operation in a log, so the
 * tests check which operations ran and in which order.
 *
 * @author Fabiano D'Acunti
 */

#include <string.h>

#include "door.h"

#include "test_check.h"

/** Maximum number of operations kept in the log. */
#define LOG_SIZE 16

/** Names of the operations, in call order. */
static const char *call_log[LOG_SIZE];

/** Number of operations called, including those not kept. */
static size_t call_count = 0u;

/**
 * @brief Appends an operation name to the log.
 * @param name Name of the operation.
 */
static void record(const char *name)
{
    if (call_count < LOG_SIZE)
    {
        call_log[call_count] = name;
    }
    call_count++;
}

/** @brief Records start_opening. */
static void fake_start_opening(void)
{
    record("start_opening");
}

/** @brief Records start_closing. */
static void fake_start_closing(void)
{
    record("start_closing");
}

/** @brief Records stop_motor. */
static void fake_stop_motor(void)
{
    record("stop_motor");
}

/** @brief Records disable_motor. */
static void fake_disable_motor(void)
{
    record("disable_motor");
}

/** @brief Records start_motion_timer. */
static void fake_start_motion_timer(void)
{
    record("start_motion_timer");
}

/** @brief Records cancel_motion_timer. */
static void fake_cancel_motion_timer(void)
{
    record("cancel_motion_timer");
}

/** @brief Records indicate_fault. */
static void fake_indicate_fault(void)
{
    record("indicate_fault");
}

/** @brief Records signal_obstacle. */
static void fake_signal_obstacle(void)
{
    record("signal_obstacle");
}

/** @brief Records clear_fault. */
static void fake_clear_fault(void)
{
    record("clear_fault");
}

/** Fake platform without the optional trace operation. */
static const door_platform_t fake_platform = {
    fake_start_opening,      fake_start_closing,       fake_stop_motor,
    fake_disable_motor,      fake_start_motion_timer,  fake_cancel_motion_timer,
    fake_indicate_fault,     fake_signal_obstacle,     fake_clear_fault,
    NULL,
};

/**
 * @brief Tells whether the log holds exactly the expected operations.
 * @param expected Expected names, in order.
 * @param count    Number of expected names.
 * @return `true` if the log matches.
 */
static bool calls_are(const char *const expected[], size_t count)
{
    size_t i;

    if (call_count != count)
    {
        return false;
    }
    for (i = 0u; i < count; ++i)
    {
        if (strcmp(call_log[i], expected[i]) != 0)
        {
            return false;
        }
    }
    return true;
}

/**
 * @brief Dispatches an event without payload.
 * @param fsm   Door instance.
 * @param event Event identifier.
 * @return The result of efsm_dispatch().
 */
static efsm_result_t send(efsm_t *fsm, door_event_t event)
{
    const efsm_event_data_t data = {(efsm_event_t)event, NULL, 0u};

    return efsm_dispatch(fsm, &data);
}

/**
 * @brief Initializes the door with a clear passage and drives it to a state
 *        with events, as in real use, then clears the log.
 * @param fsm    Zero-initialized instance.
 * @param door   Context to prepare.
 * @param target State to reach.
 */
static void door_in(efsm_t *fsm, door_context_t *door, door_state_t target)
{
    door->passage_clear = true;
    door->fault_cleared = false;
    door->at_closed_limit = false;
    door->last_fault_code = 0u;
    door->platform = &fake_platform;
    CHECK(efsm_init(fsm, &door_definition, door) == efsm_result_ok);

    if (target != door_state_closed)
    {
        CHECK(send(fsm, door_event_open_command) == efsm_result_transitioned);
    }
    if ((target == door_state_open) || (target == door_state_closing))
    {
        CHECK(send(fsm, door_event_open_limit) == efsm_result_transitioned);
    }
    if (target == door_state_closing)
    {
        CHECK(send(fsm, door_event_close_command) == efsm_result_transitioned);
    }
    if (target == door_state_fault)
    {
        CHECK(send(fsm, door_event_motion_timeout) == efsm_result_transitioned);
    }
    CHECK(efsm_is_in_state(fsm, target));
    call_count = 0u;
}

/**
 * @brief Verifies that the door definition is valid and starts closed
 *        without platform operations.
 */
static void door_starts_closed(void)
{
    efsm_t fsm = {0};
    door_context_t door = {true, false, false, 0u, &fake_platform};

    CHECK(efsm_validate_definition(&door_definition, NULL) == efsm_result_ok);
    call_count = 0u;
    CHECK(efsm_init(&fsm, &door_definition, &door) == efsm_result_ok);
    CHECK(efsm_is_in_state(&fsm, door_state_closed));
    CHECK(call_count == 0u);
}

/**
 * @brief Verifies that OPEN_COMMAND starts opening and the motion timer.
 */
static void open_command_starts_opening(void)
{
    static const char *const expected[] = {"start_opening", "start_motion_timer"};
    efsm_t fsm = {0};
    door_context_t door;

    door_in(&fsm, &door, door_state_closed);
    CHECK(send(&fsm, door_event_open_command) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, door_state_opening));
    CHECK(calls_are(expected, EFSM_COUNT(expected)));
}

/**
 * @brief Verifies that OPEN_LIMIT stops the motor and cancels the timer.
 */
static void open_limit_stops_motor(void)
{
    static const char *const expected[] = {"stop_motor", "cancel_motion_timer"};
    efsm_t fsm = {0};
    door_context_t door;

    door_in(&fsm, &door, door_state_opening);
    CHECK(send(&fsm, door_event_open_limit) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, door_state_open));
    CHECK(calls_are(expected, EFSM_COUNT(expected)));
}

/**
 * @brief Verifies that CLOSE_COMMAND with a clear passage starts closing.
 */
static void close_with_passage_clear(void)
{
    static const char *const expected[] = {"start_closing", "start_motion_timer"};
    efsm_t fsm = {0};
    door_context_t door;

    door_in(&fsm, &door, door_state_open);
    CHECK(send(&fsm, door_event_close_command) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, door_state_closing));
    CHECK(calls_are(expected, EFSM_COUNT(expected)));
}

/**
 * @brief Verifies that CLOSED_LIMIT ends the closing.
 */
static void closed_limit_ends_closing(void)
{
    static const char *const expected[] = {"stop_motor", "cancel_motion_timer"};
    efsm_t fsm = {0};
    door_context_t door;

    door_in(&fsm, &door, door_state_closing);
    CHECK(send(&fsm, door_event_closed_limit) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, door_state_closed));
    CHECK(calls_are(expected, EFSM_COUNT(expected)));
}

/**
 * @brief Verifies that an obstacle while closing reverses the door in order:
 *        exit of CLOSING, action, entry of OPENING.
 */
static void obstacle_reverses_in_order(void)
{
    static const char *const expected[] = {"stop_motor", "cancel_motion_timer", "signal_obstacle",
                                           "start_opening", "start_motion_timer"};
    efsm_t fsm = {0};
    door_context_t door;

    door_in(&fsm, &door, door_state_closing);
    CHECK(send(&fsm, door_event_obstacle_detected) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, door_state_opening));
    CHECK(calls_are(expected, EFSM_COUNT(expected)));
}

/**
 * @brief Verifies that OPEN_COMMAND while closing reverses the door.
 */
static void open_command_while_closing_reverses(void)
{
    static const char *const expected[] = {"stop_motor", "cancel_motion_timer", "start_opening",
                                           "start_motion_timer"};
    efsm_t fsm = {0};
    door_context_t door;

    door_in(&fsm, &door, door_state_closing);
    CHECK(send(&fsm, door_event_open_command) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, door_state_opening));
    CHECK(calls_are(expected, EFSM_COUNT(expected)));
}

/**
 * @brief Verifies that a motor fault while opening and a motion timeout while
 *        closing lead to FAULT, disabling the motor.
 */
static void faults_lead_to_fault_state(void)
{
    static const char *const expected[] = {"stop_motor", "cancel_motion_timer", "disable_motor",
                                           "indicate_fault"};
    efsm_t fsm = {0};
    door_context_t door;

    door_in(&fsm, &door, door_state_opening);
    CHECK(send(&fsm, door_event_motor_fault) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, door_state_fault));
    CHECK(calls_are(expected, EFSM_COUNT(expected)));

    CHECK(efsm_deinit(&fsm) == efsm_result_ok);
    door_in(&fsm, &door, door_state_closing);
    CHECK(send(&fsm, door_event_motion_timeout) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, door_state_fault));
    CHECK(calls_are(expected, EFSM_COUNT(expected)));
}

/**
 * @brief Verifies that events without a transition from the current state are
 *        ignored without platform operations.
 */
static void irrelevant_events_are_ignored(void)
{
    efsm_t fsm = {0};
    door_context_t door;

    door_in(&fsm, &door, door_state_closed);
    CHECK(send(&fsm, door_event_close_command) == efsm_result_no_transition);
    CHECK(send(&fsm, door_event_obstacle_detected) == efsm_result_no_transition);
    CHECK(send(&fsm, door_event_reset) == efsm_result_no_transition);
    CHECK(efsm_is_in_state(&fsm, door_state_closed));
    CHECK(call_count == 0u);
}

/**
 * @brief Verifies that CLOSE_COMMAND is ignored while the passage is not
 *        clear.
 */
static void close_blocked_by_passage(void)
{
    efsm_t fsm = {0};
    door_context_t door;

    door_in(&fsm, &door, door_state_open);
    door.passage_clear = false;
    CHECK(send(&fsm, door_event_close_command) == efsm_result_no_transition);
    CHECK(efsm_is_in_state(&fsm, door_state_open));
    CHECK(call_count == 0u);
}

/**
 * @brief Verifies that RESET is ignored while the fault is not cleared.
 */
static void reset_blocked_while_fault_not_cleared(void)
{
    efsm_t fsm = {0};
    door_context_t door;

    door_in(&fsm, &door, door_state_fault);
    door.at_closed_limit = true;
    CHECK(send(&fsm, door_event_reset) == efsm_result_no_transition);
    CHECK(efsm_is_in_state(&fsm, door_state_fault));
    CHECK(call_count == 0u);
}

/**
 * @brief Verifies that RESET goes to CLOSED when the fault is cleared and the
 *        closed limit is confirmed: the first, more specific row wins.
 */
static void reset_to_closed_at_closed_limit(void)
{
    static const char *const expected[] = {"clear_fault"};
    efsm_t fsm = {0};
    door_context_t door;

    door_in(&fsm, &door, door_state_fault);
    door.fault_cleared = true;
    door.at_closed_limit = true;
    CHECK(send(&fsm, door_event_reset) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, door_state_closed));
    CHECK(calls_are(expected, EFSM_COUNT(expected)));
}

/**
 * @brief Verifies that RESET goes to OPENING when the fault is cleared but the
 *        closed limit is not confirmed.
 */
static void reset_to_opening_otherwise(void)
{
    static const char *const expected[] = {"clear_fault", "start_opening", "start_motion_timer"};
    efsm_t fsm = {0};
    door_context_t door;

    door_in(&fsm, &door, door_state_fault);
    door.fault_cleared = true;
    CHECK(send(&fsm, door_event_reset) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, door_state_opening));
    CHECK(calls_are(expected, EFSM_COUNT(expected)));
}

/**
 * @brief Verifies that the fault entry stores the code carried by MOTOR_FAULT.
 */
static void motor_fault_stores_code(void)
{
    efsm_t fsm = {0};
    door_context_t door;
    const door_fault_code_t code = 42u;
    const efsm_event_data_t fault = {door_event_motor_fault, &code, sizeof(code)};

    door_in(&fsm, &door, door_state_closing);
    CHECK(efsm_dispatch(&fsm, &fault) == efsm_result_transitioned);
    CHECK(door.last_fault_code == 42u);
}

/**
 * @brief Verifies that a fault without payload keeps the stored code:
 *        MOTION_TIMEOUT, and MOTOR_FAULT with size 0.
 */
static void fault_without_payload_keeps_code(void)
{
    efsm_t fsm = {0};
    door_context_t door;
    const door_fault_code_t code = 7u;
    const efsm_event_data_t empty_fault = {door_event_motor_fault, &code, 0u};

    door_in(&fsm, &door, door_state_fault); /* reached by MOTION_TIMEOUT */
    CHECK(door.last_fault_code == 0u);

    door.last_fault_code = 5u;
    door.fault_cleared = true;
    CHECK(send(&fsm, door_event_reset) == efsm_result_transitioned);
    CHECK(efsm_dispatch(&fsm, &empty_fault) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, door_state_fault));
    CHECK(door.last_fault_code == 5u);
}

/** Names received by the trace operation, in order. */
static const char *trace_log[LOG_SIZE];

/** Number of names received by the trace operation. */
static size_t trace_count = 0u;

/**
 * @brief Trace operation that records the callback names.
 * @param callback Name of the callback.
 */
static void record_trace(const char *callback)
{
    if (trace_count < LOG_SIZE)
    {
        trace_log[trace_count] = callback;
    }
    trace_count++;
}

/**
 * @brief Verifies that the optional trace operation receives the callbacks in
 *        the order exit, action, entry.
 */
static void trace_reports_callback_order(void)
{
    door_platform_t tracing_platform = fake_platform;
    efsm_t fsm = {0};
    door_context_t door;

    tracing_platform.trace = record_trace;
    door_in(&fsm, &door, door_state_closing);
    door.platform = &tracing_platform;
    trace_count = 0u;
    CHECK(send(&fsm, door_event_obstacle_detected) == efsm_result_transitioned);
    CHECK(trace_count == 3u);
    CHECK(strcmp(trace_log[0], "exit OPENING/CLOSING") == 0);
    CHECK(strcmp(trace_log[1], "action signal_obstacle") == 0);
    CHECK(strcmp(trace_log[2], "entry OPENING") == 0);
}

/**
 * @brief Runs the door tests.
 * @return `EXIT_SUCCESS` if every check passed, `EXIT_FAILURE` otherwise.
 */
int main(void)
{
    RUN_TEST(door_starts_closed);
    RUN_TEST(open_command_starts_opening);
    RUN_TEST(open_limit_stops_motor);
    RUN_TEST(close_with_passage_clear);
    RUN_TEST(closed_limit_ends_closing);
    RUN_TEST(obstacle_reverses_in_order);
    RUN_TEST(open_command_while_closing_reverses);
    RUN_TEST(faults_lead_to_fault_state);
    RUN_TEST(irrelevant_events_are_ignored);
    RUN_TEST(close_blocked_by_passage);
    RUN_TEST(reset_blocked_while_fault_not_cleared);
    RUN_TEST(reset_to_closed_at_closed_limit);
    RUN_TEST(reset_to_opening_otherwise);
    RUN_TEST(motor_fault_stores_code);
    RUN_TEST(fault_without_payload_keeps_code);
    RUN_TEST(trace_reports_callback_order);
    return test_report();
}
