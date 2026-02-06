package com.example.aubio_tuner

import android.content.Intent
import android.media.AudioManager
import android.os.*
import android.view.Menu
import android.view.MenuItem
import androidx.appcompat.app.AppCompatActivity
import com.example.aubio_tuner.audio.NativeAudioEngine
import com.example.aubio_tuner.databinding.ActivityMainBinding
import com.example.aubio_tuner.settings.SettingsActivity
import com.example.aubio_tuner.settings.SettingsRepository
import com.example.aubio_tuner.ui.MeterView
import com.example.aubio_tuner.ui.NotesView
import com.example.aubio_tuner.ui.FrequencyBarsView

class MainActivity : AppCompatActivity() {

    private lateinit var binding: ActivityMainBinding
    private lateinit var settingsRepo: SettingsRepository

    private val uiHandler = Handler(Looper.getMainLooper())

    private val updateTask = object : Runnable {
        override fun run() {

            // ---- Frequency ----
            val freq = NativeAudioEngine.getFrequency()
            if (freq > 0f) {
                onFrequency(freq)
            }

            // ---- Spectrum ----
            val spectrum = NativeAudioEngine.getSpectrum()
            if (spectrum.isNotEmpty()) {
                val sr = NativeAudioEngine.getSampleRate()
                if (sr > 0) {
                    binding.frequencyBarsView.samplingFrequency = sr.toFloat()
                }
                binding.frequencyBarsView.setSpectrum(spectrum)
            }

            uiHandler.postDelayed(this, 33) // ~30 FPS
        }
    }

    // In MainActivity.kt, replace the onFrequency function:
    private fun onFrequency(freq: Float) {
        // Update the frequency label in NotesView directly
        binding.notesView.setFrequency(freq)

        val note = TunerMath.fromFrequency(freq)
        binding.meterView.setCents(note.cents)
        binding.notesView.setNote(note)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)

        settingsRepo = SettingsRepository(this)

        startEngine()
    }

    override fun onResume() {
        super.onResume()

        // Keep screen on ONLY while visible
        window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)

        uiHandler.post(updateTask)
    }

    override fun onPause() {
        super.onPause()

        window.clearFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)

        uiHandler.removeCallbacks(updateTask)
    }

    override fun onDestroy() {
        super.onDestroy()
        uiHandler.removeCallbacks(updateTask)
        NativeAudioEngine.stop()
    }

    private fun startEngine() {
        val audioManager = getSystemService(AUDIO_SERVICE) as AudioManager

        // === MIC (normal operation) ===
        NativeAudioEngine.restart(settingsRepo.load())

        // === WAV (testing) ===
        //NativeAudioEngine.startWithWav(assets, "testC4toC5.wav", settingsRepo.load())
    }

    override fun onCreateOptionsMenu(menu: Menu): Boolean {
        menuInflater.inflate(R.menu.main_menu, menu)
        return true
    }

    override fun onOptionsItemSelected(item: MenuItem): Boolean =
        when (item.itemId) {
            R.id.action_settings -> {
                startActivity(Intent(this, SettingsActivity::class.java))
                true
            }
            else -> super.onOptionsItemSelected(item)
        }
}
