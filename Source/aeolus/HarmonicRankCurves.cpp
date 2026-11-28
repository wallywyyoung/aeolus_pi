// ----------------------------------------------------------------------------
//
//  Copyright (C) 2025 Wally Young <wallywyyoung@users.noreply.github.com>
//  Copyright (C) 2021 Arthur Benilov <arthur.benilov@gmail.com>
//  Copyright (C) 2003-2013 Fons Adriaensen <fons@linuxaudio.org>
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

#include "aeolus/HarmonicRankCurves.h"

HarmonicRankCurves::HarmonicRankCurves(const float value) {
    harmonicCurves.fill(RankCurve(value));
}

void HarmonicRankCurves::setValue(const uint32_t index, const float value) {
    assert(index < RankCurve::CONTROL_POINTS_COUNT);
    for (auto &harmonicCurve : harmonicCurves) {
        harmonicCurve.setValue(index, value);
    }
}

void HarmonicRankCurves::clearValue(const uint32_t index) {
    assert(index < RankCurve::CONTROL_POINTS_COUNT);
    for (auto &harmonicCurve : harmonicCurves) {
        harmonicCurve.clearValue(index);
    }
}
