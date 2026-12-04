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

#include "StaticAudioBuffer.h"
#include "VoicePool.h"
#include "aeolus/SmoothFloat.h"
#include "aeolus/Stop.h"
#include "aeolus/Voice.h"
#include "aeolus/dsp/LowPassFilter.h"
#include "dsp/DelayLegacy.h"
#include <bitset>
#include <vector>

class Organ;
/**
 * @brief Single keyboard division.
 *
 * A division may have multiple stops available, which can be enabled or
 * disabled individually.
 */
class Division {
    constexpr static auto MAX_KEYS     = 64U;
    constexpr static auto LOWEST_NOTE  = 36U;
    constexpr static auto MAX_STOPS    = 64U;
    constexpr static auto MAX_COUPLERS = 32U;
    constexpr static auto MAX_PISTONS  = 32U;

  public:
    using CoupledKeyState = std::shared_ptr<std::bitset<MAX_KEYS>>;
    struct Coupler {
        CoupledKeyState keyState;
        bool            enabled = false;
    };
    struct DivisionPiston {
        std::bitset<MAX_STOPS>    stops{};     ///< Stops enablement mask.
        std::bitset<MAX_COUPLERS> couplers{};  ///< Manuals links.
        bool                      tremulant{}; ///< Tremulant enablement.
    };
    constexpr static auto TREMULANT_DELAY_FRAMES = 32U;

    explicit Division();

    [[nodiscard]] std::string getName() const;
    [[nodiscard]] std::string getMnemonic() const;

    // Notes
    void setNoteOn(uint32_t note);
    void setNoteOff(uint32_t note);
    void setAllNotesOff();
    // Modifiers
    void handleSwell(float position);
    // Stops
    void setStopOn(uint32_t stop);
    void setStopOff(uint32_t stop);
    void setStopToggle(uint32_t stop);
    void clearRegistration();
    void tutti();
    // Couplers
    void setCouplerOn(uint32_t coupler);
    void setCouplerOff(uint32_t coupler);
    // Tremulant
    void setTremulantOn();
    void setTremulantOff();
    // Pistons
    void                         setPiston(uint32_t piston);
    void                         recallPiston(uint32_t piston);
    void                         recallPiston(const DivisionPiston &piston);
    [[nodiscard]] DivisionPiston captureStateAsPiston() const;

    void                 prepare();
    bool                 render(StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &divisionBuffer, StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &voiceBuffer);
    void                 modulate(StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &targetBuffer, const StaticAudioBuffer<BLOCK_FRAMES, 1U> &tremulantBuffer);
    [[nodiscard]] size_t getActiveVoiceCount() const;

  private:
    constexpr static auto TREMULANT_TARGET_LEVEL           = 0.5F; ///< Amplitude modulation level.
    constexpr static auto TREMULANT_DELAY_MODULATION_LEVEL = 0.9F; ///< Frequency modulation level.

    constexpr static auto TOTAL_MIDI_NOTES = 128U;
    constexpr static auto ORGAN_FEATURES   = 4U;
    struct OrganFeatures {
        enum : uint32_t {
            HasSwell         = 0U,
            HasTremulant     = 1U,
            TremulantEnabled = 2U,
            ManualOrPedal    = 3U
        };
    };
    struct SoundingVoice {
        Voice  *voice;
        uint8_t keyIndex;
        uint8_t stopIndex;
        bool    held;
    };
    inline void triggerVoices(const unsigned long long &enabledStops, const unsigned long long &enabledKeys);
    inline void processVoices(StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &divisionBuffer, StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &voiceBuffer);
    void        releaseVoices(const std::bitset<MAX_STOPS> &newDisabledStops, const std::bitset<MAX_KEYS> &newDisabledKeys);
    void        triggerVoices(const std::bitset<MAX_STOPS> &newEnabledStops, const std::bitset<MAX_KEYS> &newEnabledKeys, const std::bitset<MAX_STOPS> &continuingEnabledStops, const std::bitset<MAX_KEYS> &continuingEnabledKeys);

    std::bitset<MAX_KEYS>       manualKeysState{};
    std::bitset<MAX_KEYS>       voicedKeysState{};
    std::bitset<MAX_STOPS>      manualStopsState{};
    std::bitset<MAX_STOPS>      voicedStopsState{};
    std::bitset<MAX_COUPLERS>   couplerState{};
    std::bitset<ORGAN_FEATURES> organFeatures{};
    SmoothFloat                 tremulantLevel{ 0.0F, 0.0F, TREMULANT_TARGET_LEVEL, 0.1F };
    SmoothFloat                 swellGain{ 1.0F };
    std::vector<SoundingVoice>  soundingVoices{};
    std::vector<Voice *>        finishedVoices{};

    LowPassFilter                         swellLowPassLeft{};
    LowPassFilter                         swellLowPassRight{};
    DelayLegacy<>                         tremulantDelayL; ///< Delay lines used for tremulant frequency modulation. TODO: These numbers are bonkers.
    DelayLegacy<>                         tremulantDelayR; ///< Delay lines used for tremulant frequency modulation. TODO: These numbers are bonkers.
    CoupledKeyState                       couplerKeysWrite{};
    std::vector<std::shared_ptr<Coupler>> couplersWrite{}; ///< Shared pointer with divisions here links to.
    std::vector<std::shared_ptr<Coupler>> couplersRead{};  ///< List of divisions that link to here.
    std::vector<DivisionPiston>           pistons{};

    std::string              name;                  ///< The division name.
    std::string              mnemonic;              ///< Short mnemonic name.
    std::vector<std::string> linkedDivisionNames{}; ///< List of linked divisions names.

    std::vector<Stop> stops{}; ///< All the stops this division has.

    std::shared_ptr<VoicePool> voicePool{};

    friend class DivisionFactory;
};
