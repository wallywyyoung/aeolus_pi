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
        if (extension == ".ae0") {
            addsynthFromBinary(entry, synth);
        } else if (extension == ".json") {
            addsynthFromJson(entry, synth);
        } else {
            std::cout << "Skipping AddSynth file " << entry.path() << std::endl;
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

void IOManager::HN_func_fromStream(HN_func &hnFunc, std::istream &stream, const uint32_t nHarm) {
    const auto m = std::min(hnFunc._h.size(), static_cast<size_t>(nHarm));
    for (size_t i = 0U; i < m; ++i) {
        N_func_fromStream(hnFunc._h[i], stream);
    }
}

void IOManager::N_func_fromJson(N_func &nFunc, const nlohmann::json &v) {
    nFunc._b = v["mask"];
    if (const auto &varr = v["values"]; varr.is_array()) {
        if (varr.size() >= nFunc._v.size()) {
            for (size_t i = 0U; i < nFunc._v.size(); ++i) {
                nFunc._v[i] = varr[i];
            }
        }
    }
}

void IOManager::N_func_fromStream(N_func &nFunc, std::istream &stream) {
    stream.read(reinterpret_cast<char *>(&nFunc._b), sizeof(nFunc._b));
    for (auto &v : nFunc._v) {
        stream.read(reinterpret_cast<char *>(&v), sizeof(float));
    }
}

void IOManager::addsynthFromJson(const std::filesystem::directory_entry &entry, AddSynth &addsynth) {
    std::ifstream stream(entry.path(), std::ios::in);
    auto          v = nlohmann::json::parse(stream);

    // TODO: Fix this hack.
    const auto tempPath = entry.path().filename().stem().string();
    addsynth.fileName   = tempPath.substr(0, tempPath.length() - 4);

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

void IOManager::addsynthFromBinary(const std::filesystem::directory_entry &entry, AddSynth &addsynth) {
    std::ifstream stream(entry.path(), std::ios::in | std::ios::binary);
    addsynth.fileName = entry.path().filename().stem();
    char header[AddSynth::HEADER_LENGTH]{};

    stream.read(header, AddSynth::HEADER_LENGTH);

    if (strncmp(header, "AEOLUS", 6) != 0)
        throw std::runtime_error("Invalid header signature");

    const auto version = static_cast<uint8_t>(header[7]);
    auto       nHarm   = static_cast<uint8_t>(header[26]);

    if (nHarm == 0) {
        nHarm = deprecated::N_HARM;
    }

    addsynth.noteMinimum = static_cast<uint8_t>(header[28]);
    addsynth.noteMaximum = static_cast<uint8_t>(header[29]);

    if (addsynth.noteMaximum == deprecated::NOTE_MAX)
        addsynth.noteMaximum = AddSynth::NOTE_MAXIMUM;

    addsynth.frequencyNumerator   = static_cast<uint8_t>(header[30]);
    addsynth.frequencyDenominator = static_cast<uint8_t>(header[31]);

    char ch;
    while (stream.get(ch) && ch != '\0') { // Read character by character until null or EOF
        addsynth.stopName += ch;
    }
    while (stream.get(ch) && ch == '\0') {
    }
    addsynth.copyright += ch;
    while (stream.get(ch) && ch != '\0') { // Read character by character until null or EOF
        addsynth.copyright += ch;
    }
    while (stream.get(ch) && ch == '\0') {
    }
    addsynth.mnemonic += ch;
    while (stream.get(ch) && ch != '\0') { // Read character by character until null or EOF
        addsynth.mnemonic += ch;
    }
    while (stream.get(ch) && ch == '\0') {
    }
    addsynth.comments += ch;
    while (stream.get(ch) && ch != '\0') { // Read character by character until null or EOF
        addsynth.comments += ch;
    }

    stream.seekg(AddSynth::DATA_OFFSET, std::ios::beg);

    N_func_fromStream(addsynth.noteVolumeDb, stream);
    N_func_fromStream(addsynth.noteFrequencyOffsetHz, stream);
    N_func_fromStream(addsynth.noteFrequencyRandomisationHz, stream);

    if (version >= AddSynth::DEFAULT_VERSION) {
        N_func_fromStream(addsynth.noteInstability, stream);
        N_func_fromStream(addsynth.noteAttackSeconds, stream);
        N_func_fromStream(addsynth.noteAttackDetuneCents, stream);
        N_func_fromStream(addsynth.noteDecaySeconds, stream);
        N_func_fromStream(addsynth.noteDecayDetuneCents, stream);
    }

    HN_func_fromStream(addsynth.harmonicLevelDb, stream, nHarm);
    HN_func_fromStream(addsynth.harmonicRandomisationDb, stream, nHarm);
    HN_func_fromStream(addsynth.harmonicAttackSeconds, stream, nHarm);
    HN_func_fromStream(addsynth.harmonicAttackProfile, stream, nHarm);
}
