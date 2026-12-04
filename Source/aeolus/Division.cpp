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

Division::Division() {
    swellLowPassLeft.calculateCoefficients(0.4F * SAMPLE_RATE_F);
    swellLowPassRight.calculateCoefficients(0.4F * SAMPLE_RATE_F);
    soundingVoices.reserve(VoicePool::MAX_VOICES);
    finishedVoices.reserve(VoicePool::MAX_VOICES);
}

[[nodiscard]] std::string Division::getName() const {
    return name;
}
[[nodiscard]] std::string Division::getMnemonic() const {
    return mnemonic;
}

void Division::setNoteOn(const uint32_t note) {
    if (const auto keyIndex = note - LOWEST_NOTE; keyIndex < manualKeysState.size()) {
        manualKeysState.set(keyIndex);
    }
}

void Division::setNoteOff(const uint32_t note) {
    if (const auto keyIndex = note - LOWEST_NOTE; keyIndex < manualKeysState.size()) {
        manualKeysState.reset(keyIndex);
    }
}

void Division::setAllNotesOff() {
    manualKeysState.reset();
}

void Division::handleSwell(const float position) {
    if (organFeatures[OrganFeatures::HasSwell]) {
        swellGain.setValue(position);
    }
}

void Division::setStopOn(const uint32_t stop) {
    assert(stop < stops.size());
    manualStopsState[stop] = true;
}

void Division::setStopOff(const uint32_t stop) {
    assert(stop < stops.size());
    manualStopsState[stop] = false;
}

void Division::setStopToggle(const uint32_t stop) {
    assert(stop < stops.size());
    manualStopsState[stop] = !manualStopsState[stop];
}

void Division::clearRegistration() {
    manualStopsState.reset();
    couplerState.reset();
    for (const auto &coupler : couplersWrite) {
        coupler->enabled = false;
    }
}

void Division::tutti() {
    for (auto stop = 0U; stop < stops.size(); ++stop) {
        setStopOn(stop);
    }
    for (auto coupler = 0U; coupler < couplersWrite.size(); ++coupler) {
        setCouplerOn(coupler);
    }
}

void Division::setCouplerOn(const uint32_t coupler) {
    assert(coupler < couplersWrite.size());
    couplerState[coupler]           = true;
    couplersWrite[coupler]->enabled = true;
}

void Division::setCouplerOff(const uint32_t coupler) {
    assert(coupler < couplersWrite.size());
    couplerState[coupler]           = false;
    couplersWrite[coupler]->enabled = false;
}

void Division::setTremulantOn() {
    if ((organFeatures[OrganFeatures::TremulantEnabled] = organFeatures[OrganFeatures::HasTremulant])) {
        tremulantLevel.setValue(tremulantLevel.max());
    }
}

void Division::setTremulantOff() {
    organFeatures[OrganFeatures::TremulantEnabled] = false;
    tremulantLevel.setValue(0.0F, true);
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
    assert(organFeatures[OrganFeatures::HasTremulant] || !piston.tremulant);
    for (auto stop = 0U; stop < stops.size(); ++stop) {
        if (piston.stops[stop]) {
            setStopOn(stop);
        } else {
            setStopOff(stop);
        }
    }
    for (auto coupler = 0U; coupler < couplersWrite.size(); ++coupler) {
        if (piston.couplers[coupler]) {
            setCouplerOn(coupler);
        } else {
            setCouplerOff(coupler);
        }
    }
    if (piston.tremulant) {
        setTremulantOn();
    } else {
        setTremulantOff();
    }
}

Division::DivisionPiston Division::captureStateAsPiston() const {
    return {
        .stops     = manualStopsState,
        .couplers  = couplerState,
        .tremulant = organFeatures[OrganFeatures::TremulantEnabled],
    };
}
void Division::prepare() {
    for (auto *voice : finishedVoices) {
        voicePool->releaseVoice(voice);
    }
    finishedVoices.clear();

    // Key State
    auto aggregatedKeyState = manualKeysState;
    for (const auto &coupler : couplersRead) {
        if (coupler->enabled) {
            aggregatedKeyState |= *coupler->keyState;
        }
    }
    *couplerKeysWrite = aggregatedKeyState;

    const auto keysChanged     = voicedKeysState ^ aggregatedKeyState;
    const auto newKeysEnabled  = keysChanged & aggregatedKeyState;
    const auto newKeysDisabled = keysChanged & voicedKeysState;

    // Stop State
    const auto stopsChanged     = voicedStopsState ^ manualStopsState;
    const auto newStopsEnabled  = stopsChanged & manualStopsState;
    const auto newStopsDisabled = stopsChanged & voicedStopsState;

    releaseVoices(newStopsDisabled, newKeysDisabled);
    triggerVoices(newStopsEnabled, newKeysEnabled, manualStopsState & ~newStopsEnabled, aggregatedKeyState & ~newKeysEnabled);

    voicedStopsState = manualStopsState;
    voicedKeysState  = aggregatedKeyState;
}

bool Division::render(StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &divisionBuffer, StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &voiceBuffer) {
    if (soundingVoices.empty()) {
        return false;
    }

    divisionBuffer.clear();
    processVoices(divisionBuffer, voiceBuffer);
    return true;
}

void Division::modulate(StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &targetBuffer, const StaticAudioBuffer<BLOCK_FRAMES, 1> &tremulantBuffer) {
    auto outL = targetBuffer.getWritePointer(0);
    auto outR = targetBuffer.getWritePointer(1);

    if (organFeatures[OrganFeatures::TremulantEnabled]) {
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
    if (organFeatures[OrganFeatures::HasSwell]) {
        // Close the filter along with the gain
        static constexpr auto CURVE_SHAPING_EXPONENT = 1.3F;
        static constexpr auto SWELL_CLOSED_CUTOFF_HZ = 400.0F;
        static constexpr auto SWELL_OPEN_CUTOFF_HZ   = 18000.0F;
        const float           swellNormalized        = powf(std::clamp(swellGain.target(), 0.0f, 1.0f), CURVE_SHAPING_EXPONENT);
        swellLowPassLeft.calculateCoefficients(SWELL_CLOSED_CUTOFF_HZ + swellNormalized * (SWELL_OPEN_CUTOFF_HZ - SWELL_CLOSED_CUTOFF_HZ));
        swellLowPassRight.calculateCoefficients(SWELL_CLOSED_CUTOFF_HZ + swellNormalized * (SWELL_OPEN_CUTOFF_HZ - SWELL_CLOSED_CUTOFF_HZ));
        swellLowPassLeft.process(outL, outL);
        swellLowPassRight.process(outR, outR);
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

size_t Division::getActiveVoiceCount() const {
    return soundingVoices.size();
}

inline void Division::triggerVoices(const unsigned long long &enabledStops, const unsigned long long &enabledKeys) {
    auto keysMaskLoop = enabledKeys;
    while (keysMaskLoop != 0) {
        auto       stopsMaskLoop = enabledStops;
        const auto keyIndex      = static_cast<unsigned long long>(std::countr_zero(keysMaskLoop));
        while (stopsMaskLoop != 0) {
            const auto stopIndex = static_cast<unsigned long long>(std::countr_zero(stopsMaskLoop));
            const auto note      = static_cast<uint32_t>(keyIndex) + LOWEST_NOTE;
            for (const auto &stop = stops[stopIndex]; const auto &zone : stop.getZones()) {
                if (!zone.isForKey(note)) {
                    continue;
                }
                for (const auto &rankWave : zone.rankWaves) {
                    if (auto staticPipe = rankWave->getStaticPipe(note); staticPipe != nullptr) {
                        if (auto *voice = voicePool->getVoice(staticPipe, stop.getGain(), stop.getChiffGain(), static_cast<uint32_t>(stopIndex)); voice != nullptr) {
                            soundingVoices.push_back({ .voice = voice, .keyIndex = static_cast<uint8_t>(keyIndex), .stopIndex = static_cast<uint8_t>(stopIndex), .held = true });
                        }
                    }
                }
            }
            stopsMaskLoop ^= 1ULL << stopIndex;
        }
        keysMaskLoop ^= 1ULL << keyIndex;
    }
}

inline void Division::processVoices(StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &divisionBuffer, StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &voiceBuffer) {
    for (auto index = 0UZ; index < soundingVoices.size();) {
        auto &sounding = soundingVoices[index];
        sounding.voice->process(voiceBuffer);
        divisionBuffer.addFrom(voiceBuffer);
        if (!sounding.held && sounding.voice->isOver()) {
            finishedVoices.push_back(sounding.voice);
            sounding = soundingVoices.back();
            soundingVoices.pop_back();
        } else {
            ++index;
        }
    }
}

void Division::releaseVoices(const std::bitset<MAX_STOPS> &newDisabledStops, const std::bitset<MAX_KEYS> &newDisabledKeys) {
    if (newDisabledKeys.none() && newDisabledStops.none()) {
        return;
    }
    for (auto &[voice, keyIndex, stopIndex, held] : soundingVoices) {
        if (held && (newDisabledKeys[keyIndex] || newDisabledStops[stopIndex])) {
            voice->release();
            held = false;
        }
    }
}

void Division::triggerVoices(const std::bitset<MAX_STOPS> &newEnabledStops, const std::bitset<MAX_KEYS> &newEnabledKeys, const std::bitset<MAX_STOPS> &continuingEnabledStops, const std::bitset<MAX_KEYS> &continuingEnabledKeys) {
    {
        // For a continuing key, enable all new enabled stop voices.
        auto stopsMask = newEnabledStops.to_ullong();
        auto keysMask  = continuingEnabledKeys.to_ullong();
        triggerVoices(stopsMask, keysMask);
    }
    {
        // For a new key, enable all enabled stops.
        auto stopsMask = (newEnabledStops | continuingEnabledStops).to_ullong();
        auto keysMask  = newEnabledKeys.to_ullong();
        triggerVoices(stopsMask, keysMask);
    }
}
