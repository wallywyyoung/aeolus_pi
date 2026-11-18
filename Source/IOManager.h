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
// ----------------------------------------------------------------------------

#pragma once

#include "aeolus/AddSynth.h"
#include "aeolus/IR.h"

#include <filesystem>
#include <nlohmann/json.hpp>

class IOManager {
public:
    static IRs loadIRs();
    static std::vector<AddSynth> loadPipes();
private:
    /// Values used by a previous version of the synth.
    struct deprecated {
        constexpr static uint32_t N_HARM = 48U;
        constexpr static uint32_t NOTE_MAX = 46U;
    }; // namespace deprecated
    static std::vector<std::byte> readBinaryFile(const std::string &path);
    static void N_func_fromJson(N_func &nFunc, const nlohmann::json& v);
    static void N_func_fromStream(N_func &nFunc, std::istream& stream);
    static void HN_func_fromJson(HN_func& hnFunc, nlohmann::json& v);
    static void HN_func_fromStream(HN_func &hnFunc, std::istream &stream, uint32_t nHarm);
    static void addsynthFromJson(const std::filesystem::directory_entry& entry, AddSynth &addsynth);
    static void addsynthFromBinary(const std::filesystem::directory_entry& entry, AddSynth &addsynth);
};
