# Fails if OBJECTS define code (text symbols: nm types T, t, W, w) that the library compiles once: std::format
# machinery (libstdc++'s std::__format or libc++'s std::__1::__format), the argument parser, the runner or a formatter.
# Read-only data a standard header instantiates for its own checks is not code and is not counted.
foreach(object IN LISTS OBJECTS)
  execute_process(COMMAND ${NM} -C --defined-only ${object} OUTPUT_VARIABLE symbols RESULT_VARIABLE code)
  if(NOT code EQUAL 0)
    message(FATAL_ERROR "${NM} failed on ${object}")
  endif()
  string(REGEX MATCHALL "[^\n]* [TtWw] [^\n]*(std::(__1::)?__format|argparse::|CppSpec::Runner|CppSpec::Formatters)[^\n]*" found "${symbols}")
  if(found)
    list(JOIN found "\n" lines)
    message(FATAL_ERROR "${object} defines framework code:\n${lines}")
  endif()
endforeach()
