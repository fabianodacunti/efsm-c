/**
 * @file door.c
 * @brief State and transition tables of the automatic door example.
 *
 * @details Every callback receives the door_context_t given to efsm_init() and
 * reaches the hardware only through its platform operations.
 *
 * @author Fabiano D'Acunti
 */

#include "door.h"

/**
 * @brief Sends the name of a callback to the optional trace operation.
 * @param door Door context.
 * @param name Name of the callback that is about to run.
 */
static void trace(const door_context_t *door, const char *name)
{
    if (door->platform->trace != NULL)
    {
        door->platform->trace(name);
    }
}

/**
 * @brief Entry of OPENING: starts opening and starts the motion timer.
 * @param context Pointer to the door_context_t.
 * @param event   Unused.
 */
static void opening_entry(void *context, const efsm_event_data_t *event)
{
    const door_context_t *door = (const door_context_t *)context;

    (void)event;
    trace(door, "entry OPENING");
    door->platform->start_opening();
    door->platform->start_motion_timer();
}

/**
 * @brief Entry of CLOSING: starts closing and starts the motion timer.
 * @param context Pointer to the door_context_t.
 * @param event   Unused.
 */
static void closing_entry(void *context, const efsm_event_data_t *event)
{
    const door_context_t *door = (const door_context_t *)context;

    (void)event;
    trace(door, "entry CLOSING");
    door->platform->start_closing();
    door->platform->start_motion_timer();
}

/**
 * @brief Exit of OPENING and CLOSING: stops the motor and cancels the motion
 *        timer.
 * @param context Pointer to the door_context_t.
 * @param event   Unused.
 */
static void moving_exit(void *context, const efsm_event_data_t *event)
{
    const door_context_t *door = (const door_context_t *)context;

    (void)event;
    trace(door, "exit OPENING/CLOSING");
    door->platform->stop_motor();
    door->platform->cancel_motion_timer();
}

/**
 * @brief Guard of CLOSE_COMMAND: the passage is clear.
 * @param context Pointer to the door_context_t.
 * @param event   Unused.
 * @return `true` when the passage is clear.
 */
static bool passage_clear(const void *context, const efsm_event_data_t *event)
{
    (void)event;
    return ((const door_context_t *)context)->passage_clear;
}

/**
 * @brief Action of OBSTACLE_DETECTED while closing: signals the obstacle.
 * @param context Pointer to the door_context_t.
 * @param event   Unused.
 */
static void signal_obstacle(void *context, const efsm_event_data_t *event)
{
    const door_context_t *door = (const door_context_t *)context;

    (void)event;
    trace(door, "action signal_obstacle");
    door->platform->signal_obstacle();
}

/**
 * @brief Entry of FAULT: disables the motor, indicates the fault and stores
 *        the fault code when the event carries one.
 *
 * @details Only MOTOR_FAULT carries a code; MOTION_TIMEOUT carries none. The
 * event is checked for `NULL` first, because an entry receives `NULL` during
 * efsm_init() and efsm_reset(), and the size is checked before the
 * payload is read.
 *
 * @param context Pointer to the door_context_t.
 * @param event   Event that caused the fault, or `NULL`.
 */
static void fault_entry(void *context, const efsm_event_data_t *event)
{
    door_context_t *door = (door_context_t *)context;

    trace(door, "entry FAULT");
    door->platform->disable_motor();
    door->platform->indicate_fault();
    if ((event != NULL) && (event->event == door_event_motor_fault) &&
        (event->data_size >= sizeof(door_fault_code_t)))
    {
        door->last_fault_code = *(const door_fault_code_t *)event->data;
    }
}

/**
 * @brief Guard of the first RESET row: the fault is cleared and the closed
 *        limit is confirmed.
 * @param context Pointer to the door_context_t.
 * @param event   Unused.
 * @return `true` when both conditions hold.
 */
static bool cleared_at_closed_limit(const void *context, const efsm_event_data_t *event)
{
    const door_context_t *door = (const door_context_t *)context;

    (void)event;
    return door->fault_cleared && door->at_closed_limit;
}

/**
 * @brief Guard of the second RESET row: the fault is cleared.
 * @param context Pointer to the door_context_t.
 * @param event   Unused.
 * @return `true` when the fault is cleared.
 */
static bool fault_cleared(const void *context, const efsm_event_data_t *event)
{
    (void)event;
    return ((const door_context_t *)context)->fault_cleared;
}

/**
 * @brief Action of RESET: turns the fault indication off.
 * @param context Pointer to the door_context_t.
 * @param event   Unused.
 */
static void clear_fault(void *context, const efsm_event_data_t *event)
{
    const door_context_t *door = (const door_context_t *)context;

    (void)event;
    trace(door, "action clear_fault");
    door->platform->clear_fault();
}

/** States of the door. */
static const efsm_state_def_t door_states[] = {
    /* Columns: state, entry, exit. */
    {door_state_closed,  NULL,          NULL},
    {door_state_opening, opening_entry, moving_exit},
    {door_state_open,    NULL,          NULL},
    {door_state_closing, closing_entry, moving_exit},
    {door_state_fault,   fault_entry,   NULL},
};

/**
 * Transitions of the door. The two RESET rows are ordered: the more specific
 * one comes first.
 */
static const efsm_transition_def_t door_transitions[] = {
    /* Columns: source, event, guard, target, action. */
    {door_state_closed,  door_event_open_command,      NULL,                    door_state_opening, NULL},
    {door_state_opening, door_event_open_limit,        NULL,                    door_state_open,    NULL},
    {door_state_opening, door_event_motor_fault,       NULL,                    door_state_fault,   NULL},
    {door_state_opening, door_event_motion_timeout,    NULL,                    door_state_fault,   NULL},
    {door_state_open,    door_event_close_command,     passage_clear,           door_state_closing, NULL},
    {door_state_closing, door_event_closed_limit,      NULL,                    door_state_closed,  NULL},
    {door_state_closing, door_event_obstacle_detected, NULL,                    door_state_opening, signal_obstacle},
    {door_state_closing, door_event_open_command,      NULL,                    door_state_opening, NULL},
    {door_state_closing, door_event_motor_fault,       NULL,                    door_state_fault,   NULL},
    {door_state_closing, door_event_motion_timeout,    NULL,                    door_state_fault,   NULL},
    {door_state_fault,   door_event_reset,             cleared_at_closed_limit, door_state_closed,  clear_fault},
    {door_state_fault,   door_event_reset,             fault_cleared,           door_state_opening, clear_fault},
};

/** Definition of the door machine, declared in door.h. */
const efsm_definition_t door_definition =
    EFSM_DEFINITION(door_states, door_transitions, door_state_closed);
