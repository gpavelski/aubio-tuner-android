#include <jni.h>
#include "AudioEngine.h"
#include <android/asset_manager_jni.h>

static AudioEngine gEngine;

extern "C"
JNIEXPORT void JNICALL
Java_com_example_aubio_1tuner_MainActivity_startAudio(
        JNIEnv*, jobject, jint sampleRate) {
    gEngine.startMic(sampleRate);
}

extern "C"
JNIEXPORT jfloat JNICALL
Java_com_example_aubio_1tuner_MainActivity_getFrequency(
        JNIEnv*, jobject) {
    return gEngine.getFrequency();
}

extern "C"
JNIEXPORT void JNICALL
Java_com_example_aubio_1tuner_MainActivity_processWav(
        JNIEnv* env, jobject,
        jobject assetManager, jstring filename) {

    const char* name = env->GetStringUTFChars(filename, nullptr);
    auto* mgr = AAssetManager_fromJava(env, assetManager);

    gEngine.processWav(mgr, name);

    env->ReleaseStringUTFChars(filename, name);
}
