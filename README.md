# Cboard

Android 上的简体中文拼音输入法，全离线，基于 librime 引擎与雾凇拼音（rime-ice）方案。最低 Android 13（API 33），compileSdk/targetSdk 37。界面采用 Material 3 Expressive 与 Material You 动态取色，支持 Direct Boot（锁屏解锁前可用）。

## 当前状态

M0（环境与合规基线）已完成，M1（引擎打通与全量数据部署）进行中。工具链入口为 Android CLI（已装 1.1.17205650），本机已装 CMake 4.5.2；SDK 组件已装齐并验证（build-tools 37.0.0、NDK 30.0.16248370、SDK CMake 4.1.2、平台 37.0 与 37.2、系统镜像）。Gradle 工程骨架已建（包名 `com.cboard.ime`、应用名 Cboard），构建栈为 AGP 9.5.3、Gradle 9.9.3、Kotlin 2.5.0、Compose BOM 2026.12.00、build-tools 37.0.0；`.\gradlew :app:assembleDebug` 与单元测试已通过，GitHub Actions 运行 #1、#2、#4 已通过（#4 是首次含原生构建的运行）。第三方源码按 `third_party/versions.lock` 固定为子模块（librime、librime-lua、Lua 源码、rime-ice），许可已全部核对。原生构建已打通：`native/` 下的 CMake 脚本交叉编译出含 librime-lua 的 `arm64-v8a` `librime_jni.so`，并随 debug APK 打包。完整 JNI 会话接口已落地，仪器化测试在 x86_64 模拟器上跑通「后台部署 → 会话 → 送键 → 候选 → 上屏」。剩余：Kotlin 引擎适配层、rime-ice 全量数据部署、扩展功能探针。已确认的技术路线见 [项目计划](docs/PROJECT_PLAN.md)，固定的第三方版本见 [版本固定清单](docs/VERSIONS.md)。

## 目录

| 路径 | 内容 |
| --- | --- |
| `app/` | Android 应用：输入法服务、键盘界面、设置 |
| `native/` | JNI 桥与 CMake 构建脚本 |
| `third_party/` | 子模块：librime、librime-lua、Lua 源码、rime-ice；`versions.lock` 记录固定引用 |
| `data/` | rime-ice 方案与词库、预处理脚本、预编译产物 |
| `docs/` | 计划、架构决策、版本与第三方许可清单 |

克隆请用 `git clone --recurse-submodules`，或克隆后执行 `git submodule update --init --recursive`。

## 许可

本项目以 GNU General Public License v3.0 或更高版本（GPL-3.0-or-later）发布，见 [LICENSE](LICENSE)；源文件头带 SPDX 标识。随包分发的第三方组件各自保留其许可，详见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。

版权人署名暂用 `Cboard contributors`（2026 起），确定具体署名后替换源码头与本文件。
