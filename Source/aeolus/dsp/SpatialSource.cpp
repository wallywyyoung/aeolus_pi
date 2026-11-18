// ----------------------------------------------------------------------------
//
//  Copyright (C) 2025 Wally Young <wallywyyoung@users.noreply.github.com>
//  Copyright (C) 2021 Arthur Benilov <arthur.benilov@gmail.com>
//
//  This program is free software; you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation; either version 3 of the License, or
//  (at your option) any later version.
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with this program.  If not, see <http://www.gnu.org/licenses/>.
//
// ----------------------------------------------------------------------------

#include "aeolus/dsp/SpatialSource.h"
#include "MemoryConstants.h"
#include "aeolus/utilities/SimdUtilities.h"
#include <arm_math.h>
#include <array>
#include <cmath>

void SpatialSource::Position::rotate(const float radians) {
    const float c  = arm_cos_f32(radians);
    const float s  = arm_sin_f32(radians);
    const float x2 = c * x - s * y;
    const float y2 = s * x + c * y;
    x              = x2;
    y              = y2;
}

float SpatialSource::Position::distanceTo(const Position &other) const noexcept {
    float out{};
    arm_sqrt_f32((other.x - x) * (other.x - x) + (other.y - y) * (other.y - y), &out);
    return out;
}

float SpatialSource::Position::angleTo(const Position &other) const noexcept {
    float out1{}, out2{};
    arm_atan2_f32(other.y, other.x, &out1);
    arm_atan2_f32(y, x, &out2);
    return out1 - out2;
}

void SpatialSource::init(const uint32_t note, const float fd, const float fn) {
    reset();
    const auto offset = PIPE_SPACING_METRES_PER_SEMITONE * fd / fn * static_cast<float>(std::abs(static_cast<int>(note) - CENTRE_NOTE));
    sourcePosition.x  = std::min(offset, MAX_SOURCE_OFFSET_METRES) * (note % 2 != 0 ? 1.0F : -1.0F);
    sourcePosition.y  = PIPE_HEIGHT_METRES;
    recalculate();
}

void SpatialSource::reset() {
    delayLine.reset();
    lowPassFilterL.reset();
    lowPassFilterR.reset();
}

void SpatialSource::process(const std::array<float, BLOCK_FRAMES> &in, StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &out) {
    auto l = out.getWritePointer(0);
    auto r = out.getWritePointer(1);
    delayLine.process(in, l, r, leftDelayFrames, rightDelayFrames);
    lowPassFilterL.process(l, l);
    lowPassFilterR.process(r, r);
    SimdUtilities::multiplyFactor(l, BLOCK_FRAMES, leftGain);
    SimdUtilities::multiplyFactor(r, BLOCK_FRAMES, rightGain);
}

static float cutoffHzAtDistance(const float metres) {
    const float in{ -0.09f * metres };
    float       out{};
    arm_vexp_f32(&in, &out, 1);
    return 22.0e3f * out;
}

void SpatialSource::recalculate() {
    static constexpr auto SOUND_SECONDS_PER_METRE = 1.0f / 343.0f; // [s/m] @ 20 deg C

    Position left{ -0.5f * listenerLeftRightSpacingMetres, 0.0f };
    Position right{ 0.5f * listenerLeftRightSpacingMetres, 0.0f };
    left.rotate(listenerOrientationRadians);
    right.rotate(listenerOrientationRadians);

    const Position sourceRelativeToListener{ sourcePosition.x - listenerPosition.x, sourcePosition.y - listenerPosition.y };
    const float    leftAngleRadians  = left.angleTo(sourceRelativeToListener);
    const float    rightAngleRadians = right.angleTo(sourceRelativeToListener);

    left.x += listenerPosition.x;
    left.y += listenerPosition.y;
    right.x += listenerPosition.x;
    right.y += listenerPosition.y;

    const auto leftDistance  = sourcePosition.distanceTo(left);
    const auto rightDistance = sourcePosition.distanceTo(right);
    leftDelayFrames          = static_cast<uint32_t>(roundf((leftDistance - PIPE_HEIGHT_METRES) * SAMPLE_RATE_F * SOUND_SECONDS_PER_METRE));
    rightDelayFrames         = static_cast<uint32_t>(roundf((rightDistance - PIPE_HEIGHT_METRES) * SAMPLE_RATE_F * SOUND_SECONDS_PER_METRE));

    constexpr auto att = 0.7f; // [0..1]

    // Angular attenuation
    leftGain  = 0.5f * att * (arm_cos_f32(leftAngleRadians) + 1.0f) + 1.0f - att;
    rightGain = 0.5f * att * (arm_cos_f32(rightAngleRadians) + 1.0f) + 1.0f - att;

    lowPassFilterL.calculateCoefficients(cutoffHzAtDistance(leftDistance));
    lowPassFilterR.calculateCoefficients(cutoffHzAtDistance(rightDistance));
}

[[nodiscard]] uint32_t SpatialSource::getPostFxFrames() const {
    return std::max(leftDelayFrames, rightDelayFrames);
}
