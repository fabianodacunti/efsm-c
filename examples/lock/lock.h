/**
 * @file lock.h
 * @brief Electronic lock example: a code typed on a keypad releases a
 *        solenoid lock, and too many wrong codes block the keypad for a while.
 *
 * @details The machine has four states: `lock_state_locked` (initial),
 * `lock_state_entering`, `lock_state_unlocked` and `lock_state_blocked`. A
 * digit key carries the digit as payload; digits after the first are stored by
 * an internal transition. The enter key is handled by three ordered rows: the
 * right code, the last allowed wrong code and any other wrong code. A single
 * timer serves every state, and its expiry is the same event everywhere: what
 * it means depends on the current state.
 *
 * @author Fabiano D'Acunti
 */

#ifndef LOCK_H
#define LOCK_H

#include "efsm.h"

/** Number of digits of the code. */
#define LOCK_CODE_LENGTH 4u

/** Wrong codes in a row that block the keypad. */
#define LOCK_MAX_ATTEMPTS 3u

/** Seconds allowed to type the whole code. */
#define LOCK_TYPING_TIME_S 10u

/** Seconds the solenoid stays energized after the right code. */
#define LOCK_OPEN_TIME_S 5u

/** Seconds the keypad stays blocked. */
#define LOCK_BLOCK_TIME_S 60u

/** States of the lock. */
typedef enum
{
    lock_state_locked = 1, /**< Locked and waiting for a key; initial state. */
    lock_state_entering,   /**< A code is being typed. */
    lock_state_unlocked,   /**< Solenoid energized: the door can be opened. */
    lock_state_blocked     /**< Keypad blocked after too many wrong codes. */
} lock_state_t;

/** Events of the lock. */
typedef enum
{
    lock_event_key = 1, /**< A digit key; payload: a lock_digit_t. */
    lock_event_enter,   /**< The enter key. */
    lock_event_timeout  /**< The timer of the current state expired. */
} lock_event_t;

/** A digit from 0 to 9; the payload of `lock_event_key`. */
typedef uint8_t lock_digit_t;

/**
 * @brief Platform operations used by the lock.
 *
 * @details The application provides them; the tests replace them with
 * versions that record each call.
 */
typedef struct
{
    void (*energize_solenoid)(void);       /**< Releases the bolt. */
    void (*release_solenoid)(void);        /**< Lets the bolt lock again. */
    void (*start_timer)(uint16_t seconds); /**< Starts the timer; its expiry is `lock_event_timeout`. */
    void (*cancel_timer)(void);            /**< Cancels the timer. */
    void (*show_blocked)(void);            /**< Turns the blocked indication on. */
    void (*hide_blocked)(void);            /**< Turns the blocked indication off. */
} lock_platform_t;

/**
 * @brief Application context of the lock, passed to efsm_init().
 *
 * @details The secret code belongs to the application: in a product it would
 * come from protected memory. The other fields are written by the callbacks.
 */
typedef struct
{
    const lock_digit_t *code;                /**< Secret code: LOCK_CODE_LENGTH digits. */
    lock_digit_t entered[LOCK_CODE_LENGTH];  /**< Digits typed so far. */
    uint8_t entered_length;                  /**< Number of digits typed. */
    uint8_t failed_attempts;                 /**< Wrong codes in a row. */
    const lock_platform_t *platform;         /**< Platform operations. */
} lock_context_t;

/** Definition of the lock machine; the context must be a lock_context_t. */
extern const efsm_definition_t lock_definition;

#endif /* LOCK_H */
