cmake_minimum_required(VERSION 3.14)
project(TargetsDemo VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# INTERFACE 库（纯头文件）
add_library(vector_math INTERFACE)
target_include_directories(vector_math INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/vector_math/include
)

# 静态库，PUBLIC 依赖 vector_math
add_library(matrix_math STATIC matrix_math/src/mat4.cpp)
target_include_directories(matrix_math
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/matrix_math/include
)
target_link_libraries(matrix_math PUBLIC vector_math)
target_compile_options(matrix_math PRIVATE -Wall -Wextra)

# 可执行文件，PRIVATE 依赖 matrix_math
# vec3.h 通过 matrix_math -> vector_math 的 PUBLIC 链传播
add_executable(geoapp app/main.cpp)
target_link_libraries(geoapp PRIVATE matrix_math)
