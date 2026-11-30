# API documentation with Doxygen.
#
#   cmake --build build --target docs      -> build/docs/html/index.html
#
# The comments in src/ use Doxygen syntax (/** @brief ... @param ... */).
# Undocumented classes, functions and parameters are reported as warnings;
# with -DBANK_DOCS_WARNINGS_AS_ERRORS=ON (used by the CI) they fail the build,
# so the documentation cannot silently fall behind the code.

option(BANK_DOCS_WARNINGS_AS_ERRORS "Fail the 'docs' target on Doxygen warnings" OFF)

find_package(Doxygen QUIET)
if(NOT DOXYGEN_FOUND)
  message(STATUS "Doxygen not found: the 'docs' target is not available")
  return()
endif()

set(DOXYGEN_PROJECT_NAME "BankSystem")
set(DOXYGEN_PROJECT_NUMBER ${PROJECT_VERSION})
set(DOXYGEN_PROJECT_BRIEF "${PROJECT_DESCRIPTION}")
set(DOXYGEN_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/docs)
set(DOXYGEN_USE_MDFILE_AS_MAINPAGE ${PROJECT_SOURCE_DIR}/README.md)
set(DOXYGEN_GENERATE_LATEX NO)
set(DOXYGEN_EXTRACT_ALL NO)            # do not hide missing documentation
set(DOXYGEN_EXTRACT_PRIVATE NO)
set(DOXYGEN_WARN_IF_UNDOCUMENTED YES)
set(DOXYGEN_WARN_NO_PARAMDOC YES)      # every parameter needs a @param
set(DOXYGEN_DISTRIBUTE_GROUP_DOC YES)
set(DOXYGEN_SORT_MEMBER_DOCS NO)       # keep declaration order
set(DOXYGEN_JAVADOC_AUTOBRIEF NO)
set(DOXYGEN_QUIET YES)
if(BANK_DOCS_WARNINGS_AS_ERRORS)
  set(DOXYGEN_WARN_AS_ERROR FAIL_ON_WARNINGS)
endif()

doxygen_add_docs(docs
  ${PROJECT_SOURCE_DIR}/README.md
  ${PROJECT_SOURCE_DIR}/src
  COMMENT "Generating the API documentation with Doxygen")
