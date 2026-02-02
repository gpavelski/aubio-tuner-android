#include "AudioEngine.h"

#include <chrono>
#include <cstring>
#include <android/asset_manager_jni.h>

AudioEngine::AudioEngine() = default;

AudioEngine::~AudioEngine() {
    stop();
}

float AudioEngine::getFrequency() const {
    return mFrequencyHz.load(std::memory_order_relaxed);
}

// ================== PitchCallback ==================

AudioEngine::PitchCallback::PitchCallback(
        int sampleRate,
        int bufferSize,
        int hopSize) {

    input  = new_fvec(bufferSize);
    output = new_fvec(1);

    pitch = new_aubio_pitch(
            "default",
            bufferSize,
            hopSize,
            sampleRate
    );

    aubio_pitch_set_unit(pitch, "Hz");
    aubio_pitch_set_silence(pitch, -55);
    aubio_pitch_set_tolerance(pitch, 0.95f);
}

AudioEngine::PitchCallback::~PitchCallback() {
    del_aubio_pitch(pitch);
    del_fvec(input);
    del_fvec(output);
}

oboe::DataCallbackResult
AudioEngine::PitchCallback::onAudioReady(
        oboe::AudioStream*,
        void* audioData,
        int32_t numFrames) {

    auto* data = static_cast<float*>(audioData);

    for (int i = 0; i < numFrames; ++i)
        input->data[i] = data[i];

    aubio_pitch_do(pitch, input, output);
    return oboe::DataCallbackResult::Continue;
}

// ================== Microphone ==================

bool AudioEngine::startMic(int sampleRate) {
    constexpr int bufferSize = 4096;
    constexpr int hopSize = 256;

    oboe::AudioStreamBuilder builder;
    builder.setDirection(oboe::Direction::Input);
    builder.setSharingMode(oboe::SharingMode::Shared);
    builder.setPerformanceMode(oboe::PerformanceMode::LowLatency);
    builder.setFormat(oboe::AudioFormat::Float);
    builder.setChannelCount(1);
    builder.setSampleRate(sampleRate);
    builder.setFramesPerCallback(hopSize);

    mCallback = std::make_unique<PitchCallback>(
            sampleRate, bufferSize, hopSize);

    builder.setCallback(mCallback.get());

    if (builder.openStream(mStream) != oboe::Result::OK)
        return false;

    mStream->requestStart();
    return true;
}

void AudioEngine::stop() {
    if (mStream) {
        mStream->requestStop();
        mStream->close();
        mStream.reset();
    }
}

// ================== WAV Simulation ==================

void AudioEngine::processWav(AAssetManager* mgr, const char* filename) {
    AAsset* asset = AAssetManager_open(mgr, filename, AASSET_MODE_BUFFER);
    if (!asset) return;

    const uint8_t* wavData =
            reinterpret_cast<const uint8_t*>(AAsset_getBuffer(asset));
    size_t fileSize = AAsset_getLength(asset);

    constexpr uint32_t dataOffset = 44;
    const size_t numSamples = (fileSize - dataOffset) / 2;

    std::vector<float> samples(numSamples);
    auto* pcm = reinterpret_cast<const int16_t*>(wavData + dataOffset);
    for (size_t i = 0; i < numSamples; ++i)
        samples[i] = pcm[i] / 32768.0f;

    AAsset_close(asset);

    constexpr int bufferSize = 4096;
    constexpr int hopSize = 256;
    constexpr int sampleRate = 48000;

    mWavThread = std::thread([this, samples = std::move(samples)]() {
        fvec_t* input = new_fvec(hopSize);
        fvec_t* output = new_fvec(1);
        aubio_pitch_t* pitch =
                new_aubio_pitch("default", bufferSize, hopSize, sampleRate);

        aubio_pitch_set_unit(pitch, "Hz");
        aubio_pitch_set_silence(pitch, -50);
        aubio_pitch_set_tolerance(pitch, 0.95f);

        const double hopMs = 1000.0 * hopSize / sampleRate;

        size_t pos = 0;
        while (pos + hopSize <= samples.size()) {
            for (size_t i = 0; i < hopSize; ++i)
                input->data[i] = samples[pos + i];

            aubio_pitch_do(pitch, input, output);
            float freq = output->data[0];
            if (freq > 0.0f)
                mFrequencyHz.store(freq, std::memory_order_relaxed);

            pos += hopSize;
            std::this_thread::sleep_for(
                    std::chrono::milliseconds((int)hopMs));
        }

        del_aubio_pitch(pitch);
        del_fvec(input);
        del_fvec(output);
    });

    mWavThread.detach();
}
