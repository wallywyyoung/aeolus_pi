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

#ifdef LINUX

#include "AlsaMidiInterface.h"
#include "MidiData.h"
#include "RealtimeHelpers.h"

#include <array>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <pthread.h>
#include <span>
#include <sys/eventfd.h>
#include <sys/poll.h>
#include <vector>

using namespace std::literals::chrono_literals;

static void AlsaErrorChecker(const int error, const std::string &method) {
    if (error < 0) {
        throw std::runtime_error(method + " failed: " + static_cast<std::string>(snd_strerror(error)));
    }
}

AlsaMidiInterface::AlsaMidiInterface(std::function<void(const MidiData &)> submitMidi)
    : midiThreadObjects{ .submitMidiEvent = submitMidi } {
    AlsaErrorChecker(snd_seq_open(&midiThreadObjects.sequencer, "default", SND_SEQ_OPEN_INPUT, SND_SEQ_NONBLOCK), "snd_seq_open");
    AlsaErrorChecker(snd_seq_set_client_name(midiThreadObjects.sequencer, "Aeolus"), "snd_seq_set_client_name");
    AlsaErrorChecker(midiThreadObjects.portID = snd_seq_create_simple_port(midiThreadObjects.sequencer, "Midi Listener", SND_SEQ_PORT_CAP_WRITE | SND_SEQ_PORT_CAP_SUBS_WRITE, SND_SEQ_PORT_TYPE_APPLICATION | SND_SEQ_PORT_TYPE_MIDI_GM | SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_SYNTHESIZER), "snd_seq_create_simple_port");
    AlsaErrorChecker(snd_midi_event_new(0, &midiThreadObjects.decoder), "snd_midi_event_new");
    snd_midi_event_no_status(midiThreadObjects.decoder, 1);
    AlsaErrorChecker(snd_seq_nonblock(midiThreadObjects.sequencer, 1), "snd_seq_nonblock");
    midiThreadObjects.stopEventFd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    if (midiThreadObjects.stopEventFd < 0) {
        throw std::runtime_error("eventfd failed");
    }
}

AlsaMidiInterface::~AlsaMidiInterface() {
    endPollMidi();
    snd_midi_event_free(midiThreadObjects.decoder);
    snd_seq_close(midiThreadObjects.sequencer);
    close(midiThreadObjects.stopEventFd);
}

std::vector<std::pair<uint32_t, std::string>> AlsaMidiInterface::getClients() {
    std::vector<std::pair<std::uint32_t, std::string>> clientNames{};

    snd_seq_system_info_t *systemInfo{ nullptr };
    snd_seq_system_info_alloca(&systemInfo);
    clientNames.reserve(static_cast<size_t>(snd_seq_system_info_get_cur_clients(systemInfo)));
    snd_seq_client_info_t *info{ nullptr };
    snd_seq_client_info_alloca(&info);
    snd_seq_get_any_client_info(midiThreadObjects.sequencer, 0, info);

    do {
        const std::string name = snd_seq_client_info_get_name(info);
        const auto        id   = static_cast<uint32_t>(snd_seq_client_info_get_client(info));
        clientNames.emplace_back(id, name);
    } while (snd_seq_query_next_client(midiThreadObjects.sequencer, info) == 0);
    return clientNames;
}

bool AlsaMidiInterface::setClient(const uint32_t clientIndex) {
    snd_seq_port_info_t *portInfo{ nullptr };
    snd_seq_port_info_alloca(&portInfo);
    if (snd_seq_get_any_port_info(midiThreadObjects.sequencer, static_cast<int>(clientIndex), 0, portInfo) < 0) {
        return false;
    }
    if (currentClientIndex.has_value()) {
        AlsaErrorChecker(snd_seq_disconnect_from(midiThreadObjects.sequencer, 0, static_cast<int>(currentClientIndex.value()), 0), "snd_seq_connect_from");
        currentClientIndex = std::nullopt;
    }
    AlsaErrorChecker(snd_seq_connect_from(midiThreadObjects.sequencer, 0, static_cast<int>(clientIndex), 0), "snd_seq_connect_from");
    currentClientIndex = clientIndex;
    return true;
}

std::optional<uint32_t> AlsaMidiInterface::getCurrentClientId() const {
    return currentClientIndex;
}

bool AlsaMidiInterface::getRunning() const {
    return midiThreadObjects.runningMidi;
}

bool AlsaMidiInterface::beginPollMidi() {
    constexpr auto MIDI_THREAD_PRIORITY = 70;
    if (!currentClientIndex.has_value() || midiThreadObjects.runningMidi) {
        return false;
    }
    midiThreadObjects.runningMidi = true;
    midiThread                    = std::thread(&midiHandler, &midiThreadObjects);
    if (const auto realtime = makeRealtime(midiThread.native_handle(), "aeolus-midi", MIDI_THREAD_PRIORITY, false); !realtime) {
        endPollMidi();
        throw std::runtime_error(realtime.error());
    }
    return true;
}

void *AlsaMidiInterface::midiHandler(const MidiThreadObjects *m) {
    std::array<uint8_t, 3> bytes{};
    const auto             sequenceDescriptorCount = static_cast<size_t>(snd_seq_poll_descriptors_count(m->sequencer, POLLIN));
    std::vector<pollfd>    pollDescriptors(sequenceDescriptorCount + 1U);
    snd_seq_poll_descriptors(m->sequencer, pollDescriptors.data(), static_cast<unsigned int>(sequenceDescriptorCount), POLLIN);
    pollDescriptors.back() = { .fd = m->stopEventFd, .events = POLLIN, .revents = 0 };
    while (m->runningMidi) {
        if (snd_seq_event_input_pending(m->sequencer, 0) == 0) {
            poll(pollDescriptors.data(), pollDescriptors.size(), -1);
            if (!m->runningMidi) {
                break;
            }
        }
        snd_seq_event_t *event;
        if (const int err = snd_seq_event_input(m->sequencer, &event); err < 0 || !event) {
            continue;
        }
        const auto length = snd_midi_event_decode(m->decoder, bytes.data(), bytes.size(), event);
        if (length <= 0) {
            continue;
        }
        if (MidiData midiData{ std::span(bytes).first(static_cast<size_t>(length)) }; midiData.valid()) {
            try {
                m->submitMidiEvent(midiData);
            } catch (const std::exception &e) {
                std::cerr << "AlsaInterface::beginPollMidi - Exception thrown: " << e.what() << std::endl;
            } catch (...) {
                std::cerr << "AlsaInterface::beginPollMidi - Unknown exception in MIDI processing!" << std::endl;
            }
        }
    }
    return nullptr;
}

bool AlsaMidiInterface::endPollMidi() {
    if (!getRunning()) {
        return false;
    }
    midiThreadObjects.runningMidi     = false;
    constexpr uint64_t          WAKE  = 1U;
    [[maybe_unused]] const auto woken = write(midiThreadObjects.stopEventFd, &WAKE, sizeof(WAKE));
    if (midiThread.joinable()) {
        midiThread.join();
    }
    uint64_t                    pending = 0U;
    [[maybe_unused]] const auto drained = read(midiThreadObjects.stopEventFd, &pending, sizeof(WAKE));
    return true;
}

std::optional<uint32_t> AlsaMidiInterface::getMidiClientId(const std::string &clientName) const {
    snd_seq_client_info_t *info = nullptr;
    snd_seq_client_info_alloca(&info);
    snd_seq_get_any_client_info(midiThreadObjects.sequencer, 0, info);
    do {
        const auto name = snd_seq_client_info_get_name(info);
        const auto id   = snd_seq_client_info_get_client(info);
        if (std::strcmp(name, clientName.c_str()) == 0) {
            return id;
        }
    } while (snd_seq_query_next_client(midiThreadObjects.sequencer, info) == 0);
    return std::nullopt;
}

#endif
