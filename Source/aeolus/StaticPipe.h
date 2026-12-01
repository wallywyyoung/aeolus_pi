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

#include "aeolus/AddSynth.h"
#include <memory>

/**
 * @brief Single pipe wavetable.
 *
 * This class represents a single pipe mapped to a model (additive synth),
 * note, and frequency.
 */
class StaticPipe final {
  public:
    StaticPipe() = delete;
    StaticPipe(const std::shared_ptr<AddSynth> &model, uint32_t note, float freq);
    StaticPipe(const StaticPipe &other) = delete;
    ~StaticPipe()                       = default;

    [[nodiscard]] std::shared_ptr<AddSynth> getModel() const noexcept {
        return model;
    }
    [[nodiscard]] uint32_t getNote() const noexcept {
        return note + model->getNoteMinimum();
    }
    [[nodiscard]] float getPipeHz() const noexcept;

    void generateWavetable();

  private:
    struct LoopSize {
        uint32_t length;
        uint32_t cycles;
    };
    static constexpr auto     CENTS_IN_OCTAVE            = 1200.0f;
    static constexpr auto     AUDIBLE_THRESHOLD_DB       = -40.0f;
    static constexpr auto     HARMONIC_SKIP_THRESHOLD_DB = -80.0f;
    static constexpr auto     DECIBEL_TO_LINEAR_APPROX   = 0.1661f;
    static LoopSize           calculateLoopLength(float targetFrequencyHz, uint32_t sampleStep);
    static void               attgain(float *att, uint32_t n, float p);
    static float              exp2ap(float x);
    std::shared_ptr<AddSynth> model;
    uint32_t                  note;
    float                     frequencyHz;
    uint32_t                  attackFrames;         // _l0
    uint32_t                  sampleStep;           // _k_s
    uint32_t                  releaseBlocks;        // _k_r
    float                     releaseDecayPerBlock; // _m_r
    float                     releaseDetuneStep;     // _d_r
    float                     instability;          // _d_p
    float                    *attackStart;          // _p0
    float                    *loopStart;            // _p1
    float                    *loopEnd;              // _p2

    friend class PipeState;
};
