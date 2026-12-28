cmake_minimum_required(VERSION 3.21)

project(cfg VERSION 0.1.0 LANGUAGES CXX)
add_library(cfg INTERFACE)
add_library(cfg::cfg ALIAS cfg)

target_include_directories(cfg INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# The library's public headers require C++23
target_compile_features(cfg INTERFACE cxx_std_23)

if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.24)
    set(CMAKE_COLOR_DIAGNOSTICS ON)
endif()

# Tests
option(BUILD_TESTING "Build tests" ${PROJECT_IS_TOP_LEVEL})
include(CTest)

if(BUILD_TESTING)
    add_executable(ini_tests
        tests/ini_tests.cpp
    )

    target_link_libraries(ini_tests PRIVATE cfg)

    target_include_directories(ini_tests SYSTEM PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/test_deps"
    )

    if(MSVC)
        target_compile_options(ini_tests PRIVATE /W4 /WX)
    else()
        target_compile_options(ini_tests PRIVATE
            -Wall -Wextra -Wpedantic -Werror
        )
    endif()

    add_test(NAME ini_tests COMMAND ini_tests)
endif()
