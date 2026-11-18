// ----------------------------------------------------------------------------
//
//  Copyright (C) 2026 Wally Young <wallywyyoung@users.noreply.github.com>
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

#include "aeolus/Sequencer.h"
#include <cassert>

Sequencer::Sequencer(Organ &engine, const uint32_t numSteps)
    : engine{ engine },
      steps(numSteps),
      currentStep{ 0U },
      dirty{ true } {
}

void Sequencer::captureStateToCurrentStep() {
    steps[currentStep] = engine.captureStateAsPiston();
    dirty              = false;
}

void Sequencer::captureStateToStep(const uint32_t index) {
    assert(index < steps.size());

    steps[index] = engine.captureStateAsPiston();

    // Current state now matches the sequencer step, so we switch to it
    currentStep = index;
    dirty       = false;
}

auto Sequencer::setStep(const uint32_t index, const bool captureCurrentState) -> void {
    assert(index < steps.size());
    if (captureCurrentState) {
        captureStateToCurrentStep();
    }

    currentStep = index;
    engine.recallGlobalPiston(steps[currentStep]);
    dirty = false;
}

void Sequencer::stepBackward() {
    if (currentStep > 0) {
        setStep(currentStep - 1);
    }
}

void Sequencer::stepForward() {
    if (currentStep + 1U < steps.size()) {
        setStep(currentStep + 1);
    }
}
