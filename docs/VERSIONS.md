# 第三方版本固定

> 引擎与方案查询日期：2026-12-19。工具链与平台基线核对日期：2026-12-20（本机实测与官方文档）。
> 平台基线：minSdk 33（Android 13）、compileSdk 37、targetSdk 37（Android 17）。
> 工具链入口：Android CLI。SDK 组件一律用 `android sdk install` 安装，不再依赖 cmdline-tools 与 sdkmanager。

## 引擎与方案

| 组件 | 固定版本 | 来源 |
| --- | --- | --- |
| librime | tag `1.19.0`（当前最新发布） | https://github.com/rime/librime/releases/tag/1.19.0 |
| librime-lua | master 提交 `e4f42df4b6fe12c448926cf6d0a46fe594d92d9f` | https://github.com/hchunhui/librime-lua |
| librime-lua 依赖（thirdparty 分支） | 提交 `9e5bb71db1544913f8005dadc3df8439c00d08b7` | https://github.com/hchunhui/librime-lua/tree/thirdparty |
| rime-ice | 提交 `a324536f15d62f0f46315c4ee93f58d01d294342`（2026-12-14） | https://github.com/iDvel/rime-ice |

librime-lua 没有发布版本，只能固定提交。

## Android 工具链

| 组件 | 版本 | 状态 |
| --- | --- | --- |
| Android CLI | 1.1.17205650（winget `Google.AndroidCLI`） | 已装，且是 winget 上的最新版；`android info` 报告 SDK 为 `C:\Users\Lin\AppData\Local\Android\Sdk` |
| Android Studio | 2026.2.3.7（winget） | 已装，且是最新版；当前没有运行中的实例 |
| Android Gradle Plugin | 9.6.0（稳定版最新，支持到 API 37） | 待建工程时实测 |
| Gradle | 9.9.3（AGP 9.6 的最低与默认版本） | 可在 JVM 17–27 上运行，Java 25 自 Gradle 9.1 起支持 |
| Kotlin Gradle plugin | 2.5.0（AGP 9.6 默认；最低 2.2.10） | 配合 AGP 内置 Kotlin；Compose 编译器插件版本需与 Kotlin 一致 |
| Compose BOM | 2026.12.00（Compose 1.13.1） | 官方 BOM 页面的当前版本 |
| Compose Material 3 | 1.5.0（随 BOM） | M3 Expressive 的组件、配色、形状、动效已稳定；Material 2 已停止维护 |
| CMake（系统） | 4.5.2（winget `Kitware.CMake`） | 已装，`C:\Program Files\CMake\bin`，已入机器 PATH |
| CMake（SDK） | `cmake/4.1.2` | 已装并验证：`cmake --version` 为 4.1.2，随包 ninja 1.12.1。SDK 仓库最新为 4.4.5 |
| NDK | `ndk/30.0.16248370` | 已装并验证：`source.properties` 为 30.0.16248370（r30），clang 21.0.0；与 Trime 固定版本一致。AGP 9.6 的默认 NDK 是 28.2.13676358 |
| Build-Tools | `build-tools/37.0.0` | 已装并验证：aapt2 2.20-15087165；`apksigner` 需要 `JAVA_HOME`（尚未设置）；本机另有 36.0.0 |
| Android SDK Platform | `platforms/android-37.2`（主用）、`platforms/android-37.0` | 两者均已装并验证：`android.jar` 分别约 44 MB 与 43 MB；37.2 的 `package.xml` 里 `api-level` 为 `37.2`、`extension-level` 为 24。38.0 仍在 beta |
| 系统镜像 | `system-images/android-37.0/google_apis_playstore/x86_64` | 已修复并验证：版本 8.0.0，`system.img` 约 2.7 GB。`android emulator create` 默认另外下载了 `system-images/android-36/google_apis_playstore/x86_64` |
| platform-tools | 37.0.3 | 已装；`adb` 可用但未入 PATH |
| Emulator | 37.3.10 | 已装；`android emulator list` 可正常执行（当前无 AVD） |
| Sources | `sources/android-37.0` 2.0.0 | 已装；仓库另有 37.1、37.2 |
| cmdline-tools | `cmdline-tools/latest` 24.0.0 | 不再需要；如需要仍可用 `android sdk install` 安装 |
| JDK | Android Studio 自带 JBR（OpenJDK 25.0.4.1） | 版本已实测；未入 PATH，需设 `JAVA_HOME`。AGP 9.6 要求 JDK 17 以上，Gradle 9.9 支持 JVM 25 |

2026-12-20 复核：新开终端已能直接调用 `android`（1.1.17205650）与 `cmake`（4.5.2）。`java`、`javac`、`adb`、`ninja`、`gradle`、`sdkmanager` 仍不在 PATH；`adb` 位于 SDK 的 `platform-tools` 下（37.0.3）。

环境变量 `ANDROID_HOME`、`ANDROID_SDK_ROOT`、`JAVA_HOME` 均未设置。CLI 自己能定位 SDK；Gradle 侧需要 `local.properties` 的 `sdk.dir` 或环境变量，JDK 需要 `JAVA_HOME`。也可用 `%USERPROFILE%\.androidrc` 固定 `--sdk`。

SDK 仓库里的平台包名带小版本号（`android-37.0`、`37.1`、`37.2`，另有 `38.0-beta`），不是整数名。

## 平台基线

| 项 | 值 | 依据 |
| --- | --- | --- |
| minSdk | 33（Android 13） | 用户决定 |
| compileSdk | 37 | AGP 9.6 支持的最高 API 级别 |
| targetSdk | 37 | 用户决定；高于 Google Play 当前的目标 API 要求（API 36） |
| 界面技术栈 | Jetpack Compose + Material 3 Expressive，Material You 动态取色 | Compose Material 3 1.5.0；minSdk 33 下无需版本分支 |
| 直接启动 | 输入法服务 `android:directBootAware="true"` | 共享数据放设备加密存储，用户数据放凭据加密存储；API 24 起支持，minSdk 33 已满足 |

## Agent 工具与技能

| 项 | 内容 | 状态 |
| --- | --- | --- |
| 官方 agent 插件 | 只覆盖 Antigravity、Claude Code、Codex | MCode 不在其列，改用技能文件 |
| 已装技能（10 个） | `android-cli`、`android-jni-security`、`agp-9-upgrade`、`edge-to-edge`、`adaptive`、`testing-setup`、`android-profiler`、`anr-audit-and-fix`、`r8-analyzer`、`jetpack-compose-performance` | 位于 `D:\project\wIME\.minimax\skills\`，由 `android skills add --project` 安装 |
| 技能仓库 | https://github.com/android/skills | 共 46 个技能可用，遵循 agent skills 开放标准 |
| 许可 | 技能 front matter 写 `license: Complete terms in LICENSE.txt`，但安装包未附带 LICENSE 文件 | 技能不入库，`.gitignore` 忽略 `.minimax/` |
| MCP | Android CLI 官方不提供 MCP 服务端 | 第三方 ADB 类 MCP 服务端存在，未采用 |

## 待验证

1. librime 1.19.0 与上述 librime-lua 提交是否兼容。Trime 固定的是具体提交而非发布 tag，若构建失败，改用 Trime 的 librime 提交。
2. compileSdk 小版本写法已按官方文档确认：`compileSdk { version = release(37) { minorApiLevel = 2 } }`（文档示例为 36/1），建工程时实测。Compose 1.13 是否要求 compileSdk ≥ 37.1 仍只有第三方转述。
3. NDK 30.0.16248370（与 Trime 一致）与 AGP 9.6 默认 28.2.13676358 的取舍，能否直接复用 Trime 的 CMake 脚本与补丁。
4. Compose 编译器插件是否有与 Kotlin 2.5.0 匹配的版本；官方文档示例用的是 2.4.10。
5. `android build` 是否必须设置 `JAVA_HOME`，以及它能否自动找到 Android Studio 的 JBR。
6. 模拟器在 Windows 上已能启动（API 36 镜像，`sys.boot_completed=1`，`android layout` 正常），但 `android emulator start --headless` 10 分钟内未返回；修好的 37.0 镜像尚未实际启动（CLI 默认选了 36）。
7. Android 17 内存上限下的常驻内存（词库全量随包），以及是否需要映射加载。
8. Direct Boot 实测：解锁前键盘可用、候选正确、不写用户目录，解锁后用户词库生效；以及第三方输入法在锁屏上的实际行为。
