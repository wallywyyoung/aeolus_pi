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
    void setDivisionNoteOn(const int &division, const int &note) override;
    void setDivisionNoteOff(const int &division, const int &note) override;
    void setDivisionAllNotesOff(const int &division) override;
    void setGlobalAllNotesOff() override;
    // Swell
    void handleDivisionSwell(const int &division, const float &position) override;
    // Stops
    void setDivisionStopOn(const int &division, const int &stop) override;
    void setDivisionStopOff(const int &division, const int &stop) override;
    void setDivisionStopToggle(const int &division, const int &stop) override;
    void setDivisionAllStopsOff(const int &division) override;
    void setDivisionAllStopsOn(const int &division) override;
    void setGlobalAllStopsOff() override;
    void setGlobalAllStopsOn() override;
    // Couplers
    void setDivisionCouplerOn(const int &division, const int &coupler) override;
    void setDivisionCouplerOff(const int &division, const int &coupler) override;
    // Tremulant
    void setDivisionTremulantOn(const int &division) override;
    void setDivisionTremulantOff(const int &division) override;
    // Pistons
    void setDivisionPiston(const int &division, const int &piston) override;
    void recallDivisionPiston(const int &division, const int &piston) override;
    void setGlobalPiston(const int &piston) override;
    void recallGlobalPiston(const int &piston) override;
    void recallGlobalPiston(const GlobalPiston &piston);

    [[nodiscard]] GlobalPiston captureStateAsPiston() const;

    void process(float (&out)[BLOCK_SAMPLES]);

  private:
    constexpr static float TREMULANT_HZ                = 6.283184f; /// Tremulant modulation frequency.
    constexpr static float TREMULANT_RADIANS_PER_FRAME = std::numbers::pi_v<float> * 2.0f * TREMULANT_HZ * SAMPLE_RATE_R;
    constexpr static float TREMULANT_LEVEL             = 1.0f; /// Tremulant OSC wavetable amplitude.

    void generateTremulant(); // Generate tremulant osc waveform for a subframe.

    std::vector<std::shared_ptr<Division>> divisions{};
    std::vector<GlobalPiston>              pistons{};

    StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> summingFrameBuffer;
    StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> divisionFrameBuffer;
    StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> voiceFrameBuffer;
    StaticAudioBuffer<BLOCK_FRAMES, 1>               tremulantFrameBuffer;
    std::shared_ptr<VoicePool<>>                     voicePool{ std::make_shared<VoicePool<>>() };

    float tremulantPhaseRadians{ 0.0f };
};
