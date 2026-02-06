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

oboe::DataCallbackResult
AudioEngine::PitchCallback::onAudioReady(
        oboe::AudioStream* stream,
        void* audioData,
        int32_t numFrames)
{
    if (!mPrepared)
        prepare(stream->getSampleRate());

    auto* data = static_cast<float*>(audioData);

    for (int i = 0; i < numFrames; ++i)
        input->data[i] = data[i];

    aubio_pitch_do(pitch, input, output);

    float freq = output->data[0];
    if (freq > 0.0f && mParent)
        mParent->mFrequencyHz.store(freq, std::memory_order_relaxed);

    if (mParent)
        mParent->computeSpectrum(input->data, input->length);

    return oboe::DataCallbackResult::Continue;
}

AudioEngine::AubioObjects AudioEngine::createAubioObjects(const AubioSettings& settings, int sampleRate) {
    AubioObjects objs;

    objs.input = new_fvec(settings.hopSize);
    objs.output = new_fvec(1);

    objs.pitch = new_aubio_pitch(
            settings.mode.c_str(),
            settings.bufferSize,
            settings.hopSize,
            sampleRate
    );

    aubio_pitch_set_unit(objs.pitch, "Hz");
    aubio_pitch_set_silence(objs.pitch, settings.silenceDb);
    aubio_pitch_set_tolerance(objs.pitch, settings.tolerance);

    return objs;
}

void AudioEngine::destroyAubioObjects(AubioObjects& objs) {
    if (objs.pitch) del_aubio_pitch(objs.pitch);
    if (objs.input) del_fvec(objs.input);
    if (objs.output) del_fvec(objs.output);
    objs = AubioObjects{}; // reset
}

void AudioEngine::PitchCallback::prepare(int sampleRate) {
    if (mPrepared)
        return;

    // Centralized creation
    auto objs = mParent->createAubioObjects(mSettings, sampleRate);
    input = objs.input;
    output = objs.output;
    pitch = objs.pitch;

    mPrepared = true;
}

void AudioEngine::PitchCallback::destroyAubio() {
    if (pitch) {
        del_aubio_pitch(pitch);
        pitch = nullptr;
    }
    if (input) {
        del_fvec(input);
        input = nullptr;
    }
    if (output) {
        del_fvec(output);
        output = nullptr;
    }
    mPrepared = false;
}

// ================== Microphone ==================
bool AudioEngine::startMic(const AubioSettings& settings) {
    stop();
    mSettings = settings;

    // Create callback FIRST (no aubio objects yet)
    mCallback = std::make_unique<PitchCallback>(this, settings);

    oboe::AudioStreamBuilder builder;
    builder.setDirection(oboe::Direction::Input);
    builder.setSharingMode(oboe::SharingMode::Shared);
    builder.setPerformanceMode(oboe::PerformanceMode::LowLatency);
    builder.setFormat(oboe::AudioFormat::Float);
    builder.setChannelCount(1);
    builder.setFramesPerCallback(settings.hopSize);
    builder.setCallback(mCallback.get());

    if (builder.openStream(mStream) != oboe::Result::OK)
        return false;

    const int actualSampleRate = mStream->getSampleRate();

    mSpectrumAnalyzer =
            std::make_unique<Spectrum>(
                    settings.hopSize,
                    actualSampleRate
                    );
    mNoiseFloorDb = settings.silenceDb;
    mStream->requestStart();
    return true;
}

void AudioEngine::stop() {
    if (mStream) {
        mStream->requestStop();
        mStream->close();
        mStream.reset();
    }

    // Now it's safe to destroy aubio objects
    mCallback.reset();
}

// ================== WAV Simulation ==================
void AudioEngine::processWav(AAssetManager* mgr, const char* filename, const AubioSettings& settings) {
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

    // Extract sample rate from WAV header
    uint32_t sampleRate;
    std::memcpy(&sampleRate, wavData + 24, sizeof(uint32_t));

    AAsset_close(asset);

    // Store sample rate for getSampleRate() to return
    mSampleRateForWav = sampleRate;

    // Store settings for use in thread
    mSettings = settings;

    // Create spectrum analyzer with user settings
    mSpectrumAnalyzer = std::make_unique<Spectrum>(settings.hopSize, sampleRate);

    mNoiseFloorDb = settings.silenceDb;

    mWavThread = std::thread([this, samples = std::move(samples),
                                     sampleRate, settings]() {
        auto objs = createAubioObjects(settings, sampleRate);

        const double hopMs = 1000.0 * settings.hopSize / sampleRate;

        size_t pos = 0;
        while (pos + settings.hopSize <= samples.size()) {
            for (size_t i = 0; i < settings.hopSize; ++i)
                objs.input->data[i] = samples[pos + i];

            aubio_pitch_do(objs.pitch, objs.input, objs.output);

            float freq = objs.output->data[0];
            if (freq > 0.0f)
                mFrequencyHz.store(freq, std::memory_order_relaxed);

            computeSpectrum(objs.input->data, settings.hopSize);

            pos += settings.hopSize;
            std::this_thread::sleep_for(std::chrono::milliseconds((int)hopMs));
        }

        destroyAubioObjects(objs);
    });

    mWavThread.detach();
}

void AudioEngine::computeSpectrum(const float* data, size_t len)
{
    if (!mSpectrumAnalyzer)
        return;

    auto spectrumDb = mSpectrumAnalyzer->analyze(
            data,
            len,
            Spectrum::Algorithm::Spectrum,
            Spectrum::WindowFunction::Blackman
    );

    if (spectrumDb.empty())
        return;

    std::lock_guard<std::mutex> lock(mSpectrumMutex);
    mLastSpectrum.assign(spectrumDb.begin(), spectrumDb.end());
}

int AudioEngine::getSampleRate() const {
    if (mStream) {
        return mStream->getSampleRate();
    }
    // Return sample rate for WAV file if no stream exists
    return mSampleRateForWav;  // This needs to be a member variable
}

std::vector<float> AudioEngine::getSpectrum() const
{
    std::lock_guard<std::mutex> lock(mSpectrumMutex);
    return mLastSpectrum;
}