# AGENTS.md

本仓库给编码 agent 的协作约定。

## 提交

- agent 提交的 commit，作者名写 agent 自己的名字（`minimax`），邮箱 `vercet1@icloud.com`。
- 提交前先看 `git status` 与 `git diff --cached`，确认只包含本次改动。
- 不要提交 `.minimax/`（Android 官方技能，由 `android skills update` 维护）。
- 不要提交 `native/.cache/`、`native/build/`、`app/.cxx/` 等构建产物（已由 `.gitignore` 覆盖，改脚本时别把忽略规则去掉）。

## 依据

- 技术路线、里程碑与风险以 `docs/PROJECT_PLAN.md` 为准。
- 第三方与工具链版本以 `docs/VERSIONS.md` 为准。
- 里程碑状态变化时，同步更新 `README.md` 的「当前状态」与 `docs/PROJECT_PLAN.md`。

## 构建与验证

- 工具链入口是 Android CLI（`android`）；SDK 组件用 `android sdk install` 安装，不用 cmdline-tools / sdkmanager。
- 本机每条命令都要显式设置 `JAVA_HOME`（指向 Android Studio 自带 JBR）：用户级变量不会被已运行的进程继承。
- 常规验证：`.\gradlew :app:assembleDebug :app:testDebugUnitTest --console=plain`。
- 仪器化测试要设备：本机 AVD 是 x86_64，构建与测试都要设 `$env:CBOARD_ABIS='arm64-v8a,x86_64'`（`-Pcboard.abis=…` 在 pwsh 下会被拆成两个参数）；只跑引擎用例加 `-Pandroid.testInstrumentationRunnerArguments.class=com.cboard.ime.engine.RimeSessionTest`。
- 动了 `native/` 之后要确认两件事：APK 里确实带了 `lib/arm64-v8a/librime_jni.so`；`aapt2 dump badging` 的权限列表没有变化（首版目标是零权限）。
- 改了 `native/` 的 CMake 之后要在**干净构建目录**验证：先删掉 `app/.cxx`（或手工构建用的 `native/build`）再构建。残留目录会掩盖「include 路径不存在」这类只在 CMake generate 阶段才报的错误，本机通过而 CI 的全新检出失败。
- 平台与工具链版本不要在脚本里另写一套：NDK 30.0.16248370、SDK CMake 4.1.2、build-tools 37.0.0、`platforms/android-37.2`，以 `docs/VERSIONS.md` 为准。

## 原生构建（native/）

结构：

- `native/CMakeLists.txt`：入口。固定静态库 + PIC + 隐藏符号 + `--gc-sections`。
- `native/cmake/Boost.cmake`：下载 `boost-1.92.0-cmake.tar.xz` 到 `native/.cache/` 并按 SHA256 校验，只构建 librime 用到的库（编译版只有 Boost.Regex）。
- `native/cmake/boost-package/`：树内 `BoostConfig.cmake`，配合 `Boost_DIR` 让 librime 的 `find_package(Boost ... CONFIG)` 命中。
- `native/cmake/Dependencies.cmake`：就地构建 yaml-cpp / LevelDB / marisa-trie，并预置 librime 内部 Find 模块要的 `*_INCLUDE_PATH` / `*_LIBRARY`。
- `native/cmake/Rime.cmake`：把 librime-lua 与 Lua 源码链接进 `third_party/librime/plugins/`，再 `add_subdirectory(librime)`。
- `native/jni/`：`librime_jni.so` 的 JNI 桥。

已踩过的坑，改之前先读：

- CMake 的 `find_library()` / `find_path()` 不会解析已存在的目标，只认磁盘上的文件和已赋值的变量；依赖要靠「自建导入目标 + 预置变量」交给 librime。
- Config 模式的 `find_package` 不会搜索 `<prefix>/BoostConfig.cmake`，所以用 `Boost_DIR` 直接指目录，不要改回 `CMAKE_PREFIX_PATH`。
- 不要改用 OpenCC 自带的 CMakeLists：顶层 `data/` 需要宿主 Python，`src/tools` 会产生宿主命令行工具，而 AGP 会构建代码模型里的全部目标（`EXCLUDE_FROM_ALL` 挡不住）。
- 插件必须落在 `third_party/librime/plugins/` 下才会被 librime 识别；链接由 `Rime.cmake` 创建（符号链接 / 目录联接 / 复制），属于构建产物。
- librime 1.19.0 的 `X11/keysym.h` 在它自己的 `include/` 里，它的 `find_path` 看不到，需要预置 `X11Keysym`。
- Debug（`-O0`）链接会缺 `rime::Code::kIndexCodeMaxLength`，`native/jni/rime_jni.cc` 里的类外定义不能删；升级 librime 后若上游补了定义再删。
- JNI 里 `NewString` 收到空指针会返回 null，空串要用非空数组传入；Kotlin 的非空参数收到 null 会抛异常，之后带着未决异常再调任何 JNI 函数都会被 ART 直接 abort——先 `ExceptionCheck()`，失败就只释放原生内存后返回。
- 挂到导入目标上的 include 目录必须真实存在，否则 CMake 在 generate 阶段直接报错（`Imported target ... includes non-existent path`）。`generate_export_header` 的产物落在 `CMAKE_CURRENT_BINARY_DIR`，不要把头目录指向别处。

## 第三方源码

- `third_party/` 下都是子模块：不要直接改子模块里的文件，也不要提交子模块里的构建产物；`third_party/librime` 在 `.gitmodules` 里设了 `ignore = untracked`。
- 改依赖版本要同步三处：`third_party/versions.lock`、`THIRD_PARTY_NOTICES.md`、`docs/VERSIONS.md`。
- Boost 不入库，由构建脚本按固定 URL + SHA256 下载；换版本要同时改 `native/cmake/Boost.cmake` 和上面三处。
- 改编上游脚本（如 Trime）要保留其版权声明并标注修改；新增源文件带 GPL-3.0-or-later 的 SPDX 头。

## CI

- `.github/workflows/build.yml` 只拉 `third_party/librime`（含其 deps 子模块）、`librime-lua`、`lua`；rime-ice 约 250 MB，数据部署接入前不拉。
- CI 必须安装 `ndk/30.0.16248370` 与 `cmake/4.1.2`，否则 `externalNativeBuild` 会失败。
- 改了 `native/` 或工作流之后，要推送并在 GitHub Actions 里确认结果，不能只看本机。
- 看 CI 结果用 **GitHub 连接器**（已连接，身份 `cPenGrrR`），不要开浏览器截图读日志：`mcode-tools connector tools --keyword github` 查当前工具名；常用 `connector__github__actions_list`（`method=list_workflow_runs`，给出 run id、status、conclusion、head_sha）与 `connector__github__get_job_logs`（`failed_only` + `return_content` 直接返回失败 job 的日志文本，`tail_lines` 控制尾部行数）。未认证的 GitHub API 在本机出口 IP 会被限流，浏览器日志页只能靠截图读，都不要走。
- 本机 agent 的 shell 是 **pwsh 7.7.1**（Microsoft Store 安装，`pwsh` 走 WindowsApps 别名；`powershell.exe` 仍是 5.1），但 `mcode-tools connector call <tool> --args '{"a":"b"}'` 照样会丢掉引号，报 `Connector arguments must be valid JSON`：`mcode-tools` 是 `.cmd` 垫片，pwsh 默认 `$PSNativeCommandArgumentPassing = Windows` 对它仍按旧规则重排参数。两种可用做法：`--args-file <json 文件>`（无 BOM UTF-8，`[System.IO.File]::WriteAllText($p, $json, (New-Object System.Text.UTF8Encoding($false)))`，放 `.git/` 下避免入库），或在该条命令前设 `$PSNativeCommandArgumentPassing='Standard'`。
- gh CLI 2.108.0 已装（`C:\Program Files\GitHub CLI\gh.exe`，写在 Machine PATH；agent 新起的 shell 能直接 `gh` 调用，只有改 PATH 之前就开着的旧终端不继承），但**仍未登录**（`gh auth status` 报未登录，也没有 `GH_TOKEN` / `GITHUB_TOKEN`）；连接器够用时不要依赖它，确实要用先 `gh auth login`。
- 连接器同样能写（`actions_run_trigger` 触发/重跑、`create_pull_request`、`push_files`、`issue_write` 等）：写操作先跟用户确认目标与内容再执行。
