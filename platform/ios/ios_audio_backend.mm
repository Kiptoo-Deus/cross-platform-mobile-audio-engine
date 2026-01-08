#import "ios_audio_backend.h"
#import <AVFoundation/AVFoundation.h>
#include <cstring>

namespace audio {
namespace platform {

IOSAudioBackend::IOSAudioBackend() = default;

IOSAudioBackend::~IOSAudioBackend() {
    shutdown();
}

bool IOSAudioBackend::initialize(AudioEngine* engine, const AudioConfig& config) {
    if (!engine) {
        return false;
    }

    engine_ = engine;
    config_ = config;

    input_buffer_.resize(config_.buffer_size * config_.input_channels);
    temp_buffer_.resize(config_.buffer_size * config_.output_channels);

    if (!setupAudioSession()) {
        return false;
    }

    if (!setupAudioUnit()) {
        return false;
    }

    return true;
}

bool IOSAudioBackend::start() {
    if (!audio_unit_) {
        return false;
    }

    OSStatus status = AudioOutputUnitStart(audio_unit_);
    if (status != noErr) {
        return false;
    }

    first_callback_ = true;
    return true;
}

bool IOSAudioBackend::stop() {
    if (!audio_unit_) {
        return false;
    }

    OSStatus status = AudioOutputUnitStop(audio_unit_);
    return (status == noErr);
}

void IOSAudioBackend::shutdown() {
    stop();
    cleanupAudioUnit();
    engine_ = nullptr;
}

bool IOSAudioBackend::setupAudioSession() {
    NSError* error = nil;
    AVAudioSession* session = [AVAudioSession sharedInstance];

    if (config_.input_channels > 0) {
        dispatch_semaphore_t sema = dispatch_semaphore_create(0);
        __block BOOL granted = NO;
        
        [session requestRecordPermission:^(BOOL allowed) {
            granted = allowed;
            dispatch_semaphore_signal(sema);
        }];
        
        dispatch_semaphore_wait(sema, DISPATCH_TIME_FOREVER);
        
        if (!granted) {
            NSLog(@"AudioEngine: Microphone permission denied");
        }
    }

    BOOL success = [session setCategory:AVAudioSessionCategoryPlayAndRecord
             withOptions:AVAudioSessionCategoryOptionAllowBluetooth |
                         AVAudioSessionCategoryOptionDefaultToSpeaker
                   error:&error];
    
    if (!success || error) {
        NSLog(@"AudioEngine: Failed to set audio session category: %@", error);
        return false;
    }

    double preferred_sample_rate = config_.sample_rate;
    success = [session setPreferredSampleRate:preferred_sample_rate error:&error];
    
    if (!success || error) {
        NSLog(@"AudioEngine: Failed to set sample rate: %@", error);
        error = nil;
    }

    double preferred_buffer_duration = (double)config_.buffer_size / (double)config_.sample_rate;
    success = [session setPreferredIOBufferDuration:preferred_buffer_duration error:&error];
    
    if (!success || error) {
        NSLog(@"AudioEngine: Failed to set buffer duration: %@", error);
        error = nil;
    }

    success = [session setActive:YES error:&error];
    
    if (!success || error) {
        NSLog(@"AudioEngine: Failed to activate audio session: %@", error);
        return false;
    }

    double actual_sample_rate = session.sampleRate;
    double actual_buffer_duration = session.IOBufferDuration;
    UInt32 actual_buffer_size = (UInt32)(actual_sample_rate * actual_buffer_duration);
    
    NSLog(@"AudioEngine: Session activated - SR: %.0f Hz, Buffer: %u frames (%.2f ms)", 
          actual_sample_rate, actual_buffer_size, actual_buffer_duration * 1000.0);

    double output_latency = actual_buffer_duration * 1000.0;
    engine_->updateLatency(0.0, output_latency);

    return true;
}

bool IOSAudioBackend::setupAudioUnit() {
    AudioComponentDescription desc;
    desc.componentType = kAudioUnitType_Output;
    desc.componentSubType = kAudioUnitSubType_RemoteIO;
    desc.componentManufacturer = kAudioUnitManufacturer_Apple;
    desc.componentFlags = 0;
    desc.componentFlagsMask = 0;

    AudioComponent component = AudioComponentFindNext(nullptr, &desc);
    if (!component) {
        return false;
    }

    OSStatus status = AudioComponentInstanceNew(component, &audio_unit_);
    if (status != noErr) {
        return false;
    }

    UInt32 enable_input = 1;
    status = AudioUnitSetProperty(
        audio_unit_,
        kAudioOutputUnitProperty_EnableIO,
        kAudioUnitScope_Input,
        1,
        &enable_input,
        sizeof(enable_input)
    );
    
    if (status != noErr) {
        cleanupAudioUnit();
        return false;
    }

    AudioStreamBasicDescription format;
    format.mSampleRate = config_.sample_rate;
    format.mFormatID = kAudioFormatLinearPCM;
    format.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked | kAudioFormatFlagIsNonInterleaved;
    format.mBytesPerPacket = sizeof(float);
    format.mFramesPerPacket = 1;
    format.mBytesPerFrame = sizeof(float);
    format.mChannelsPerFrame = config_.output_channels;
    format.mBitsPerChannel = 32;

    status = AudioUnitSetProperty(
        audio_unit_,
        kAudioUnitProperty_StreamFormat,
        kAudioUnitScope_Input,
        0,
        &format,
        sizeof(format)
    );
    
    if (status != noErr) {
        cleanupAudioUnit();
        return false;
    }

    format.mChannelsPerFrame = config_.input_channels;
    status = AudioUnitSetProperty(
        audio_unit_,
        kAudioUnitProperty_StreamFormat,
        kAudioUnitScope_Output,
        1,
        &format,
        sizeof(format)
    );
    
    if (status != noErr) {
        cleanupAudioUnit();
        return false;
    }

    AURenderCallbackStruct callback_struct;
    callback_struct.inputProc = audioCallback;
    callback_struct.inputProcRefCon = this;

    status = AudioUnitSetProperty(
        audio_unit_,
        kAudioUnitProperty_SetRenderCallback,
        kAudioUnitScope_Input,
        0,
        &callback_struct,
        sizeof(callback_struct)
    );
    
    if (status != noErr) {
        cleanupAudioUnit();
        return false;
    }

    status = AudioUnitInitialize(audio_unit_);
    if (status != noErr) {
        cleanupAudioUnit();
        return false;
    }

    return true;
}

void IOSAudioBackend::cleanupAudioUnit() {
    if (audio_unit_) {
        AudioUnitUninitialize(audio_unit_);
        AudioComponentInstanceDispose(audio_unit_);
        audio_unit_ = nullptr;
    }
}

Float64 IOSAudioBackend::getActualSampleRate() const {
    return [AVAudioSession sharedInstance].sampleRate;
}

UInt32 IOSAudioBackend::getActualBufferSize() const {
    AVAudioSession* session = [AVAudioSession sharedInstance];
    return (UInt32)(session.sampleRate * session.IOBufferDuration);
}

OSStatus IOSAudioBackend::audioCallback(
    void* in_ref_con,
    AudioUnitRenderActionFlags* io_action_flags,
    const AudioTimeStamp* in_time_stamp,
    UInt32 in_bus_number,
    UInt32 in_number_frames,
    AudioBufferList* io_data
) {
    auto* backend = static_cast<IOSAudioBackend*>(in_ref_con);
    
    auto callback_start = std::chrono::high_resolution_clock::now();
    
    if (!backend->first_callback_) {
        auto delta = std::chrono::duration_cast<std::chrono::microseconds>(
            callback_start - backend->last_callback_time_
        );
        double jitter_ms = delta.count() / 1000.0;
    }
    
    backend->last_callback_time_ = callback_start;
    backend->first_callback_ = false;

    float* input_ptr = nullptr;
    
    if (backend->config_.input_channels > 0) {
        AudioBufferList input_buffer_list;
        input_buffer_list.mNumberBuffers = 1;
        input_buffer_list.mBuffers[0].mNumberChannels = backend->config_.input_channels;
        input_buffer_list.mBuffers[0].mDataByteSize = in_number_frames * sizeof(float);
        input_buffer_list.mBuffers[0].mData = backend->input_buffer_.data();

        OSStatus status = AudioUnitRender(
            backend->audio_unit_,
            io_action_flags,
            in_time_stamp,
            1,
            in_number_frames,
            &input_buffer_list
        );
        
        if (status == noErr) {
            input_ptr = backend->input_buffer_.data();
        }
    }

    float* output_interleaved = backend->temp_buffer_.data();
    
    if (backend->engine_) {
        backend->engine_->processAudio(input_ptr, output_interleaved, in_number_frames);
    } else {
        std::memset(output_interleaved, 0, in_number_frames * backend->config_.output_channels * sizeof(float));
    }

    for (UInt32 buffer_idx = 0; buffer_idx < io_data->mNumberBuffers; ++buffer_idx) {
        float* output_channel = (float*)io_data->mBuffers[buffer_idx].mData;
        UInt32 channel_count = io_data->mBuffers[buffer_idx].mNumberChannels;
        
        for (UInt32 frame = 0; frame < in_number_frames; ++frame) {
            for (UInt32 ch = 0; ch < channel_count; ++ch) {
                UInt32 interleaved_idx = frame * backend->config_.output_channels + (buffer_idx * channel_count + ch);
                if (interleaved_idx < backend->temp_buffer_.size()) {
                    output_channel[frame * channel_count + ch] = output_interleaved[interleaved_idx];
                } else {
                    output_channel[frame * channel_count + ch] = 0.0f;
                }
            }
        }
    }

    auto callback_end = std::chrono::high_resolution_clock::now();
    auto processing_time = std::chrono::duration_cast<std::chrono::microseconds>(
        callback_end - callback_start
    );
    
    double frame_duration_us = (double)in_number_frames * 1000000.0 / (double)backend->config_.sample_rate;
    double cpu_load = (double)processing_time.count() / frame_duration_us;
    
    if (backend->engine_) {
        backend->engine_->updateCpuLoad(cpu_load);
    }

    return noErr;
}

}
}
