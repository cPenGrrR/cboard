# SPDX-FileCopyrightText: 2015 - 2024 Rime community
# SPDX-FileCopyrightText: 2026 Cboard contributors
#
# SPDX-License-Identifier: GPL-3.0-or-later
#
# 改编自 Trime 的 jni/cmake/Rime.cmake（GPL-3.0-or-later），修改点：只保留 librime-lua 插件；
# 插件链接改为按宿主系统选择符号链接、目录联接或复制；补充关闭外部插件与测试的选项。

# librime 只会把 plugins/ 下的子目录当作插件，因此把第三方插件链接进来。
# 未开启开发者模式的 Windows 无法建符号链接，改用目录联接（junction），再退回复制。
function(cboard_link_directory src dst)
  if(EXISTS "${dst}")
    return()
  endif()
  if(CMAKE_HOST_WIN32)
    execute_process(
      COMMAND cmd /c mklink /J "${dst}" "${src}"
      OUTPUT_QUIET
      ERROR_QUIET
      RESULT_VARIABLE _cboard_link_rc)
    if(NOT _cboard_link_rc EQUAL 0)
      message(STATUS "目录联接创建失败，改为复制：${dst}")
      file(COPY "${src}/" DESTINATION "${dst}")
    endif()
  else()
    file(CREATE_LINK "${src}" "${dst}" SYMBOLIC)
  endif()
endfunction()

set(CBOARD_RIME_PLUGINS librime-lua)
foreach(plugin IN LISTS CBOARD_RIME_PLUGINS)
  cboard_link_directory("${CBOARD_THIRD_PARTY}/${plugin}"
                        "${CBOARD_LIBRIME}/plugins/${plugin}")
endforeach()

# librime-lua 需要独立的 thirdparty 分支提供 Lua 源码
cboard_link_directory("${CBOARD_THIRD_PARTY}/lua"
                      "${CBOARD_LIBRIME}/plugins/librime-lua/thirdparty")

set(BUILD_STATIC ON CACHE BOOL "" FORCE)
set(BUILD_TEST OFF CACHE BOOL "" FORCE)
set(BUILD_MERGED_PLUGINS ON CACHE BOOL "" FORCE)
set(ENABLE_LOGGING ON CACHE BOOL "" FORCE)
set(ENABLE_EXTERNAL_PLUGINS OFF CACHE BOOL "" FORCE)

# librime 1.19.0 自带 include/X11/keysym.h，但它的 find_path 看不到自身目录
set(X11Keysym "${CBOARD_LIBRIME}/include")

add_subdirectory("${CBOARD_LIBRIME}" "${CMAKE_BINARY_DIR}/librime")

target_link_libraries(rime-static PRIVATE cboard-reproducible-build)
target_link_libraries(rime-lua-objs PRIVATE cboard-reproducible-build Boost::headers)
