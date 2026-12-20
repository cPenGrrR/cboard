// SPDX-FileCopyrightText: 2026 Cboard contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later

package com.cboard.ime.engine

/** librime + librime-lua 的 JNI 桥；完整会话接口在 M1 后续步骤补齐。 */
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
}
