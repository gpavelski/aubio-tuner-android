package com.example.aubio_tuner

import androidx.appcompat.app.AppCompatActivity
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.widget.TextView
import com.example.aubio_tuner.databinding.ActivityMainBinding
import android.Manifest
import android.content.pm.PackageManager
import androidx.core.app.ActivityCompat
import androidx.core.content.ContextCompat
import android.media.AudioManager
import android.content.res.AssetManager

class MainActivity : AppCompatActivity() {

    private lateinit var binding: ActivityMainBinding
    private val uiHandler = Handler(Looper.getMainLooper())
    private val updateInterval = 50L // milliseconds
    private var sampleRate = 48000   // fallback

    private fun requestMicPermission() {
        if (ContextCompat.checkSelfPermission(
                this,
                Manifest.permission.RECORD_AUDIO
            ) != PackageManager.PERMISSION_GRANTED
        ) {
            ActivityCompat.requestPermissions(
                this,
                arrayOf(Manifest.permission.RECORD_AUDIO),
                1001
            )
        }
    }

    override fun onRequestPermissionsResult(
        requestCode: Int,
        permissions: Array<out String>,
        grantResults: IntArray
    ) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)

        if (requestCode == 1001 && grantResults.isNotEmpty() &&
            grantResults[0] == PackageManager.PERMISSION_GRANTED
        ) {
            startAudio(sampleRate)
        }
    }

    private val updateFrequencyTask = object : Runnable {
        override fun run() {
            val freq = getFrequency()
            binding.sampleText.text = String.format("%.2f Hz", freq)
            uiHandler.postDelayed(this, updateInterval)
        }
    }

    external fun startAudio(sampleRate: Int)
    external fun getFrequency(): Float
    external fun stringFromJNI(): String
    external fun processWav(assetManager: AssetManager, filename: String)

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)

        val audioManager = getSystemService(AUDIO_SERVICE) as AudioManager
        val sampleRateStr = audioManager.getProperty(AudioManager.PROPERTY_OUTPUT_SAMPLE_RATE)
        sampleRate = sampleRateStr?.toIntOrNull() ?: 48000

        if (ContextCompat.checkSelfPermission(
                this,
                Manifest.permission.RECORD_AUDIO
            ) == PackageManager.PERMISSION_GRANTED
        ) {
            //startAudio(sampleRate)
            val assetManager = assets
            processWav(assetManager, "test.wav")
        } else {
            requestMicPermission()
        }

        uiHandler.post(updateFrequencyTask)
    }

    override fun onDestroy() {
        super.onDestroy()
        uiHandler.removeCallbacks(updateFrequencyTask)
    }

    companion object {
        init {
            System.loadLibrary("aubio_tuner")
        }
    }
}
