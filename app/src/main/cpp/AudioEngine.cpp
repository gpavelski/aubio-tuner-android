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
        AudioEngine* parent,
        int sampleRate,
        const AubioSettings& s)
        : mParent(parent),  // store parent pointer
          mSettings(s) // store settings
{
    input  = new_fvec(s.bufferSize);
    output = new_fvec(1);

    pitch = new_aubio_pitch(
            s.mode.c_str(),
            s.bufferSize,
            s.hopSize,
            sampleRate
    );

    aubio_pitch_set_unit(pitch, "Hz");
    aubio_pitch_set_silence(pitch, s.silenceDb);
    aubio_pitch_set_tolerance(pitch, s.tolerance);
}

void AudioEngine::PitchCallback::updateSampleRate(int sampleRate) {
    if (pitch) {
        del_aubio_pitch(pitch); // delete old pitch
    }

    pitch = new_aubio_pitch(
            mSettings.mode.c_str(),
            mSettings.bufferSize,
            mSettings.hopSize,
            sampleRate
    );

    aubio_pitch_set_unit(pitch, "Hz");
    aubio_pitch_set_silence(pitch, mSettings.silenceDb);
    aubio_pitch_set_tolerance(pitch, mSettings.tolerance);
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
    float freq = output->data[0];

    if (freq > 0.0f && mParent)
        mParent->mFrequencyHz.store(freq, std::memory_order_relaxed);

    if (mParent)
        mParent->computeSpectrum(input->data, input->length);

    return oboe::DataCallbackResult::Continue;
}


// ================== Microphone ==================
bool AudioEngine::startMic(const AubioSettings& settings) {
    stop();
    mSettings = settings;

    oboe::AudioStreamBuilder builder;
    builder.setDirection(oboe::Direction::Input);
    builder.setSharingMode(oboe::SharingMode::Shared);
    builder.setPerformanceMode(oboe::PerformanceMode::LowLatency);
    builder.setFormat(oboe::AudioFormat::Float);
    builder.setChannelCount(1);
    builder.setFramesPerCallback(settings.hopSize);

    mCallback = std::make_unique<PitchCallback>(this, settings.bufferSize, settings);
    builder.setCallback(mCallback.get());

    if (builder.openStream(mStream) != oboe::Result::OK)
        return false;

    const int actualSampleRate = mStream->getSampleRate();
    mCallback->updateSampleRate(actualSampleRate);

    mSpectrumAnalyzer = std::make_unique<Spectrum>(settings.hopSize, actualSampleRate);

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

    mWavThread = std::thread([this, samples = std::move(samples),
                                     sampleRate, settings]() {
        fvec_t* input = new_fvec(settings.hopSize);
        fvec_t* output = new_fvec(1);
        aubio_pitch_t* pitch = new_aubio_pitch(
                settings.mode.c_str(),  // Use mode from settings
                settings.bufferSize,     // Use bufferSize from settings
                settings.hopSize,        // Use hopSize from settings
                sampleRate
        );

        aubio_pitch_set_unit(pitch, "Hz");
        aubio_pitch_set_silence(pitch, settings.silenceDb);      // Use silenceDb from settings
        aubio_pitch_set_tolerance(pitch, settings.tolerance);    // Use tolerance from settings

        const double hopMs = 1000.0 * settings.hopSize / sampleRate;

        size_t pos = 0;
        while (pos + settings.hopSize <= samples.size()) {
            for (size_t i = 0; i < settings.hopSize; ++i)
                input->data[i] = samples[pos + i];

            aubio_pitch_do(pitch, input, output);
            float freq = output->data[0];
            if (freq > 0.0f)
                mFrequencyHz.store(freq, std::memory_order_relaxed);

            // Compute and store spectrum
            computeSpectrum(input->data, settings.hopSize);

            pos += settings.hopSize;
            std::this_thread::sleep_for(std::chrono::milliseconds((int)hopMs));
        }

        del_aubio_pitch(pitch);
        del_fvec(input);
        del_fvec(output);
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