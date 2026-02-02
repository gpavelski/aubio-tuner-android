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
            binding.sampleText.text =
                "%.2f Hz".format(NativeAudioEngine.getFrequency())
            uiHandler.postDelayed(this, 50)
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)

        // Keep screen on while this activity is in foreground
        window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)

        settingsRepo = SettingsRepository(this)
        startEngine()

        uiHandler.post(updateTask)
    }

    override fun onResume() {
        super.onResume()
        startEngine()
    }

    override fun onDestroy() {
        super.onDestroy()
        uiHandler.removeCallbacks(updateTask)
        NativeAudioEngine.stop()
    }

    private fun startEngine() {
        val audioManager = getSystemService(AUDIO_SERVICE) as AudioManager
        val sampleRate =
            audioManager.getProperty(AudioManager.PROPERTY_OUTPUT_SAMPLE_RATE)
                ?.toIntOrNull() ?: 48000

        NativeAudioEngine.restart(sampleRate, settingsRepo.load())
        //NativeAudioEngine.startWithWav(assets, "testC3toC4.wav")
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
