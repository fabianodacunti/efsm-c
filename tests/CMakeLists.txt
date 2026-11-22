# Each test is a standalone program run by CTest.
function(efsm_add_test name)
    add_executable(${name} ${name}.c)
    target_link_libraries(${name} PRIVATE efsm efsm_warnings)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

efsm_add_test(test_definition)
efsm_add_test(test_lifecycle)
efsm_add_test(test_dispatch)
efsm_add_test(test_callbacks)
efsm_add_test(test_busy)
