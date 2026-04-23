cmake_minimum_required(VERSION 3.14)
project(Hello VERSION 1.0.0 DESCRIPTION "Hello World" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(hello main.cpp)
