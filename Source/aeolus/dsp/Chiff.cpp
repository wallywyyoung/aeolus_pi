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

#include "aeolus/dsp/Chiff.h"
#include "RandomTable.h"
#include <array>
#include <random>

void Chiff::process(const PipeState &state, std::array<float, PROCESS_FRAMES_SIZE> &buffer) {
    if (state.envelopeState == PipeState::OVER) {
        framesUntilRelease -= std::min(framesUntilRelease, static_cast<size_t>(PROCESS_FRAMES_SIZE));
    }

    delayLine.process(buffer, chiffDelayFrameCount);
    for (float &sample : buffer) {
        sample *= state.outputGain;
    }

    const bool chiffSounding      = gain > 0.0F && envelope.state() != dsp::Envelope::Off && (envelope.state() < dsp::Envelope::Sustain || envelope.level() * gain >= SILENT_LEVEL);
    const bool turbulenceSounding = gain > 0.0F && noiseEnvelope.state() != dsp::Envelope::Off;
    if (!chiffSounding && !turbulenceSounding) {
        return;
    }

    std::array<float, PROCESS_FRAMES_SIZE> turbulenceLevels;
    noiseEnvelope.next(turbulenceLevels.data(), PROCESS_FRAMES_SIZE);
    SimdUtilities::multiplyFactor(turbulenceLevels.data(), PROCESS_FRAMES_SIZE, gain);
    SimdUtilities::multiplyRandomEnvelopeAdditive(buffer, turbulenceLevels.data());

    if (!chiffSounding) {
        return;
    }

    std::array<float, PROCESS_FRAMES_SIZE> chiffLevels;
    std::array<float, PROCESS_FRAMES_SIZE> delayed;
    envelope.next(chiffLevels.data(), PROCESS_FRAMES_SIZE);

    const auto noise = RandomTable::getInstance().getRandoms<PROCESS_FRAMES_SIZE>();
    std::copy_n(noise, PROCESS_FRAMES_SIZE, swapBuffer.begin());
    std::copy_n(noise, PROCESS_FRAMES_SIZE, delayed.begin());
    pipeResonator.processLerpMono(delayed, resonatorDelay);
    SimdUtilities::add(swapBuffer.data(), delayed.data(), PROCESS_FRAMES_SIZE);
    lowPassFilter.process(swapBuffer.data(), swapBuffer.data());
    SimdUtilities::multiplyFactorEnvelopeAdditive(buffer, swapBuffer, gain * state.outputGain, chiffLevels.data());
}