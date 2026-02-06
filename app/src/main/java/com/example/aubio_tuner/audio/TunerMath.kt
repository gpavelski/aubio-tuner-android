package com.example.aubio_tuner

import kotlin.math.log2
import kotlin.math.pow
import kotlin.math.roundToInt

object TunerMath {

    private const val SEMITONE_A4 = 69

    private val NOTE_NAMES = arrayOf(
        "C", "C#", "D", "D#", "E", "F",
        "F#", "G", "G#", "A", "A#", "B"
    )

    fun fromFrequency(freq: Float, a4: Float = 440.0f): NoteData {
        val n = NoteData()

        if (freq <= 0f)
            return n

        // MIDI note number (float)
        val noteFloat = 12.0f * log2(freq / a4) + SEMITONE_A4

        // Round to nearest MIDI note
        var note = noteFloat.roundToInt()

        // Clamp to valid MIDI range (C0 = 12, C8 = 108)
        note = note.coerceIn(12, 108)

        n.value = note
        n.octave = note / 12 - 1
        n.name = NOTE_NAMES[note % 12]  // safe now
        n.frequency = freq

        val standard = a4 * 2.0f.pow((note - SEMITONE_A4) / 12.0f)
        n.cents = (1200.0f * log2(freq / standard)).roundToInt()

        return n
    }
}
