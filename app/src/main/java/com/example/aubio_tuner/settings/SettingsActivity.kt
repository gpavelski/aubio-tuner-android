package com.example.aubio_tuner.settings

import android.os.Bundle
import android.view.View
import android.widget.ArrayAdapter
import android.widget.Spinner
import androidx.appcompat.app.AppCompatActivity
import com.example.aubio_tuner.databinding.ActivitySettingsBinding
import com.example.aubio_tuner.audio.NativeAudioEngine

class SettingsActivity : AppCompatActivity() {

    private lateinit var binding: ActivitySettingsBinding
    private lateinit var repo: SettingsRepository

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivitySettingsBinding.inflate(layoutInflater)
        setContentView(binding.root)

        repo = SettingsRepository(this)
        val current = repo.load()

        setupSpinner(binding.modeSpinner, AubioDefaults.modes, current.mode)
        setupSpinner(binding.bufferSizeSpinner, AubioDefaults.bufferSizes.map { it.toString() },
            current.bufferSize.toString())
        setupSpinner(binding.hopSizeSpinner, AubioDefaults.hopSizes.map { it.toString() },
            current.hopSize.toString())
        setupSpinner(binding.silenceSpinner, AubioDefaults.silenceDb.map { it.toString() },
            current.silenceDb.toString())
        setupSpinner(binding.toleranceSpinner, AubioDefaults.tolerances.map { it.toString() },
            current.tolerance.toString())

        binding.saveButton.setOnClickListener {
            val newSettings = AubioSettings(
                binding.modeSpinner.selectedItem.toString(),
                binding.bufferSizeSpinner.selectedItem.toString().toInt(),
                binding.hopSizeSpinner.selectedItem.toString().toInt(),
                binding.silenceSpinner.selectedItem.toString().toFloat(),
                binding.toleranceSpinner.selectedItem.toString().toFloat()
            )

            // Save to SharedPreferences
            repo.save(newSettings)

            // Apply immediately to NativeAudioEngine
            NativeAudioEngine.restart(48000, newSettings) // replace 48000 with your current sampleRate if needed

            finish()
        }

        binding.cancelButton.setOnClickListener {
            finish() // simply go back without saving
        }
    }

    private fun setupSpinner(spinner: Spinner, items: List<String>, selectedValue: String) {
        val adapter = ArrayAdapter(this, android.R.layout.simple_spinner_item, items)
        adapter.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item)
        spinner.adapter = adapter

        val index = items.indexOf(selectedValue)
        if (index >= 0) {
            spinner.setSelection(index)
        }
    }
}
