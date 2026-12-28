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

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "core/config/Config.h"
#include "core/launch/Arguments.h"
#include "core/launch/Dialect.h"

namespace Arguments {

struct Patch {
    std::string file;

    // As the profile files name it.
    std::string listed;
};

struct ClassifiedFiles {
    std::vector<std::string> pwads;
    std::vector<Patch> patches;
    std::vector<std::string> autoexecs;
    std::vector<std::string> demos;
};

enum class DemoUse : std::uint8_t {
    none,
    records,
    plays,
    continues,
};

// What the line is built from, read once for build() and for the answers that must agree with it.
struct Launch {
    Dialect::Traits traits;
    std::string iwad;
    ClassifiedFiles files;
    Replay replay;
    std::filesystem::path demo;
    DemoUse use{DemoUse::none};
    std::vector<std::string> always;
    std::vector<std::string> extra;

    // Where the port looks for a relative file typed on the line, in order: where it runs, its own folder, then the
    // IWAD folder the launch hands it as DOOMWADDIR.
    std::vector<std::filesystem::path> typedFolders;
};

[[nodiscard]] Launch launchOf(const Config &config, const std::filesystem::path &portDirectory);

void append(std::vector<std::string> &into, const std::vector<std::string> &what);
void append(std::vector<std::string> &into, std::vector<std::string> &&what);
void reads(std::vector<Reached> *reached, const std::filesystem::path &path);
void reads(std::vector<Reached> *reached, const std::string &path);
void reads(std::vector<Reached> *reached, const std::vector<std::string> &paths);

// A written file may not exist yet, and a port may replace it through a temporary beside it.
void writesBeside(std::vector<Reached> *reached, const std::filesystem::path &file);

// The ticked add-ons the port loads, by the switch they go behind.
[[nodiscard]] ClassifiedFiles classifyFiles(const std::vector<FileEntry> &files,
                                            const Dialect::Traits &traits,
                                            const std::filesystem::path &directory);

// Returns the profile files of the patches the port quits on.
std::vector<std::string> addFiles(std::vector<std::string> &args,
                                  std::vector<Reached> *reached,
                                  ClassifiedFiles files,
                                  const Dialect::Traits &traits,
                                  const std::filesystem::path &demo);

// Names the patches left out and says why.
void noteLeftOut(Notes &notes, std::vector<std::string> &&refused, const Dialect::Traits &traits);

// The words that start the port on the map, none when the line sends no map.
[[nodiscard]] std::vector<std::string> mapArguments(const std::string &map, const Launch &launch);

void addMonsters(std::vector<std::string> &args, const Profile &profile, const Dialect::Traits &traits);

// A demo among the add-ons is dropped for one the profile records or continues.
[[nodiscard]] DemoUse demoUse(const Profile &profile, const std::filesystem::path &demo, bool playsDemos);

void addDemo(std::vector<std::string> &args,
             std::vector<Reached> *reached,
             const ReplaySettings &replay,
             const Dialect::Traits &traits,
             const std::filesystem::path &demo,
             const std::filesystem::path &source,
             int level);

}
