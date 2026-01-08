package com.audioengine

import android.Manifest
import android.content.pm.PackageManager
import android.os.Bundle
import android.widget.Button
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import androidx.core.app.ActivityCompat
import androidx.core.content.ContextCompat
import java.util.*
import kotlin.concurrent.scheduleAtFixedRate

class MainActivity : AppCompatActivity() {

    private val audioEngine = AudioEngineJNI()
    private lateinit var statusText: TextView
    private lateinit var latencyText: TextView
    private lateinit var startButton: Button
    private lateinit var stopButton: Button
    
    private var timer: Timer? = null
    private var isRunning = false

    companion object {
        private const val PERMISSION_REQUEST_CODE = 1001
        private const val SAMPLE_RATE = 48000
        private const val BUFFER_SIZE = 256
        private const val INPUT_CHANNELS = 1
        private const val OUTPUT_CHANNELS = 2
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        statusText = findViewById(R.id.statusText)
        latencyText = findViewById(R.id.latencyText)
        startButton = findViewById(R.id.startButton)
        stopButton = findViewById(R.id.stopButton)

        startButton.setOnClickListener { startAudio() }
        stopButton.setOnClickListener { stopAudio() }

        stopButton.isEnabled = false

        checkPermissions()
    }

    private fun checkPermissions() {
        if (ContextCompat.checkSelfPermission(this, Manifest.permission.RECORD_AUDIO)
            != PackageManager.PERMISSION_GRANTED) {
            ActivityCompat.requestPermissions(
                this,
                arrayOf(Manifest.permission.RECORD_AUDIO),
                PERMISSION_REQUEST_CODE
            )
        } else {
            initializeEngine()
        }
    }

    override fun onRequestPermissionsResult(
        requestCode: Int,
        permissions: Array<out String>,
        grantResults: IntArray
    ) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        if (requestCode == PERMISSION_REQUEST_CODE) {
            if (grantResults.isNotEmpty() && grantResults[0] == PackageManager.PERMISSION_GRANTED) {
                initializeEngine()
            } else {
                statusText.text = "Microphone permission required"
            }
        }
    }

    private fun initializeEngine() {
        val success = audioEngine.nativeInit(
            SAMPLE_RATE,
            BUFFER_SIZE,
            INPUT_CHANNELS,
            OUTPUT_CHANNELS
        )

        if (success) {
            statusText.text = "Engine initialized\n$SAMPLE_RATE Hz, $BUFFER_SIZE frames"
        } else {
            statusText.text = "Failed to initialize engine"
        }
    }

    private fun startAudio() {
        val success = audioEngine.nativeStart()
        
        if (success) {
            isRunning = true
            statusText.text = "Audio running"
            startButton.isEnabled = false
            stopButton.isEnabled = true
            
            startMetricsUpdate()
        } else {
            statusText.text = "Failed to start audio"
        }
    }

    private fun stopAudio() {
        audioEngine.nativeStop()
        isRunning = false
        statusText.text = "Audio stopped"
        startButton.isEnabled = true
        stopButton.isEnabled = false
        
        stopMetricsUpdate()
    }

    private fun startMetricsUpdate() {
        timer = Timer()
        timer?.scheduleAtFixedRate(0, 100) {
            if (isRunning) {
                val metrics = audioEngine.nativeGetLatencyMetrics()
                metrics?.let {
                    runOnUiThread {
                        updateMetricsDisplay(it)
                    }
                }
            }
        }
    }

    private fun stopMetricsUpdate() {
        timer?.cancel()
        timer = null
    }

    private fun updateMetricsDisplay(metrics: DoubleArray) {
        val text = StringBuilder()
        text.append("Input Latency: %.2f ms\n".format(metrics[0]))
        text.append("Output Latency: %.2f ms\n".format(metrics[1]))
        text.append("Total Latency: %.2f ms\n".format(metrics[2]))
        text.append("CPU Load: %.1f%%".format(metrics[4] * 100))
        
        latencyText.text = text.toString()
    }

    override fun onDestroy() {
        super.onDestroy()
        stopAudio()
        audioEngine.nativeShutdown()
    }
}
