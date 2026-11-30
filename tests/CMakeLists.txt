# GoogleTest: use the installed version if available, otherwise download it.
find_package(GTest QUIET)
if(NOT GTest_FOUND)
  include(FetchContent)
  FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.15.2
    GIT_SHALLOW    TRUE)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
endif()
include(GoogleTest)

add_executable(bank_tests
  AccountStateTest.cpp
  AccountTest.cpp
  BankTest.cpp
  CommandTest.cpp
  MoneyTest.cpp
  ObserverTest.cpp
  StdoutTest.cpp
  VersionTest.cpp
)
target_link_libraries(bank_tests PRIVATE bank_core GTest::gtest_main)
# expected outputs for the standard output tests
target_compile_definitions(bank_tests PRIVATE
  BANK_EXPECTED_OUTPUT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/expected")
bank_enable_coverage(bank_tests)
gtest_discover_tests(bank_tests)

# Standard output test of the real program: run bank_demo and compare what it
# prints with tests/expected/bank_demo_output.txt.
add_test(NAME bank_demo.stdout
  COMMAND ${CMAKE_COMMAND}
          -DPROGRAM=$<TARGET_FILE:bank_demo>
          -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/expected/bank_demo_output.txt
          -DACTUAL=${CMAKE_CURRENT_BINARY_DIR}/bank_demo_actual_output.txt
          -P ${CMAKE_CURRENT_SOURCE_DIR}/CompareOutput.cmake)
