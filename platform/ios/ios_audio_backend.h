#pragma once

#include "../../core/audio_engine.h"
#include <AudioToolbox/AudioToolbox.h>
#include <chrono>
#include <vector>

namespace audio {
namespace platform {

class IOSAudioBackend {
public:
    IOSAudioBackend();
    ~IOSAudioBackend();

    bool initialize(AudioEngine* engine, const AudioConfig& config);
    bool start();
    bool stop();
    void shutdown();

    Float64 getActualSampleRate() const;
    UInt32 getActualBufferSize() const;

private:
    static OSStatus audioCallback(
        void* in_ref_con,
        AudioUnitRenderActionFlags* io_action_flags,
        const AudioTimeStamp* in_time_stamp,
        UInt32 in_bus_number,
        UInt32 in_number_frames,
        AudioBufferList* io_data
    );

    static void audioSessionInterruptionCallback(
        void* in_client_data,
        UInt32 in_interrupt_state
    );

    bool setupAudioSession();
    bool setupAudioUnit();
    void cleanupAudioUnit();

    AudioEngine* engine_{nullptr};
    AudioConfig config_;

    AudioComponentInstance audio_unit_{nullptr};
    
    std::vector<float> input_buffer_;
    std::vector<float> temp_buffer_;

    AudioBufferList* input_buffer_list_{nullptr};

    std::chrono::high_resolution_clock::time_point last_callback_time_;
    bool first_callback_{true};
};

}
}
