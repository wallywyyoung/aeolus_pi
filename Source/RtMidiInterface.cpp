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

#include "RtMidiInterface.h"
#include "MidiData.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

RtMidiInterface::RtMidiInterface(const std::function<void(const MidiData &)> &submitMidi)
    : midiThreadObjects{ .submitMidiEvent = submitMidi } {
    std::ifstream stream(CONFIG_FILE);
    auto          config         = nlohmann::json::parse(stream);
    const auto    midiClientName = static_cast<std::string>(config["midiClientName"]);
    initMidi(midiClientName);
    beginPollMidi();
}

RtMidiInterface::~RtMidiInterface() {
    endPollMidi();
    delete midiThreadObjects.midiIn;
}

void RtMidiInterface::initMidi(const std::string &clientName) {
    try {
        midiThreadObjects.midiIn = new RtMidiIn();
    } catch (RtMidiError &error) {
        throw std::runtime_error(error.getMessage());
    }

    const auto port = getMidiClientId(clientName);
    if (!port.has_value()) {
        throw std::runtime_error("RtMidiInterface::initMidi: No port matches the client name specified!");
    }
    midiThreadObjects.midiIn->openPort(port.value());
    midiThreadObjects.midiIn->ignoreTypes(false, false, false);
}

void RtMidiInterface::beginPollMidi() {
    midiThreadObjects.runningMidi = true;
    midiThread                    = std::thread(&midiHandler, &midiThreadObjects);
}

void *RtMidiInterface::midiHandler(const MidiThreadObjects *m) {
    std::vector<unsigned char> message{ 0U };
    do {
        m->midiIn->getMessage(&message);
        if (!message.empty()) {
            if (auto midiData = MidiData(message); midiData.valid()) {
                try {
                    m->submitMidiEvent(midiData);
                } catch (const std::exception &e) {
                    std::cerr << "RtMidiInterface::beginPollMidi - Exception thrown: " << e.what() << std::endl;
                } catch (...) {
                    std::cerr << "RtMidiInterface::beginPollMidi - Unknown exception in MIDI processing!" << std::endl;
                }
                message.resize(0U);
            }
        }
        sched_yield();
    } while (m->runningMidi);
    return nullptr;
}

void RtMidiInterface::endPollMidi() {
    midiThreadObjects.runningMidi = false;
    if (midiThread.joinable()) {
        midiThread.join();
    }
}

std::optional<uint32_t> RtMidiInterface::getMidiClientId(const std::string &clientName) const {
    const auto portCount = midiThreadObjects.midiIn->getPortCount();
    for (auto i = 0U; i < portCount; ++i) {
        try {
            if (clientName == midiThreadObjects.midiIn->getPortName(i)) {
                return i;
            }
        } catch (RtMidiError &error) {
            throw std::runtime_error(error.getMessage());
        }
    }
    return std::nullopt;
}
