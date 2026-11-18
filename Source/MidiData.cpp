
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
