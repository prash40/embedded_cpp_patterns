cmake_minimum_required(VERSION 3.14)
project(embedded_cpp_patterns CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra -Wpedantic)

# Header-only library target so consumers can simply
# target_link_libraries(your_app PRIVATE ecp)
add_library(ecp INTERFACE)
target_include_directories(ecp INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)

option(ECP_BUILD_TESTS "Build unit tests" ON)

if(ECP_BUILD_TESTS)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    )
    # Avoid overriding parent project's compiler/linker settings on Windows
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    enable_testing()

    add_executable(ecp_tests
        tests/raii_gpio_test.cpp
        tests/event_bus_test.cpp
        tests/device_state_machine_test.cpp
    )
    target_link_libraries(ecp_tests PRIVATE ecp gtest_main)

    include(GoogleTest)
    gtest_discover_tests(ecp_tests)
endif()
