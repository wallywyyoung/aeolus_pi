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
    const auto radiansPerHz     = 2.0F * std::numbers::pi_v<float> * SAMPLE_RATE_R;
    const auto cutoffRadians    = radiansPerHz * cutoffHz;
    const auto alpha            = std::sin(cutoffRadians) / (2.0F * BUTTERWORTH_QUALITY_FACTOR);
    const auto cosCutoffRadians = std::cos(cutoffRadians);
    const auto oneSampleDelay   = std::polar(1.0F, -radiansPerHz * frequencyHz);
    const auto twoSampleDelay   = oneSampleDelay * oneSampleDelay;
    const auto numerator        = 0.5F * (1.0F - cosCutoffRadians) * (1.0F + 2.0F * oneSampleDelay + twoSampleDelay);
    const auto denominator      = (1.0F + alpha) - 2.0F * cosCutoffRadians * oneSampleDelay + (1.0F - alpha) * twoSampleDelay;
    return std::abs(numerator / denominator);
}
