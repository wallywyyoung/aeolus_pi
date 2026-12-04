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
// ---------------------------------------------------------------------------

#pragma once

#include "ObjectBuffer.h"
#include "RealtimeWorker.h"
#include "aeolus/Voice.h"
#include <array>
#include <vector>

class VoicePool {
  public:
    constexpr static size_t MAX_VOICES = 1024UZ;

    explicit VoicePool();
    ~VoicePool()                            = default;
    VoicePool(const VoicePool &)            = delete;
    VoicePool &operator=(const VoicePool &) = delete;

    Voice *getVoice(const std::shared_ptr<StaticPipe> &pipeWave, const float outputGain, const float chiffGain, const uint32_t stopIndex);
    void   releaseVoice(Voice *&voice);

    [[nodiscard]] size_t activeCount() const noexcept;

  private:
    constexpr static int                    CLEANER_THREAD_PRIORITY = 50;
    std::array<Voice, MAX_VOICES>           pool{};
    std::vector<Voice *>                    freeVoices;
    ObjectBuffer<Voice *, MAX_VOICES + 1UZ> used;
    ObjectBuffer<Voice *, MAX_VOICES + 1UZ> cleared;
    size_t                                  inUse{ 0UZ };
    RealtimeWorker                          cleaner{ "aeolus-voices", CLEANER_THREAD_PRIORITY, [this] { clear(); } };

    void clear();
};
