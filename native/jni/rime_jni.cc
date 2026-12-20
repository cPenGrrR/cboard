// SPDX-FileCopyrightText: 2026 Cboard contributors
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include <jni.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#include <rime/dict/vocabulary.h>
#include <rime_api.h>

// librime 1.19.0 只给了 Code::kIndexCodeMaxLength 的类内初始化，没有类外定义。
// -O0（Debug）下 std::min 按引用取用它会 odr-use，链接时缺符号；Release 因常量折叠
// 不会暴露。升级 librime 后若上游补了定义，需要删掉这一段。
namespace rime {
const size_t Code::kIndexCodeMaxLength;
}  // namespace rime

// librime 会话接口的 JNI 桥。约定：
//  1. 所有函数都必须在引擎专用线程上调用（librime 的会话与部署不是线程安全的），
//     只有通知回调会在部署线程上触发。
//  2. 字符串在边界上按标准 UTF-8 转换：JNI 的 Modified UTF-8 对代理对与四字节序列
//     的处理与 librime 不一致，Emoji 候选会坏掉，所以两侧都自行转码。
//  3. 返回对象只用构造函数与 getter 填充，不修改任何 static final 字段。

namespace {

constexpr char kCandidateClass[] = "com/cboard/ime/engine/RimeCandidate";
constexpr char kContextClass[] = "com/cboard/ime/engine/RimeContext";
constexpr char kStatusClass[] = "com/cboard/ime/engine/RimeStatus";
constexpr char kSchemaClass[] = "com/cboard/ime/engine/RimeSchema";
constexpr char kStringClass[] = "java/lang/String";
constexpr char kArraysClass[] = "java/util/Arrays";

// 与 Kotlin 侧数据类的构造函数签名一一对应，改动时两边必须同步。
constexpr char kCandidateSignature[] = "(Ljava/lang/String;Ljava/lang/String;)V";
constexpr char kContextSignature[] =
    "(Ljava/lang/String;IIILjava/lang/String;Ljava/util/List;IIZILjava/lang/String;"
    "Ljava/util/List;)V";
constexpr char kStatusSignature[] = "(Ljava/lang/String;Ljava/lang/String;ZZZZZZZ)V";
constexpr char kListenerMethod[] = "onNotification";
constexpr char kListenerSignature[] = "(JLjava/lang/String;Ljava/lang/String;)V";

JavaVM* g_jvm = nullptr;

struct JavaRefs {
  bool initialized = false;
  bool ready = false;
  jclass candidate = nullptr;
  jmethodID candidate_ctor = nullptr;
  jclass context = nullptr;
  jmethodID context_ctor = nullptr;
  jclass status = nullptr;
  jmethodID status_ctor = nullptr;
  jclass schema = nullptr;
  jmethodID schema_ctor = nullptr;
  jclass string = nullptr;
};

JavaRefs g_refs;
std::mutex g_refs_mutex;

jobject g_listener = nullptr;  // 全局引用
jmethodID g_listener_method = nullptr;
std::mutex g_listener_mutex;

#define CBOARD_API(name) (api != nullptr && RIME_API_AVAILABLE(api, name))

const RimeApi* Api() {
  return rime_get_api();
}

void AppendUtf8(uint32_t code_point, std::string* out) {
  if (code_point < 0x80) {
    out->push_back(static_cast<char>(code_point));
  } else if (code_point < 0x800) {
    out->push_back(static_cast<char>(0xC0 | (code_point >> 6)));
    out->push_back(static_cast<char>(0x80 | (code_point & 0x3F)));
  } else if (code_point < 0x10000) {
    out->push_back(static_cast<char>(0xE0 | (code_point >> 12)));
    out->push_back(static_cast<char>(0x80 | ((code_point >> 6) & 0x3F)));
    out->push_back(static_cast<char>(0x80 | (code_point & 0x3F)));
  } else {
    out->push_back(static_cast<char>(0xF0 | (code_point >> 18)));
    out->push_back(static_cast<char>(0x80 | ((code_point >> 12) & 0x3F)));
    out->push_back(static_cast<char>(0x80 | ((code_point >> 6) & 0x3F)));
    out->push_back(static_cast<char>(0x80 | (code_point & 0x3F)));
  }
}

// GetStringUTFChars 返回的是 Modified UTF-8（代理对会被编成 6 字节），librime 只认
// 标准 UTF-8，因此从 UTF-16 自行转码。
bool Utf8FromJava(JNIEnv* env, jstring value, std::string* out) {
  out->clear();
  if (value == nullptr) {
    return false;
  }
  const jsize length = env->GetStringLength(value);
  const jchar* chars = env->GetStringChars(value, nullptr);
  if (chars == nullptr) {
    return false;
  }
  out->reserve(static_cast<size_t>(length) * 3);
  for (jsize i = 0; i < length; ++i) {
    uint32_t code_point = chars[i];
    if (code_point >= 0xD800 && code_point <= 0xDBFF && i + 1 < length &&
        chars[i + 1] >= 0xDC00 && chars[i + 1] <= 0xDFFF) {
      code_point =
          0x10000 + ((code_point - 0xD800) << 10) + (chars[i + 1] - 0xDC00);
      ++i;
    } else if (code_point >= 0xD800 && code_point <= 0xDFFF) {
      code_point = 0xFFFD;  // 孤立的代理项
    }
    AppendUtf8(code_point, out);
  }
  env->ReleaseStringChars(value, chars);
  return true;
}

// NewStringUTF 按 Modified UTF-8 解码，四字节序列（Emoji）不可靠，因此自行解码成
// UTF-16；非法字节序列一律替换成 U+FFFD。
jstring JavaFromUtf8(JNIEnv* env, const char* data, size_t length) {
  if (data == nullptr) {
    return nullptr;
  }
  if (length == 0) {
    // 空 vector 的 data() 可能是空指针，而 NewString 收到空指针会返回 null，
    // 传给 Kotlin 的非空参数就会抛异常。
    static const jchar kEmpty[1] = {0};
    return env->NewString(kEmpty, 0);
  }
  std::vector<jchar> utf16;
  utf16.reserve(length);
  size_t i = 0;
  while (i < length) {
    const unsigned char lead = static_cast<unsigned char>(data[i]);
    uint32_t code_point = 0;
    size_t extra = 0;
    if (lead < 0x80) {
      code_point = lead;
    } else if ((lead & 0xE0) == 0xC0) {
      code_point = lead & 0x1Fu;
      extra = 1;
    } else if ((lead & 0xF0) == 0xE0) {
      code_point = lead & 0x0Fu;
      extra = 2;
    } else if ((lead & 0xF8) == 0xF0) {
      code_point = lead & 0x07u;
      extra = 3;
    }
    bool valid = (i + extra < length);
    for (size_t k = 1; valid && k <= extra; ++k) {
      const unsigned char continuation = static_cast<unsigned char>(data[i + k]);
      if ((continuation & 0xC0) != 0x80) {
        valid = false;
        break;
      }
      code_point = (code_point << 6) | (continuation & 0x3Fu);
    }
    if (valid && (code_point > 0x10FFFF ||
                  (code_point >= 0xD800 && code_point <= 0xDFFF))) {
      valid = false;
    }
    if (valid) {
      i += extra + 1;
    } else {
      code_point = 0xFFFD;
      i += 1;
    }
    if (code_point >= 0x10000) {
      code_point -= 0x10000;
      utf16.push_back(static_cast<jchar>(0xD800 + (code_point >> 10)));
      utf16.push_back(static_cast<jchar>(0xDC00 + (code_point & 0x3FF)));
    } else {
      utf16.push_back(static_cast<jchar>(code_point));
    }
  }
  return env->NewString(utf16.data(), static_cast<jsize>(utf16.size()));
}

jstring JavaFromUtf8(JNIEnv* env, const char* text) {
  return JavaFromUtf8(env, text, text != nullptr ? std::strlen(text) : 0);
}

// 空指针一律变成空串：Kotlin 侧对应字段声明为非空。
jstring JavaStringOrEmpty(JNIEnv* env, const char* text) {
  if (text == nullptr) {
    static const jchar kEmpty[1] = {0};
    return env->NewString(kEmpty, 0);
  }
  return JavaFromUtf8(env, text, std::strlen(text));
}

jclass GlobalClass(JNIEnv* env, const char* name) {
  jclass local = env->FindClass(name);
  if (local == nullptr) {
    env->ExceptionClear();
    return nullptr;
  }
  jclass global = static_cast<jclass>(env->NewGlobalRef(local));
  env->DeleteLocalRef(local);
  return global;
}

// 类引用在第一次需要时惰性解析：JNI_OnLoad 里没有应用类加载器，FindClass 会失败。
bool EnsureJavaRefs(JNIEnv* env) {
  std::lock_guard<std::mutex> lock(g_refs_mutex);
  if (g_refs.initialized) {
    return g_refs.ready;
  }
  g_refs.initialized = true;
  g_refs.candidate = GlobalClass(env, kCandidateClass);
  g_refs.context = GlobalClass(env, kContextClass);
  g_refs.status = GlobalClass(env, kStatusClass);
  g_refs.schema = GlobalClass(env, kSchemaClass);
  g_refs.string = GlobalClass(env, kStringClass);
  if (g_refs.candidate == nullptr || g_refs.context == nullptr ||
      g_refs.status == nullptr || g_refs.schema == nullptr ||
      g_refs.string == nullptr) {
    return false;
  }
  g_refs.candidate_ctor =
      env->GetMethodID(g_refs.candidate, "<init>", kCandidateSignature);
  g_refs.context_ctor =
      env->GetMethodID(g_refs.context, "<init>", kContextSignature);
  g_refs.status_ctor =
      env->GetMethodID(g_refs.status, "<init>", kStatusSignature);
  g_refs.schema_ctor =
      env->GetMethodID(g_refs.schema, "<init>", kCandidateSignature);
  if (g_refs.candidate_ctor == nullptr || g_refs.context_ctor == nullptr ||
      g_refs.status_ctor == nullptr || g_refs.schema_ctor == nullptr) {
    env->ExceptionClear();
    return false;
  }
  g_refs.ready = true;
  return true;
}

// 数组转成 java.util.List（Arrays.asList），Kotlin 侧字段声明为 List。
jobject JavaListFromArray(JNIEnv* env, jobjectArray array) {
  jclass arrays_class = env->FindClass(kArraysClass);
  if (arrays_class == nullptr) {
    env->ExceptionClear();
    return nullptr;
  }
  jmethodID as_list = env->GetStaticMethodID(
      arrays_class, "asList", "([Ljava/lang/Object;)Ljava/util/List;");
  if (as_list == nullptr) {
    env->ExceptionClear();
    env->DeleteLocalRef(arrays_class);
    return nullptr;
  }
  jobject list = env->CallStaticObjectMethod(arrays_class, as_list, array);
  env->DeleteLocalRef(arrays_class);
  if (env->ExceptionCheck()) {
    env->ExceptionClear();
    return nullptr;
  }
  return list;
}

void ClearListener(JNIEnv* env) {
  jobject previous = nullptr;
  {
    std::lock_guard<std::mutex> lock(g_listener_mutex);
    previous = g_listener;
    g_listener = nullptr;
    g_listener_method = nullptr;
  }
  if (previous != nullptr) {
    env->DeleteGlobalRef(previous);
  }
}

// librime 的通知回调：可能来自部署线程，也可能来自调用线程。
void NotificationHandler(void*,
                         RimeSessionId session_id,
                         const char* message_type,
                         const char* message_value) {
  if (g_jvm == nullptr) {
    return;
  }
  JNIEnv* env = nullptr;
  bool attached = false;
  if (g_jvm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
    if (g_jvm->AttachCurrentThread(&env, nullptr) != JNI_OK) {
      return;
    }
    attached = true;
  }
  jobject listener = nullptr;
  jmethodID method = nullptr;
  {
    std::lock_guard<std::mutex> lock(g_listener_mutex);
    if (g_listener != nullptr && g_listener_method != nullptr) {
      listener = env->NewLocalRef(g_listener);
      method = g_listener_method;
    }
  }
  if (listener != nullptr) {
    jstring type = JavaStringOrEmpty(env, message_type);
    jstring value = JavaStringOrEmpty(env, message_value);
    env->CallVoidMethod(listener, method, static_cast<jlong>(session_id), type,
                        value);
    if (env->ExceptionCheck()) {
      env->ExceptionClear();  // 回调里的异常不能穿过 C 栈
    }
    env->DeleteLocalRef(type);
    env->DeleteLocalRef(value);
    env->DeleteLocalRef(listener);
  }
  if (attached) {
    g_jvm->DetachCurrentThread();
  }
}

}  // namespace

extern "C" {

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
  g_jvm = vm;
  return JNI_VERSION_1_6;
}

JNIEXPORT jstring JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeVersion(JNIEnv* env, jclass) {
  const RimeApi* api = Api();
  if (!CBOARD_API(get_version)) {
    return env->NewStringUTF("");
  }
  return JavaStringOrEmpty(env, api->get_version());
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeEngineAvailable(JNIEnv*, jclass) {
  return Api() != nullptr ? JNI_TRUE : JNI_FALSE;
}

// setup 会显式拉入 core/dict/gears/levers 与插件模块（静态库靠构造函数自注册），
// 因此必须在 initialize 之前调用。空串表示不提供该字段，交给 librime 取默认值。
JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeSetup(JNIEnv* env,
                                                  jclass,
                                                  jstring shared_data_dir,
                                                  jstring user_data_dir,
                                                  jstring prebuilt_data_dir,
                                                  jstring staging_dir,
                                                  jstring distribution_name,
                                                  jstring distribution_version,
                                                  jstring app_name,
                                                  jstring log_dir,
                                                  jint min_log_level) {
  const RimeApi* api = Api();
  if (!CBOARD_API(setup)) {
    return JNI_FALSE;
  }
  std::string shared;
  std::string user;
  if (!Utf8FromJava(env, shared_data_dir, &shared) ||
      !Utf8FromJava(env, user_data_dir, &user)) {
    return JNI_FALSE;
  }
  std::string prebuilt;
  std::string staging;
  std::string distribution;
  std::string version;
  std::string app;
  std::string log;
  Utf8FromJava(env, prebuilt_data_dir, &prebuilt);
  Utf8FromJava(env, staging_dir, &staging);
  Utf8FromJava(env, distribution_name, &distribution);
  Utf8FromJava(env, distribution_version, &version);
  Utf8FromJava(env, app_name, &app);
  Utf8FromJava(env, log_dir, &log);

  RIME_STRUCT(RimeTraits, traits);
  traits.shared_data_dir = shared.c_str();
  traits.user_data_dir = user.c_str();
  traits.prebuilt_data_dir = prebuilt.empty() ? nullptr : prebuilt.c_str();
  traits.staging_dir = staging.empty() ? nullptr : staging.c_str();
  traits.distribution_name =
      distribution.empty() ? nullptr : distribution.c_str();
  traits.distribution_code_name =
      distribution.empty() ? nullptr : distribution.c_str();
  traits.distribution_version = version.empty() ? nullptr : version.c_str();
  traits.app_name = app.empty() ? "rime.cboard" : app.c_str();
  // 空串表示只写 stderr，不在设备上落日志文件；传目录则写文件。
  traits.log_dir = log.c_str();
  traits.min_log_level = min_log_level;

  api->setup(&traits);  // traits 里的字符串在调用期间有效，librime 会自行拷贝
  return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeInitialize(JNIEnv*, jclass) {
  const RimeApi* api = Api();
  if (!CBOARD_API(initialize)) {
    return JNI_FALSE;
  }
  api->initialize(nullptr);  // 目录已由 setup 配好
  return JNI_TRUE;
}

JNIEXPORT void JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeFinalize(JNIEnv* env, jclass) {
  const RimeApi* api = Api();
  if (CBOARD_API(set_notification_handler)) {
    api->set_notification_handler(nullptr, nullptr);
  }
  ClearListener(env);
  if (CBOARD_API(finalize)) {
    api->finalize();
  }
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeDeployerInitialize(JNIEnv*, jclass) {
  const RimeApi* api = Api();
  if (!CBOARD_API(deployer_initialize)) {
    return JNI_FALSE;
  }
  api->deployer_initialize(nullptr);
  return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeDeploy(JNIEnv*, jclass) {
  const RimeApi* api = Api();
  if (!CBOARD_API(deploy)) {
    return JNI_FALSE;
  }
  return api->deploy() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeStartMaintenance(JNIEnv*,
                                                             jclass,
                                                             jboolean full_check) {
  const RimeApi* api = Api();
  if (!CBOARD_API(start_maintenance)) {
    return JNI_FALSE;
  }
  return api->start_maintenance(full_check) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeIsMaintenanceMode(JNIEnv*, jclass) {
  const RimeApi* api = Api();
  if (!CBOARD_API(is_maintenance_mode)) {
    return JNI_FALSE;
  }
  return api->is_maintenance_mode() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeJoinMaintenanceThread(JNIEnv*,
                                                                   jclass) {
  const RimeApi* api = Api();
  if (CBOARD_API(join_maintenance_thread)) {
    api->join_maintenance_thread();
  }
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeSyncUserData(JNIEnv*, jclass) {
  const RimeApi* api = Api();
  if (!CBOARD_API(sync_user_data)) {
    return JNI_FALSE;
  }
  return api->sync_user_data() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeSetNotificationHandler(
    JNIEnv* env, jclass, jobject listener) {
  const RimeApi* api = Api();
  jobject previous = nullptr;
  bool enabled = false;
  {
    std::lock_guard<std::mutex> lock(g_listener_mutex);
    previous = g_listener;
    g_listener = nullptr;
    g_listener_method = nullptr;
    if (listener != nullptr) {
      jclass listener_class = env->GetObjectClass(listener);
      jmethodID method =
          env->GetMethodID(listener_class, kListenerMethod, kListenerSignature);
      if (listener_class != nullptr) {
        env->DeleteLocalRef(listener_class);
      }
      if (method == nullptr) {
        env->ExceptionClear();
      } else {
        g_listener = env->NewGlobalRef(listener);
        g_listener_method = method;
        enabled = true;
      }
    }
  }
  if (previous != nullptr) {
    env->DeleteGlobalRef(previous);
  }
  if (CBOARD_API(set_notification_handler)) {
    api->set_notification_handler(enabled ? &NotificationHandler : nullptr,
                                   nullptr);
  }
}

JNIEXPORT jlong JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeCreateSession(JNIEnv*, jclass) {
  const RimeApi* api = Api();
  if (!CBOARD_API(create_session)) {
    return 0;
  }
  return static_cast<jlong>(api->create_session());
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeDestroySession(JNIEnv*,
                                                           jclass,
                                                           jlong session_id) {
  const RimeApi* api = Api();
  if (!CBOARD_API(destroy_session)) {
    return JNI_FALSE;
  }
  return api->destroy_session(static_cast<RimeSessionId>(session_id)) ? JNI_TRUE
                                                                       : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeFindSession(JNIEnv*,
                                                        jclass,
                                                        jlong session_id) {
  const RimeApi* api = Api();
  if (!CBOARD_API(find_session)) {
    return JNI_FALSE;
  }
  return api->find_session(static_cast<RimeSessionId>(session_id)) ? JNI_TRUE
                                                                    : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeCleanupAllSessions(JNIEnv*, jclass) {
  const RimeApi* api = Api();
  if (CBOARD_API(cleanup_all_sessions)) {
    api->cleanup_all_sessions();
  }
}

// keycode 是 X11 keysym，mask 是 librime 的修饰键掩码；映射在 Kotlin 侧完成。
JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeProcessKey(JNIEnv*,
                                                        jclass,
                                                        jlong session_id,
                                                        jint keycode,
                                                        jint mask) {
  const RimeApi* api = Api();
  if (!CBOARD_API(process_key)) {
    return JNI_FALSE;
  }
  return api->process_key(static_cast<RimeSessionId>(session_id), keycode, mask)
             ? JNI_TRUE
             : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeCommitComposition(JNIEnv*,
                                                               jclass,
                                                               jlong session_id) {
  const RimeApi* api = Api();
  if (!CBOARD_API(commit_composition)) {
    return JNI_FALSE;
  }
  return api->commit_composition(static_cast<RimeSessionId>(session_id))
             ? JNI_TRUE
             : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeClearComposition(JNIEnv*,
                                                             jclass,
                                                             jlong session_id) {
  const RimeApi* api = Api();
  if (CBOARD_API(clear_composition)) {
    api->clear_composition(static_cast<RimeSessionId>(session_id));
  }
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeSetInput(JNIEnv* env,
                                                     jclass,
                                                     jlong session_id,
                                                     jstring input) {
  const RimeApi* api = Api();
  if (!CBOARD_API(set_input)) {
    return JNI_FALSE;
  }
  std::string text;
  if (!Utf8FromJava(env, input, &text)) {
    return JNI_FALSE;
  }
  return api->set_input(static_cast<RimeSessionId>(session_id), text.c_str())
             ? JNI_TRUE
             : JNI_FALSE;
}

JNIEXPORT jstring JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeGetInput(JNIEnv* env,
                                                     jclass,
                                                     jlong session_id) {
  const RimeApi* api = Api();
  if (!CBOARD_API(get_input)) {
    return nullptr;
  }
  return JavaFromUtf8(
      env, api->get_input(static_cast<RimeSessionId>(session_id)));
}

JNIEXPORT jint JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeGetCaretPos(JNIEnv*,
                                                         jclass,
                                                         jlong session_id) {
  const RimeApi* api = Api();
  if (!CBOARD_API(get_caret_pos)) {
    return 0;
  }
  return static_cast<jint>(
      api->get_caret_pos(static_cast<RimeSessionId>(session_id)));
}

JNIEXPORT void JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeSetCaretPos(JNIEnv*,
                                                         jclass,
                                                         jlong session_id,
                                                         jint caret_pos) {
  const RimeApi* api = Api();
  if (CBOARD_API(set_caret_pos)) {
    api->set_caret_pos(static_cast<RimeSessionId>(session_id),
                       static_cast<size_t>(caret_pos));
  }
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeSelectCandidate(JNIEnv*,
                                                            jclass,
                                                            jlong session_id,
                                                            jint index) {
  const RimeApi* api = Api();
  if (!CBOARD_API(select_candidate)) {
    return JNI_FALSE;
  }
  return api->select_candidate(static_cast<RimeSessionId>(session_id),
                               static_cast<size_t>(index))
             ? JNI_TRUE
             : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeSelectCandidateOnCurrentPage(
    JNIEnv*, jclass, jlong session_id, jint index) {
  const RimeApi* api = Api();
  if (!CBOARD_API(select_candidate_on_current_page)) {
    return JNI_FALSE;
  }
  return api->select_candidate_on_current_page(
             static_cast<RimeSessionId>(session_id), static_cast<size_t>(index))
             ? JNI_TRUE
             : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeHighlightCandidateOnCurrentPage(
    JNIEnv*, jclass, jlong session_id, jint index) {
  const RimeApi* api = Api();
  if (!CBOARD_API(highlight_candidate_on_current_page)) {
    return JNI_FALSE;
  }
  return api->highlight_candidate_on_current_page(
             static_cast<RimeSessionId>(session_id), static_cast<size_t>(index))
             ? JNI_TRUE
             : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeDeleteCandidate(JNIEnv*,
                                                            jclass,
                                                            jlong session_id,
                                                            jint index) {
  const RimeApi* api = Api();
  if (!CBOARD_API(delete_candidate)) {
    return JNI_FALSE;
  }
  return api->delete_candidate(static_cast<RimeSessionId>(session_id),
                               static_cast<size_t>(index))
             ? JNI_TRUE
             : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeDeleteCandidateOnCurrentPage(
    JNIEnv*, jclass, jlong session_id, jint index) {
  const RimeApi* api = Api();
  if (!CBOARD_API(delete_candidate_on_current_page)) {
    return JNI_FALSE;
  }
  return api->delete_candidate_on_current_page(
             static_cast<RimeSessionId>(session_id), static_cast<size_t>(index))
             ? JNI_TRUE
             : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeChangePage(JNIEnv*,
                                                        jclass,
                                                        jlong session_id,
                                                        jboolean backward) {
  const RimeApi* api = Api();
  if (!CBOARD_API(change_page)) {
    return JNI_FALSE;
  }
  return api->change_page(static_cast<RimeSessionId>(session_id), backward)
             ? JNI_TRUE
             : JNI_FALSE;
}

// 读取并清空待上屏文本；没有待上屏文本时返回 null。
JNIEXPORT jstring JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeGetCommit(JNIEnv* env,
                                                      jclass,
                                                      jlong session_id) {
  const RimeApi* api = Api();
  if (!CBOARD_API(get_commit) || !CBOARD_API(free_commit)) {
    return nullptr;
  }
  RIME_STRUCT(RimeCommit, commit);
  if (!api->get_commit(static_cast<RimeSessionId>(session_id), &commit)) {
    return nullptr;
  }
  jstring text = JavaFromUtf8(env, commit.text);
  api->free_commit(&commit);
  return text;
}

JNIEXPORT jobject JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeGetContext(JNIEnv* env,
                                                        jclass,
                                                        jlong session_id) {
  const RimeApi* api = Api();
  if (!CBOARD_API(get_context) || !CBOARD_API(free_context) ||
      !EnsureJavaRefs(env)) {
    return nullptr;
  }
  RIME_STRUCT(RimeContext, context);
  if (!api->get_context(static_cast<RimeSessionId>(session_id), &context)) {
    return nullptr;
  }

  // 构造 Java 对象时若抛了异常，之后就不能再调 JNI（ART 会直接 abort）；
  // 失败时把异常留给调用方，只释放原生内存后返回 null。
  bool failed = false;
  jobject result = nullptr;

  const int num_candidates = context.menu.num_candidates;
  jobjectArray candidate_array = nullptr;
  if (!failed) {
    candidate_array =
        env->NewObjectArray(num_candidates, g_refs.candidate, nullptr);
    failed = (candidate_array == nullptr) || env->ExceptionCheck();
  }
  for (int i = 0; !failed && i < num_candidates; ++i) {
    const RimeCandidate& candidate = context.menu.candidates[i];
    jobject item =
        env->NewObject(g_refs.candidate, g_refs.candidate_ctor,
                       JavaStringOrEmpty(env, candidate.text),
                       JavaStringOrEmpty(env, candidate.comment));
    if (item == nullptr || env->ExceptionCheck()) {
      failed = true;
      break;
    }
    env->SetObjectArrayElement(candidate_array, i, item);
    env->DeleteLocalRef(item);
  }

  // select_labels 与 select_keys 都只有方案配了才有，按 page_size 填充。
  const int label_count =
      RIME_PROVIDED(&context, select_labels) ? context.menu.page_size : 0;
  jobjectArray label_array = nullptr;
  if (!failed) {
    label_array = env->NewObjectArray(label_count, g_refs.string, nullptr);
    failed = (label_array == nullptr) || env->ExceptionCheck();
  }
  for (int i = 0; !failed && i < label_count; ++i) {
    jstring label = JavaStringOrEmpty(env, context.select_labels[i]);
    if (label == nullptr || env->ExceptionCheck()) {
      failed = true;
      break;
    }
    env->SetObjectArrayElement(label_array, i, label);
    env->DeleteLocalRef(label);
  }

  if (!failed) {
    jobject candidates = JavaListFromArray(env, candidate_array);
    if (candidates != nullptr && !env->ExceptionCheck()) {
      jobject labels = JavaListFromArray(env, label_array);
      if (labels != nullptr && !env->ExceptionCheck()) {
        result = env->NewObject(
            g_refs.context, g_refs.context_ctor,
            JavaStringOrEmpty(env, context.composition.preedit),
            context.composition.cursor_pos, context.composition.sel_start,
            context.composition.sel_end,
            JavaStringOrEmpty(env, context.commit_text_preview), candidates,
            context.menu.page_size, context.menu.page_no,
            context.menu.is_last_page ? JNI_TRUE : JNI_FALSE,
            context.menu.highlighted_candidate_index,
            JavaStringOrEmpty(env, context.menu.select_keys), labels);
        if (result == nullptr || env->ExceptionCheck()) {
          result = nullptr;  // 异常留给调用方
        }
      }
    }
  }
  api->free_context(&context);
  return result;
}

JNIEXPORT jobject JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeGetStatus(JNIEnv* env,
                                                       jclass,
                                                       jlong session_id) {
  const RimeApi* api = Api();
  if (!CBOARD_API(get_status) || !CBOARD_API(free_status) ||
      !EnsureJavaRefs(env)) {
    return nullptr;
  }
  RIME_STRUCT(RimeStatus, status);
  if (!api->get_status(static_cast<RimeSessionId>(session_id), &status)) {
    return nullptr;
  }
  jobject result = env->NewObject(
      g_refs.status, g_refs.status_ctor,
      JavaStringOrEmpty(env, status.schema_id),
      JavaStringOrEmpty(env, status.schema_name),
      status.is_disabled ? JNI_TRUE : JNI_FALSE,
      status.is_composing ? JNI_TRUE : JNI_FALSE,
      status.is_ascii_mode ? JNI_TRUE : JNI_FALSE,
      status.is_full_shape ? JNI_TRUE : JNI_FALSE,
      status.is_simplified ? JNI_TRUE : JNI_FALSE,
      status.is_traditional ? JNI_TRUE : JNI_FALSE,
      status.is_ascii_punct ? JNI_TRUE : JNI_FALSE);
  if (result == nullptr || env->ExceptionCheck()) {
    result = nullptr;  // 异常留给调用方
  }
  api->free_status(&status);
  return result;
}

JNIEXPORT void JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeSetOption(JNIEnv* env,
                                                       jclass,
                                                       jlong session_id,
                                                       jstring option,
                                                       jboolean value) {
  const RimeApi* api = Api();
  if (!CBOARD_API(set_option)) {
    return;
  }
  std::string name;
  if (!Utf8FromJava(env, option, &name) || name.empty()) {
    return;
  }
  api->set_option(static_cast<RimeSessionId>(session_id), name.c_str(), value);
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeGetOption(JNIEnv* env,
                                                       jclass,
                                                       jlong session_id,
                                                       jstring option) {
  const RimeApi* api = Api();
  if (!CBOARD_API(get_option)) {
    return JNI_FALSE;
  }
  std::string name;
  if (!Utf8FromJava(env, option, &name) || name.empty()) {
    return JNI_FALSE;
  }
  return api->get_option(static_cast<RimeSessionId>(session_id),
                         name.c_str())
             ? JNI_TRUE
             : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeSetProperty(JNIEnv* env,
                                                         jclass,
                                                         jlong session_id,
                                                         jstring property,
                                                         jstring value) {
  const RimeApi* api = Api();
  if (!CBOARD_API(set_property)) {
    return;
  }
  std::string name;
  std::string text;
  if (!Utf8FromJava(env, property, &name) || name.empty() ||
      !Utf8FromJava(env, value, &text)) {
    return;
  }
  api->set_property(static_cast<RimeSessionId>(session_id), name.c_str(),
                    text.c_str());
}

JNIEXPORT jstring JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeGetProperty(JNIEnv* env,
                                                         jclass,
                                                         jlong session_id,
                                                         jstring property) {
  const RimeApi* api = Api();
  if (!CBOARD_API(get_property)) {
    return nullptr;
  }
  std::string name;
  if (!Utf8FromJava(env, property, &name) || name.empty()) {
    return nullptr;
  }
  constexpr size_t kBufferSize = 1024;
  std::vector<char> buffer(kBufferSize, '\0');
  if (!api->get_property(static_cast<RimeSessionId>(session_id), name.c_str(),
                         buffer.data(), kBufferSize)) {
    return nullptr;
  }
  buffer[kBufferSize - 1] = '\0';  // strncpy 截断时不保证结尾
  return JavaFromUtf8(env, buffer.data());
}

// 方案列表取自 default.schema 的 schema_list；取不到时返回空数组。
JNIEXPORT jobjectArray JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeGetSchemaList(JNIEnv* env,
                                                           jclass) {
  const RimeApi* api = Api();
  if (!EnsureJavaRefs(env)) {
    return nullptr;
  }
  if (!CBOARD_API(get_schema_list) || !CBOARD_API(free_schema_list)) {
    return env->NewObjectArray(0, g_refs.schema, nullptr);
  }
  RimeSchemaList list = {};
  if (!api->get_schema_list(&list)) {
    return env->NewObjectArray(0, g_refs.schema, nullptr);
  }
  jobjectArray result =
      env->NewObjectArray(static_cast<jsize>(list.size), g_refs.schema, nullptr);
  for (size_t i = 0; result != nullptr && i < list.size; ++i) {
    jobject item = env->NewObject(
        g_refs.schema, g_refs.schema_ctor,
        JavaStringOrEmpty(env, list.list[i].schema_id),
        JavaStringOrEmpty(env, list.list[i].name));
    if (item == nullptr || env->ExceptionCheck()) {
      result = nullptr;  // 异常留给调用方，之后不再调 JNI
      break;
    }
    env->SetObjectArrayElement(result, static_cast<jsize>(i), item);
    env->DeleteLocalRef(item);
  }
  api->free_schema_list(&list);
  return result;
}

JNIEXPORT jstring JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeGetCurrentSchema(JNIEnv* env,
                                                             jclass,
                                                             jlong session_id) {
  const RimeApi* api = Api();
  if (!CBOARD_API(get_current_schema)) {
    return nullptr;
  }
  constexpr size_t kBufferSize = 256;
  std::vector<char> buffer(kBufferSize, '\0');
  if (!api->get_current_schema(static_cast<RimeSessionId>(session_id),
                               buffer.data(), kBufferSize)) {
    return nullptr;
  }
  buffer[kBufferSize - 1] = '\0';
  return JavaFromUtf8(env, buffer.data());
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeSelectSchema(JNIEnv* env,
                                                          jclass,
                                                          jlong session_id,
                                                          jstring schema_id) {
  const RimeApi* api = Api();
  if (!CBOARD_API(select_schema)) {
    return JNI_FALSE;
  }
  std::string id;
  if (!Utf8FromJava(env, schema_id, &id) || id.empty()) {
    return JNI_FALSE;
  }
  return api->select_schema(static_cast<RimeSessionId>(session_id),
                            id.c_str())
             ? JNI_TRUE
             : JNI_FALSE;
}

// 选项在方案里配的显示名（中英、简繁等开关），取不到时返回空串。
JNIEXPORT jstring JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeGetStateLabel(JNIEnv* env,
                                                           jclass,
                                                           jlong session_id,
                                                           jstring option,
                                                           jboolean state) {
  const RimeApi* api = Api();
  if (!CBOARD_API(get_state_label)) {
    return env->NewStringUTF("");
  }
  std::string name;
  if (!Utf8FromJava(env, option, &name) || name.empty()) {
    return env->NewStringUTF("");
  }
  return JavaStringOrEmpty(
      env, api->get_state_label(static_cast<RimeSessionId>(session_id),
                                name.c_str(), state));
}

JNIEXPORT jboolean JNICALL
Java_com_cboard_ime_engine_RimeNative_nativeSimulateKeySequence(JNIEnv* env,
                                                                 jclass,
                                                                 jlong session_id,
                                                                 jstring key_sequence) {
  const RimeApi* api = Api();
  if (!CBOARD_API(simulate_key_sequence)) {
    return JNI_FALSE;
  }
  std::string keys;
  if (!Utf8FromJava(env, key_sequence, &keys)) {
    return JNI_FALSE;
  }
  return api->simulate_key_sequence(static_cast<RimeSessionId>(session_id),
                                    keys.c_str())
             ? JNI_TRUE
             : JNI_FALSE;
}

}  // extern "C"
