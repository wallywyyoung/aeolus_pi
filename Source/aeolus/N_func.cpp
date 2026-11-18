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

#include "aeolus/N_func.h"
#include <cassert>

N_func::N_func(float v) {
    _v.fill(v);
}

void N_func::setValue(uint32_t idx, const float v) {
    assert(idx < N_NOTES);

    _v[idx] = v;
    _b |= 1U << idx;

    auto j = idx;

    while (j > 0 && !(_b & (1U << (j - 1U))))
        --j;

    if (j == 0) {
        for (; j != idx; ++j)
            _v[j] = v;
    } else {
        const auto  below = j - 1U;
        const float d     = (_v[below] - v) / (static_cast<float>(below) - static_cast<float>(idx));

        for (; j != idx; ++j)
            _v[j] = v + (static_cast<float>(j) - static_cast<float>(idx)) * d;
    }

    j = idx + 1U;

    while ((j < N_NOTES) && !(_b & (1U << j)))
        ++j;

    if (j > N_NOTES - 1U) {
        while (--j != idx)
            _v[j] = v;
    } else {
        const float d = (_v[j] - v) / static_cast<float>(j - idx);

        while (--j != idx)
            _v[j] = v + static_cast<float>(j - idx) * d;
    }
}

void N_func::clearValue(uint32_t idx) {
    assert(idx < N_NOTES);

    const auto m = 1U << idx;

    if (!(_b & m) || (_b == m))
        return;

    _b ^= m;

    auto below = idx;
    while ((below > 0U) && !(_b & (1U << (below - 1U))))
        --below;

    auto k = idx + 1U;

    while ((k <= N_NOTES - 1U) && !(_b & (1U << k)))
        ++k;

    if (below > 0U && k < N_NOTES) {
        const auto  j = below - 1U;
        const float d = (_v[k] - _v[j]) / static_cast<float>(k - j);

        for (auto i = j + 1U; i < k; i++)
            _v[i] = _v[j] + static_cast<float>(i - j) * d;
    } else if (below > 0U) {
        auto        j = below - 1U;
        const float d = _v[j];

        while (j < N_NOTES - 1U)
            _v[++j] = d;
    } else if (k < N_NOTES) {
        const float d = _v[k];

        while (k > 0)
            _v[--k] = d;
    }
}

float N_func::getValue(uint32_t idx) const {
    assert(idx < _v.size());
    return _v[idx];
}

bool N_func::isSet(uint32_t idx) const {
    assert(idx < _v.size());
    return (_b & (1U << idx)) != 0U;
}

float N_func::operator[](const uint32_t note) const {
    const auto i = note / NOTES_GAP;
    const auto k = note - NOTES_GAP * i;
    float      v = _v[i];

    if (k) {
        // Apply linear interpolation if falls into the gap.
        assert(i + 1U < _v.size());
        v += static_cast<float>(k) * (_v[i + 1U] - v) / NOTES_GAP;
    }

    return v;
}
