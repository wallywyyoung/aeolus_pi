// ----------------------------------------------------------------------------
//
//  Copyright (C) 2026 Wally Young <wallywyyoung@users.noreply.github.com>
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

#include "IAudioInterface.h"
#include "MemoryConstants.h"
#include <functional>
#include <memory>

class AudioInterface : IAudioInterface {
    std::unique_ptr<IAudioInterface> implementation;

  public:
    explicit AudioInterface(std::function<void(float (&out)[BLOCK_SAMPLES])> processAudio);
    ~AudioInterface() override = default;
    [[nodiscard]] std::optional<long>                  getVolumeMillibel() const override;
    std::optional<long>                                setVolumeMillibel(long millibel) override;
    [[nodiscard]] std::optional<std::pair<long, long>> getVolumeRangeMillibel() override;
};