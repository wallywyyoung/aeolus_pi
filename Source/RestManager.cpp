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
// ----------------------------------------------------------------------------

#include "RestManager.h"
#include <filesystem>
#include <fstream>
#include <httplib.h>
#include <nlohmann/json.hpp>

RestManager::RestManager(std::shared_ptr<Organ> organ, std::shared_ptr<MidiInterface> midi, std::shared_ptr<AudioInterface> audio) {
    httplib::Server server;

    server.set_default_headers({
        { "Access-Control-Allow-Origin",  "*"                  },
        { "Access-Control-Allow-Methods", "GET, POST, OPTIONS" },
        { "Access-Control-Allow-Headers", "Content-Type"       }
    });

    // Handle OPTIONS preflight requests
    server.Options(".*", [](const httplib::Request &, httplib::Response &res) {
        res.status = 200;
    });

    server.Get("/config", [](const httplib::Request &, httplib::Response &res) {
        const std::filesystem::path configFile = "./Resources/configs/default_organ.json";
        std::ifstream               stream(configFile);
        auto                        config = std::string(std::istreambuf_iterator(stream), std::istreambuf_iterator<char>());
        res.set_content(config, "application/json");
    });

    server.Post("/stop", [&](const httplib::Request &req, httplib::Response &res) {
        auto       payload    = nlohmann::json::parse(req.body);
        const auto id         = payload.at("id").get<uint32_t>();
        const auto divisionID = payload.at("division_id").get<uint32_t>();
        const auto on         = payload.at("on").get<bool>();
        if (on) {
            organ->setDivisionStopOn(divisionID, id);
        } else {
            organ->setDivisionStopOff(divisionID, id);
        }
        res.set_content("Command processed successfully.", "text/plain");
    });

    server.Get("/registration", [&](const httplib::Request &, httplib::Response &res) {
        const auto state = organ->captureStateAsPiston();
        auto       json  = nlohmann::json::array();
        for (const auto &[stops, links, tremulant] : state.divisions) {
            json.push_back({
                { "stops",     stops.to_ullong() },
                { "couplers",  links.to_ullong() },
                { "tremulant", tremulant         },
            });
        }
        res.set_content(json.dump(), "application/json");
    });

    server.Post("/note", [&](const httplib::Request &req, httplib::Response &res) {
        auto payload    = nlohmann::json::parse(req.body);
        auto id         = payload.at("id").get<uint32_t>();
        auto divisionID = payload.at("division_id").get<uint32_t>();
        auto on         = payload.at("on").get<bool>();
        if (on) {
            organ->setDivisionNoteOn(divisionID, id);
        } else {
            organ->setDivisionNoteOff(divisionID, id);
        }
        res.set_content("Command processed successfully.", "text/plain");
    });

    server.Post("/coupler", [&](const httplib::Request &req, httplib::Response &res) {
        auto payload    = nlohmann::json::parse(req.body);
        auto id         = payload.at("id").get<uint32_t>();
        auto divisionID = payload.at("division_id").get<uint32_t>();
        auto on         = payload.at("on").get<bool>();
        if (on) {
            organ->setDivisionCouplerOn(divisionID, id);
        } else {
            organ->setDivisionCouplerOff(divisionID, id);
        }
        res.set_content("Command processed successfully.", "text/plain");
    });

    server.Post("/tremulant", [&](const httplib::Request &req, httplib::Response &res) {
        auto payload    = nlohmann::json::parse(req.body);
        auto divisionID = payload.at("division_id").get<uint32_t>();
        auto on         = payload.at("on").get<bool>();
        if (on) {
            organ->setDivisionTremulantOn(divisionID);
        } else {
            organ->setDivisionTremulantOff(divisionID);
        }
        res.set_content("Command processed successfully.", "text/plain");
    });

    server.Post("/swell", [&](const httplib::Request &req, httplib::Response &res) {
        auto payload    = nlohmann::json::parse(req.body);
        auto divisionID = payload.at("division_id").get<uint32_t>();
        auto value      = payload.at("value").get<float>();
        organ->handleDivisionSwell(divisionID, value);
        res.set_content("Command processed successfully.", "text/plain");
    });

    server.Post("/setDivisionPiston", [&](const httplib::Request &req, httplib::Response &res) {
        auto payload    = nlohmann::json::parse(req.body);
        auto id         = payload.at("id").get<uint32_t>();
        auto divisionID = payload.at("division_id").get<uint32_t>();
        organ->setDivisionPiston(divisionID, id);
        res.set_content("Command processed successfully.", "text/plain");
    });

    server.Post("/recallDivisionPiston", [&](const httplib::Request &req, httplib::Response &res) {
        auto payload    = nlohmann::json::parse(req.body);
        auto id         = payload.at("id").get<uint32_t>();
        auto divisionID = payload.at("division_id").get<uint32_t>();
        organ->recallDivisionPiston(divisionID, id);
        res.set_content("Command processed successfully.", "text/plain");
    });

    server.Post("/setGlobalPiston", [&](const httplib::Request &req, httplib::Response &res) {
        auto payload = nlohmann::json::parse(req.body);
        auto id      = payload.at("id").get<uint32_t>();
        organ->setGlobalPiston(id);
        res.set_content("Command processed successfully.", "text/plain");
    });

    server.Post("/recallGlobalPiston", [&](const httplib::Request &req, httplib::Response &res) {
        auto payload = nlohmann::json::parse(req.body);
        auto id      = payload.at("id").get<uint32_t>();
        organ->recallGlobalPiston(id);
        res.set_content("Command processed successfully.", "text/plain");
    });

    server.Get("/midi/clients", [midi](const httplib::Request &, httplib::Response &res) {
        const nlohmann::json json = midi->getClients();
        res.set_content(json.dump(), "application/json");
    });

    server.Post("/midi/client", [&](const httplib::Request &req, httplib::Response &res) {
        auto       payload = nlohmann::json::parse(req.body);
        const auto id      = payload.at("id").get<uint32_t>();
        midi->setClient(id);
        res.set_content("Command processed successfully.", "text/plain");
    });

    server.Get("/midi/client", [midi](const httplib::Request &, httplib::Response &res) {
        const nlohmann::json json = midi->getCurrentClientId();
        res.set_content(json.dump(), "application/json");
    });

    server.Get("/midi/running", [midi](const httplib::Request &, httplib::Response &res) {
        const nlohmann::json json = midi->getRunning();
        res.set_content(json.dump(), "application/json");
    });

    server.Post("/midi/running", [&](const httplib::Request &req, httplib::Response &res) {
        auto payload = nlohmann::json::parse(req.body);
        if (payload.at("running").get<bool>()) {
            midi->beginPollMidi();
        } else {
            midi->endPollMidi();
        }
        res.set_content("Command processed successfully.", "text/plain");
    });

    server.Get("/volume", [audio](const httplib::Request &, httplib::Response &res) {
        const nlohmann::json json = audio->getVolumeMillibel();
        res.set_content(json.dump(), "application/json");
    });

    server.Get("/volume/range", [audio](const httplib::Request &, httplib::Response &res) {
        const nlohmann::json json = audio->getVolumeRangeMillibel();
        res.set_content(json.dump(), "application/json");
    });

    server.Post("/volume", [audio](const httplib::Request &req, httplib::Response &res) {
        auto                 payload  = nlohmann::json::parse(req.body);
        const auto           millibel = payload.at("millibel").get<long>();
        const nlohmann::json json     = audio->setVolumeMillibel(millibel);
        res.set_content(json.dump(), "application/json");
    });

    server.listen("0.0.0.0", 9021);
}