cmake_minimum_required(VERSION 3.14)
project(FetchContentDemo VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(calc_app src/main.cpp)
target_include_directories(calc_app PRIVATE src)

# 测试
option(BUILD_TESTING "Build tests" ON)
if(BUILD_TESTING)
    include(FetchContent)

    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.14.0
    )

    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    enable_testing()
    include(GoogleTest)

    add_executable(calc_tests tests/test_calculator.cpp)
    target_link_libraries(calc_tests PRIVATE GTest::gtest_main)
    target_compile_options(calc_tests PRIVATE -Wall -Wextra)

    gtest_discover_tests(calc_tests)
endif()
