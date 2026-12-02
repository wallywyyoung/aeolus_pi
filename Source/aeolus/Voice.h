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
// ---------------------------------------------------------------------------

#pragma once

#include "aeolus/PipeState.h"
#include "aeolus/dsp/Chiff.h"
#include "aeolus/dsp/SpatialSource.h"
#include <limits>

/**
 * @brief Single voice associated with a single pipe.
 */
class Voice {
    constexpr static auto CHIFF_ROLLOFF_HZ     = 3000.0F;
    constexpr static auto BASE_CHIFF_INTENSITY = 0.02F;

    PipeState                       state{};               ///< Pipe state associated with this voice.
    uint32_t                        stopIndex{ SENTINEL }; /// Index of the stop associated with this voice. This is used to tell which stops are voiced.
    std::array<float, BLOCK_FRAMES> buffer{ 0.0f };
    SpatialSource                   spatialSource{}; /// Stereo spatial modeller.
    Chiff                           chiff{};         /// Attack chiff.
  public:
    static constexpr auto SENTINEL = std::numeric_limits<uint32_t>::max();
    Voice()                        = default;
    void init(const std::shared_ptr<StaticPipe> &staticPipe, float outputGain, float chiffGain, uint32_t newStopIndex);
    void clearDelayLines();
    void release();
    void process(StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &out);

    [[nodiscard]] bool     isOver() const noexcept;
    [[nodiscard]] bool     isActive() const noexcept;
    [[nodiscard]] bool     isActiveForStopNote(uint32_t thisStopIndex, uint32_t note) const noexcept;
    [[nodiscard]] uint32_t getNote() const;
    [[nodiscard]] uint32_t getStopIndex() const noexcept {
        return stopIndex;
    }
};
