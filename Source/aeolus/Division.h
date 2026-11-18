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
  public:
    constexpr static uint32_t TREMULANT_DELAY_FRAMES = 32U; // Frequency modulation delay line length (in samples).

    struct Coupler {
        std::shared_ptr<Division> division;
        bool                      enabled = false;
    };
    struct DivisionPiston {
        std::vector<bool> stops;     ///< Stops enablement mask.
        std::vector<bool> links;     ///< Manuals links.
        bool              tremulant; ///< Tremulant enablement.
    };

    explicit Division(const std::string &name = std::string());

    [[nodiscard]] std::string getName() const {
        return name;
    }
    [[nodiscard]] std::string getMnemonic() const {
        return mnemonic;
    }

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
    void setAllStopsOff();
    void setAllStopsOn();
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

    bool process(StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &divisionBuffer, StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &voiceBuffer);
    void modulate(StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> &targetBuffer, const StaticAudioBuffer<BLOCK_FRAMES, 1U> &tremulantBuffer);

    void releaseVoicesOfDisabledStops();
    void triggerVoicesOfEnabledStops();

  private:
    constexpr static uint32_t TOTAL_NOTES = 128U; ///< Total number of MIDI notes.
    /// Tremulant OSC wavetable amplitude.
    constexpr static float TREMULANT_TARGET_LEVEL           = 0.5F; ///< Amplitude modulation level.
    constexpr static float TREMULANT_DELAY_MODULATION_LEVEL = 0.9F; ///< Frequency modulation level.

    void setAllCouplersOff();
    void setAllCouplersOn();

    void recursiveKeyState(std::bitset<TOTAL_NOTES> &aggregated);
    bool triggerVoicesForStop(uint32_t stopIndex, uint32_t note);
    bool isAlreadyVoiced(uint32_t stopIndex, uint32_t note);

    std::string name;     ///< The division name.
    std::string mnemonic; ///< Short mnemonic name.

    std::vector<std::string>              linkedDivisionNames{}; ///< List of linked divisions names.
    std::vector<std::shared_ptr<Coupler>> linkedDivisions{};     ///< List of divisions here links to.
    std::vector<std::shared_ptr<Coupler>> linkedFromDivisions{}; ///< List of divisions that link to here.
    std::vector<DivisionPiston>           pistons{};

    bool hasSwell;         ///< Whether this division has a swell control.
    bool hasTremulant;     ///< Whether this division has a tremulant control.
    bool tremulantEnabled; ///< Whether tremulant is enabled.

    SmoothFloat tremulantLevel{ 0.0F, 0.0F, TREMULANT_TARGET_LEVEL, 0.1F };
    SmoothFloat swellGain{ 1.0F };

    /// Swell low-pass filter.
    LowPassFilter lowPassLeft{};
    LowPassFilter lowPassRight{};

    /// Delay lines used for tremulant frequency modulation.
    // TODO: These numbers are bonkers.
    DelayLegacy<TREMULANT_DELAY_FRAMES, 1U> tremulantDelayL;
    DelayLegacy<TREMULANT_DELAY_FRAMES, 1U> tremulantDelayR;

    std::vector<Stop>    stops{};      ///< All the stops this division has.
    std::vector<Voice *> activeVoices; ///< Active voices on this division.

    std::shared_ptr<VoicePool<>> voicePool{};

    std::bitset<TOTAL_NOTES> keysState;           ///< Key state for this division.
    std::bitset<TOTAL_NOTES> aggregatedKeysState; ///< Key state aggregated from coupled divisions.

    static uint32_t currentKeyStateEpoch;
    uint32_t        lastVisitedKeyStateEpoch{ 0U };

    friend class DivisionFactory;
};
