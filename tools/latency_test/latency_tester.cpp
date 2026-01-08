#include "latency_tester.h"
#include <cmath>
#include <numeric>
#include <algorithm>
#include <cstring>

namespace audio {
namespace tools {

LatencyTester::LatencyTester(int32_t sample_rate)
    : sample_rate_(sample_rate)
    , impulse_gen_(sample_rate)
{
    results_.reserve(100);
}

LatencyTester::~LatencyTester() = default;

void LatencyTester::startTest() {
    test_running_ = true;
    waiting_for_response_ = false;
    peak_detector_.reset();
}

void LatencyTester::stopTest() {
    test_running_ = false;
    waiting_for_response_ = false;
}

void LatencyTester::processAudio(const Sample* input, Sample* output, int32_t frames, int32_t channels) {
    if (!test_running_) {
        if (output) {
            std::memset(output, 0, frames * channels * sizeof(Sample));
        }
        return;
    }

    if (!waiting_for_response_) {
        impulse_gen_.trigger();
        impulse_time_ = std::chrono::high_resolution_clock::now();
        waiting_for_response_ = true;
        peak_detector_.reset();
    }

    if (output) {
        impulse_gen_.process(output, frames, channels);
    }

    if (input && waiting_for_response_) {
        bool detected = peak_detector_.process(input, frames, channels, kDetectionThreshold);
        
        if (detected) {
            auto detection_time = std::chrono::high_resolution_clock::now();
            auto delta = std::chrono::duration_cast<std::chrono::microseconds>(
                detection_time - impulse_time_
            );
            
            LatencyTestResult result;
            result.latency_ms = delta.count() / 1000.0;
            result.timestamp_us = std::chrono::duration_cast<std::chrono::microseconds>(
                detection_time.time_since_epoch()
            ).count();
            result.valid = true;
            
            results_.push_back(result);
            waiting_for_response_ = false;
        }
    }
}

double LatencyTester::getAverageLatency() const {
    if (results_.empty()) {
        return 0.0;
    }
    
    double sum = 0.0;
    for (const auto& result : results_) {
        if (result.valid) {
            sum += result.latency_ms;
        }
    }
    
    return sum / results_.size();
}

double LatencyTester::getMinLatency() const {
    if (results_.empty()) {
        return 0.0;
    }
    
    double min_val = results_[0].latency_ms;
    for (const auto& result : results_) {
        if (result.valid && result.latency_ms < min_val) {
            min_val = result.latency_ms;
        }
    }
    
    return min_val;
}

double LatencyTester::getMaxLatency() const {
    if (results_.empty()) {
        return 0.0;
    }
    
    double max_val = results_[0].latency_ms;
    for (const auto& result : results_) {
        if (result.valid && result.latency_ms > max_val) {
            max_val = result.latency_ms;
        }
    }
    
    return max_val;
}

double LatencyTester::getStdDeviation() const {
    if (results_.size() < 2) {
        return 0.0;
    }
    
    double mean = getAverageLatency();
    double variance = 0.0;
    
    for (const auto& result : results_) {
        if (result.valid) {
            double diff = result.latency_ms - mean;
            variance += diff * diff;
        }
    }
    
    variance /= results_.size();
    return std::sqrt(variance);
}

void LatencyTester::reset() {
    results_.clear();
    test_running_ = false;
    waiting_for_response_ = false;
    peak_detector_.reset();
}

PerformanceMonitor::PerformanceMonitor() {
    cpu_loads_.reserve(kMaxSamples);
    jitters_.reserve(kMaxSamples);
}

void PerformanceMonitor::markCallbackStart() {
    callback_start_time_ = std::chrono::high_resolution_clock::now();
    
    if (!first_callback_) {
        auto delta = std::chrono::duration_cast<std::chrono::microseconds>(
            callback_start_time_ - last_callback_time_
        );
        double jitter_ms = delta.count() / 1000.0;
        
        if (jitters_.size() < kMaxSamples) {
            jitters_.push_back(jitter_ms);
        }
    } else {
        first_callback_ = false;
    }
    
    last_callback_time_ = callback_start_time_;
}

void PerformanceMonitor::markCallbackEnd() {
    auto callback_end_time = std::chrono::high_resolution_clock::now();
    auto processing_time = std::chrono::duration_cast<std::chrono::microseconds>(
        callback_end_time - callback_start_time_
    );
    
    double cpu_load = (double)processing_time.count() / 1000.0;
    
    if (cpu_loads_.size() < kMaxSamples) {
        cpu_loads_.push_back(cpu_load);
    }
    
    callback_count_++;
}

double PerformanceMonitor::getAverageCpuLoad() const {
    if (cpu_loads_.empty()) {
        return 0.0;
    }
    
    return std::accumulate(cpu_loads_.begin(), cpu_loads_.end(), 0.0) / cpu_loads_.size();
}

double PerformanceMonitor::getPeakCpuLoad() const {
    if (cpu_loads_.empty()) {
        return 0.0;
    }
    
    return *std::max_element(cpu_loads_.begin(), cpu_loads_.end());
}

double PerformanceMonitor::getAverageJitter() const {
    if (jitters_.empty()) {
        return 0.0;
    }
    
    return std::accumulate(jitters_.begin(), jitters_.end(), 0.0) / jitters_.size();
}

PerformanceMonitor::Stats PerformanceMonitor::getStats() const {
    Stats stats;
    stats.avg_cpu_load = getAverageCpuLoad();
    stats.peak_cpu_load = getPeakCpuLoad();
    stats.avg_jitter_ms = getAverageJitter();
    stats.peak_jitter_ms = jitters_.empty() ? 0.0 : *std::max_element(jitters_.begin(), jitters_.end());
    stats.callback_count = callback_count_;
    return stats;
}

void PerformanceMonitor::reset() {
    cpu_loads_.clear();
    jitters_.clear();
    callback_count_ = 0;
    first_callback_ = true;
}

}
}
