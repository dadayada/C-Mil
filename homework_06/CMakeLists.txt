cmake_minimum_required(VERSION 3.20)

project(drone_simulation CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(ballistics STATIC src/ballistics.cpp)
target_include_directories(ballistics PUBLIC include)
target_compile_options(ballistics PRIVATE -Wall -Wextra -pedantic)

add_executable(drone_simulation src/main.cpp)
target_link_libraries(drone_simulation PRIVATE ballistics)
target_compile_options(drone_simulation PRIVATE -Wall -Wextra -pedantic)

include(CTest)

if(NOT CMAKE_CROSSCOMPILING)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(googletest)

    add_executable(ballistics_tests tests/ballistics_test.cpp)
    target_link_libraries(ballistics_tests PRIVATE ballistics GTest::gtest_main)
    target_compile_options(ballistics_tests PRIVATE -Wall -Wextra -pedantic)

    include(GoogleTest)
    gtest_discover_tests(ballistics_tests)
endif()
