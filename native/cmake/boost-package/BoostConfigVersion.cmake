# SPDX-FileCopyrightText: 2026 Cboard contributors
#
# SPDX-License-Identifier: GPL-3.0-or-later

if(NOT DEFINED CBOARD_BOOST_VERSION)
  message(FATAL_ERROR "CBOARD_BOOST_VERSION 未定义：请先 include(Boost)")
endif()

set(PACKAGE_VERSION "${CBOARD_BOOST_VERSION}")
set(PACKAGE_VERSION_COMPATIBLE TRUE)
set(PACKAGE_VERSION_EXACT FALSE)
