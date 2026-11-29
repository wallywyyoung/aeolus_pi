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

#include "aeolus/Division.h"
#include "EngineGlobal.h"
#include <cassert>

Division::Division(const std::string &name)
    : name{ name },
      mnemonic{ name },
      hasSwell{ false },
      hasTremulant{ false },
      tremulantEnabled{ false } {
    lowPassLeft.calculateCoefficients(0.4F * SAMPLE_RATE_F);
    lowPassRight.calculateCoefficients(0.4F * SAMPLE_RATE_F);
}

void Division::setNoteOn(const uint32_t note) {
    keysState.set(note);
}

void Division::setNoteOff(const uint32_t note) {
    keysState.reset(note);
}

void Division::setAllNotesOff() {
    keysState.reset();
}

void Division::handleSwell(const float position) {
    if (hasSwell) {
        swellGain.setValue(position);
    }
}

void Division::setStopOn(const uint32_t stop) {
    assert(stop < stops.size());
    if (!stops[stop].isEnabled()) {
        stops[stop].setEnabled(true);
    }
}

void Division::setStopOff(const uint32_t stop) {
    assert(stop < stops.size());
    if (stops[stop].isEnabled()) {
        stops[stop].setEnabled(false);
    }
}

void Division::setStopToggle(const uint32_t stop) {
    assert(stop < stops.size());
    stops[stop].setEnabled(!stops[stop].isEnabled());
}

void Division::setAllStopsOff() {
    for (auto &stop : stops) {
        if (stop.isEnabled()) {
            stop.setEnabled(false);
        }
    }
    setAllCouplersOff();
}

void Division::setAllStopsOn() {
    for (auto &stop : stops) {
        if (!stop.isEnabled()) {
            stop.setEnabled(true);
        }
    }
    setAllCouplersOn();
}

void Division::setCouplerOn(const uint32_t coupler) {
    assert(coupler < linkedDivisions.size());
    if (!linkedDivisions[coupler]->enabled) {
        linkedDivisions[coupler]->enabled = true;
    }
}

void Division::setCouplerOff(const uint32_t coupler) {
    assert(coupler < linkedDivisions.size());
    if (linkedDivisions[coupler]->enabled) {
        linkedDivisions[coupler]->enabled = false;
    }
}

void Division::setTremulantOn() {
    if (!hasTremulant) {
        return;
    }
    if (!tremulantEnabled) {
        tremulantEnabled = true;
        tremulantLevel.setValue(tremulantLevel.max());
    }
}

void Division::setTremulantOff() {
    if (!hasTremulant) {
        return;
    }
    if (tremulantEnabled) {
        tremulantEnabled = false;
        tremulantLevel.setValue(0.0F, true);
    }
}

void Division::setPiston(const uint32_t piston) {
    if (pistons.size() <= piston) {
        pistons.resize(piston + 1U);
    }
    pistons[piston] = captureStateAsPiston();
}

void Division::recallPiston(const uint32_t piston) {
    if (pistons.size() <= piston) {
        return;
    }
    recallPiston(pistons[piston]);
}

void Division::recallPiston(const DivisionPiston &piston) {
    assert(piston.stops.size() == stops.size());
    for (auto i = 0U; i < piston.stops.size(); ++i) {
        if (piston.stops[i]) {
            setStopOn(i);
        } else {
            setStopOff(i);
        }
    }
    assert(piston.links.size() == linkedDivisions.size());
    for (auto i = 0U; i < piston.links.size(); ++i) {
        if (piston.links[i]) {
            setCouplerOn(i);
        } else {
            setCouplerOff(i);
        }
    }
    assert(hasTremulant || !piston.tremulant);
    if (piston.tremulant) {
        setTremulantOn();
    } else {
        setTremulantOff();
    }
}

Division::DivisionPiston Division::captureStateAsPiston() const {
    DivisionPiston divisionPiston{};
    divisionPiston.tremulant = tremulantEnabled;
    divisionPiston.stops.reserve(stops.size());
    for (const auto &_stop : stops) {
        divisionPiston.stops.push_back(_stop.isEnabled());
    }
    divisionPiston.links.reserve(linkedDivisions.size());
    for (const auto &linkedDivision : linkedDivisions) {
        divisionPiston.links.push_back(linkedDivision->enabled);
    }
    return divisionPiston;
}

bool Division::process(StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &divisionBuffer, StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &voiceBuffer) {
    aggregatedKeysState.reset();
    ++currentKeyStateEpoch;
    recursiveKeyState(aggregatedKeysState);
    releaseVoicesOfDisabledStops();
    triggerVoicesOfEnabledStops();

    if (activeVoices.empty()) {
        return false;
    }

    divisionBuffer.clear();
    for (auto voice = activeVoices.begin(); voice != activeVoices.end();) {
        (*voice)->process(voiceBuffer);
        divisionBuffer.addFrom(voiceBuffer);
        if ((*voice)->isOver()) {
            voicePool->releaseVoice(*voice);
            std::swap(*voice, activeVoices.back());
            activeVoices.pop_back();
        } else {
            ++voice;
        }
    }
    return true;
}

void Division::modulate(StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &targetBuffer, const StaticAudioBuffer<BLOCK_FRAMES, 1> &tremulantBuffer) {
    auto outL = targetBuffer.getWritePointer(0);
    auto outR = targetBuffer.getWritePointer(1);

    if (tremulantEnabled) {
        const auto  tremulantWave      = tremulantBuffer.getReadPointer(0);
        const float thisTremulantLevel = tremulantLevel.nextValue();
        for (auto i = 0U; i < BLOCK_FRAMES; ++i) {
            tremulantDelayL.write(outL[i]);
            tremulantDelayR.write(outR[i]);
            const float     g                 = 1.0F + tremulantWave[i] * thisTremulantLevel;
            constexpr float delayCentreFrames = TREMULANT_DELAY_FRAMES * 0.5F;
            constexpr float delaySwingFrames  = TREMULANT_DELAY_FRAMES * 0.5F * TREMULANT_DELAY_MODULATION_LEVEL;
            const float     delayFrames       = delayCentreFrames + delaySwingFrames * (0.5F - tremulantWave[i] * thisTremulantLevel);
            outL[i]                           = tremulantDelayL.read(delayFrames) * g;
            outR[i]                           = tremulantDelayR.read(delayFrames) * g;
        }
    }

    // Apply swell filter
    if (hasSwell) {
        // Close the filter along with the gain
        static constexpr auto CURVE_SHAPING_EXPONENT = 1.3F;
        static constexpr auto SWELL_CLOSED_CUTOFF_HZ = 400.0F;
        static constexpr auto SWELL_OPEN_CUTOFF_HZ   = 18000.0F;
        const float           swellNormalized        = powf(std::clamp(swellGain.target(), 0.0f, 1.0f), CURVE_SHAPING_EXPONENT);
        lowPassLeft.calculateCoefficients(SWELL_CLOSED_CUTOFF_HZ + swellNormalized * (SWELL_OPEN_CUTOFF_HZ - SWELL_CLOSED_CUTOFF_HZ));
        lowPassRight.calculateCoefficients(SWELL_CLOSED_CUTOFF_HZ + swellNormalized * (SWELL_OPEN_CUTOFF_HZ - SWELL_CLOSED_CUTOFF_HZ));
        lowPassLeft.process(outL, outL);
        lowPassRight.process(outR, outR);
        uint32_t frameOffset{ 0 };
        while (frameOffset < BLOCK_FRAMES && swellGain.isSmoothing()) {
            const float frameGain = swellGain.nextValue();
            outL[frameOffset] *= frameGain;
            outR[frameOffset] *= frameGain;
            ++frameOffset;
        }
        const uint32_t remaining = BLOCK_FRAMES - frameOffset;
        arm_scale_f32(outL + frameOffset, swellGain.value(), outL + frameOffset, remaining);
        arm_scale_f32(outR + frameOffset, swellGain.value(), outR + frameOffset, remaining);
    }
}

void Division::releaseVoicesOfDisabledStops() {
    for (auto &voice : activeVoices) {
        if (!voice->isActive()) {
            continue;
        }
        if (!aggregatedKeysState[voice->getNote()]) {
            voice->release();
            continue;
        }
        if (!stops[voice->getStopIndex()].isEnabled()) {
            voice->release();
        }
    }
}

void Division::triggerVoicesOfEnabledStops() {
    if (aggregatedKeysState.none()) {
        return;
    }
    for (auto note = 0U; note < TOTAL_NOTES; ++note) {
        if (!aggregatedKeysState[note]) {
            continue;
        }
        for (auto stopIndex = 0U; stopIndex < stops.size(); ++stopIndex) {
            triggerVoicesForStop(stopIndex, note);
        }
    }
}

void Division::setAllCouplersOff() {
    for (const auto &coupler : linkedDivisions) {
        coupler->enabled = false;
    }
}

void Division::setAllCouplersOn() {
    for (const auto &coupler : linkedDivisions) {
        coupler->enabled = true;
    }
}

/**
 * @brief Calculates the key state for the division by adding linked divisions' keystates to this division's keystate.
 */
void Division::recursiveKeyState(std::bitset<TOTAL_NOTES> &aggregated) {
    if (currentKeyStateEpoch == lastVisitedKeyStateEpoch) {
        return;
    }
    lastVisitedKeyStateEpoch = currentKeyStateEpoch;
    aggregated |= keysState;
    for (const auto &coupler : linkedFromDivisions) {
        if (coupler->enabled) {
            coupler->division->recursiveKeyState(aggregated);
        }
    }
}

bool Division::triggerVoicesForStop(const uint32_t stopIndex, const uint32_t note) {
    const auto &stop = stops[stopIndex];

    if (!stop.isEnabled()) {
        return false;
    }
    if (isAlreadyVoiced(stopIndex, note)) {
        return true;
    }
    auto voiceTriggered = false;

    for (const auto &zone : stop.getZones()) {
        if (!zone.isForKey(note)) {
            continue;
        }
        for (const auto &rankWave : zone.rankWaves) {
            if (auto staticPipe = rankWave->getStaticPipe(note); staticPipe != nullptr) {
                auto voice = voicePool->getVoice(staticPipe, stop.getGain(), stop.getChiffGain(), stopIndex);
                if (voice == nullptr) {
                    continue;
                }
                activeVoices.emplace_back(voice);
                voiceTriggered = true;
            }
        }
    }

    return voiceTriggered;
}

bool Division::isAlreadyVoiced(const uint32_t stopIndex, const uint32_t note) {
    return std::ranges::any_of(activeVoices, [&](const auto &voice) { return voice->isActiveForStopNote(stopIndex, note); });
}

uint32_t Division::currentKeyStateEpoch = 0;
