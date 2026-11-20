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

#include "IOManager.h"
#include "EngineGlobal.h"
#include "aeolus/AddSynth.h"
#include "aeolus/Division.h"
#include <AudioFile/AudioFile.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <sstream>

IRs IOManager::loadIRs() {
    std::ifstream stream("./Resources/irs/irs.json");
    auto          jsonIRs = nlohmann::json::parse(stream);
    IRs           irs;
    // TODO: Is this right?
    irs.longestIRFrames = StereoPartitionedConvolver::PARTITION_FRAMES;
    AudioFile<float>   audioFile;
    std::ostringstream path;
    for (auto jsonIr : jsonIRs["irs"]) {
        audioFile.load("./Resources/irs/" + std::to_string(SAMPLE_RATE) + "/" + static_cast<std::string>(jsonIr["fileName"]));
        auto ir = IR(jsonIr["name"], audioFile);
        // TODO: This must be wrong.
        auto gain = static_cast<float>(jsonIr["gain"]);
        ir.applyGain(gain);
        irs.irs.push_back(ir);
        irs.longestIRFrames = std::max(irs.longestIRFrames, static_cast<uint32_t>(audioFile.getNumSamplesPerChannel()));
        path.clear();
    }
    return irs;
}

std::vector<std::byte> IOManager::readBinaryFile(const std::string &path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file: " + path);
    }
    const std::streamsize size = file.tellg();
    if (size < 0) {
        throw std::runtime_error("Failed to size file: " + path);
    }
    std::vector<std::byte> binary(static_cast<size_t>(size));
    if (!file.read(reinterpret_cast<char *>(binary.data()), size)) {
        throw std::runtime_error("Failed to read file: " + path);
    }
    return binary;
}

std::vector<AddSynth> IOManager::loadPipes() {
    std::vector<AddSynth> synths;
    for (const auto &entry : std::filesystem::directory_iterator("./Resources/stops/")) {
        if (!std::filesystem::is_regular_file(entry)) {
            continue;
        }
        auto extension = entry.path().extension().string();
        auto synth     = AddSynth();
        if (extension == ".json") {
            addsynthFromJson(entry, synth);
        } else {
            std::cout << "Skipping non json file: " << entry.path() << std::endl;
            continue;
        }
        synths.push_back(synth);
    }
    return synths;
}

void IOManager::HN_func_fromJson(HN_func &hnFunc, nlohmann::json &v) {
    const auto count = std::min(hnFunc._h.size(), v.size());
    for (size_t i = 0U; i < count; ++i) {
        N_func_fromJson(hnFunc._h[i], v[i]);
    }
}

void IOManager::N_func_fromJson(N_func &nFunc, const nlohmann::json &v) {
    nFunc._b = v["mask"];
    if (const auto &value = v["values"]; value.is_array()) {
        if (value.size() >= nFunc._v.size()) {
            for (size_t i = 0U; i < nFunc._v.size(); ++i) {
                nFunc._v[i] = value[i];
            }
        }
    }
}

void IOManager::addsynthFromJson(const std::filesystem::directory_entry &entry, AddSynth &addsynth) {
    std::ifstream stream(entry.path(), std::ios::in);
    auto          v   = nlohmann::json::parse(stream);
    addsynth.fileName = entry.path().filename().stem().string();

    const uint32_t version = v["version"];

    addsynth.noteMinimum = v["note_min"];
    addsynth.noteMaximum = v["note_max"];

    if (addsynth.noteMaximum == deprecated::NOTE_MAX) {
        addsynth.noteMaximum = AddSynth::NOTE_MAXIMUM;
    }

    addsynth.frequencyNumerator   = v["fn"];
    addsynth.frequencyDenominator = v["fd"];

    addsynth.stopName  = v["name"];
    addsynth.copyright = v["copyright"];
    addsynth.mnemonic  = v["mnemonic"];
    addsynth.comments  = v["comments"];

    N_func_fromJson(addsynth.noteVolumeDb, v["n_vol"]);
    N_func_fromJson(addsynth.noteFrequencyOffsetHz, v["n_off"]);
    N_func_fromJson(addsynth.noteFrequencyRandomisationHz, v["n_ran"]);

    if (version >= AddSynth::DEFAULT_VERSION) {
        N_func_fromJson(addsynth.noteInstability, v["n_ins"]);
        N_func_fromJson(addsynth.noteAttackSeconds, v["n_att"]);
        N_func_fromJson(addsynth.noteAttackDetuneCents, v["n_atd"]);
        N_func_fromJson(addsynth.noteDecaySeconds, v["n_dct"]);
        N_func_fromJson(addsynth.noteDecayDetuneCents, v["n_dcd"]);
    }

    HN_func_fromJson(addsynth.harmonicLevelDb, v["h_lev"]);
    HN_func_fromJson(addsynth.harmonicRandomisationDb, v["h_ran"]);
    HN_func_fromJson(addsynth.harmonicAttackSeconds, v["h_att"]);
    HN_func_fromJson(addsynth.harmonicAttackProfile, v["h_atp"]);
}
