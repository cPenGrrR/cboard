# 第三方组件声明

> 状态：M0。核对日期 2026-12-20。「核对状态」为「待核对」的条目，要等 M1 固定版本后再打开上游 LICENSE 全文确认。
> 本项目自身以 GPL-3.0-or-later 发布（见根目录 `LICENSE`）；下表只列第三方组件。
> 本文件不构成法律意见。

## 随包分发

| 组件 | 固定版本 | 用途 | 许可 | 核对状态 |
| --- | --- | --- | --- | --- |
| rime-ice（方案、词库、Lua 脚本、OpenCC 配置） | 提交 `a324536f15d62f0f46315c4ee93f58d01d294342`（2026-12-14） | 输入方案与词库 | GPL-3.0 | 已核对：上游仓库 LICENSE 与 GitHub API 许可字段一致 |
| librime | tag `1.19.0`（提交 `49c36d6d1b637962900ac0be4e9fc78b5c09ef33`） | 输入引擎 | BSD-3-Clause | 已核对（2026-12-20）：该 tag 的 `LICENSE` 是三条款 BSD（Copyright (c) 2014, RIME Developers），全文没有 GPL 条款；发行版打包元数据记为 GPL-3.0 的说法在这个版本上不成立 |
| librime-lua | 提交 `e4f42df4b6fe12c448926cf6d0a46fe594d92d9f`（2026-12-14） | rime-ice 扩展功能必需 | BSD-3-Clause | 已核对（2026-12-20）：该提交的 `LICENSE` 是三条款 BSD（Copyright (c) 2021, librime-lua Developers） |
| Lua 运行时 | thirdparty 分支提交 `9e5bb71db1544913f8005dadc3df8439c00d08b7`（2026-09-05） | librime-lua 的运行时 | MIT | 已核对（2026-12-20）：`lua5.4/lua.h` 是 Lua 5.4.9（Copyright (C) 1994-2026 Lua.org, PUC-Rio），文件末尾是 MIT 许可全文；该提交同时带 `lua5.3`、`lua5.5`，最终用哪一版在 M1 定 |
| Boost | 待固定 | 头文件 | BSL-1.0 | 待核对 |
| LevelDB | 待固定 | 用户词库存储 | BSD-3-Clause | 待核对 |
| marisa-trie | 待固定 | 词典索引 | BSD-2-Clause 或 LGPL-2.1 | 待核对 |
| OpenCC | 待固定 | 繁简转换 | Apache-2.0 | 待核对 |
| yaml-cpp | 待固定 | 配置解析 | MIT | 待核对 |
| snappy | 待固定 | LevelDB 压缩 | BSD-3-Clause | 待核对 |
| darts-clone | 待固定 | 词典索引 | BSD-2-Clause | 待核对 |
| spdlog 或 glog | 待固定 | 日志 | BSD-3-Clause | 待核对 |

## 构建期参考或复用（不随包分发）

| 组件 | 用途 | 许可 | 核对状态 |
| --- | --- | --- | --- |
| Trime（同文输入法） | 参考或复用其 CMake 组织与 JNI 桥 | GPL-3.0-or-later | 已核对（2026-12-20）：`develop` 分支的 `LICENSE` 是 GPLv3 全文，是否 or-later 以其源码头为准。本项目当前没有复用其代码；M1 若复用，需保留版权声明并标注修改 |

## 不随包分发

| 组件 | 说明 |
| --- | --- |
| librime-octagram | 语法模型插件（GPL-3.0），首版不启用 |
| rime-ice 的 6 套双拼方案 | 首版不做双拼 |

## 对上游文件的修改

M1 起记录：被剔除、裁剪或改造的上游文件及其原因。
