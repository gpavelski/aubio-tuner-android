package com.example.aubio_tuner.ui

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.util.AttributeSet
import android.view.View
import kotlin.math.cos
import kotlin.math.min
import kotlin.math.max
import kotlin.math.sin
import kotlin.math.abs


class MeterView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : View(context, attrs) {

    private var cents: Int = 0
    private var radius: Float = 0f

    // Padding from bottom for the center dot
    private var bottomPadding: Float = 0f

    private val tickPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.DKGRAY
        strokeWidth = 2f
    }

    private val needlePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.BLACK
        strokeWidth = 4f
    }

    private val dotPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.BLACK
    }

    override fun onSizeChanged(w: Int, h: Int, oldw: Int, oldh: Int) {
        // Use 80% of height for the semicircle, leaving 20% for bottom padding
        radius = min(w, h * 2) * 0.4f
        bottomPadding = h * 0.15f  // 15% padding from bottom
    }

    fun setCents(value: Int) {
        cents = value.coerceIn(-50, 50)
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)

        // Translate to center horizontally and slightly above bottom
        canvas.translate(width / 2f, height.toFloat() - bottomPadding)

        drawTicks(canvas)
        drawNeedle(canvas)
        drawCenterDot(canvas)
    }

    private fun drawTicks(canvas: Canvas) {
        val smallR = radius - 10
        val largeR = radius - 20

        for (i in -50..50 step 10) {
            val angle = Math.toRadians((i * 0.9).toDouble())
            val isMajor = i % 50 == 0
            val len = if (isMajor) 20 else 10
            val r = if (isMajor) largeR else smallR

            val x1 = (r * sin(angle)).toFloat()
            val y1 = (-r * cos(angle)).toFloat()
            val x2 = ((r + len) * sin(angle)).toFloat()
            val y2 = (-(r + len) * cos(angle)).toFloat()

            tickPaint.strokeWidth = if (isMajor) 4f else 2f
            canvas.drawLine(x1, y1, x2, y2, tickPaint)
        }
    }

    private fun drawNeedle(canvas: Canvas) {
        canvas.save()
        canvas.rotate(cents * 0.9f)
        canvas.drawLine(0f, 0f, 0f, -radius, needlePaint)
        canvas.restore()
    }

    private fun drawCenterDot(canvas: Canvas) {
        val dotR = max(4f, radius / 30f)
        canvas.drawCircle(0f, 0f, dotR, dotPaint)
    }
}