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
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

struct MidiData;

class MidiInterface final : IMidiInterface {
    std::unique_ptr<IMidiInterface> implementation;

  public:
    using SubmitMidiEvent = std::function<void(const MidiData &)>;
    explicit MidiInterface(const SubmitMidiEvent &submitMidiEvent);
    std::vector<std::pair<uint32_t, std::string>> getClients() override;
    bool                                          setClient(uint32_t clientId) override;
    [[nodiscard]] std::optional<uint32_t>         getCurrentClientId() const override;
    [[nodiscard]] bool                            getRunning() const override;
    bool                                          beginPollMidi() override;
    bool                                          endPollMidi() override;
};