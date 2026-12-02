/**
 * @file lock.c
 * @brief State and transition tables of the electronic lock example.
 *
 * @details Every callback receives the lock_context_t given to efsm_init()
 * and reaches the hardware only through its platform operations. The code is
 * compared with memcmp() to keep the example short; a product would use a
 * comparison whose time does not depend on the digits.
 *
 * @author Fabiano D'Acunti
 */

#include <string.h>

#include "lock.h"

/**
 * @brief Guard: the event carries a valid digit.
 * @param context Unused.
 * @param event   Event being dispatched.
 * @return `true` when the payload is a digit from 0 to 9.
 */
static bool is_digit(const void *context, const efsm_event_data_t *event)
{
    (void)context;
    return (event->data_size >= sizeof(lock_digit_t)) &&
           (*(const lock_digit_t *)event->data <= 9u);
}

/**
 * @brief Guard: the event carries a valid digit and the code has room for it.
 * @param context Pointer to the lock_context_t.
 * @param event   Event being dispatched.
 * @return `true` when the digit can be stored.
 */
static bool digit_fits(const void *context, const efsm_event_data_t *event)
{
    const lock_context_t *lock = (const lock_context_t *)context;

    return is_digit(context, event) && (lock->entered_length < LOCK_CODE_LENGTH);
}

/**
 * @brief Guard: the typed code is complete and right.
 * @param context Pointer to the lock_context_t.
 * @param event   Unused.
 * @return `true` when the code matches.
 */
static bool code_matches(const void *context, const efsm_event_data_t *event)
{
    const lock_context_t *lock = (const lock_context_t *)context;

    (void)event;
    return (lock->entered_length == LOCK_CODE_LENGTH) &&
           (memcmp(lock->entered, lock->code, LOCK_CODE_LENGTH) == 0);
}

/**
 * @brief Guard: this wrong code is the last one allowed.
 *
 * @details It follows code_matches() in the table, so it is evaluated only
 * for a wrong code.
 *
 * @param context Pointer to the lock_context_t.
 * @param event   Unused.
 * @return `true` when the keypad must be blocked.
 */
static bool last_attempt(const void *context, const efsm_event_data_t *event)
{
    const lock_context_t *lock = (const lock_context_t *)context;

    (void)event;
    return (lock->failed_attempts + 1u) >= LOCK_MAX_ATTEMPTS;
}

/**
 * @brief Action of a digit key: stores the digit.
 * @param context Pointer to the lock_context_t.
 * @param event   Event carrying the digit.
 */
static void store_digit(void *context, const efsm_event_data_t *event)
{
    lock_context_t *lock = (lock_context_t *)context;

    lock->entered[lock->entered_length] = *(const lock_digit_t *)event->data;
    lock->entered_length++;
}

/**
 * @brief Action of a wrong code: counts the attempt.
 * @param context Pointer to the lock_context_t.
 * @param event   Unused.
 */
static void count_attempt(void *context, const efsm_event_data_t *event)
{
    lock_context_t *lock = (lock_context_t *)context;

    (void)event;
    lock->failed_attempts++;
}

/**
 * @brief Action of the right code and of the blocking: clears the count of
 *        wrong codes.
 * @param context Pointer to the lock_context_t.
 * @param event   Unused.
 */
static void clear_attempts(void *context, const efsm_event_data_t *event)
{
    lock_context_t *lock = (lock_context_t *)context;

    (void)event;
    lock->failed_attempts = 0u;
}

/**
 * @brief Entry of `lock_state_locked`: discards the digits typed.
 * @param context Pointer to the lock_context_t.
 * @param event   Unused; `NULL` during efsm_init() and efsm_reset().
 */
static void locked_entry(void *context, const efsm_event_data_t *event)
{
    lock_context_t *lock = (lock_context_t *)context;

    (void)event;
    lock->entered_length = 0u;
}

/**
 * @brief Entry of `lock_state_entering`: starts the typing time.
 * @param context Pointer to the lock_context_t.
 * @param event   Unused.
 */
static void entering_entry(void *context, const efsm_event_data_t *event)
{
    const lock_context_t *lock = (const lock_context_t *)context;

    (void)event;
    lock->platform->start_timer(LOCK_TYPING_TIME_S);
}

/**
 * @brief Entry of `lock_state_unlocked`: releases the bolt for a while.
 * @param context Pointer to the lock_context_t.
 * @param event   Unused.
 */
static void unlocked_entry(void *context, const efsm_event_data_t *event)
{
    const lock_context_t *lock = (const lock_context_t *)context;

    (void)event;
    lock->platform->energize_solenoid();
    lock->platform->start_timer(LOCK_OPEN_TIME_S);
}

/**
 * @brief Entry of `lock_state_blocked`: shows the block for a while.
 * @param context Pointer to the lock_context_t.
 * @param event   Unused.
 */
static void blocked_entry(void *context, const efsm_event_data_t *event)
{
    const lock_context_t *lock = (const lock_context_t *)context;

    (void)event;
    lock->platform->show_blocked();
    lock->platform->start_timer(LOCK_BLOCK_TIME_S);
}

/**
 * @brief Exit of `lock_state_entering`: cancels the timer.
 * @param context Pointer to the lock_context_t.
 * @param event   Unused; `NULL` during efsm_reset() and efsm_deinit().
 */
static void entering_exit(void *context, const efsm_event_data_t *event)
{
    const lock_context_t *lock = (const lock_context_t *)context;

    (void)event;
    lock->platform->cancel_timer();
}

/**
 * @brief Exit of `lock_state_unlocked`: locks the bolt again and cancels the
 *        timer.
 * @param context Pointer to the lock_context_t.
 * @param event   Unused; `NULL` during efsm_reset() and efsm_deinit().
 */
static void unlocked_exit(void *context, const efsm_event_data_t *event)
{
    const lock_context_t *lock = (const lock_context_t *)context;

    (void)event;
    lock->platform->release_solenoid();
    lock->platform->cancel_timer();
}

/**
 * @brief Exit of `lock_state_blocked`: hides the block and cancels the timer.
 * @param context Pointer to the lock_context_t.
 * @param event   Unused; `NULL` during efsm_reset() and efsm_deinit().
 */
static void blocked_exit(void *context, const efsm_event_data_t *event)
{
    const lock_context_t *lock = (const lock_context_t *)context;

    (void)event;
    lock->platform->hide_blocked();
    lock->platform->cancel_timer();
}

/** States of the lock. */
static const efsm_state_def_t lock_states[] = {
    /* Columns: state, entry, exit. */
    {lock_state_locked,   locked_entry,   NULL},
    {lock_state_entering, entering_entry, entering_exit},
    {lock_state_unlocked, unlocked_entry, unlocked_exit},
    {lock_state_blocked,  blocked_entry,  blocked_exit},
};

/**
 * Transitions of the lock. The three enter rows are ordered: the right code,
 * then the last allowed wrong code, then any other wrong code.
 */
static const efsm_transition_def_t lock_transitions[] = {
    /* Columns: source, event, guard, target, action. */
    {lock_state_locked,   lock_event_key,     is_digit,     lock_state_entering, store_digit},
    {lock_state_entering, lock_event_key,     digit_fits,   lock_state_entering, store_digit},
    {lock_state_entering, lock_event_enter,   code_matches, lock_state_unlocked, clear_attempts},
    {lock_state_entering, lock_event_enter,   last_attempt, lock_state_blocked,  clear_attempts},
    {lock_state_entering, lock_event_enter,   NULL,         lock_state_locked,   count_attempt},
    {lock_state_entering, lock_event_timeout, NULL,         lock_state_locked,   NULL},
    {lock_state_unlocked, lock_event_timeout, NULL,         lock_state_locked,   NULL},
    {lock_state_blocked,  lock_event_timeout, NULL,         lock_state_locked,   NULL},
};

/** Definition of the lock machine, declared in lock.h. */
const efsm_definition_t lock_definition =
    EFSM_DEFINITION(lock_states, lock_transitions, lock_state_locked);
