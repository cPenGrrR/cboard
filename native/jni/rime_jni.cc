// SPDX-FileCopyrightText: 2026 Cboard contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include <jni.h>
#include <rime/dict/vocabulary.h>
#include <rime_api.h>

// librime 1.19.0 只给了 Code::kIndexCodeMaxLength 的类内初始化，没有类外定义。
// -O0（Debug）下 std::min 按引用取用它会 odr-use，链接时缺符号；Release 因常量折叠
// 不会暴露。升级 librime 后若上游补了定义，需要删掉这一段。
namespace rime {
const size_t Code::kIndexCodeMaxLength;
}  // namespace rime

// M1 spike：只验证原生库能链接并取到 librime API，
// 完整会话接口在后续里程碑补齐。
extern "C" {

JNIEXPORT jstring JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeVersion(JNIEnv* env, jclass) {
  const RimeApi* api = rime_get_api();
  if (api == nullptr || api->get_version == nullptr) {
    return env->NewStringUTF("");
  }
  return env->NewStringUTF(api->get_version());
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeEngineAvailable(JNIEnv*, jclass) {
  return rime_get_api() != nullptr ? JNI_TRUE : JNI_FALSE;
}

}  // extern "C"
