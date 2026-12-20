// SPDX-FileCopyrightText: 2026 Cboard contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later

package com.cboard.ime.engine

/**
 * librime 的通知回调。消息类型：
 *  - `schema`：方案载入，值为「方案 id/方案名」；
 *  - `option`：选项变化，值为 `ascii_mode` 或 `!ascii_mode` 这类形式；
 *  - `deploy`：部署进度，sessionId 为 0，值为 `start` / `success` / `failure`。
 *
 * 回调可能来自部署线程，不在引擎专用线程上，实现里不要直接调用 librime 接口。
 */
fun interface RimeNotificationListener {
    fun onNotification(sessionId: Long, type: String, value: String)
}

/** 一个候选词；comment 是方案给出的注释（拼音、辅码等），没有则为空串。 */
data class RimeCandidate(val text: String, val comment: String)

/**
 * 会话上下文：预编辑串与当前页候选。
 *
 * candidates 只含当前页；翻页用 [RimeNative.nativeChangePage]，高亮项是页内下标。
 */
data class RimeContext(
    val preedit: String,
    val cursorPos: Int,
    val selStart: Int,
    val selEnd: Int,
    val commitTextPreview: String,
    val candidates: List<RimeCandidate>,
    val pageSize: Int,
    val pageNo: Int,
    val isLastPage: Boolean,
    val highlightedIndex: Int,
    val selectKeys: String,
    val selectLabels: List<String>,
)

/** 会话状态：当前方案与各开关。 */
data class RimeStatus(
    val schemaId: String,
    val schemaName: String,
    val isDisabled: Boolean,
    val isComposing: Boolean,
    val isAsciiMode: Boolean,
    val isFullShape: Boolean,
    val isSimplified: Boolean,
    val isTraditional: Boolean,
    val isAsciiPunct: Boolean,
)

/** 方案列表里的一项。 */
data class RimeSchema(val schemaId: String, val name: String)
