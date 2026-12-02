/**
 * @file efsm.c
 * @brief Implementation of efsm.
 *
 * @details Implements the functions declared in efsm.h, where they are
 * documented. The private functions are documented here. The file uses only
 * the standard headers included by efsm.h.
 *
 * @author Fabiano D'Acunti
 */

#include "efsm.h"

/**
 * @brief Fills a validation issue when the caller provided one.
 * @param issue         Issue to fill; may be `NULL`.
 * @param code          Problem category.
 * @param index         Index of the offending table entry, or `SIZE_MAX`.
 * @param related_index Index of the related table entry, or `SIZE_MAX`.
 */
static void set_issue(efsm_validation_issue_t *issue, efsm_validation_error_t code,
                      size_t index, size_t related_index)
{
    if (issue != NULL)
    {
        issue->code = code;
        issue->index = index;
        issue->related_index = related_index;
    }
}

/**
 * @brief Finds a state identifier in the state table.
 * @param definition Definition to search; its state table is not `NULL`.
 * @param state      State identifier to find.
 * @return Index of the first entry with that identifier, or `SIZE_MAX` if no
 *         entry has it.
 */
static size_t find_state_index(const efsm_definition_t *definition, efsm_state_t state)
{
    size_t i;

    for (i = 0u; i < definition->state_count; ++i)
    {
        if (definition->states[i].state == state)
        {
            return i;
        }
    }
    return SIZE_MAX;
}

/**
 * @brief Checks one transition: checks 6 to 8 of efsm_validate_definition().
 * @param definition    Definition being validated; checks 1 to 5 passed.
 * @param index         Index of the transition in the transition table.
 * @param related_index Receives the index of the related entry, or `SIZE_MAX`.
 * @return The category of the first failing check, or ::efsm_validation_none.
 */
static efsm_validation_error_t check_transition(const efsm_definition_t *definition,
                                                size_t index, size_t *related_index)
{
    const efsm_transition_def_t *transition = &definition->transitions[index];
    size_t earlier;

    *related_index = SIZE_MAX;

    if (find_state_index(definition, transition->source) == SIZE_MAX)
    {
        return efsm_validation_source_missing;
    }
    if (find_state_index(definition, transition->target) == SIZE_MAX)
    {
        return efsm_validation_target_missing;
    }

    /* An unguarded transition is always enabled, so a later one with the same
     * source and event could never be selected. */
    for (earlier = 0u; earlier < index; ++earlier)
    {
        const efsm_transition_def_t *other = &definition->transitions[earlier];

        if ((other->source == transition->source) && (other->event == transition->event) &&
            (other->guard == NULL))
        {
            *related_index = earlier;
            return efsm_validation_unreachable_transition;
        }
    }
    return efsm_validation_none;
}

efsm_result_t efsm_validate_definition(const efsm_definition_t *definition,
                                       efsm_validation_issue_t *issue)
{
    size_t i;
    size_t related; /* Related index reported by check_transition(). */
    efsm_validation_error_t code;

    if (definition == NULL)
    {
        set_issue(issue, efsm_validation_invalid_argument, SIZE_MAX, SIZE_MAX);
        return efsm_result_invalid_argument;
    }

    if (definition->state_count == 0u)
    {
        set_issue(issue, efsm_validation_no_states, SIZE_MAX, SIZE_MAX);
        return efsm_result_invalid_definition;
    }

    /* A transition table may be NULL only when it has no entries. */
    if ((definition->states == NULL) ||
        ((definition->transitions == NULL) && (definition->transition_count > 0u)))
    {
        set_issue(issue, efsm_validation_missing_table, SIZE_MAX, SIZE_MAX);
        return efsm_result_invalid_definition;
    }

    /* find_state_index() returns the first occurrence, so an earlier index
     * means that entry i repeats an identifier already seen. */
    for (i = 1u; i < definition->state_count; ++i)
    {
        size_t first = find_state_index(definition, definition->states[i].state);

        if (first < i)
        {
            set_issue(issue, efsm_validation_duplicate_state, i, first);
            return efsm_result_invalid_definition;
        }
    }

    if (find_state_index(definition, definition->initial_state) == SIZE_MAX)
    {
        set_issue(issue, efsm_validation_initial_state_missing, SIZE_MAX, SIZE_MAX);
        return efsm_result_invalid_definition;
    }

    for (i = 0u; i < definition->transition_count; ++i)
    {
        code = check_transition(definition, i, &related);
        if (code != efsm_validation_none)
        {
            set_issue(issue, code, i, related);
            return efsm_result_invalid_definition;
        }
    }

    set_issue(issue, efsm_validation_none, SIZE_MAX, SIZE_MAX);
    return efsm_result_ok;
}

/**
 * @brief Calls an optional callback.
 * @param callback Callback to call; nothing happens when it is `NULL`.
 * @param context  Application context passed to the callback.
 * @param event    Event being processed, or `NULL` for lifecycle operations.
 */
static void run_callback(efsm_action_fn callback, void *context, const efsm_event_data_t *event)
{
    if (callback != NULL)
    {
        callback(context, event);
    }
}

/**
 * @brief Returns the definition of the active state.
 * @param fsm Initialized instance.
 * @return The entry of the state table for the active state.
 */
static const efsm_state_def_t *current_state(const efsm_t *fsm)
{
    return &fsm->definition->states[fsm->state_index];
}

/**
 * @brief Finds the transition to execute for the active state and an event.
 *
 * @details Examines the candidates in table order and returns the first
 * enabled one, whose guard is `NULL` or returns `true`. Later entries are not
 * examined, so their guards are not called.
 *
 * @param fsm   Initialized instance.
 * @param event Event being dispatched.
 * @return The selected transition, or `NULL` when there is none.
 */
static const efsm_transition_def_t *select_transition(const efsm_t *fsm,
                                                      const efsm_event_data_t *event)
{
    const efsm_definition_t *definition = fsm->definition;
    efsm_state_t state = current_state(fsm)->state;
    size_t i;

    for (i = 0u; i < definition->transition_count; ++i)
    {
        const efsm_transition_def_t *transition = &definition->transitions[i];

        /* The guard is called only for a candidate. */
        if ((transition->source == state) && (transition->event == event->event) &&
            ((transition->guard == NULL) || transition->guard(fsm->context, event)))
        {
            return transition;
        }
    }
    return NULL;
}

/**
 * @brief Runs an external transition: exit, action, change of state, entry.
 * @param fsm        Initialized instance, in the source state.
 * @param transition Transition to run.
 * @param event      Event being dispatched, passed to every callback.
 */
static void run_external(efsm_t *fsm, const efsm_transition_def_t *transition,
                         const efsm_event_data_t *event)
{
    run_callback(current_state(fsm)->exit, fsm->context, event);
    run_callback(transition->action, fsm->context, event);
    fsm->state_index = find_state_index(fsm->definition, transition->target);
    run_callback(current_state(fsm)->entry, fsm->context, event);
}

efsm_result_t efsm_init(efsm_t *fsm, const efsm_definition_t *definition, void *context)
{
    /* Nothing is modified before all the checks pass. */
    if ((fsm == NULL) || (definition == NULL))
    {
        return efsm_result_invalid_argument;
    }
    if (fsm->processing)
    {
        return efsm_result_busy;
    }
    if (fsm->initialized)
    {
        return efsm_result_already_initialized;
    }
    if (efsm_validate_definition(definition, NULL) != efsm_result_ok)
    {
        return efsm_result_invalid_definition;
    }

    fsm->definition = definition;
    fsm->context = context;
    fsm->state_index = find_state_index(definition, definition->initial_state);
    fsm->initialized = true;

    /* The instance is already in the initial state, so the entry callback
     * observes it through the queries. */
    fsm->processing = true;
    run_callback(current_state(fsm)->entry, context, NULL);
    fsm->processing = false;
    return efsm_result_ok;
}

efsm_result_t efsm_dispatch(efsm_t *fsm, const efsm_event_data_t *event)
{
    const efsm_transition_def_t *transition;

    /* Nothing is modified before all the checks pass. */
    if ((fsm == NULL) || (event == NULL) || ((event->data == NULL) && (event->data_size > 0u)))
    {
        return efsm_result_invalid_argument;
    }
    if (fsm->processing)
    {
        return efsm_result_busy;
    }
    if (!fsm->initialized)
    {
        return efsm_result_not_initialized;
    }

    /* Guards and callbacks run with processing set, so calls they make to this
     * instance return busy. */
    fsm->processing = true;
    transition = select_transition(fsm, event);
    if (transition == NULL)
    {
        fsm->processing = false;
        return efsm_result_no_transition;
    }
    if (transition->target == transition->source)
    {
        /* Internal transition: no exit, no entry, no change of state. */
        run_callback(transition->action, fsm->context, event);
    }
    else
    {
        run_external(fsm, transition, event);
    }
    fsm->processing = false;
    return efsm_result_transitioned;
}

efsm_result_t efsm_reset(efsm_t *fsm)
{
    /* Nothing is modified before all the checks pass. */
    if (fsm == NULL)
    {
        return efsm_result_invalid_argument;
    }
    if (fsm->processing)
    {
        return efsm_result_busy;
    }
    if (!fsm->initialized)
    {
        return efsm_result_not_initialized;
    }

    /* Lifecycle callbacks receive a NULL event. No transition action runs, and
     * the initial state is entered again even when it is already active. */
    fsm->processing = true;
    run_callback(current_state(fsm)->exit, fsm->context, NULL);
    fsm->state_index = find_state_index(fsm->definition, fsm->definition->initial_state);
    run_callback(current_state(fsm)->entry, fsm->context, NULL);
    fsm->processing = false;
    return efsm_result_ok;
}

efsm_result_t efsm_deinit(efsm_t *fsm)
{
    /* Nothing is modified before all the checks pass. */
    if (fsm == NULL)
    {
        return efsm_result_invalid_argument;
    }
    if (fsm->processing)
    {
        return efsm_result_busy;
    }
    if (!fsm->initialized)
    {
        return efsm_result_not_initialized;
    }

    /* The exit callback still sees an initialized instance in its state; the
     * references are cleared only afterwards. */
    fsm->processing = true;
    run_callback(current_state(fsm)->exit, fsm->context, NULL);
    fsm->initialized = false;
    fsm->definition = NULL;
    fsm->context = NULL;
    fsm->state_index = SIZE_MAX;
    fsm->processing = false;
    return efsm_result_ok;
}

efsm_result_t efsm_get_state(const efsm_t *fsm, efsm_state_t *state)
{
    if ((fsm == NULL) || (state == NULL))
    {
        return efsm_result_invalid_argument;
    }
    if (!fsm->initialized)
    {
        return efsm_result_not_initialized;
    }
    *state = current_state(fsm)->state;
    return efsm_result_ok;
}

bool efsm_is_in_state(const efsm_t *fsm, efsm_state_t state)
{
    return (fsm != NULL) && fsm->initialized && (current_state(fsm)->state == state);
}

bool efsm_is_initialized(const efsm_t *fsm)
{
    return (fsm != NULL) && fsm->initialized;
}

bool efsm_is_processing(const efsm_t *fsm)
{
    return (fsm != NULL) && fsm->processing;
}
