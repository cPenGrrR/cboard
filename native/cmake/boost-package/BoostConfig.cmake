# SPDX-FileCopyrightText: 2026 Cboard contributors
#
# SPDX-License-Identifier: GPL-3.0-or-later
#
# 树内 Boost 包配置：librime 调用 find_package(Boost 1.83.0 CONFIG) 时命中本文件，
# 直接复用 add_subdirectory() 产生的目标，无需把 Boost 安装到前缀目录。

if(NOT TARGET Boost::headers)
  message(FATAL_ERROR "未找到 Boost::headers：请先 include(Boost)")
endif()

if(NOT DEFINED CBOARD_BOOST_VERSION)
  message(FATAL_ERROR "CBOARD_BOOST_VERSION 未定义：请先 include(Boost)")
endif()

set(Boost_VERSION "${CBOARD_BOOST_VERSION}")
string(REPLACE "." ";" _cboard_boost_parts "${CBOARD_BOOST_VERSION}")
list(GET _cboard_boost_parts 0 Boost_VERSION_MAJOR)
list(GET _cboard_boost_parts 1 Boost_VERSION_MINOR)
list(GET _cboard_boost_parts 2 Boost_VERSION_PATCH)
unset(_cboard_boost_parts)

# 头文件目录主要通过 Boost::headers 的接口依赖传播；这里再显式收集一次，
# 供 librime 的 include_directories(SYSTEM ${Boost_INCLUDE_DIRS}) 使用。
set(Boost_INCLUDE_DIRS "")
foreach(_cboard_boost_lib
        headers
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
  if(TARGET Boost::${_cboard_boost_lib})
    get_target_property(_cboard_boost_inc Boost::${_cboard_boost_lib}
                        INTERFACE_INCLUDE_DIRECTORIES)
    if(_cboard_boost_inc)
      list(APPEND Boost_INCLUDE_DIRS ${_cboard_boost_inc})
    endif()
  endif()
endforeach()
# librime 的插件对象库不链接任何 Boost 目标，只依赖目录级的 Boost_INCLUDE_DIRS，
# 因此这里补上全部模块化头目录（boost/config.hpp 等只存在于未被显式列出的库里）。
if(DEFINED CBOARD_BOOST_ROOT)
  file(GLOB _cboard_boost_all_inc
       "${CBOARD_BOOST_ROOT}/libs/*/include"
       "${CBOARD_BOOST_ROOT}/libs/numeric/*/include")
  list(APPEND Boost_INCLUDE_DIRS ${_cboard_boost_all_inc})
  unset(_cboard_boost_all_inc)
endif()

list(REMOVE_DUPLICATES Boost_INCLUDE_DIRS)
unset(_cboard_boost_inc)
unset(_cboard_boost_lib)

# librime 只依赖编译版的 Boost.Regex
set(Boost_LIBRARIES Boost::headers)
if(TARGET Boost::regex)
  list(APPEND Boost_LIBRARIES Boost::regex)
endif()

set(Boost_FOUND TRUE)
