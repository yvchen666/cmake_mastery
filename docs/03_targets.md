# Module 03 — 现代 Target 系统

> 这是 CMake 最重要的概念。掌握它，你就掌握了现代 CMake 的核心。

## 3.1 目标是什么？

在 CMake 中，**目标（Target）是构建系统的核心实体**。每个目标代表一个构建产物或一组构建规则。

```mermaid
graph TD
    subgraph "目标类型"
        A[add_executable\n可执行文件]
        B[add_library STATIC\n静态库 .a]
        C[add_library SHARED\n动态库 .so]
        D[add_library INTERFACE\n接口库 纯头文件]
        E[add_custom_target\n自定义目标]
    end

    subgraph "目标的属性"
        F[SOURCES\n源文件列表]
        G[INCLUDE_DIRECTORIES\n头文件路径]
        H[COMPILE_OPTIONS\n编译选项]
        I[LINK_LIBRARIES\n链接的库]
        J[COMPILE_DEFINITIONS\n宏定义]
    end
```

## 3.2 传播关键字：PRIVATE / PUBLIC / INTERFACE

这是现代 CMake 的**核心概念**。

```mermaid
graph LR
    subgraph libA
        direction TB
        A_impl[实现代码\n.cpp]
        A_header[公开头文件\n.h]
    end

    subgraph libB
        B_impl[实现代码]
    end

    subgraph app
        main[main.cpp]
    end

    libA -->|link| app
    libB -->|link| libA

    style A_impl fill:#ffcccc
    style A_header fill:#ccffcc
    style B_impl fill:#ffcccc
```

| 关键字 | 含义 | 谁能看到 |
|--------|------|---------|
| `PRIVATE` | 只用于本目标的实现 | 本目标 |
| `PUBLIC` | 用于本目标实现，也暴露给使用者 | 本目标 + 使用者 |
| `INTERFACE` | 不用于本目标实现，只暴露给使用者 | 使用者 |

### 直观示例

```cmake
add_library(mylib STATIC mylib.cpp)

target_include_directories(mylib
    PRIVATE   internal/     # 只有mylib.cpp能看到
    PUBLIC    include/       # mylib.cpp 和 所有link了mylib的目标都能看到
    INTERFACE api/           # 只有link了mylib的目标能看到（mylib.cpp不用）
)

target_compile_options(mylib
    PRIVATE   -Wall -Wextra  # 只在编译mylib时使用
    PUBLIC    -std=c++17     # 编译mylib和使用者都用（通常用CXX_STANDARD代替）
    INTERFACE -fPIC          # 只要求使用者加此选项
)
```

### 传播链图示

```mermaid
graph LR
    A[app] -->|link| B[libA]
    B -->|link| C[libB]

    B_priv["PRIVATE include/internal"]
    B_pub["PUBLIC include/api"]
    B_iface["INTERFACE include/abi"]

    B --- B_priv
    B --- B_pub
    B --- B_iface

    B_pub -->|传播到| A
    B_iface -->|传播到| A
    B_priv -.->|不传播| A

    style B_priv fill:#ffcccc
    style B_pub fill:#ccffcc
    style B_iface fill:#cce5ff
```

## 3.3 target_include_directories

```cmake
target_include_directories(<target>
    [SYSTEM]            # 标记为系统头文件（抑制警告）
    [BEFORE]            # 在现有路径前插入
    <PRIVATE|PUBLIC|INTERFACE>
        [items...]
    [<PRIVATE|PUBLIC|INTERFACE>
        [items...]]
)
```

```cmake
add_library(geometry STATIC
    src/circle.cpp
    src/rectangle.cpp
)

target_include_directories(geometry
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>   # 安装后使用的路径
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
```

> 💡 `$<BUILD_INTERFACE:>` 和 `$<INSTALL_INTERFACE:>` 是生成器表达式，Module 05 详述。
> 这里只需知道：构建时用 BUILD_INTERFACE，安装后别人用你的库时用 INSTALL_INTERFACE。

## 3.4 target_link_libraries

```cmake
target_link_libraries(<target>
    <PRIVATE|PUBLIC|INTERFACE>
        <item>...
    [<PRIVATE|PUBLIC|INTERFACE>
        <item>...]
)
```

```cmake
add_executable(app main.cpp)

target_link_libraries(app
    PRIVATE
        mylib                  # CMake target
        pthread                # 系统库
        ${OpenCV_LIBS}         # find_package 提供的变量
    PUBLIC
        shared_interface_lib   # 如果app是库，使用者也需要此库
)
```

### 链接顺序（理解传播）

```mermaid
graph LR
    app -->|PUBLIC/PRIVATE link| libA
    libA -->|PUBLIC link| libB
    libA -->|PRIVATE link| libC

    note1["app 自动链接 libB\n（因为 libA PUBLIC 链接了 libB）"]
    note2["app 不自动链接 libC\n（libC 是 libA 的 PRIVATE 依赖）"]

    style note1 fill:#d4edda
    style note2 fill:#f8d7da
```

## 3.5 target_compile_options

```cmake
target_compile_options(<target>
    <PRIVATE|PUBLIC|INTERFACE>
        [options...]
)
```

```cmake
add_library(mylib STATIC src.cpp)

target_compile_options(mylib
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        $<$<CONFIG:Debug>:-g -O0>       # Debug模式额外选项
        $<$<CONFIG:Release>:-O3>        # Release模式额外选项
)
```

## 3.6 target_compile_definitions

```cmake
target_compile_definitions(<target>
    <PRIVATE|PUBLIC|INTERFACE>
        [definitions...]
)
```

```cmake
add_library(mylib STATIC src.cpp)

target_compile_definitions(mylib
    PRIVATE
        MYLIB_INTERNAL=1
    PUBLIC
        MYLIB_VERSION=2
        $<$<BOOL:${ENABLE_DEBUG}>:MYLIB_DEBUG>  # 条件宏
)
```

等价于编译器选项 `-DMYLIB_VERSION=2`

## 3.7 完整实战：静态库 + 动态库 + 可执行文件

### 项目结构

```
geometry/
├── CMakeLists.txt
├── lib/
│   ├── CMakeLists.txt
│   ├── include/
│   │   └── geometry/
│   │       ├── circle.h
│   │       └── rectangle.h
│   └── src/
│       ├── circle.cpp
│       └── rectangle.cpp
└── app/
    ├── CMakeLists.txt
    └── main.cpp
```

### lib/include/geometry/circle.h

```cpp
#pragma once
#include <cmath>

namespace geo {

class Circle {
    double radius_;
public:
    explicit Circle(double r) : radius_(r) {}
    double area() const { return M_PI * radius_ * radius_; }
    double perimeter() const { return 2 * M_PI * radius_; }
};

} // namespace geo
```

### lib/src/circle.cpp

```cpp
#include "geometry/circle.h"
// 实现已在头文件中（内联）
```

### lib/CMakeLists.txt

```cmake
# 静态库
add_library(geometry_static STATIC
    src/circle.cpp
    src/rectangle.cpp
)

# 动态库（共享同一份源码）
add_library(geometry_shared SHARED
    src/circle.cpp
    src/rectangle.cpp
)

# 为两个库设置公共属性的函数
function(configure_geometry_target target)
    target_include_directories(${target}
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:include>
    )

    target_compile_features(${target}
        PUBLIC cxx_std_17    # 要求使用者也用C++17
    )

    target_compile_options(${target}
        PRIVATE -Wall -Wextra
    )

    # 动态库需要 -fPIC
    set_target_properties(${target} PROPERTIES
        POSITION_INDEPENDENT_CODE ON
    )
endfunction()

configure_geometry_target(geometry_static)
configure_geometry_target(geometry_shared)

# 可选：设置输出名称
set_target_properties(geometry_static PROPERTIES OUTPUT_NAME "geometry")
set_target_properties(geometry_shared PROPERTIES OUTPUT_NAME "geometry")
```

### app/CMakeLists.txt

```cmake
add_executable(app_static main.cpp)
target_link_libraries(app_static PRIVATE geometry_static)

add_executable(app_shared main.cpp)
target_link_libraries(app_shared PRIVATE geometry_shared)
```

### 根 CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.14)
project(Geometry VERSION 1.0 LANGUAGES CXX)

add_subdirectory(lib)
add_subdirectory(app)
```

## 3.8 INTERFACE 库：头文件库

纯头文件库没有编译单元，只需要 `INTERFACE`：

```cmake
add_library(math_utils INTERFACE)

target_include_directories(math_utils
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(math_utils
    INTERFACE cxx_std_17
)

# 使用者
add_executable(app main.cpp)
target_link_libraries(app PRIVATE math_utils)
# app 自动获得 include 路径和 C++17 要求
```

## 3.9 ALIAS 目标

给目标创建别名，常用于命名规范化：

```cmake
add_library(geometry_core STATIC src.cpp)

# 创建别名：Geometry::Core
add_library(Geometry::Core ALIAS geometry_core)

# 使用者用命名空间风格
target_link_libraries(app PRIVATE Geometry::Core)
```

> 💡 别名目标的好处：
> 1. 命名空间风格，清晰表明来源
> 2. `find_package` 导入的目标也是这种风格（如 `OpenCV::core`）
> 3. 统一了本地目标和导入目标的使用方式

## 3.10 IMPORTED 目标

表示项目外部已存在的目标（不需要编译）：

```cmake
# 导入一个外部静态库
add_library(external_lib STATIC IMPORTED)
set_target_properties(external_lib PROPERTIES
    IMPORTED_LOCATION "/usr/local/lib/libexternal.a"
    INTERFACE_INCLUDE_DIRECTORIES "/usr/local/include"
)

# 使用
target_link_libraries(app PRIVATE external_lib)
```

> 通常不手动写这些，`find_package` 会自动创建 IMPORTED 目标（Module 04 详述）。

## 3.11 target_sources — 模块化添加源文件

```cmake
add_library(mylib STATIC)

# 稍后在不同条件下添加源文件
target_sources(mylib PRIVATE base.cpp)

if(UNIX)
    target_sources(mylib PRIVATE unix_impl.cpp)
elseif(WIN32)
    target_sources(mylib PRIVATE win_impl.cpp)
endif()

if(ENABLE_EXTRA)
    target_sources(mylib PRIVATE extra.cpp)
endif()
```

## 3.12 target_compile_features

比直接设置标准更精确——声明使用了哪些C++特性：

```cmake
target_compile_features(mylib PUBLIC
    cxx_std_17          # 要求C++17
    cxx_lambdas         # 要求lambda支持
    cxx_constexpr       # 要求constexpr
)
```

> 💡 推荐用 `cxx_std_17` 而不是 `set(CMAKE_CXX_STANDARD 17)`，
> 因为它是目标级别的，不影响其他目标，且会正确传播给使用者。

## 3.13 传播关系总结

```mermaid
graph TB
    subgraph "mylib 的配置"
        inc_priv["PRIVATE include/internal\n只用于编译mylib自身"]
        inc_pub["PUBLIC include/api\n编译mylib + 传播给使用者"]
        inc_iface["INTERFACE include/abi\n不用于mylib，只传播给使用者"]
        lib_priv["PRIVATE link: libimpl\n只mylib链接"]
        lib_pub["PUBLIC link: libcore\nmylib链接 + 使用者也链接"]
    end

    subgraph "app 链接 mylib 后自动获得"
        auto1["include/api 路径"]
        auto2["include/abi 路径"]
        auto3["链接 libcore"]
    end

    inc_pub --> auto1
    inc_iface --> auto2
    lib_pub --> auto3

    style inc_priv fill:#ffcccc
    style lib_priv fill:#ffcccc
    style inc_pub fill:#ccffcc
    style lib_pub fill:#ccffcc
    style inc_iface fill:#cce5ff
```

## 3.14 实战练习

### 练习：构建数学库套件

创建项目 `p03_targets/`：

```
p03_targets/
├── CMakeLists.txt
├── vector_math/         # 纯头文件库 (INTERFACE)
│   └── include/
│       └── vec3.h
├── matrix_math/         # 静态库，依赖 vector_math
│   ├── include/
│   │   └── mat4.h
│   └── src/
│       └── mat4.cpp
└── app/
    └── main.cpp
```

要求：
1. `vector_math` 是 INTERFACE 库
2. `matrix_math` PUBLIC 依赖 `vector_math`
3. `app` PRIVATE 依赖 `matrix_math`
4. 验证：app 能直接用 vec3.h（通过传播链）

---

## 本章总结

```mermaid
mindmap
  root((Module 03\n现代Target))
    核心概念
      目标是CMake的基本单元
      PRIVATE/PUBLIC/INTERFACE
      属性自动传播
    命令
      target_include_directories
      target_link_libraries
      target_compile_options
      target_compile_definitions
      target_compile_features
      target_sources
    目标类型
      STATIC/SHARED库
      INTERFACE头文件库
      ALIAS别名
      IMPORTED外部目标
    最佳实践
      总是指定传播关键字
      用ALIAS统一命名风格
      用target_*不用全局命令
```

**下一章**：[Module 04 — 依赖管理](04_dependencies.md)
