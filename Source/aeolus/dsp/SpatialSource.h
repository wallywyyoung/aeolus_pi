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

#pragma once

#include "StaticAudioBuffer.h"
#include "aeolus/dsp/DelayLine.h"

/**
 * @brief Sound source spatial modeller.
 *
 * This class take mono audio source and models a stereo output
 * based on the source and listener relative positions.
 * All positioning is performed in 2D space. Positions are specified in meters.
 */
class SpatialSource {
  public:
    struct Position {
        float               x;
        float               y;
        void                rotate(float radians);
        [[nodiscard]] float distanceTo(const Position &other) const noexcept;
        [[nodiscard]] float angleTo(const Position &other) const noexcept;
    };

    SpatialSource() = default;

    void                       init(uint32_t note, float fd, float fn);
    void                       clearDelayLines();
    void                       process(const std::array<float, BLOCK_FRAMES> &in, StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &out);
    void                       recalculate();
    [[nodiscard]] uint32_t     getPostFxFrames() const;
    [[nodiscard]] static float filterCutoffHz(uint32_t note, float fd, float fn);

  private:
    constexpr static auto PIPE_SPACING_METRES_PER_SEMITONE = 0.15f;
    constexpr static auto CENTRE_NOTE                      = 65;
    constexpr static auto PIPE_HEIGHT_METRES               = 5.0f;
    constexpr static auto MAX_SOURCE_OFFSET_METRES         = 5.0f;

    Position sourcePosition;
    Position listenerPosition{ 0.0f, 0.0f };
    float    listenerOrientationRadians{ 0.0f };
    float    listenerLeftRightSpacingMetres{ 0.3f };

    DelayLine delayLine{};
    uint32_t  leftDelayFrames{};
    uint32_t  rightDelayFrames{};
    float     leftGain{};
    float     rightGain{};
    float     cutoffHz{};
};
