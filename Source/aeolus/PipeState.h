// ----------------------------------------------------------------------------
//
//  Copyright (C) 2025 Wally Young <wallywyyoung@users.noreply.github.com>
//  Copyright (C) 2021 Arthur Benilov <arthur.benilov@gmail.com>
//  Copyright (C) 2003-2013 Fons Adriaensen <fons@linuxaudio.org>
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

#include "MemoryConstants.h"
#include "aeolus/StaticPipe.h"

class alignas(64) PipeState {
    static constexpr auto WANDER_RATE_PER_BLOCK = 0.0005F;
    static constexpr auto WANDER_SPAN           = 0.05F;
    static constexpr auto FRACTION_BITS         = 32U;
    static constexpr auto FRAMES_TO_FIXED       = static_cast<double>(1ULL << FRACTION_BITS);
    static constexpr auto FIXED_TO_FRAMES       = 1.0F / static_cast<float>(1ULL << FRACTION_BITS);
    float                *loopEnd{};   // Unchanging Data
    float                *loopStart{}; // Unchanging Data
    float                *position{};
    uint32_t              positionFraction{};
    float                 pitchWander{};
    float                 gain{};
    float                 chiffGain{};
    float                 instability{};          // Unchanging Data
    float                 releaseDecayPerBlock{}; // Unchanging Data
    float                 releaseDetuneStep{};    // Unchanging Data
    uint16_t              loopFrames{};           // Unchanging Data
    uint16_t              remainingReleaseBlocks{};
    uint8_t               sampleStep{}; // Unchanging Data
    uint8_t               note{};       // Unchanging Data
  public:
    enum EnvelopeState : uint8_t { OVER,
                                   ATTACK,
                                   RELEASE };
    EnvelopeState envelopeState{};
    float         outputGain{};

    PipeState() = default;
    bool                   operator==(const PipeState &other) const;
    void                   init(const StaticPipe *staticPipe, float newOutputGain, float newChiffGain);
    [[nodiscard]] uint32_t getNote() const;
    void                   playMono(std::array<float, BLOCK_FRAMES> &out);
};
