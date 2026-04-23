# Module 06 — 测试 CTest

## 6.1 CTest 概览

CTest 是 CMake 内置的测试运行器，负责：
- 发现和注册测试
- 运行测试并收集结果
- 支持并行运行、超时控制、筛选

```mermaid
graph LR
    A[add_test 注册测试] --> B[CTest 运行]
    B --> C{测试结果}
    C -->|退出码 0| D[PASS]
    C -->|退出码 非0| E[FAIL]
    C -->|超时| F[TIMEOUT]
```

## 6.2 基础用法

### 启用测试

```cmake
# 根 CMakeLists.txt
cmake_minimum_required(VERSION 3.14)
project(MyProject LANGUAGES CXX)

enable_testing()  # 必须在根目录调用

add_subdirectory(tests)
```

### 添加测试

```cmake
# tests/CMakeLists.txt
add_executable(test_math test_math.cpp)
target_link_libraries(test_math PRIVATE mylib)

# 注册测试
add_test(
    NAME    test_math          # 测试名称
    COMMAND test_math          # 运行的命令（可执行文件名）
)
```

### 运行测试

```bash
cmake --build build
ctest --test-dir build            # 运行所有测试
ctest --test-dir build -V         # 详细输出
ctest --test-dir build -R "math"  # 只运行名称含 "math" 的测试
ctest --test-dir build -j8        # 8线程并行运行
```

## 6.3 add_test 详解

```cmake
add_test(
    NAME    <测试名>
    COMMAND <命令> [参数...]
    [WORKING_DIRECTORY <工作目录>]
    [CONFIGURATIONS <配置...>]   # 只在指定配置下运行
)
```

```cmake
# 带参数的测试
add_test(NAME test_server COMMAND server_test --port 8080 --timeout 10)

# 指定工作目录
add_test(NAME test_file_io
    COMMAND file_test
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/testdata
)

# 只在 Debug 配置运行
add_test(NAME test_debug_only
    COMMAND debug_test
    CONFIGURATIONS Debug
)
```

## 6.4 测试属性

```cmake
# 设置测试超时（秒）
set_tests_properties(test_slow PROPERTIES TIMEOUT 30)

# 设置期望的返回值（非0也可以是PASS）
set_tests_properties(test_fail PROPERTIES WILL_FAIL TRUE)

# 设置环境变量
set_tests_properties(test_env PROPERTIES
    ENVIRONMENT "MY_VAR=hello;OTHER_VAR=world"
)

# 测试标签（用于筛选）
set_tests_properties(test_math PROPERTIES LABELS "unit;fast")
set_tests_properties(test_integration PROPERTIES LABELS "integration;slow")

# 批量设置
set_tests_properties(test1 test2 test3 PROPERTIES TIMEOUT 60)
```

```bash
# 按标签运行
ctest --test-dir build -L "unit"          # 运行有 unit 标签的
ctest --test-dir build -LE "slow"         # 排除有 slow 标签的
ctest --test-dir build -L "unit" -j4     # 并行运行unit测试
```

## 6.5 Google Test 集成

GoogleTest 是 C++ 最流行的测试框架，CMake 提供了专门的集成模块。

### 项目结构

```
project/
├── CMakeLists.txt
├── src/
│   ├── calculator.h
│   └── calculator.cpp
└── tests/
    ├── CMakeLists.txt
    ├── test_calculator.cpp
    └── test_string_utils.cpp
```

### 根 CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.14)
project(GTestDemo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 主库
add_library(mylib STATIC src/calculator.cpp)
target_include_directories(mylib PUBLIC src)

# 测试
option(BUILD_TESTS "Build tests" ON)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
```

### tests/CMakeLists.txt

```cmake
include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)

# 重要：禁止 GTest 覆盖 MSVC 的编译器选项
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
# 不构建 GMock
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

# 使用 GoogleTest 的 CMake 模块
include(GoogleTest)

# ── 测试可执行文件 ──────────────────────────────────────────
add_executable(tests_calculator test_calculator.cpp)
target_link_libraries(tests_calculator PRIVATE
    mylib
    GTest::gtest_main    # 包含 main 函数的 gtest
)

# 自动发现测试用例（推荐！）
gtest_discover_tests(tests_calculator)

# ── 另一个测试文件 ──────────────────────────────────────────
add_executable(tests_strings test_string_utils.cpp)
target_link_libraries(tests_strings PRIVATE
    mylib
    GTest::gtest_main
)
gtest_discover_tests(tests_strings)
```

### 测试代码示例

```cpp
// test_calculator.cpp
#include <gtest/gtest.h>
#include "calculator.h"

class CalculatorTest : public ::testing::Test {
protected:
    Calculator calc;
};

TEST_F(CalculatorTest, Add) {
    EXPECT_EQ(calc.add(2, 3), 5);
    EXPECT_EQ(calc.add(-1, 1), 0);
    EXPECT_EQ(calc.add(0, 0), 0);
}

TEST_F(CalculatorTest, Divide) {
    EXPECT_DOUBLE_EQ(calc.divide(10.0, 4.0), 2.5);
}

TEST_F(CalculatorTest, DivideByZero) {
    EXPECT_THROW(calc.divide(1.0, 0.0), std::invalid_argument);
}

// 参数化测试
class AddTest : public ::testing::TestWithParam<std::tuple<int,int,int>> {};

TEST_P(AddTest, Check) {
    auto [a, b, expected] = GetParam();
    EXPECT_EQ(Calculator{}.add(a, b), expected);
}

INSTANTIATE_TEST_SUITE_P(
    AddTests,
    AddTest,
    ::testing::Values(
        std::make_tuple(1, 2, 3),
        std::make_tuple(-1, -1, -2),
        std::make_tuple(100, -100, 0)
    )
);
```

### gtest_discover_tests vs add_test

```cmake
# 方式1：gtest_discover_tests（推荐）
# 自动发现所有 TEST/TEST_F/TEST_P，每个都成为独立的 ctest 测试
gtest_discover_tests(my_test_exe)

# 方式2：gtest_add_tests（旧式，仍支持）
# 扫描源文件发现测试（编译前）
gtest_add_tests(TARGET my_test_exe)

# 方式3：手动 add_test（粗粒度）
add_test(NAME all_tests COMMAND my_test_exe)
```

`gtest_discover_tests` 的优势：在**运行时**发现测试，不用扫描源码，对参数化测试也能正确处理。

## 6.6 CTest 高级功能

### 测试依赖（按顺序运行）

```cmake
# test_b 在 test_a 之后运行
set_tests_properties(test_b PROPERTIES DEPENDS test_a)
```

### 测试夹具（Fixture）

```cmake
# 启动测试前运行 setup，之后运行 teardown
add_test(NAME fixture_setup COMMAND setup_db.sh)
set_tests_properties(fixture_setup PROPERTIES FIXTURES_SETUP MyDB)

add_test(NAME fixture_teardown COMMAND teardown_db.sh)
set_tests_properties(fixture_teardown PROPERTIES FIXTURES_CLEANUP MyDB)

add_test(NAME test_with_db COMMAND test_db)
set_tests_properties(test_with_db PROPERTIES FIXTURES_REQUIRED MyDB)
```

### 超时和资源控制

```cmake
# 并行运行时限制同时运行的数量
set_tests_properties(test_heavy PROPERTIES
    RESOURCE_GROUPS "heavy:1"   # 同时只运行1个heavy测试
)

ctest --resource-spec-file resources.json
```

### 在 CMakeLists.txt 中设置 CTest 选项

```cmake
# 设置默认测试超时（秒）
set(CTEST_TEST_TIMEOUT 60)

# 设置输出目录
set(CTEST_OUTPUT_ON_FAILURE TRUE)  # 失败时显示输出
```

## 6.7 测试覆盖率

### GCC/Clang 覆盖率

```cmake
option(ENABLE_COVERAGE "Enable coverage reporting" OFF)

if(ENABLE_COVERAGE)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(mylib PRIVATE --coverage -O0)
        target_link_options(mylib PRIVATE --coverage)
    endif()
endif()
```

```bash
# 构建并运行测试
cmake -B build -DENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build

# 生成覆盖率报告（需要 lcov）
lcov --capture --directory build --output-file coverage.info
lcov --remove coverage.info '/usr/*' '*/tests/*' --output-file coverage.info
genhtml coverage.info --output-directory coverage_report
```

### 使用 cmake 模块

```cmake
# cmake/CodeCoverage.cmake（第三方模块）
include(CodeCoverage)
append_coverage_compiler_flags()
setup_target_for_coverage_lcov(
    NAME coverage
    EXECUTABLE ctest
    DEPENDENCIES all_tests
)
```

## 6.8 完整实战项目

### 项目结构

```
math_suite/
├── CMakeLists.txt
├── include/
│   └── math/
│       ├── matrix.h
│       └── vector.h
├── src/
│   ├── matrix.cpp
│   └── vector.cpp
└── tests/
    ├── CMakeLists.txt
    ├── test_matrix.cpp
    ├── test_vector.cpp
    └── integration/
        ├── CMakeLists.txt
        └── test_transform.cpp
```

### tests/CMakeLists.txt

```cmake
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

include(GoogleTest)

# 工具函数：创建测试目标
function(add_math_test name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE
        math_lib
        GTest::gtest_main
    )
    target_compile_options(${name} PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra>
    )
    gtest_discover_tests(${name}
        PROPERTIES LABELS "unit"
    )
endfunction()

add_math_test(test_matrix)
add_math_test(test_vector)

# 集成测试子目录
add_subdirectory(integration)
```

### tests/integration/CMakeLists.txt

```cmake
add_executable(test_integration test_transform.cpp)
target_link_libraries(test_integration PRIVATE
    math_lib
    GTest::gtest_main
)
gtest_discover_tests(test_integration
    PROPERTIES
        LABELS "integration"
        TIMEOUT 120
)
```

### 运行命令

```bash
cmake -B build -DBUILD_TESTS=ON
cmake --build build -j$(nproc)

# 只跑单元测试
ctest --test-dir build -L unit -j4 --output-on-failure

# 只跑集成测试
ctest --test-dir build -L integration

# 输出详细结果
ctest --test-dir build -V

# 重新运行上次失败的测试
ctest --test-dir build --rerun-failed
```

---

## 本章总结

```mermaid
mindmap
  root((Module 06\nCTest))
    基础
      enable_testing
      add_test
      ctest命令
    测试属性
      TIMEOUT
      LABELS
      WILL_FAIL
      FIXTURES
    GoogleTest集成
      FetchContent引入
      gtest_discover_tests
      TEST_F/TEST_P
    高级功能
      测试依赖
      测试夹具
      覆盖率
      并行运行
```

**下一章**：[Module 07 — 安装与打包 CPack](07_install_pack.md)
