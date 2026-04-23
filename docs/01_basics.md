# Module 01 — 基础与构建系统

## 1.1 为什么需要构建系统？

手动编译的痛苦：

```bash
# 只有3个文件时还好
g++ -std=c++17 -I include src/main.cpp src/foo.cpp src/bar.cpp -o app

# 100个文件时呢？依赖关系怎么追踪？跨平台怎么办？
```

构建系统解决的核心问题：

```mermaid
graph TD
    A[源代码变更] --> B{哪些文件受影响?}
    B --> C[只重编译受影响文件]
    C --> D[正确链接]
    D --> E[生成产物]

    F[平台差异] --> G[CMake抽象层]
    G --> H[Linux: Makefile/Ninja]
    G --> I[Windows: VS Solution]
    G --> J[macOS: Xcode]
```

**CMake 是元构建系统**：它不直接编译，而是生成原生构建文件。

## 1.2 CMake 工作流

```mermaid
sequenceDiagram
    participant Dev as 开发者
    participant CMake as CMake
    participant Build as 构建系统(Make/Ninja)
    participant Compiler as 编译器

    Dev->>CMake: cmake -B build (配置阶段)
    CMake->>CMake: 解析 CMakeLists.txt
    CMake->>Build: 生成 Makefile / build.ninja
    Dev->>Build: cmake --build build (构建阶段)
    Build->>Compiler: 调用 g++/clang++ 编译
    Compiler->>Build: .o 目标文件
    Build->>Build: 链接 → 可执行文件/库
```

三个阶段：
| 阶段 | 命令 | 做什么 |
|------|------|--------|
| **配置** | `cmake -B build` | 解析CMakeLists.txt，生成构建文件 |
| **构建** | `cmake --build build` | 调用底层构建工具编译链接 |
| **安装** | `cmake --install build` | 将产物安装到指定位置 |

## 1.3 第一个 CMakeLists.txt

### 项目结构

```
hello/
├── CMakeLists.txt
└── main.cpp
```

### main.cpp

```cpp
#include <iostream>

int main() {
    std::cout << "Hello, CMake!" << std::endl;
    return 0;
}
```

### CMakeLists.txt

```cmake
# 1. 声明最低版本要求（必须是第一行有效指令）
cmake_minimum_required(VERSION 3.14)

# 2. 声明项目
project(Hello
    VERSION 1.0.0
    DESCRIPTION "My first CMake project"
    LANGUAGES CXX
)

# 3. 创建可执行文件目标
add_executable(hello main.cpp)
```

### 构建与运行

```bash
# 在源码目录外构建（源外构建，强烈推荐）
cmake -B build
cmake --build build
./build/hello
```

> ⚠️ **永远使用源外构建**：不要在源码目录直接运行 `cmake .`，会污染源码目录。

## 1.4 cmake_minimum_required 详解

```cmake
cmake_minimum_required(VERSION 3.14)
```

这一行做了两件事：
1. 检查 CMake 版本，版本不足则报错退出
2. **激活该版本引入的新行为**（通过 `cmake_policy`）

常见版本里程碑：
| 版本 | 重要特性 |
|------|----------|
| 3.0 | 现代 target 系统 |
| 3.11 | FetchContent |
| 3.14 | FetchContent_MakeAvailable |
| 3.20 | cmake_path、预设(Presets) |
| 3.25 | cmake --workflow |

💡 **推荐**：新项目用 `3.14` 起步，享受 FetchContent；用 `3.20+` 获取预设支持。

## 1.5 project() 命令详解

```cmake
project(<名称>
    [VERSION <major>[.<minor>[.<patch>[.<tweak>]]]]
    [DESCRIPTION <描述>]
    [HOMEPAGE_URL <URL>]
    [LANGUAGES <语言...>]
)
```

`project()` 自动定义一组变量：

```cmake
project(MyApp VERSION 2.3.1 LANGUAGES CXX)

# 自动可用的变量：
# PROJECT_NAME          → "MyApp"
# PROJECT_VERSION       → "2.3.1"
# PROJECT_VERSION_MAJOR → "2"
# PROJECT_VERSION_MINOR → "3"
# PROJECT_VERSION_PATCH → "1"
# PROJECT_SOURCE_DIR    → 包含此CMakeLists.txt的目录
# PROJECT_BINARY_DIR    → 对应的构建目录
```

LANGUAGES 控制编译器检测：
```cmake
LANGUAGES C CXX        # C + C++（最常见）
LANGUAGES CXX          # 纯C++
LANGUAGES C CXX CUDA   # CUDA项目
LANGUAGES NONE         # 不检测编译器（用于脚本型项目）
```

## 1.6 add_executable 与 add_library

### 可执行文件

```cmake
add_executable(app main.cpp foo.cpp bar.cpp)
```

### 库

```cmake
# 静态库 (.a / .lib)
add_library(mylib STATIC src/foo.cpp src/bar.cpp)

# 动态库 (.so / .dll)
add_library(mylib SHARED src/foo.cpp src/bar.cpp)

# 由 BUILD_SHARED_LIBS 变量决定
add_library(mylib src/foo.cpp src/bar.cpp)
```

### 接口库（无源文件，纯头文件库）

```cmake
add_library(header_only INTERFACE)
target_include_directories(header_only INTERFACE include/)
```

## 1.7 多文件项目实战

### 项目结构

```
calculator/
├── CMakeLists.txt
├── include/
│   └── calculator.h
└── src/
    ├── main.cpp
    └── calculator.cpp
```

### include/calculator.h

```cpp
#pragma once

class Calculator {
public:
    int add(int a, int b);
    int sub(int a, int b);
    int mul(int a, int b);
};
```

### src/calculator.cpp

```cpp
#include "calculator.h"

int Calculator::add(int a, int b) { return a + b; }
int Calculator::sub(int a, int b) { return a - b; }
int Calculator::mul(int a, int b) { return a * b; }
```

### src/main.cpp

```cpp
#include <iostream>
#include "calculator.h"

int main() {
    Calculator calc;
    std::cout << "3 + 4 = " << calc.add(3, 4) << "\n";
    std::cout << "10 - 3 = " << calc.sub(10, 3) << "\n";
    std::cout << "6 * 7 = " << calc.mul(6, 7) << "\n";
}
```

### CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.14)
project(Calculator VERSION 1.0 LANGUAGES CXX)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)   # 禁用GNU扩展，保持标准C++

add_executable(calc
    src/main.cpp
    src/calculator.cpp
)

# 为目标添加头文件搜索路径
target_include_directories(calc PRIVATE include)
```

## 1.8 多目录项目实战

当项目变大，需要拆分到子目录：

### 项目结构

```
multidir/
├── CMakeLists.txt          ← 根CMakeLists
├── app/
│   ├── CMakeLists.txt      ← app子目录
│   └── main.cpp
└── lib/
    ├── CMakeLists.txt      ← lib子目录
    ├── include/
    │   └── mathlib.h
    └── mathlib.cpp
```

### lib/CMakeLists.txt

```cmake
add_library(mathlib STATIC mathlib.cpp)

target_include_directories(mathlib
    PUBLIC                      # PUBLIC: 使用者也能看到这个路径
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)
```

### app/CMakeLists.txt

```cmake
add_executable(app main.cpp)

target_link_libraries(app PRIVATE mathlib)  # 链接mathlib库
```

### 根 CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.14)
project(MultiDir VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 顺序重要：lib先定义，app才能使用
add_subdirectory(lib)
add_subdirectory(app)
```

```mermaid
graph TD
    A[根 CMakeLists.txt] -->|add_subdirectory| B[lib/CMakeLists.txt]
    A -->|add_subdirectory| C[app/CMakeLists.txt]
    B --> D[target: mathlib]
    C --> E[target: app]
    E -->|target_link_libraries| D
```

## 1.9 常用内置变量

```cmake
# 路径变量
CMAKE_SOURCE_DIR        # 顶层源码目录（根CMakeLists所在）
CMAKE_BINARY_DIR        # 顶层构建目录
CMAKE_CURRENT_SOURCE_DIR  # 当前处理的CMakeLists.txt所在目录
CMAKE_CURRENT_BINARY_DIR  # 当前CMakeLists对应的构建目录

# 编译器变量
CMAKE_CXX_COMPILER      # C++编译器路径
CMAKE_C_COMPILER        # C编译器路径
CMAKE_CXX_COMPILER_ID   # "GNU" / "Clang" / "MSVC"

# 构建类型
CMAKE_BUILD_TYPE        # "Debug" / "Release" / "RelWithDebInfo"

# 系统变量
CMAKE_SYSTEM_NAME       # "Linux" / "Windows" / "Darwin"
CMAKE_SYSTEM_PROCESSOR  # "x86_64" / "aarch64"
UNIX / WIN32 / APPLE    # 布尔变量
```

## 1.10 指定构建类型

```bash
# 配置时指定
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake -B build -DCMAKE_BUILD_TYPE=Debug

# CMakeLists.txt 中设置默认值（如果用户没有指定）
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()
```

各构建类型对应的编译标志：
| 类型 | 标志 | 用途 |
|------|------|------|
| `Debug` | `-g -O0` | 开发调试 |
| `Release` | `-O3 -DNDEBUG` | 发布 |
| `RelWithDebInfo` | `-O2 -g -DNDEBUG` | 带调试信息的发布版 |
| `MinSizeRel` | `-Os -DNDEBUG` | 最小尺寸 |

## 1.11 CMake 命令行速查

```bash
# 配置
cmake -B build                          # 基本配置
cmake -B build -G Ninja                 # 使用Ninja生成器
cmake -B build -DCMAKE_BUILD_TYPE=Release  # 指定构建类型
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr/local  # 指定安装路径

# 构建
cmake --build build                     # 构建所有目标
cmake --build build --target app        # 只构建指定目标
cmake --build build -j8                 # 8线程并行
cmake --build build --clean-first       # 先清理再构建

# 安装
cmake --install build
cmake --install build --prefix /tmp/staging  # 临时安装路径

# 清理
cmake --build build --target clean      # 清理构建产物（保留CMake缓存）
rm -rf build                            # 彻底清理

# 查看帮助
cmake --help
cmake --help-command add_executable     # 查看特定命令的帮助
cmake --help-variable CMAKE_BUILD_TYPE  # 查看特定变量的帮助
```

## 1.12 实战练习

### 练习1：构建单文件项目

在 `/home/aoi/ClaudeWorkSpace/cmake_mastery/projects/p01_hello/` 创建并构建一个 Hello World。

### 练习2：静态库项目

创建 `p02_static_lib/`：
- 实现一个字符串工具库 `strutils`（`to_upper`, `to_lower`, `trim`）
- 将库和可执行文件分到不同 CMakeLists.txt

### 练习3：动态库项目

将练习2改为动态库，观察 `.so` 文件的生成位置。

---

## 本章总结

```mermaid
mindmap
  root((Module 01))
    构建流程
      配置阶段
      构建阶段
      安装阶段
    核心命令
      cmake_minimum_required
      project
      add_executable
      add_library
      add_subdirectory
      target_include_directories
      target_link_libraries
    重要变量
      CMAKE_SOURCE_DIR
      CMAKE_BUILD_TYPE
      CMAKE_CXX_STANDARD
    最佳实践
      源外构建
      指定LANGUAGES
      禁用扩展
```

**下一章**：[Module 02 — 变量·缓存·属性](02_variables.md)
