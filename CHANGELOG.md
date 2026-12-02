# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.0] - 2026-12-02

### Added

- Flat, table-driven state machines with one active state per instance.
- `efsm_validate_definition()`, with the category and location of the first
  problem found in the tables.
- `efsm_init()`, `efsm_reset()` and `efsm_deinit()`, with `entry` and `exit`
  callbacks that receive `event == NULL`.
- `efsm_dispatch()`: transitions selected in table order, optional guards,
  transition actions, external and internal transitions, optional payload.
- Rejection of calls made from the callbacks of the same instance
  (`efsm_result_busy`).
- Queries: `efsm_get_state()`, `efsm_is_in_state()`, `efsm_is_initialized()`
  and `efsm_is_processing()`.
- Macros `EFSM_COUNT()` and `EFSM_DEFINITION()`.
- Examples: LED, automatic door and electronic lock.
- CMake build, tests run by CTest, and CI with GCC and Clang.
