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
#include "MemoryConstants.h"
#include <AudioFile/AudioFile.h>
#include <algorithm>
#include <filesystem>
#include <format>
#include <fstream>
#include <nlohmann/json.hpp>
#include <print>
#include <stdexcept>
#include <utility>

inline static constexpr std::string_view JSON_EXTENSION = ".json";

IRs IOManager::loadStereoIRs() {
    static constexpr std::string_view IR_PATH        = "./Resources/irs/";
    static constexpr std::string_view IR_CONFIG_PATH = "./Resources/irs/irs.json";
    static constexpr uint32_t         IR_CHANNELS    = Channels::Stereo;

    std::ifstream stream(IR_CONFIG_PATH.data());
    if (!stream) {
        throw std::runtime_error(std::format("Failed to open {}", IR_CONFIG_PATH));
    }
    const auto jsonIRs = nlohmann::json::parse(stream).at("irs");
    IRs        irs{};
    irs.irs.reserve(jsonIRs.size());
    for (const auto &jsonIr : jsonIRs) {
        const auto       path = std::format("{}{}/{}", IR_PATH, SAMPLE_RATE, jsonIr.at("fileName").get<std::string>());
        AudioFile<float> audioFile;
        if (!audioFile.load(path)) {
            throw std::runtime_error(std::format("Failed to load {}", path));
        }
        if (audioFile.getNumChannels() != IR_CHANNELS || audioFile.getSampleRate() != SAMPLE_RATE) {
            throw std::runtime_error(std::format("Invalid audio file format for {}: {} channels, {} needed; {} Hz, {} needed", path, audioFile.getNumChannels(), IR_CHANNELS, audioFile.getSampleRate(), SAMPLE_RATE));
        }
        auto &ir = irs.irs.emplace_back(jsonIr.at("name").get<std::string>(), audioFile);
        ir.applyGain(jsonIr.at("gain").get<float>());
    }
    return irs;
}

std::vector<AddSynth> IOManager::loadPipes() {
    static constexpr std::string_view STOPS_PATH = "./Resources/stops/";

    std::vector<AddSynth> synths;
    for (const auto &entry : std::filesystem::directory_iterator(STOPS_PATH)) {
        if (!std::filesystem::is_regular_file(entry)) {
            continue;
        }
        auto extension = entry.path().extension().string();
        auto synth     = AddSynth();
        if (extension == JSON_EXTENSION) {
            try {
                addSynthFromJson(entry, synth);
            } catch (const std::exception &e) {
                throw std::runtime_error(std::format("{}: {}", entry.path().string(), e.what()));
            }
        } else {
            std::println("Skipping non json file: {}", entry.path().string());
            continue;
        }
        synths.push_back(synth);
    }
    return synths;
}

void IOManager::harmonicRankCurveFromJson(HarmonicRankCurves &curves, const nlohmann::json &v) {
    const auto count = static_cast<uint32_t>(std::min<size_t>(HarmonicRankCurves::HARMONICS_COUNT, v.size()));
    for (uint32_t harmonic = 0U; harmonic < count; ++harmonic) {
        rankCurveFromJson(curves[harmonic], v[harmonic]);
    }
}

void IOManager::rankCurveFromJson(RankCurve &curve, const nlohmann::json &v) {
    const auto &jsonValues = v.at("values");
    if (!jsonValues.is_array() || jsonValues.size() < RankCurve::CONTROL_POINTS_COUNT) {
        throw std::runtime_error(std::format("curve needs {} values", RankCurve::CONTROL_POINTS_COUNT));
    }
    std::array<float, RankCurve::CONTROL_POINTS_COUNT> controlPoints{};
    for (size_t i = 0U; i < controlPoints.size(); ++i) {
        controlPoints[i] = jsonValues[i];
    }
    curve = RankCurve(controlPoints, v.at("mask").get<uint32_t>());
}

void IOManager::addSynthFromJson(const std::filesystem::directory_entry &entry, AddSynth &addSynth) {
    std::ifstream stream(entry.path(), std::ios::in);
    auto          addSynthJson = nlohmann::json::parse(stream);
    addSynth.fileName          = entry.path().filename().stem().string();

    const uint32_t version = addSynthJson.at("version");

    addSynth.noteMinimum = addSynthJson.at("note_min");
    addSynth.noteMaximum = addSynthJson.at("note_max");

    if (addSynth.noteMaximum == deprecated::NOTE_MAX) {
        addSynth.noteMaximum = AddSynth::NOTE_MAXIMUM;
    }

    addSynth.frequencyNumerator   = addSynthJson.at("fn");
    addSynth.frequencyDenominator = addSynthJson.at("fd");

    addSynth.stopName  = addSynthJson.at("name");
    addSynth.copyright = addSynthJson.at("copyright");
    addSynth.mnemonic  = addSynthJson.at("mnemonic");
    addSynth.comments  = addSynthJson.at("comments");

    rankCurveFromJson(addSynth.noteVolumeDb, addSynthJson.at("n_vol"));
    rankCurveFromJson(addSynth.noteFrequencyOffsetHz, addSynthJson.at("n_off"));
    rankCurveFromJson(addSynth.noteFrequencyRandomisationHz, addSynthJson.at("n_ran"));

    if (version >= AddSynth::DEFAULT_VERSION) {
        rankCurveFromJson(addSynth.noteInstability, addSynthJson.at("n_ins"));
        rankCurveFromJson(addSynth.noteAttackSeconds, addSynthJson.at("n_att"));
        rankCurveFromJson(addSynth.noteAttackDetuneCents, addSynthJson.at("n_atd"));
        rankCurveFromJson(addSynth.noteDecaySeconds, addSynthJson.at("n_dct"));
        rankCurveFromJson(addSynth.noteDecayDetuneCents, addSynthJson.at("n_dcd"));
    }

    harmonicRankCurveFromJson(addSynth.harmonicLevelDb, addSynthJson.at("h_lev"));
    harmonicRankCurveFromJson(addSynth.harmonicRandomisationDb, addSynthJson.at("h_ran"));
    harmonicRankCurveFromJson(addSynth.harmonicAttackSeconds, addSynthJson.at("h_att"));
    harmonicRankCurveFromJson(addSynth.harmonicAttackProfile, addSynthJson.at("h_atp"));
}
