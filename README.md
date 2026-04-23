# CMake 完全掌握系列

> 系统 + 实战，从零到精通

## 课程结构

```mermaid
graph LR
    A[Module 01\n基础与构建系统] --> B[Module 02\n变量·缓存·属性]
    B --> C[Module 03\n现代Target系统]
    C --> D[Module 04\n依赖管理]
    D --> E[Module 05\n生成器表达式]
    E --> F[Module 06\n测试 CTest]
    F --> G[Module 07\n安装与打包 CPack]
    G --> H[Module 08\n工具链与交叉编译]
    H --> I[Module 09\n调试·优化·最佳实践]
```

| # | 模块 | 核心内容 | 实战项目 |
|---|------|----------|----------|
| 01 | [基础与构建系统](docs/01_basics.md) | CMakeLists.txt结构、构建流程、目录组织 | 单文件→多文件→多目录 |
| 02 | [变量·缓存·属性](docs/02_variables.md) | 变量作用域、缓存变量、目录/目标属性 | 可配置构建系统 |
| 03 | [现代Target系统](docs/03_targets.md) | INTERFACE/PUBLIC/PRIVATE、传播链 | 静态库+动态库+可执行文件 |
| 04 | [依赖管理](docs/04_dependencies.md) | find_package、FetchContent、ExternalProject | 集成第三方库 |
| 05 | [生成器表达式](docs/05_genex.md) | $<...> 语法、条件/目标/平台表达式 | 精细化编译控制 |
| 06 | [测试 CTest](docs/06_testing.md) | add_test、CTest、GoogleTest集成 | 完整测试框架 |
| 07 | [安装与打包 CPack](docs/07_install_pack.md) | install()、CPack、DEB/RPM/ZIP | 发布工程 |
| 08 | [工具链与交叉编译](docs/08_toolchain.md) | CMAKE_TOOLCHAIN_FILE、sysroot、嵌入式 | ARM交叉编译 |
| 09 | [调试·优化·最佳实践](docs/09_best_practices.md) | --trace、message()、常见坑、工程模板 | 生产级项目结构 |

## 环境要求

```bash
cmake --version   # >= 3.14 推荐 3.20+
g++ --version     # >= 7
ninja --version   # 可选，推荐
```

## 快速开始

```bash
cd /home/aoi/ClaudeWorkSpace/cmake_mastery/projects
# 每个模块有对应实战项目
ls
```

---

> 所有示例代码均可独立构建运行。文档中 ⚠️ 表示常见陷阱，💡 表示最佳实践。
