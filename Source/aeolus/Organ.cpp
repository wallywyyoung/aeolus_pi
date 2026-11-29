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

#include "aeolus/Organ.h"
#include "aeolus/DivisionFactory.h"
#include "aeolus/utilities/SimdUtilities.h"
#include <cassert>
#include <memory>

Organ::Organ(const std::function<std::shared_ptr<RankWave>(const std::string &)> &getStopByName) {
    DivisionFactory::initFromJson(divisions, getStopByName, voicePool);
}

void Organ::setDivisionNoteOn(const uint32_t division, const uint32_t note) {
    divisions[division]->setNoteOn(note);
}

void Organ::setDivisionNoteOff(const uint32_t division, const uint32_t note) {
    divisions[division]->setNoteOff(note);
}

void Organ::setDivisionAllNotesOff(const uint32_t division) {
    divisions[division]->setAllNotesOff();
}

void Organ::setGlobalAllNotesOff() {
    for (const auto &division : divisions) {
        division->setAllNotesOff();
    }
}

void Organ::handleDivisionSwell(const uint32_t division, const float position) {
    divisions[division]->handleSwell(position);
};

void Organ::setDivisionStopOn(const uint32_t division, const uint32_t stop) {
    divisions[division]->setStopOn(stop);
}

void Organ::setDivisionStopOff(const uint32_t division, const uint32_t stop) {
    divisions[division]->setStopOff(stop);
}

void Organ::setDivisionStopToggle(const uint32_t division, const uint32_t stop) {
    divisions[division]->setStopToggle(stop);
}

void Organ::setDivisionAllStopsOff(const uint32_t division) {
    divisions[division]->setAllStopsOff();
}

void Organ::setDivisionAllStopsOn(const uint32_t division) {
    divisions[division]->setAllStopsOn();
}

void Organ::setGlobalAllStopsOff() {
    for (const auto &division : divisions) {
        division->setAllStopsOff();
    }
}

void Organ::setGlobalAllStopsOn() {
    for (const auto &division : divisions) {
        division->setAllStopsOn();
    }
}

void Organ::setDivisionCouplerOn(const uint32_t division, const uint32_t coupler) {
    divisions[division]->setCouplerOn(coupler);
}

void Organ::setDivisionCouplerOff(const uint32_t division, const uint32_t coupler) {
    divisions[division]->setCouplerOff(coupler);
}

void Organ::setDivisionTremulantOn(const uint32_t division) {
    divisions[division]->setTremulantOn();
}

void Organ::setDivisionTremulantOff(const uint32_t division) {
    divisions[division]->setTremulantOff();
}

void Organ::setDivisionPiston(const uint32_t division, const uint32_t piston) {
    divisions[division]->setPiston(piston);
}

void Organ::recallDivisionPiston(const uint32_t division, const uint32_t piston) {
    divisions[division]->recallPiston(piston);
}

void Organ::setGlobalPiston(const uint32_t piston) {
    if (pistons.size() <= piston) {
        pistons.resize(piston + 1);
    }
    pistons[piston] = captureStateAsPiston();
}

void Organ::recallGlobalPiston(const uint32_t piston) {
    if (pistons.size() <= piston) {
        return;
    }
    recallGlobalPiston(pistons[piston]);
}

void Organ::recallGlobalPiston(const GlobalPiston &piston) {
    assert(piston.divisions.size() == divisions.size());
    for (size_t i = 0U; i < piston.divisions.size(); ++i) {
        divisions[i]->recallPiston(piston.divisions[i]);
    }
}

Organ::GlobalPiston Organ::captureStateAsPiston() const {
    GlobalPiston globalPiston{};
    globalPiston.divisions.reserve(divisions.size());
    for (const auto &division : divisions) {
        globalPiston.divisions.emplace_back(division->captureStateAsPiston());
    }
    return globalPiston;
}

void Organ::process(float (&out)[BLOCK_SAMPLES]) {
    arm_fill_f32(0.0f, out, BLOCK_SAMPLES);
    const static auto LEFT_BUFFER  = divisionFrameBuffer.getReadPointer(0);
    const static auto RIGHT_BUFFER = divisionFrameBuffer.getReadPointer(1);
    generateTremulant();
    for (const auto &division : divisions) {
        if (!division->process(divisionFrameBuffer, voiceFrameBuffer)) {
            continue;
        }
        division->modulate(divisionFrameBuffer, tremulantFrameBuffer);
        arm_add_f32(out, LEFT_BUFFER, out, BLOCK_FRAMES);
        arm_add_f32(out + BLOCK_FRAMES, RIGHT_BUFFER, out + BLOCK_FRAMES, BLOCK_FRAMES);
    }
}

// TODO: Index, batch, vectorize
void Organ::generateTremulant() {
    auto buffer = tremulantFrameBuffer.getWritePointer(0);
    for (auto i = 0U; i < BLOCK_FRAMES; ++i) {
        const float s = arm_sin_f32(tremulantPhaseRadians);
        buffer[i]     = s * TREMULANT_LEVEL;
        tremulantPhaseRadians += TREMULANT_RADIANS_PER_FRAME;
        if (tremulantPhaseRadians >= std::numbers::pi_v<float> * 2) {
            tremulantPhaseRadians -= std::numbers::pi_v<float> * 2;
        }
    }
}
