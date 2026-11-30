# Runs a program and compares its standard output with an expected file.
# Used by CTest (see tests/CMakeLists.txt):
#   cmake -DPROGRAM=<exe> -DEXPECTED=<file> -DACTUAL=<file> -P CompareOutput.cmake

execute_process(COMMAND "${PROGRAM}"
                OUTPUT_VARIABLE actual
                RESULT_VARIABLE exit_code)
if(NOT exit_code EQUAL 0)
  message(FATAL_ERROR "${PROGRAM} exited with code ${exit_code}")
endif()

file(READ "${EXPECTED}" expected)
if(NOT actual STREQUAL expected)
  file(WRITE "${ACTUAL}" "${actual}")
  message(FATAL_ERROR
    "Standard output differs from the expected output.\n"
    "  expected: ${EXPECTED}\n"
    "  actual:   ${ACTUAL}\n"
    "Compare them with: diff \"${EXPECTED}\" \"${ACTUAL}\"")
endif()
message(STATUS "Standard output matches ${EXPECTED}")
