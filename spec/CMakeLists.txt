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

# The headers keep framework code in the library: a spec's object holds no std::format machinery, argument parser,
# runner or formatter. ELF symbol names are what the check reads, so it runs on Linux only.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  add_library(header_probe OBJECT probes/header_probe.cpp)
  target_link_libraries(header_probe PRIVATE c++spec)
  # Without a precompiled header, whose file would sit among the objects the check reads.
  set_target_properties(header_probe PROPERTIES CXX_STANDARD 23 CXX_STANDARD_REQUIRED YES DISABLE_PRECOMPILE_HEADERS ON)
  add_test(NAME headers_hold_no_framework_code
           COMMAND ${CMAKE_COMMAND} -DNM=${CMAKE_NM} "-DOBJECTS=$<TARGET_OBJECTS:header_probe>"
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/check_symbols.cmake)
endif()
