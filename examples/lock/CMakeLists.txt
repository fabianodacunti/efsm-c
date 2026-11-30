# Electronic lock example.
add_library(lock STATIC lock.c)
target_include_directories(lock PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(lock PUBLIC efsm PRIVATE efsm_warnings)

add_executable(lock_demo main.c)
target_link_libraries(lock_demo PRIVATE lock efsm_warnings)

if(EFSM_BUILD_TESTS)
    # The demo must run to completion.
    add_test(NAME lock_demo COMMAND lock_demo)

    add_executable(test_lock test_lock.c)
    target_include_directories(test_lock PRIVATE ${PROJECT_SOURCE_DIR}/tests)
    target_link_libraries(test_lock PRIVATE lock efsm_warnings)
    add_test(NAME test_lock COMMAND test_lock)
endif()
