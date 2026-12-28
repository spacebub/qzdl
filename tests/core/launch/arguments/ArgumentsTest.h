/*
 * This file is part of qZDL
 * Copyright (C) 2026  spacebub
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

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <string>

#include <gtest/gtest.h>

#include "core/launch/Arguments.h"
#include "core/launch/Launch.h"
#include "core/launch/Launcher.h"
#include "support/Corpus.h"
#include "support/Sandbox.h"

namespace launch {

inline std::string iwad() {
    return tests::Corpus::iwad().string();
}

inline bool contains(const Strings &args, const Strings &run) {
    return !std::ranges::search(args, run).empty();
}

inline bool has(const Strings &args, const std::string &one) {
    return std::ranges::find(args, one) != args.end();
}

inline std::ptrdiff_t at(const Strings &args, const std::string &one) {
    return std::ranges::find(args, one) - args.begin();
}

// Relative files resolve beside the port, as for the launch.
inline Arguments::Notes notesOf(const Config &config) {
    return Arguments::withNotes(config, Launcher::portPath(config).directory).notes;
}

class ArgumentsOf : public ::testing::Test {
protected:
    void SetUp() override { fs::remove_all(profiles()); }

    static Config on(const char *file) { return single(fs::path("/games") / file); }

    static Profile &profile(Config &config) { return config.activeProfile(); }

    static void files(Config &config, const Strings &names) {
        for (const std::string &name : names) {
            profile(config).files.push_back({.file = name});
        }
    }

    static std::string saved(const std::string &name) {
        const fs::path path = tests::Sandbox::root() / "launch" / "saves" / name;

        write(path, "save");

        return path.string();
    }

    static void savedInProfile(const std::string &name) { write(profiles() / "alpha" / "saves" / name, "save"); }

    static const fs::path &episodic() {
        static const fs::path path =
                wad(tests::Sandbox::root() / "launch" / "episodes.wad", "IWAD", {"E1M1", "E2M1", "E2M3"});

        return path;
    }

    // -warp 5 reaches MAP02. MAP01 and MAP03 go by their own numbers.
    static const fs::path &hexen() {
        static const fs::path path = withMapInfo(tests::Sandbox::root() / "launch" / "hexen.wad",
                                                 "IWAD",
                                                 {"MAP01", "MAP02", "MAP03"},
                                                 "map 1 \"Winnowing Hall\"\nwarptrans 1\n"
                                                 "map 2 \"Seven Portals\"\nwarptrans 5\n"
                                                 "map 3 \"Guardian of Ice\"\n");

        return path;
    }
};

}
