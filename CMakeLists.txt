# Copyright (c) 2019 - Herman Polloni.
# This code is licensed under MIT license (see LICENSE for details)

cmake_minimum_required (VERSION 3.5)

project(netifacescpp)

set(CMAKE_CXX_STANDARD 14)

find_program(clang_tidy "clang-tidy")
if(clang_tidy)
    message("Clang-tidy found in ${clang_tidy}")
    set(CMAKE_CXX_CLANG_TIDY ${clang_tidy})
endif()

add_library(netifacescpp INTERFACE)
target_include_directories(netifacescpp INTERFACE include/)

add_executable(list_all examples/list_all.cc)
target_link_libraries(list_all netifacescpp)

include(CTest)
if(BUILD_TESTING)
    foreach(header basic_types provider netifaces)
        add_executable(test_include_${header} tests/include_${header}.cc)
        target_link_libraries(test_include_${header} netifacescpp)
        add_test(NAME include_${header} COMMAND test_include_${header})
    endforeach()

    add_executable(test_provider tests/test_provider.cc)
    target_link_libraries(test_provider netifacescpp)
    add_test(NAME provider_logic COMMAND test_provider)
endif()

option(NETIFACES_ENABLE_COVERAGE "Enable GCC/Clang coverage instrumentation" OFF)
if(NETIFACES_ENABLE_COVERAGE)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} --coverage -O0 -g")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")
    else()
        message(FATAL_ERROR "NETIFACES_ENABLE_COVERAGE requires GCC or Clang")
    endif()

    add_custom_target(coverage
        COMMAND ${CMAKE_COMMAND}
            -DBUILD_DIR=${CMAKE_BINARY_DIR}
            -DSOURCE_DIR=${CMAKE_SOURCE_DIR}
            -DCTEST_COMMAND=${CMAKE_CTEST_COMMAND}
            -P ${CMAKE_SOURCE_DIR}/cmake/RunCoverage.cmake
        USES_TERMINAL
        VERBATIM
    )
endif()
