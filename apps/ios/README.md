# iOS Audio Engine App

## Building the iOS App

### Prerequisites
- Xcode 14 or later
- macOS Ventura or later
- iOS 14.0+ deployment target

### Build Instructions

1. Open Terminal and navigate to the ios directory:
```bash
cd apps/ios
```

2. Create an Xcode project file or open the existing one
3. Add all source files to the project:
   - AudioEngineApp.swift
   - ContentView.swift
   - ../../platform/ios/ios_audio_backend.mm
   - ../../platform/ios/AudioEngineWrapper.mm
   - ../../core/audio_engine.cpp

4. Configure Build Settings:
   - Add Header Search Paths: `../../core`, `../../platform/ios`
   - Enable C++17: Set C++ Language Dialect to C++17
   - Add Frameworks: AudioToolbox.framework, AVFoundation.framework
   - Other C++ Flags: `-O3 -ffast-math`

5. Build and run on device or simulator

### Manual Build via Command Line

To build manually using xcodebuild:
```bash
xcodebuild -project AudioEngine.xcodeproj -scheme AudioEngine -destination 'platform=iOS Simulator,name=iPhone 14' build
```

## Configuration

Default audio configuration:
- Sample Rate: 48000 Hz
- Buffer Size: 256 frames
- Input Channels: 1
- Output Channels: 2

These can be modified in ContentView.swift in the AudioEngineController class.
