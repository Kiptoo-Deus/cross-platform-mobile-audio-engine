#pragma once

#include <cstdint>
#include <cstddef>

namespace audio {

using Sample = float;

constexpr int32_t kDefaultSampleRate = 48000;
constexpr int32_t kDefaultBufferSize = 256;

enum class AudioFormat {
    Float32,
    Int16,
    Int32
};

enum class AudioState {
    Stopped,
    Starting,
    Running,
    Stopping,
    Error
};

struct AudioConfig {
    int32_t sample_rate = kDefaultSampleRate;
    int32_t buffer_size = kDefaultBufferSize;
    int32_t input_channels = 1;
    int32_t output_channels = 2;
    AudioFormat format = AudioFormat::Float32;
};

struct LatencyMetrics {
    double input_latency_ms = 0.0;
    double output_latency_ms = 0.0;
    double total_latency_ms = 0.0;
    double callback_jitter_ms = 0.0;
    double cpu_load = 0.0;
};

using AudioCallback = void(*)(
    const Sample* input,
    Sample* output,
    int32_t frames,
    void* user_data
);

}
