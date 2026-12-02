# LED example.
add_library(led STATIC led.c)
target_include_directories(led PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(led PUBLIC efsm PRIVATE efsm_warnings)

add_executable(led_demo main.c)
target_link_libraries(led_demo PRIVATE led efsm_warnings)

if(EFSM_BUILD_TESTS)
    # The demo must run to completion.
    add_test(NAME led_demo COMMAND led_demo)

    add_executable(test_led test_led.c)
    target_include_directories(test_led PRIVATE ${PROJECT_SOURCE_DIR}/tests)
    target_link_libraries(test_led PRIVATE led efsm_warnings)
    add_test(NAME test_led COMMAND test_led)
endif()
