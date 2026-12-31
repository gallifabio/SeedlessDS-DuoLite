package com.seedlessds.app.emu

import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.os.BatteryManager
import android.os.SystemClock
import com.seedlessds.app.AppLog
import java.io.File

/** Measurement only: the battery current and the clocks of every ten seconds, for the log. */
internal object PowerLog {
    private const val SETTLE_MS = 2500L

    @Volatile private var lastFrame = 0L
    @Volatile private var thread: Thread? = null
    private var since = 0L
    private var samples = 0
    private var current = 0.0
    private var volts = 0.0
    private var fast = 0.0
    private var slow = 0.0
    private var plugged = -1
    private var temperature = 0

    fun frame(context: Context) {
        lastFrame = SystemClock.elapsedRealtime()
        if (thread == null) {
            synchronized(this) { clear() }
            val app = context.applicationContext
            thread = Thread({ sample(app) }, "power-log").apply { isDaemon = true; start() }
        }
    }

    @Synchronized fun next() {
        val n = samples.coerceAtLeast(1)
        AppLog.i("power", "trial=0 current=%.1f mv=%.0f samples=%d fast-mhz=%.0f slow-mhz=%.0f temp=%.1f plugged=%d".format(
            java.util.Locale.ROOT, current / n, volts / n, samples, fast / n, slow / n, temperature / 10f, plugged))
        clear()
    }

    private fun clear() {
        since = SystemClock.elapsedRealtime()
        samples = 0; current = 0.0; volts = 0.0; fast = 0.0; slow = 0.0
    }

    private fun mhz(cpu: Int): Double = runCatching {
        File("/sys/devices/system/cpu/cpu$cpu/cpufreq/scaling_cur_freq").readText().trim().toDouble() / 1000 }.getOrDefault(0.0)

    private fun sample(context: Context) {
        val battery = context.getSystemService(Context.BATTERY_SERVICE) as BatteryManager
        val filter = IntentFilter(Intent.ACTION_BATTERY_CHANGED)
        val last = Runtime.getRuntime().availableProcessors() - 1
        while (SystemClock.elapsedRealtime() - lastFrame < 5000L) {
            runCatching {
                val now = battery.getIntProperty(BatteryManager.BATTERY_PROPERTY_CURRENT_NOW)
                val state = context.registerReceiver(null, filter)
                val f = mhz(last)
                val s = mhz(0)
                synchronized(this) {
                    if (SystemClock.elapsedRealtime() - since > SETTLE_MS) {
                        samples++; current += now; fast += f; slow += s
                        volts += state?.getIntExtra(BatteryManager.EXTRA_VOLTAGE, 0) ?: 0
                    }
                    plugged = state?.getIntExtra(BatteryManager.EXTRA_PLUGGED, -1) ?: -1
                    temperature = state?.getIntExtra(BatteryManager.EXTRA_TEMPERATURE, 0) ?: 0
                }
            }
            Thread.sleep(500)
        }
        thread = null
    }
}
