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
// ---------------------------------------------------------------------------

#pragma once
#include <cstdint>

class Range {
  public:
    Range() = default;
    Range(uint32_t start, uint32_t end);
    [[nodiscard]] bool     contains(uint32_t value) const;
    [[nodiscard]] Range    getUnionWith(Range compare) const;
    [[nodiscard]] uint32_t getStart() const {
        return start;
    }
    [[nodiscard]] uint32_t getEnd() const {
        return end;
    }

  private:
    uint32_t start{ 0U };
    uint32_t end{ 0U };
};
