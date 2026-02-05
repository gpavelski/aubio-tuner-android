package com.example.aubio_tuner.ui

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.util.AttributeSet
import android.view.View

class FrequencyBarsView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : View(context, attrs) {

    private var spectrum = FloatArray(0)
    var samplingFrequency = 0f
    var maxFrequency = 2400f
    var displayBins = 64
    var maxHeightRatio = 0.9f

    private val paint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.parseColor("#ECF0F1")
        style = Paint.Style.FILL
    }

    fun setSpectrum(data: FloatArray) {
        spectrum = data
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)

        if (spectrum.isEmpty() || samplingFrequency <= 0f) return

        val nyquist = samplingFrequency * 0.5f
        val maxBin = ((maxFrequency / nyquist) * spectrum.size)
            .toInt()
            .coerceIn(1, spectrum.size)

        val visible = spectrum.copyOfRange(0, maxBin)
        val display = resample(visible, displayBins)

        val w = width.toFloat()
        val h = height.toFloat()
        val barWidth = w / display.size
        val maxBarHeight = h * maxHeightRatio

        val min = display.minOrNull() ?: 0f
        val max = display.maxOrNull() ?: (min + 1f)

        display.forEachIndexed { i, v ->
            val norm = ((v - min) / (max - min)).coerceIn(0f, 1f)
            val bh = norm * maxBarHeight

            canvas.drawRect(
                i * barWidth,
                h - bh,
                i * barWidth + barWidth - 1,
                h,
                paint
            )
        }
    }

    private fun resample(input: FloatArray, target: Int): FloatArray {
        if (input.size == target) return input

        val out = FloatArray(target)
        val scale = (input.size - 1f) / (target - 1f)

        for (i in 0 until target) {
            val pos = i * scale
            val idx = pos.toInt()
            val frac = pos - idx

            out[i] = if (idx + 1 < input.size)
                input[idx] * (1 - frac) + input[idx + 1] * frac
            else
                input[idx]
        }
        return out
    }
}
