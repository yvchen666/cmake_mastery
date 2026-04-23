# Module 07 — 安装与打包 CPack

## 7.1 install() 命令

`install()` 定义构建产物如何安装到目标系统。

```cmake
cmake --install build                          # 安装到默认前缀
cmake --install build --prefix /tmp/staging   # 安装到临时目录
```

### 安装目标（可执行文件/库）

```cmake
install(TARGETS <target>...
    [RUNTIME DESTINATION <路径>]    # 可执行文件 / Windows DLL
    [LIBRARY DESTINATION <路径>]    # 动态库 (.so)
    [ARCHIVE DESTINATION <路径>]    # 静态库 (.a)
    [INCLUDES DESTINATION <路径>]   # 头文件路径（写入导出信息）
    [PUBLIC_HEADER DESTINATION <路径>]
)
```

```cmake
add_executable(myapp main.cpp)
add_library(mylib SHARED src.cpp)

install(TARGETS myapp mylib
    RUNTIME DESTINATION bin       # myapp → ${prefix}/bin/myapp
    LIBRARY DESTINATION lib       # mylib.so → ${prefix}/lib/mylib.so
    ARCHIVE DESTINATION lib       # mylib.a → ${prefix}/lib/mylib.a
)
```

### 安装文件

```cmake
# 安装头文件
install(FILES
    include/mylib.h
    include/mylib_utils.h
    DESTINATION include/mylib
)

# 安装目录（保持目录结构）
install(DIRECTORY include/mylib/
    DESTINATION include/mylib
    FILES_MATCHING PATTERN "*.h"  # 只安装 .h 文件
    PATTERN "internal/*" EXCLUDE  # 排除 internal 目录
)

# 安装配置文件
install(FILES config/myapp.conf.example
    DESTINATION etc/myapp
    RENAME myapp.conf
)
```

### 安装脚本

```cmake
install(SCRIPT cmake/post_install.cmake)   # 运行 CMake 脚本
install(CODE "message(STATUS \"Installation done\")")  # 运行 CMake 代码
```

## 7.2 GNUInstallDirs — 标准目录

不要硬编码路径，使用标准模块：

```cmake
include(GNUInstallDirs)

# 提供的变量：
# CMAKE_INSTALL_BINDIR     → bin
# CMAKE_INSTALL_LIBDIR     → lib 或 lib64
# CMAKE_INSTALL_INCLUDEDIR → include
# CMAKE_INSTALL_DATADIR    → share
# CMAKE_INSTALL_DOCDIR     → share/doc/<project>
# CMAKE_INSTALL_MANDIR     → share/man
# CMAKE_INSTALL_SYSCONFDIR → etc

install(TARGETS myapp
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
```

## 7.3 导出目标（让别人 find_package 你的库）

这让其他 CMake 项目可以用 `find_package` 找到并使用你的库。

### 完整导出流程

```cmake
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# 1. 安装目标并关联导出集合
install(TARGETS mylib
    EXPORT  MyLibTargets                           # 导出集合名
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# 2. 安装头文件
install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# 3. 安装导出文件（让 find_package 能找到 MyLib::mylib）
install(EXPORT MyLibTargets
    FILE        MyLibTargets.cmake
    NAMESPACE   MyLib::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MyLib
)

# 4. 生成 ConfigVersion.cmake
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/MyLibConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion   # 兼容同主版本
)

# 5. 配置 Config.cmake
configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/MyLibConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/MyLibConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MyLib
)

# 6. 安装 Config 文件
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/MyLibConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/MyLibConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MyLib
)
```

### cmake/MyLibConfig.cmake.in

```cmake
@PACKAGE_INIT@

include("${CMAKE_CURRENT_LIST_DIR}/MyLibTargets.cmake")

check_required_components(MyLib)
```

### 使用方（另一个项目）

```cmake
find_package(MyLib REQUIRED)
target_link_libraries(app PRIVATE MyLib::mylib)
```

## 7.4 CPack — 生成安装包

CPack 可以将构建产物打包为 DEB、RPM、ZIP、NSIS 等格式。

### 基本配置

```cmake
# 在 CMakeLists.txt 末尾（install() 之后）添加

set(CPACK_PACKAGE_NAME "${PROJECT_NAME}")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_VENDOR "MyCompany")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "My awesome application")
set(CPACK_PACKAGE_CONTACT "admin@example.com")

# 安装包内容来自 install() 规则
include(CPack)
```

```bash
# 生成包
cmake --build build
cpack --config build/CPackConfig.cmake

# 生成特定格式
cpack --config build/CPackConfig.cmake -G DEB
cpack --config build/CPackConfig.cmake -G TGZ
```

### DEB 包配置

```cmake
set(CPACK_GENERATOR "DEB")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Your Name <you@example.com>")
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libc6 (>= 2.14), libstdc++6")
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)  # 自动生成文件名

include(CPack)
```

### RPM 包配置

```cmake
set(CPACK_GENERATOR "RPM")
set(CPACK_RPM_PACKAGE_REQUIRES "glibc >= 2.14")
set(CPACK_RPM_PACKAGE_LICENSE "MIT")
set(CPACK_RPM_PACKAGE_GROUP "Applications/System")

include(CPack)
```

### ZIP/TGZ 包

```cmake
set(CPACK_GENERATOR "TGZ;ZIP")
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/packages")

include(CPack)
```

### 组件安装

```cmake
# 定义安装组件
install(TARGETS mylib
    EXPORT MyLibTargets
    LIBRARY DESTINATION lib
    COMPONENT runtime
)

install(DIRECTORY include/
    DESTINATION include
    COMPONENT development
)

install(FILES doc/manual.pdf
    DESTINATION share/doc/mylib
    COMPONENT documentation
)

# CPack 组件配置
set(CPACK_COMPONENTS_ALL runtime development documentation)
set(CPACK_COMPONENT_RUNTIME_DISPLAY_NAME "Runtime Libraries")
set(CPACK_COMPONENT_DEVELOPMENT_DISPLAY_NAME "Development Files")
set(CPACK_COMPONENT_DEVELOPMENT_DEPENDS runtime)
set(CPACK_COMPONENT_DOCUMENTATION_DISPLAY_NAME "Documentation")

include(CPack)
```

```bash
# 只打包 runtime 组件
cpack -G DEB --config build/CPackConfig.cmake -D CPACK_COMPONENTS_ALL=runtime
```

## 7.5 完整实战

### CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.14)
project(DataTools VERSION 1.2.3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# ── 库 ───────────────────────────────────────────────────────
add_library(datatools src/parser.cpp src/formatter.cpp)
add_library(DataTools::datatools ALIAS datatools)

target_include_directories(datatools
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(datatools PUBLIC cxx_std_17)

# ── 可执行文件 ───────────────────────────────────────────────
add_executable(dtool app/main.cpp)
target_link_libraries(dtool PRIVATE datatools)

# ── 安装 ─────────────────────────────────────────────────────
install(TARGETS datatools dtool
    EXPORT DataToolsTargets
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}         COMPONENT Runtime
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}         COMPONENT Runtime
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}         COMPONENT Development
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    COMPONENT Development
)

install(EXPORT DataToolsTargets
    FILE        DataToolsTargets.cmake
    NAMESPACE   DataTools::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/DataTools
    COMPONENT Development
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/DataToolsConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

configure_package_config_file(
    cmake/DataToolsConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/DataToolsConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/DataTools
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/DataToolsConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/DataToolsConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/DataTools
    COMPONENT Development
)

# ── CPack ────────────────────────────────────────────────────
set(CPACK_PACKAGE_NAME "datatools")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_VENDOR "Example Corp")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Data processing tools")
set(CPACK_PACKAGE_CONTACT "dev@example.com")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")

# 多生成器
set(CPACK_GENERATOR "TGZ;DEB")
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libc6 (>= 2.17)")

# 组件
set(CPACK_COMPONENTS_ALL Runtime Development)
set(CPACK_COMPONENT_RUNTIME_DISPLAY_NAME "Runtime")
set(CPACK_COMPONENT_DEVELOPMENT_DISPLAY_NAME "Development")
set(CPACK_COMPONENT_DEVELOPMENT_DEPENDS Runtime)

include(CPack)
```

---

## 本章总结

```mermaid
mindmap
  root((Module 07\n安装与打包))
    install命令
      TARGETS
      FILES/DIRECTORY
      EXPORT导出
    GNUInstallDirs
      标准目录变量
      跨平台兼容
    导出系统
      EXPORT关键字
      CMakePackageConfigHelpers
      Config.cmake.in
      让别人find_package
    CPack
      DEB/RPM包
      ZIP/TGZ包
      组件安装
```

**下一章**：[Module 08 — 工具链与交叉编译](08_toolchain.md)
