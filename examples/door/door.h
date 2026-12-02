/**
 * @file door.h
 * @brief Automatic door example built with efsm-c.
 *
 * @details The door opens on command, closes only when the passage is clear,
 * reverses when an obstacle is detected or an open command arrives while
 * closing, and goes to a fault state on a motor fault or a motion timeout. A
 * `RESET` event recovers from the fault: to `CLOSED` when the closed limit is
 * confirmed, otherwise to `OPENING`.
 *
 * The machine knows the hardware only through the operations of
 * door_platform_t. The application owns the motion timer and the sensors: it
 * sends `door_event_motion_timeout` when the timer expires and keeps the
 * condition flags of door_context_t up to date.
 *
 * @author Fabiano D'Acunti
 */

#ifndef DOOR_H
#define DOOR_H

#include "efsm.h"

/** States of the door. */
typedef enum
{
    door_state_closed = 1, /**< Closed; initial state. */
    door_state_opening,    /**< Motor opening the door. */
    door_state_open,       /**< Open. */
    door_state_closing,    /**< Motor closing the door. */
    door_state_fault       /**< Motor disabled after a fault. */
} door_state_t;

/** Events of the door. */
typedef enum
{
    door_event_open_command = 1,  /**< Request to open. */
    door_event_open_limit,        /**< Open limit switch reached. */
    door_event_close_command,     /**< Request to close. */
    door_event_closed_limit,      /**< Closed limit switch reached. */
    door_event_obstacle_detected, /**< Obstacle detected while closing. */
    door_event_motor_fault,       /**< Motor fault; payload: a door_fault_code_t. */
    door_event_motion_timeout,    /**< Motion took too long; no payload. */
    door_event_reset              /**< Request to leave the fault state. */
} door_event_t;

/** Payload of door_event_motor_fault. */
typedef uint8_t door_fault_code_t;

/**
 * @brief Operations that the door asks from the platform.
 *
 * @details On a microcontroller they drive the motor, a timer and the
 * signaling; in the tests they record the calls; in the demo they print them.
 * Every operation is mandatory except `trace`.
 */
typedef struct
{
    void (*start_opening)(void);         /**< Starts the motor in the opening direction. */
    void (*start_closing)(void);         /**< Starts the motor in the closing direction. */
    void (*stop_motor)(void);            /**< Stops the motor. */
    void (*disable_motor)(void);         /**< Disables the motor driver. */
    void (*start_motion_timer)(void);    /**< Starts the motion timer. */
    void (*cancel_motion_timer)(void);   /**< Cancels the motion timer. */
    void (*indicate_fault)(void);        /**< Turns the fault indication on. */
    void (*signal_obstacle)(void);       /**< Signals that an obstacle reversed the door. */
    void (*clear_fault)(void);           /**< Turns the fault indication off. */
    void (*trace)(const char *callback); /**< Optional: receives the name of each callback before it runs. */
} door_platform_t;

/** Application context of the door, passed to efsm_init(). */
typedef struct
{
    bool passage_clear;                /**< Set by the application: the passage is clear. */
    bool fault_cleared;                /**< Set by the application: the fault cause was removed. */
    bool at_closed_limit;              /**< Set by the application: the closed limit is active. */
    door_fault_code_t last_fault_code; /**< Stored by the fault entry; 0 until a coded fault. */
    const door_platform_t *platform;   /**< Platform operations. */
} door_context_t;

/** Definition of the door machine; the context must be a door_context_t. */
extern const efsm_definition_t door_definition;

#endif /* DOOR_H */
