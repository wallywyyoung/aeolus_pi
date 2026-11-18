// ----------------------------------------------------------------------------
//
//  Copyright (C) 2025 Wally Young <wallywyyoung@users.noreply.github.com>
//  Copyright (C) 2021 Arthur Benilov <arthur.benilov@gmail.com>
//  Copyright (C) 2003-2013 Fons Adriaensen <fons@linuxaudio.org>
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

#include <cassert>
#include "aeolus/N_func.h"

/**
 * @brief Interpolated per-note look-up table for harmonics.
 *
 * This class keeps a per-note LUT for each of the N_HARM harmonics.
 */
    class HN_func final
    {
    public:
        /// Number of harmonics used.
        constexpr static uint32_t N_HARM = 128U;
        HN_func() = delete;
        explicit HN_func(float v);
        void setValue(uint32_t idx, float v);            // setv(i, v)
        void setValue(uint32_t harm, uint32_t idx, float v);  // setv(h, i, v)
        void clearValue(uint32_t idx);                   // clrv(i)
        void clearValue(uint32_t harm, uint32_t idx);         // clrv(h, i);
        [[nodiscard]] float getValue(uint32_t harm, uint32_t idx) const;    // vs(h, i);
        [[nodiscard]] bool isSet(uint32_t harm, uint32_t idx) const;        // st(h, i)
        N_func& operator[](const uint32_t harm) {
            assert(harm < _h.size());
            return _h[harm];
        }
        const N_func& operator[](const uint32_t harm) const {
            assert(harm < _h.size());
            return _h[harm];
        }
    private:
        std::array<N_func, N_HARM> _h{};
        friend class IOManager;
    };

