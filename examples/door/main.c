/**
 * @file main.c
 * @brief Automatic door demo: runs a scenario and prints a trace of the
 *        events, the callbacks and the platform operations.
 *
 * @details Scenario: open, obstacle while closing, reopen, motor fault with a
 * code, rejected reset, reset after the fault is cleared.
 *
 * @author Fabiano D'Acunti
 */

#include <stdio.h>
#include <stdlib.h>

#include "door.h"

/**
 * @brief Prints one platform operation.
 * @param name Name of the operation.
 */
static void print_operation(const char *name)
{
    printf("      platform: %s\n", name);
}

/** @brief Prints start_opening. */
static void start_opening(void)
{
    print_operation("start_opening");
}

/** @brief Prints start_closing. */
static void start_closing(void)
{
    print_operation("start_closing");
}

/** @brief Prints stop_motor. */
static void stop_motor(void)
{
    print_operation("stop_motor");
}

/** @brief Prints disable_motor. */
static void disable_motor(void)
{
    print_operation("disable_motor");
}

/** @brief Prints start_motion_timer. */
static void start_motion_timer(void)
{
    print_operation("start_motion_timer");
}

/** @brief Prints cancel_motion_timer. */
static void cancel_motion_timer(void)
{
    print_operation("cancel_motion_timer");
}

/** @brief Prints indicate_fault. */
static void indicate_fault(void)
{
    print_operation("indicate_fault");
}

/** @brief Prints signal_obstacle. */
static void signal_obstacle(void)
{
    print_operation("signal_obstacle");
}

/** @brief Prints clear_fault. */
static void clear_fault(void)
{
    print_operation("clear_fault");
}

/**
 * @brief Prints the name of a callback before it runs.
 * @param callback Name of the callback.
 */
static void trace_callback(const char *callback)
{
    printf("    %s\n", callback);
}

/** Platform that prints every operation. */
static const door_platform_t console_platform = {
    start_opening,      start_closing,       stop_motor,
    disable_motor,      start_motion_timer,  cancel_motion_timer,
    indicate_fault,     signal_obstacle,     clear_fault,
    trace_callback,
};

/**
 * @brief Returns a readable name for a door state.
 * @param state State identifier.
 * @return The name.
 */
static const char *state_name(efsm_state_t state)
{
    switch (state)
    {
    case door_state_closed:
        return "CLOSED";
    case door_state_opening:
        return "OPENING";
    case door_state_open:
        return "OPEN";
    case door_state_closing:
        return "CLOSING";
    case door_state_fault:
        return "FAULT";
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
 * @brief Dispatches an event and prints it, the callbacks it runs and the
 *        resulting state.
 * @param fsm   Door instance.
 * @param event Event identifier.
 * @param name  Text printed for the event.
 * @param data  Payload, or `NULL`.
 * @param size  Payload size in bytes.
 */
static void send(efsm_t *fsm, door_event_t event, const char *name, const void *data, size_t size)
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
 * @brief Runs the scenario.
 * @return `EXIT_SUCCESS`, or `EXIT_FAILURE` if an operation fails.
 */
int main(void)
{
    efsm_t door = {0};
    door_context_t context = {false, false, false, 0u, &console_platform};
    const door_fault_code_t fault_code = 42u; /* Payload of MOTOR_FAULT. */
    efsm_state_t state = 0u;

    context.passage_clear = true;

    printf("init (the closed limit confirms that the door is closed)\n");
    if (efsm_init(&door, &door_definition, &context) != efsm_result_ok)
    {
        return EXIT_FAILURE;
    }
    (void)efsm_get_state(&door, &state);
    printf("  -> ok, state %s\n", state_name(state));

    send(&door, door_event_open_command, "OPEN_COMMAND", NULL, 0u);
    send(&door, door_event_open_limit, "OPEN_LIMIT", NULL, 0u);
    send(&door, door_event_close_command, "CLOSE_COMMAND (passage clear)", NULL, 0u);
    send(&door, door_event_obstacle_detected, "OBSTACLE_DETECTED", NULL, 0u);
    send(&door, door_event_open_limit, "OPEN_LIMIT", NULL, 0u);
    send(&door, door_event_close_command, "CLOSE_COMMAND (passage clear)", NULL, 0u);
    send(&door, door_event_motor_fault, "MOTOR_FAULT (code 42)", &fault_code, sizeof(fault_code));
    printf("  last fault code: %u\n", (unsigned)context.last_fault_code);
    send(&door, door_event_reset, "RESET (fault not cleared)", NULL, 0u);

    context.fault_cleared = true;
    context.at_closed_limit = false;
    send(&door, door_event_reset, "RESET (fault cleared, closed limit not confirmed)", NULL, 0u);

    printf("deinit\n");
    if (efsm_deinit(&door) != efsm_result_ok)
    {
        return EXIT_FAILURE;
    }
    printf("  -> ok\n");
    return EXIT_SUCCESS;
}
