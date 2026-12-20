// SPDX-FileCopyrightText: 2026 Cboard contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later

package com.cboard.ime.engine

/**
 * librime + librime-lua 的 JNI 桥。
 *
 * 线程约定：除通知回调外，所有函数都必须在同一条引擎专用线程上调用；librime 的会话与
 * 部署不是线程安全的，按键热路径上也不要触发部署或维护。
 */
object RimeNative {
    init {
        System.loadLibrary("rime_jni")
    }

    /** librime 版本号，取不到时为空串。 */
    @JvmStatic
    external fun nativeVersion(): String

    /** 原生引擎是否可用。 */
    @JvmStatic
    external fun nativeEngineAvailable(): Boolean

    /**
     * 配置目录并加载模块，必须在 [nativeInitialize] 之前调用一次。
     *
     * @param sharedDataDir 只读方案与词库目录
     * @param userDataDir 用户数据目录（用户词库、词频）
     * @param prebuiltDataDir 预编译产物目录；空串表示用 `sharedDataDir/build`
     * @param stagingDir 部署暂存目录；空串表示用 `userDataDir/build`
     * @param logDir 日志目录；空串表示只写 stderr，不在设备上落日志文件
     * @param minLogLevel 0=INFO，1=WARNING，2=ERROR，3=FATAL
     */
    @JvmStatic
    external fun nativeSetup(
        sharedDataDir: String,
        userDataDir: String,
        prebuiltDataDir: String,
        stagingDir: String,
        distributionName: String,
        distributionVersion: String,
        appName: String,
        logDir: String,
        minLogLevel: Int,
    ): Boolean

    /** 启动引擎；[nativeSetup] 之后调用。 */
    @JvmStatic
    external fun nativeInitialize(): Boolean

    /** 停止引擎并释放资源；同时清掉通知回调。 */
    @JvmStatic
    external fun nativeFinalize()

    /** 载入部署模块；[nativeDeploy] 之前需要先调用。 */
    @JvmStatic
    external fun nativeDeployerInitialize(): Boolean

    /** 同步执行一次工作区部署；耗时较长，不要在按键路径上调用。 */
    @JvmStatic
    external fun nativeDeploy(): Boolean

    /** 在后台线程启动部署与维护；返回后用 [nativeIsMaintenanceMode] 轮询。 */
    @JvmStatic
    external fun nativeStartMaintenance(fullCheck: Boolean): Boolean

    @JvmStatic
    external fun nativeIsMaintenanceMode(): Boolean

    /** 等待后台部署线程结束。 */
    @JvmStatic
    external fun nativeJoinMaintenanceThread()

    /** 把用户词库与配置同步落盘。 */
    @JvmStatic
    external fun nativeSyncUserData(): Boolean

    /** 注册通知回调；传 null 关闭。回调在部署线程上触发。 */
    @JvmStatic
    external fun nativeSetNotificationHandler(listener: RimeNotificationListener?)

    /** 新建会话；返回 0 表示失败。 */
    @JvmStatic
    external fun nativeCreateSession(): Long

    @JvmStatic
    external fun nativeDestroySession(sessionId: Long): Boolean

    @JvmStatic
    external fun nativeFindSession(sessionId: Long): Boolean

    @JvmStatic
    external fun nativeCleanupAllSessions()

    /**
     * 送一个按键。返回 true 表示引擎已处理，false 表示宿主应用应自行处理。
     *
     * @param keycode X11 keysym
     * @param mask librime 的修饰键掩码
     */
    @JvmStatic
    external fun nativeProcessKey(sessionId: Long, keycode: Int, mask: Int): Boolean

    /** 上屏当前预编辑串；返回 true 表示有文本待上屏。 */
    @JvmStatic
    external fun nativeCommitComposition(sessionId: Long): Boolean

    @JvmStatic
    external fun nativeClearComposition(sessionId: Long)

    /** 直接设置原始输入串。 */
    @JvmStatic
    external fun nativeSetInput(sessionId: Long, input: String): Boolean

    /** 原始输入串；会话不存在时为 null。 */
    @JvmStatic
    external fun nativeGetInput(sessionId: Long): String?

    @JvmStatic
    external fun nativeGetCaretPos(sessionId: Long): Int

    @JvmStatic
    external fun nativeSetCaretPos(sessionId: Long, caretPos: Int)

    /** 选中候选（下标从整个候选列表起算）。 */
    @JvmStatic
    external fun nativeSelectCandidate(sessionId: Long, index: Int): Boolean

    /** 选中当前页的第 index 个候选。 */
    @JvmStatic
    external fun nativeSelectCandidateOnCurrentPage(sessionId: Long, index: Int): Boolean

    /** 只高亮当前页的第 index 个候选，不上屏。 */
    @JvmStatic
    external fun nativeHighlightCandidateOnCurrentPage(sessionId: Long, index: Int): Boolean

    /** 删除一个候选（不进用户词库）。 */
    @JvmStatic
    external fun nativeDeleteCandidate(sessionId: Long, index: Int): Boolean

    @JvmStatic
    external fun nativeDeleteCandidateOnCurrentPage(sessionId: Long, index: Int): Boolean

    /** 翻页。 */
    @JvmStatic
    external fun nativeChangePage(sessionId: Long, backward: Boolean): Boolean

    /** 读取并清空待上屏文本；没有时返回 null。 */
    @JvmStatic
    external fun nativeGetCommit(sessionId: Long): String?

    /** 预编辑串与当前页候选。 */
    @JvmStatic
    external fun nativeGetContext(sessionId: Long): RimeContext?

    /** 当前方案与各开关状态。 */
    @JvmStatic
    external fun nativeGetStatus(sessionId: Long): RimeStatus?

    @JvmStatic
    external fun nativeSetOption(sessionId: Long, option: String, value: Boolean)

    @JvmStatic
    external fun nativeGetOption(sessionId: Long, option: String): Boolean

    @JvmStatic
    external fun nativeSetProperty(sessionId: Long, property: String, value: String)

    @JvmStatic
    external fun nativeGetProperty(sessionId: Long, property: String): String?

    /** 方案列表；取不到时为空数组。 */
    @JvmStatic
    external fun nativeGetSchemaList(): Array<RimeSchema>?

    @JvmStatic
    external fun nativeGetCurrentSchema(sessionId: Long): String?

    @JvmStatic
    external fun nativeSelectSchema(sessionId: Long, schemaId: String): Boolean

    /** 选项在方案里配置的显示名；取不到时为空串。 */
    @JvmStatic
    external fun nativeGetStateLabel(sessionId: Long, option: String, state: Boolean): String

    /** 按 librime 的按键序列语法送一串按键，供测试使用。 */
    @JvmStatic
    external fun nativeSimulateKeySequence(sessionId: Long, keySequence: String): Boolean
}
