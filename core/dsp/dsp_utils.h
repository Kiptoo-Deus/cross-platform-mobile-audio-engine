#pragma once

#include "../audio_types.h"
#include <cmath>
#include <algorithm>

namespace audio {
namespace dsp {

class Gain {
public:
    Gain(float gain_db = 0.0f) {
        setGainDb(gain_db);
    }

    void setGainDb(float db) {
        gain_linear_ = std::pow(10.0f, db / 20.0f);
    }

    void setGainLinear(float linear) {
        gain_linear_ = linear;
    }

    float getGainDb() const {
        return 20.0f * std::log10(gain_linear_);
    }

    float getGainLinear() const {
        return gain_linear_;
    }

    void process(const Sample* input, Sample* output, int32_t frames, int32_t channels) {
        for (int32_t i = 0; i < frames * channels; ++i) {
            output[i] = input[i] * gain_linear_;
        }
    }

    void processInPlace(Sample* buffer, int32_t frames, int32_t channels) {
        for (int32_t i = 0; i < frames * channels; ++i) {
            buffer[i] *= gain_linear_;
        }
    }

private:
    float gain_linear_{1.0f};
};

class ImpulseGenerator {
public:
    ImpulseGenerator(int32_t sample_rate) 
        : sample_rate_(sample_rate) {}

    void trigger() {
        triggered_ = true;
        sample_count_ = 0;
    }

    bool isTriggered() const {
        return triggered_;
    }

    void process(Sample* output, int32_t frames, int32_t channels) {
        for (int32_t i = 0; i < frames; ++i) {
            Sample value = 0.0f;
            
            if (triggered_ && sample_count_ == 0) {
                value = 1.0f;
            }
            
            for (int32_t ch = 0; ch < channels; ++ch) {
                output[i * channels + ch] = value;
            }
            
            if (triggered_) {
                sample_count_++;
                if (sample_count_ >= sample_rate_) {
                    triggered_ = false;
                }
            }
        }
    }

private:
    int32_t sample_rate_;
    bool triggered_{false};
    int32_t sample_count_{0};
};

class PeakDetector {
public:
    void reset() {
        peak_ = 0.0f;
        detected_ = false;
    }

    bool process(const Sample* input, int32_t frames, int32_t channels, float threshold = 0.5f) {
        for (int32_t i = 0; i < frames * channels; ++i) {
            float abs_sample = std::abs(input[i]);
            if (abs_sample > peak_) {
                peak_ = abs_sample;
            }
            if (abs_sample > threshold && !detected_) {
                detected_ = true;
                return true;
            }
        }
        return false;
    }

    float getPeak() const {
        return peak_;
    }

    bool wasDetected() const {
        return detected_;
    }

private:
    float peak_{0.0f};
    bool detected_{false};
};

inline float dbToLinear(float db) {
    return std::pow(10.0f, db / 20.0f);
}

inline float linearToDb(float linear) {
    return 20.0f * std::log10(std::max(linear, 1e-10f));
}

inline Sample clipSample(Sample value, Sample min = -1.0f, Sample max = 1.0f) {
    return std::clamp(value, min, max);
}

}
}
