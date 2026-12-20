# SPDX-FileCopyrightText: 2026 Cboard contributors
#
# SPDX-License-Identifier: GPL-3.0-or-later

cmake_minimum_required(VERSION 4.1)

project(cboard-native LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "构建类型" FORCE)
endif()

# 所有第三方库都以静态库形式编进 librime_jni.so
set(BUILD_SHARED_LIBS OFF CACHE BOOL "构建静态库" FORCE)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 体积控制：默认隐藏符号并按节回收；JNI 入口由 JNIEXPORT 显式保持导出
add_compile_options(-fvisibility=hidden -fvisibility-inlines-hidden
                    -ffunction-sections -fdata-sections)
add_link_options(-Wl,--gc-sections)

set(CBOARD_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(CBOARD_THIRD_PARTY "${CBOARD_ROOT}/third_party")
set(CBOARD_LIBRIME "${CBOARD_THIRD_PARTY}/librime")

list(PREPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# 可复现构建：去掉调试信息里的绝对路径
add_library(cboard-reproducible-build INTERFACE IMPORTED)
set_target_properties(
  cboard-reproducible-build
  PROPERTIES INTERFACE_COMPILE_OPTIONS
             "-ffile-prefix-map=${CMAKE_CURRENT_SOURCE_DIR}=.")

include(Boost)
include(Dependencies)
include(Rime)

add_subdirectory(jni)
