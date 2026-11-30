/**
 * @file test_lock.c
 * @brief Tests of the electronic lock example.
 *
 * @details A fake platform records the name of each operation in a log, so the
 * tests check which operations ran and in which order.
 *
 * @author Fabiano D'Acunti
 */

#include <string.h>

#include "lock.h"

#include "test_check.h"

/** Maximum number of operations kept in the log. */
#define LOG_SIZE 16

/** Names of the operations, in call order. */
static const char *call_log[LOG_SIZE];

/** Number of operations called, including those not kept. */
static size_t call_count = 0u;

/** Duration given to the last start_timer call. */
static uint16_t last_timer = 0u;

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

/** @brief Records energize_solenoid. */
static void fake_energize_solenoid(void)
{
    record("energize_solenoid");
}

/** @brief Records release_solenoid. */
static void fake_release_solenoid(void)
{
    record("release_solenoid");
}

/**
 * @brief Records start_timer and its duration.
 * @param seconds Timer duration.
 */
static void fake_start_timer(uint16_t seconds)
{
    last_timer = seconds;
    record("start_timer");
}

/** @brief Records cancel_timer. */
static void fake_cancel_timer(void)
{
    record("cancel_timer");
}

/** @brief Records show_blocked. */
static void fake_show_blocked(void)
{
    record("show_blocked");
}

/** @brief Records hide_blocked. */
static void fake_hide_blocked(void)
{
    record("hide_blocked");
}

/** Fake platform. */
static const lock_platform_t fake_platform = {
    fake_energize_solenoid, fake_release_solenoid, fake_start_timer,
    fake_cancel_timer,      fake_show_blocked,     fake_hide_blocked,
};

/** Secret code used by the tests. */
static const lock_digit_t secret[LOCK_CODE_LENGTH] = {1u, 9u, 8u, 7u};

/** A wrong code. */
static const lock_digit_t wrong[LOCK_CODE_LENGTH] = {1u, 2u, 3u, 4u};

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
 * @param fsm   Lock instance.
 * @param event Event identifier.
 * @return The result of efsm_dispatch().
 */
static efsm_result_t send(efsm_t *fsm, lock_event_t event)
{
    const efsm_event_data_t data = {(efsm_event_t)event, NULL, 0u};

    return efsm_dispatch(fsm, &data);
}

/**
 * @brief Dispatches a digit key.
 * @param fsm   Lock instance.
 * @param digit Digit carried by the event.
 * @return The result of efsm_dispatch().
 */
static efsm_result_t press(efsm_t *fsm, lock_digit_t digit)
{
    const efsm_event_data_t data = {(efsm_event_t)lock_event_key, &digit, sizeof(digit)};

    return efsm_dispatch(fsm, &data);
}

/**
 * @brief Types a whole code and presses enter.
 * @param fsm  Lock instance.
 * @param code LOCK_CODE_LENGTH digits.
 * @return The result of the enter key.
 */
static efsm_result_t type_code(efsm_t *fsm, const lock_digit_t code[])
{
    size_t i;

    for (i = 0u; i < LOCK_CODE_LENGTH; ++i)
    {
        CHECK(press(fsm, code[i]) == efsm_result_transitioned);
    }
    return send(fsm, lock_event_enter);
}

/**
 * @brief Initializes a lock with the test code and clears the log.
 * @param fsm  Zero-initialized instance.
 * @param lock Context to prepare.
 */
static void start(efsm_t *fsm, lock_context_t *lock)
{
    memset(lock, 0, sizeof(*lock));
    lock->code = secret;
    lock->platform = &fake_platform;
    CHECK(efsm_init(fsm, &lock_definition, lock) == efsm_result_ok);
    call_count = 0u;
}

/**
 * @brief Verifies that the definition is valid and the lock starts locked
 *        without platform operations.
 */
static void lock_starts_locked(void)
{
    efsm_t fsm = {0};
    lock_context_t lock;

    CHECK(efsm_validate_definition(&lock_definition, NULL) == efsm_result_ok);
    call_count = 0u;
    start(&fsm, &lock);
    CHECK(efsm_is_in_state(&fsm, lock_state_locked));
    CHECK(call_count == 0u);
}

/**
 * @brief Verifies that the first digit starts the typing time and the next
 *        ones are stored by an internal transition, without restarting it.
 */
static void digits_are_stored(void)
{
    static const char *const expected[] = {"start_timer"};
    efsm_t fsm = {0};
    lock_context_t lock;

    start(&fsm, &lock);
    CHECK(press(&fsm, 1u) == efsm_result_transitioned);
    CHECK(press(&fsm, 9u) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, lock_state_entering));
    CHECK(lock.entered_length == 2u);
    CHECK((lock.entered[0] == 1u) && (lock.entered[1] == 9u));
    CHECK(calls_are(expected, 1u));
    CHECK(last_timer == LOCK_TYPING_TIME_S);
}

/**
 * @brief Verifies that invalid digits and digits beyond the code length are
 *        ignored.
 */
static void extra_and_invalid_digits_are_ignored(void)
{
    efsm_t fsm = {0};
    lock_context_t lock;
    size_t i;

    start(&fsm, &lock);
    CHECK(press(&fsm, 10u) == efsm_result_no_transition);
    CHECK(efsm_is_in_state(&fsm, lock_state_locked));
    for (i = 0u; i < LOCK_CODE_LENGTH; ++i)
    {
        CHECK(press(&fsm, secret[i]) == efsm_result_transitioned);
    }
    CHECK(press(&fsm, 5u) == efsm_result_no_transition);
    CHECK(lock.entered_length == LOCK_CODE_LENGTH);
}

/**
 * @brief Verifies that the right code releases the bolt, in the order exit,
 *        action, entry, and clears the wrong attempts.
 */
static void right_code_unlocks(void)
{
    static const char *const expected[] = {"cancel_timer", "energize_solenoid", "start_timer"};
    efsm_t fsm = {0};
    lock_context_t lock;

    start(&fsm, &lock);
    CHECK(type_code(&fsm, wrong) == efsm_result_transitioned);
    CHECK(lock.failed_attempts == 1u);
    CHECK(press(&fsm, secret[0]) == efsm_result_transitioned);
    CHECK(press(&fsm, secret[1]) == efsm_result_transitioned);
    CHECK(press(&fsm, secret[2]) == efsm_result_transitioned);
    CHECK(press(&fsm, secret[3]) == efsm_result_transitioned);
    call_count = 0u;
    CHECK(send(&fsm, lock_event_enter) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, lock_state_unlocked));
    CHECK(calls_are(expected, 3u));
    CHECK(last_timer == LOCK_OPEN_TIME_S);
    CHECK(lock.failed_attempts == 0u);
}

/**
 * @brief Verifies that a wrong code locks again, counts the attempt and
 *        discards the digits.
 */
static void wrong_code_counts_attempt(void)
{
    efsm_t fsm = {0};
    lock_context_t lock;

    start(&fsm, &lock);
    CHECK(type_code(&fsm, wrong) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, lock_state_locked));
    CHECK(lock.failed_attempts == 1u);
    CHECK(lock.entered_length == 0u);
}

/**
 * @brief Verifies that an incomplete code counts as a wrong code.
 */
static void incomplete_code_is_wrong(void)
{
    efsm_t fsm = {0};
    lock_context_t lock;

    start(&fsm, &lock);
    CHECK(press(&fsm, secret[0]) == efsm_result_transitioned);
    CHECK(send(&fsm, lock_event_enter) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, lock_state_locked));
    CHECK(lock.failed_attempts == 1u);
}

/**
 * @brief Verifies that the last allowed wrong code blocks the keypad and
 *        that keys are ignored while blocked.
 */
static void third_wrong_code_blocks(void)
{
    static const char *const expected[] = {"cancel_timer", "show_blocked", "start_timer"};
    efsm_t fsm = {0};
    lock_context_t lock;
    unsigned attempt;

    start(&fsm, &lock);
    for (attempt = 1u; attempt < LOCK_MAX_ATTEMPTS; ++attempt)
    {
        CHECK(type_code(&fsm, wrong) == efsm_result_transitioned);
        CHECK(efsm_is_in_state(&fsm, lock_state_locked));
    }
    CHECK(press(&fsm, wrong[0]) == efsm_result_transitioned);
    CHECK(press(&fsm, wrong[1]) == efsm_result_transitioned);
    CHECK(press(&fsm, wrong[2]) == efsm_result_transitioned);
    CHECK(press(&fsm, wrong[3]) == efsm_result_transitioned);
    call_count = 0u;
    CHECK(send(&fsm, lock_event_enter) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, lock_state_blocked));
    CHECK(calls_are(expected, 3u));
    CHECK(last_timer == LOCK_BLOCK_TIME_S);
    CHECK(lock.failed_attempts == 0u);
    CHECK(press(&fsm, secret[0]) == efsm_result_no_transition);
    CHECK(send(&fsm, lock_event_enter) == efsm_result_no_transition);
}

/**
 * @brief Verifies that the timeout means a different thing in each state.
 */
static void timeout_depends_on_state(void)
{
    static const char *const relock[] = {"release_solenoid", "cancel_timer"};
    static const char *const unblock[] = {"hide_blocked", "cancel_timer"};
    efsm_t fsm = {0};
    lock_context_t lock;
    unsigned attempt;

    start(&fsm, &lock);
    CHECK(send(&fsm, lock_event_timeout) == efsm_result_no_transition);

    CHECK(press(&fsm, secret[0]) == efsm_result_transitioned);
    CHECK(send(&fsm, lock_event_timeout) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, lock_state_locked));
    CHECK(lock.entered_length == 0u);
    CHECK(lock.failed_attempts == 0u);

    CHECK(type_code(&fsm, secret) == efsm_result_transitioned);
    call_count = 0u;
    CHECK(send(&fsm, lock_event_timeout) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, lock_state_locked));
    CHECK(calls_are(relock, 2u));

    for (attempt = 0u; attempt < LOCK_MAX_ATTEMPTS; ++attempt)
    {
        CHECK(type_code(&fsm, wrong) == efsm_result_transitioned);
    }
    CHECK(efsm_is_in_state(&fsm, lock_state_blocked));
    call_count = 0u;
    CHECK(send(&fsm, lock_event_timeout) == efsm_result_transitioned);
    CHECK(efsm_is_in_state(&fsm, lock_state_locked));
    CHECK(calls_are(unblock, 2u));
}

/**
 * @brief Verifies that deinitializing while unlocked locks the bolt again.
 */
static void deinit_while_unlocked_releases_solenoid(void)
{
    static const char *const expected[] = {"release_solenoid", "cancel_timer"};
    efsm_t fsm = {0};
    lock_context_t lock;

    start(&fsm, &lock);
    CHECK(type_code(&fsm, secret) == efsm_result_transitioned);
    call_count = 0u;
    CHECK(efsm_deinit(&fsm) == efsm_result_ok);
    CHECK(calls_are(expected, 2u));
}

/**
 * @brief Runs the lock tests.
 * @return `EXIT_SUCCESS` if every check passed, `EXIT_FAILURE` otherwise.
 */
int main(void)
{
    RUN_TEST(lock_starts_locked);
    RUN_TEST(digits_are_stored);
    RUN_TEST(extra_and_invalid_digits_are_ignored);
    RUN_TEST(right_code_unlocks);
    RUN_TEST(wrong_code_counts_attempt);
    RUN_TEST(incomplete_code_is_wrong);
    RUN_TEST(third_wrong_code_blocks);
    RUN_TEST(timeout_depends_on_state);
    RUN_TEST(deinit_while_unlocked_releases_solenoid);
    return test_report();
}
