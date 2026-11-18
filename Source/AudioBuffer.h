// ----------------------------------------------------------------------------
//
//  Copyright (C) 2025 Wally Young <wallywyyoung@users.noreply.github.com>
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

#include "MemoryConstants.h"
#include <vector>

class AudioBuffer {
  protected:
    uint32_t channels;
    uint32_t bufferSize{};

    alignas(CACHE_LINE_BYTES) std::vector<float> audioBuffer{};

  public:
    explicit AudioBuffer() = delete;

    AudioBuffer(const uint32_t channels, const uint32_t bufferSize)
        : channels(channels),
          bufferSize(bufferSize),
          audioBuffer(channels * bufferSize, 0.0f) {
    }

    void setBuffer(const std::vector<float> &newBuffer) {
        audioBuffer = newBuffer;
    }

    void applyGain(float gain);

    float *getWritePointer(const uint32_t channel) {
        return &audioBuffer[channel * bufferSize];
    }

    [[nodiscard]] const float *getReadPointer(const uint32_t channel, const uint32_t offset = 0) const {
        return &audioBuffer[channel * bufferSize + offset];
    }

    [[nodiscard]] uint32_t getNumberFrames() const {
        return bufferSize;
    }

    [[nodiscard]] uint32_t getNumChannels() const {
        return channels;
    }

    void addFrom(uint32_t toChannel, uint32_t toStartOffset, const AudioBuffer &from, uint32_t fromChannel, uint32_t fromStartOffset, uint32_t sampleCount);

    void clear();
};
