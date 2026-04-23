# Module 09 — 调试·优化·最佳实践

## 9.1 调试 CMake 脚本

### message() 打印信息

```cmake
message([模式] "文本...")
```

| 模式 | 含义 | 行为 |
|------|------|------|
| (无) | 重要信息 | 打印 |
| `STATUS` | 状态信息 | 打印（带 `--` 前缀） |
| `WARNING` | 警告 | 打印，继续执行 |
| `AUTHOR_WARNING` | 开发者警告 | 打印，继续执行 |
| `SEND_ERROR` | 错误 | 打印，继续但最终失败 |
| `FATAL_ERROR` | 致命错误 | 打印，立即停止 |
| `DEPRECATION` | 废弃警告 | 取决于策略 |

```cmake
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Source dir: ${CMAKE_SOURCE_DIR}")

if(NOT SOME_REQUIRED_VAR)
    message(FATAL_ERROR "SOME_REQUIRED_VAR is not set!")
endif()
```

### --trace 跟踪执行

```bash
# 跟踪所有 CMake 命令
cmake -B build --trace 2>&1 | head -100

# 只跟踪特定文件
cmake -B build --trace-source=CMakeLists.txt

# 格式化输出（CMake 3.14+）
cmake -B build --trace --trace-format=json-v1
```

### cmake --log-level

```bash
cmake -B build --log-level=DEBUG    # 显示 DEBUG 级别信息
cmake -B build --log-level=VERBOSE  # 显示 VERBOSE 信息
```

```cmake
# 只在 DEBUG 模式显示
message(DEBUG "Variable dump: ${MY_VAR}")
message(VERBOSE "Detailed step info")
```

### cmake -LA — 查看所有缓存变量

```bash
cmake -B build
cmake -LA build         # 列出所有缓存变量（含说明）
cmake -LAH build        # 含帮助文本
cmake -N -LA build      # 不重新配置，只列出
```

## 9.2 常见错误与解决

### 错误1：找不到头文件

```
fatal error: foo.h: No such file or directory
```

```cmake
# ❌ 错误：直接包含，没有指定搜索路径
add_executable(app main.cpp)
# main.cpp 中 #include "foo.h" 失败

# ✅ 正确：指定包含路径
target_include_directories(app PRIVATE ${CMAKE_SOURCE_DIR}/include)
```

### 错误2：未定义符号

```
undefined reference to `Foo::bar()'
```

```cmake
# ❌ 忘记链接库
add_executable(app main.cpp)
# app 用了 Foo::bar 但没有链接 libfoo

# ✅ 正确
target_link_libraries(app PRIVATE foo_lib)
```

### 错误3：CMake 版本不兼容

```
CMake 3.11 or higher is required.  You are running version 3.5
```

```bash
# 安装新版 CMake
pip install cmake  # 或从官网下载
```

### 错误4：缓存变量不生效

```cmake
# ❌ 问题：已有缓存，新设置不生效
set(MY_VAR "new_value" CACHE STRING "desc")  # 不覆盖已有缓存

# ✅ 方法1：删除构建目录重配
rm -rf build && cmake -B build

# ✅ 方法2：命令行传入（优先级更高）
cmake -B build -DMY_VAR=new_value

# ✅ 方法3：FORCE（慎用）
set(MY_VAR "new_value" CACHE STRING "desc" FORCE)
```

### 错误5：循环依赖

```cmake
# ❌ 错误：循环依赖
target_link_libraries(libA PRIVATE libB)
target_link_libraries(libB PRIVATE libA)

# ✅ 解决：重构，提取公共部分到 libBase
add_library(libBase STATIC base.cpp)
target_link_libraries(libA PRIVATE libBase)
target_link_libraries(libB PRIVATE libBase)
```

## 9.3 性能优化

### 使用 Ninja 代替 Make

```bash
cmake -B build -G Ninja           # Ninja 比 Make 快很多（并行更好）
cmake --build build -j$(nproc)    # 并行编译
```

### 预编译头文件（PCH）

```cmake
# CMake 3.16+
target_precompile_headers(mylib PRIVATE
    <vector>
    <string>
    <memory>
    <unordered_map>
    "mylib/common.h"
)

# 多目标共用 PCH（避免重复编译）
target_precompile_headers(libB REUSE_FROM libA)
```

### Unity Build（统一构建）

```cmake
# 将多个 .cpp 合并编译，减少重复 include 处理
set_target_properties(mylib PROPERTIES UNITY_BUILD ON)

# 控制每批文件数
set_target_properties(mylib PROPERTIES UNITY_BUILD_BATCH_SIZE 8)

# 全局开启（CMake 3.16+）
set(CMAKE_UNITY_BUILD ON)
```

### ccache 集成

```cmake
find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
    set(CMAKE_C_COMPILER_LAUNCHER   ${CCACHE_PROGRAM})
    set(CMAKE_CXX_COMPILER_LAUNCHER ${CCACHE_PROGRAM})
    message(STATUS "Using ccache: ${CCACHE_PROGRAM}")
endif()
```

### 只重新配置变化的目标

```bash
cmake --build build --target myapp   # 只构建 myapp 及其依赖
```

## 9.4 项目结构最佳实践

### 推荐的生产级目录结构

```
myproject/
├── CMakeLists.txt              ← 根，只做全局配置
├── CMakePresets.json           ← 构建预设
├── cmake/
│   ├── FindMyDep.cmake         ← 自定义 Find 模块
│   ├── MyProjectConfig.cmake.in
│   └── CompilerWarnings.cmake  ← 警告配置抽取
├── include/
│   └── myproject/              ← 公开头文件（命名空间目录）
│       ├── api.h
│       └── types.h
├── src/                        ← 实现文件（内部头文件也在这里）
│   ├── CMakeLists.txt
│   ├── internal.h
│   ├── core.cpp
│   └── utils.cpp
├── apps/                       ← 可执行文件
│   ├── CMakeLists.txt
│   └── main.cpp
├── tests/
│   ├── CMakeLists.txt
│   ├── unit/
│   └── integration/
├── benchmarks/
│   └── CMakeLists.txt
├── docs/
└── third_party/                ← 可选，存放 FetchContent 的离线备份
```

### 根 CMakeLists.txt 模板

```cmake
cmake_minimum_required(VERSION 3.20)

# 必须在 project() 之前
if(NOT DEFINED CMAKE_BUILD_TYPE AND NOT DEFINED CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
        "Debug" "Release" "RelWithDebInfo" "MinSizeRel")
endif()

project(MyProject
    VERSION 1.0.0
    DESCRIPTION "Description"
    HOMEPAGE_URL "https://github.com/user/myproject"
    LANGUAGES CXX
)

# 只有顶层项目才设置这些
if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # 生成 compile_commands.json

    # 自定义 cmake 模块路径
    list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

    # 测试选项
    option(BUILD_TESTING "Build tests" OFF)
    option(BUILD_BENCHMARKS "Build benchmarks" OFF)
endif()

# 主要内容
add_subdirectory(src)
add_subdirectory(apps)

if(BUILD_TESTING AND PROJECT_IS_TOP_LEVEL)
    enable_testing()
    add_subdirectory(tests)
endif()

if(BUILD_BENCHMARKS AND PROJECT_IS_TOP_LEVEL)
    add_subdirectory(benchmarks)
endif()
```

> 💡 `PROJECT_IS_TOP_LEVEL`（CMake 3.21+）或 `CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME` 判断是否为顶层项目，避免作为子项目时污染全局设置。

## 9.5 编译警告最佳实践

抽取警告配置到独立文件：

```cmake
# cmake/CompilerWarnings.cmake
function(set_project_warnings target)
    set(GCC_WARNINGS
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wcast-align
        -Wunused
        -Wconversion
        -Wsign-conversion
        -Wmisleading-indentation
        -Wduplicated-cond
        -Wduplicated-branches
        -Wnull-dereference
        -Wformat=2
    )

    set(CLANG_WARNINGS
        ${GCC_WARNINGS}
        -Wno-gnu-zero-variadic-macro-arguments
    )

    set(MSVC_WARNINGS
        /W4
        /permissive-
        /w14640
    )

    target_compile_options(${target} PRIVATE
        $<$<CXX_COMPILER_ID:GNU>:${GCC_WARNINGS}>
        $<$<CXX_COMPILER_ID:Clang>:${CLANG_WARNINGS}>
        $<$<CXX_COMPILER_ID:MSVC>:${MSVC_WARNINGS}>
    )
endfunction()
```

```cmake
# CMakeLists.txt 中使用
include(cmake/CompilerWarnings.cmake)
set_project_warnings(mylib)
```

## 9.6 compile_commands.json — 工具集成

```bash
cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
# 生成 build/compile_commands.json

# clangd、clang-tidy、VSCode C/C++ 插件都使用这个文件
ln -sf build/compile_commands.json .
```

## 9.7 clang-tidy 集成

```cmake
# 对所有目标启用 clang-tidy
set(CMAKE_CXX_CLANG_TIDY
    clang-tidy
    -checks=modernize-*,readability-*,performance-*
    -warnings-as-errors=*
)

# 只对特定目标启用
set_target_properties(mylib PROPERTIES
    CXX_CLANG_TIDY "clang-tidy;-checks=modernize-*"
)
```

## 9.8 Sanitizers 配置

```cmake
# cmake/Sanitizers.cmake
option(ENABLE_ASAN    "AddressSanitizer"  OFF)
option(ENABLE_TSAN    "ThreadSanitizer"   OFF)
option(ENABLE_UBSAN   "UBSanitizer"       OFF)

function(enable_sanitizers target)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        set(SANITIZERS "")

        if(ENABLE_ASAN)
            list(APPEND SANITIZERS "address")
        endif()
        if(ENABLE_TSAN)
            list(APPEND SANITIZERS "thread")
        endif()
        if(ENABLE_UBSAN)
            list(APPEND SANITIZERS "undefined")
        endif()

        list(JOIN SANITIZERS "," SANITIZER_FLAGS)

        if(SANITIZERS)
            target_compile_options(${target} PRIVATE
                -fsanitize=${SANITIZER_FLAGS}
                -fno-omit-frame-pointer
            )
            target_link_options(${target} PRIVATE
                -fsanitize=${SANITIZER_FLAGS}
            )
        endif()
    endif()
endfunction()
```

```bash
cmake -B build -DENABLE_ASAN=ON -DCMAKE_BUILD_TYPE=Debug
```

## 9.9 检查清单

在提交 CMakeLists.txt 之前确认：

```
□ cmake_minimum_required 在最顶部
□ project() 指定了 LANGUAGES
□ 所有 target_* 命令都指定了 PRIVATE/PUBLIC/INTERFACE
□ 没有使用已废弃的全局命令（include_directories, link_libraries 等）
□ 使用 CMAKE_CURRENT_SOURCE_DIR 而不是假设相对路径
□ 源外构建不会把生成文件放到源码目录
□ PROJECT_IS_TOP_LEVEL 保护了全局设置
□ 没有 GLOB 收集源文件（用显式列表）
□ 使用了 GNUInstallDirs（安装路径跨平台）
□ FetchContent 使用了固定 tag（不用 main/master）
```

## 9.10 ⚠️ 常见陷阱汇总

```cmake
# ❌ 陷阱1：GLOB 收集源文件（新增文件不会触发重新配置）
file(GLOB SRCS "src/*.cpp")
add_executable(app ${SRCS})  # 危险！

# ✅ 正确：显式列出源文件
add_executable(app src/a.cpp src/b.cpp src/c.cpp)

# ❌ 陷阱2：在子目录设置全局变量影响父目录
# sub/CMakeLists.txt
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall")  # 影响全局！

# ✅ 正确：使用 target_compile_options
target_compile_options(mylib PRIVATE -Wall)

# ❌ 陷阱3：硬编码路径
install(TARGETS app DESTINATION /usr/bin)  # 只在Linux x86工作

# ✅ 正确
include(GNUInstallDirs)
install(TARGETS app DESTINATION ${CMAKE_INSTALL_BINDIR})

# ❌ 陷阱4：忘记 PUBLIC/PRIVATE，导致传播问题
target_link_libraries(mylib fmt)  # 旧式，默认 PUBLIC（不总是正确）

# ✅ 正确：明确指定
target_link_libraries(mylib PRIVATE fmt::fmt)

# ❌ 陷阱5：在 project() 之前使用 project() 设置的变量
message(STATUS ${PROJECT_NAME})  # 在project()之前：空！
cmake_minimum_required(VERSION 3.14)
project(MyApp)

# ✅ 正确顺序
cmake_minimum_required(VERSION 3.14)
project(MyApp)
message(STATUS ${PROJECT_NAME})  # 正确：MyApp
```

---

## 本章总结

```mermaid
mindmap
  root((Module 09\n最佳实践))
    调试工具
      message 级别
      --trace
      -LA 查看缓存
      file GENERATE
    性能
      Ninja生成器
      PCH预编译头
      Unity Build
      ccache
    项目结构
      标准目录布局
      cmake/子目录
      CompilerWarnings模块
    工具集成
      compile_commands.json
      clang-tidy
      Sanitizers
    常见陷阱
      GLOB问题
      全局变量污染
      硬编码路径
      缺少传播关键字
```

**课程完成！** 回到 [README](../README.md) 查看完整目录。
