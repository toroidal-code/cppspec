# Runs SPEC with --verbose and fails if the output ends in a blank line: nothing may print after the last example.
execute_process(COMMAND ${SPEC} --verbose OUTPUT_VARIABLE out RESULT_VARIABLE code)
if(NOT code EQUAL 0)
  message(FATAL_ERROR "${SPEC} exited ${code}")
endif()
if(out MATCHES "\r?\n\r?\n$")
  message(FATAL_ERROR "${SPEC} printed a blank line after its last example")
endif()
