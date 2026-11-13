// ----------------------------------------------------------------------------
//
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
#include <cstddef>

namespace dsp {

/**
 * @brief ADSR-style envelope with exponential slopes.
 */
class Envelope {
  public:
    enum State { Off = 0,
                 Attack,
                 Decay,
                 Sustain,
                 Release,
                 NumStates };
    constexpr static auto ATTACK_TARGET_RATIO        = 0.3f;
    constexpr static auto DECAY_RELEASE_TARGET_RATIO = 0.0001f;
    struct Trigger {
        float attackSeconds  = 0.0f;
        float decaySeconds   = 0.0f;
        float sustainLevel = 1.0f;
        float releaseSeconds = 1.0f;
    };

    Envelope() = default;
    explicit Envelope(const Trigger &trigger);
    void init(const Trigger &trigger);

    [[nodiscard]] State state() const noexcept {
        return currentState;
    }
    void release();
    void release(float seconds);

    float next();
    void  next(float *out, std::size_t count);

    [[nodiscard]] float level() const noexcept {
        return currentLevel;
    }

  private:
    static float calculate(float frames, float targetRatio);

    State currentState{ Attack };
    float currentLevel{ 0.0f };

    float attackFrames;
    float attackCoefficient;
    float attackBase;

    float decayFrames;
    float decayCoefficient;
    float decayBase;

    float releaseFrames;
    float releaseCoefficient;
    float releaseBase;

    float sustainLevel;
};

} // namespace dsp
