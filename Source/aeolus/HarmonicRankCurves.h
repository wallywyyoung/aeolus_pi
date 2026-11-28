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
#pragma once

#include "aeolus/RankCurve.h"
#include <cassert>

/**
 * @brief Interpolated per-note look-up table for harmonics.
 *
 * This class keeps a RankCurve for each of HARMONICS_COUNT harmonics.
 */
class HarmonicRankCurves final {
  public:
    constexpr static uint32_t HARMONICS_COUNT = 128U;

    HarmonicRankCurves() = delete;
    explicit HarmonicRankCurves(float value);

    void setValue(uint32_t index, float value);
    void clearValue(uint32_t index);

    RankCurve &operator[](const uint32_t harmonic) {
        assert(harmonic < harmonicCurves.size());
        return harmonicCurves[harmonic];
    }
    const RankCurve &operator[](const uint32_t harmonic) const {
        assert(harmonic < harmonicCurves.size());
        return harmonicCurves[harmonic];
    }

  private:
    std::array<RankCurve, HARMONICS_COUNT> harmonicCurves{};
};
