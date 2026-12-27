if(NOT DEFINED BUILD_DIR OR BUILD_DIR STREQUAL "")
    message(FATAL_ERROR "BUILD_DIR is required")
endif()
if(NOT DEFINED SOURCE_DIR OR SOURCE_DIR STREQUAL "")
    message(FATAL_ERROR "SOURCE_DIR is required")
endif()

set(COVERAGE_XML "${BUILD_DIR}/coverage.xml")
set(DIFF_REPORT "${BUILD_DIR}/coverage-diff.md")

execute_process(
    COMMAND "${CTEST_COMMAND}" --output-on-failure
    WORKING_DIRECTORY "${BUILD_DIR}"
    RESULT_VARIABLE ctest_result
)
if(NOT "${ctest_result}" STREQUAL "0")
    message(FATAL_ERROR "Tests failed with exit code ${ctest_result}")
endif()

find_program(GCOVR_EXECUTABLE NAMES gcovr)
if(NOT GCOVR_EXECUTABLE)
    message(FATAL_ERROR "gcovr not found; install pinned tools from requirements-dev.txt")
endif()

execute_process(
    COMMAND "${GCOVR_EXECUTABLE}"
        --root "${SOURCE_DIR}"
        --filter "include/"
        --xml "${COVERAGE_XML}"
        --print-summary
        "${BUILD_DIR}"
    WORKING_DIRECTORY "${SOURCE_DIR}"
    RESULT_VARIABLE gcovr_result
)
if(NOT "${gcovr_result}" STREQUAL "0")
    message(FATAL_ERROR "gcovr failed with exit code ${gcovr_result}")
endif()

if(NOT DEFINED ENV{DIFF_BASE} OR "$ENV{DIFF_BASE}" STREQUAL "")
    return()
endif()

set(diff_base "$ENV{DIFF_BASE}")
set(coverage_min 80)
if(DEFINED ENV{COVERAGE_MIN} AND NOT "$ENV{COVERAGE_MIN}" STREQUAL "")
    set(coverage_min "$ENV{COVERAGE_MIN}")
endif()

find_program(DIFF_COVER_EXECUTABLE NAMES diff-cover)
if(NOT DIFF_COVER_EXECUTABLE)
    message(FATAL_ERROR "diff-cover not found; install pinned tools from requirements-dev.txt")
endif()

execute_process(
    COMMAND "${DIFF_COVER_EXECUTABLE}"
        "${COVERAGE_XML}"
        --compare-branch "${diff_base}"
        --fail-under "${coverage_min}"
        --format "markdown:${DIFF_REPORT}"
    WORKING_DIRECTORY "${SOURCE_DIR}"
    RESULT_VARIABLE diff_cover_result
)

if(DEFINED ENV{GITHUB_STEP_SUMMARY} AND NOT "$ENV{GITHUB_STEP_SUMMARY}" STREQUAL "")
    set(summary_content "## Changed-line coverage\n\n")
    if(EXISTS "${DIFF_REPORT}")
        file(READ "${DIFF_REPORT}" diff_report_content)
        string(APPEND summary_content "${diff_report_content}\n")
    else()
        string(APPEND summary_content "diff-cover did not produce a markdown report.\n")
    endif()
    file(APPEND "$ENV{GITHUB_STEP_SUMMARY}" "${summary_content}")
endif()

if(NOT "${diff_cover_result}" STREQUAL "0")
    message(FATAL_ERROR "diff-cover failed with exit code ${diff_cover_result}")
endif()
