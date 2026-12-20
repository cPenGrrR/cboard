# SPDX-FileCopyrightText: 2015 - 2024 Rime community
# SPDX-FileCopyrightText: 2026 Cboard contributors
#
# SPDX-License-Identifier: GPL-3.0-or-later
#
# 改编自 Trime 的 jni/cmake/Boost.cmake（GPL-3.0-or-later），修改点：
#   - 下载到 native/.cache 并按 SHA256 校验；
#   - 只构建 librime 用到的库；
#   - 额外提供树内 BoostConfig，让 librime 的 find_package(Boost CONFIG) 命中。

set(CBOARD_BOOST_VERSION 1.92.0)
set(CBOARD_BOOST_SHA256
    9bed76128d4e46755dbe818487788c6fceb6f72b378f4daa49b7e1e600d9088d)
set(CBOARD_BOOST_URL
    "https://github.com/boostorg/boost/releases/download/boost-${CBOARD_BOOST_VERSION}/boost-${CBOARD_BOOST_VERSION}-cmake.tar.xz"
)

set(CBOARD_CACHE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.cache"
    CACHE PATH "原生构建的下载缓存目录")

set(_cboard_boost_archive
    "${CBOARD_CACHE_DIR}/boost-${CBOARD_BOOST_VERSION}-cmake.tar.xz")
set(_cboard_boost_dir "${CBOARD_CACHE_DIR}/boost-${CBOARD_BOOST_VERSION}")
set(CBOARD_BOOST_ROOT "${_cboard_boost_dir}")

if(NOT EXISTS "${_cboard_boost_dir}/CMakeLists.txt")
  if(NOT EXISTS "${_cboard_boost_archive}")
    message(STATUS "下载 Boost ${CBOARD_BOOST_VERSION} ...")
    file(
      DOWNLOAD "${CBOARD_BOOST_URL}" "${_cboard_boost_archive}"
      EXPECTED_HASH "SHA256=${CBOARD_BOOST_SHA256}"
      SHOW_PROGRESS
      TLS_VERIFY ON)
  endif()
  message(STATUS "解压 Boost ${CBOARD_BOOST_VERSION} ...")
  file(ARCHIVE_EXTRACT INPUT "${_cboard_boost_archive}" DESTINATION
       "${CBOARD_CACHE_DIR}")
endif()

# librime 用到的 Boost 库：除 regex 外都是头文件库
set(BOOST_INCLUDE_LIBRARIES
    algorithm
    container
    container_hash
    crc
    interprocess
    intrusive
    preprocessor
    range
    regex
    scope_exit
    signals2
    unordered
    utility
    vmd)
set(BOOST_ENABLE_COMPATIBILITY_TARGETS ON)
set(BOOST_SKIP_INSTALL_RULES ON)

add_subdirectory("${_cboard_boost_dir}" boost EXCLUDE_FROM_ALL)

# 让 librime 内部的 find_package(Boost ... CONFIG) 命中树内目标。
# Config 模式不会检查 <prefix>/BoostConfig.cmake 本身，所以用 Boost_DIR 直接指过去。
set(CBOARD_BOOST_PACKAGE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/cmake/boost-package")
set(Boost_DIR "${CBOARD_BOOST_PACKAGE_DIR}")
list(APPEND CMAKE_PREFIX_PATH "${CBOARD_BOOST_PACKAGE_DIR}")
