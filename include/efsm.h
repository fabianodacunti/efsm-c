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

#ifdef __cplusplus
}
#endif

#endif /* EFSM_H */
