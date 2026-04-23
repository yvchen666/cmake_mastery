# Module 05 — 生成器表达式

## 5.1 什么是生成器表达式？

普通 CMake 变量在**配置阶段**求值。但有些信息只在**生成阶段**才知道（如 Debug/Release 的最终选择）。

生成器表达式（Generator Expressions，简称 genex）解决这个问题：

```
$<表达式>
```

```mermaid
graph LR
    A[配置阶段\ncmake -B build] -->|普通变量已确定| B[生成阶段\n生成Makefile/ninja]
    B -->|生成器表达式求值| C[构建阶段\ncmake --build]

    style A fill:#d4edda
    style B fill:#fff3cd
    style C fill:#cce5ff
```

## 5.2 生成器表达式分类

### 1. 布尔表达式（返回 0 或 1）

```cmake
# 条件判断
$<BOOL:string>           # string非空且不是0/FALSE/OFF时为1
$<AND:cond1,cond2,...>   # 所有条件为1时为1
$<OR:cond1,cond2,...>    # 任一条件为1时为1
$<NOT:cond>              # 取反

# 字符串比较
$<STREQUAL:str1,str2>    # 相等时为1
$<EQUAL:num1,num2>       # 数值相等时为1
$<IN_LIST:item,list>     # item在list中时为1（3.12+）

# 版本比较
$<VERSION_LESS:v1,v2>
$<VERSION_GREATER:v1,v2>
$<VERSION_EQUAL:v1,v2>
$<VERSION_LESS_EQUAL:v1,v2>
$<VERSION_GREATER_EQUAL:v1,v2>
```

### 2. 条件表达式（根据条件返回不同值）

```cmake
# if-then
$<cond:value>              # cond为1时返回value，否则返回空

# if-then-else（CMake 3.8+）
$<IF:cond,true_val,false_val>
```

### 3. 字符串操作表达式

```cmake
$<JOIN:list,glue>          # 用glue连接列表
$<LOWER_CASE:string>       # 转小写
$<UPPER_CASE:string>       # 转大写
$<REMOVE_DUPLICATES:list>  # 去重
```

### 4. 目标相关表达式

```cmake
$<TARGET_FILE:target>              # 目标的完整路径（.so/.a/.exe）
$<TARGET_FILE_NAME:target>         # 文件名
$<TARGET_FILE_DIR:target>          # 所在目录
$<TARGET_LINKER_FILE:target>       # 链接时使用的文件
$<TARGET_PROPERTY:target,prop>     # 读取目标属性
$<TARGET_EXISTS:target>            # 目标是否存在
$<TARGET_NAME_IF_EXISTS:target>    # 目标存在则返回名称
```

### 5. 构建配置表达式

```cmake
$<CONFIG>                           # 当前配置（Debug/Release/...）
$<CONFIG:cfg>                       # 当前配置是cfg时为1
$<$<CONFIG:Debug>:value>            # Debug时返回value

# 常用简写（内置）
$<$<CONFIG:Debug>:...>
$<$<CONFIG:Release>:...>
```

### 6. 编译器表达式

```cmake
$<CXX_COMPILER_ID>                  # 编译器ID: GNU/Clang/MSVC
$<CXX_COMPILER_ID:id>               # 当前编译器是id时为1
$<COMPILE_LANGUAGE>                 # 当前编译语言: CXX/C/CUDA
$<COMPILE_LANGUAGE:lang>            # 当前语言是lang时为1
$<CXX_COMPILER_VERSION>             # 编译器版本
```

### 7. 平台表达式

```cmake
$<PLATFORM_ID>                      # 平台: Linux/Windows/Darwin
$<PLATFORM_ID:id>                   # 平台匹配时为1
```

### 8. 构建/安装接口表达式

```cmake
$<BUILD_INTERFACE:path>    # 构建时使用此值
$<INSTALL_INTERFACE:path>  # 安装后使用此值
```

## 5.3 常用模式

### 按配置选择编译选项

```cmake
target_compile_options(mylib PRIVATE
    $<$<CONFIG:Debug>:
        -g
        -O0
        -DDEBUG
        -fsanitize=address
    >
    $<$<CONFIG:Release>:
        -O3
        -DNDEBUG
        -march=native
    >
    $<$<CONFIG:RelWithDebInfo>:
        -O2
        -g
        -DNDEBUG
    >
)
```

### 按编译器选择选项

```cmake
target_compile_options(mylib PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:
        -Wall -Wextra -Wpedantic
        -Wno-unused-parameter
    >
    $<$<CXX_COMPILER_ID:Clang>:
        -Wall -Wextra
        -Wno-c++98-compat
    >
    $<$<CXX_COMPILER_ID:MSVC>:
        /W4
        /WX
    >
)
```

### 按平台选择

```cmake
target_compile_definitions(mylib PRIVATE
    $<$<PLATFORM_ID:Linux>:PLATFORM_LINUX>
    $<$<PLATFORM_ID:Windows>:PLATFORM_WINDOWS>
    $<$<PLATFORM_ID:Darwin>:PLATFORM_MACOS>
)

target_link_libraries(mylib PRIVATE
    $<$<PLATFORM_ID:Linux>:dl>          # Linux 需要 libdl
    $<$<PLATFORM_ID:Linux>:pthread>     # Linux 需要 pthread
    $<$<PLATFORM_ID:Windows>:ws2_32>    # Windows 需要 WinSock
)
```

### BUILD_INTERFACE vs INSTALL_INTERFACE

```cmake
# 这是最重要的用法之一
add_library(mylib STATIC src.cpp)

target_include_directories(mylib PUBLIC
    # 构建时：使用源码目录中的 include
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    # 安装后：使用安装位置的 include
    $<INSTALL_INTERFACE:include>
)
```

```mermaid
graph LR
    A[构建mylib] -->|BUILD_INTERFACE| B[源码/include目录]
    C[安装mylib后\n别人使用] -->|INSTALL_INTERFACE| D[安装位置/include]
```

## 5.4 嵌套生成器表达式

表达式可以嵌套：

```cmake
# 当编译器是 GNU 且配置是 Debug 时，启用 ASAN
target_compile_options(mylib PRIVATE
    $<$<AND:$<CXX_COMPILER_ID:GNU>,$<CONFIG:Debug>>:
        -fsanitize=address
    >
)

# 等价写法（用 OR 支持 GNU 和 Clang）
target_compile_options(mylib PRIVATE
    $<$<AND:
        $<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>,
        $<CONFIG:Debug>
    >:
        -fsanitize=address
        -fno-omit-frame-pointer
    >
)
```

## 5.5 在自定义命令中使用

```cmake
add_custom_command(
    TARGET myapp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        $<TARGET_FILE:myapp>
        ${CMAKE_SOURCE_DIR}/bin/$<TARGET_FILE_NAME:myapp>
    COMMENT "Copying executable to bin/"
)
```

## 5.6 读取目标属性

```cmake
add_library(mylib STATIC src.cpp)
target_compile_definitions(mylib PUBLIC MY_VERSION=42)

add_executable(app main.cpp)
target_link_libraries(app PRIVATE mylib)

# 在自定义命令中读取目标属性
target_compile_definitions(app PRIVATE
    # 读取 mylib 的 COMPILE_DEFINITIONS 属性（不常用，仅示意）
    APP_USING_MYLIB
)
```

## 5.7 完整实战示例

```cmake
cmake_minimum_required(VERSION 3.14)
project(GenexDemo LANGUAGES CXX)

add_library(robust_lib STATIC src/lib.cpp)

target_include_directories(robust_lib
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

# 按编译器设置警告
target_compile_options(robust_lib PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive->
)

# 按配置设置优化
target_compile_options(robust_lib PRIVATE
    $<$<CONFIG:Debug>:-O0 -g>
    $<$<CONFIG:Release>:-O3 -DNDEBUG>
)

# 条件链接
target_link_libraries(robust_lib PRIVATE
    $<$<PLATFORM_ID:Linux>:dl>
    $<$<AND:$<PLATFORM_ID:Linux>,$<BOOL:${CMAKE_THREAD_PREFER_PTHREAD}>>:pthread>
)

# 条件宏定义
target_compile_definitions(robust_lib PUBLIC
    LIB_VERSION="${PROJECT_VERSION}"
    $<$<CONFIG:Debug>:LIB_DEBUG_BUILD>
    $<$<BOOL:${ENABLE_PROFILING}>:LIB_PROFILING>
)
```

## 5.8 调试生成器表达式

生成器表达式在配置阶段不求值，无法用 `message()` 直接打印：

```cmake
# ❌ 这不会输出你期望的值
message(STATUS "$<CONFIG>")  # 输出: $<CONFIG>（字面量）

# ✅ 用 file(GENERATE) 调试（生成阶段求值写入文件）
file(GENERATE
    OUTPUT "${CMAKE_BINARY_DIR}/genex_debug.txt"
    CONTENT "CONFIG=$<CONFIG>\nCOMPILER=$<CXX_COMPILER_ID>\n"
)
# 配置后查看 build/genex_debug.txt
```

---

## 本章总结

```mermaid
mindmap
  root((Module 05\n生成器表达式))
    分类
      布尔表达式
      条件表达式
      字符串操作
      目标相关
      构建配置
      编译器
      平台
    常用模式
      按配置选选项
      按编译器选选项
      BUILD vs INSTALL 接口
      跨平台链接
    调试
      file GENERATE
    注意事项
      配置阶段不求值
      可以嵌套
```

**下一章**：[Module 06 — 测试 CTest](06_testing.md)
