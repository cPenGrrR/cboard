// SPDX-FileCopyrightText: 2026 Cboard contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later

package com.cboard.ime.engine

import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import java.io.File
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith

/**
 * 在设备上跑通 JNI 会话接口：后台部署最小方案 → 启动引擎 → 建会话 → 送按键 → 取候选 → 上屏。
 *
 * 用的是测试自带的几个词，不依赖 rime-ice；目的是在接全量数据之前先验证桥接层本身。
 */
@RunWith(AndroidJUnit4::class)
class RimeSessionTest {

    @Test
    fun librimeLoads() {
        assertTrue(RimeNative.nativeEngineAvailable())
        assertTrue("librime 版本号为空", RimeNative.nativeVersion().isNotEmpty())
    }

    @Test
    fun sessionCommitsCandidate() {
        val context = InstrumentationRegistry.getInstrumentation().targetContext
        val root = File(context.filesDir, "rime-test")
        root.deleteRecursively()
        val shared = File(root, "shared")
        val user = File(root, "user")
        writeSharedData(shared)

        // 部署在后台线程进行，通知回调也从那条线程上来。
        val notifications = mutableListOf<String>()
        RimeNative.nativeSetNotificationHandler { _, type, value ->
            notifications += "$type/$value"
        }

        assertTrue(
            RimeNative.nativeSetup(
                shared.absolutePath,
                user.absolutePath,
                "",
                "",
                "Cboard",
                "1.0",
                "rime.cboard.test",
                "",
                2,
            )
        )
        assertTrue("部署没有启动", RimeNative.nativeStartMaintenance(true))
        RimeNative.nativeJoinMaintenanceThread()
        assertFalse("部署线程没有结束", RimeNative.nativeIsMaintenanceMode())
        assertTrue("没有收到部署开始通知：$notifications", notifications.contains("deploy/start"))
        assertTrue("部署失败：$notifications", notifications.contains("deploy/success"))

        assertTrue(RimeNative.nativeInitialize())
        val session = RimeNative.nativeCreateSession()
        assertTrue("会话创建失败", session != 0L)
        try {
            val status = RimeNative.nativeGetStatus(session)
            assertNotNull("取不到会话状态", status)
            assertEquals("cboard_test", status!!.schemaId)

            // 字母的 X11 keysym 就是 ASCII 码，修饰键掩码为 0。
            for (key in "nihao") {
                assertTrue("按键 $key 未被引擎处理", RimeNative.nativeProcessKey(session, key.code, 0))
            }
            assertEquals("nihao", RimeNative.nativeGetInput(session))

            val rimeContext = RimeNative.nativeGetContext(session)
            assertNotNull("取不到上下文", rimeContext)
            val candidates = rimeContext!!.candidates
            assertTrue("候选为空", candidates.isNotEmpty())
            val index = candidates.indexOfFirst { it.text == "你好" }
            assertTrue("候选里没有「你好」：$candidates", index >= 0)

            assertTrue(RimeNative.nativeSelectCandidateOnCurrentPage(session, index))
            assertEquals("你好", RimeNative.nativeGetCommit(session))
            assertNull("上屏文本应当只读一次", RimeNative.nativeGetCommit(session))

            // 清空预编辑后再送一串按键，确认按键序列接口也通。
            assertTrue(RimeNative.nativeSimulateKeySequence(session, "ni"))
            assertEquals("ni", RimeNative.nativeGetInput(session))

            RimeNative.nativeClearComposition(session)
            assertTrue("清空后输入串应为空", RimeNative.nativeGetInput(session).isNullOrEmpty())
            assertTrue("清空后不应有候选", RimeNative.nativeGetContext(session)?.candidates.isNullOrEmpty())
        } finally {
            RimeNative.nativeDestroySession(session)
            RimeNative.nativeFinalize()
        }
    }

    private fun writeSharedData(shared: File) {
        shared.mkdirs()
        File(shared, "default.yaml").writeText(DEFAULT_YAML)
        File(shared, "cboard_test.schema.yaml").writeText(SCHEMA_YAML)
        File(shared, "cboard_test.dict.yaml").writeText(DICT_YAML)
    }

    private companion object {
        val DEFAULT_YAML = """
            schema_list:
              - schema: cboard_test
        """.trimIndent()

        // 不引用任何预设配置（默认预设来自 rime-data），只用表转换器。
        val SCHEMA_YAML = """
            schema:
              schema_id: cboard_test
              name: Cboard 测试
              version: "1.0"

            engine:
              processors:
                - ascii_composer
                - speller
                - selector
                - navigator
                - express_editor
              segmentors:
                - ascii_segmentor
                - abc_segmentor
                - fallback_segmentor
              translators:
                - table_translator

            speller:
              alphabet: zyxwvutsrqponmlkjihgfedcba
              delimiter: " '"

            translator:
              dictionary: cboard_test
              enable_user_dict: false
        """.trimIndent()

        val DICT_YAML = buildString {
            appendLine("# Cboard 仪器化测试用的最小词库")
            appendLine("---")
            appendLine("name: cboard_test")
            appendLine("version: \"1.0\"")
            appendLine("sort: by_weight")
            appendLine("...")
            appendLine()
            appendLine("你\tni\t100")
            appendLine("好\thao\t100")
            appendLine("你好\tni hao\t1000")
        }
    }
}
