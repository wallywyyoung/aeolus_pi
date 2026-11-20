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

#include "MidiInterface.h"
#include <fstream>
#include <nlohmann/json.hpp>
#ifdef LINUX
#include "AlsaMidiInterface.h"
#elifdef MACOS
#include "RtMidiInterface.h"
#else
#error "No midi implementation for this platform."
#endif

MidiInterface::MidiInterface(const SubmitMidiEvent &submitMidiEvent)
    :
#ifdef LINUX
      implementation{ std::make_unique<AlsaMidiInterface>(submitMidiEvent) }
#elifdef MACOS
      implementation{ std::make_unique<RtMidiInterface>(submitMidiEvent) }
#endif
{
    static constexpr auto CONFIG_FILE = "./Resources/configs/audio.json";
    std::ifstream         stream(CONFIG_FILE);
    auto                  config         = nlohmann::json::parse(stream);
    const auto            midiClientName = static_cast<std::string>(config["midiClientName"]);
    auto                  clients        = implementation->getClients();
    if (clients.empty()) {
        return;
    }
    std::optional<uint32_t> clientIndex{ std::nullopt };
    for (const auto &[port, name] : clients) {
        if (name == midiClientName) {
            clientIndex = port;
            break;
        }
    }
    if (!clientIndex.has_value()) {
        clientIndex = clients.front().first;
    }
    implementation->setClient(clientIndex.value());
    implementation->beginPollMidi();
}

std::vector<std::pair<uint32_t, std::string>> MidiInterface::getClients() {
    return implementation->getClients();
}

bool MidiInterface::setClient(const uint32_t clientId) {
    return implementation->setClient(clientId);
}

std::optional<uint32_t> MidiInterface::getCurrentClientId() const {
    return implementation->getCurrentClientId();
}

bool MidiInterface::getRunning() const {
    return implementation->getRunning();
}

bool MidiInterface::beginPollMidi() {
    return implementation->beginPollMidi();
}

bool MidiInterface::endPollMidi() {
    return implementation->endPollMidi();
}
