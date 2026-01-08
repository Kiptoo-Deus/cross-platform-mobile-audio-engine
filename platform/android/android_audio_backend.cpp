#include "android_audio_backend.h"
#include <android/log.h>
#include <cstring>

#define LOG_TAG "AndroidAudioBackend"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace audio {
namespace platform {

AndroidAudioBackend::AndroidAudioBackend() = default;

AndroidAudioBackend::~AndroidAudioBackend() {
    shutdown();
}

bool AndroidAudioBackend::initialize(AudioEngine* engine, const AudioConfig& config) {
    if (!engine) {
        LOGE("Engine is null");
        return false;
    }

    engine_ = engine;
    config_ = config;

    input_buffer_.resize(config_.buffer_size * config_.input_channels);
    output_buffer_.resize(config_.buffer_size * config_.output_channels);

    if (!createOutputStream()) {
        LOGE("Failed to create output stream");
        return false;
    }

    if (config_.input_channels > 0) {
        if (!createInputStream()) {
            LOGE("Failed to create input stream");
            closeStreams();
            return false;
        }
    }

    return true;
}

bool AndroidAudioBackend::start() {
    if (output_stream_) {
        aaudio_result_t result = AAudioStream_requestStart(output_stream_);
        if (result != AAUDIO_OK) {
            LOGE("Failed to start output stream: %s", AAudio_convertResultToText(result));
            return false;
        }
    }

    if (input_stream_) {
        aaudio_result_t result = AAudioStream_requestStart(input_stream_);
        if (result != AAUDIO_OK) {
            LOGE("Failed to start input stream: %s", AAudio_convertResultToText(result));
            return false;
        }
    }

    first_callback_ = true;
    return true;
}

bool AndroidAudioBackend::stop() {
    if (input_stream_) {
        aaudio_result_t result = AAudioStream_requestStop(input_stream_);
        if (result != AAUDIO_OK) {
            LOGE("Failed to stop input stream: %s", AAudio_convertResultToText(result));
        }
    }

    if (output_stream_) {
        aaudio_result_t result = AAudioStream_requestStop(output_stream_);
        if (result != AAUDIO_OK) {
            LOGE("Failed to stop output stream: %s", AAudio_convertResultToText(result));
        }
    }

    return true;
}

void AndroidAudioBackend::shutdown() {
    stop();
    closeStreams();
    engine_ = nullptr;
}

bool AndroidAudioBackend::createOutputStream() {
    AAudioStreamBuilder* builder;
    aaudio_result_t result = AAudio_createStreamBuilder(&builder);
    if (result != AAUDIO_OK) {
        LOGE("Failed to create stream builder: %s", AAudio_convertResultToText(result));
        return false;
    }

    AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_FLOAT);
    AAudioStreamBuilder_setChannelCount(builder, config_.output_channels);
    AAudioStreamBuilder_setSampleRate(builder, config_.sample_rate);
    AAudioStreamBuilder_setBufferCapacityInFrames(builder, config_.buffer_size * 2);
    AAudioStreamBuilder_setFramesPerDataCallback(builder, config_.buffer_size);
    AAudioStreamBuilder_setPerformanceMode(builder, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setSharingMode(builder, AAUDIO_SHARING_MODE_EXCLUSIVE);
    AAudioStreamBuilder_setDataCallback(builder, dataCallback, this);
    AAudioStreamBuilder_setErrorCallback(builder, errorCallback, this);

    result = AAudioStreamBuilder_openStream(builder, &output_stream_);
    AAudioStreamBuilder_delete(builder);

    if (result != AAUDIO_OK) {
        LOGE("Failed to open output stream: %s", AAudio_convertResultToText(result));
        return false;
    }

    int32_t actual_rate = AAudioStream_getSampleRate(output_stream_);
    int32_t actual_buffer = AAudioStream_getFramesPerBurst(output_stream_);
    LOGI("Output stream created: %d Hz, %d frames", actual_rate, actual_buffer);

    double output_latency = (double)actual_buffer * 1000.0 / (double)actual_rate;
    engine_->updateLatency(0.0, output_latency);

    return true;
}

bool AndroidAudioBackend::createInputStream() {
    AAudioStreamBuilder* builder;
    aaudio_result_t result = AAudio_createStreamBuilder(&builder);
    if (result != AAUDIO_OK) {
        LOGE("Failed to create stream builder: %s", AAudio_convertResultToText(result));
        return false;
    }

    AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_INPUT);
    AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_FLOAT);
    AAudioStreamBuilder_setChannelCount(builder, config_.input_channels);
    AAudioStreamBuilder_setSampleRate(builder, config_.sample_rate);
    AAudioStreamBuilder_setBufferCapacityInFrames(builder, config_.buffer_size * 2);
    AAudioStreamBuilder_setPerformanceMode(builder, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setSharingMode(builder, AAUDIO_SHARING_MODE_EXCLUSIVE);

    result = AAudioStreamBuilder_openStream(builder, &input_stream_);
    AAudioStreamBuilder_delete(builder);

    if (result != AAUDIO_OK) {
        LOGE("Failed to open input stream: %s", AAudio_convertResultToText(result));
        return false;
    }

    int32_t actual_rate = AAudioStream_getSampleRate(input_stream_);
    int32_t actual_buffer = AAudioStream_getFramesPerBurst(input_stream_);
    LOGI("Input stream created: %d Hz, %d frames", actual_rate, actual_buffer);

    return true;
}

void AndroidAudioBackend::closeStreams() {
    if (input_stream_) {
        AAudioStream_close(input_stream_);
        input_stream_ = nullptr;
    }

    if (output_stream_) {
        AAudioStream_close(output_stream_);
        output_stream_ = nullptr;
    }
}

int32_t AndroidAudioBackend::getActualBufferSize() const {
    if (output_stream_) {
        return AAudioStream_getFramesPerBurst(output_stream_);
    }
    return 0;
}

int32_t AndroidAudioBackend::getActualSampleRate() const {
    if (output_stream_) {
        return AAudioStream_getSampleRate(output_stream_);
    }
    return 0;
}

aaudio_data_callback_result_t AndroidAudioBackend::dataCallback(
    AAudioStream* stream,
    void* user_data,
    void* audio_data,
    int32_t num_frames
) {
    auto* backend = static_cast<AndroidAudioBackend*>(user_data);
    
    auto callback_start = std::chrono::high_resolution_clock::now();
    
    if (!backend->first_callback_) {
        auto delta = std::chrono::duration_cast<std::chrono::microseconds>(
            callback_start - backend->last_callback_time_
        );
        double jitter_ms = delta.count() / 1000.0;
    }
    
    backend->last_callback_time_ = callback_start;
    backend->first_callback_ = false;

    float* output = static_cast<float*>(audio_data);
    float* input = nullptr;

    if (backend->input_stream_) {
        int32_t frames_read = AAudioStream_read(
            backend->input_stream_,
            backend->input_buffer_.data(),
            num_frames,
            0
        );
        
        if (frames_read > 0) {
            input = backend->input_buffer_.data();
        }
    }

    if (backend->engine_) {
        backend->engine_->processAudio(input, output, num_frames);
    } else {
        std::memset(output, 0, num_frames * backend->config_.output_channels * sizeof(float));
    }

    auto callback_end = std::chrono::high_resolution_clock::now();
    auto processing_time = std::chrono::duration_cast<std::chrono::microseconds>(
        callback_end - callback_start
    );
    
    double frame_duration_us = (double)num_frames * 1000000.0 / (double)backend->config_.sample_rate;
    double cpu_load = (double)processing_time.count() / frame_duration_us;
    
    if (backend->engine_) {
        backend->engine_->updateCpuLoad(cpu_load);
    }

    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

void AndroidAudioBackend::errorCallback(
    AAudioStream* stream,
    void* user_data,
    aaudio_result_t error
) {
    LOGE("AAudio error callback: %s", AAudio_convertResultToText(error));
}

}
}
