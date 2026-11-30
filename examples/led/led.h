/**
 * @file led.h
 * @brief LED example: a button toggles an LED.
 *
 * @details The machine has two states, `led_state_off` (initial) and
 * `led_state_on`. The event `led_event_button_pressed` toggles between them,
 * and the entry callback of each state switches the light output. It is the
 * smallest complete use of the library.
 *
 * @author Fabiano D'Acunti
 */

#ifndef LED_H
#define LED_H

#include "efsm.h"

/** States of the LED. */
typedef enum
{
    led_state_off = 1, /**< Light off; initial state. */
    led_state_on = 2   /**< Light on. */
} led_state_t;

/** Events of the LED. */
typedef enum
{
    led_event_button_pressed = 1 /**< The button was pressed. */
} led_event_t;

/** Application context of the LED, passed to efsm_init(). */
typedef struct
{
    bool light_on; /**< Light output: `true` while the light is on. */
} led_context_t;

/** Definition of the LED machine; the context must be a led_context_t. */
extern const efsm_definition_t led_definition;

#endif /* LED_H */
