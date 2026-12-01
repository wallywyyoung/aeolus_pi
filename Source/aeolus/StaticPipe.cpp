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

#include "aeolus/StaticPipe.h"
#include "MemoryConstants.h"
#include "WavetableMemoryManager.h"
#include "aeolus/dsp/LowPassFilter.h"
#include "aeolus/dsp/SpatialSource.h"
#include <arm_math.h>
#include <iostream>
#include <memory>
#include <numbers>
#include <random>
#include <vector>

StaticPipe::StaticPipe(const std::shared_ptr<AddSynth> &model, uint32_t note, const float freq)
    : model(model),
      note(note),
      frequencyHz(freq) {
}

float StaticPipe::getPipeHz() const noexcept {
    return frequencyHz;
}

void StaticPipe::generateWavetable() {
    thread_local std::random_device             rnd;
    thread_local std::mt19937                   gen(rnd());
    thread_local std::uniform_real_distribution dist(-1.0f, 1.0f);

    float attackSeconds = model->getNoteAttackSeconds(note);

    for (auto harmonic = 0U; harmonic < HarmonicRankCurves::HARMONICS_COUNT; ++harmonic) {
        if (const auto harmonicAttack = model->getHarmonicAttackSeconds(harmonic, note); harmonicAttack > attackSeconds) {
            attackSeconds = harmonicAttack;
        }
    }

    // Attack length aligned to the processing subframes
    attackFrames = static_cast<uint32_t>(std::lround(SAMPLE_RATE_F * attackSeconds));
    attackFrames = (attackFrames + BLOCK_FRAMES - 1U) & ~(BLOCK_FRAMES - 1U);

    // Target frequency in Hz - keep in Hz throughout most calculations
    const float targetFrequencyHz = frequencyHz + model->getNoteFrequencyOffset(note) + model->getNoteRandomisation(note) * dist(gen);

    // Convert to normalized frequency (cycles per sample) only when needed for phase calculations
    const float targetCyclesPerFrame = targetFrequencyHz * SAMPLE_RATE_R;

    // Attack frequency (detuned) in Hz
    const float attackFrequencyHz    = targetFrequencyHz * exp2ap(model->getNoteAttackDetuneCents(note) / CENTS_IN_OCTAVE);
    const float attackCyclesPerFrame = attackFrequencyHz * SAMPLE_RATE_R;

    // Find the highest significant harmonic frequency in Hz to determine anti-aliasing
    float highestHarmonicFreqHz = 0.0f;
    for (auto harmonic = 0U; harmonic < HarmonicRankCurves::HARMONICS_COUNT; ++harmonic) {
        const float harmonicFreqHz = static_cast<float>(harmonic + 1) * targetFrequencyHz;
        if (harmonicFreqHz > SAMPLE_RATE_F * 0.45f) { // Stop before Nyquist with margin
            break;
        }
        if (model->getHarmonicLevelDb(harmonic, note) >= AUDIBLE_THRESHOLD_DB) {
            highestHarmonicFreqHz = harmonicFreqHz;
        }
    }

    // Improved anti-aliasing: oversample based on highest harmonic frequency
    if (highestHarmonicFreqHz > SAMPLE_RATE_F * 0.35f) {
        sampleStep = 4; // Heavy oversampling for very high frequencies
    } else if (highestHarmonicFreqHz > SAMPLE_RATE_F * 0.25f) {
        sampleStep = 3;
    } else if (highestHarmonicFreqHz > SAMPLE_RATE_F * 0.15f) {
        sampleStep = 2;
    } else {
        sampleStep = 1;
    }

    auto [loopLength, cycles] = calculateLoopLength(targetFrequencyHz, sampleStep);
    assert(loopLength > 0);
    assert(cycles > 0);

    if (loopLength < sampleStep * BLOCK_FRAMES) {
        const auto k = (sampleStep * BLOCK_FRAMES - 1U) / loopLength + 1U;
        loopLength *= k;
        cycles *= k;
    }

    const auto wavetableFrames = attackFrames + loopLength + sampleStep * (BLOCK_FRAMES + 4U);
    attackStart                = WavetableMemoryManager::allocateWavetable(wavetableFrames);
    std::fill_n(attackStart, wavetableFrames, 0.0f);
    loopStart = attackStart + attackFrames;
    loopEnd   = loopStart + loopLength;

    std::vector<float> phaseSteps(wavetableFrames);
    std::vector<float> att{};

    const auto decayBlocks = ceilf(model->getNoteDecaySeconds(note) * SAMPLE_RATE_F / BLOCK_FRAMES) + 1.0F;
    releaseDecayPerBlock   = 1.0f - powf(0.1f, 1.0f / decayBlocks);
    releaseBlocks          = static_cast<uint32_t>(3.0F * decayBlocks);
    releaseDetuneStep      = static_cast<float>(sampleStep) * (exp2ap(model->getNoteDecayDetuneCents(note) / CENTS_IN_OCTAVE) - 1.0f);
    instability            = model->getNoteInstability(note);

    // Use the maximum attack time for all harmonics
    const auto attackGlideFrames = static_cast<uint32_t>(std::lround(SAMPLE_RATE_F * attackSeconds));

    // phaseSteps[i] will contain phase steps along the generated wavetable

    {
        auto t = 0.0f;
        // Interpolate from attack frequency to target frequency during the attack
        for (auto i = 0U; i <= attackFrames; ++i) {
            phaseSteps[i] = std::fmod(t, 1.0f);
            t += (i < attackGlideFrames) ? ((static_cast<float>(attackGlideFrames - i) * attackCyclesPerFrame + static_cast<float>(i) * targetCyclesPerFrame) / static_cast<float>(attackGlideFrames)) : targetCyclesPerFrame;
        }
    }

    // Generate phase steps of the sustained loop - improved precision
    const float phaseIncrement = static_cast<float>(cycles) / static_cast<float>(loopLength);
    for (auto i = 1U; i < loopLength; ++i) {
        const float t                = phaseSteps[attackFrames] + static_cast<float>(i) * phaseIncrement;
        phaseSteps[i + attackFrames] = std::fmod(t, 1.0f);
    }

    const float baseNoteAmplitude = exp2ap(DECIBEL_TO_LINEAR_APPROX * model->getNoteVolumeDb(note));
    const float distanceCutoffHz  = SpatialSource::filterCutoffHz(getNote(), static_cast<float>(model->getFrequencyDenominator()), static_cast<float>(model->getFrequencyNumerator()));

    for (auto harmonic = 0U; harmonic < HarmonicRankCurves::HARMONICS_COUNT; ++harmonic) {
        // Strict anti-aliasing: skip harmonics that would alias
        if (const float harmonicFreqHz = static_cast<float>(harmonic + 1) * targetFrequencyHz;
            harmonicFreqHz > SAMPLE_RATE_F * 0.45f) {
            break;
        }

        float harmonicLevelDb = model->getHarmonicLevelDb(harmonic, note);

        if (harmonicLevelDb < HARMONIC_SKIP_THRESHOLD_DB) {
            continue;
        }
        const auto harmonicGain = baseNoteAmplitude * exp2ap(DECIBEL_TO_LINEAR_APPROX * (harmonicLevelDb + model->getHarmonicRandomisationDb(harmonic, note) * dist(gen))) * LowPassFilter::magnitude(distanceCutoffHz, static_cast<float>(harmonic + 1U) * targetFrequencyHz);

        const auto harmonicAttackFrames = static_cast<uint32_t>(std::round(SAMPLE_RATE_F * model->getHarmonicAttackSeconds(harmonic, note)));
        if (harmonicAttackFrames > att.size()) {
            att.resize(harmonicAttackFrames);
        }

        attgain(att.data(), harmonicAttackFrames, model->getHarmonicAttackProfile(harmonic, note));

        // Generate harmonic with improved phase precision
        for (auto i = 0U; i < attackFrames + loopLength; ++i) {
            // Use double precision for phase calculation to avoid accumulation errors
            double t = static_cast<double>(phaseSteps[i]) * static_cast<double>(harmonic + 1);
            t -= std::floor(t);
            auto harmonicSample = harmonicGain * std::sinf(std::numbers::pi_v<float> * 2.0f * static_cast<float>(t));

            if (i < harmonicAttackFrames) {
                harmonicSample *= att[i];
            }

            attackStart[i] += harmonicSample;
        }
    }

    for (auto i = 0U; i < sampleStep * (BLOCK_FRAMES + 4); ++i) {
        attackStart[i + attackFrames + loopLength] = attackStart[i + attackFrames];
    }
}

StaticPipe::LoopSize StaticPipe::calculateLoopLength(const float targetFrequencyHz, const uint32_t sampleStep) {
    static constexpr int    MAX_TERMS             = 8;
    static constexpr int    MAX_LOOP_LENGTH       = static_cast<int>(SAMPLE_RATE_F / 6.0F);
    static constexpr double MAX_PITCH_ERROR_HZ    = 0.1;
    static constexpr double MAX_PITCH_ERROR_RATIO = 3e-4;
    const auto              tableSampleRate       = SAMPLE_RATE_F * static_cast<float>(sampleStep);
    const auto              samplesPerCycle       = static_cast<double>(tableSampleRate / targetFrequencyHz);
    int                     terms[MAX_TERMS];
    auto                    remainder = samplesPerCycle;
    int                     length    = 1;
    int                     cycles    = 1;
    for (auto i = 0; i < MAX_TERMS; ++i) {
        terms[i] = static_cast<int>(std::round(remainder));
        remainder -= static_cast<double>(terms[i]);
        length = terms[i];
        cycles = 1;
        for (auto j = i; j > 0; --j) {
            const auto previousLength = length;
            length                    = terms[j - 1] * length + cycles;
            cycles                    = previousLength;
        }
        if (length < 0) {
            length = -length;
            cycles = -cycles;
        }
        if (length > MAX_LOOP_LENGTH) {
            cycles = static_cast<int>(static_cast<double>(MAX_LOOP_LENGTH) * static_cast<double>(targetFrequencyHz) / static_cast<double>(tableSampleRate));
            length = static_cast<int>(std::lround(static_cast<double>(cycles) * static_cast<double>(tableSampleRate) / static_cast<double>(targetFrequencyHz)));
            if (const auto pitchErrorHz = tableSampleRate * static_cast<float>(cycles) / static_cast<float>(length) - targetFrequencyHz; std::fabs(pitchErrorHz) > 1.0f) {
                std::cerr << "LoopLen: Large error rate. " << pitchErrorHz << std::endl;
            }
            break;
        }
        const auto pitchErrorHz = tableSampleRate * static_cast<float>(cycles) / static_cast<float>(length) - targetFrequencyHz;
        if (std::fabs(static_cast<double>(pitchErrorHz)) < MAX_PITCH_ERROR_HZ && std::fabs(static_cast<double>(pitchErrorHz)) < MAX_PITCH_ERROR_RATIO * std::fabs(static_cast<double>(targetFrequencyHz))) {
            break;
        }
        remainder = std::fabs(remainder) < 1e-6 ? 1e6 : 1.0 / remainder;
    }
    return {
        static_cast<uint32_t>(std::max(1, std::abs(length))), static_cast<uint32_t>(std::max(1, std::abs(cycles)))
    };
}

void StaticPipe::attgain(float *att, const uint32_t n, const float p) {
    auto w = 0.05f;
    auto y = 0.6f;

    if (p > 0.0f) {
        y += 0.11f * p;
    }

    auto z = 0.0f;
    auto j = 0U;

    for (auto i = 1U; i <= 24U; i++) {
        const auto k = n * i / 24U;
        const auto x = 1.0f - z - 1.5f * y;
        y += w * x;
        const auto d = k == j ? 0.0f : w * y * p / static_cast<float>(k - j);

        while (j < k) {
            const auto m = static_cast<double>(j) / static_cast<double>(n);
            att[j++]     = static_cast<float>((1.0 - m) * static_cast<double>(z) + static_cast<double>(m));
            z += d;
        }
    }
}

float StaticPipe::exp2ap(const float x) {
    static const auto LN2 = 0.6931471805599453f;
    auto              y   = x * LN2;
    float             out{ 0 };
    arm_vexp_f32(&y, &out, 1);
    return out;
}
