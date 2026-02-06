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
#include "Spectrum.h"

class AudioEngine final {
public:
    AudioEngine();
    ~AudioEngine();

    // Microphone
    bool startMic(
                const AubioSettings& settings
            );
    void stop();

    // WAV simulation
    float getFrequency() const;
    int getSampleRate() const;
    std::vector<float> getSpectrum() const;
    void processWav(
                AAssetManager* mgr,
                const char* filename,
                const AubioSettings& settings
                );

private:
    // ===== Pitch callback =====
    class PitchCallback : public oboe::AudioStreamCallback {
    public:
        PitchCallback(AudioEngine* parent,
                      const AubioSettings& s)
                : mParent(parent), mSettings(s)
        { }

        ~PitchCallback() override {
            destroyAubio();
        }

        void prepare(int sampleRate);
        void destroyAubio();

        oboe::DataCallbackResult onAudioReady(
                oboe::AudioStream*,
                void* audioData,
                int32_t numFrames) override;
    private:
        AudioEngine* mParent{};
        AubioSettings mSettings{};
        aubio_pitch_t* pitch{};
        fvec_t* input{};
        fvec_t* output{};
        bool mPrepared{false};
    };

private:
    AubioSettings mSettings;
    std::shared_ptr<oboe::AudioStream> mStream;
    std::unique_ptr<PitchCallback> mCallback;

    std::atomic<float> mFrequencyHz{0.0f};
    std::unique_ptr<Spectrum> mSpectrumAnalyzer;

    std::vector<float> mLastSpectrum;
    mutable std::mutex mSpectrumMutex;
    std::atomic<int> mSampleRateForWav{0};

    struct AubioObjects {
        fvec_t* input = nullptr;
        fvec_t* output = nullptr;
        aubio_pitch_t* pitch = nullptr;
    };

    static AubioObjects createAubioObjects(
            const AubioSettings& settings,
            int sampleRate);

    static void destroyAubioObjects(
            AubioObjects& objs);

    void computeSpectrum(
            const float* data,
            size_t len);
    // WAV worker thread
    std::thread mWavThread;
    float mNoiseFloorDb;
};
