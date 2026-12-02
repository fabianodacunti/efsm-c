# Automatic door example.
add_library(door STATIC door.c)
target_include_directories(door PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(door PUBLIC efsm PRIVATE efsm_warnings)

add_executable(door_demo main.c)
target_link_libraries(door_demo PRIVATE door efsm_warnings)

if(EFSM_BUILD_TESTS)
    # The demo must run to completion.
    add_test(NAME door_demo COMMAND door_demo)

    add_executable(test_door test_door.c)
    target_include_directories(test_door PRIVATE ${PROJECT_SOURCE_DIR}/tests)
    target_link_libraries(test_door PRIVATE door efsm_warnings)
    add_test(NAME test_door COMMAND test_door)
endif()
