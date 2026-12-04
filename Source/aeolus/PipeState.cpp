//
// Created by Wally Young on 11/15/25.
//

#include "aeolus/PipeState.h"
#include <cmath>
#include <random>

bool PipeState::operator==(const PipeState &other) const {
    return loopStart == other.loopStart;
}

void PipeState::init(const StaticPipe *staticPipe, const float newOutputGain, const float newChiffGain) {
    loopEnd                     = staticPipe->loopEnd;
    loopStart                   = staticPipe->loopStart;
    position                    = staticPipe->attackStart;
    positionFraction            = 0U;
    pitchWander                 = 0.0f;
    gain                        = 1.0f;
    chiffGain                   = newChiffGain;
    instability                 = staticPipe->instability;
    releaseDecayPerBlock        = staticPipe->releaseDecayPerBlock;
    releaseDetuneStep           = staticPipe->releaseDetuneStep;
    const auto staticLoopLength = staticPipe->loopEnd - staticPipe->loopStart;
    assert(staticLoopLength <= std::numeric_limits<uint16_t>::max());
    loopFrames = static_cast<uint16_t>(staticLoopLength);
    assert(staticPipe->releaseBlocks <= std::numeric_limits<uint16_t>::max());
    remainingReleaseBlocks = static_cast<uint16_t>(staticPipe->releaseBlocks);
    assert(staticPipe->sampleStep <= std::numeric_limits<uint8_t>::max());
    sampleStep = static_cast<uint8_t>(staticPipe->sampleStep);
    assert(staticPipe->getNote() <= std::numeric_limits<uint8_t>::max());
    note          = static_cast<uint8_t>(staticPipe->getNote());
    envelopeState = ATTACK;
    outputGain    = newOutputGain;
}

uint32_t PipeState::getNote() const {
    return note;
}

void PipeState::playMono(std::array<float, BLOCK_FRAMES> &out) {
    if (envelopeState == OVER) {
        out.fill(0.0F);
        return;
    }
    auto gainDecayPerFrame = 0.0f;
    if (envelopeState == RELEASE) {
        static constexpr auto BLOCK_FRAMES_R = 1.0f / static_cast<float>(BLOCK_FRAMES);
        gainDecayPerFrame                    = gain * BLOCK_FRAMES_R;
        if (remainingReleaseBlocks > 0) {
            gainDecayPerFrame *= releaseDecayPerBlock;
            --remainingReleaseBlocks;
        } else {
            envelopeState = OVER;
        }
    }
    if (position < loopStart) {
        for (auto &sample : out) {
            sample = gain * *position;
            ++position;
            gain -= gainDecayPerFrame;
        }
    } else {
        auto detuneStep = 0.0f;
        if (envelopeState == ATTACK) {
            static thread_local std::random_device             rnd;
            static thread_local std::mt19937                   gen(rnd());
            static thread_local std::uniform_real_distribution dist(-0.5f, 0.5f);
            pitchWander += instability * WANDER_RATE_PER_BLOCK * (WANDER_SPAN * instability * dist(gen) - pitchWander);
            detuneStep = pitchWander * static_cast<float>(sampleStep);
        } else { // RELEASE
            detuneStep = releaseDetuneStep;
        }
        const auto readStep   = static_cast<uint64_t>(std::llround((static_cast<double>(sampleStep) + static_cast<double>(detuneStep)) * FRAMES_TO_FIXED));
        auto       readOffset = static_cast<uint64_t>(positionFraction);
        for (auto &sample : out) {
            const auto  frameOffset     = static_cast<uint32_t>(readOffset >> FRACTION_BITS);
            const float nextFrameWeight = static_cast<float>(static_cast<uint32_t>(readOffset)) * FIXED_TO_FRAMES;
            sample                      = gain * (position[frameOffset] + nextFrameWeight * (position[frameOffset + 1] - position[frameOffset]));
            gain -= gainDecayPerFrame;
            readOffset += readStep;
        }
        position += readOffset >> FRACTION_BITS;
        positionFraction = static_cast<uint32_t>(readOffset);
        while (position >= loopEnd) {
            position -= loopFrames;
        }
    }
}

static_assert(sizeof(PipeState) <= 64, "PipeState must be exactly 64 bytes");
