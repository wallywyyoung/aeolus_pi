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

#include "MemoryConstants.h"
#include "aeolus/PipeState.h"
#include "aeolus/StaticPipe.h"
#include "aeolus/dsp/DelayLineStatic.h"
#include "aeolus/dsp/Envelope.h"
#include "aeolus/dsp/LowPassFilter.h"

/**
 * @brief Pipe wind attack chiff model.
 */
class Chiff {
  public:
    Chiff() = default;
    // TODO: Test chiff audio.
    void init(const float &frequencyHz, const float &chiffGain, const size_t &surroundingFrames) {
        delayLine.reset();
        pipeResonator.reset();
        lowPassFilter.reset();
        const auto periodSeconds = 1.0F / frequencyHz;
        resonatorDelayFrames           = SAMPLE_RATE_F * periodSeconds;
        lowPassFilter.calculateCoefficients(std::fmin(MAX_FRACTION_OF_SAMPLE_RATE * SAMPLE_RATE_F, frequencyHz * 4.0F));
        envelope.init({ .attackSeconds = 5.0f * periodSeconds, .decaySeconds = 100.0f * periodSeconds, .sustainLevel = 0.01f, .releaseSeconds = 100.0f * periodSeconds });
        noiseEnvelope.init(TURBULENCE_TRIGGER);
        chiffDelayFrameCount = static_cast<size_t>(std::min<float>(static_cast<float>(DELAY_LINE_FRAMES - BLOCK_FRAMES), 0.5f * periodSeconds * SAMPLE_RATE_F));
        framesUntilRelease   = surroundingFrames + OUTPUT_CHANNELS * chiffDelayFrameCount;
        gain                 = chiffGain;
    }

    void process(const PipeState &state, std::array<float, BLOCK_FRAMES> &buffer);
    void release() {
        noiseEnvelope.release();
        envelope.release();
    }
    [[nodiscard]] size_t getDelaySampleCount() const {
        return chiffDelayFrameCount;
    }
    [[nodiscard]] bool isOver() const noexcept {
        return framesUntilRelease == 0;
    }

  private:
    constexpr static size_t                                     DELAY_LINE_FRAMES     = 2048;
    constexpr static size_t                                     RESONATOR_LINE_FRAMES = 4096;
    DelayLineStatic<DELAY_LINE_FRAMES, BLOCK_FRAMES>     delayLine{};
    DelayLineStatic<RESONATOR_LINE_FRAMES, BLOCK_FRAMES> pipeResonator{};
    constexpr static dsp::Envelope::Trigger                     TURBULENCE_TRIGGER{ 0.01F, 0.0F, 1.0F, 0.02F }; // 10ms in, held, 20ms out
    constexpr static float                                      SILENT_GAIN = 1e-5F;
    LowPassFilter                                               lowPassFilter{};
    dsp::Envelope                                               noiseEnvelope{
        { TURBULENCE_TRIGGER }
    };
    dsp::Envelope                          envelope{};
    float                                  gain{};
    float                                  resonatorDelayFrames{};
    size_t                                 chiffDelayFrameCount{};
    size_t                                 framesUntilRelease{}; ///< Counter to account for the delayed sound before recycling the voice.
    std::array<float, BLOCK_FRAMES> swapBuffer{};
};