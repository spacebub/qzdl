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

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <iterator>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "ttk/system/Text.h"

#include "core/config/Options.h"
#include "core/config/Schema.h"
#include "core/launch/Arguments.h"
#include "core/launch/Dialect.h"
#include "core/launch/Flags.h"
#include "core/launch/Launcher.h"
#include "core/launch/Netgame.h"
#include "core/launch/Storage.h"
#include "core/launch/arguments/Line.h"

using namespace ttk;

namespace Arguments {

using Dialect::Feature;

namespace {

#ifdef _WIN32
constexpr bool WINDOWS = true;
#else
constexpr bool WINDOWS = false;
#endif

void writesIn(std::vector<Reached> *reached, const std::filesystem::path &folder) {
    if (reached != nullptr && folder.is_absolute()) {
        reached->push_back({.path = folder, .access = Access::writes});
    }
}

// The Arg::refused masks that hold for this launch.
std::uint32_t occasion(const Profile &profile, const Dialect::Traits &traits, const DemoUse use) {
    std::uint32_t now = Netgame::inPlay(profile, traits) ? Dialect::NETGAME : 0U;

    if (use == DemoUse::plays) {
        now |= Dialect::PLAYBACK;
    } else if (use != DemoUse::none) {
        now |= Dialect::RECORDING;
    }

    return now;
}

Dialect::Traits withoutRefused(Dialect::Traits traits, const std::uint32_t now) {
    if (now == 0) {
        return traits;
    }

    for (std::size_t at = 0; at < static_cast<std::size_t>(Feature::count); ++at) {
        const auto feature = static_cast<Feature>(at);

        if (traits.has(feature) && (Dialect::arg(traits, feature).refused & now) != 0) {
            traits.features &= ~Dialect::Features(feature);
        }
    }

    return traits;
}

void addSettings(std::vector<std::string> &args,
                 std::vector<Reached> *reached,
                 const Config &config,
                 const Dialect::Traits &traits) {
    if (const std::filesystem::path own = Storage::configFile(config); !own.empty()) {
        // Legacy would write over the file without reading it, and that file may be another port's.
        if (Dialect::add(args, traits, Feature::configFile, own.string())) {
            writesBeside(reached, own);
        }

        if (traits.has(Feature::extraConfig)) {
            Dialect::add(args, traits, Feature::extraConfig, Storage::extraConfigFile(own).string());
        }

        if (const std::filesystem::path saves = Storage::saveDirectory(config);
            !saves.empty() && Dialect::add(args, traits, Feature::saveFolder, saves.string())) {
            writesIn(reached, saves);
        }
    }
}

// Returns whether the line starts on the picked map.
bool addGame(std::vector<std::string> &args,
             std::vector<Reached> *reached,
             const Profile &profile,
             const Launch &launch) {
    const Dialect::Traits &traits = launch.traits;
    const std::string &iwad = launch.iwad;

    // The launcher points DOOMWADDIR at the IWAD folder, since a port loads companions such as strife1.wad from there.
    if (!iwad.empty() && Dialect::add(args, traits, Feature::iwad, iwad) && reached != nullptr) {
        reads(reached, std::filesystem::path(iwad).parent_path());
    }

    addMonsters(args, profile, traits);

    if (profile.skill > 0) {
        Dialect::add(args, traits, Feature::skill, std::to_string(profile.skill));
    }

    std::vector<std::string> map = mapArguments(profile.warp, launch);
    const bool starts = !map.empty();

    append(args, std::move(map));

    return starts;
}

// Before -record, since the level decides the demo header. A demo played back carries its complevel, but not the
// game version: Chocolate stops on a demo from another one. Returns the level put on the line, or -1.
int addCompatibility(std::vector<std::string> &args,
                     const Profile &profile,
                     const Dialect::Traits &traits,
                     const DemoUse use) {
    const int chosen = Dialect::pickedLevel(traits.complevel, profile.complevel);

    if (use == DemoUse::continues) {
        // The new demo takes its header from the old one, so any level the port reads will do.
        const std::span<const int> reads = Dialect::complevels(traits.complevel);
        const auto any = std::ranges::find_if(reads, [](const int level) { return level >= 0; });
        const int level = chosen >= 0 || any == reads.end() ? chosen : *any;

        if (traits.has(Feature::continueComplevel) && level >= 0) {
            Dialect::add(args, traits, Feature::complevel, Dialect::complevelWord(traits.complevel, level));

            return level;
        }

        return -1;
    }

    if (chosen >= 0 && (use != DemoUse::plays || Dialect::compatibility(traits) == Dialect::Compatibility::versions)) {
        Dialect::add(args, traits, Feature::complevel, Dialect::complevelWord(traits.complevel, chosen));

        return chosen;
    }

    return -1;
}

// A joining player plays by the rules of the host.
void addFlags(std::vector<std::string> &args, const Profile &profile, const Dialect::Traits &traits) {
    if (Netgame::joins(profile, traits)) {
        return;
    }

    for (const Flags::Word word : Flags::ALL) {
        if (const std::optional<std::uint32_t> value = Flags::parse(profile.flag(word))) {
            Dialect::add(args, traits, Flags::feature(word), Flags::decimal(*value, traits.has(Feature::signedWords)));
        }
    }
}

// Left out where the port would stop on them. A joining player plays by the rules of the host.
void addOptions(std::vector<std::string> &args,
                const Profile &profile,
                const Dialect::Traits &traits,
                const int level) {
    const bool joins = Netgame::joins(profile, traits);

    for (const Options::Option &option : Options::ALL) {
        const bool fromHost = joins && option.group == Options::Group::rules;

        if (fromHost || !traits.has(option.feature) || profile.stored(option).empty()) {
            continue;
        }

        const Dialect::Arg &arg = Dialect::arg(traits, option.feature);

        if (!Dialect::worksAt(arg, level)) {
            continue;
        }

        if (option.kind == Options::Kind::toggle) {
            Dialect::add(args, traits, option.feature);
        } else if (const std::optional<int> value = Dialect::parse(arg, profile.stored(option))) {
            Dialect::add(args, traits, option.feature, std::to_string(*value));
        }
    }
}

void addScreen(std::vector<std::string> &args,
               std::vector<Reached> *reached,
               const Config &config,
               const Dialect::Traits &traits) {
    const Profile &profile = config.activeProfile();

    if (profile.display != Display::Port) {
        Dialect::add(args, traits, profile.display == Display::Fullscreen ? Feature::fullscreen : Feature::windowed);
    }

    if (const std::filesystem::path shots = Storage::screenshotDirectory(config);
        !shots.empty() && Dialect::add(args, traits, Feature::shotdir, shots.string())) {
        writesIn(reached, shots);
    }
}

std::filesystem::path addSave(std::vector<std::string> &args,
                              std::vector<Reached> *reached,
                              const Config &config,
                              const Dialect::Traits &traits,
                              const std::filesystem::path &demo) {
    const Profile &profile = config.activeProfile();

    // The profile save sits outside the netgame folder, so the port would stop on it.
    const bool unreachable = Netgame::readsNetgameFolder(profile, traits);

    std::filesystem::path save =
            profile.save.enabled && demo.empty() && !unreachable ? Storage::saveFile(config) : std::filesystem::path();

    // The port stops on a save it cannot find, so the line goes without one.
    if (!save.empty() && !Storage::saveThere(traits, save)) {
        save.clear();
    }

    if (!save.empty() && Storage::pastLastSlot(traits, save.filename().string())) {
        save.clear();
    }

    if (std::string named = save.empty() ? std::string() : Storage::loadName(config, save, traits); !named.empty()) {
        reads(reached, named);
        Dialect::add(args, traits, Feature::loadgame, std::move(named));
    }

    return save;
}

Built build(const Config &config,
            const std::filesystem::path &portDirectory,
            const bool mayCapture,
            const bool withPaths) {
    Built out;
    std::vector<std::string> &args = out.arguments;
    std::vector<Reached> *reached = withPaths ? &out.reached : nullptr;
    const Profile &profile = config.activeProfile();
    Launch launch = launchOf(config, portDirectory);
    const Dialect::Traits &traits = launch.traits;
    const std::filesystem::path &demo = launch.demo;

    addSettings(args, reached, config, traits);

    if (addGame(args, reached, profile, launch)) {
        out.notes.startedMap = profile.warp;
    }

    noteLeftOut(out.notes, addFiles(args, reached, std::move(launch.files), traits, demo), traits);
    const int level = addCompatibility(args, profile, traits, launch.use);
    addDemo(args, reached, profile.replay, traits, demo, launch.replay.source, level);

    // Ahead of +sv_pistolstart, which a later +dmflags3 would clear.
    addFlags(args, profile, traits);
    addOptions(args, profile, traits, level);
    addScreen(args, reached, config, traits);

    const std::filesystem::path save = addSave(args, reached, config, traits, demo);

    reads(reached, Netgame::arguments(args, profile, traits, save));

    if (mayCapture && asksForStdout(config, traits, WINDOWS)) {
        Dialect::add(args, traits, Feature::stdoutSwitch);
    }

    append(args, std::move(launch.always));
    append(args, std::move(launch.extra));

    return out;
}

}

void append(std::vector<std::string> &into, const std::vector<std::string> &what) {
    into.insert(into.end(), what.begin(), what.end());
}

void append(std::vector<std::string> &into, std::vector<std::string> &&what) {
    into.insert(into.end(), std::make_move_iterator(what.begin()), std::make_move_iterator(what.end()));
}

void reads(std::vector<Reached> *reached, const std::filesystem::path &path) {
    if (reached != nullptr && path.is_absolute()) {
        reached->push_back({.path = path, .access = Access::reads});
    }
}

void reads(std::vector<Reached> *reached, const std::string &path) {
    if (reached != nullptr) {
        reads(reached, std::filesystem::path(path));
    }
}

void reads(std::vector<Reached> *reached, const std::vector<std::string> &paths) {
    if (reached != nullptr) {
        for (const std::string &path : paths) {
            reads(reached, std::filesystem::path(path));
        }
    }
}

void writesBeside(std::vector<Reached> *reached, const std::filesystem::path &file) {
    if (reached != nullptr) {
        writesIn(reached, file.parent_path());
    }
}

Launch launchOf(const Config &config, const std::filesystem::path &portDirectory) {
    const Profile &profile = config.activeProfile();
    const Dialect::Traits launched = Netgame::launched(profile, Dialect::of(config));

    Launch out{
            .traits = launched,
            .iwad = beside(config.activeIwadFile(), portDirectory),
            .files = classifyFiles(profile.files, launched, portDirectory),
            .replay = replayOf(config, launched),
            .demo = {},
            .use = DemoUse::none,
            .always = Text::parse_arguments(config.general.alwaysAdd),
            .extra = Text::parse_arguments(profile.extra),
            .typedFolders = {},
    };

    out.typedFolders = {
            Storage::plannedRunDirectory(config, portDirectory),
            portDirectory,
            std::filesystem::path(out.iwad).parent_path(),
    };

    if (out.replay.leftOut == ReplayLeftOut::none) {
        out.demo = out.replay.file;
    }

    out.use = demoUse(profile, out.demo, !out.files.demos.empty());

    // The traits lose every switch the port would stop on, so no part of the line sends one.
    out.traits = withoutRefused(launched, occasion(profile, launched, out.use));

    return out;
}

std::string beside(const std::string &file, const std::filesystem::path &directory) {
    if (directory.empty() || file.empty() || std::filesystem::path(file).is_absolute()) {
        return file;
    }

    std::error_code code;
    const std::filesystem::path found = directory / file;

    return std::filesystem::exists(found, code) ? found.string() : file;
}

std::vector<std::string> of(const Config &config, const std::filesystem::path &portDirectory) {
    return build(config, portDirectory, true, false).arguments;
}

std::vector<std::string> uncaptured(const Config &config, const std::filesystem::path &portDirectory) {
    return build(config, portDirectory, false, false).arguments;
}

Built withReached(const Config &config, const std::filesystem::path &portDirectory) {
    return build(config, portDirectory, true, true);
}

Built withNotes(const Config &config, const std::filesystem::path &portDirectory) {
    return build(config, portDirectory, true, false);
}

bool asksForStdout(const Config &config, const bool windows) {
    return windows && asksForStdout(config, Dialect::of(config), true);
}

bool asksForStdout(const Config &config, const Dialect::Traits &traits, const bool windows) {
    return windows && Launcher::captures(config, traits) && traits.has(Feature::stdoutSwitch);
}

}
