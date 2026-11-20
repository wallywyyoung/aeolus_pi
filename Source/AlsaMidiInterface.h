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

#ifdef LINUX

#include "IMidiInterface.h"
#include "MemoryConstants.h"
#include <alsa/asoundlib.h>
#include <atomic>
#include <functional>
#include <memory>
#include <thread>

struct MidiData;
struct pollfd;

class AlsaMidiInterface final : public IMidiInterface {
    struct MidiThreadObjects {
        std::function<void(const MidiData &)> submitMidiEvent;
        std::atomic<bool>                     runningMidi{ false };
        snd_seq_t                            *sequencer{};
        snd_midi_event_t                     *decoder{};
        int                                   portID{};
        int                                   stopEventFd{ -1 };
    };
    alignas(CACHE_LINE_BYTES) MidiThreadObjects midiThreadObjects{};
    std::thread             midiThread;
    std::optional<uint32_t> currentClientIndex{ std::nullopt };

    static void                          *midiHandler(const MidiThreadObjects *midiThreadObjects);
    [[nodiscard]] std::optional<uint32_t> getMidiClientId(const std::string &clientName) const;

  public:
    explicit AlsaMidiInterface(std::function<void(const MidiData &)> submitMidi);
    ~AlsaMidiInterface() override;
    std::vector<std::pair<uint32_t, std::string>> getClients() override;
    bool                                          setClient(uint32_t clientIndex) override;
    [[nodiscard]] std::optional<uint32_t>         getCurrentClientId() const override;
    [[nodiscard]] bool                            getRunning() const override;
    bool                                          beginPollMidi() override;
    bool                                          endPollMidi() override;
};

#endif
