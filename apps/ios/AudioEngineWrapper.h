//
//  AudioEngineWrapper.h
//  Cross-Platform Mobile Audio Engine
//
//  Objective-C++ wrapper for exposing the C++ audio engine to Swift
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

@interface AudioEngineWrapper : NSObject

- (BOOL)initializeWithSampleRate:(int32_t)sampleRate
                      bufferSize:(int32_t)bufferSize
                   inputChannels:(int32_t)inputChannels
                  outputChannels:(int32_t)outputChannels;
- (BOOL)start;
- (BOOL)stop;
- (void)shutdown;
- (NSArray<NSNumber*>*)getLatencyMetrics;

@end

NS_ASSUME_NONNULL_END
