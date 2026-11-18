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
#include "aeolus/Division.h"
#include "aeolus/MidiManager.h"
#include <functional>
#include <numbers>
#include <vector>

/**
 * @brief Organ engine.
 * This class defines the top-level organ engine that performs MIDI events processing
 * and audio generation.
 */
class Organ final : public MidiManager::OrganInterface {
  public:
    struct GlobalPiston {
        std::vector<Division::DivisionPiston> divisions;
    };

    explicit Organ(const std::function<std::shared_ptr<RankWave>(const std::string &)> &getStopByName);
    ~Organ() override = default;

    // Notes
    void setDivisionNoteOn(uint32_t division, uint32_t note) override;
    void setDivisionNoteOff(uint32_t division, uint32_t note) override;
    void setDivisionAllNotesOff(uint32_t division) override;
    void setGlobalAllNotesOff() override;
    // Swell
    void handleDivisionSwell(uint32_t division, float position) override;
    // Stops
    void setDivisionStopOn(uint32_t division, uint32_t stop) override;
    void setDivisionStopOff(uint32_t division, uint32_t stop) override;
    void setDivisionStopToggle(uint32_t division, uint32_t stop) override;
    void setDivisionAllStopsOff(uint32_t division) override;
    void setDivisionAllStopsOn(uint32_t division) override;
    void setGlobalAllStopsOff() override;
    void setGlobalAllStopsOn() override;
    // Couplers
    void setDivisionCouplerOn(uint32_t division, uint32_t coupler) override;
    void setDivisionCouplerOff(uint32_t division, uint32_t coupler) override;
    // Tremulant
    void setDivisionTremulantOn(uint32_t division) override;
    void setDivisionTremulantOff(uint32_t division) override;
    // Pistons
    void setDivisionPiston(uint32_t division, uint32_t piston) override;
    void recallDivisionPiston(uint32_t division, uint32_t piston) override;
    void setGlobalPiston(uint32_t piston) override;
    void recallGlobalPiston(uint32_t piston) override;
    void recallGlobalPiston(const GlobalPiston &piston);

    [[nodiscard]] GlobalPiston captureStateAsPiston() const;

    void process(float (&out)[BLOCK_SAMPLES]);

  private:
    constexpr static float TREMULANT_HZ                = 5.5F; /// Tremulant modulation frequency.
    constexpr static float TREMULANT_RADIANS_PER_FRAME = std::numbers::pi_v<float> * 2.0F * TREMULANT_HZ * SAMPLE_RATE_R;
    constexpr static float TREMULANT_LEVEL             = 1.0F; /// Tremulant OSC wavetable amplitude.

    void generateTremulant(); // Generate tremulant osc waveform for a subframe.

    std::vector<std::shared_ptr<Division>> divisions{};
    std::vector<GlobalPiston>              pistons{};

    StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> summingFrameBuffer;
    StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> divisionFrameBuffer;
    StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> voiceFrameBuffer;
    StaticAudioBuffer<BLOCK_FRAMES, 1U>              tremulantFrameBuffer;
    std::shared_ptr<VoicePool<>>                     voicePool{ std::make_shared<VoicePool<>>() };

    float tremulantPhaseRadians{ 0.0F };
};
