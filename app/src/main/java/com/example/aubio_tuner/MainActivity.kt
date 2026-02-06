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

    private val settingsLauncher = registerForActivityResult(
        androidx.activity.result.contract.ActivityResultContracts.StartActivityForResult()
    ) { result ->
        // User may have changed settings
        val newSettings = settingsRepo.load()

        // Update noise floor for FrequencyBarsView
        binding.frequencyBarsView.noiseFloorDb = newSettings.silenceDb

        // Restart engine immediately to apply new settings
        NativeAudioEngine.startWithMic(newSettings)
    }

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
        val currentSettings = settingsRepo.load()

        binding.frequencyBarsView.noiseFloorDb = currentSettings.silenceDb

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
        val useMic = false
        // === MIC (normal operation) ===
        if (useMic) {
            NativeAudioEngine.startWithMic(settingsRepo.load())
        }
        else {
            // === WAV (testing) ===
            NativeAudioEngine.startWithWav(
                assets,
                "Chirp48k.wav",
                settingsRepo.load()
            )
        }
    }

    override fun onCreateOptionsMenu(menu: Menu): Boolean {
        menuInflater.inflate(R.menu.main_menu, menu)
        return true
    }

    override fun onOptionsItemSelected(item: MenuItem): Boolean =
        when (item.itemId) {
            R.id.action_settings -> {
                settingsLauncher.launch(Intent(this, SettingsActivity::class.java))
                true
            }
            else -> super.onOptionsItemSelected(item)
        }
}



