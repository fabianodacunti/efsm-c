# efsm-c

**efsm** is a small, portable ISO C99 library for flat, event-driven, table-driven
finite state machines. The "e" stands for both *embedded* and *extended*: it is
meant for microcontrollers, and its machines are extended finite state machines
(EFSM), with guards, actions and an application context.

## Features

- Flat state machines with one active state per instance.
- Constant state and transition tables owned by the application, validated with
  the location of the first problem.
- Transitions selected in table order, with optional guards: the first enabled
  entry wins.
- External transitions (exit, action, entry) to another state, and internal
  transitions (action only) when the target is the source itself.
- Optional event payload, passed to every callback without copies.
- Initialization, administrative reset and deinitialization.
- Calls made from the callbacks of the same instance are rejected with
  `efsm_result_busy`.
- No dynamic allocation, I/O, hardware access or global state. The library uses
  only `<stdbool.h>`, `<stddef.h>` and `<stdint.h>`.

This version does not have hierarchical states, orthogonal regions, history,
event queues or timers. The application keeps queues, timers and hardware access
outside the library and delivers events to it.

## Usage

```c
#include <stdio.h>

#include "efsm.h"

enum { state_off = 1, state_on = 2 };
enum { event_toggle = 1 };

static void light_on(void *context, const efsm_event_data_t *event)
{
    (void)context;
    (void)event; /* NULL during efsm_init() and efsm_reset() */
    puts("light on");
}

static const efsm_state_def_t states[] = {
    /* state, entry, exit */
    {state_off, NULL, NULL},
    {state_on, light_on, NULL},
};

static const efsm_transition_def_t transitions[] = {
    /* source, event, guard, target, action */
    {state_off, event_toggle, NULL, state_on, NULL},
    {state_on, event_toggle, NULL, state_off, NULL},
};

static const efsm_definition_t led = EFSM_DEFINITION(states, transitions, state_off);

int main(void)
{
    efsm_t fsm = {0};
    const efsm_event_data_t toggle = {event_toggle, NULL, 0};

    if (efsm_init(&fsm, &led, NULL) != efsm_result_ok)
    {
        return 1;
    }
    efsm_dispatch(&fsm, &toggle); /* prints "light on" */
    return efsm_is_in_state(&fsm, state_on) ? 0 : 1;
}
```

Points of the contract to keep in mind:

- Zero-initialize every instance before its first `efsm_init()`.
- The definition is referenced, not copied: it must outlive the instance.
- `EFSM_DEFINITION()` and `EFSM_COUNT()` count the entries of arrays; they do not
  work with pointers.
- `entry` and `exit` receive `event == NULL` during `efsm_init()`,
  `efsm_reset()` and `efsm_deinit()`; check it before reading the event.
- Guards must have no side effects. Callbacks receive the context, not the
  instance; store a pointer to the instance in the context to query it.
- The library is not thread-safe: serialize all access to an instance.

## API

| Function | Purpose |
| -------- | ------- |
| `efsm_validate_definition()` | Checks a definition and locates the first problem. |
| `efsm_init()` | Validates the definition and enters the initial state. |
| `efsm_dispatch()` | Processes one event: at most one transition. |
| `efsm_reset()` | Leaves the current state and re-enters the initial state. |
| `efsm_deinit()` | Leaves the current state; the instance can be initialized again. |
| `efsm_get_state()` | Reads the current state. |
| `efsm_is_in_state()`, `efsm_is_initialized()`, `efsm_is_processing()` | Queries. |

The header `include/efsm.h` documents every type and function, including the
order of the error checks and of the validation checks.

## Building and testing

Requirements: a C99 compiler (GCC or Clang) and CMake 3.20 or later.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

| Option | Default | Effect |
| ------ | ------- | ------ |
| `EFSM_BUILD_TESTS` | `ON` | Builds the tests. |
| `EFSM_BUILD_EXAMPLES` | `ON` | Builds the examples and their tests. |
| `EFSM_WARNINGS_AS_ERRORS` | `OFF` | Adds `-Werror`; the CI turns it on. |

The library, the tests and the examples compile with
`-std=c99 -Wall -Wextra -Wpedantic`.

## Using the library in a project

Copy `include/efsm.h` and `src/efsm.c` into the project, or add the repository as
a CMake subdirectory and link the `efsm::efsm` target:

```cmake
set(EFSM_BUILD_TESTS OFF)
set(EFSM_BUILD_EXAMPLES OFF)
add_subdirectory(efsm-c)
target_link_libraries(app PRIVATE efsm::efsm)
```

## Examples

All examples run on a PC and use only the public API. Each one has a demo and
its own tests.

| Directory | Content |
| --------- | ------- |
| `examples/led/` | Two states toggled by a button: the smallest complete use of the library. |
| `examples/door/` | Automatic door: guards, a fault code payload, ordered recovery rows and a demo that prints a trace. |
| `examples/lock/` | Electronic lock: digits as payload, an internal transition that stores them, three ordered rows for the code and one timeout event whose meaning depends on the state. |

```sh
./build/examples/led/led_demo
./build/examples/door/door_demo
./build/examples/lock/lock_demo
```

## License

efsm-c is released under the [MIT License](LICENSE).
