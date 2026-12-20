# Cboard 项目计划

> 版本：v6.8（2026-12-20）
> 状态：范围与路线已确认，M0 已完成，M1 进行中（原生构建已在本机与 CI 打通并随 APK 打包；完整 JNI 会话接口已在模拟器上实跑通过；Kotlin 引擎适配层与全量数据部署待做）。工具链入口为 Android CLI；平台基线 minSdk 33、compileSdk/targetSdk 37；设计语言为 Material 3 Expressive；支持 Direct Boot。
> 依据：工作目录为空（非 Git 仓库），本计划从零搭建。
> 变更：v6 并入 Direct Boot 双存储方案与 Material 3 Expressive 设计语言；v6.1 记录 SDK 组件装齐与验证结果；v6.2 记录工程骨架与首次构建结果；v6.3 记录授权口径、版本锁文件与许可核对结果；v6.4 记录项目改名为 Cboard；v6.5 记录包名改为 `com.cboard.ime`；v6.6 记录仓库公开上线、CI 首次实跑通过与第三方子模块落地；v6.7 记录原生构建接入 CI 并实跑通过；v6.8 记录 JNI 会话接口落地与设备实跑结果，见文末变更记录。

## 1. 目标与范围

做一个 Android 上的简体中文拼音输入法，全离线，首版可安装、可日常使用。

**已确认的范围**

| 维度 | 决定 |
| --- | --- |
| 输入方案 | 仅拼音，26 键全键盘 + 九宫格（T9） |
| 引擎 | 集成 librime，通过 JNI/C++ 调用 |
| 方案与词库 | 雾凇拼音 rime-ice（GPL-3.0），整体按 GPL-3.0 分发 |
| 词库范围 | base + ext + tencent + 英文，全量随包 |
| 扩展功能 | rime-ice 自带扩展全部保留：日期/农历、计算器、Emoji、拆字反查、辅码检字、模糊音、符号转写等 |
| 用户数据 | 用户词库与词频（自学习、导入导出）、繁简切换 |
| 最低系统 | Android 13（API 33） |
| 编译与目标 | compileSdk 37、targetSdk 37（Android 17） |
| 界面技术栈 | Jetpack Compose + Material 3 Expressive，Material You 动态取色；键盘与设置页统一用 Compose |
| 直接启动 | 输入法服务声明 `android:directBootAware="true"`，锁屏解锁前可用；共享数据放设备加密存储，用户数据放凭据加密存储 |
| 分发 | 暂不上架，先自用 |

**首版不做**

- 双拼、笔画/五笔、手写、语音（rime-ice 自带 6 套双拼方案，不随包）
- 任何联网能力（云候选、热词更新、账号同步）
- 语法模型（librime-octagram），需额外模型文件，首版不启用
- 应用商店上架所需的合规材料（数据安全表单等）

**采用的新特性（API 33–37）**

| 特性 | 起始 API | 在本项目中的用法 |
| --- | --- | --- |
| 边到边（edge-to-edge） | 35 强制，36 起不可退出 | 键盘窗口与设置页按窗口内边距实现，不使用 `windowOptOutEdgeToEdgeEnforcement` |
| 大屏自适应限制 | 36 引入，37 起不可豁免 | 平板、折叠屏、分屏下键盘布局自适应，不依赖方向或尺寸限制 |
| 预测性返回 | 33（`OnBackInvokedDispatcher`），36 起必须迁移 | 符号面板、候选展开、设置页返回 |
| 应用内语言（`LocaleManager`） | 33 | 界面语言与系统语言解耦；简繁输出仍由引擎侧 OpenCC 负责 |
| Material 3 动态取色 | 31 | 键盘主题跟随系统取色 |
| 复杂输入法无障碍（`TextAttribute` 与新 `AccessibilityEvent`） | 37（target 37+） | 设置预编辑串时用 `TextAttribute.Builder.setTextSuggestionSelected()` 标明当前候选是否被选中，改善 CJKV 读屏反馈 |
| 触发式性能剖析（`ProfilingManager`） | 37 新增触发条件 | 冷启动、OOM、CPU 异常、内存异常时自动抓取调用栈与堆转储，用于 M6 |
| 后量子 APK 签名（PQC） | 37 | M7 评估；自用阶段可先不启用 |
| 直接启动（Direct Boot） | 24 起，minSdk 33 已满足 | 输入法服务声明 `directBootAware`；方案、词库、Lua、OpenCC 部署到设备加密存储，用户词库与学习数据留在凭据加密存储，解锁后再加载 |
| Material 3 Expressive | Compose Material 3 1.5.0（BOM 2026.12.00） | 键盘、候选栏、设置页用 Expressive 的配色、形状、动效与字体；动态取色跟随壁纸 |

**明确不采用**

- 手写笔手写：Android 14 起文本框默认支持手写，但要求输入法实现手写 API。本项目首版不做手写，因此手写笔设备上不会有手写输入，M2 需确认这不会造成回归。
- 内联自动填充建议（Android 11+）：需要接入自动填充框架，首版保持零权限，不做。
- 联网相关的新能力（ECH、证书透明度、局域网权限）：与「全离线、零权限」冲突，一律不用。
- Compose Material 2：官方已停止维护，统一用 Material 3。

## 2. 选定 rime-ice 后新增的结论

1. **本项目整体必须以 GPL-3.0（或兼容授权）发布。** rime-ice 的方案、词库、Lua 脚本都是 GPL-3.0。GPL 的源码提供义务在**分发时**才触发：自己装着用不触发，但只要把 APK 给了别人就触发。因此仓库从第一天起就按 GPL-3.0 准备，避免以后补不齐。
2. **rime-ice 自带 `t9.schema.yaml`**，九宫格不必从零写方案；但官方脚注写明「九键方案仅适用于 iOS 平台的特定软件」。M3 以改造该文件为起点，仍需先做 Spike 验证。
3. **rime-ice 强依赖 librime-lua 插件。** 官方文档说明：若日期等扩展功能没有出现，就说明 Lua 没有成功加载。既然决定保留全部扩展功能，Lua 插件与全部 Lua 脚本的部署就是首版硬需求，不是可选项。
4. **可合法复用 Trime 的原生构建脚本与 JNI 桥。** Trime 是 GPL-3.0-or-later，与本项目授权兼容，只需保留其版权声明并标注修改。
5. **全量词库让包体与首启部署成为头号工程风险。** 中文词库源文件合计约 46 MB（base 16.6 + ext 11.9 + tencent 17.3），再加英文词库与扩展资源。必须构建机预编译 + assets 压缩 + 后台部署，否则首次体验不可接受。实际体积需要在 M1 实测。
6. **tencent 词库无注音，由 Rime 自动注音**，编译耗时比带注音的词库更长，预编译脚本要留足时间。
7. **Android 17 按设备总内存设定应用内存上限，并更严格执行。** 全量词库是本项目的头号内存风险，M1 必须在真机与模拟器上实测常驻内存，必要时让 librime 以映射方式加载词库而不是整块读入。
8. **Direct Boot 决定存储要分两层。** 设备加密存储在解锁前后都可用，凭据加密存储只有解锁后可用。共享的方案与词库放设备加密存储，用户词库、词频与学习数据属于用户隐私，放凭据加密存储；解锁前引擎只读共享数据、不学习，解锁后再切换到用户目录。
9. **设计语言定为 Material 3 Expressive。** Compose Material 3 1.5.0 已把 Expressive 的组件、配色、形状、动效升级为稳定 API，Material 2 已停止维护；键盘按键这类自定义部件直接用 Expressive 的 token，不另造视觉体系。

## 3. 技术架构

```
┌──────────────────────────────────────────────┐
│ Android 系统（InputMethodService 生命周期）    │
├──────────────────────────────────────────────┤
│ IME 服务层：ImeService、键盘视图、候选栏、设置页 │
├──────────────────────────────────────────────┤
│ 输入控制器（Kotlin）：按键 → 引擎 → 上屏/预编辑 │
├──────────────────────────────────────────────┤
│ 引擎适配层（Kotlin）：单线程调度、生命周期、    │
│   部署与维护线程、状态缓存                     │
├──────────────────────────────────────────────┤
│ JNI 桥（librime_jni.so，C++）                  │
├──────────────────────────────────────────────┤
│ librime + 插件（librime-lua 必需）+ 依赖       │
│   Boost/LevelDB/marisa/OpenCC/yaml-cpp/       │
│   snappy/darts-clone/spdlog，静态链接          │
├──────────────────────────────────────────────┤
│ 数据：rime-ice 方案与词库（共享目录）、        │
│       用户词库（用户目录）                     │
└──────────────────────────────────────────────┘
```

### 3.1 关键设计约束

1. **引擎只在一条专用线程上调用。** librime 的会话与部署不是线程安全的，按键热路径绝不能触发部署或维护。
2. **原始输入、预编辑串、已固定前缀、候选、真正上屏的文本必须分清。** 预编辑用 `setComposingText`，上屏用 `commitText`，不能把内部编码直接交给宿主应用。
3. **数据目录分离。** 只读方案与词库放共享数据目录，用户词库放用户数据目录；升级应用或更新 rime-ice 时不得覆盖用户数据与用户自定义。
4. **引擎接口抽象。** Kotlin 侧用 `Engine` 接口隔离 librime，便于将来替换或做对照测试。
5. **rime-ice 是「整体替换用户目录」式的配置包。** 需要在应用内固定一套共享数据内容，并明确升级时的合并策略（替换方案与词库、保留用户目录）。
6. **键盘与设置页统一用 Jetpack Compose，视觉遵循 Material 3 Expressive。** `onCreateInputView()` 返回承载 Compose 内容的 `ComposeView`；配色、形状、动效、字体都用 Expressive 的 token，动态取色跟随系统；minSdk 33 让 Compose 与新 API 不需要版本分支。
7. **JNI 桥不得修改 `static final` 字段。** target 37 起通过 JNI 改 `static final` 会直接崩溃，桥接层只用 getter 与显式状态对象。
8. **不做动态代码加载。** target 37 对原生 DCL 的要求更严；`.so` 随 APK 分发，Lua 脚本按数据处理，不从可写目录加载可执行模块。
9. **存储分设备加密与凭据加密两层。** 方案、词库、Lua、OpenCC 等共享数据放设备加密存储（`createDeviceProtectedStorageContext()`），解锁前即可读；用户词库、词频与学习数据放凭据加密存储，解锁前不可用，也不迁移到设备加密存储。
10. **解锁后切换用户数据。** 用 `UserManager.isUserUnlocked()` 判断状态，前台进程监听 `ACTION_USER_UNLOCKED`；解锁前 librime 的用户目录指向设备加密存储下的临时空目录且不学习，解锁后改指凭据加密存储并重建会话。

### 3.2 建议目录结构

```
Cboard/
├─ app/                     Android 应用（IME 服务、键盘 UI、设置）
├─ native/                  JNI 桥 + CMake 构建脚本
├─ third_party/librime/     固定版本的 librime、librime-lua 及依赖
├─ data/                    rime-ice 方案与词库、预处理脚本、预编译产物
├─ docs/                    计划、架构决策、第三方许可清单
├─ .minimax/skills/         Android 官方 agent 技能（不入库）
└─ .github/workflows/       原生构建与打包 CI
```

### 3.3 数据构成

rime-ice 仓库中的主要内容（源文件大小为 GitHub API 报告值）：

| 内容 | 说明 | 源文件大小 | 首版处理 |
| --- | --- | --- | --- |
| `rime_ice.schema.yaml` | 雾凇全拼方案 | 约 19 KB | 保留（主力方案） |
| `t9.schema.yaml` | 九宫格方案 | 约 4 KB | 改造后保留，见 M3 |
| `cn_dicts/base.dict.yaml` | 基础词库（含两字词与调频） | 约 16.6 MB | 随包 |
| `cn_dicts/ext.dict.yaml` | 扩展词库（含多音字注音） | 约 11.9 MB | 随包 |
| `cn_dicts/tencent.dict.yaml` | 大扩展词库（无注音，自动注音） | 约 17.3 MB | 随包 |
| `cn_dicts/8105.dict.yaml` | 常用字表 | 约 116 KB | 随包 |
| `cn_dicts/41448.dict.yaml` | Unihan 大字表 | 约 387 KB | 上游默认未启用，保持不启用 |
| `radical_pinyin` | 拆字反查 | 约 2.2 MB | 随包（扩展功能全留） |
| `en_dicts`、`melt_eng` | 英文输入 | — | 随包 |
| `lua/`、`opencc/`、`symbols_v.yaml` 等 | 扩展脚本、繁简配置、符号 | — | 全部保留 |
| 6 套 `double_pinyin_*.schema.yaml` | 双拼方案 | 每个约 16 KB | 不随包（首版不做双拼） |

被剔除或修改的文件在 `data/README` 与第三方声明中写明，满足 GPL 对「标注修改」的要求。

### 3.4 Agent 工作流（Android CLI）

本项目按「agent 优先」的方式推进：人给意图，agent 通过 Android CLI、官方技能与官方文档完成操作并自证结果。

**能力分工**

| 环节 | 命令 | 说明 |
| --- | --- | --- |
| 环境与 SDK | `android sdk list/install/update`、`android info` | 取代 cmdline-tools 与 sdkmanager |
| 知识 | `android docs search`、`android docs fetch`；官网 URL 加 `.md` | 官方 Knowledge Base，避免模型凭旧知识写代码 |
| 技能 | `android init`、`android skills list/find/add/update/remove` | 遵循 agent skills 开放标准，按需加载 |
| 脚手架 | `android create --list`、`--min-sdk=33`、`--application-id`、`--namespace` | 包名与命名空间必须先定 |
| 构建与产物 | `android describe`、`android build`、`android analyze` | `describe` 给出构建目标与产物路径；`analyze` 报体积、R8 与权限 |
| 部署运行 | `android run`、`android install`（增量安装） | |
| 设备与界面 | `android emulator create/start --headless`、`screen capture --annotate`、`screen resolve`、`layout`、`input`、`device hub`、`device remote` | `device remote` 是 Device Streaming 真机 |
| 预览与语义 | `android preview render`（无需设备）、`android studio analyze-file/find-declaration/find-usages/version-lookup` | 后者需要 Android Studio 在运行 |
| 测试 | Journeys（XML 自然语言用例） | agent 用 `layout`/`screen` 逐步执行，输出 Markdown 报告，可进 CI |
| 性能与线上 | `android profiler`（systemtrace / heapdump / leakcanary）、`android signals`（Crashlytics） | |

**技能落地**

官方 agent 插件只覆盖 Antigravity、Claude Code、Codex。本项目在 MCode 里走技能文件路线：`android skills add --project` 会装到 `<项目>/skills/`，再挪到 MCode 的项目技能根 `.minimax/skills/`。已装 10 个：`android-cli`、`android-jni-security`、`agp-9-upgrade`、`edge-to-edge`、`adaptive`、`testing-setup`、`android-profiler`、`anr-audit-and-fix`、`r8-analyzer`、`jetpack-compose-performance`。技能不入库（`.gitignore` 忽略 `.minimax/`），用 `android skills update` 维护。本机当前没有运行中的 Android Studio 实例（`android studio check`），需要语义分析时先启动它。

**对输入法的限制**

官方技能与 Journeys 的文本输入依赖 `adb shell input text`，它由 InputManager 直接注入，**绕过输入法**，因此不能用来验证本项目。验证输入法必须先 `adb shell ime enable/set` 设为默认，再按 `android layout` 或 `screen capture --annotate` 给出的坐标点击键盘按键，并从宿主应用读回文本；键盘窗口能否出现在 `android layout` 里需要实测。

## 4. 里程碑

工期假设：**1 名开发者全职**。人日为估算，区间表示乐观到保守。

### M0 环境与合规基线（4–6 人日）

工具链入口统一为 **Android CLI**（`android` 命令），SDK 组件全部用 `android sdk install` 安装，不再需要 cmdline-tools 与 sdkmanager。

- 工具链（本机现状）：Git 已装；Android CLI 1.1.17205650 已装（winget `Google.AndroidCLI`）；CMake 4.5.2 已装（winget `Kitware.CMake`）；Android Studio 2026.2.3 已装，自带 JBR。2026-12-20 复核：新开终端已能直接调用 `android` 与 `cmake`；`java`、`ninja`、`gradle` 仍不在 PATH，`adb` 已随 platform-tools 加入用户 PATH。
- SDK 组件（2026-12-20 已装齐并验证）：`build-tools/37.0.0`、`ndk/30.0.16248370`、`cmake/4.1.2`、`platforms/android-37.2`、`platforms/android-37.0`（原坏安装已修复）、`system-images/android-37.0/google_apis_playstore/x86_64`（原坏安装已修复）。`android sdk list` 不再出现 `unknown ->`；aapt2 2.20、NDK clang 21.0.0、SDK CMake 4.1.2 与 ninja 1.12.1 均可用。`apksigner` 仍需 `JAVA_HOME`。compileSdk 小版本写法见第 8 节。
- JDK：`android` 没有 JDK 管理命令，Gradle 需要 `JAVA_HOME`。Android Studio 自带 JBR 已实测为 OpenJDK 25.0.4.1；AGP 9.5 要求 JDK 17 以上，Gradle 9.9.3 可在 JVM 17–27 上运行，因此直接用 JBR，不必另装 JDK 21。用户级 `JAVA_HOME` 已指向 JBR（已运行的进程不继承，需新开终端或在命令里显式设置），`apksigner` 已验证可用。
- 环境变量：`JAVA_HOME` 已设（用户级），`platform-tools` 已入用户 PATH；`ANDROID_HOME` / `ANDROID_SDK_ROOT` 仍未设置。CLI 自己能定位 SDK（`android info`），Gradle 侧用 `local.properties` 的 `sdk.dir`；也可以用 `%USERPROFILE%\.androidrc` 固定 `--sdk`。
- Git 仓库已初始化并有首次提交。Gradle 工程骨架已建：`android create empty-activity` 生成后复制进仓库根，包名 `com.cboard.ime`、应用名 Cboard、minSdk 33；构建栈实测为 AGP 9.5.3、Gradle 9.9.3、Kotlin 2.5.0、Compose BOM 2026.12.00、build-tools 37.0.0、`compileSdk { version = release(37) { minorApiLevel = 2 } }`；`.\gradlew :app:assembleDebug` 与 `:app:testDebugUnitTest` 均通过。AGP 9.6.0 尚未发布稳定版（仓库最新为 9.6.0-rc01），故用稳定版 9.5.3，它支持的最高 API 级别为 37。CI 已实跑通过：`.github/workflows/build.yml`（Linux runner 用官方 `install.sh` 装 Android CLI、`android sdk install` 装 SDK、仓库 wrapper 构建与单元测试、上传 APK），运行 #1（2 分 37 秒）与 #2（2 分 12 秒）于 2026-12-20 成功；原生构建接入后 #3 因 opencc 导出头目录不存在而失败，修复后 #4（4 分 55 秒）通过；JNI 会话接口接入后 #7（4 分 53 秒）通过；词库预编译仍在 M1 待做。
- 固定第三方版本（已做）：`third_party/versions.lock` 固定 librime（tag `1.19.0`，提交 `49c36d6d1b637962900ac0be4e9fc78b5c09ef33`）、librime-lua 提交、librime-lua thirdparty 分支提交、rime-ice 提交；四个引用已于 2026-12-20 通过 GitHub API 核对存在。
- 建立 GPL-3.0 基线（已做）：`LICENSE`、`THIRD_PARTY_NOTICES.md` 已建；本项目授权定为 GPL-3.0-or-later，源文件头已写入 SPDX 标识；上游许可已全部核对（2026-12-20）：librime、librime-lua、Lua 运行时、Trime、Boost、LevelDB、marisa-trie、OpenCC、yaml-cpp、darts-clone；`THIRD_PARTY_NOTICES.md` 已记录固定版本、许可与对上游的修改。
- Agent 技能：`android skills add` 已装 10 个官方技能到 `.minimax/skills/`（不入库，见 3.4）。

**验收**：CI 能在 Linux 上产出含 librime-lua 插件的 `arm64-v8a` `librime_jni.so`（**已达成**：build #4 构建并打包通过；so 内的插件符号与设备加载仍待 M1 验证）；许可清单逐项核对完毕（已达成）；本机能以 minSdk 33、targetSdk 37 构建出空工程 APK（已达成：`android build 'D:\project\wIME\app?assembleDebug'` 与 `.\gradlew :app:assembleDebug` 均通过）。

### M1 引擎打通与全量数据部署（9–13 人日）

- 引入 librime 与最小依赖集，静态链接为单个 `.so`；可复用 Trime 的 CMake 组织与补丁（保留其声明）。**已完成（2026-12-20）**：`native/` 下的 CMake 脚本（Boost 1.92.0 按 SHA256 下载、yaml-cpp / LevelDB / marisa-trie 就地构建、OpenCC 按其源文件清单自建静态库、librime-lua 插件接入）用 NDK 30 + SDK CMake 4.1.2 交叉编译出 `arm64-v8a` 的 `librime_jni.so`，并通过 Gradle `externalNativeBuild` 随 debug APK 打包；手工 Release 构建 strip 后 4.56 MB，静态 libc++，不产生 `libc++_shared.so`。
- 完整 JNI 会话接口。**已完成（2026-12-20）**：`native/jni/rime_jni.cc` 覆盖 setup / initialize / finalize、后台部署与维护、通知回调（部署线程上回调 Java）、会话生命周期、送键、候选选择与高亮、翻页、上下文与状态、选项与属性、方案列表与切换；Kotlin 侧 `RimeNative` 与 `RimeTypes` 对应声明。字符串在边界上按标准 UTF-8 自行转码，不依赖 JNI 的 Modified UTF-8。
- 设备加载验证。**已完成（2026-12-20）**：仪器化测试 `RimeSessionTest` 在 API 36 的 x86_64 模拟器上通过（用 `CBOARD_ABIS=arm64-v8a,x86_64` 构建）——自带最小方案，后台部署 → 启动引擎 → 建会话 → 逐键送入 `nihao` → 取候选 → 选中「你好」→ 上屏，并验证通知回调来自部署线程。首次运行暴露两处桥接缺陷并已修复：空字符串经 `NewString` 变成 null；构造对象失败后带着未决异常继续调 JNI 导致进程 abort。
- CI 校验 APK。**已完成（2026-12-20）**：工作流新增一步，检查 APK 内确有 `lib/arm64-v8a/librime_jni.so`，并确认权限列表只有 androidx.core 自带的那条自定权限（零系统权限）；随本次提交在 CI 运行 #7（4 分 53 秒）实跑通过。
- **下一步**：Kotlin 引擎适配层（单线程调度、生命周期、状态缓存）；rime-ice 全量数据从 assets 部署到设备加密存储，并在设备上跑扩展功能探针。
- 构建并加载 librime-lua 插件，验证 rime-ice 的 Lua 脚本生效。
- 全量数据部署：rime-ice 方案、词库、Lua、OpenCC、符号从 assets 部署到应用私有目录；在构建机上用 `rime_deployer` 预编译成二进制产物，避免首启时在手机上长时间编译；assets 压缩；部署放后台线程并显示进度。
- 体积与耗时实测：APK 体积、首启部署耗时、内存占用。
- 用 `android analyze` 记录 APK 体积与权限基线（首版应为零权限），用 `android describe` 让 agent 能定位构建产物。
- 内存基线：在 Android 17 的内存上限下实测常驻内存（含词库与用户词库），记录 `android profiler heapdump` 与 `ProfilingManager` 的触发结果；必要时改为映射加载词库。
- 共享数据部署到设备加密存储（`createDeviceProtectedStorageContext()`），部署流程在解锁前后都能运行；预编译产物不含任何用户数据。

**验收**：仪器化测试输入 `nihao` 得到候选「你好」并成功上屏；扩展功能探针全部通过（`rq` 日期、`nl` 农历、`cC` 计算器、Emoji、拆字反查、辅码检字）；记录包体与首启耗时基线。

### M2 键盘 UI 与输入闭环（8–12 人日）

- `InputMethodService` 子类、`method.xml`、启用引导（跳转系统输入法设置、输入法选择器）；`onCreateInputView()` 返回承载 Compose 内容的 `ComposeView`。
- 边到边与窗口内边距：键盘窗口按 `WindowInsets` 处理，不遮挡输入区；平板、折叠屏、分屏自适应。
- 预测性返回：符号面板、候选展开、设置页接入 `OnBackInvokedDispatcher`。
- 无障碍：设置预编辑串时用 `TextAttribute.Builder.setTextSuggestionSelected()` 标明候选是否被选中。
- 旋转行为：Android 17 起应用未自行处理配置变更时不再恢复输入法可见性，本输入法需自行处理配置变更并保持状态。
- Direct Boot：服务声明 `android:directBootAware="true"`，锁屏解锁前可输入；解锁前只用共享数据、不学习，密码框始终不学习。
- 视觉：按 Material 3 Expressive 的配色、形状、动效与字体实现键盘与候选栏，动态取色跟随系统，按键反馈用 Expressive 动效。
- 26 键键盘：字母区、候选栏（横向分页 + 展开）、预编辑串显示、删除/空格/回车/符号面板/中英切换。
- 与宿主交互：预编辑、提交、删除、光标处插入、焦点切换时清理状态。
- 体验细节：按键反馈（振动/声音）、长按候选、按键气泡。
- Agent 验证：用 `adb shell ime set` 切到本输入法，按 `android layout` / `screen capture --annotate` 的坐标点击键盘；确认键盘窗口是否出现在 `layout` 输出中。

**验收**：设为默认输入法后能在记事本、浏览器、聊天类应用中正常输入中英文；横竖屏、分屏、悬浮键盘不遮挡输入区；在 Android 13 与 Android 17 上行为一致；读屏开启时候选选择有正确反馈。

### M3 九宫格 T9（4–7 人日，含 Spike）

- **Spike 先行**：以 rime-ice 自带 `t9.schema.yaml` 为起点，验证它在我们的 Android + librime 环境下能否给出可用的拼音路径（候选 comment）。上游注明该方案只适配 iOS 特定软件，若改造代价过大，退路是「前端 T9 解码器 + 把结果作为拼音串送入全拼方案」。
- 九宫格布局、1 键符号候选、拼音路径栏/「选拼音」消歧交互。
- 与 26 键共用同一候选栏、同一词库与用户词库。

**验收**：常用词在九宫格下可顺畅输入；歧义场景可通过拼音路径栏纠正。

### M4 用户词库与词频（5–8 人日）

- 启用 librime 用户词库：自动造词与词频调整。
- 词库管理：导入/导出、清空、备份；升级应用与更新 rime-ice 时不丢用户词。
- 隐私保护：密码框与带 `IME_FLAG_NO_PERSONALIZED_LEARNING` 标记的输入框不参与学习。
- 用户词库与词频放凭据加密存储；解锁前引擎只用共享数据，解锁后（`ACTION_USER_UNLOCKED`）切换到用户目录并重建会话。

**验收**：新造词条在下次输入时生效；导出文件可重新导入且结果一致。

### M5 繁简、扩展功能开关与设置（5–7 人日）

- 简繁切换：使用 rime-ice 方案里的 OpenCC 配置，默认简体输出。
- 扩展功能开关：模糊音、Emoji、日期/农历、符号转写等做成设置项，对应 rime-ice 的方案选项。
- 设置页：启用向导、键盘布局切换、词库管理、关于与开源许可页（列出全部第三方组件与许可）。
- 界面语言：用 `LocaleManager`（API 33）提供应用内语言选择；简繁输出仍由 OpenCC 方案选项控制。
- 键盘主题：Material 3 Expressive 主题与动态取色开关。
- 设置项分两层：键盘布局、主题等解锁前就要用的放设备加密存储；词库管理与导入导出等涉及用户数据的放凭据加密存储，设置页在解锁前提示先解锁。

**验收**：所有设置项落盘并即时生效，重启输入法后保持；扩展功能开关与 Lua 探针结果一致。

### M6 稳定性与性能（5–8 人日）

- 真机矩阵：Android 13（API 33）至最新版本，主流厂商各 1–2 台 + 模拟器（API 33 与 37 各一）。
- 内存上限回归：在 Android 17 设备上确认不触发内存上限；用 `adb shell am memory-limiter status` 查看上限，用 `ProfilingManager` 的 OOM 与异常触发条件抓堆转储。
- Direct Boot 回归：设置锁屏密码后重启，在解锁前验证键盘可用、候选正确、不写用户目录；解锁后验证用户词库生效。
- 性能与稳定性：按键延迟、首启耗时、内存占用、引擎异常时键盘不崩溃、后台被杀后恢复。
- 自动化：Kotlin 逻辑单元测试、引擎 + JNI 仪器化测试、扩展功能回归脚本。
- 用 `android emulator start --headless` 跑无人值守回归；用 `android profiler` 的 systemtrace / heapdump / leakcanary 采基线。

**验收**：先测基线再定阈值，建议目标为按键响应 P95 < 50 ms、键盘首屏 < 2 s（不含词库部署）；崩溃率与 ANR 归零。

### M7 发布准备（3–4 人日）

- 签名、ProGuard、ABI 裁剪（`arm64-v8a` + `armeabi-v7a`，模拟器用的 `x86_64` 按需保留）。
- 隐私说明（零运行时权限、零联网）、开源许可页、源码提供说明、README。
- 暂不上架，因此不准备应用商店材料；targetSdk 固定为 37（AGP 9.5 支持的最高 API 级别）。
- 评估后量子 APK 签名（PQC，API 37）：自用阶段可先不启用，签名方案在 M7 定稿。

**验收**：release APK 可安装、可用；GPL 合规清单逐项签字。

**合计约 43–65 人日**，单人全职大约 2–3 个月。

## 5. 风险与应对

| 风险 | 影响 | 应对 |
| --- | --- | --- |
| 全量词库导致包体大、首启部署慢 | 首次体验差、存储占用高 | 构建机预编译、assets 压缩、后台部署加进度；若实测仍不可接受，再回头讨论是否精简 tencent |
| librime 在 Android 上并非开箱即用 | 构建失败、耗时长 | 复用 Trime 的 CMake 组织与补丁（授权兼容）；原生构建放到 Linux CI，本机只消费产物 |
| librime-lua 在 Android 上构建与加载 | 全部扩展功能失效 | M0/M1 前置验证；用 Lua 探针做加载自检；必要时改用静态链接的 Lua 运行时 |
| 九宫格方案只适配 iOS 特定软件 | M3 返工 | Spike 前置；未通过即启用前端解码退路 |
| rime-ice 持续更新 | 升级回归、配置漂移 | 固定 commit；升级时只替换共享数据、保留用户目录；用回归脚本验证 |
| 授权口径不一致 | 合规风险 | 固定版本后逐仓库核对 LICENSE 全文，保守处理（见第 6 节） |
| 边到边与大屏限制（target 37 起不可豁免）、厂商 ROM 差异 | 键盘被遮挡或错位 | 按窗口内边距实现，平板、折叠屏、分屏纳入真机矩阵 |
| Android 17 按总内存设定的应用内存上限与更严格的运行时限制 | 全量词库下进程被限流或崩溃 | M1 实测常驻内存；优先映射加载词库；用 `am memory-limiter` 与 `ProfilingManager` 定位；必要时精简 tencent |
| target 37 禁止修改 `static final` 字段 | JNI 桥接层崩溃 | 桥接层禁止用 `SetStatic*Field` 改 `static final`，改用显式状态对象；M1 仪器化测试覆盖 |
| 手写笔手写依赖输入法实现手写 API | 手写笔设备上没有手写输入 | 首版明确不做手写；M2 确认不实现时系统行为可接受，不出现崩溃或输入异常 |
| compileSdk 小版本写法或 Compose 1.13 的 compileSdk 要求与实际不符 | 构建配置踩坑 | 写法已按官方文档确认（`release(37) { minorApiLevel = 2 }`），建工程时实测；不成立则退回 `platforms/android-37.0` |
| 解锁前用户数据不可用（凭据加密存储） | 锁屏前没有用户词库、不能学习 | 解锁前只用共享数据；解锁后切换用户目录并重建会话；临时用户目录放设备加密存储 |
| 设备加密与凭据加密两层并存 | 数据放错层导致解锁前崩溃或隐私泄露 | 共享数据与用户数据目录严格分离；用户数据不迁移到设备加密存储；M6 做 Direct Boot 回归 |
| M3 Expressive 部分 API 仍带实验标记 | 键盘视觉返工 | 以 1.5.0 稳定 API 为准，用前核对 API 参考；按键等自定义部件只依赖稳定的配色、形状、动效 token |
| Agent 自动化绕过输入法（`adb shell input text` 走 InputManager） | M2/M6 无法用通用自动化验证输入法 | `adb shell ime set` 设为默认后按坐标点击键盘；仪器化测试作主验证手段，Journeys 只作辅助 |
| Android CLI 与官方技能迭代快（1.1.x 月度更新） | 命令行为变化、技能内容漂移 | 固定 CLI 版本，升级前跑一遍回归；技能不入库，用 `android skills update` 单独维护 |

## 6. 授权与合规

### 6.1 GPL-3.0 的分发义务

自用不触发义务；**一旦把 APK 分发给别人即触发**，至少要做到：

- 随包提供 GPL-3.0 许可全文与各组件版权声明。
- 提供完整对应源码：本项目代码、rime-ice 的方案/词库/Lua/OpenCC 配置、依赖中 GPL 组件的源码，以及构建脚本。
- 对上游文件的修改需标注（剔除双拼方案、改造 `t9.schema.yaml` 都要写明）。
- 不得对用户附加额外限制（不得加禁止商用、禁止逆向等条款）。
- 本项目自身代码建议以 GPL-3.0-or-later 发布，与 rime-ice、Trime 保持兼容。

### 6.2 组件许可核对表

| 组件 | 用途 | 许可 | 备注 |
| --- | --- | --- | --- |
| rime-ice（方案、词库、Lua、OpenCC 配置） | 方案与词库 | GPL-3.0 | 保留 LICENSE、鸣谢与修改说明 |
| librime | 输入引擎 | BSD-3-Clause | 上游仓库与 README 标注为 BSD-3-Clause；但部分发行版打包元数据记录为 GPL-3.0，**固定版本后必须核对仓库内 LICENSE 全文**，并按更严格的一方保守处理 |
| librime-lua + Lua 运行时 | 扩展功能必需 | BSD-3-Clause / MIT | 许可信息取自 Debian 版权记录，需在固定版本时复核 |
| librime-octagram | 语法模型（可选） | GPL-3.0 | 首版不启用；若启用需随包提供模型文件并计入源码义务 |
| Boost | 头文件 | BSL-1.0 | 仅头文件 |
| LevelDB | 用户词库存储 | BSD-3-Clause | |
| marisa-trie | 词典索引 | BSD-2-Clause 或 LGPL-2.1 | 双许可，可选宽松一方 |
| OpenCC | 繁简转换 | Apache-2.0 | |
| yaml-cpp / snappy / darts-clone / spdlog | 配置解析与压缩 | MIT / BSD | |
| Trime（若复用其 JNI 桥与 CMake） | 构建与桥接 | GPL-3.0-or-later | 保留版权声明，标注修改 |

### 6.3 其他合规要点

- 输入法可读取用户全部按键：首版零运行时权限、零联网，不申请任何权限；隐私说明要写清楚「按键内容不离开设备」。
- 暂不上架，因此不需要应用商店的数据安全表单；targetSdk 37 已高于 Google Play 当前的目标 API 要求（自 2026 年 8 月 31 日起为 API 36）。若日后上架，商店条款与 GPL 的兼容性需单独核对。

> 以上为工程层面的核对清单，不构成法律意见；对外分发前建议做一次法务复核。

## 7. 质量保障

- **单元测试**：输入控制器、状态机、词库导入导出、拼音路径解析。
- **仪器化测试**：JNI 与真实 librime 会话，覆盖按键序列、候选选择、删除、分页、方案切换、繁简开关。
- **扩展功能回归**：日期、农历、计算器、Emoji、拆字反查、辅码检字、模糊音各一条固定输入序列，每次发版与每次 rime-ice 升级都跑一遍。
- **真机矩阵**：Android 13 至最新版本，见 M6。

## 8. 待你确认

1. **本项目自身授权**（已定）：GPL-3.0-or-later。仓库 `LICENSE` 是 GPLv3 全文，源文件头写 SPDX 标识；版权人署名暂用 `Cboard contributors`，确定具体署名后替换。
2. **包名与品牌名**（已定）：`com.cboard.ime`，应用名 Cboard；已写入 `applicationId` 与 `namespace`。
3. **人力与工期假设**：以上按 1 人全职估算，是否符合实际。
4. **compileSdk 平台小版本**（已实测）：用 `platforms/android-37.2`，写法 `compileSdk { version = release(37) { minorApiLevel = 2 } }` 构建通过，APK 报告 `compileSdkVersion 37`；Compose 1.13 未对 37.2 提出限制。
5. **解锁前可用的设置项范围**：键盘布局、主题、按键音等放设备加密存储，词库管理与导入导出放凭据加密存储，是否还要再细分。

## 9. 参考资料

- rime-ice（雾凇拼音，GPL-3.0，含 `t9.schema.yaml`）：https://github.com/iDvel/rime-ice
- librime：https://github.com/rime/librime
- librime-lua 插件：https://github.com/hchunhui/librime-lua
- Trime（同文输入法，GPL-3.0-or-later）：https://github.com/osfans/trime
- Trime 应用构建配置（参考其 compileSdk/targetSdk 37 的版本选择）：https://github.com/osfans/trime/blob/develop/app/build.gradle.kts
- Trime 原生插件与依赖组织：https://github.com/osfans/trime/blob/develop/app/src/main/jni/cmake/Rime.cmake
- Debian 对 librime 各模块的版权记录（用于核对插件许可）：https://sources.debian.org/copyright/license/librime/1.13.1+dfsg1-1/
- 九宫格方案参考：https://github.com/Renna42/my-rime/blob/main/t9.schema.yaml
- Android 输入法开发指南：https://developer.android.com/develop/ui/views/touch-and-input/keyboard-input
- Android CLI 总览：https://developer.android.com/tools/agents/android-cli
- Android CLI 命令参考：https://developer.android.com/tools/agents/android-cli/commands
- Android CLI 发布说明：https://developer.android.com/tools/agents/android-cli/release-notes
- Android CLI 与 Journeys：https://developer.android.com/tools/agents/android-cli/journeys
- Android CLI agent 插件（Antigravity / Claude Code / Codex）：https://developer.android.com/tools/agents/android-cli/agent-plugins
- Android skills 总览：https://developer.android.com/tools/agents/android-skills
- Android skills 仓库：https://github.com/android/skills
- Android 17 功能与变更清单：https://developer.android.com/about/versions/17/summary
- Android 17 行为变更（target 17+）：https://developer.android.com/about/versions/17/behavior-changes-17
- Android 17 行为变更（所有应用）：https://developer.android.com/about/versions/17/behavior-changes-all
- Android 16 行为变更（target 16+）：https://developer.android.com/about/versions/16/behavior-changes-16
- AGP 9.5.0 发布说明：https://developer.android.com/build/releases/agp-9-5-0-release-notes
- Gradle 兼容性矩阵：https://docs.gradle.org/9.9.0/userguide/compatibility.html
- Compose 编译器插件与 BOM：https://d.android.com/r/studio-ui/compose-compiler
- 文本框中的手写笔输入：https://developer.android.com/develop/ui/views/touch-and-input/stylus-input/stylus-input-in-text-fields
- Direct Boot 支持：https://developer.android.com/privacy-and-security/direct-boot
- Material Design 3 in Compose：https://developer.android.com/develop/ui/compose/designsystems/material3
- Compose Material 3 1.5.0 稳定公告：https://m3.material.io/blog/compose-material-3-is-stable
- Compose BOM：https://developer.android.com/develop/ui/compose/bom
- Google Play 目标 API 级别要求（仅在日后上架时适用）：https://support.google.com/play/android-developer/answer/11926878

## 变更记录

- **v6.8（2026-12-20）**：完整 JNI 会话接口落地并在模拟器上实跑通过——桥接层覆盖部署、通知、会话、候选、选项与方案；仪器化测试用自带最小方案跑通「nihao → 你好 → 上屏」；修复两处 JNI 缺陷（空串变 null、异常后继续调 JNI 致进程 abort）；ABI 可用 `CBOARD_ABIS` 环境变量切换，以便在 x86_64 模拟器上验证；CI 增加 APK 原生库与权限校验步骤，并在运行 #7 实跑通过。工期不变。
- **v6.7（2026-12-20）**：原生构建接入 CI——`.github/workflows/build.yml` 增加子模块拉取、NDK 30 与 CMake 4.1.2 安装；首次运行 #3 因 `libopencc` 的 PUBLIC 头目录指向不存在的 `${CMAKE_BINARY_DIR}/deps/opencc` 在 CMake generate 阶段失败，改为 `CMAKE_CURRENT_BINARY_DIR` 后 #4（4 分 55 秒）通过；`AGENTS.md` 补两条坑点（改 CMake 要在干净构建目录验证、导入目标的 include 目录必须真实存在）。工期不变。
- **v6.6（2026-12-20）**：仓库公开上线（github.com/cPenGrrR/cboard），5 个提交推送完成；GitHub Actions 首次运行 #1 通过（2 分 37 秒），M0 的 CI 一项落地；按 `third_party/versions.lock` 把 librime 1.19.0、librime-lua、thirdparty 分支的 Lua 源码与 rime-ice 加为子模块并固定提交，librime 自带依赖（leveldb、marisa-trie、opencc 1.4.2、yaml-cpp 0.9.0、googletest）一并初始化。工期不变。
- **v6.5（2026-12-20）：包名由 `com.wime.ime` 改为 `com.cboard.ime`（`applicationId`、`namespace`、Kotlin 包与目录同步）；仓库目录名仍为 `wIME`。名称沿用 Cboard，与 cboard.io 的现有应用同名，F-Droid 收录政策要求不得侵犯第三方商标。工期不变。
- **v6.4（2026-12-20）：项目名由 wIME 改为 Cboard——`rootProject.name`、应用名、主题函数 `CboardTheme`、`Theme.Cboard` 样式、源文件头与文档标题同步；包名 `com.wime.ime` 与仓库目录名未改（不在本次范围内）。工期不变。
- **v6.3（2026-12-20）：授权口径定为 GPL-3.0-or-later，源文件头统一写入 SPDX 标识（版权人署名暂用 `wIME contributors`）；新增 `third_party/versions.lock` 固定 librime / librime-lua / rime-ice 的不可变引用（四个引用已核对存在）；上游许可核对完成四项（librime 1.19.0 与 librime-lua 固定提交均为 BSD-3-Clause，thirdparty 分支的 Lua 5.4.9 为 MIT，Trime 为 GPLv3）；新增 GitHub Actions 骨架（尚未实跑）。工期不变。
- **v6.2（2026-12-20）**：工程骨架落地并首次构建通过——包名 `com.wime.ime`、应用名 wIME、minSdk 33、targetSdk 37、平台 `platforms/android-37.2`；构建栈改为 AGP 9.5.3（9.6.0 尚未发布稳定版）、Gradle 9.9.3、Kotlin 2.5.0、Compose BOM 2026.12.00；主题改用 `MaterialExpressiveTheme` + `MotionScheme.expressive()`，默认开启动态取色；`JAVA_HOME` 已设、`apksigner` 可用；第 8 节包名与 compileSdk 两项已定。工期不变。
- **v6.1（2026-12-20）**：SDK 组件装齐并验证（build-tools 37.0.0、NDK 30.0.16248370、SDK CMake 4.1.2、平台 37.0 与 37.2、系统镜像），`android sdk list` 不再出现坏安装；确认 compileSdk 小版本写法 `compileSdk { version = release(37) { minorApiLevel = 2 } }`；模拟器在 Windows 上可启动（API 36 镜像），但 `android emulator start --headless` 未在 10 分钟内返回。
- **v6（2026-12-20）**：新增 Direct Boot 支持——输入法服务声明 `directBootAware`，共享数据放设备加密存储、用户数据放凭据加密存储，解锁前只读共享数据且不学习，解锁后切换用户目录；设计语言定为 Material 3 Expressive + Material You 动态取色（Compose Material 3 1.5.0 已稳定，Material 2 停止维护）；平台改用 `platforms/android-37.2`；M1/M2/M4/M5/M6 增补对应任务，风险表新增双存储与 Expressive 实验 API 两条。工期不变。
- **v5（2026-12-20）**：平台基线上调为 minSdk 33（Android 13）、compileSdk/targetSdk 37（Android 17）；构建栈定为 AGP 9.6.0、Gradle 9.9.3、build-tools 37.0.0、Kotlin 2.5.0（AGP 默认）、Compose BOM 2026.12.00；界面技术栈定为 Jetpack Compose + Material 3；新增「采用的新特性（API 33–37）」与「明确不采用」清单；新增 Android 17 内存上限、`static final` 不可修改、原生 DCL、手写笔手写、compileSdk 小版本等风险与应对；确认 JBR 25.0.4.1 可直接用于 Gradle 9.9，不必另装 JDK 21；官方技能增至 10 个。工期不变。
- **v4（2026-12-20）**：工具链入口改为 Android CLI 1.1.17205650（`android sdk install` 取代 cmdline-tools 与 sdkmanager）；本机已装 CMake 4.5.2，SDK 侧固定 `cmake/4.1.2` 与 `ndk/30.0.16248370`（与 Trime 一致）；新增 3.4 agent 工作流章节（技能、`android docs`、Journeys、设备与产物检查）；新增「自动化绕过输入法」风险与对应验证方式；同日复核 PATH 后 `android` 与 `cmake` 已可直接调用，JBR 确认为 OpenJDK 25.0.4.1。工期不变。
- **v3（2026-12-19）**：并入四项确认——扩展功能全部保留、词库全量随包（base + ext + tencent + 英文）、最低 Android 10（API 29）、暂不上架。据此把包体与首启部署列为头号风险，M1 增加全量预编译与体积实测，M5 增加扩展功能开关，M6 真机矩阵从 Android 10 起，M7 去掉商店材料。工期约 43–65 人日。
- **v2（2026-12-19）**：词库路线定为 rime-ice（GPL-3.0）。合规口径改为整体 GPL-3.0；M0/M1 增加 librime-lua 插件；M3 改为改造 rime-ice 自带 `t9.schema.yaml`。
- **v1（2026-12-19）**：初版，词库路线待定。
