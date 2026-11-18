//
// Created by Wally Young on 11/15/25.
//

#include "aeolus/PipeState.h"
#include <random>

bool PipeState::operator==(const PipeState &other) const {
    return loopStart == other.loopStart;
}

void PipeState::init(const StaticPipe *staticPipe, const float newOutputGain, const float newChiffGain) {
    loopEnd                     = staticPipe->loopEnd;
    loopStart                   = staticPipe->loopStart;
    position                    = staticPipe->attackStart;
    interpolationPhase          = 0.0f;
    interpolationSpeed          = 0.0f;
    gain                        = 1.0f;
    chiffGain                   = newChiffGain;
    instability                 = staticPipe->instability;
    releaseDecayPerBlock        = staticPipe->releaseDecayPerBlock;
    releasePhaseStep            = staticPipe->releasePhaseStep;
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
        auto phaseStep = 0.0f;
        if (envelopeState == ATTACK) {
            static std::random_device             rnd;
            static std::mt19937                   gen(rnd());
            static std::uniform_real_distribution dist(-0.5f, 0.5f);
            interpolationSpeed += instability * PLAY_INTERPOLATION_SPEED_SCALING * (NOISE_SCALING * instability * dist(gen) - interpolationSpeed);
            phaseStep = interpolationSpeed * static_cast<float>(sampleStep);
        } else { // RELEASE
            phaseStep = releasePhaseStep;
        }
        for (auto &sample : out) {
            interpolationPhase += phaseStep;

            const int phaseOverflow = (interpolationPhase > 1.0f) - (interpolationPhase < 0.0f);
            position += phaseOverflow;
            interpolationPhase -= static_cast<float>(phaseOverflow);

            sample = gain * (position[0] + interpolationPhase * (position[1] - position[0]));
            gain -= gainDecayPerFrame;
            position += sampleStep;
            if (position >= loopEnd) {
                position -= loopFrames;
            }
        }
    }
}

static_assert(sizeof(PipeState) <= 64, "PipeState must be exactly 64 bytes");
