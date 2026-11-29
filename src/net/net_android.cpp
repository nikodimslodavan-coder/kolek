#include "net/net.h"

#ifdef KOLEK_ANDROID

#include <SDL_system.h>
#include <jni.h>

#include <mutex>
#include <string>
#include <vector>

namespace kolek {
namespace {

std::mutex g_mutex;
std::vector<NetEvent> g_events;

void pushEvent(int type, const std::string& endpoint, const std::string& data)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    NetEvent ev;
    ev.type = type;
    ev.endpoint = endpoint;
    ev.data = data;
    g_events.push_back(std::move(ev));
}

void clearException(JNIEnv* env)
{
    if (env->ExceptionCheck()) {
        env->ExceptionDescribe();
        env->ExceptionClear();
        pushEvent(NET_EV_ERROR, "", "ОШИБКА JAVA-МОСТА");
    }
}

jclass bridgeClass(JNIEnv* env)
{
    jclass cls = env->FindClass("com/kolek/diamond/NearbyBridge");
    if (!cls) clearException(env);
    return cls;
}

} // namespace

bool netSupported() { return true; }

bool netHasPermissions()
{
    JNIEnv* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    if (!env) return false;
    jclass cls = bridgeClass(env);
    if (!cls) return false;
    jmethodID mid = env->GetStaticMethodID(cls, "hasPermissions", "()Z");
    if (!mid) { clearException(env); env->DeleteLocalRef(cls); return false; }
    jboolean ok = env->CallStaticBooleanMethod(cls, mid);
    clearException(env);
    env->DeleteLocalRef(cls);
    return ok == JNI_TRUE;
}

void netRequestPermissions()
{
    JNIEnv* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    if (!env) return;
    jclass cls = bridgeClass(env);
    if (!cls) return;
    jmethodID mid = env->GetStaticMethodID(cls, "requestPermissions", "()V");
    if (mid) env->CallStaticVoidMethod(cls, mid);
    clearException(env);
    env->DeleteLocalRef(cls);
}

void netStartHost(const std::string& localName)
{
    JNIEnv* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    if (!env) return;
    jclass cls = bridgeClass(env);
    if (!cls) return;
    jmethodID mid = env->GetStaticMethodID(
        cls, "startHosting", "(Ljava/lang/String;)V");
    if (mid) {
        jstring name = env->NewStringUTF(localName.c_str());
        env->CallStaticVoidMethod(cls, mid, name);
        if (name) env->DeleteLocalRef(name);
    }
    clearException(env);
    env->DeleteLocalRef(cls);
}

void netStartDiscovery()
{
    JNIEnv* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    if (!env) return;
    jclass cls = bridgeClass(env);
    if (!cls) return;
    jmethodID mid = env->GetStaticMethodID(cls, "startDiscovery", "()V");
    if (mid) env->CallStaticVoidMethod(cls, mid);
    clearException(env);
    env->DeleteLocalRef(cls);
}

void netStopAdvertising()
{
    JNIEnv* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    if (!env) return;
    jclass cls = bridgeClass(env);
    if (!cls) return;
    jmethodID mid = env->GetStaticMethodID(cls, "stopAdvertising", "()V");
    if (mid) env->CallStaticVoidMethod(cls, mid);
    clearException(env);
    env->DeleteLocalRef(cls);
}

void netStopDiscovery()
{
    JNIEnv* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    if (!env) return;
    jclass cls = bridgeClass(env);
    if (!cls) return;
    jmethodID mid = env->GetStaticMethodID(cls, "stopDiscovery", "()V");
    if (mid) env->CallStaticVoidMethod(cls, mid);
    clearException(env);
    env->DeleteLocalRef(cls);
}

void netStop()
{
    JNIEnv* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    if (env) {
        jclass cls = bridgeClass(env);
        if (cls) {
            jmethodID mid = env->GetStaticMethodID(cls, "stopAll", "()V");
            if (mid) env->CallStaticVoidMethod(cls, mid);
            clearException(env);
            env->DeleteLocalRef(cls);
        }
    }
    std::lock_guard<std::mutex> lock(g_mutex);
    g_events.clear();
}

void netConnect(const std::string& endpoint)
{
    JNIEnv* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    if (!env) return;
    jclass cls = bridgeClass(env);
    if (!cls) return;
    jmethodID mid = env->GetStaticMethodID(
        cls, "connect", "(Ljava/lang/String;)V");
    if (mid) {
        jstring id = env->NewStringUTF(endpoint.c_str());
        env->CallStaticVoidMethod(cls, mid, id);
        if (id) env->DeleteLocalRef(id);
    }
    clearException(env);
    env->DeleteLocalRef(cls);
}

void netDisconnect(const std::string& endpoint)
{
    JNIEnv* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    if (!env) return;
    jclass cls = bridgeClass(env);
    if (!cls) return;
    jmethodID mid = env->GetStaticMethodID(
        cls, "disconnect", "(Ljava/lang/String;)V");
    if (mid) {
        jstring id = env->NewStringUTF(endpoint.c_str());
        env->CallStaticVoidMethod(cls, mid, id);
        if (id) env->DeleteLocalRef(id);
    }
    clearException(env);
    env->DeleteLocalRef(cls);
}

void netSend(const std::string& endpoint, const std::string& data)
{
    JNIEnv* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    if (!env) return;
    jclass cls = bridgeClass(env);
    if (!cls) return;
    jmethodID mid = env->GetStaticMethodID(
        cls, "sendTo", "(Ljava/lang/String;[B)V");
    if (mid) {
        jstring id = env->NewStringUTF(endpoint.c_str());
        jbyteArray bytes = env->NewByteArray(static_cast<jsize>(data.size()));
        if (bytes) {
            env->SetByteArrayRegion(bytes, 0, static_cast<jsize>(data.size()),
                                    reinterpret_cast<const jbyte*>(data.data()));
            env->CallStaticVoidMethod(cls, mid, id, bytes);
            env->DeleteLocalRef(bytes);
        }
        if (id) env->DeleteLocalRef(id);
    }
    clearException(env);
    env->DeleteLocalRef(cls);
}

void netSendAll(const std::string& data)
{
    JNIEnv* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    if (!env) return;
    jclass cls = bridgeClass(env);
    if (!cls) return;
    jmethodID mid = env->GetStaticMethodID(cls, "sendAll", "([B)V");
    if (mid) {
        jbyteArray bytes = env->NewByteArray(static_cast<jsize>(data.size()));
        if (bytes) {
            env->SetByteArrayRegion(bytes, 0, static_cast<jsize>(data.size()),
                                    reinterpret_cast<const jbyte*>(data.data()));
            env->CallStaticVoidMethod(cls, mid, bytes);
            env->DeleteLocalRef(bytes);
        }
    }
    clearException(env);
    env->DeleteLocalRef(cls);
}

std::vector<NetEvent> netPoll()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    std::vector<NetEvent> out;
    out.swap(g_events);
    return out;
}

} // namespace kolek

extern "C" JNIEXPORT void JNICALL
Java_com_kolek_diamond_NearbyBridge_nativeEvent(
    JNIEnv* env, jclass, jint type, jstring endpoint, jbyteArray data)
{
    std::string ep;
    if (endpoint) {
        const char* chars = env->GetStringUTFChars(endpoint, nullptr);
        if (chars) {
            ep = chars;
            env->ReleaseStringUTFChars(endpoint, chars);
        }
    }
    std::string payload;
    if (data) {
        jsize len = env->GetArrayLength(data);
        payload.resize(static_cast<size_t>(len));
        if (len > 0) {
            env->GetByteArrayRegion(data, 0, len,
                                    reinterpret_cast<jbyte*>(&payload[0]));
        }
    }
    kolek::pushEvent(static_cast<int>(type), ep, payload);
}

#endif // KOLEK_ANDROID
