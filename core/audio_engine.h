#pragma once

#include "audio_types.h"
#include <atomic>
#include <memory>
#include <vector>

namespace audio {

class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();

    bool initialize(const AudioConfig& config);
    bool start();
    bool stop();
    void shutdown();

    AudioState getState() const { return state_.load(std::memory_order_acquire); }
    const AudioConfig& getConfig() const { return config_; }
    LatencyMetrics getLatencyMetrics() const;

    void setAudioCallback(AudioCallback callback, void* user_data);

    void processAudio(const Sample* input, Sample* output, int32_t frames);

    void updateCpuLoad(double load);
    void updateLatency(double input_ms, double output_ms);

private:
    AudioConfig config_;
    std::atomic<AudioState> state_{AudioState::Stopped};
    
    AudioCallback user_callback_{nullptr};
    void* user_data_{nullptr};

    std::atomic<double> input_latency_ms_{0.0};
    std::atomic<double> output_latency_ms_{0.0};
    std::atomic<double> cpu_load_{0.0};

    std::vector<Sample> input_buffer_;
    std::vector<Sample> output_buffer_;

    bool initialized_{false};
};

}
