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

#include "MemoryConstants.h"
#include <atomic>
#include <functional>
#include <memory>
#include <optional>
#include <rtmidi/RtMidi.h>
#include <thread>

struct MidiData;

class RtMidiInterface {
    //    General
    static constexpr auto CONFIG_FILE = "./Resources/configs/audio.json";
    //    Midi
    struct MidiThreadObjects {
        std::function<void(const MidiData &)> submitMidiEvent;
        std::atomic<bool>                     runningMidi{ false };
        RtMidiIn                             *midiIn;
    };
    alignas(CACHE_LINE_BYTES) MidiThreadObjects midiThreadObjects{};
    std::thread midiThread;

    //    Midi
    void                                  initMidi(const std::string &clientName);
    void                                  beginPollMidi();
    static void                          *midiHandler(const MidiThreadObjects *midiThreadObjects);
    void                                  endPollMidi();
    [[nodiscard]] std::optional<uint32_t> getMidiClientId(const std::string &clientName) const;

  public:
    explicit RtMidiInterface(const std::function<void(const MidiData &)> &submitMidi);
    ~RtMidiInterface();
};
