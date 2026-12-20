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

四个引用已于 2026-12-20 通过 GitHub API 核对存在，并写入 `third_party/versions.lock`（librime 记 tag `1.19.0` 及其指向的提交 `49c36d6d1b637962900ac0be4e9fc78b5c09ef33`）。librime-lua 固定提交是 2026-12-14 的合并提交（Lua 5.5 的 GC 步长修复），thirdparty 分支固定提交同时带 Lua 5.3 / 5.4 / 5.5 三份源码（提交信息为 `lua5.4.9`），最终用哪一版在 M1 定。

## Android 工具链

| 组件 | 版本 | 状态 |
| --- | --- | --- |
| Android CLI | 1.1.17205650（winget `Google.AndroidCLI`） | 已装，且是 winget 上的最新版；`android info` 报告 SDK 为 `C:\Users\Lin\AppData\Local\Android\Sdk` |
| Android Studio | 2026.2.3.7（winget） | 已装，且是最新版；当前没有运行中的实例 |
| Android Gradle Plugin | 9.5.3（当前稳定版最新） | 已实测：首次构建通过。9.6.0 尚未发布稳定版（仓库最新为 9.6.0-rc01）；AGP 9.5 支持的最高 API 级别为 37，最低 Gradle 9.6.0，默认 NDK 28.2.13676358 |
| Gradle | 9.9.3（wrapper 固定，带 SHA-256） | 已实测：wrapper 下载并构建成功。AGP 9.5 的最低与默认 Gradle 为 9.6.0；9.9.3 可在 JVM 17–27 上运行 |
| Kotlin Gradle plugin | 2.5.0 | 已实测：Maven Central 有 2.5.0 稳定版，Compose 编译器插件 `org.jetbrains.kotlin.plugin.compose` 同步为 2.5.0，编译通过 |
| Compose BOM | 2026.12.00（Compose 1.13.1） | 已实测：解析出的 `androidx.compose.material3:material3-android` 为 1.5.0 |
| Compose Material 3 | 1.5.0（随 BOM） | 已实测：`MaterialExpressiveTheme(colorScheme, motionScheme, shapes, typography, content)` 与 `MotionScheme.expressive()` 均存在，`ExperimentalMaterial3ExpressiveApi` 仍需 opt-in；Material 2 已停止维护 |
| CMake（系统） | 4.5.2（winget `Kitware.CMake`） | 已装，`C:\Program Files\CMake\bin`，已入机器 PATH |
| CMake（SDK） | `cmake/4.1.2` | 已装并验证：`cmake --version` 为 4.1.2，随包 ninja 1.12.1。SDK 仓库最新为 4.4.5 |
| NDK | `ndk/30.0.16248370` | 已装并验证：`source.properties` 为 30.0.16248370（r30），clang 21.0.0；与 Trime 固定版本一致。AGP 9.5 的默认 NDK 是 28.2.13676358 |
| Build-Tools | `build-tools/37.0.0` | 已装并验证：aapt2 2.20-15087165；`apksigner` 在设置 `JAVA_HOME` 后可用（0.9）；本机另有 36.0.0 |
| Android SDK Platform | `platforms/android-37.2`（主用）、`platforms/android-37.0` | 两者均已装并验证：`android.jar` 分别约 44 MB 与 43 MB；37.2 的 `package.xml` 里 `api-level` 为 `37.2`、`extension-level` 为 24。38.0 仍在 beta |
| 系统镜像 | `system-images/android-37.0/google_apis_playstore/x86_64` | 已修复并验证：版本 8.0.0，`system.img` 约 2.7 GB。`android emulator create` 默认另外下载了 `system-images/android-36/google_apis_playstore/x86_64` |
| platform-tools | 37.0.3 | 已装；`adb` 已加入用户 PATH |
| Emulator | 37.3.10 | 已装；`android emulator list` 可正常执行（当前无 AVD） |
| Sources | `sources/android-37.0` 2.0.0 | 已装；仓库另有 37.1、37.2 |
| cmdline-tools | `cmdline-tools/latest` 24.0.0 | 不再需要；如需要仍可用 `android sdk install` 安装 |
| JDK | Android Studio 自带 JBR（OpenJDK 25.0.4.1） | 用户级 `JAVA_HOME` 已指向它；`java` 本身仍不在 PATH。AGP 9.5 要求 JDK 17 以上，Gradle 9.9.3 支持 JVM 25 |

2026-12-20 复核：新开终端已能直接调用 `android`（1.1.17205650）与 `cmake`（4.5.2）。`java`、`javac`、`ninja`、`gradle`、`sdkmanager` 仍不在 PATH；`adb` 已随 `platform-tools`（37.0.3）加入用户 PATH。

环境变量：`JAVA_HOME` 已在用户级设为 `C:\Program Files\Android\Android Studio\jbr`，`platform-tools` 已追加到用户 PATH；`ANDROID_HOME`、`ANDROID_SDK_ROOT` 仍未设置。已运行的进程不继承新设的用户级变量，构建前要新开终端或在命令里显式设置。CLI 自己能定位 SDK；Gradle 侧用 `local.properties` 的 `sdk.dir`，JDK 用 `JAVA_HOME`。也可用 `%USERPROFILE%\.androidrc` 固定 `--sdk`。

SDK 仓库里的平台包名带小版本号（`android-37.0`、`37.1`、`37.2`，另有 `38.0-beta`），不是整数名。

## 平台基线

| 项 | 值 | 依据 |
| --- | --- | --- |
| minSdk | 33（Android 13） | 用户决定 |
| compileSdk | 37（平台包 `platforms/android-37.2`） | AGP 9.5 支持的最高 API 级别为 37；小版本写法 `compileSdk { version = release(37) { minorApiLevel = 2 } }` 已实测，APK 报告 `compileSdkVersion 37` |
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

## 构建验证（2026-12-20）

| 项 | 结果 |
| --- | --- |
| 构建命令 | `android build 'D:\project\wIME\app?assembleDebug'`，等价于 `.\gradlew :app:assembleDebug`；两者都要 `JAVA_HOME` 指向 JBR 25.0.4.1 |
| 结果 | BUILD SUCCESSFUL；`:app:testDebugUnitTest` 通过 |
| GitHub Actions | 首次运行 `build` #1（Linux runner，2026-12-20）通过，2 分 37 秒 |
| APK | `app/build/outputs/apk/debug/app-debug.apk` |
| aapt2 badging | `package com.cboard.ime`、`versionCode 1`、`minSdkVersion 33`、`targetSdkVersion 37`、`compileSdkVersion 37`、`platformBuildVersionName 17`、`application-label Cboard` |
| 权限 | 只有 androidx 自动注入的 `com.cboard.ime.DYNAMIC_RECEIVER_NOT_EXPORTED_PERMISSION`（非运行时权限），无其他权限 |
| Kotlin 目标字节码 | `jvmTarget 17`，不声明 toolchain（避免 foojay 下载 JDK 17） |
| 主题 | `MaterialExpressiveTheme` + `MotionScheme.expressive()`，默认开启动态取色 |

## 待验证

1. librime 1.19.0 与上述 librime-lua 提交是否兼容。Trime 固定的是具体提交而非发布 tag，若构建失败，改用 Trime 的 librime 提交。许可已核对：两者均为 BSD-3-Clause，Lua 运行时为 MIT；兼容性仍待 M1 构建验证。
2. compileSdk 小版本写法已实测通过：`compileSdk { version = release(37) { minorApiLevel = 2 } }`，APK 报告 `compileSdkVersion 37`；Compose 1.13 未对 37.2 提出限制（「要求 ≥ 37.1」一说未触发）。
3. NDK 30.0.16248370（与 Trime 一致）与 AGP 9.5 默认 28.2.13676358 的取舍，能否直接复用 Trime 的 CMake 脚本与补丁。
4. Compose 编译器插件 2.5.0 已确认存在并编译通过（官方文档示例仍写 2.4.10）。
5. `android build` 已跑通：引用写成 `<模块目录绝对路径>?<任务名>`，即 `android build 'D:\project\wIME\app?assembleDebug'`；path 必须是文件系统路径，传 Gradle 工程路径 `:app` 会报 `Illegal char <:> at index 0`。用 `-- :app:assembleDebug` 传构建参数时，CLI 会先建成 `:app:assembleDebug`，再对根工程追加 `:assembleDebug` 而失败，且进程不退出。CLI 不会自动找 JDK，命令里要显式设置 `JAVA_HOME`。
6. 模拟器在 Windows 上已能启动（API 36 镜像，`sys.boot_completed=1`，`android layout` 正常），但 `android emulator start --headless` 10 分钟内未返回；修好的 37.0 镜像尚未实际启动（CLI 默认选了 36）。
7. Android 17 内存上限下的常驻内存（词库全量随包），以及是否需要映射加载。
8. Direct Boot 实测：解锁前键盘可用、候选正确、不写用户目录，解锁后用户词库生效；以及第三方输入法在锁屏上的实际行为。
9. 骨架里的模板文件仍带 AOSP 的 Apache-2.0 版权头（`Theme.kt` 已换成中性说明），本项目授权口径确认后统一替换。
