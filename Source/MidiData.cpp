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

#include "MidiData.h"

MidiData::MidiData(const std::span<const uint8_t> bytes)
    : eventType{ INVALID },
      channel{ 0U },
      param{ 0U },
      value{ 0U } {
    enum StatusByte : uint8_t {
        STATUS_NOTE_OFF   = 0x80,
        STATUS_NOTE_ON    = 0x90,
        STATUS_CONTROLLER = 0xB0,
        STATUS_PROGRAM    = 0xC0,
    };
    channel = bytes[0] & 0x0FU;
    switch (bytes[0] & 0xF0U) {
        case STATUS_NOTE_ON:
            eventType = bytes[2] != 0 ? NOTE_ON : NOTE_OFF;
            param     = bytes[1] & 0x7FU;
            break;
        case STATUS_NOTE_OFF:
            eventType = NOTE_OFF;
            param     = bytes[1] & 0x7FU;
            break;
        case STATUS_CONTROLLER:
            eventType = CC;
            param     = bytes[1] & 0x7FU;
            value     = bytes[2] & 0x7FU;
            break;
        case STATUS_PROGRAM:
            eventType = PC;
            value     = bytes[1] & 0x7FU;
            break;
        default:
            break;
    }
}

bool MidiData::valid() const {
    return eventType != INVALID;
}
