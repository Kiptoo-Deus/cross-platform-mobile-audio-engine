package com.audioengine

class AudioEngineJNI {
    companion object {
        init {
            System.loadLibrary("audioengine")
        }
    }

    external fun nativeInit(
        sampleRate: Int,
        bufferSize: Int,
        inputChannels: Int,
        outputChannels: Int
    ): Boolean

    external fun nativeStart(): Boolean
    external fun nativeStop(): Boolean
    external fun nativeShutdown()
    external fun nativeGetLatencyMetrics(): DoubleArray?
}
