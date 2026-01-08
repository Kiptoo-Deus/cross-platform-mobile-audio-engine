#import "AudioEngineWrapper.h"
#import "ios_audio_backend.h"
#import <Foundation/Foundation.h>

using namespace audio;
using namespace audio::platform;

@implementation AudioEngineWrapper {
    AudioEngine* _engine;
    IOSAudioBackend* _backend;
}

- (instancetype)init {
    self = [super init];
    if (self) {
        _engine = nullptr;
        _backend = nullptr;
    }
    return self;
}

- (void)dealloc {
    [self shutdown];
}

- (BOOL)initializeWithSampleRate:(int32_t)sampleRate
                      bufferSize:(int32_t)bufferSize
                   inputChannels:(int32_t)inputChannels
                  outputChannels:(int32_t)outputChannels {
    
    if (_engine || _backend) {
        return NO;
    }
    
    _engine = new AudioEngine();
    _backend = new IOSAudioBackend();
    
    AudioConfig config;
    config.sample_rate = sampleRate;
    config.buffer_size = bufferSize;
    config.input_channels = inputChannels;
    config.output_channels = outputChannels;
    
    if (!_engine->initialize(config)) {
        delete _engine;
        delete _backend;
        _engine = nullptr;
        _backend = nullptr;
        return NO;
    }
    
    if (!_backend->initialize(_engine, config)) {
        delete _engine;
        delete _backend;
        _engine = nullptr;
        _backend = nullptr;
        return NO;
    }
    
    return YES;
}

- (BOOL)start {
    if (!_engine || !_backend) {
        return NO;
    }
    
    if (!_engine->start()) {
        return NO;
    }
    
    if (!_backend->start()) {
        _engine->stop();
        return NO;
    }
    
    return YES;
}

- (BOOL)stop {
    if (!_engine || !_backend) {
        return NO;
    }
    
    _backend->stop();
    _engine->stop();
    
    return YES;
}

- (void)shutdown {
    if (_backend) {
        _backend->stop();
        _backend->shutdown();
        delete _backend;
        _backend = nullptr;
    }
    
    if (_engine) {
        _engine->shutdown();
        delete _engine;
        _engine = nullptr;
    }
}

- (NSArray<NSNumber*>*)getLatencyMetrics {
    if (!_engine) {
        return nil;
    }
    
    LatencyMetrics metrics = _engine->getLatencyMetrics();
    
    return @[
        @(metrics.input_latency_ms),
        @(metrics.output_latency_ms),
        @(metrics.total_latency_ms),
        @(metrics.callback_jitter_ms),
        @(metrics.cpu_load)
    ];
}

@end
