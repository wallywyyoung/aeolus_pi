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

#include "aeolus/dsp/Envelope.h"
#include "MemoryConstants.h"
#include "aeolus/utilities/SimdUtilities.h"
#include <algorithm>
#include <arm_math.h>
#include <arm_neon.h>

namespace dsp {

// Ported from
// https://www.earlevel.com/main/2013/06/03/envelope-generators-adsr-code/
Envelope::Envelope(const Trigger &trigger) {
    init(trigger);
}

void Envelope::init(const Trigger &trigger) {
    currentState = Attack;
    currentLevel = 0.0F;
    sustainLevel = trigger.sustainLevel;

    attackFrames        = trigger.attackSeconds * SAMPLE_RATE_F;
    attackCoefficient = calculate(attackFrames, ATTACK_TARGET_RATIO);
    attackBase        = (1.0f + ATTACK_TARGET_RATIO) * (1.0f - attackCoefficient);

    decayFrames        = trigger.decaySeconds * SAMPLE_RATE_F;
    decayCoefficient = calculate(decayFrames, DECAY_RELEASE_TARGET_RATIO);
    decayBase        = (sustainLevel - DECAY_RELEASE_TARGET_RATIO) * (1.0f - decayCoefficient);

    releaseFrames        = trigger.releaseSeconds * SAMPLE_RATE_F;
    releaseCoefficient = calculate(releaseFrames, DECAY_RELEASE_TARGET_RATIO);
    releaseBase        = -DECAY_RELEASE_TARGET_RATIO * (1.0f - releaseCoefficient);
}

void Envelope::release() {
    if (currentState != Off) {
        currentState = Release;
    }
}

void Envelope::release(const float seconds) {
    releaseFrames        = seconds * SAMPLE_RATE_F;
    releaseCoefficient = calculate(releaseFrames, DECAY_RELEASE_TARGET_RATIO);
    releaseBase        = -DECAY_RELEASE_TARGET_RATIO * (1.0f - releaseCoefficient);
    currentState       = Release;
}

float Envelope::next() {
    switch (currentState) {
        case Off:
            break;
        case Attack:
            currentLevel = attackBase + currentLevel * attackCoefficient;

            if (currentLevel >= 1.0f) {
                currentLevel = 1.0f;
                currentState = Decay;
            }
            break;
        case Decay:
            currentLevel = decayBase + currentLevel * decayCoefficient;

            if (currentLevel <= sustainLevel) {
                currentLevel = sustainLevel;
                currentState = currentLevel > 0.0f ? Sustain : Off;
            }
            break;
        case Sustain:
            break;
        case Release:
            currentLevel = releaseBase + currentLevel * releaseCoefficient;

            if (currentLevel <= 0.0f) {
                currentLevel = 0.0f;
                currentState = Off;
            }
            break;
        default:
            break;
    }

    return currentLevel;
}

void Envelope::next(float *out, std::size_t count) {
    std::size_t i = 0;
    while (i < count) {
        std::size_t written = 0;
        switch (currentState) {
            case Attack:
                written = SimdUtilities::exponential<true>(currentLevel, 1.0F + ATTACK_TARGET_RATIO, attackCoefficient, 1.0F, out + i, count - i);
                if (written > count - i) {
                    return;
                }
                currentState = Decay;
                break;
            case Decay:
                written = SimdUtilities::exponential<false>(currentLevel, sustainLevel - DECAY_RELEASE_TARGET_RATIO, decayCoefficient, sustainLevel, out + i, count - i);
                if (written > count - i) {
                    return;
                }
                currentState = currentLevel > 0.0F ? Sustain : Off;
                break;
            case Release:
                written = SimdUtilities::exponential<false>(currentLevel, -DECAY_RELEASE_TARGET_RATIO, releaseCoefficient, 0.0F, out + i, count - i);
                if (written > count - i) {
                    return;
                }
                currentState = Off;
                break;
            case Off:
            case Sustain:
            case NumStates:
                std::fill(out + i, out + count, currentLevel);
                return;
        }
        i += written;
    }
}

float Envelope::calculate(const float frames, const float targetRatio) {
    if (frames <= 0.0f) {
        return 0.0f;
    }
    auto log = (1.0f + targetRatio) / targetRatio;
    arm_vlog_f32(&log, &log, 1);
    log = -log / frames;
    arm_vexp_f32(&log, &log, 1);
    return log;
}

} // namespace dsp
