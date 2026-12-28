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

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "core/launch/Netgame.h"
#include "core/launch/Storage.h"
#include "core/launch/arguments/Line.h"

namespace Arguments {

using Dialect::Feature;

namespace {

// Below it the PrBoom line plays and records as vanilla Doom.
constexpr int FIRST_BOOM_LEVEL = 7;

// A vanilla demo recorded with long tics says so in its first byte.
bool longticsDemo(const std::filesystem::path &demo) {
    static constexpr char LONGTICS_VERSION = 111;

    std::ifstream in(demo, std::ios::binary);
    char version = 0;

    return in.get(version) && version == LONGTICS_VERSION;
}

std::string recordedAs(const std::filesystem::path &demo, const Dialect::Traits &traits) {
    return (traits.has(Feature::recordsBareName) ? demo.parent_path() / demo.stem() : demo).string();
}

// Most ports keep no trace of it in the demo, which then desyncs when played back without it.
void addSoloNet(std::vector<std::string> &args, const ReplaySettings &replay, const Dialect::Traits &traits) {
    if (replay.soloNet) {
        Dialect::add(args, traits, Feature::soloNet);
    }
}

void addContinue(std::vector<std::string> &args,
                 std::vector<Reached> *reached,
                 const ReplaySettings &replay,
                 const Dialect::Traits &traits,
                 const std::filesystem::path &demo,
                 const std::filesystem::path &from) {
    // Playback reads the old demo through the same setting, so it has to match.
    if (longticsDemo(from)) {
        Dialect::add(args, traits, Feature::longtics);
    }

    addSoloNet(args, replay, traits);
    Dialect::add(args, traits, Feature::continues, from.string());
    args.push_back(recordedAs(demo, traits));
    reads(reached, from);
    writesBeside(reached, demo);
}

}

DemoUse demoUse(const Profile &profile, const std::filesystem::path &demo, const bool playsDemos) {
    if (demo.empty()) {
        return playsDemos ? DemoUse::plays : DemoUse::none;
    }

    switch (profile.replay.mode) {
        case ReplayMode::Record:
            return DemoUse::records;
        case ReplayMode::Continue:
            return DemoUse::continues;
        case ReplayMode::Play:
            return DemoUse::plays;
        case ReplayMode::Off:
            break;
    }

    return DemoUse::none;
}

void addDemo(std::vector<std::string> &args,
             std::vector<Reached> *reached,
             const ReplaySettings &replay,
             const Dialect::Traits &traits,
             const std::filesystem::path &demo,
             const std::filesystem::path &source,
             const int level) {
    if (!demo.empty()) {
        if (replay.mode == ReplayMode::Continue) {
            addContinue(args, reached, replay, traits, demo, source);
        } else if (replay.mode == ReplayMode::Record) {
            // These must precede -record. They decide the demo header.
            if (replay.longtics && Dialect::worksAt(Dialect::arg(traits, Feature::longtics), level)) {
                Dialect::add(args, traits, Feature::longtics);
            }

            addSoloNet(args, replay, traits);

            if (Dialect::add(args, traits, Feature::record, recordedAs(demo, traits))) {
                writesBeside(reached, demo);
            }
        } else {
            // A client demo under -timedemo plays untimed and never quits.
            const Playback playback = Storage::isClientDemo(demo, traits) ? Playback::AsRecorded : replay.playback;
            Dialect::Feature how = Feature::playdemo;

            if (playback == Playback::Timed && traits.has(Feature::timedemo)) {
                how = Feature::timedemo;
            } else if (playback == Playback::Fast && traits.has(Feature::fastdemo)) {
                how = Feature::fastdemo;
            }

            addSoloNet(args, replay, traits);

            if (Dialect::add(args, traits, how, demo.string())) {
                reads(reached, demo);
            }
        }
    }
}

Replay replayOf(const Config &config, const Dialect::Traits &traits) {
    Replay out{
            .file = Storage::replayFile(config),
            .source = Storage::replaySource(config),
            .leftOut = ReplayLeftOut::none,
    };
    const ReplayMode mode = config.activeProfile().replay.mode;
    const bool continues = mode == ReplayMode::Continue;

    if (mode == ReplayMode::Off || !traits.has(Feature::replays)) {
        out.leftOut = ReplayLeftOut::off;
    } else if (Netgame::leftOut(config.activeProfile(), traits).has(Feature::replays)) {
        out.leftOut = ReplayLeftOut::server;
    } else if (continues && !traits.has(Feature::continues)) {
        out.leftOut = ReplayLeftOut::cannotContinue;
    } else if (continues && out.source.empty()) {
        out.leftOut = ReplayLeftOut::noSource;
    } else if (out.file.empty()) {
        out.leftOut = ReplayLeftOut::noName;
    }

    return out;
}

bool needsComplevel(const Profile &profile, const Dialect::Traits &traits) {
    const int level = Dialect::pickedLevel(traits.complevel, profile.complevel);

    return profile.replay.mode == ReplayMode::Record && !profile.replay.file.empty()
           && traits.has(Feature::recordsWithComplevel) && (level < 0 || level == traits.unrecordable);
}

bool needsSkill(const Profile &profile, const Dialect::Traits &traits) {
    const ReplayMode mode = profile.replay.mode;
    const bool stops = (mode == ReplayMode::Record && traits.has(Feature::recordsWithSkill))
                       || (mode == ReplayMode::Continue && traits.has(Feature::continuesWithSkill));

    return stops && !profile.replay.file.empty() && profile.skill <= 0;
}

TakenDemo takenDemo(const Profile &profile, const Dialect::Traits &traits) {
    if (traits.has(Feature::numbersTakenDemo)) {
        return TakenDemo::numbers;
    }

    // A continued demo is written afresh, since it goes on from the demo it plays.
    if (profile.replay.mode == ReplayMode::Continue) {
        return TakenDemo::writesOver;
    }

    const int level = Dialect::pickedLevel(traits.complevel, profile.complevel);
    const bool vanilla = level >= 0 && level < FIRST_BOOM_LEVEL;

    if (traits.has(Feature::continuesTakenDemo) && !(vanilla && traits.has(Feature::restartsVanillaDemo))) {
        return traits.has(Feature::stopsWithoutSave) ? TakenDemo::continuesOrStops : TakenDemo::continuesOrWritesOver;
    }

    return vanilla && traits.has(Feature::stopsOnVanillaDemo) ? TakenDemo::stops : TakenDemo::writesOver;
}

}
