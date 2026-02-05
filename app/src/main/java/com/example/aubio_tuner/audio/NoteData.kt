package com.example.aubio_tuner

data class NoteData(
    var value: Int = 0,
    var octave: Int = 0,
    var name: String = "",
    var frequency: Float = 0f,
    var cents: Int = 0
)
