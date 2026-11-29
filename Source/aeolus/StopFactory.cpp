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

#include "aeolus/StopFactory.h"
#include "EngineGlobal.h"

std::vector<std::shared_ptr<RankWave>>
StopFactory::getRankWavesFromPipeVar(const nlohmann::json &json, const std::function<std::shared_ptr<RankWave>(const std::string &)> &stopByName) {
    std::vector<std::shared_ptr<RankWave>> rankWaves;
    auto                                   addRankWave = [&](const std::string &name) {
        if (const auto rankWave = stopByName(name)) {
            rankWaves.push_back(rankWave);
        } else {
            assert(false);
        }
    };
    if (json.is_array()) {
        for (const auto &i : json) {
            addRankWave(i);
        }
    } else {
        const std::string pipeName = json;
        addRankWave(pipeName);
    }
    return rankWaves;
}

Stop::Type StopFactory::getTypeFromString(const std::string &n) {
    const static std::map<std::string, Stop::Type> nameToType{
        { "principal", Stop::Type::Principal },
        { "flute",     Stop::Type::Flute     },
        { "reed",      Stop::Type::Reed      },
        { "string",    Stop::Type::String    }
    };

    auto type = Stop::Type::Unknown;

    // TODO: This is ugly, make cleaner.
    auto nameToFind = n;
    std::ranges::transform(nameToFind, nameToFind.begin(), tolower);

    if (const auto it = nameToType.find(nameToFind); it != nameToType.end()) {
        type = it->second;
    }

    return type;
}

void StopFactory::addZone(Stop &stop, const std::vector<std::shared_ptr<RankWave>> &rw) {
    if (rw.empty()) {
        return;
    }
    Stop::Zone zone{};
    zone.keyRange = Range(rw[0]->getNoteMin(), rw[0]->getNoteMax());
    for (auto ptr : rw) {
        const Range range(ptr->getNoteMin(), ptr->getNoteMax());
        zone.keyRange = zone.keyRange.getUnionWith(range);
        zone.rankWaves.push_back(ptr);
    }
    stop.zones.push_back(zone);
}

void StopFactory::initFromJson(const nlohmann::json &stopJson, Stop &stop, std::function<std::shared_ptr<RankWave>(const std::string &)> getStopByName) {
    stop.name = stopJson.at("name");
    stop.type = getTypeFromString(stopJson.at("type"));

    if (stopJson.contains("gain")) {
        stop.gain = stopJson.at("gain");
    }

    if (stopJson.contains("chiff")) {
        stop.chiffGain = stopJson.at("chiff");
    }

    if (stopJson.contains("pipe")) {
        const auto& pipeObj = stopJson.at("pipe");
        if (const auto rankWaves{ getRankWavesFromPipeVar(pipeObj, getStopByName) }; !rankWaves.empty()) {
            addZone(stop, rankWaves);
        }
    } else if (!stopJson.at("zones").is_null()) {
        for (auto &zoneDef : stopJson.at("zones")) {
            Stop::Zone zone{};
            zone.rankWaves = getRankWavesFromPipeVar(zoneDef.at("pipe"), getStopByName);
            if (zoneDef.contains("range") && zoneDef.at("range").is_array()) {
                zone.keyRange = Range(zoneDef.at("range")[0], zoneDef.at("range")[1]);
            }
            if (!zone.rankWaves.empty()) {
                stop.zones.push_back(zone);
            }
        }
    }
}

void StopFactory::initFromJson(const nlohmann::json &json, std::vector<Stop> &stops, std::function<std::shared_ptr<RankWave>(const std::string &)> getStopByName) {
    if (const auto &stopsJson = json.at("stops"); stopsJson.is_array()) {
        stops.reserve(stopsJson.size());
        for (const auto &item : stopsJson) {
            auto stop = Stop();
            initFromJson(item, stop, getStopByName);
            if (!stop.getZones().empty()) {
                stops.push_back(stop);
            }
        }
    }
}
