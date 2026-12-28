/*
 * This file is part of qZDL
 * Copyright (C) 2007-2010  Cody Harris
 * Copyright (C) 2018-2019  Lcferrum
 * Copyright (C) 2023-2026  spacebub
 *
 * qZDL is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */
#pragma once

#include <chrono>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#include <gtest/gtest.h>

#include "ttk/system/Env.h"
#include "ttk/system/Paths.h"

#include "core/launch/Launch.h"
#include "core/ports/Zip.h"

namespace launch {

inline fs::path home() {
    return ttk::Paths::home_directory();
}

inline fs::path dataHome() {
    return ttk::Env::get("XDG_DATA_HOME");
}

inline fs::path configHome() {
    return ttk::Env::get("XDG_CONFIG_HOME");
}

// A UZDoom or GZDoom save: a zip whose info.json names the game.
inline void zds(const fs::path &path, const std::string &game) {
    write(path, ports::zip({{.name = "info.json", .bytes = R"({"Game WAD": ")" + game + R"("})"}}));
}

inline void hsg(const fs::path &path, const std::string &game) {
    write(path,
          ports::zip({{.name = "save.json", .bytes = R"({"Files": {"IWad": {"FileName": ")" + game + R"("}}})"}}));
}

// A ZDoom 2.8 save: a PNG with the game in a text chunk. No reader checks the CRC.
inline void png(const fs::path &path, const std::string &game) {
    const auto chunk = [](const std::string &type, const std::string &data) {
        std::string out;

        for (int shift = 24; shift >= 0; shift -= 8) {
            out.push_back(static_cast<char>((data.size() >> static_cast<unsigned>(shift)) & 0xFFU));
        }

        return out + type + data + std::string(4, '\0');
    };

    write(path,
          std::string("\x89PNG\r\n\x1a\n", 8) + chunk("IHDR", std::string(13, '\0'))
                  + chunk("tEXt", std::string("Title") + '\0' + "x")
                  + chunk("tEXt", std::string("Game WAD") + '\0' + game) + chunk("IEND", ""));
}

// Each written a minute after the last, so the last is the newest.
inline void aged(const std::vector<fs::path> &files) {
    const auto start = fs::file_time_type::clock::now() - std::chrono::hours(1);
    int minute = 0;

    for (const fs::path &file : files) {
        fs::last_write_time(file, start + std::chrono::minutes(minute++));
    }
}

class PortSavesTest : public ::testing::Test {
protected:
    Config config;
    fs::path games;

    void SetUp() override {
        clearVariables();
        games = tests::Sandbox::scratch("port-saves");

        // The sandbox lasts the whole run, so what one case saved would show in the next.
        for (const fs::path &folder : {
                     home() / ".config",
                     home() / ".var",
                     home() / "Saves",
                     home() / ".prboom-plus",
                     home() / ".prboom",
                     home() / ".dsda-doom",
                     home() / ".nyan-doom",
                     home() / ".skulltag",
                     home() / ".zdoom",
                     home() / ".chocolate-doom",
                     home() / ".crispy-doom",
                     dataHome(),
                     configHome(),
                     profiles(),
             }) {
            std::error_code code;

            fs::remove_all(folder, code);
        }

        config = single("/games/gzdoom");
        config.iwads.front().file = wad(games / "DOOM2.WAD", "IWAD", {"MAP01"}).string();
        config.general.profileConfigs = true;
        profile().config = "alpha.cfg";
        profile().set(Switch::sharedConfig, true);
    }

    void TearDown() override { clearVariables(); }

    // A value set on the host would move the folders the ports read.
    static void clearVariables() {
        for (const char *name : {"DOOMSAVEDIR", "DOOMDATADIR", "ETERNITYUSER", "ETERNITYBASE"}) {
            ttk::Env::set(name, "");
        }
    }

    Profile &profile() { return config.activeProfile(); }

    void on(const fs::path &file) { config.engines.front().file = file.string(); }

    void addOn(const fs::path &file, const bool enabled = true) {
        profile().files.push_back({.file = file.string(), .enabled = enabled});
    }
};

}
