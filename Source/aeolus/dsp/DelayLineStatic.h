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

#include "aeolus/utilities/SimdUtilities.h"
#include <algorithm>
#include <arm_math.h>
#include <array>
#include <cmath>

template <size_t BUFFER_SIZE = 1024, size_t PROCESS_SIZE = BUFFER_SIZE>
class DelayLineStatic {
    static_assert(BUFFER_SIZE >= PROCESS_SIZE * 4, "Delay line needs to be several times larger than process frames or the circularBuffer will overwrite itself.");

    std::array<float, BUFFER_SIZE> circularBuffer{ 0.0f };
    size_t                         writeIndex{ 0 };

    static void copyReverseCircular(const float *buffer, float *dst, const size_t nElements, const size_t bufferSize, const size_t index) noexcept {
        const auto firstHalfNumberElements  = bufferSize - index;
        const auto secondHalfNumberElements = nElements - firstHalfNumberElements;
        std::reverse_copy(buffer, buffer + secondHalfNumberElements, dst);
        std::reverse_copy(buffer + index, buffer + index + firstHalfNumberElements, dst + secondHalfNumberElements);
    }

  public:
    explicit DelayLineStatic() = default;

    static constexpr size_t size() noexcept {
        return BUFFER_SIZE;
    }

    void reset() {
        writeIndex = 0;
        arm_fill_f32(0.0f, circularBuffer.data(), static_cast<uint32_t>(circularBuffer.size()));
    }

    void process(std::array<float, PROCESS_SIZE> &src, const size_t delayFrames) noexcept {
        writeIndex            = (writeIndex + circularBuffer.size() - src.size()) % circularBuffer.size();
        const auto delayIndex = (delayFrames + writeIndex) % circularBuffer.size();
        if (circularBuffer.size() - writeIndex >= src.size()) {
            std::reverse_copy(src.begin(), src.end(), &circularBuffer[writeIndex]);
        } else {
            const auto firstHalfNumberElements = circularBuffer.size() - writeIndex;
            std::reverse_copy(src.end() - firstHalfNumberElements, src.end(), circularBuffer.begin() + writeIndex);
            std::reverse_copy(src.begin(), src.end() - firstHalfNumberElements, circularBuffer.begin());
        }
        if (delayIndex + src.size() <= circularBuffer.size()) {
            std::reverse_copy(circularBuffer.begin() + delayIndex, circularBuffer.begin() + delayIndex + src.size(), src.begin());
        } else {
            copyReverseCircular(circularBuffer.begin(), src.begin(), src.size(), circularBuffer.size(), delayIndex);
        }
    }

    void writeBuffer(std::array<float, PROCESS_SIZE> &src) {
        writeIndex = (writeIndex + circularBuffer.size() - src.size()) % circularBuffer.size();
        if (circularBuffer.size() - writeIndex >= src.size()) {
            std::reverse_copy(src.begin(), src.end(), &circularBuffer[writeIndex]);
        } else {
            const auto firstHalfNumberElements = circularBuffer.size() - writeIndex;
            std::reverse_copy(src.end() - firstHalfNumberElements, src.end(), circularBuffer.begin() + writeIndex);
            std::reverse_copy(src.begin(), src.end() - firstHalfNumberElements, circularBuffer.begin());
        }
    }

    void processLerpMono(std::array<float, PROCESS_SIZE> &src, const float delayFrames) {
        float       integral;
        const float fraction = std::modf(delayFrames, &integral);
        if (fraction == 0.0f) {
            process(src, static_cast<size_t>(integral));
            return;
        }
        writeIndex            = (writeIndex + circularBuffer.size() - src.size()) % circularBuffer.size();
        const auto delayIndex = (static_cast<size_t>(integral) + writeIndex) % circularBuffer.size();
        if (circularBuffer.size() - writeIndex >= src.size()) {
            std::reverse_copy(src.begin(), src.end(), &circularBuffer[writeIndex]);
        } else {
            const auto firstHalfNumberElements = circularBuffer.size() - writeIndex;
            std::reverse_copy(src.end() - firstHalfNumberElements, src.end(), circularBuffer.begin() + writeIndex);
            std::reverse_copy(src.begin(), src.end() - firstHalfNumberElements, circularBuffer.begin());
        }

        const auto count   = src.size();
        const auto ring    = circularBuffer.data();
        const auto inPlace = std::min(count, circularBuffer.size() - 1 - delayIndex);
        SimdUtilities::reverseLerpF32(ring + delayIndex, ring + delayIndex + 1, fraction, src.data() + count - inPlace, inPlace);
        if (inPlace < count) {
            src[count - 1 - inPlace] = circularBuffer.back() + fraction * (circularBuffer.front() - circularBuffer.back());
            SimdUtilities::reverseLerpF32(ring, ring + 1, fraction, src.data(), count - inPlace - 1);
        }
    }
};