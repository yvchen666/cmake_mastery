cmake_minimum_required(VERSION 3.14)
project(StaticLibDemo VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 静态库
add_library(strutils STATIC src/strutils.cpp)

target_include_directories(strutils
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(strutils PRIVATE -Wall -Wextra)

# 可执行文件
add_executable(strapp app/main.cpp)
target_link_libraries(strapp PRIVATE strutils)
