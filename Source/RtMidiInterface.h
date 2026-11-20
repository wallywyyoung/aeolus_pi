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

#include "IMidiInterface.h"
#include "MemoryConstants.h"
#include <atomic>
#include <functional>
#include <optional>
#include <rtmidi/RtMidi.h>
#include <thread>

struct MidiData;

class RtMidiInterface final : public IMidiInterface {
    struct MidiThreadObjects {
        std::function<void(const MidiData &)> submitMidiEvent;
        std::atomic<bool>                     runningMidi{ false };
        std::unique_ptr<RtMidiIn>             midiIn;
    };
    alignas(CACHE_LINE_BYTES) MidiThreadObjects midiThreadObjects{};
    std::thread             midiThread;
    std::optional<uint32_t> currentClientId{ std::nullopt };

    static void                          *midiHandler(const MidiThreadObjects *midiThreadObjects);
    [[nodiscard]] std::optional<uint32_t> getMidiClientId(const std::string &clientName) const;

  public:
    explicit RtMidiInterface(const std::function<void(const MidiData &)> &submitMidi);
    ~RtMidiInterface() override;
    std::vector<std::pair<uint32_t, std::string>> getClients() override;
    bool                                          setClient(uint32_t clientIndex) override;
    [[nodiscard]] std::optional<uint32_t>         getCurrentClientId() const override;
    [[nodiscard]] bool                            getRunning() const override;
    bool                                          beginPollMidi() override;
    bool                                          endPollMidi() override;
};
