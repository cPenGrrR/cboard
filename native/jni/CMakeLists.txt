# SPDX-FileCopyrightText: 2026 Cboard contributors
#
# SPDX-License-Identifier: GPL-3.0-or-later

add_library(rime_jni SHARED rime_jni.cc)

target_link_libraries(rime_jni PRIVATE rime-static cboard-reproducible-build)

target_include_directories(
  rime_jni PRIVATE "${CMAKE_BINARY_DIR}/librime/src" "${CBOARD_LIBRIME}/src"
  "${X11Keysym}")

# 可复现构建：不要在产物里留下构建机相关的 build-id
target_link_options(rime_jni PRIVATE "LINKER:--build-id=none")
