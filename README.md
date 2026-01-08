# Cross-Platform Mobile Audio Engine

A low-latency mobile audio engine built in modern C++ for **Android** and **iOS** using native platform audio APIs (AAudio and CoreAudio).
## Screenshots

### Android App Running
![Android Audio Engine Running](docs/images/android-app-running.png)

*The app running on Android showing real-time audio metrics: 20ms output latency, 0.2% CPU load*
## What Is This?

This is a **professional-grade audio foundation** that provides real-time audio input/output capabilities for mobile applications. It handles the complex, platform-specific details of low-latency audio processing, allowing developers to focus on building audio applications rather than wrestling with platform APIs.

### The Essence

At its core, this project is a **cross-platform audio processing pipeline** that:
- Captures audio from device microphones in real-time
- Processes audio with minimal latency (<20ms end-to-end)
- Outputs processed audio to speakers/headphones
- Provides performance monitoring and metrics
- Maintains real-time safety guarantees (critical for audio)

### Why This Exists

Mobile audio programming is notoriously difficult because:
1. Each platform (Android/iOS) has completely different APIs
2. Real-time audio requires expert-level understanding of threading and performance
3. Achieving low latency requires platform-specific optimizations
4. Testing and debugging audio issues is extremely challenging

This engine solves these problems by providing a proven, tested foundation.

## What Can Be Built With This?

This audio engine serves as the foundation for numerous real-world applications:

###  Communication & Voice Applications
- **Voice Chat Apps** (like Discord, TeamSpeak)
- **VoIP Applications** (like WhatsApp calls, Zoom audio)
- **Walkie-Talkie Apps** (push-to-talk communication)
- **Voice Messengers** (record and send voice notes)
- **Conference Call Systems** (multi-party audio mixing)

###  Music & Audio Production
- **Mobile DAWs** (Digital Audio Workstations)
- **Music Synthesizers** (real-time sound generation)
- **Loop Stations** (live audio recording and playback)
- **DJ Apps** (mixing and scratching applications)
- **Audio Samplers** (trigger and play audio samples)

### Recording & Monitoring
- **Voice Recorders** (high-quality audio capture)
- **Podcast Recording Apps** (multi-track recording)
- **Field Recording Tools** (professional audio capture)
- **Audio Meters** (measure and analyze audio levels)
- **Spectrum Analyzers** (visualize audio frequencies)

### Audio Effects & Processing
- **Guitar Amp Simulators** (real-time guitar effects)
- **Vocal Effect Processors** (autotune, reverb, echo)
- **Audio Filters** (equalizers, compressors, limiters)
- **Pitch Shifters** (real-time pitch correction)
- **Audio Enhancement Tools** (noise reduction, clarity)

### Gaming & Interactive
- **Voice Chat for Games** (in-game communication)
- **Spatial Audio Games** (3D positional audio)
- **Music Games** (rhythm games requiring low latency)
- **Audio-Reactive Visualizers** (respond to microphone input)
- **Interactive Soundscapes** (environmental audio)

###  Health & Accessibility
- **Hearing Assistance Apps** (amplification and processing)
- **Tinnitus Masking** (therapeutic audio generation)
- **Voice Therapy Tools** (speech training and feedback)
- **Sleep Sound Generators** (white noise, ambient sounds)
- **Audio Biofeedback** (meditation and relaxation)

### Professional & Technical
- **Audio Testing Tools** (equipment calibration)
- **Sound Level Meters** (SPL measurement)
- **Acoustic Measurement** (room acoustics analysis)
- **Audio Forensics** (recording analysis)
- **Quality Assurance Tools** (audio product testing)

### AI & Machine Learning
- **Voice Recognition** (real-time speech-to-text)
- **Voice Cloning** (AI voice synthesis)
- **Music Generation** (AI-powered composition)
- **Audio Classification** (sound identification)
- **Noise Suppression** (AI-powered cleanup)

## Platform Capabilities

###  What Works on Both Platforms

| Feature | Android | iOS |
|---------|---------|-----|
| Low-latency audio I/O | ✅ | ✅ |
| Real-time processing | ✅ | ✅ |
| 48kHz sample rate | ✅ | ✅ |
| Microphone input | ✅ | ✅ |
| Speaker output | ✅ | ✅ |
| Stereo output | ✅ | ✅ |
| Performance monitoring | ✅ | ✅ |
| Latency measurement | ✅ | ✅ |
| Background audio | ✅ | ✅ |
| Bluetooth audio | ✅ | ✅ |

###  Android-Specific Features
- **AAudio API** (modern, low-latency)
- **OpenSL ES fallback** (for older devices)
- Exclusive sharing mode (minimal latency)
- Direct hardware access
- USB audio device support
- MIDI device integration

###  iOS-Specific Features
- **CoreAudio / RemoteIO** (industry-standard)
- AVAudioSession management
- Audio interruption handling
- AirPlay support
- Hardware routing changes
- Inter-App Audio support

## Real-World Implementation Examples

### Example 1: Voice Chat Application
```cpp
class VoiceChat {
    AudioEngine engine;
    NetworkStream network;
    
    void audioCallback(const float* input, float* output, int32_t frames) {
        network.send(input, frames);
        
        float* received = network.receive();
        if (received) {
            memcpy(output, received, frames * sizeof(float) * 2);
        }
    }
};
```

### Example 2: Guitar Effects Processor
```cpp
class GuitarEffects {
    AudioEngine engine;
    Reverb reverb;
    Distortion distortion;
    
    void audioCallback(const float* input, float* output, int32_t frames) {
        distortion.process(input, output, frames);
        reverb.process(output, output, frames);
    }
};
```

### Example 3: Real-Time Audio Analyzer
```cpp
class AudioAnalyzer {
    AudioEngine engine;
    FFTProcessor fft;
    
    void audioCallback(const float* input, float* output, int32_t frames) {
        auto spectrum = fft.analyze(input, frames);
        updateVisualization(spectrum);
        
        memcpy(output, input, frames * sizeof(float) * 2);
    }
};
```

## Technical Overview

This project demonstrates deep understanding of mobile audio stacks, real-time constraints, and performance optimization. It targets professional use cases including:

- Real-time communications (RTC / VoIP)
- Media and streaming pipelines  
- Embedded / OEM audio systems
- Platform-level Android and iOS audio engineering

## Architecture

```
App UI (Kotlin / Swift)
        ↓
JNI / Obj-C++ Bridge
        ↓
Cross-Platform C++ Audio Core
        ↓
Platform Backends
   ├─ Android: AAudio (NDK)
   └─ iOS: CoreAudio + AVAudioSession
```

## Key Features

- **Low-latency audio processing** with configurable buffer sizes
- **Real-time safe execution** (no allocations or locks in audio callbacks)
- **Cross-platform C++ core** shared between Android and iOS
- **Native platform integration** via AAudio and CoreAudio
- **Performance monitoring** with latency measurement and CPU profiling
- **Minimal UI apps** focused on demonstrating audio system behavior

## Building

### Android

Requires:
- Android Studio Arctic Fox or later
- Android NDK 21+
- CMake 3.18+

```bash
cd apps/android
./gradlew assembleDebug
```

Or open `apps/android` in Android Studio and build normally.

### iOS

Requires:
- Xcode 14+
- macOS Ventura or later
- iOS 14.0+ deployment target

See [apps/ios/README.md](apps/ios/README.md) for detailed build instructions.

## Core Audio Engine

### Configuration

```cpp
AudioConfig config;
config.sample_rate = 48000;
config.buffer_size = 256;
config.input_channels = 1;
config.output_channels = 2;

AudioEngine engine;
engine.initialize(config);
engine.start();
```

### Real-Time Audio Callback

```cpp
void audioCallback(
    const float* input,
    float* output,
    int32_t frames,
    void* user_data
) {
    // Process audio here (real-time safe)
}

engine.setAudioCallback(audioCallback, user_data);
```

## Platform Backends

### Android (AAudio)

- **Low-latency output and input streams**
- Exclusive sharing mode for minimal latency
- Performance mode optimization
- Automatic buffer size negotiation
- JNI bridge for Kotlin integration

Key features:
- 48kHz sample rate
- ~5-10ms typical latency on modern devices
- Real-time callback scheduling

### iOS (CoreAudio + AVAudioSession)

- **RemoteIO Audio Unit** for I/O
- AVAudioSession configuration
- Non-interleaved float format
- Hardware buffer size negotiation
- Objective-C++ bridge for Swift integration

Key features:
- 48kHz sample rate
- ~5-10ms typical latency
- Background audio support
- Interruption handling

## Latency Measurement

Built-in latency testing tools:

```cpp
LatencyTester tester(sample_rate);
tester.startTest();

// In audio callback:
tester.processAudio(input, output, frames, channels);

// Get results:
double avg_latency = tester.getAverageLatency();
double min_latency = tester.getMinLatency();
double max_latency = tester.getMaxLatency();
```

### Measurement Methodology

1. Generate impulse signal on output
2. Detect impulse return on input (loopback required)
3. Measure time delta with high-resolution timestamps
4. Statistical analysis across multiple measurements

## Performance Monitoring

Track CPU usage and callback jitter:

```cpp
PerformanceMonitor monitor;

// In audio callback:
monitor.markCallbackStart();
// ... process audio ...
monitor.markCallbackEnd();

// Get statistics:
auto stats = monitor.getStats();
// stats.avg_cpu_load, stats.peak_cpu_load, stats.avg_jitter_ms
```

## DSP Utilities

Basic DSP building blocks:

- **Gain**: Linear and dB gain control
- **ImpulseGenerator**: Test signal generation
- **PeakDetector**: Threshold-based detection
- Utility functions for dB conversion and sample clipping

## Design Principles

1. **Real-time safety**: No allocations, locks, or blocking operations in audio thread
2. **Platform abstraction**: Common C++ core with thin platform wrappers
3. **Measurable performance**: First-class latency and performance metrics
4. **Minimal dependencies**: Direct platform API usage, no heavy frameworks
5. **Production quality**: Proper error handling, state management, and resource cleanup

## Non-Goals

This project intentionally excludes:

- High-level audio frameworks (JUCE, FMOD, etc.)
- Complex UI/UX work
- Cloud or backend components
- Music production features (these would be built ON TOP of this engine)
- Plugin hosting (but could be added as a layer above)



### Audio Processing Flow

```
Physical Microphone
        ↓
OS Audio Driver (Hardware)
        ↓
Platform API (AAudio/CoreAudio)
        ↓
Native Backend (C++)
        ↓
Audio Engine Core (C++)
        ↓
Your Audio Callback ← INSERT YOUR CODE HERE
        ↓
Audio Engine Core (C++)
        ↓
Native Backend (C++)
        ↓
Platform API (AAudio/CoreAudio)
        ↓
OS Audio Driver (Hardware)
        ↓
Physical Speaker
```

**Total Time**: ~5-20ms (depending on device and configuration)

### Performance Characteristics

| Metric | Target | Typical | Maximum |
|--------|--------|---------|---------|
| End-to-end latency | <20ms | 8-15ms | 30ms |
| CPU usage (idle) | <5% | 2-3% | 10% |
| CPU usage (processing) | <20% | 10-15% | 40% |
| Callback jitter | <1ms | 0.3ms | 2ms |
| Memory usage | <50MB | 20-30MB | 100MB |



## Getting Started Guide

### For Complete Beginners

1. **Clone this repository**
2. **Build the Android or iOS app** (follow build instructions)
3. **Run on a physical device** (simulators have audio limitations)
4. **Study the code in this order**:
   - `core/audio_types.h` - Understand basic types
   - `core/audio_engine.h/cpp` - See the core engine
   - `platform/android/` or `platform/ios/` - Platform integration
   - `apps/android/` or `apps/ios/` - UI integration

### For Intermediate Developers

1. **Modify the audio callback** to add simple processing
2. **Implement a basic audio effect** (e.g., gain, echo)
3. **Add visualization** to the UI (waveform or spectrum)
4. **Experiment with different buffer sizes** and sample rates

### For Advanced Developers

1. **Integrate with existing audio libraries** (e.g., OpenAL, PortAudio)
2. **Add network audio streaming** (WebRTC, custom protocol)
3. **Implement advanced DSP** (FFT, pitch detection, time stretching)
4. **Create a plugin architecture** for audio effects



## License

MIT License - see LICENSE file for details.

Built as a focused portfolio piece demonstrating system-level mobile audio engineering expertise for my CV.

