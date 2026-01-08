#include "android_audio_backend.h"
#include <jni.h>

using namespace audio;
using namespace audio::platform;

static AudioEngine* g_engine = nullptr;
static AndroidAudioBackend* g_backend = nullptr;

extern "C" {

JNIEXPORT jboolean JNICALL
Java_com_audioengine_AudioEngineJNI_nativeInit(
    JNIEnv* env,
    jobject thiz,
    jint sample_rate,
    jint buffer_size,
    jint input_channels,
    jint output_channels
) {
    if (g_engine || g_backend) {
        return JNI_FALSE;
    }

    g_engine = new AudioEngine();
    g_backend = new AndroidAudioBackend();

    AudioConfig config;
    config.sample_rate = sample_rate;
    config.buffer_size = buffer_size;
    config.input_channels = input_channels;
    config.output_channels = output_channels;

    if (!g_engine->initialize(config)) {
        delete g_engine;
        delete g_backend;
        g_engine = nullptr;
        g_backend = nullptr;
        return JNI_FALSE;
    }

    if (!g_backend->initialize(g_engine, config)) {
        delete g_engine;
        delete g_backend;
        g_engine = nullptr;
        g_backend = nullptr;
        return JNI_FALSE;
    }

    return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL
Java_com_audioengine_AudioEngineJNI_nativeStart(JNIEnv* env, jobject thiz) {
    if (!g_engine || !g_backend) {
        return JNI_FALSE;
    }

    if (!g_engine->start()) {
        return JNI_FALSE;
    }

    if (!g_backend->start()) {
        g_engine->stop();
        return JNI_FALSE;
    }

    return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL
Java_com_audioengine_AudioEngineJNI_nativeStop(JNIEnv* env, jobject thiz) {
    if (!g_engine || !g_backend) {
        return JNI_FALSE;
    }

    g_backend->stop();
    g_engine->stop();

    return JNI_TRUE;
}

JNIEXPORT void JNICALL
Java_com_audioengine_AudioEngineJNI_nativeShutdown(JNIEnv* env, jobject thiz) {
    if (g_backend) {
        g_backend->shutdown();
        delete g_backend;
        g_backend = nullptr;
    }

    if (g_engine) {
        g_engine->shutdown();
        delete g_engine;
        g_engine = nullptr;
    }
}

JNIEXPORT jdoubleArray JNICALL
Java_com_audioengine_AudioEngineJNI_nativeGetLatencyMetrics(JNIEnv* env, jobject thiz) {
    if (!g_engine) {
        return nullptr;
    }

    LatencyMetrics metrics = g_engine->getLatencyMetrics();

    jdoubleArray result = env->NewDoubleArray(5);
    if (result) {
        jdouble values[5] = {
            metrics.input_latency_ms,
            metrics.output_latency_ms,
            metrics.total_latency_ms,
            metrics.callback_jitter_ms,
            metrics.cpu_load
        };
        env->SetDoubleArrayRegion(result, 0, 5, values);
    }

    return result;
}

}
