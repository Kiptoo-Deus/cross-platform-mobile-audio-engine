#pragma once

#include "../../core/audio_engine.h"
#include <aaudio/AAudio.h>
#include <memory>
#include <chrono>

namespace audio {
namespace platform {

class AndroidAudioBackend {
public:
    AndroidAudioBackend();
    ~AndroidAudioBackend();

    bool initialize(AudioEngine* engine, const AudioConfig& config);
    bool start();
    bool stop();
    void shutdown();

    int32_t getActualBufferSize() const;
    int32_t getActualSampleRate() const;

private:
    static aaudio_data_callback_result_t dataCallback(
        AAudioStream* stream,
        void* user_data,
        void* audio_data,
        int32_t num_frames
    );

    static void errorCallback(
        AAudioStream* stream,
        void* user_data,
        aaudio_result_t error
    );

    bool createOutputStream();
    bool createInputStream();
    void closeStreams();

    AudioEngine* engine_{nullptr};
    AudioConfig config_;

    AAudioStream* output_stream_{nullptr};
    AAudioStream* input_stream_{nullptr};

    std::vector<float> input_buffer_;
    std::vector<float> output_buffer_;

    std::chrono::high_resolution_clock::time_point last_callback_time_;
    bool first_callback_{true};
};

}
}
