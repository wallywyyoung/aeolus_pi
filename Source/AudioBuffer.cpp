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

#include "AudioBuffer.h"

#include <algorithm>

void AudioBuffer::clear() { audioBuffer.assign(audioBuffer.size(), 0.0f); }

void AudioBuffer::applyGain(const float gain) {
    std::ranges::transform(audioBuffer, audioBuffer.begin(), [&](const float element) { return element * gain; });
}

void AudioBuffer::addFrom(const uint32_t toChannel, const uint32_t toStartOffset, const AudioBuffer &from, const uint32_t fromChannel, const uint32_t fromStartOffset, const uint32_t sampleCount) {
    const auto toChannelStart = &audioBuffer[toChannel * bufferSize + toStartOffset];
    const auto fromChannelStart = from.getReadPointer(fromChannel)  + fromStartOffset;
    std::transform(fromChannelStart, fromChannelStart + sampleCount, toChannelStart, toChannelStart, std::plus());
}