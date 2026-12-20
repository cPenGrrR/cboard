# 第三方组件声明

> 状态：M1 原生构建已打通。核对日期 2026-12-20。
> 本项目自身以 GPL-3.0-or-later 发布（见根目录 `LICENSE`）；下表只列第三方组件。
> 本文件不构成法律意见。

## 随包分发

| 组件 | 固定版本 | 用途 | 许可 | 核对状态 |
| --- | --- | --- | --- | --- |
| rime-ice（方案、词库、Lua 脚本、OpenCC 配置） | 提交 `a324536f15d62f0f46315c4ee93f58d01d294342`（2026-12-14） | 输入方案与词库 | GPL-3.0 | 已核对：上游仓库 LICENSE 与 GitHub API 许可字段一致 |
| librime | tag `1.19.0`（提交 `49c36d6d1b637962900ac0be4e9fc78b5c09ef33`） | 输入引擎 | BSD-3-Clause | 已核对（2026-12-20）：该 tag 的 `LICENSE` 是三条款 BSD（Copyright (c) 2014, RIME Developers），全文没有 GPL 条款 |
| librime-lua | 提交 `e4f42df4b6fe12c448926cf6d0a46fe594d92d9f`（2026-12-14） | rime-ice 扩展功能必需 | BSD-3-Clause | 已核对（2026-12-20）：该提交的 `LICENSE` 是三条款 BSD（Copyright (c) 2021, librime-lua Developers） |
| Lua 运行时 | thirdparty 分支提交 `9e5bb71db1544913f8005dadc3df8439c00d08b7`，实际使用其中的 `lua5.4`（Lua 5.4.9） | librime-lua 的运行时 | MIT | 已核对（2026-12-20）：`lua5.4/lua.h` 文件末尾是 MIT 许可全文；librime-lua 的 CMake 默认取 `thirdparty/lua5.4` |
| Boost | 1.92.0（`boost-1.92.0-cmake.tar.xz`，SHA256 `9bed76128d4e46755dbe818487788c6fceb6f72b378f4daa49b7e1e600d9088d`） | librime 头文件与编译版 Boost.Regex | BSL-1.0 | 已核对（2026-12-20）：包内 `LICENSE_1_0.txt` 是 Boost Software License 1.0 全文 |
| LevelDB | 提交 `bb74ef739973a70ca9f0d90788a1da89b788c0ad`（1.23 之后 93 次提交） | 用户词库存储 | BSD-3-Clause | 已核对（2026-12-20）：`deps/leveldb/LICENSE` 为三条款 BSD（The LevelDB Authors） |
| marisa-trie | 提交 `3e87d53b78e15f2f43783d5e376561a8c9722051`（`VERSION` 为 0.3.1） | 词典索引 | BSD-2-Clause 或 LGPL-2.1-or-later | 已核对（2026-12-20）：`COPYING.md` 为双许可，本项目按 BSD-2-Clause 使用 |
| OpenCC | tag `ver.1.4.2`（提交 `025f371dc76b598d77384fbdab90c937471844d8`） | 繁简转换 | Apache-2.0 | 已核对（2026-12-20）：`deps/opencc/LICENSE` 为 Apache-2.0 全文 |
| yaml-cpp | 提交 `56e3bb550c91fd7005566f19c079cb7a503223cf`（0.9.0） | 配置解析 | MIT | 已核对（2026-12-20）：`deps/yaml-cpp/LICENSE` 为 MIT（Copyright (c) 2008-2015 Jesse Beder） |
| darts-clone | 0.32h（OpenCC 自带 `deps/darts-clone-0.32h`；librime 另带 `include/darts.h`） | 词典索引 | BSD-2-Clause | 已核对（2026-12-20）：`librime/include/COPYING.darts-clone` 为两条款 BSD（Copyright (c) 2008-2013, Susumu Yata） |

除 Boost 外，各组件都由 `third_party/librime` 及其子模块固定到提交，许可全文随源码树保留在各自目录内。
Boost 不入库：原生构建配置阶段按固定 URL 下载到 `native/.cache/` 并校验 SHA256，发行时按 BSL-1.0 随附声明。

## 构建期参考或复用（不随包分发）

| 组件 | 用途 | 许可 | 核对状态 |
| --- | --- | --- | --- |
| Trime（同文输入法） | `native/cmake/Boost.cmake`、`native/cmake/Rime.cmake` 改编自其 `app/src/main/jni/cmake/` 下的同名脚本；JNI 桥为本项目自写 | GPL-3.0-or-later | 已核对（2026-12-20）：`develop` 分支 `LICENSE` 为 GPLv3 全文。两处改编文件保留其版权声明并标注了修改 |

## 不随包分发

| 组件 | 说明 |
| --- | --- |
| librime-octagram | 语法模型插件（GPL-3.0），首版不启用 |
| rime-ice 的 6 套双拼方案 | 首版不做双拼 |
| snappy | LevelDB 未启用压缩，构建时未引入 |
| spdlog / glog | librime 使用自带日志门面（`ENABLE_LOGGING`），未引入 |
| googletest | librime 的 `BUILD_TEST=OFF`，不参与构建 |

## 对上游文件的修改

- `native/jni/rime_jni.cc` 为 `rime::Code::kIndexCodeMaxLength` 补了类外定义：librime 1.19.0 只有类内初始化，`-O0`（Debug）下 `std::min` 按引用取用会 odr-use，链接缺符号。升级 librime 后若上游补了定义，需要删掉这一段。
- `native/cmake/Dependencies.cmake` 不使用 OpenCC 自带的 CMakeLists，改为按其源文件清单自建静态库：其顶层 `data/` 需要宿主 Python，其 `src/tools` 会产生宿主命令行工具，而 AGP 会构建代码模型里的全部目标。
- 插件接入：`third_party/librime/plugins/librime-lua` 及其 `thirdparty` 由构建脚本创建（符号链接、目录联接或复制），属于构建产物，子模块以 `ignore = untracked` 忽略。
