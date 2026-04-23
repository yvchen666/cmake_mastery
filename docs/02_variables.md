# Module 02 — 变量·缓存·属性

## 2.1 变量基础

### 设置与读取

```cmake
# set 设置变量
set(MY_VAR "hello")

# 读取：用 ${} 展开
message(STATUS "Value: ${MY_VAR}")   # 输出: -- Value: hello

# 未定义变量展开为空字符串
message(STATUS "Undef: ${UNDEFINED_VAR}")  # 输出: -- Undef:
```

### 列表变量

CMake 的"列表"本质上是**分号分隔的字符串**：

```cmake
# 以下三种写法等价
set(SRCS "a.cpp;b.cpp;c.cpp")
set(SRCS a.cpp b.cpp c.cpp)      # 空格自动转分号
set(SRCS a.cpp;b.cpp;c.cpp)

# 列表操作
list(APPEND SRCS d.cpp)          # 追加
list(LENGTH SRCS len)            # 获取长度
list(GET SRCS 0 first)           # 获取第0个元素
list(REMOVE_ITEM SRCS b.cpp)     # 删除元素
list(SORT SRCS)                  # 排序

# 遍历列表
foreach(src ${SRCS})
    message(STATUS "Source: ${src}")
endforeach()
```

> ⚠️ 列表中有空格的路径必须加引号：`set(SRCS "path with space/foo.cpp")`

## 2.2 变量作用域

CMake 有三种作用域：

```mermaid
graph TD
    A[Function Scope\n函数局部变量] -->|PARENT_SCOPE| B[Directory Scope\n当前目录变量]
    B -->|add_subdirectory继承| C[子目录 Scope]
    B --> D[Cache Scope\n持久缓存变量]

    style A fill:#e8f4f8
    style B fill:#d4edda
    style D fill:#fff3cd
```

### 目录作用域（最常见）

```cmake
# 父目录 CMakeLists.txt
set(PARENT_VAR "from parent")
add_subdirectory(sub)

# sub/CMakeLists.txt
message(STATUS ${PARENT_VAR})   # 可以读到: "from parent"
set(CHILD_VAR "from child")     # 只在子目录有效

# 回到父目录后 CHILD_VAR 不可见
```

### 函数作用域

```cmake
function(my_func)
    set(LOCAL_VAR "inside")
    message(STATUS ${LOCAL_VAR})          # 可以读到

    # 要向上传递，用 PARENT_SCOPE
    set(RESULT "42" PARENT_SCOPE)
endfunction()

my_func()
message(STATUS ${RESULT})    # 42（通过PARENT_SCOPE传出）
message(STATUS ${LOCAL_VAR}) # 空（函数外不可见）
```

### macro vs function 作用域区别

```cmake
# macro 没有自己的作用域（类似文本替换）
macro(my_macro)
    set(MACRO_VAR "from macro")
endmacro()

my_macro()
message(STATUS ${MACRO_VAR})  # "from macro"（宏在调用者作用域）

# function 有自己的作用域
function(my_func)
    set(FUNC_VAR "from func")
endfunction()

my_func()
message(STATUS ${FUNC_VAR})   # 空！
```

## 2.3 缓存变量 (Cache Variables)

缓存变量存储在 `build/CMakeCache.txt`，**跨多次 cmake 配置持久化**。

### 定义缓存变量

```cmake
set(<变量名> <默认值> CACHE <类型> "<描述>" [FORCE])
```

类型：
| 类型 | 用途 | cmake-gui 显示 |
|------|------|----------------|
| `BOOL` | 开关选项 | 复选框 |
| `STRING` | 字符串 | 文本框 |
| `FILEPATH` | 文件路径 | 文件选择器 |
| `PATH` | 目录路径 | 目录选择器 |
| `INTERNAL` | 内部使用，不显示 | 隐藏 |

```cmake
# 定义可配置选项
set(MY_PORT 8080 CACHE STRING "Server port number")
set(ENABLE_SSL OFF CACHE BOOL "Enable SSL support")
set(INSTALL_DIR "/usr/local" CACHE PATH "Installation directory")
```

### option() — BOOL 缓存变量的语法糖

```cmake
# 等价于 set(ENABLE_TESTS OFF CACHE BOOL "Enable unit tests")
option(ENABLE_TESTS "Enable unit tests" OFF)

# 使用
if(ENABLE_TESTS)
    add_subdirectory(tests)
endif()
```

### 从命令行传入

```bash
cmake -B build -DENABLE_TESTS=ON -DMY_PORT=9090
```

### FORCE 关键字

```cmake
# 普通缓存变量：只在第一次配置时设置（之后用户可修改）
set(MY_VAR "default" CACHE STRING "desc")

# FORCE：每次配置都强制覆盖（不推荐，会覆盖用户设置）
set(MY_VAR "forced" CACHE STRING "desc" FORCE)
```

> ⚠️ 避免在正常代码中使用 `FORCE`，除非你明确知道需要。

### 普通变量 vs 缓存变量的优先级

```cmake
set(MY_VAR "cache_value" CACHE STRING "desc")
set(MY_VAR "normal_value")  # 普通变量遮盖缓存变量

message(STATUS ${MY_VAR})   # "normal_value"（普通变量优先）

unset(MY_VAR)               # 移除普通变量
message(STATUS ${MY_VAR})   # "cache_value"（露出缓存变量）
```

```mermaid
graph LR
    A[读取变量] --> B{普通变量存在?}
    B -->|是| C[返回普通变量值]
    B -->|否| D{缓存变量存在?}
    D -->|是| E[返回缓存变量值]
    D -->|否| F[返回空字符串]
```

## 2.4 环境变量

```cmake
# 读取环境变量（注意 $ENV{} 语法）
message(STATUS "PATH: $ENV{PATH}")
message(STATUS "HOME: $ENV{HOME}")

# 设置环境变量（只影响当前cmake进程）
set(ENV{MY_VAR} "value")
```

> ⚠️ 环境变量**不会被缓存**，每次配置都从系统环境读取。不要依赖它传递构建配置。

## 2.5 字符串操作

```cmake
set(STR "Hello, World!")

# 查找子串
string(FIND ${STR} "World" pos)
message(STATUS "pos: ${pos}")  # 7

# 替换
string(REPLACE "World" "CMake" NEW_STR ${STR})
message(STATUS ${NEW_STR})  # "Hello, CMake!"

# 大小写转换
string(TOUPPER ${STR} UPPER)
string(TOLOWER ${STR} LOWER)

# 获取长度
string(LENGTH ${STR} len)

# 正则匹配
string(REGEX MATCH "[0-9]+" num "abc123def")
message(STATUS ${num})  # 123

# 正则替换
string(REGEX REPLACE "[aeiou]" "*" result "hello world")
message(STATUS ${result})  # h*ll* w*rld

# 截取子串
string(SUBSTRING ${STR} 0 5 sub)
message(STATUS ${sub})  # Hello
```

## 2.6 条件语句

```cmake
if(<条件>)
    ...
elseif(<条件>)
    ...
else()
    ...
endif()
```

### 条件类型

```cmake
# 布尔值
if(ON)  if(TRUE)  if(YES)  if(1)   # 真
if(OFF) if(FALSE) if(NO)  if(0)    # 假
if("")  if("0")  if("FALSE")       # 假（特殊字符串）

# 变量是否定义
if(DEFINED MY_VAR)
if(NOT DEFINED MY_VAR)

# 字符串/数字比较
if(MY_VAR STREQUAL "hello")
if(MY_VAR STRLESS "b")
if(NUM_VAR EQUAL 42)
if(NUM_VAR LESS 100)
if(NUM_VAR GREATER 10)
if(NUM_VAR LESS_EQUAL 100)  # CMake 3.7+

# 版本比较
if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.14")

# 文件/路径存在
if(EXISTS "/path/to/file")
if(IS_DIRECTORY "/path/to/dir")
if(IS_ABSOLUTE "${MY_PATH}")

# 正则匹配
if(MY_VAR MATCHES "^[0-9]+$")

# 列表包含
if("item" IN_LIST MY_LIST)         # CMake 3.3+
```

### 逻辑运算

```cmake
if(A AND B)
if(A OR B)
if(NOT A)
if((A OR B) AND C)  # 括号改变优先级
```

## 2.7 循环

### foreach

```cmake
# 遍历列表
foreach(item a b c d)
    message(STATUS ${item})
endforeach()

# 遍历范围（类似Python range）
foreach(i RANGE 5)        # 0 1 2 3 4 5
    message(STATUS ${i})
endforeach()

foreach(i RANGE 2 10 2)   # 2 4 6 8 10（起始 结束 步长）
    message(STATUS ${i})
endforeach()

# 遍历多个列表（zip）
set(KEYS   a b c)
set(VALUES 1 2 3)
foreach(key val IN ZIP_LISTS KEYS VALUES)  # CMake 3.17+
    message(STATUS "${key} = ${val}")
endforeach()
```

### while

```cmake
set(i 0)
while(i LESS 5)
    message(STATUS "i = ${i}")
    math(EXPR i "${i} + 1")
endwhile()
```

## 2.8 目标属性 (Target Properties)

每个目标（target）有一组属性，控制编译/链接行为：

```cmake
add_executable(myapp main.cpp)

# 设置属性
set_target_properties(myapp PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    OUTPUT_NAME "my_application"     # 输出文件名
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# 读取属性
get_target_property(std myapp CXX_STANDARD)
message(STATUS "C++ Standard: ${std}")
```

### 常用目标属性

| 属性 | 含义 |
|------|------|
| `CXX_STANDARD` | C++标准 (11/14/17/20) |
| `CXX_STANDARD_REQUIRED` | 是否强制要求标准 |
| `OUTPUT_NAME` | 输出文件名（不含扩展名） |
| `RUNTIME_OUTPUT_DIRECTORY` | 可执行文件输出目录 |
| `LIBRARY_OUTPUT_DIRECTORY` | 动态库输出目录 |
| `ARCHIVE_OUTPUT_DIRECTORY` | 静态库输出目录 |
| `COMPILE_OPTIONS` | 额外编译选项 |
| `LINK_LIBRARIES` | 链接的库（不推荐直接设置，用target_link_libraries） |
| `INCLUDE_DIRECTORIES` | 头文件搜索路径 |
| `POSITION_INDEPENDENT_CODE` | 启用 -fPIC |

## 2.9 目录属性

影响目录内所有目标的属性：

```cmake
# 设置当前目录的属性
set_directory_properties(PROPERTIES CLEAN_NO_CUSTOM TRUE)

# 读取目录属性
get_directory_property(value CLEAN_NO_CUSTOM)

# 更常见：用来设置全局编译选项
add_compile_options(-Wall -Wextra)         # 影响当前目录及子目录
add_compile_definitions(MY_DEBUG=1)        # 添加宏定义
include_directories(${CMAKE_SOURCE_DIR}/include)  # 添加包含路径（不推荐）
```

> ⚠️ `include_directories()` 和 `add_compile_options()` 是"全局"的，会影响目录内所有目标。
> 💡 **推荐使用 `target_*` 系列命令**，精确控制作用范围（Module 03 详述）。

## 2.10 cmake_path — 路径操作 (CMake 3.20+)

```cmake
set(p "/home/user/project/src/main.cpp")

cmake_path(GET p FILENAME  fname)    # main.cpp
cmake_path(GET p STEM      stem)     # main
cmake_path(GET p EXTENSION ext)      # .cpp
cmake_path(GET p PARENT_PATH parent) # /home/user/project/src

cmake_path(APPEND result "/home/user" "project" "main.cpp")
# result = /home/user/project/main.cpp
```

### 旧式路径操作（CMake < 3.20）

```cmake
get_filename_component(fname "/path/to/main.cpp" NAME)        # main.cpp
get_filename_component(stem  "/path/to/main.cpp" NAME_WE)     # main
get_filename_component(ext   "/path/to/main.cpp" EXT)         # .cpp
get_filename_component(dir   "/path/to/main.cpp" DIRECTORY)   # /path/to
```

## 2.11 实战：可配置构建系统

```cmake
cmake_minimum_required(VERSION 3.14)
project(ConfigurableApp VERSION 2.0 LANGUAGES CXX)

# ── 用户可配置的选项 ──────────────────────────────────────────
option(ENABLE_TESTS   "Build unit tests"        OFF)
option(ENABLE_ASAN    "Enable AddressSanitizer"  OFF)
option(BUILD_SHARED   "Build shared libraries"   OFF)

set(LOG_LEVEL "INFO" CACHE STRING "Logging level: DEBUG/INFO/WARN/ERROR")
set_property(CACHE LOG_LEVEL PROPERTY STRINGS DEBUG INFO WARN ERROR)

# ── 根据选项调整构建 ──────────────────────────────────────────
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(BUILD_SHARED_LIBS ${BUILD_SHARED})

# 打印配置摘要
message(STATUS "")
message(STATUS "=== Build Configuration ===")
message(STATUS "  Version:      ${PROJECT_VERSION}")
message(STATUS "  Build type:   ${CMAKE_BUILD_TYPE}")
message(STATUS "  Tests:        ${ENABLE_TESTS}")
message(STATUS "  ASAN:         ${ENABLE_ASAN}")
message(STATUS "  Shared libs:  ${BUILD_SHARED}")
message(STATUS "  Log level:    ${LOG_LEVEL}")
message(STATUS "===========================")
message(STATUS "")

add_subdirectory(src)

if(ENABLE_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(ENABLE_ASAN)
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
endif()
```

```bash
# 带选项配置
cmake -B build \
    -DCMAKE_BUILD_TYPE=Debug \
    -DENABLE_TESTS=ON \
    -DENABLE_ASAN=ON \
    -DLOG_LEVEL=DEBUG
```

## 本章总结

```mermaid
mindmap
  root((Module 02))
    变量类型
      普通变量
      缓存变量
      环境变量
    作用域
      目录作用域
      函数作用域
      PARENT_SCOPE
    控制流
      if/elseif/else
      foreach
      while
    属性系统
      目标属性
      目录属性
      get/set_*_properties
    实用操作
      string操作
      list操作
      cmake_path
```

**下一章**：[Module 03 — 现代Target系统](03_targets.md)
