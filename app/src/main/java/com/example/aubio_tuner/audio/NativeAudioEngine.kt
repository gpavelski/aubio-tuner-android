package com.example.aubio_tuner.audio

import android.content.res.AssetManager
import com.example.aubio_tuner.settings.AubioSettings

object NativeAudioEngine {

    external fun start(settings: AubioSettings)
    external fun stop()
    external fun getFrequency(): Float
    external fun getSampleRate(): Int
    external fun getSpectrum(): FloatArray
    external fun processWav(assetManager: AssetManager, filename: String, settings: AubioSettings)

    fun startWithMic(settings: AubioSettings) {
        stop()
        start(settings)
    }

    fun startWithWav(assetManager: AssetManager, filename: String, settings: AubioSettings) {
        stop()
        processWav(assetManager, filename, settings)
    }

    init {
        System.loadLibrary("aubio_tuner")
    }
}
