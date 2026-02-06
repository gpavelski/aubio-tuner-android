package com.example.aubio_tuner.ui

import android.content.Context
import android.graphics.*
import android.text.SpannableString
import android.text.Spanned
import android.text.style.RelativeSizeSpan
import android.text.style.SuperscriptSpan
import android.util.AttributeSet
import android.util.TypedValue
import android.view.View
import com.example.aubio_tuner.NoteData
import kotlin.math.abs

class NotesView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null,
    defStyleAttr: Int = 0
) : View(context, attrs, defStyleAttr) {

    private val noteNames = arrayOf(
        "C", "C#", "D", "D#", "E", "F",
        "F#", "G", "G#", "A", "A#", "B"
    )

    private var currentNote: NoteData? = null
    private var currentFrequency: Float = 0f

    // Paints for five positions
    private val textPaints = Array(5) { Paint(Paint.ANTI_ALIAS_FLAG) }
    private val freqPaint = Paint(Paint.ANTI_ALIAS_FLAG)

    // Sliding animation
    private var targetCenterValue = 0
    private var currentDisplayCenter = 0f
    private val smoothFactor = 0.2f

    private var maxNoteWidth = 0f
    private var textHeight = 0f
    private var freqTextHeight = 0f
    private var verticalPadding = 0f
    private var centerX = 0f

    init {
        // Configure paints
        val sizes = floatArrayOf(48f, 52f, 64f, 52f, 48f)
        val colors = intArrayOf(
            Color.argb(90, 44, 62, 80),
            Color.argb(170, 44, 62, 80),
            Color.parseColor("#e74c3c"),
            Color.argb(170, 44, 62, 80),
            Color.argb(90, 44, 62, 80)
        )

        // Calculate max note width (all possible notes)
        val tempPaint = Paint(Paint.ANTI_ALIAS_FLAG)
        val bounds = Rect()
        tempPaint.textSize = TypedValue.applyDimension(
            TypedValue.COMPLEX_UNIT_SP, 64f, resources.displayMetrics
        )
        for (noteName in noteNames) {
            tempPaint.getTextBounds("${noteName}4", 0, noteName.length + 1, bounds)
        }
        maxNoteWidth = TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_SP, 72f, resources.displayMetrics)

        // Initialize text paints
        for (i in 0..4) {
            textPaints[i].color = colors[i]
            textPaints[i].textSize = TypedValue.applyDimension(
                TypedValue.COMPLEX_UNIT_SP, sizes[i], resources.displayMetrics
            )
            textPaints[i].textAlign = Paint.Align.CENTER
            if (i == 2) {
                textPaints[i].typeface = Typeface.create(Typeface.DEFAULT, Typeface.BOLD)
            }
            if (i == 2) {
                textPaints[i].getTextBounds("A4", 0, 2, bounds)
                textHeight = bounds.height().toFloat()
            }
        }

        // Frequency paint
        freqPaint.color = Color.parseColor("#333333")
        freqPaint.textSize = TypedValue.applyDimension(
            TypedValue.COMPLEX_UNIT_SP, 20f, resources.displayMetrics
        )
        freqPaint.textAlign = Paint.Align.CENTER
        freqPaint.getTextBounds("440.0 Hz", 0, 8, bounds)
        freqTextHeight = bounds.height().toFloat()

        verticalPadding = TypedValue.applyDimension(
            TypedValue.COMPLEX_UNIT_DIP, 8f, resources.displayMetrics
        )
    }

    override fun onSizeChanged(w: Int, h: Int, oldw: Int, oldh: Int) {
        super.onSizeChanged(w, h, oldw, oldh)
        centerX = w / 2f
    }

    fun setNote(note: NoteData) {
        currentNote = note
        targetCenterValue = note.value
        invalidate()
    }

    fun setFrequency(frequency: Float) {
        currentFrequency = frequency
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)

        // Animate sliding
        val targetPos = targetCenterValue * maxNoteWidth
        currentDisplayCenter += (targetPos - currentDisplayCenter) * smoothFactor

        val baselineY = verticalPadding + textHeight

        for (i in -2..2) {
            val paint = textPaints[i + 2]

            // Smaller vertical offsets and tighter scale
            val superscriptOffset = paint.textSize * 0.35f
            val subscriptOffset = paint.textSize * 0.25f
            val sharpScale = 0.5f
            val octaveScale = 0.5f

            val noteValue = targetCenterValue + i
            val note = noteNames[(noteValue % 12 + 12) % 12]
            val octave = (noteValue / 12) - 1

            val noteX = centerX + i * maxNoteWidth - (currentDisplayCenter - targetPos)
            if (noteX + maxNoteWidth / 2f < 0 || noteX - maxNoteWidth / 2f > width) continue

            canvas.save()
            canvas.clipRect(0f, 0f, width.toFloat(), height.toFloat())

            // --- Draw main note in bold ---
            val mainPaint = Paint(paint)
            mainPaint.typeface = Typeface.create(Typeface.DEFAULT, Typeface.BOLD)
            canvas.drawText(note[0].toString(), noteX, baselineY, mainPaint)

            // Offset for sharp/octave column (tight to note)
            val rightOffset = mainPaint.measureText(note[0].toString()) * 0.7f

            // --- Draw sharp (#) as superscript (normal) ---
            if (note.length > 1) {
                val sharpPaint = Paint(paint)  // normal typeface
                sharpPaint.textSize = paint.textSize * sharpScale
                canvas.drawText(
                    note[1].toString(),
                    noteX + rightOffset,
                    baselineY - superscriptOffset,
                    sharpPaint
                )
            }

            // --- Draw octave as subscript (normal) ---
            val octavePaint = Paint(paint)  // normal typeface
            octavePaint.textSize = paint.textSize * octaveScale
            canvas.drawText(
                octave.toString(),
                noteX + rightOffset,
                baselineY + subscriptOffset,
                octavePaint
            )

            canvas.restore()
        }

        // Draw frequency just under the notes
        if (currentFrequency > 0f) {
            val freqText = String.format("%.1f Hz", currentFrequency)
            val freqY = baselineY + verticalPadding + freqTextHeight // baseline + small padding
            canvas.drawText(freqText, centerX, freqY, freqPaint)
        }

        // Continue animation if needed
        if (abs(targetPos - currentDisplayCenter) > 0.5f) {
            postInvalidateOnAnimation()
        }
    }




    // Format note with sharp as smaller text, octave as superscript
    private fun formatNoteSpannable(value: Int): SpannableString {
        val note = noteNames[(value % 12 + 12) % 12]
        val octave = (value / 12) - 1
        val main = note[0].toString()
        val sharp = if (note.length > 1) note[1].toString() else ""
        val text = "$main$sharp$octave"
        val span = SpannableString(text)
        if (sharp.isNotEmpty()) {
            span.setSpan(RelativeSizeSpan(0.6f), 1, 2, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE)
        }
        span.setSpan(RelativeSizeSpan(0.6f), text.length - 1, text.length, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE)
        span.setSpan(SuperscriptSpan(), text.length - 1, text.length, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE)
        return span
    }

    private fun drawSpannableText(canvas: Canvas, span: SpannableString, x: Float, y: Float, paint: Paint) {
        // Measure plain text width
        val text = span.toString()
        val widths = FloatArray(text.length)
        paint.getTextWidths(text, widths)

        var dx = 0f
        for (i in text.indices) {
            val charPaint = Paint(paint)
            val c = text[i]
            // Apply small scale for sharp and octave
            val scale = when {
                span.getSpans(i, i + 1, RelativeSizeSpan::class.java).isNotEmpty() -> paint.textSize * 0.6f / paint.textSize
                else -> 1f
            }
            charPaint.textSize = paint.textSize * scale
            canvas.drawText(c.toString(), x - textWidthsToLeft(widths, i) + dx, y, charPaint)
            dx += widths[i]
        }
    }

    private fun textWidthsToLeft(widths: FloatArray, idx: Int): Float {
        var sum = 0f
        for (i in 0 until idx) sum += widths[i]
        return sum
    }
}
