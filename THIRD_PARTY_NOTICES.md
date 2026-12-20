# 第三方组件声明

> 状态：M0 骨架。「核对状态」为「待核对」的条目，需在固定版本后打开上游仓库的 LICENSE 全文逐项确认。
> 本文件不构成法律意见。

## 随包分发

| 组件 | 用途 | 许可 | 核对状态 |
| --- | --- | --- | --- |
| rime-ice（方案、词库、Lua 脚本、OpenCC 配置） | 输入方案与词库 | GPL-3.0 | 已核对：上游仓库 LICENSE 与 GitHub API 许可字段一致 |
| librime | 输入引擎 | BSD-3-Clause | 待核对：上游标注 BSD-3-Clause，部分发行版打包元数据记为 GPL-3.0，需按固定版本核对 |
| librime-lua 与 Lua 运行时 | rime-ice 扩展功能必需 | BSD-3-Clause / MIT | 待核对：许可信息取自 Debian 版权记录 |
| Boost | 头文件 | BSL-1.0 | 待核对 |
| LevelDB | 用户词库存储 | BSD-3-Clause | 待核对 |
| marisa-trie | 词典索引 | BSD-2-Clause 或 LGPL-2.1 | 待核对 |
| OpenCC | 繁简转换 | Apache-2.0 | 待核对 |
| yaml-cpp | 配置解析 | MIT | 待核对 |
| snappy | LevelDB 压缩 | BSD-3-Clause | 待核对 |
| darts-clone | 词典索引 | BSD-2-Clause | 待核对 |
| spdlog 或 glog | 日志 | BSD-3-Clause | 待核对 |

## 构建期参考或复用（不随包分发）

| 组件 | 用途 | 许可 | 核对状态 |
| --- | --- | --- | --- |
| Trime（同文输入法） | 参考或复用其 CMake 组织与 JNI 桥 | GPL-3.0-or-later | 待核对：若实际复用其代码，需保留版权声明并标注修改 |

## 不随包分发

| 组件 | 说明 |
| --- | --- |
| librime-octagram | 语法模型插件（GPL-3.0），首版不启用 |
| rime-ice 的 6 套双拼方案 | 首版不做双拼 |

## 对上游文件的修改

M1 起记录：被剔除、裁剪或改造的上游文件及其原因。
