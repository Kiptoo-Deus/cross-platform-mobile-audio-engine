#pragma once

#include "../../core/audio_engine.h"
#include "../../core/dsp/dsp_utils.h"
#include <chrono>
#include <vector>
#include <string>

namespace audio {
namespace tools {

struct LatencyTestResult {
    double latency_ms;
    int64_t timestamp_us;
    bool valid;
};

class LatencyTester {
public:
    LatencyTester(int32_t sample_rate);
    ~LatencyTester();

    void startTest();
    void stopTest();
    bool isTestRunning() const { return test_running_; }

    void processAudio(const Sample* input, Sample* output, int32_t frames, int32_t channels);

    std::vector<LatencyTestResult> getResults() const { return results_; }
    double getAverageLatency() const;
    double getMinLatency() const;
    double getMaxLatency() const;
    double getStdDeviation() const;

    void reset();

private:
    int32_t sample_rate_;
    bool test_running_{false};
    
    dsp::ImpulseGenerator impulse_gen_;
    dsp::PeakDetector peak_detector_;

    std::chrono::high_resolution_clock::time_point impulse_time_;
    bool waiting_for_response_{false};

    std::vector<LatencyTestResult> results_;

    static constexpr int32_t kTestIntervalMs = 2000;
    static constexpr float kDetectionThreshold = 0.3f;
};

class PerformanceMonitor {
public:
    PerformanceMonitor();

    void markCallbackStart();
    void markCallbackEnd();

    double getAverageCpuLoad() const;
    double getPeakCpuLoad() const;
    double getAverageJitter() const;

    struct Stats {
        double avg_cpu_load;
        double peak_cpu_load;
        double avg_jitter_ms;
        double peak_jitter_ms;
        int64_t callback_count;
    };

    Stats getStats() const;
    void reset();

private:
    std::chrono::high_resolution_clock::time_point callback_start_time_;
    std::chrono::high_resolution_clock::time_point last_callback_time_;
    
    std::vector<double> cpu_loads_;
    std::vector<double> jitters_;
    
    int64_t callback_count_{0};
    bool first_callback_{true};
    
    static constexpr size_t kMaxSamples = 1000;
};

}
}
