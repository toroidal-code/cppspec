if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  add_compile_options(-Wno-unused-parameter -Wno-missing-template-arg-list-after-template-kw -Wno-missing-template-keyword -Wno-unknown-warning-option)
endif()

discover_specs(${CMAKE_CURRENT_SOURCE_DIR} TRUE)

# An unknown --format is refused by the argument parser, which exits non-zero.
add_test(NAME runner_spec_rejects_unknown_format COMMAND runner_spec --format z)
set_tests_properties(runner_spec_rejects_unknown_format PROPERTIES WILL_FAIL TRUE)

# Nothing prints after a spec's last example: no formatter object lives beyond the runner.
add_test(NAME progress_spec_prints_nothing_at_exit
         COMMAND ${CMAKE_COMMAND} -DSPEC=$<TARGET_FILE:progress_spec> -P ${CMAKE_CURRENT_SOURCE_DIR}/check_no_exit_output.cmake)
