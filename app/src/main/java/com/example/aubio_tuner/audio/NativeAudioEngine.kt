package com.example.aubio_tuner.audio

import android.content.res.AssetManager
import com.example.aubio_tuner.settings.AubioSettings

object NativeAudioEngine {

    external fun start(sampleRate: Int, settings: AubioSettings)
    external fun stop()
    external fun getFrequency(): Float
    external fun processWav(assetManager: AssetManager, filename: String)

    fun restart(sampleRate: Int, settings: AubioSettings) {
        stop()
        start(sampleRate, settings)
    }

    fun startWithWav(assetManager: AssetManager, filename: String) {
        stop()
        processWav(assetManager, filename)
    }

    init {
        System.loadLibrary("aubio_tuner")
    }
}
