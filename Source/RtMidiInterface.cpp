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
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include "MidiData.h"

static MidiData createMidiData(const std::vector<uint8_t> &event) {
    enum MIDI_EVENT : uint8_t {
        NOTE_ON = 0x90,
        NOTE_OFF = 0x80,
        CONTROLLER_CHANGE = 0xB0,
        PROGRAM_CHANGE = 0xC0,
    };
    const auto eventCode = event[0] & 0xF0U;
    MidiData midiData{};
    midiData.channel = event[0] & 0x0FU;
    switch (eventCode) {
        case NOTE_ON: {
            const bool hasVelocity = event[2] != 0;
            midiData.eventType = hasVelocity ? MidiData::NOTE_ON : MidiData::NOTE_OFF;
            midiData.param = event[1];
            break;
        }
        case NOTE_OFF: {
            midiData.eventType = MidiData::NOTE_OFF;
            midiData.param = event[1];
            break;
        }
        case CONTROLLER_CHANGE: {
            midiData.eventType = MidiData::CC;
            midiData.param = event[1];
            midiData.value = event[2];
            break;
        }
        case PROGRAM_CHANGE: {
            midiData.eventType = MidiData::PC;
            midiData.value = event[1];
            break;
        }
        default: {
            midiData.eventType = MidiData::INVALID;
            break;
        }
    }
    return midiData;
}

RtMidiInterface::RtMidiInterface(const std::function<void(const MidiData &)> &submitMidi) :
    midiThreadObjects{.submitMidiEvent = submitMidi} {
    std::ifstream stream(CONFIG_FILE);
    auto config = nlohmann::json::parse(stream);
    const auto midiClientName = static_cast<std::string>(config["midiClientName"]);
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
    } catch (RtMidiError &error) { throw std::runtime_error(error.getMessage()); }

    const auto port = getMidiClientId(clientName);
    if (port == -1) {
        throw std::runtime_error("RtMidiInterface::initMidi: No port matches the client name specified!");
    }
    midiThreadObjects.midiIn->openPort(port);
    midiThreadObjects.midiIn->ignoreTypes(false, false, false);
}

void RtMidiInterface::beginPollMidi() {
    midiThreadObjects.runningMidi = true;
    midiThread = std::thread(&midiHandler, &midiThreadObjects);
}

void *RtMidiInterface::midiHandler(const MidiThreadObjects *m) {
    std::vector<unsigned char> message{0U};
    do {
        auto deltaTime = m->midiIn->getMessage(&message);
        if (!message.empty()) {
            std::cerr << "GOT EVENT" << std::endl;
            if (MidiData midiData = createMidiData(message); midiData.valid()) {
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
    if (midiThread.joinable()) { midiThread.join(); }
}

int RtMidiInterface::getMidiClientId(const std::string &clientName) const {
    const auto portCount = midiThreadObjects.midiIn->getPortCount();
    int port{-1};
    for (auto i = 0; i < portCount; ++i) {
        try {
            if (clientName == midiThreadObjects.midiIn->getPortName(i)) {
                port = i;
                break;
            }
        } catch (RtMidiError &error) { throw std::runtime_error(error.getMessage()); }
    }
    return port;
}
