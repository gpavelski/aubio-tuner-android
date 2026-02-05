package com.example.aubio_tuner.settings

object AubioDefaults {

    val modes = listOf(
        "default",
        "yin",
        "yinfft",
        "mcomb",
        "fcomb",
        "schmitt"
    )

    val bufferSizes = listOf(1024, 2048, 4096, 8192)
    val hopSizes = listOf(64, 128, 256, 512, 1024)
    val silenceDb = listOf(-30f, -40f, -50f, -60f, -70f, -80f, -90f, -100f, -110f, -120f)
    val tolerances = listOf(0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 0.95f)

    val DEFAULT = AubioSettings(
        mode = "default",
        bufferSize = 4096,
        hopSize = 1024,
        silenceDb = -40f,
        tolerance = 0.95f
    )
}
