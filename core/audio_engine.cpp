#include "audio_engine.h"
#include <cstring>
#include <algorithm>

namespace audio {

AudioEngine::AudioEngine() = default;

AudioEngine::~AudioEngine() {
    shutdown();
}

bool AudioEngine::initialize(const AudioConfig& config) {
    if (initialized_) {
        return false;
    }

    config_ = config;
    
    input_buffer_.resize(config_.buffer_size * config_.input_channels);
    output_buffer_.resize(config_.buffer_size * config_.output_channels);
    
    std::fill(input_buffer_.begin(), input_buffer_.end(), 0.0f);
    std::fill(output_buffer_.begin(), output_buffer_.end(), 0.0f);

    initialized_ = true;
    state_.store(AudioState::Stopped, std::memory_order_release);
    
    return true;
}

bool AudioEngine::start() {
    AudioState expected = AudioState::Stopped;
    if (!state_.compare_exchange_strong(expected, AudioState::Starting)) {
        return false;
    }

    state_.store(AudioState::Running, std::memory_order_release);
    return true;
}

bool AudioEngine::stop() {
    AudioState expected = AudioState::Running;
    if (!state_.compare_exchange_strong(expected, AudioState::Stopping)) {
        return false;
    }

    state_.store(AudioState::Stopped, std::memory_order_release);
    return true;
}

void AudioEngine::shutdown() {
    stop();
    initialized_ = false;
    user_callback_ = nullptr;
    user_data_ = nullptr;
}

LatencyMetrics AudioEngine::getLatencyMetrics() const {
    LatencyMetrics metrics;
    metrics.input_latency_ms = input_latency_ms_.load(std::memory_order_relaxed);
    metrics.output_latency_ms = output_latency_ms_.load(std::memory_order_relaxed);
    metrics.total_latency_ms = metrics.input_latency_ms + metrics.output_latency_ms;
    metrics.cpu_load = cpu_load_.load(std::memory_order_relaxed);
    return metrics;
}

void AudioEngine::setAudioCallback(AudioCallback callback, void* user_data) {
    user_callback_ = callback;
    user_data_ = user_data;
}

void AudioEngine::processAudio(const Sample* input, Sample* output, int32_t frames) {
    if (state_.load(std::memory_order_acquire) != AudioState::Running) {
        std::memset(output, 0, frames * config_.output_channels * sizeof(Sample));
        return;
    }

    if (user_callback_) {
        user_callback_(input, output, frames, user_data_);
    } else {
        if (input && output) {
            int32_t samples = frames * std::min(config_.input_channels, config_.output_channels);
            std::memcpy(output, input, samples * sizeof(Sample));
            
            if (config_.output_channels > config_.input_channels) {
                for (int32_t i = 0; i < frames; ++i) {
                    for (int32_t ch = config_.input_channels; ch < config_.output_channels; ++ch) {
                        output[i * config_.output_channels + ch] = 0.0f;
                    }
                }
            }
        } else if (output) {
            std::memset(output, 0, frames * config_.output_channels * sizeof(Sample));
        }
    }
}

void AudioEngine::updateCpuLoad(double load) {
    cpu_load_.store(load, std::memory_order_relaxed);
}

void AudioEngine::updateLatency(double input_ms, double output_ms) {
    input_latency_ms_.store(input_ms, std::memory_order_relaxed);
    output_latency_ms_.store(output_ms, std::memory_order_relaxed);
}

}
