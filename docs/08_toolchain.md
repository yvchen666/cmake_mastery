# Module 08 — 工具链与交叉编译

## 8.1 工具链文件

工具链文件（Toolchain File）告诉 CMake 使用哪个编译器、目标平台是什么。

```bash
cmake -B build -DCMAKE_TOOLCHAIN_FILE=cmake/arm-linux.cmake
```

### 最小工具链文件结构

```cmake
# cmake/arm-linux-gnueabihf.cmake

# 1. 目标系统
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)

# 2. 编译器（路径或名称）
set(CMAKE_C_COMPILER   arm-linux-gnueabihf-gcc)
set(CMAKE_CXX_COMPILER arm-linux-gnueabihf-g++)
set(CMAKE_AR           arm-linux-gnueabihf-ar)
set(CMAKE_STRIP        arm-linux-gnueabihf-strip)

# 3. Sysroot（目标系统的根文件系统，包含头文件和库）
set(CMAKE_SYSROOT /opt/arm-sysroot)

# 4. 查找规则：只在sysroot中查找库和头文件
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)   # 程序在主机上
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)    # 库在sysroot
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)    # 头文件在sysroot
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)    # 包在sysroot
```

## 8.2 CMAKE_SYSTEM_NAME 常用值

| 值 | 目标平台 |
|---|---------|
| `Linux` | Linux |
| `Windows` | Windows |
| `Darwin` | macOS |
| `Android` | Android |
| `iOS` | iOS |
| `Emscripten` | WebAssembly |
| `Generic` | 裸机（无OS，嵌入式） |

## 8.3 ARM Linux 交叉编译示例

### 安装工具链

```bash
sudo apt install gcc-arm-linux-gnueabihf g++-arm-linux-gnueabihf
```

### cmake/arm-linux-gnueabihf.cmake

```cmake
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)

# 工具链前缀
set(TOOLCHAIN_PREFIX arm-linux-gnueabihf)

set(CMAKE_C_COMPILER   ${TOOLCHAIN_PREFIX}-gcc)
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PREFIX}-g++)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
```

```bash
cmake -B build-arm \
    -DCMAKE_TOOLCHAIN_FILE=cmake/arm-linux-gnueabihf.cmake \
    -DCMAKE_BUILD_TYPE=Release

cmake --build build-arm

file build-arm/myapp
# build-arm/myapp: ELF 32-bit LSB executable, ARM, ...
```

## 8.4 Android 交叉编译

Android NDK 自带工具链文件：

```bash
cmake -B build-android \
    -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-21 \
    -DANDROID_STL=c++_shared
```

### android.toolchain.cmake 常用变量

| 变量 | 说明 | 常用值 |
|------|------|--------|
| `ANDROID_ABI` | CPU架构 | `arm64-v8a`, `armeabi-v7a`, `x86_64` |
| `ANDROID_PLATFORM` | 最低API级别 | `android-21` |
| `ANDROID_STL` | C++标准库 | `c++_shared`, `c++_static`, `none` |

## 8.5 嵌入式裸机（无OS）

```cmake
# cmake/stm32f4.cmake
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(CMAKE_C_COMPILER   arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER arm-none-eabi-g++)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
set(CMAKE_OBJCOPY      arm-none-eabi-objcopy)
set(CMAKE_SIZE         arm-none-eabi-size)

# 对于裸机，不要尝试链接测试
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# MCU 特定标志
set(MCU_FLAGS "-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard")
set(CMAKE_C_FLAGS_INIT   "${MCU_FLAGS}")
set(CMAKE_CXX_FLAGS_INIT "${MCU_FLAGS}")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${MCU_FLAGS} -nostartfiles")
```

```cmake
# CMakeLists.txt（STM32 项目）
cmake_minimum_required(VERSION 3.14)
project(STM32App C ASM)

# 链接脚本
set(LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/STM32F407VGTx_FLASH.ld)

add_executable(firmware
    src/main.c
    src/startup_stm32f407xx.s
    src/system_stm32f4xx.c
)

target_compile_options(firmware PRIVATE
    -Wall -fdata-sections -ffunction-sections
)

target_link_options(firmware PRIVATE
    -T${LINKER_SCRIPT}
    -Wl,--gc-sections
    -Wl,-Map=${PROJECT_NAME}.map
)

# 生成 .hex 和 .bin
add_custom_command(TARGET firmware POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:firmware> firmware.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:firmware> firmware.bin
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:firmware>
    COMMENT "Building HEX and BIN files"
)
```

## 8.6 Emscripten（WebAssembly）

```bash
# 使用 emcmake 包装（自动设置工具链）
emcmake cmake -B build-wasm
cmake --build build-wasm
```

或手动指定：

```bash
cmake -B build-wasm \
    -DCMAKE_TOOLCHAIN_FILE=$EMSDK/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake
```

## 8.7 多架构构建

```cmake
# build.sh
#!/bin/bash
TOOLCHAINS=(
    "cmake/x86_64-linux.cmake"
    "cmake/arm-linux-gnueabihf.cmake"
    "cmake/aarch64-linux-gnu.cmake"
)

for tc in "${TOOLCHAINS[@]}"; do
    arch=$(basename $tc .cmake)
    echo "Building for $arch..."
    cmake -B build-$arch -DCMAKE_TOOLCHAIN_FILE=$tc -DCMAKE_BUILD_TYPE=Release
    cmake --build build-$arch -j$(nproc)
done
```

## 8.8 检测交叉编译

```cmake
if(CMAKE_CROSSCOMPILING)
    message(STATUS "Cross-compiling for ${CMAKE_SYSTEM_NAME}/${CMAKE_SYSTEM_PROCESSOR}")
    # 交叉编译时禁用某些测试
    set(ENABLE_TESTS OFF)
else()
    message(STATUS "Native build")
endif()
```

## 8.9 选择编译器（不用工具链文件）

```bash
# 方式1：环境变量
CC=clang CXX=clang++ cmake -B build

# 方式2：CMake 变量
cmake -B build -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++

# 方式3：在 CMakeLists.txt（必须在 project() 之前）
set(CMAKE_C_COMPILER   "clang"   CACHE STRING "" FORCE)
set(CMAKE_CXX_COMPILER "clang++" CACHE STRING "" FORCE)
```

> ⚠️ 编译器只能在**首次配置时**设置。已存在的构建目录更换编译器需要删除重配。

---

## 本章总结

```mermaid
mindmap
  root((Module 08\n工具链))
    工具链文件
      CMAKE_TOOLCHAIN_FILE
      CMAKE_SYSTEM_NAME
      CMAKE_SYSROOT
      查找根路径模式
    常见平台
      ARM Linux
      Android NDK
      裸机 Generic
      Emscripten WASM
    实践
      TRY_COMPILE_TARGET_TYPE
      CMAKE_CROSSCOMPILING检测
      多架构构建脚本
```

**下一章**：[Module 09 — 调试·优化·最佳实践](09_best_practices.md)
