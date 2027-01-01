// The way from a plugin's C++ to its own Java class on Android, and nothing at all elsewhere. The same file is in every plugin of
// this repository that has Java, since each plugin's folder has to stand alone.
#pragma once
#include <n2plugin.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#ifdef __ANDROID__
#include <jni.h>
#endif

namespace n2bridge
{
    inline const n2_host *host = nullptr;

    inline int Fail(char *error, std::uint32_t capacity, const char *message)
    {
        std::snprintf(error, capacity, "%s", message);
        return 1;
    }

    inline void GiveBool(n2_value *result, bool value)
    {
        result->type = N2_TYPE_BOOL;
        result->as.boolean = value ? 1 : 0;
    }

    inline void GiveInt(n2_value *result, std::int64_t value)
    {
        result->type = N2_TYPE_INT;
        result->as.integer = value;
    }

#ifdef __ANDROID__
    inline jclass bridge = nullptr; // a global reference

    /// The game's thread, which the player attached to the Java machine. The activity can be another one after a while: ask each time
    inline JNIEnv *Environment(jobject &activity)
    {
        n2_platform platform;
        std::memset(&platform, 0, sizeof(platform));
        platform.struct_size = sizeof(platform);
        JNIEnv *env = nullptr;
        if (host->get_platform(host->context, &platform) != 0 || platform.kind != N2_PLATFORM_ANDROID || platform.activity == nullptr ||
            static_cast<JavaVM *>(platform.java_vm)->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) != JNI_OK)
        {
            return nullptr;
        }
        activity = static_cast<jobject>(platform.activity);
        return env;
    }

    inline bool Failed(JNIEnv *env)
    {
        if (!env->ExceptionCheck())
        {
            return false;
        }
        env->ExceptionDescribe();
        env->ExceptionClear();
        return true;
    }

    /// Java's `event(name, data)`, on whatever thread the SDK called back on
    inline void JNICALL Event(JNIEnv *env, jclass, jstring name, jstring data)
    {
        const char *what = env->GetStringUTFChars(name, nullptr);
        const char *text = what != nullptr ? env->GetStringUTFChars(data, nullptr) : nullptr;
        if (text != nullptr)
        {
            host->post_event(host->context, what, text, static_cast<std::uint32_t>(std::strlen(text)));
            env->ReleaseStringUTFChars(data, text);
        }
        if (what != nullptr)
        {
            env->ReleaseStringUTFChars(name, what);
        }
    }

    /// FindClass on this thread knows only Android's classes: the app's come from its class loader
    inline bool Find(const char *className)
    {
        jobject activity = nullptr;
        JNIEnv *env = Environment(activity);
        if (env == nullptr || env->PushLocalFrame(16) != 0)
        {
            return false;
        }
        const jmethodID getLoader = env->GetMethodID(env->FindClass("java/lang/Class"), "getClassLoader", "()Ljava/lang/ClassLoader;");
        const jobject loader = env->CallObjectMethod(env->GetObjectClass(activity), getLoader);
        const jmethodID load = env->GetMethodID(env->FindClass("java/lang/ClassLoader"), "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
        const auto found = static_cast<jclass>(env->CallObjectMethod(loader, load, env->NewStringUTF(className)));
        const JNINativeMethod natives[] = {{"event", "(Ljava/lang/String;Ljava/lang/String;)V", reinterpret_cast<void *>(&Event)}};
        const bool good = !Failed(env) && env->RegisterNatives(found, natives, 1) == JNI_OK && !Failed(env);
        if (good)
        {
            bridge = static_cast<jclass>(env->NewGlobalRef(found));
        }
        env->PopLocalFrame(nullptr);
        return good;
    }

    /// A static method of the Java class that takes the activity and gives a whole number (-1 when it could not be called)
    inline int Call(const char *method)
    {
        jobject activity = nullptr;
        JNIEnv *env = Environment(activity);
        const jmethodID id = env != nullptr ? env->GetStaticMethodID(bridge, method, "(Landroid/app/Activity;)I") : nullptr;
        if (id == nullptr)
        {
            if (env != nullptr)
            {
                Failed(env);
            }
            return -1;
        }
        const jint answer = env->CallStaticIntMethod(bridge, id, activity);
        return Failed(env) ? -1 : answer;
    }

    /// The same for a method that takes a text besides
    inline int Call(const char *method, const char *text)
    {
        jobject activity = nullptr;
        JNIEnv *env = Environment(activity);
        const jmethodID id = env != nullptr ? env->GetStaticMethodID(bridge, method, "(Landroid/app/Activity;Ljava/lang/String;)I") : nullptr;
        if (id == nullptr)
        {
            if (env != nullptr)
            {
                Failed(env);
            }
            return -1;
        }
        const jstring given = env->NewStringUTF(text);
        const jint answer = env->CallStaticIntMethod(bridge, id, activity, given);
        env->DeleteLocalRef(given);
        return Failed(env) ? -1 : answer;
    }

    /// A static method without arguments that gives a text
    inline std::string Text(const char *method)
    {
        jobject activity = nullptr;
        JNIEnv *env = Environment(activity);
        const jmethodID id = env != nullptr ? env->GetStaticMethodID(bridge, method, "()Ljava/lang/String;") : nullptr;
        std::string out;
        const auto text = id != nullptr ? static_cast<jstring>(env->CallStaticObjectMethod(bridge, id)) : nullptr;
        if (env != nullptr && !Failed(env) && text != nullptr)
        {
            if (const char *bytes = env->GetStringUTFChars(text, nullptr))
            {
                out = bytes;
                env->ReleaseStringUTFChars(text, bytes);
            }
            env->DeleteLocalRef(text);
        }
        return out;
    }
#else
    // Every other platform: a stub whose functions are there and answer "no"
    inline bool Find(const char *) { return true; }
    inline int Call(const char *) { return -1; }
    inline int Call(const char *, const char *) { return -1; }
    inline std::string Text(const char *) { return {}; }
#endif

    /// The first thing the entry function does. 0, or non-zero with `error` filled in
    inline int Begin(const n2_host *given, const char *className, char *error, std::uint32_t capacity)
    {
        constexpr std::uint64_t needed = N2_FEATURE_SETTINGS | N2_FEATURE_POST_EVENT | N2_FEATURE_PLATFORM;
        if (given->struct_size < offsetof(n2_host, engine_features) + sizeof(given->engine_features) || (given->engine_features & needed) != needed)
        {
            return Fail(error, capacity, "the engine is older than this plugin");
        }
        host = given;
        return Find(className) ? 0 : Fail(error, capacity, "the app does not have this plugin's Java class");
    }

    inline std::string Setting(const char *key)
    {
        const char *value = host->get_setting(host->context, key);
        return value != nullptr ? value : "";
    }
}
