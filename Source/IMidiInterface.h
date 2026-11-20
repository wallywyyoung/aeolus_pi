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
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

class IMidiInterface {
  public:
    virtual ~IMidiInterface()                                                          = default;
    virtual std::vector<std::pair<uint32_t, std::string>> getClients()                 = 0;
    virtual bool                                          setClient(uint32_t clientIndex) = 0;
    [[nodiscard]] virtual std::optional<uint32_t>         getCurrentClientId() const  = 0;
    [[nodiscard]] virtual bool                            getRunning() const           = 0;
    virtual bool                                          beginPollMidi()              = 0;
    virtual bool                                          endPollMidi()                = 0;
};