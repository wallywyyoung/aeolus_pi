// ----------------------------------------------------------------------------
//
//  Copyright (C) 2025 Wally Young <wallywyyoung@users.noreply.github.com>
//  Copyright (C) 2021 Arthur Benilov <arthur.benilov@gmail.com>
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

#include "aeolus/DivisionFactory.h"
#include "aeolus/Organ.h"
#include "aeolus/StopFactory.h"
#include <format>
#include <fstream>
#include <stdexcept>

void DivisionFactory::initFromJson(std::vector<std::shared_ptr<Division>> &divisions, std::function<std::shared_ptr<RankWave>(const std::string &)> getStopByName, std::shared_ptr<VoicePool> voicePool) {
    static constexpr std::string_view CONFIG_FILE = "./Resources/configs/default_organ.json";

    std::ifstream stream(CONFIG_FILE.data());
    if (!stream) {
        throw std::runtime_error(std::format("Could not open config file: {}", CONFIG_FILE));
    }
    try {
        auto json = nlohmann::json::parse(stream);
        if (!json.at("divisions").is_array()) {
            throw std::runtime_error("No divisions array found!");
        }
        divisions.reserve(json.at("divisions").size());
        for (const auto &divisionDef : json.at("divisions")) {
            auto division       = initFromJson(divisionDef, getStopByName);
            division->voicePool = voicePool;
            divisions.push_back(std::move(division));
        }
    } catch (const std::exception &e) {
        throw std::runtime_error(std::format("{}: {}", CONFIG_FILE, e.what()));
    }
    for (const auto &division : divisions) {
        for (const auto &divisionName : division->linkedDivisionNames) {
            auto it = std::ranges::find_if(divisions, [&](const std::shared_ptr<Division> &d) { return d->name == divisionName; });
            if (it != divisions.end()) {
                auto coupler = std::make_shared<Division::Coupler>(division->couplerKeysWrite, false);
                division->couplersWrite.push_back(coupler);
                it->get()->couplersRead.push_back(coupler);
            }
        }
    }
}

std::shared_ptr<Division> DivisionFactory::initFromJson(const nlohmann::json &json, const std::function<std::shared_ptr<RankWave>(const std::string &)> &getStopByName) {
    auto division      = std::make_shared<Division>();
    division->name     = json.at("name");
    division->mnemonic = json.at("mnemonic");
    if (json.contains("link")) {
        if (const auto &link = json.at("link"); link.is_array()) {
            division->linkedDivisionNames.reserve(link.size());
            for (const auto &item : link)
                division->linkedDivisionNames.push_back(item);
        }
    }
    division->organFeatures[Division::OrganFeatures::HasSwell]     = json.contains("swell") && json.at("swell");
    division->organFeatures[Division::OrganFeatures::HasTremulant] = json.contains("tremulant") && json.at("tremulant");
    division->tremulantLevel.setRange(0.0F, division->organFeatures[Division::OrganFeatures::HasTremulant] ? static_cast<float>(json.at("tremulant_level")) : 0.0f);
    division->couplerKeysWrite = std::make_shared<std::bitset<Division::MAX_KEYS>>();

    StopFactory::initFromJson(json, division->stops, getStopByName);

    return division;
}
