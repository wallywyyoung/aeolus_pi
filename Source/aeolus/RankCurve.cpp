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

#include "aeolus/RankCurve.h"
#include <cassert>

RankCurve::RankCurve(const float value) {
    values.fill(value);
}
RankCurve::RankCurve(const std::array<float, CONTROL_POINTS_COUNT> &pointValues, uint32_t pointMask)
    : bitmask(pointMask),
      values(pointValues) {
}

void RankCurve::setValue(const uint32_t index, const float value) {
    assert(index < CONTROL_POINTS_COUNT);

    values[index] = value;
    bitmask |= 1U << index;

    auto gapStart = index;
    while (gapStart > 0U && !isSet(gapStart - 1U)) {
        --gapStart;
    }

    if (gapStart == 0) {
        for (auto point = 0U; point != index; ++point) {
            values[point] = value;
        }
    } else {
        const auto lower = gapStart - 1U;
        const auto slope = (values[lower] - value) / (static_cast<float>(lower) - static_cast<float>(index));
        for (auto point = gapStart; point != index; ++point) {
            values[point] = value + (static_cast<float>(point) - static_cast<float>(index)) * slope;
        }
    }

    auto upper = index + 1U;
    while (upper < CONTROL_POINTS_COUNT && !isSet(upper)) {
        ++upper;
    }
    if (upper == CONTROL_POINTS_COUNT) {
        for (auto point = index + 1U; point != CONTROL_POINTS_COUNT; ++point) {
            values[point] = value;
        }
    } else {
        const auto slope = (values[upper] - value) / static_cast<float>(upper - index);
        for (auto point = index + 1U; point != upper; ++point) {
            values[point] = value + static_cast<float>(point - index) * slope;
        }
    }
}

void RankCurve::clearValue(const uint32_t index) {
    assert(index < CONTROL_POINTS_COUNT);

    const auto pointBit = 1U << index;
    if (!isSet(index) || bitmask == pointBit) {
        return;
    }
    bitmask ^= pointBit;

    auto gapStart = index;
    while ((gapStart > 0U) && !isSet(gapStart - 1U)) {
        --gapStart;
    }

    auto upper = index + 1U;
    while (upper < CONTROL_POINTS_COUNT && !isSet(upper)) {
        ++upper;
    }

    const bool hasLower = gapStart > 0U;
    const bool hasUpper = upper < CONTROL_POINTS_COUNT;

    if (hasLower && hasUpper) {
        const auto lower = gapStart - 1U;
        const auto slope = (values[upper] - values[lower]) / static_cast<float>(upper - lower);
        for (auto point = gapStart; point != upper; ++point) {
            values[point] = values[lower] + static_cast<float>(point - lower) * slope;
        }
    } else if (hasLower) {
        const auto lower = gapStart - 1U;
        for (auto point = gapStart; point != CONTROL_POINTS_COUNT; ++point) {
            values[point] = values[lower];
        }
    } else if (hasUpper) {
        for (auto point = 0U; point != upper; ++point) {
            values[point] = values[upper];
        }
    }
}

bool RankCurve::isSet(const uint32_t index) const {
    assert(index < values.size());
    return (bitmask & (1U << index)) != 0U;
}

float RankCurve::operator[](const uint32_t note) const {
    const auto lowerPoint     = note / SEMITONE_GAP;
    const auto semitonesAbove = note - SEMITONE_GAP * lowerPoint;
    float      result         = values[lowerPoint];
    if (semitonesAbove != 0U) {
        // Apply linear interpolation if falls into the gap.
        assert(lowerPoint + 1U < values.size());
        result += static_cast<float>(semitonesAbove) * (values[lowerPoint + 1U] - result) / SEMITONE_GAP;
    }
    return result;
}
