# SPDX-FileCopyrightText: 2026 Cboard contributors
#
# SPDX-License-Identifier: GPL-3.0-or-later
#
# 就地构建 librime 的第三方依赖，并预置 librime 内部 Find 模块所需的变量。
# CMake 的 find_library()/find_path() 不会解析已存在的目标，但变量已赋值时会直接短路，
# 因此这里先建好导入目标，再把 *_INCLUDE_PATH / *_LIBRARY 交给 librime。

set(CBOARD_DEPS "${CBOARD_LIBRIME}/deps")

# ---------------------------------------------------------------- yaml-cpp
set(YAML_CPP_BUILD_CONTRIB OFF CACHE BOOL "" FORCE)
set(YAML_CPP_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(YAML_CPP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(YAML_CPP_INSTALL OFF CACHE BOOL "" FORCE)
set(YAML_CPP_FORMAT_SOURCE OFF CACHE BOOL "" FORCE)
set(YAML_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
add_subdirectory("${CBOARD_DEPS}/yaml-cpp" "${CMAKE_BINARY_DIR}/deps/yaml-cpp")

# ------------------------------------------------------------------ leveldb
set(LEVELDB_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(LEVELDB_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
set(LEVELDB_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory("${CBOARD_DEPS}/leveldb" "${CMAKE_BINARY_DIR}/deps/leveldb")

# -------------------------------------------------------------- marisa-trie
set(ENABLE_TOOLS OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
add_subdirectory("${CBOARD_DEPS}/marisa-trie"
                 "${CMAKE_BINARY_DIR}/deps/marisa-trie")

# ------------------------------------------------------------------- opencc
# 不使用 opencc 自带的 CMakeLists：
#   - 其顶层 add_subdirectory(data) 需要宿主 Python；
#   - 其 src 末尾 add_subdirectory(tools) 会产生宿主命令行工具，
#     而 AGP 会构建代码模型里的全部目标，EXCLUDE_FROM_ALL 挡不住。
# 这里按 opencc 的源文件清单直接建静态库。
set(CBOARD_OPENCC "${CBOARD_DEPS}/opencc")
set(CBOARD_OPENCC_SRC "${CBOARD_OPENCC}/src")
set(CBOARD_OPENCC_BIN "${CMAKE_BINARY_DIR}/deps/opencc")

# opencc 的公开头文件是 src/*.hpp 与 src/opencc.h，而 librime 按 <opencc/xxx.hpp>
# 包含，需要一层目录封装。
set(CBOARD_OPENCC_INCLUDE "${CMAKE_BINARY_DIR}/opencc-include")
file(
  GLOB _cboard_opencc_headers CONFIGURE_DEPENDS
  "${CBOARD_OPENCC_SRC}/*.h"
  "${CBOARD_OPENCC_SRC}/*.hpp")
file(COPY ${_cboard_opencc_headers} DESTINATION
     "${CBOARD_OPENCC_INCLUDE}/opencc")
unset(_cboard_opencc_headers)

set(CBOARD_OPENCC_SOURCES
    Config.cpp
    Conversion.cpp
    ConversionAmbiguities.cpp
    ConversionCandidates.cpp
    ConversionChain.cpp
    Converter.cpp
    Dict.cpp
    DictConverter.cpp
    DictEntry.cpp
    DictGroup.cpp
    Lexicon.cpp
    MarisaDict.cpp
    MaxMatchSegmentation.cpp
    PhraseExtract.cpp
    PipelineConverter.cpp
    PluginSegmentation.cpp
    PrefixMatch.cpp
    SingleStageConverter.cpp
    ResourceProvider.cpp
    SerializableDict.cpp
    SerializedValues.cpp
    SimpleConverter.cpp
    Segmentation.cpp
    TextDict.cpp
    UTF8StringSlice.cpp
    UTF8Util.cpp
    BinaryDict.cpp
    DartsDict.cpp)

set(_cboard_opencc_sources "")
foreach(_cboard_opencc_file IN LISTS CBOARD_OPENCC_SOURCES)
  list(APPEND _cboard_opencc_sources
       "${CBOARD_OPENCC_SRC}/${_cboard_opencc_file}")
endforeach()

add_library(libopencc STATIC ${_cboard_opencc_sources})
unset(_cboard_opencc_sources)
unset(_cboard_opencc_file)

include(GenerateExportHeader)
generate_export_header(
  libopencc
  BASE_NAME OPENCC
  EXPORT_MACRO_NAME OPENCC_EXPORT
  EXPORT_FILE_NAME Opencc_Export.h
  STATIC_DEFINE Opencc_BUILT_AS_STATIC)

target_include_directories(
  libopencc
  PUBLIC "${CBOARD_OPENCC_SRC}" "${CBOARD_OPENCC_BIN}"
         "${CBOARD_OPENCC_INCLUDE}"
  PRIVATE "${CBOARD_OPENCC}/deps/rapidjson-1.1.0"
          "${CBOARD_OPENCC}/deps/rapidjson-1.1.0/include"
          "${CBOARD_OPENCC}/deps/darts-clone-0.32h/include")

# 复用上面的 marisa 目标，避免 opencc 自带的 marisa-0.3.1 重复构建
target_link_libraries(libopencc PUBLIC marisa)

target_compile_definitions(
  libopencc
  PUBLIC Opencc_BUILT_AS_STATIC
  PRIVATE "OPENCC_VERSION=\"1.4.2\""
          "OPENCC_SEGMENTATION_PLUGIN_DIR=\"\"")

set_target_properties(libopencc PROPERTIES POSITION_INDEPENDENT_CODE ON)

# --------------------------------------------------- 预置 librime 的查找结果
function(cboard_provide_dependency name include_dir lib_target)
  if(NOT TARGET ${name}::${name})
    add_library(${name}::${name} INTERFACE IMPORTED)
    target_link_libraries(${name}::${name} INTERFACE ${lib_target})
    target_include_directories(${name}::${name} INTERFACE ${include_dir})
  endif()
  set(${name}_INCLUDE_PATH "${include_dir}" PARENT_SCOPE)
  set(${name}_LIBRARY ${name}::${name} PARENT_SCOPE)
endfunction()

cboard_provide_dependency(YamlCpp "${CBOARD_DEPS}/yaml-cpp/include" yaml-cpp)
set(YamlCpp_NEW_API "${CBOARD_DEPS}/yaml-cpp/include")
cboard_provide_dependency(LevelDb "${CBOARD_DEPS}/leveldb/include" leveldb)
cboard_provide_dependency(Marisa "${CBOARD_DEPS}/marisa-trie/include" marisa)
cboard_provide_dependency(Opencc "${CBOARD_OPENCC_INCLUDE}" libopencc)
