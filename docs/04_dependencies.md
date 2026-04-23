# Module 04 — 依赖管理

## 4.1 三种依赖管理方式概览

```mermaid
graph TD
    A[需要第三方库] --> B{库在哪?}
    B -->|系统已安装| C[find_package]
    B -->|需要下载| D[FetchContent]
    B -->|需要独立构建| E[ExternalProject]

    C --> F[自动找到库路径\n创建IMPORTED目标]
    D --> G[配置时下载\n作为子项目集成]
    E --> H[构建时下载并编译\n二进制依赖]
```

## 4.2 find_package — 查找系统已安装的库

### 基本用法

```cmake
find_package(<包名>
    [版本]
    [REQUIRED]          # 找不到则报错
    [QUIET]             # 不输出消息
    [COMPONENTS <组件>...]
)
```

```cmake
# 查找 OpenCV
find_package(OpenCV REQUIRED)
target_link_libraries(app PRIVATE ${OpenCV_LIBS})
target_include_directories(app PRIVATE ${OpenCV_INCLUDE_DIRS})

# 现代方式：直接链接 IMPORTED 目标（推荐）
find_package(OpenCV REQUIRED COMPONENTS core imgproc highgui)
target_link_libraries(app PRIVATE OpenCV::core OpenCV::imgproc)
```

### find_package 的两种模式

```mermaid
graph LR
    A[find_package OpenCV] --> B{查找顺序}
    B --> C[Module模式\n查找 FindOpenCV.cmake\n在 CMAKE_MODULE_PATH 中]
    B --> D[Config模式\n查找 OpenCVConfig.cmake\n在系统路径中]
    C --> E[执行 Find*.cmake\n设置变量]
    D --> F[执行 *Config.cmake\n创建IMPORTED目标]
```

**Config模式**（现代包推荐）：
- 库安装时自带 `<包名>Config.cmake`
- 自动创建命名空间目标，如 `OpenCV::core`

**Module模式**（旧式或无Config时）：
- CMake 或用户提供 `Find<包名>.cmake`
- 设置 `<包名>_FOUND`、`<包名>_INCLUDE_DIRS`、`<包名>_LIBRARIES` 等变量

### 常用库的 find_package 示例

```cmake
# ── Threads (pthreads) ────────────────────────────────────────
find_package(Threads REQUIRED)
target_link_libraries(app PRIVATE Threads::Threads)

# ── zlib ─────────────────────────────────────────────────────
find_package(ZLIB REQUIRED)
target_link_libraries(app PRIVATE ZLIB::ZLIB)

# ── Boost ────────────────────────────────────────────────────
find_package(Boost 1.65 REQUIRED COMPONENTS filesystem system)
target_link_libraries(app PRIVATE Boost::filesystem Boost::system)

# ── OpenSSL ──────────────────────────────────────────────────
find_package(OpenSSL REQUIRED)
target_link_libraries(app PRIVATE OpenSSL::SSL OpenSSL::Crypto)

# ── fmt ──────────────────────────────────────────────────────
find_package(fmt REQUIRED)
target_link_libraries(app PRIVATE fmt::fmt)
```

### 版本要求

```cmake
find_package(Boost 1.65)            # 找 >= 1.65 的版本
find_package(Boost 1.65 EXACT)      # 找 == 1.65 的版本
find_package(Boost 1.65...<1.80)    # CMake 3.19+：范围版本
```

### 处理找不到的情况

```cmake
find_package(MyLib QUIET)  # 不报错，用 MyLib_FOUND 检查

if(MyLib_FOUND)
    target_link_libraries(app PRIVATE MyLib::MyLib)
    target_compile_definitions(app PRIVATE HAS_MYLIB)
else()
    message(STATUS "MyLib not found, building without it")
endif()
```

### 自定义查找路径

```cmake
# 方式1：设置 CMAKE_PREFIX_PATH
cmake -B build -DCMAKE_PREFIX_PATH=/opt/mylibs

# 方式2：设置包特定路径
cmake -B build -DMyLib_ROOT=/opt/mylibs

# 方式3：在CMakeLists.txt中
list(APPEND CMAKE_PREFIX_PATH "/opt/mylibs")
find_package(MyLib REQUIRED)
```

## 4.3 FetchContent — 下载并集成源码依赖

`FetchContent` 是目前**最推荐**的第三方库集成方式（CMake 3.11+）。

### 核心工作流

```mermaid
sequenceDiagram
    participant CMake
    participant Internet
    participant BuildSystem

    CMake->>CMake: FetchContent_Declare 声明依赖
    CMake->>Internet: FetchContent_MakeAvailable 触发下载
    Internet-->>CMake: 源码下载完成
    CMake->>CMake: 作为子项目添加 add_subdirectory
    BuildSystem->>BuildSystem: 和主项目一起编译
```

### 基本用法

```cmake
include(FetchContent)

# 1. 声明依赖
FetchContent_Declare(
    googletest          # 依赖名称（任意命名）
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0          # 推荐用 tag 而非 branch
)

# 2. 下载并集成（CMake 3.14+）
FetchContent_MakeAvailable(googletest)

# 3. 直接使用目标
target_link_libraries(my_tests PRIVATE GTest::gtest_main)
```

### 多个依赖同时声明

```cmake
include(FetchContent)

FetchContent_Declare(
    fmt
    GIT_REPOSITORY https://github.com/fmtlib/fmt.git
    GIT_TAG        10.2.1
)

FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG        v1.13.0
)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
)

# 一次性下载所有
FetchContent_MakeAvailable(fmt spdlog nlohmann_json)

# 使用
target_link_libraries(app PRIVATE
    fmt::fmt
    spdlog::spdlog
    nlohmann_json::nlohmann_json
)
```

### 其他下载方式

```cmake
# URL 下载（比 Git 快，适合发布版本）
FetchContent_Declare(
    zlib
    URL      https://zlib.net/zlib-1.3.1.tar.gz
    URL_HASH SHA256=9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23
)

# 本地路径（开发调试用）
FetchContent_Declare(
    mylib
    SOURCE_DIR /home/user/mylib
)
```

### 控制第三方库的构建选项

```cmake
# 在 MakeAvailable 之前设置缓存变量来控制子项目
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)         # 不构建第三方库的测试
set(FMT_TEST     OFF CACHE BOOL "" FORCE)          # 不构建 fmt 的测试
set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)  # 不构建 spdlog 示例

FetchContent_MakeAvailable(fmt spdlog)
```

### FetchContent_GetProperties — 手动控制

```cmake
include(FetchContent)

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.90.4
)

# 手动控制（当需要更复杂的集成时）
FetchContent_GetProperties(imgui)
if(NOT imgui_POPULATED)
    FetchContent_Populate(imgui)  # 只下载，不调用 add_subdirectory
    # 自定义添加方式
    add_library(imgui STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    )
    target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR})
endif()
```

### 离线/镜像支持

```cmake
# 设置下载目录，避免重复下载
set(FETCHCONTENT_BASE_DIR "${CMAKE_SOURCE_DIR}/.deps" CACHE PATH "" FORCE)

# 完全离线（依赖已下载）
set(FETCHCONTENT_FULLY_DISCONNECTED ON)

# 更新时跳过获取（只在本地构建）
set(FETCHCONTENT_UPDATES_DISCONNECTED ON)
```

> 💡 **推荐做法**：在 CI/CD 中将 `.deps` 目录缓存，大幅加速构建。

## 4.4 ExternalProject — 外部项目管理

`ExternalProject` 在**构建时**（不是配置时）下载和编译依赖，适合：
- 不支持 CMake 的第三方库
- 需要独立构建步骤的大型依赖

```cmake
include(ExternalProject)

ExternalProject_Add(
    openssl_ext
    URL         https://openssl.org/source/openssl-3.2.1.tar.gz
    URL_HASH    SHA256=...
    CONFIGURE_COMMAND
        <SOURCE_DIR>/config
        --prefix=<INSTALL_DIR>
        no-shared
    BUILD_COMMAND   make -j4
    INSTALL_COMMAND make install
    BUILD_BYPRODUCTS
        <INSTALL_DIR>/lib/libssl.a
        <INSTALL_DIR>/lib/libcrypto.a
)

ExternalProject_Get_Property(openssl_ext INSTALL_DIR)

# 创建 IMPORTED 目标
add_library(OpenSSL::SSL STATIC IMPORTED)
set_target_properties(OpenSSL::SSL PROPERTIES
    IMPORTED_LOCATION ${INSTALL_DIR}/lib/libssl.a
    INTERFACE_INCLUDE_DIRECTORIES ${INSTALL_DIR}/include
)
add_dependencies(OpenSSL::SSL openssl_ext)
```

> ⚠️ ExternalProject 的主要缺陷：不能在配置时使用其目标，必须手动创建 IMPORTED 目标。
> 如果库支持 CMake，**优先使用 FetchContent**。

## 4.5 pkg-config 集成

对于使用 pkg-config 的旧式库：

```cmake
find_package(PkgConfig REQUIRED)

pkg_check_modules(LIBPNG REQUIRED libpng)

target_include_directories(app PRIVATE ${LIBPNG_INCLUDE_DIRS})
target_link_libraries(app PRIVATE ${LIBPNG_LIBRARIES})
target_compile_options(app PRIVATE ${LIBPNG_CFLAGS_OTHER})

# 现代方式（CMake 3.6+）
pkg_check_modules(LIBPNG REQUIRED IMPORTED_TARGET libpng)
target_link_libraries(app PRIVATE PkgConfig::LIBPNG)
```

## 4.6 编写 Find<包名>.cmake

当某个库没有提供 Config 文件时，自己写查找模块：

```cmake
# cmake/FindMyLib.cmake

# 尝试找头文件
find_path(MyLib_INCLUDE_DIR
    NAMES mylib.h
    PATHS
        /usr/include
        /usr/local/include
        ${MyLib_ROOT}/include
    PATH_SUFFIXES mylib
)

# 尝试找库文件
find_library(MyLib_LIBRARY
    NAMES mylib libmylib
    PATHS
        /usr/lib
        /usr/local/lib
        ${MyLib_ROOT}/lib
)

# 标准处理（自动处理 REQUIRED/QUIET/VERSION）
include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(MyLib
    REQUIRED_VARS MyLib_LIBRARY MyLib_INCLUDE_DIR
)

# 创建 IMPORTED 目标（推荐）
if(MyLib_FOUND AND NOT TARGET MyLib::MyLib)
    add_library(MyLib::MyLib UNKNOWN IMPORTED)
    set_target_properties(MyLib::MyLib PROPERTIES
        IMPORTED_LOCATION "${MyLib_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${MyLib_INCLUDE_DIR}"
    )
endif()

# 隐藏内部变量
mark_as_advanced(MyLib_INCLUDE_DIR MyLib_LIBRARY)
```

```cmake
# 在 CMakeLists.txt 中注册查找路径
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
find_package(MyLib REQUIRED)
target_link_libraries(app PRIVATE MyLib::MyLib)
```

## 4.7 综合实战：使用多个第三方库

```cmake
cmake_minimum_required(VERSION 3.14)
project(WebServer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# ── spdlog：日志库 ──────────────────────────────────────────
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG        v1.13.0
)

# ── nlohmann/json：JSON解析 ─────────────────────────────────
FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
)

# ── GoogleTest：单元测试 ────────────────────────────────────
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)

# 禁用第三方库的不必要构建
set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_TESTS   OFF CACHE BOOL "" FORCE)
set(JSON_BuildTests      OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK          OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(spdlog json googletest)

# ── 查找系统库 ──────────────────────────────────────────────
find_package(Threads REQUIRED)
find_package(OpenSSL QUIET)  # 可选

# ── 主库 ────────────────────────────────────────────────────
add_library(webserver_lib STATIC
    src/server.cpp
    src/router.cpp
    src/request.cpp
    src/response.cpp
)

target_include_directories(webserver_lib PUBLIC include)

target_link_libraries(webserver_lib
    PUBLIC
        spdlog::spdlog
        nlohmann_json::nlohmann_json
        Threads::Threads
)

if(OpenSSL_FOUND)
    target_link_libraries(webserver_lib PUBLIC OpenSSL::SSL)
    target_compile_definitions(webserver_lib PUBLIC HAS_SSL)
    message(STATUS "SSL support: enabled")
else()
    message(STATUS "SSL support: disabled (OpenSSL not found)")
endif()

# ── 可执行文件 ───────────────────────────────────────────────
add_executable(webserver app/main.cpp)
target_link_libraries(webserver PRIVATE webserver_lib)

# ── 测试 ─────────────────────────────────────────────────────
option(BUILD_TESTS "Build tests" OFF)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
```

## 4.8 CMakePresets.json — 预设管理（CMake 3.20+）

预设让构建配置可重现、可共享：

```json
// CMakePresets.json
{
    "version": 3,
    "configurePresets": [
        {
            "name": "base",
            "hidden": true,
            "generator": "Ninja",
            "binaryDir": "${sourceDir}/build/${presetName}",
            "cacheVariables": {
                "CMAKE_CXX_STANDARD": "17"
            }
        },
        {
            "name": "debug",
            "inherits": "base",
            "displayName": "Debug",
            "cacheVariables": {
                "CMAKE_BUILD_TYPE": "Debug",
                "BUILD_TESTS": "ON"
            }
        },
        {
            "name": "release",
            "inherits": "base",
            "displayName": "Release",
            "cacheVariables": {
                "CMAKE_BUILD_TYPE": "Release"
            }
        }
    ],
    "buildPresets": [
        {
            "name": "debug",
            "configurePreset": "debug"
        },
        {
            "name": "release",
            "configurePreset": "release",
            "jobs": 8
        }
    ]
}
```

```bash
# 使用预设
cmake --preset debug
cmake --build --preset debug

# 列出可用预设
cmake --list-presets
```

---

## 本章总结

```mermaid
mindmap
  root((Module 04\n依赖管理))
    find_package
      Module模式
      Config模式
      IMPORTED目标
      自定义FindXxx.cmake
    FetchContent
      GIT_REPOSITORY
      URL下载
      MakeAvailable
      控制子项目选项
    ExternalProject
      构建时下载
      非CMake项目
    pkg-config
      PkgConfig::XXX
    预设
      CMakePresets.json
      可重现构建
```

**下一章**：[Module 05 — 生成器表达式](05_genex.md)
