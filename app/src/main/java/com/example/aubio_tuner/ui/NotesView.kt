package com.example.aubio_tuner.ui

import com.example.aubio_tuner.NoteData

import android.content.Context
import android.graphics.Color
import android.graphics.Typeface
import android.text.SpannableString
import android.text.Spanned
import android.text.style.RelativeSizeSpan
import android.text.style.SuperscriptSpan
import android.util.AttributeSet
import android.util.TypedValue
import android.view.Gravity
import android.widget.LinearLayout
import android.widget.TextView

class NotesView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : LinearLayout(context, attrs) {

    private val noteNames = arrayOf(
        "C","C#","D","D#","E","F",
        "F#","G","G#","A","A#","B"
    )

    private val labels = Array(5) { TextView(context) }
    private val freqLabel = TextView(context)

    // Store current frequency for display
    private var currentFrequency: Float = 0f

    init {
        orientation = VERTICAL  // Change to vertical layout
        gravity = Gravity.CENTER
        setPadding(0, 0, 0, 0)

        // Create horizontal layout for notes
        val notesLayout = LinearLayout(context).apply {
            orientation = HORIZONTAL
            gravity = Gravity.CENTER
        }

        // Add note labels to notes layout
        labels.forEach {
            it.gravity = Gravity.CENTER
            notesLayout.addView(it)
        }

        // Configure frequency label
        freqLabel.gravity = Gravity.CENTER
        freqLabel.setTextColor(Color.parseColor("#333333"))
        freqLabel.setTextSize(TypedValue.COMPLEX_UNIT_SP, 20f)  // Smaller font
        freqLabel.setPadding(0, 4.dpToPx(), 0, 0)  // Small padding above

        // Add both layouts to main view
        addView(notesLayout)
        addView(freqLabel)
    }

    fun setNote(note: NoteData) {
        val center = note.value
        val values = IntArray(5) { center - 2 + it }

        for (i in labels.indices) {
            labels[i].text = formatNote(values[i])
        }

        applyStyles()

        // Update frequency label if frequency is set
        if (currentFrequency > 0f) {
            updateFrequencyLabel()
        }
    }

    fun setFrequency(frequency: Float) {
        currentFrequency = frequency
        updateFrequencyLabel()
    }

    private fun formatNote(value: Int): SpannableString {
        val note = noteNames[value.mod(12)]
        val octave = (value / 12) - 1
        val text = "$note$octave"

        val span = SpannableString(text)
        span.setSpan(
            SuperscriptSpan(),
            note.length,
            text.length,
            Spanned.SPAN_EXCLUSIVE_EXCLUSIVE
        )
        span.setSpan(
            RelativeSizeSpan(0.6f),
            note.length,
            text.length,
            Spanned.SPAN_EXCLUSIVE_EXCLUSIVE
        )
        return span
    }

    private fun applyStyles() {
        labels[0].setTextSize(TypedValue.COMPLEX_UNIT_SP, 48f)  // Bigger
        labels[0].setTextColor(Color.argb(90, 44, 62, 80))

        labels[1].setTextSize(TypedValue.COMPLEX_UNIT_SP, 52f)  // Bigger
        labels[1].setTextColor(Color.argb(170, 44, 62, 80))

        labels[2].setTextSize(TypedValue.COMPLEX_UNIT_SP, 64f)  // Bigger
        labels[2].setTextColor(Color.parseColor("#e74c3c"))
        labels[2].setTypeface(null, Typeface.BOLD)

        labels[3].setTextSize(TypedValue.COMPLEX_UNIT_SP, 52f)  // Bigger
        labels[3].setTextColor(Color.argb(170, 44, 62, 80))

        labels[4].setTextSize(TypedValue.COMPLEX_UNIT_SP, 48f)  // Bigger
        labels[4].setTextColor(Color.argb(90, 44, 62, 80))
    }

    private fun updateFrequencyLabel() {
        freqLabel.text = String.format("%.1f Hz", currentFrequency)
    }

    // Extension function to convert dp to pixels
    private fun Int.dpToPx(): Int = TypedValue.applyDimension(
        TypedValue.COMPLEX_UNIT_DIP,
        this.toFloat(),
        resources.displayMetrics
    ).toInt()
}