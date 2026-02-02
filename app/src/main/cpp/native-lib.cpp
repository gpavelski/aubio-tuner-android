#include <jni.h>
#include "AudioEngine.h"
#include <android/asset_manager_jni.h>

static AudioEngine gEngine;

static AubioSettings fromJavaSettings(JNIEnv* env, jobject obj) {
    AubioSettings s;
    jclass cls = env->GetObjectClass(obj);

    auto getInt = [&](const char* name) {
        jfieldID id = env->GetFieldID(cls, name, "I");
        return env->GetIntField(obj, id);
    };

    auto getFloat = [&](const char* name) {
        jfieldID id = env->GetFieldID(cls, name, "F");
        return env->GetFloatField(obj, id);
    };

    auto getString = [&](const char* name) {
        jfieldID id = env->GetFieldID(cls, name, "Ljava/lang/String;");
        jstring str = (jstring)env->GetObjectField(obj, id);
        const char* c = env->GetStringUTFChars(str, nullptr);
        std::string out(c);
        env->ReleaseStringUTFChars(str, c);
        return out;
    };

    s.mode       = getString("mode");
    s.bufferSize = getInt("bufferSize");
    s.hopSize    = getInt("hopSize");
    s.silenceDb  = getFloat("silenceDb");
    s.tolerance  = getFloat("tolerance");

    return s;
}

extern "C" {

// start(sampleRate, settings)
JNIEXPORT void JNICALL
Java_com_example_aubio_1tuner_audio_NativeAudioEngine_start(
        JNIEnv* env, jobject,
        jint sampleRate,
        jobject settingsObj) {

    AubioSettings settings = fromJavaSettings(env, settingsObj);
    gEngine.startMic(sampleRate, settings);
}

// stop()
JNIEXPORT void JNICALL
Java_com_example_aubio_1tuner_audio_NativeAudioEngine_stop(
        JNIEnv*, jobject) {
    gEngine.stop();
}

// getFrequency()
JNIEXPORT jfloat JNICALL
Java_com_example_aubio_1tuner_audio_NativeAudioEngine_getFrequency(
        JNIEnv*, jobject) {
    return gEngine.getFrequency();
}

// processWav()
JNIEXPORT void JNICALL
Java_com_example_aubio_1tuner_audio_NativeAudioEngine_processWav(
        JNIEnv* env, jobject,
        jobject assetManager,
        jstring filename) {

    const char* name = env->GetStringUTFChars(filename, nullptr);
    auto* mgr = AAssetManager_fromJava(env, assetManager);

    gEngine.processWav(mgr, name);

    env->ReleaseStringUTFChars(filename, name);
}

} // extern "C"
