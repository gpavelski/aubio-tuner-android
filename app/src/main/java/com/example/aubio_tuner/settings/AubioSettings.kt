package com.example.aubio_tuner.settings

data class AubioSettings(
    val mode: String,
    val bufferSize: Int,
    val hopSize: Int,
    val silenceDb: Float,
    val tolerance: Float
)
