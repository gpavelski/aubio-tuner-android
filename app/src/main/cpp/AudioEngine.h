#pragma once

#include <atomic>
#include <memory>
#include <thread>
#include <vector>
#include <jni.h>
#include <fstream>
#include <oboe/Oboe.h>
#include <aubio.h>
#include <android/asset_manager.h>
#include "AubioSettings.h"

class AudioEngine final {
public:
    AudioEngine();
    ~AudioEngine();

    // Microphone
    bool startMic(int sampleRate,
                  const AubioSettings& settings);
    void stop();

    // WAV simulation
    float getFrequency() const;
    void processWav(AAssetManager* mgr, const char* filename);

private:
    // ===== Pitch callback =====
    class PitchCallback : public oboe::AudioStreamCallback {
    public:
        PitchCallback(
                int sampleRate,
                const AubioSettings& s);
        ~PitchCallback() override;

        oboe::DataCallbackResult onAudioReady(
                oboe::AudioStream* stream,
                void* audioData,
                int32_t numFrames) override;

    private:
        aubio_pitch_t* pitch{};
        fvec_t* input{};
        fvec_t* output{};
    };

private:
    AubioSettings mSettings;
    std::shared_ptr<oboe::AudioStream> mStream;
    std::unique_ptr<PitchCallback> mCallback;

    std::atomic<float> mFrequencyHz{0.0f};

    // WAV worker thread
    std::thread mWavThread;
};
