//
// Created by Wally Young on 11/15/25.
//

#include "LowPassFilter.h"
#include "MemoryConstants.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>

static constexpr auto BUTTERWORTH_QUALITY_FACTOR = std::numbers::sqrt2_v<float> / 2.0F;

void LowPassFilter::reset() {
    std::fill_n(state, 2, 0.0f);
}

void LowPassFilter::calculateCoefficients(const float cutoffHz) {
    constexpr auto q2r   = 1.0F / (BUTTERWORTH_QUALITY_FACTOR * 2.0f);
    const auto     w0    = 2.0f * std::numbers::pi_v<float> * cutoffHz * SAMPLE_RATE_R;
    const auto     alpha = arm_sin_f32(w0) * q2r;
    const auto     cosW0 = arm_cos_f32(w0);
    coefficients[0]      = (1.0f - cosW0) * 0.5f;   // b0
    coefficients[1]      = 1.0f - cosW0;            // b1
    coefficients[2]      = coefficients[0];         // b2
    coefficients[3]      = -1.0f * (-2.0f * cosW0); // a1
    coefficients[4]      = -1.0f * (1.0f - alpha);  // a2
    const auto a0r       = 1.0f / (1.0f + alpha);   // a0
    for (auto &coefficient : coefficients) {
        coefficient *= a0r;
    }
    if (biquadInstance.pCoeffs != nullptr) {
        return;
    }
    arm_biquad_cascade_df2T_init_f32(&biquadInstance, 1, coefficients, state);
}

void LowPassFilter::process(const float32_t *in, float *out) {
    arm_biquad_cascade_df2T_f32(&biquadInstance, in, out, BLOCK_FRAMES);
}

float LowPassFilter::magnitude(const float cutoffHz, const float frequencyHz) {
    constexpr auto q2r         = 1.0 / (0.7073 * 2.0);
    const auto     w0          = 2.0 * std::numbers::pi * static_cast<double>(cutoffHz) * static_cast<double>(SAMPLE_RATE_R);
    const auto     alpha       = std::sin(w0) * q2r;
    const auto     cosW0       = std::cos(w0);
    const auto     z1          = std::polar(1.0, -2.0 * std::numbers::pi * static_cast<double>(frequencyHz) * static_cast<double>(SAMPLE_RATE_R));
    const auto     numerator   = 0.5 * (1.0 - cosW0) * (1.0 + 2.0 * z1 + z1 * z1);
    const auto     denominator = (1.0 + alpha) - 2.0 * cosW0 * z1 + (1.0 - alpha) * z1 * z1;
    return static_cast<float>(std::abs(numerator / denominator));
}
