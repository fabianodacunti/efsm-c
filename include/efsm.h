/**
 * @file efsm.h
 * @brief Public interface of efsm, a library of flat, event-driven,
 *        table-driven finite state machines.
 *
 * @details efsm implements a flat extended finite state machine (EFSM): one
 * active state per instance and transitions selected in table order. The
 * machine is described by constant tables owned by the application. The
 * library performs no dynamic allocation, no I/O and keeps no global state;
 * every operation runs synchronously in the caller's context.
 *
 * @author Fabiano D'Acunti
 */

#ifndef EFSM_H
#define EFSM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @name Version
 * @brief Library version. This is the only place where the version is defined.
 * @{
 */
#define EFSM_VERSION_MAJOR 1 /**< Major version: incompatible API changes. */
#define EFSM_VERSION_MINOR 0 /**< Minor version: compatible additions. */
#define EFSM_VERSION_PATCH 0 /**< Patch version: compatible fixes. */
/** @} */

/**
 * @brief Application-defined state identifier.
 *
 * @details Values are chosen by the application, usually with an `enum`, and
 * must be unique within a definition. They do not need to match the position
 * of the state in the state table: state 500 may be the first entry.
 */
typedef uint16_t efsm_state_t;

/**
 * @brief Application-defined event identifier.
 *
 * @details Values are chosen by the application, usually with an `enum`.
 * efsm_dispatch() compares the identifier of the event it receives with the
 * `event` member of the transitions. Different machines may use the same
 * values.
 */
typedef uint16_t efsm_event_t;

/**
 * @brief Event delivered to efsm_dispatch(), with an optional opaque payload.
 *
 * @details The library does not interpret, copy or retain the event or its
 * payload, and passes the same pointer to every guard and callback. The event
 * and its payload must remain valid during the whole call to efsm_dispatch().
 *
 * | `data`     | `data_size` | Meaning                          |
 * | ---------- | ----------- | -------------------------------- |
 * | `NULL`     | 0           | No payload                       |
 * | not `NULL` | 0           | No payload; `data` is not read   |
 * | not `NULL` | > 0         | Payload                          |
 * | `NULL`     | > 0         | Rejected as an invalid argument  |
 *
 * @note The application knows the payload format from the event identifier and
 *       must check `data_size` before reading `data`.
 */
typedef struct
{
    efsm_event_t event; /**< Event identifier. */
    const void *data;   /**< Optional payload; passed unchanged to callbacks. */
    size_t data_size;   /**< Payload size in bytes; 0 means no payload. */
} efsm_event_data_t;

/**
 * @brief Guard: decides whether a transition is enabled.
 *
 * @details A guard is evaluated only while efsm_dispatch() looks for a
 * transition. It may be evaluated without its transition being executed, so it
 * must be a pure predicate: a check that only answers true or false and
 * changes nothing. It has no side effects, does not modify the context, the
 * definition or the instance, does not access hardware and calls no modifying
 * library function. The `const` context expresses this contract; the library
 * cannot enforce it at run time.
 *
 * @param context Application context given to efsm_init(); may be `NULL`.
 * @param event   Event being dispatched; never `NULL`.
 * @return `true` if the transition is enabled, `false` otherwise.
 */
typedef bool (*efsm_guard_fn)(const void *context, const efsm_event_data_t *event);

/**
 * @brief Transition action or state `entry` / `exit` callback.
 *
 * @details Actions may update the context, command hardware or record events.
 * They should be short and non-blocking. An action cannot report failure to the
 * library: failures are recorded in the context or reported through a new event
 * delivered by the application after the current call returns. The library
 * never rolls back side effects.
 *
 * @param context Application context given to efsm_init(); may be `NULL`.
 * @param event   Event being dispatched during a transition.
 *
 * @warning During efsm_init(), efsm_reset() and efsm_deinit(), `entry` and
 *          `exit` receive `event == NULL` (the event pointer itself, not only
 *          its payload). Every callback that reads `event` must check it for
 *          `NULL` first.
 */
typedef void (*efsm_action_fn)(void *context, const efsm_event_data_t *event);

/**
 * @brief Definition of one state, supplied by the application.
 */
typedef struct
{
    efsm_state_t state;   /**< State identifier, unique in the definition. */
    efsm_action_fn entry; /**< Called when the state is entered; may be `NULL`. */
    efsm_action_fn exit;  /**< Called when the state is left; may be `NULL`. */
} efsm_state_def_t;

/**
 * @brief Definition of one transition, supplied by the application.
 *
 * @details Transitions with the same source and event are examined in table
 * order and the first enabled one is executed. An unguarded entry is the
 * default alternative and must follow the guarded ones.
 *
 * The target decides the kind of the transition. When it differs from the
 * source, the transition is external: it runs the source state's `exit`, the
 * action, changes the current state and runs the target state's `entry`. When
 * it equals the source, the transition is internal: it runs only the action,
 * and `exit` and `entry` are not called.
 */
typedef struct
{
    efsm_state_t source;   /**< State in which the transition applies. */
    efsm_event_t event;    /**< Event that triggers the transition. */
    efsm_guard_fn guard;   /**< Enabling condition; `NULL` means always enabled. */
    efsm_state_t target;   /**< Next state; equal to `source` for an internal transition. */
    efsm_action_fn action; /**< Transition action; may be `NULL`. */
} efsm_transition_def_t;

/**
 * @brief State machine definition, supplied by the application.
 *
 * @details The definition and its tables belong to the application and should
 * be declared `static const`. The instance keeps a pointer to the definition,
 * which must therefore remain valid and unchanged while any instance uses it.
 * Several instances may share one definition.
 */
typedef struct
{
    const efsm_state_def_t *states;           /**< State table. */
    size_t state_count;                       /**< Number of entries in `states`. */
    const efsm_transition_def_t *transitions; /**< Transition table; may be `NULL` when `transition_count` is 0. */
    size_t transition_count;                  /**< Number of entries in `transitions`. */
    efsm_state_t initial_state;               /**< State entered by efsm_init() and efsm_reset(). */
} efsm_definition_t;

/**
 * @brief Number of elements of an array.
 * @param array An array; not a pointer.
 *
 * @warning For a pointer, `sizeof` gives the size of the pointer, so the result
 *          is wrong and the compiler does not warn.
 */
#define EFSM_COUNT(array) (sizeof(array) / sizeof((array)[0]))

/**
 * @brief Initializer of an efsm_definition_t built from two tables and the
 *        initial state; the counts come from EFSM_COUNT().
 * @param states        Array of efsm_state_def_t.
 * @param transitions   Array of efsm_transition_def_t.
 * @param initial_state Identifier of the initial state.
 *
 * @details Example:
 * @code
 * const efsm_definition_t door_definition =
 *     EFSM_DEFINITION(door_states, door_transitions, door_state_closed);
 * @endcode
 * Both tables must be arrays, not pointers. A machine without transitions
 * writes its definition member by member instead.
 */
#define EFSM_DEFINITION(states, transitions, initial_state) \
    {(states), EFSM_COUNT(states), (transitions), EFSM_COUNT(transitions), (initial_state)}

/**
 * @brief Result of a library operation.
 *
 * @details When several errors apply, every function reports the first one in
 * the same order: invalid arguments (::efsm_result_invalid_argument), then an
 * operation of the same instance in progress (::efsm_result_busy), then the
 * state of the instance (::efsm_result_already_initialized or
 * ::efsm_result_not_initialized), then the definition
 * (::efsm_result_invalid_definition).
 */
typedef enum
{
    efsm_result_ok = 0,              /**< Operation completed. */
    efsm_result_invalid_argument,    /**< A required pointer is `NULL` or an argument is inconsistent. */
    efsm_result_invalid_definition,  /**< The definition failed validation. */
    efsm_result_already_initialized, /**< efsm_init() called on an initialized instance. */
    efsm_result_not_initialized,     /**< The instance is not initialized. */
    efsm_result_transitioned,        /**< efsm_dispatch() executed a transition. */
    efsm_result_no_transition,       /**< efsm_dispatch() found no enabled transition; not an error. */
    efsm_result_busy                 /**< Called from a callback of the same instance. */
} efsm_result_t;

/**
 * @brief Category of the first problem found by definition validation.
 *
 * @details efsm_validate_definition() stores it in
 * efsm_validation_issue_t::code.
 */
typedef enum
{
    efsm_validation_none = 0,              /**< No problem: the definition is valid. */
    efsm_validation_invalid_argument,      /**< The definition pointer is `NULL`. */
    efsm_validation_no_states,             /**< `state_count` is 0. */
    efsm_validation_missing_table,         /**< `NULL` state table, or `NULL` transition table with entries. */
    efsm_validation_duplicate_state,       /**< A state identifier appears more than once. */
    efsm_validation_initial_state_missing, /**< `initial_state` is not in the state table. */
    efsm_validation_source_missing,        /**< A transition source is not in the state table. */
    efsm_validation_target_missing,        /**< A transition target is not in the state table. */
    efsm_validation_unreachable_transition /**< An earlier unguarded entry has the same source and event. */
} efsm_validation_error_t;

/**
 * @brief Category and location of the first problem found by definition
 *        validation.
 *
 * @details Filled by efsm_validate_definition(). The indexes are positions in
 * the state table or in the transition table, depending on the problem. For
 * example, a state table whose entries 1 and 3 have the same identifier gives
 * `code == efsm_validation_duplicate_state`, `index == 3` and
 * `related_index == 1`.
 */
typedef struct
{
    efsm_validation_error_t code; /**< Problem category; ::efsm_validation_none on success. */
    size_t index;                 /**< Index of the offending table entry; `SIZE_MAX` when not applicable. */
    size_t related_index;         /**< Index of the related entry; `SIZE_MAX` when not applicable. */
} efsm_validation_issue_t;

/**
 * @brief State machine instance.
 *
 * @details The structure is public only so that instances can have static or
 * automatic storage without dynamic allocation. All members are internal:
 * applications read and change an instance only through the library functions.
 * An instance must be zero-initialized (`efsm_t fsm = {0};` or static storage)
 * before its first initialization.
 *
 * The active state is kept as its index in the state table, so the library
 * reaches its identifier and its callbacks without a search. The structure
 * takes four words on common 32-bit and 64-bit targets.
 */
typedef struct
{
    const efsm_definition_t *definition; /**< Internal: definition in use; `NULL` when not initialized. */
    void *context;                       /**< Internal: application context passed to callbacks. */
    size_t state_index;                  /**< Internal: state table index of the active state; valid while initialized. */
    bool initialized;                    /**< Internal: `true` between efsm_init() and efsm_deinit(). */
    bool processing;                     /**< Internal: `true` while an operation runs callbacks. */
} efsm_t;

/**
 * @brief Checks a definition without initializing an instance.
 *
 * @details The checks run in this order and stop at the first problem found.
 * The issue code is `efsm_validation_` followed by the name in the table;
 * `index` and `related_index` locate the problem:
 *
 * | # | Check                                      | Code                    | Index      | Related   |
 * | - | ------------------------------------------ | ----------------------- | ---------- | --------- |
 * | 1 | `definition` is `NULL`                     | invalid_argument        | -          | -         |
 * | 2 | `state_count` is 0                         | no_states               | -          | -         |
 * | 3 | No state table, or no transition table     | missing_table           | -          | -         |
 * | 4 | A state identifier repeats an earlier one  | duplicate_state         | repeated   | first     |
 * | 5 | `initial_state` is not a defined state     | initial_state_missing   | -          | -         |
 * | 6 | A transition source is not a defined state | source_missing          | transition | -         |
 * | 7 | A transition target is not a defined state | target_missing          | transition | -         |
 * | 8 | Hidden by an earlier unguarded transition  | unreachable_transition  | transition | earlier   |
 *
 * A transition table may be `NULL` only when `transition_count` is 0. A
 * transition is hidden when an earlier one with the same source and event has
 * no guard, because that one is always selected first. Checks 6 to 8 run for
 * each transition, in table order, before the next transition is checked. A
 * dash means `SIZE_MAX`. Check 1 returns ::efsm_result_invalid_argument; every
 * other problem returns ::efsm_result_invalid_definition.
 * efsm_init() performs the same validation.
 * Validation proves the structure of the tables only: it cannot prove that
 * guards are correct or that two guards never overlap.
 *
 * @param definition Definition to check; may be `NULL`.
 * @param issue      Receives the category and location of the first problem,
 *                   or ::efsm_validation_none on success; may be `NULL`. When
 *                   it is not `NULL`, it is always filled, also on success.
 *                   Indexes that do not apply are set to `SIZE_MAX`.
 * @return ::efsm_result_ok if the definition is valid,
 *         ::efsm_result_invalid_argument if `definition` is `NULL`, or
 *         ::efsm_result_invalid_definition for any other problem.
 */
efsm_result_t efsm_validate_definition(const efsm_definition_t *definition,
                                       efsm_validation_issue_t *issue);

/**
 * @brief Initializes an instance and makes the initial state current.
 *
 * @details On success, the function validates the definition, stores the
 * definition pointer and the context, makes the initial state current and
 * marks the instance initialized. Then it calls the `entry` callback of the
 * initial state with `event == NULL`; during that call the instance is already
 * in the initial state and efsm_is_processing() returns `true`.
 *
 * Errors are checked in this order: `fsm` or `definition` is `NULL`, operation
 * of the same instance in progress, instance already initialized, invalid
 * definition. On error the instance is not modified and no callback runs.
 *
 * @param fsm        Instance to initialize. Before its first initialization it
 *                   must be zero-initialized (`efsm_t fsm = {0};` or static
 *                   storage).
 * @param definition Definition; it must remain valid and unchanged while the
 *                   instance uses it.
 * @param context    Application context passed to every callback; may be
 *                   `NULL`.
 * @return ::efsm_result_ok, ::efsm_result_invalid_argument, ::efsm_result_busy,
 *         ::efsm_result_already_initialized or ::efsm_result_invalid_definition.
 *
 * @warning An instance with indeterminate content violates the contract; the
 *          library cannot detect it.
 * @note The initial state must correspond to a known physical condition of the
 *       system. When it is not known (for example, the position of a
 *       mechanism), perform a homing or reference procedure before
 *       initialization.
 */
efsm_result_t efsm_init(efsm_t *fsm, const efsm_definition_t *definition, void *context);

/**
 * @brief Processes one event to completion.
 *
 * @details The transitions whose source is the current state and whose event
 * is `event->event` are candidates. They are examined in table order: a
 * candidate is enabled when its guard is `NULL` or returns `true`, and the
 * first enabled one is executed. Later entries are not examined and their
 * guards are not called. If no candidate is enabled, only the guards already
 * evaluated have run, the state does not change and
 * ::efsm_result_no_transition is returned; this is a normal result, not an
 * error.
 *
 * When the target differs from the source, the transition is external: it
 * runs the `exit` callback of the source state, the transition action, makes
 * the target current and runs the `entry` callback of the target. When the
 * target equals the source, the transition is internal: it runs only its
 * action and keeps the current state. Every callback receives `event`.
 *
 * Errors are checked in this order: `fsm` or `event` is `NULL` or the payload
 * is inconsistent (`data == NULL` with `data_size > 0`), operation of the same
 * instance in progress, instance not initialized. On error the instance is not
 * modified and no callback runs.
 *
 * @param fsm   Instance.
 * @param event Event and optional payload. It must remain valid during the
 *              call; the library does not copy or retain it.
 * @return ::efsm_result_transitioned, ::efsm_result_no_transition,
 *         ::efsm_result_invalid_argument, ::efsm_result_not_initialized or
 *         ::efsm_result_busy.
 * @note Each call executes at most one transition. The lookup is a linear scan
 *       of the transition table.
 */
efsm_result_t efsm_dispatch(efsm_t *fsm, const efsm_event_data_t *event);

/**
 * @brief Returns an instance to its initial state (administrative reset).
 *
 * @details Calls the `exit` callback of the current state, makes the initial
 * state current and calls its `entry` callback, both with `event == NULL`. No
 * transition action runs. The initial state is re-entered also when it is
 * already the current state. efsm_is_processing() returns `true` during the
 * callbacks.
 *
 * This is an administrative operation, distinct from an application event
 * named, for example, `RESET`, which efsm_dispatch() processes through the
 * transition table like any other event.
 *
 * Errors are checked in this order: `fsm == NULL`, operation of the same
 * instance in progress, instance not initialized. On error the instance is not
 * modified and no callback runs.
 *
 * @param fsm Instance.
 * @return ::efsm_result_ok, ::efsm_result_invalid_argument, ::efsm_result_busy
 *         or ::efsm_result_not_initialized.
 */
efsm_result_t efsm_reset(efsm_t *fsm);

/**
 * @brief Deinitializes an instance.
 *
 * @details Calls the `exit` callback of the current state with
 * `event == NULL`; during that call the instance is still initialized and in
 * that state. Then marks the instance not initialized and clears its
 * definition and context references. No memory is freed. The instance may be
 * initialized again with efsm_init().
 *
 * Errors are checked in this order: `fsm == NULL`, operation of the same
 * instance in progress, instance not initialized. On error the instance is not
 * modified and no callback runs.
 *
 * @param fsm Instance.
 * @return ::efsm_result_ok, ::efsm_result_invalid_argument, ::efsm_result_busy
 *         or ::efsm_result_not_initialized.
 */
efsm_result_t efsm_deinit(efsm_t *fsm);

/**
 * @brief Reads the current state of an instance.
 *
 * @details Called from a callback, it reports the state at that moment:
 *
 * | Moment                                              | Reported state              |
 * | --------------------------------------------------- | --------------------------- |
 * | efsm_init(), during `entry`                         | Initial state               |
 * | External transition, during guards, `exit`, action  | Source state                |
 * | External transition, during `entry`                 | Target state                |
 * | Internal transition, during guards and action       | Unchanged state             |
 * | efsm_reset(), during `exit`                         | State before the reset      |
 * | efsm_reset(), during `entry`                        | Initial state               |
 * | efsm_deinit(), during `exit`                        | State being left            |
 *
 * Errors are checked in this order: `fsm` or `state` is `NULL`, instance not
 * initialized.
 *
 * @param fsm   Instance to query.
 * @param state Receives the current state; not modified when an error is
 *              returned.
 * @return ::efsm_result_ok, ::efsm_result_invalid_argument or
 *         ::efsm_result_not_initialized.
 * @note This query may be called from the callbacks of the same instance.
 */
efsm_result_t efsm_get_state(const efsm_t *fsm, efsm_state_t *state);

/**
 * @brief Tells whether an instance is initialized and in a given state.
 * @param fsm   Instance to query; may be `NULL`.
 * @param state State identifier to compare with the current state.
 * @return `true` if the instance is initialized and its current state is
 *         `state`; `false` otherwise, also for a `NULL` instance.
 * @note This is a query, not a synchronization mechanism.
 */
bool efsm_is_in_state(const efsm_t *fsm, efsm_state_t state);

/**
 * @brief Tells whether an instance is initialized.
 * @param fsm Instance to query; may be `NULL`.
 * @return `true` if the instance is initialized; `false` otherwise, also for a
 *         `NULL` instance.
 * @note This is a query, not a synchronization mechanism.
 */
bool efsm_is_initialized(const efsm_t *fsm);

/**
 * @brief Tells whether an operation of the instance is running its callbacks.
 * @param fsm Instance to query; may be `NULL`.
 * @return `true` while an operation of the instance runs; `false` otherwise,
 *         also for a `NULL` instance.
 * @note This is a query, not a synchronization mechanism: the library is not
 *       thread-safe.
 */
bool efsm_is_processing(const efsm_t *fsm);

#ifdef __cplusplus
}
#endif

#endif /* EFSM_H */
