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
#define EFSM_VERSION_MAJOR 0 /**< Major version: incompatible API changes. */
#define EFSM_VERSION_MINOR 1 /**< Minor version: compatible additions. */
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
 * order and the first one is executed.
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
} efsm_t;

#ifdef __cplusplus
}
#endif

#endif /* EFSM_H */
