package com.example.aubio_tuner.settings

import android.content.Context

class SettingsRepository(context: Context) {

    private val prefs =
        context.getSharedPreferences("aubio_settings", Context.MODE_PRIVATE)

    fun load(): AubioSettings =
        AubioSettings(
            mode = prefs.getString("mode", AubioDefaults.DEFAULT.mode)!!,
            bufferSize = prefs.getInt("bufferSize", AubioDefaults.DEFAULT.bufferSize),
            hopSize = prefs.getInt("hopSize", AubioDefaults.DEFAULT.hopSize),
            silenceDb = prefs.getFloat("silenceDb", AubioDefaults.DEFAULT.silenceDb),
            tolerance = prefs.getFloat("tolerance", AubioDefaults.DEFAULT.tolerance)
        )

    fun save(settings: AubioSettings) {
        prefs.edit()
            .putString("mode", settings.mode)
            .putInt("bufferSize", settings.bufferSize)
            .putInt("hopSize", settings.hopSize)
            .putFloat("silenceDb", settings.silenceDb)
            .putFloat("tolerance", settings.tolerance)
            .apply()
    }
}
