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

#include "aeolus/utilities/Range.h"

#include <algorithm>

Range::Range(const uint32_t start, const uint32_t end)
    : start(start),
      end(end) {
}

bool Range::contains(const uint32_t value) const {
    return value >= start && value <= end;
}

Range Range::getUnionWith(const Range compare) const {
    return { std::min(start, compare.start), std::max(end, compare.end) };
}
