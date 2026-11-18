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

#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>

template <size_t BUFFER_SIZE = 1024U, size_t PROCESS_SIZE = BUFFER_SIZE>
class DelayLegacy {
    static_assert(BUFFER_SIZE >= PROCESS_SIZE * 4U, "Delay line needs to be several times larger than process frames or the circularBuffer will overwrite itself.");
    std::array<float, BUFFER_SIZE> circularBuffer{ 0.0F };
    size_t                         writeIndex{ 0U };

  public:
    void write(const float x) noexcept {
        if (writeIndex == 0) {
            writeIndex = circularBuffer.size() - 1U;
        } else {
            --writeIndex;
        }
        circularBuffer[writeIndex] = x;
    }
    [[nodiscard]] float read(const float delayFrames) const {
        assert(delayFrames >= 0.0F);
        const auto wholeFrames = static_cast<size_t>(delayFrames);
        const auto frac        = delayFrames - static_cast<float>(wholeFrames);
        const auto index       = (wholeFrames + writeIndex) % circularBuffer.size();
        const auto a           = circularBuffer[index];
        const auto b           = circularBuffer[(index + 1U) % circularBuffer.size()];
        return std::lerp(a, b, frac);
    }
};
