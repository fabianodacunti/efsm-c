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

efsm_result_t efsm_validate_definition(const efsm_definition_t *definition,
                                       efsm_validation_issue_t *issue)
{
    size_t i;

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

    set_issue(issue, efsm_validation_none, SIZE_MAX, SIZE_MAX);
    return efsm_result_ok;
}
