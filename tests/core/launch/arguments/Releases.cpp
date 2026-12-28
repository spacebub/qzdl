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

#include <algorithm>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "ArgumentsTest.h"
#include "core/launch/Arguments.h"
#include "core/launch/Dialect.h"

using namespace launch;

TEST_F(ArgumentsOf, TheOriginalPrboomIsHandedNoSwitchThatOnlyPrboomPlusReads) {
    const auto line = [](const char *file, const ReplayMode mode) {
        Config config = on(file);

        profile(config).config = "alpha.cfg";
        profile(config).screenshots = Screenshots::Profile;
        profile(config).setOption(Dialect::Feature::levelstat, true);
        profile(config).setOption(Dialect::Feature::pistolStart, true);
        profile(config).setOption(Dialect::Feature::coopSpawns, true);
        profile(config).setOption(Dialect::Feature::stroller, true);
        profile(config).setOption(Dialect::Feature::noCheats, true);
        profile(config).replay = {.mode = mode, .file = "run2", .source = "run1"};

        return Arguments::of(config);
    };

    for (const char *only : {"-levelstat", "-pistolstart", "-coop_spawns", "-stroller", "-nocheats", "-shotdir"}) {
        EXPECT_TRUE(has(line("prboom-plus", ReplayMode::Off), only)) << only;
        EXPECT_FALSE(has(line("prboom", ReplayMode::Off), only)) << only;
        EXPECT_FALSE(has(line("glboom", ReplayMode::Off), only)) << only;
    }

    EXPECT_TRUE(has(line("prboom-plus", ReplayMode::Continue), "-recordfromto"));
    EXPECT_FALSE(has(line("prboom", ReplayMode::Continue), "-recordfromto"));
    EXPECT_TRUE(has(line("prboom", ReplayMode::Record), "-record"));
}

TEST_F(ArgumentsOf, CherryAndTheWoofReleasesBefore16AreHandedNoId24) {
    Config cherry = on("cherry-doom");
    Config woof = on("woof");
    Config nugget = on("nugget-doom");

    woof.engines.front().version = "15.0.0";
    nugget.engines.front().version = "4.0.0";

    for (Config *config : {&cherry, &woof, &nugget}) {
        profile(*config).complevel = Dialect::ID24;

        EXPECT_FALSE(has(Arguments::of(*config), "-complevel")) << config->engines.front().file;

        profile(*config).complevel = Dialect::MBF21;

        EXPECT_TRUE(contains(Arguments::of(*config), {"-complevel", "21"})) << config->engines.front().file;
    }
}

TEST_F(ArgumentsOf, EternityIsHandedOnlyTheSwitchesItsReleaseReads) {
    const auto line = [](const char *version, const ReplayMode mode, const Display display) {
        Config config = on("eternity");

        config.engines.front().version = version;
        profile(config).config = "alpha.cfg";
        profile(config).display = display;
        profile(config).setOption(Dialect::Feature::vanillaMode, true);
        profile(config).replay = {.mode = mode, .file = "run2", .source = "run1"};

        return Arguments::of(config);
    };

    const fs::path replays = launch::profiles() / "alpha" / "replays";

    launch::write(replays / "run1.lmp", "x");

    for (const char *version : {"4.06.00", "4.01.00"}) {
        EXPECT_TRUE(contains(line(version, ReplayMode::Continue, Display::Port),
                             {"-recordfromto", (replays / "run1.lmp").string(), (replays / "run2.lmp").string()}))
                << version;
    }

    EXPECT_FALSE(has(line("4.00.00", ReplayMode::Continue, Display::Port), "-recordfromto"));

    EXPECT_FALSE(has(line("4.02.00", ReplayMode::Off, Display::Fullscreen), "-fullscreen"));
    EXPECT_FALSE(has(line("4.02.00", ReplayMode::Off, Display::Window), "-window"));

    for (const char *version : {"4.01.00", "3.40.00"}) {
        EXPECT_TRUE(has(line(version, ReplayMode::Off, Display::Fullscreen), "-fullscreen")) << version;
        EXPECT_TRUE(has(line(version, ReplayMode::Off, Display::Window), "-window")) << version;
    }

    EXPECT_TRUE(has(line("3.40.10", ReplayMode::Off, Display::Port), "-vanilla"));
    EXPECT_FALSE(has(line("3.40.00", ReplayMode::Off, Display::Port), "-vanilla"));
}

TEST_F(ArgumentsOf, EachHelionReleaseIsHandedOnlyTheSwitchesItReads) {
    struct Row {
        const char *version;
        Strings present;
        Strings absent;
    };

    const std::vector<Row> rows = {
            {"", {"-config", "-savedir", "+complevel", "-pistolstart", "-nomusic"}, {}},
            {"0.9.9.0", {"-config", "-savedir", "+complevel", "-pistolstart", "-nomusic"}, {}},
            {"0.9.8.0", {"-config", "-savedir", "-pistolstart", "-nomusic"}, {"+complevel"}},
            {"0.9.6.1", {"-config", "-savedir", "-pistolstart", "-nomusic"}, {"+complevel"}},
            {"0.9.3.0", {"-config", "-savedir"}, {"+complevel", "-pistolstart", "-nomusic"}},
            {"0.9.2.8", {"-config"}, {"+complevel", "-pistolstart", "-nomusic", "-savedir"}},
            {"0.9.2.3", {}, {"+complevel", "-pistolstart", "-nomusic", "-savedir", "-config"}},
    };

    Config config = on("helion");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";
    profile(config).complevel = 9;
    profile(config).monsters = 2;
    profile(config).setOption(Dialect::Feature::pistolStart, true);
    profile(config).setOption(Dialect::Feature::nomusic, true);

    for (const Row &row : rows) {
        config.engines.front().version = row.version;

        const Strings args = Arguments::of(config);

        for (const std::string &each : row.present) {
            EXPECT_TRUE(has(args, each)) << row.version << " " << each;
        }

        for (const std::string &each : row.absent) {
            EXPECT_FALSE(has(args, each)) << row.version << " " << each;
        }

        // Every release reads the cvar, and only the newest read -fast.
        EXPECT_TRUE(contains(args, {"+sv_fastmonsters", "1"})) << row.version;
        EXPECT_FALSE(has(args, "-fast")) << row.version;
    }
}

// Helion reads a word it does not know as one more value of the switch before it.
TEST_F(ArgumentsOf, HelionIsHandedOnlySwitchesItKnows) {
    static const Strings KNOWN = {
            "-iwad",        "-file",       "-portable",    "-config",    "-savedir",
            "-log",         "-loglevel",   "-logprofiler", "-warp",      "-skill",
            "+map",         "-nomonsters", "-levelstat",   "-loadgame",  "+sv_fastmonsters",
            "-fast",        "-deh",        "-record",      "-playdemo",  "-nomusic",
            "+setpos",      "+cheats",     "+setangle",    "+setpitch",  "+glversion",
            "-pistolstart", "-solo-net",   "+complevel",   "+restarted",
    };

    const auto unknown = [](const Strings &args) {
        Strings found;

        for (const std::string &each : args) {
            if ((each.starts_with('-') || each.starts_with('+')) && std::ranges::find(KNOWN, each) == KNOWN.end()) {
                found.push_back(each);
            }
        }

        return found;
    };

    Config config = on("helion");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";
    profile(config).set(Switch::captureOutput, true);
    profile(config).skill = 3;
    profile(config).monsters = 4;
    profile(config).warp = "MAP07";
    profile(config).setOption(Dialect::Feature::levelstat, true);
    profile(config).setOption(Dialect::Feature::pistolStart, true);
    profile(config).setOption(Dialect::Feature::cheats, true);
    profile(config).setOption(Dialect::Feature::noAutoload, true);
    profile(config).setOption(Dialect::Feature::nomusic, true);
    profile(config).setOption(Dialect::Feature::nosfx, true);
    profile(config).display = Display::Fullscreen;
    profile(config).screenshots = Screenshots::Profile;
    files(config, {"/mods/a.wad", "/mods/b.deh", "/mods/c.bex", "/mods/d.cfg", "/mods/e.lmp"});

    EXPECT_EQ(unknown(Arguments::of(config)), Strings{});

    profile(config).complevel = 21;
    profile(config).replay = {.mode = ReplayMode::Record, .longtics = true, .soloNet = true, .file = "run1"};

    EXPECT_EQ(unknown(Arguments::of(config)), Strings{});

    profile(config).replay = {.mode = ReplayMode::Play, .playback = Playback::Fast, .file = "run1"};

    EXPECT_EQ(unknown(Arguments::of(config)), Strings{});

    profile(config).replay = {.mode = ReplayMode::Continue, .file = "run2", .source = "run1"};
    launch::write(launch::profiles() / "alpha" / "replays" / "run1.lmp", "x");

    EXPECT_EQ(unknown(Arguments::of(config)), Strings{});
}

TEST_F(ArgumentsOf, OdamexIsHandedItsOwnSpellings) {
    Config config = on("odamex");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";
    profile(config).skill = 3;
    profile(config).monsters = 4;
    profile(config).warp = "MAP07";
    profile(config).display = Display::Fullscreen;
    profile(config).complevel = 21;

    for (const Dialect::Feature each : {
                 Dialect::Feature::pistolStart,
                 Dialect::Feature::coopSpawns,
                 Dialect::Feature::cheats,
                 Dialect::Feature::doubleAmmo,
                 Dialect::Feature::nomusic,
                 Dialect::Feature::nosfx,
         }) {
        profile(config).setOption(each, true);
    }

    files(config, {"/mods/a.wad", "/mods/b.pk3", "/mods/c.deh", "/mods/d.bex", "/mods/e.cfg"});

    const Strings alone = Arguments::of(config);

    for (const char *each : {"-config", "-skill", "-fast", "-respawn", "-pistolstart", "-coop-things", "-nomusic"}) {
        EXPECT_TRUE(has(alone, each)) << each;
    }

    for (const char *each : {"-nosfx", "-savedir", "-complevel", "+vid_fullscreen", "/mods/b.pk3"}) {
        EXPECT_FALSE(has(alone, each)) << each;
    }

    EXPECT_TRUE(contains(alone, {"+sv_allowcheats", "1"}));
    EXPECT_TRUE(contains(alone, {"+sv_doubleammo", "1"}));
    EXPECT_TRUE(contains(alone, {"-file", "/mods/a.wad"}));
    EXPECT_TRUE(contains(alone, {"-deh", "/mods/c.deh"}));
    EXPECT_TRUE(contains(alone, {"/mods/c.deh", "/mods/d.bex"}));
    EXPECT_TRUE(contains(alone, {"+exec", "/mods/e.cfg"}));

    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.host = "10.0.0.9";
    profile(config).multiplayer.port = "10667";

    const Strings joined = Arguments::of(config);

    EXPECT_TRUE(contains(joined, {"-connect", "10.0.0.9:10667"}));

    for (const char *each : {"-warp", "+map", "-skill", "+sv_allowcheats", "+sv_doubleammo"}) {
        EXPECT_FALSE(has(joined, each)) << each;
    }
}

TEST_F(ArgumentsOf, TheOtherGamesAreHandedNoGameVersionAndNoDeathmatch3) {
    for (const char *file : {
                 "chocolate-heretic",
                 "chocolate-hexen",
                 "chocolate-strife",
                 "crispy-heretic",
                 "crispy-hexen",
                 "crispy-strife",
         }) {
        Config config = on(file);

        profile(config).complevel = Dialect::GAME_VERSIONS + 5;
        profile(config).multiplayer.gameType = GameType::Deathmatch3;
        profile(config).multiplayer.players = 2;

        const Strings args = Arguments::of(config);

        EXPECT_FALSE(has(args, "-gameversion")) << file;
        EXPECT_FALSE(has(args, "-dm3")) << file;
    }
}

TEST_F(ArgumentsOf, AnOlderOtherGameIsHandedOnlyTheSwitchesItReads) {
    struct Row {
        const char *file;
        const char *version;
        Strings present;
        Strings absent;
    };

    const std::vector<Row> rows = {
            {"chocolate-heretic", "3.1.0", {"-noautoload", "-savedir", "-longtics"}, {}},
            {"chocolate-heretic", "3.0.1", {"-savedir", "-longtics"}, {"-noautoload"}},
            {"chocolate-heretic", "2.3.0", {"-longtics"}, {"-noautoload", "-savedir"}},
            {"chocolate-heretic", "2.2.1", {}, {"-noautoload", "-savedir", "-longtics"}},
            {"chocolate-strife", "2.0.0", {"-longtics"}, {"-noautoload", "-savedir"}},
            {"crispy-heretic", "7.0", {"-coop_spawns", "-wandstart", "-levelstat", "-noautoload"}, {}},
            {"crispy-heretic", "6.0", {"-wandstart", "-levelstat", "-noautoload"}, {"-coop_spawns"}},
            {"crispy-heretic", "5.9.1", {"-levelstat", "-noautoload"}, {"-wandstart"}},
            {"crispy-heretic", "5.8.0", {"-noautoload"}, {"-levelstat"}},
            {"crispy-heretic", "5.3", {"-savedir"}, {"-noautoload"}},
            {"crispy-strife", "7.0", {"-flipweapons", "-doubleammo"}, {}},
            {"crispy-strife", "6.0", {"-doubleammo"}, {"-flipweapons"}},
            {"crispy-strife", "5.10.3", {"-noautoload"}, {"-doubleammo"}},
    };

    for (const Row &row : rows) {
        Config config = on(row.file);

        config.engines.front().version = row.version;
        config.general.profileConfigs = true;
        profile(config).config = "alpha.cfg";
        profile(config).replay = {.mode = ReplayMode::Off, .longtics = true, .file = "run1"};

        for (const Dialect::Feature option : {
                     Dialect::Feature::coopSpawns,
                     Dialect::Feature::doubleAmmo,
                     Dialect::Feature::pistolStart,
                     Dialect::Feature::levelstat,
                     Dialect::Feature::noAutoload,
                     Dialect::Feature::flipWeapons,
             }) {
            profile(config).setOption(option, true);
        }

        const Strings args = Arguments::of(config);

        profile(config).replay.mode = ReplayMode::Record;

        const Strings recorded = Arguments::of(config);

        for (const std::string &each : row.present) {
            const bool found = each == "-longtics" ? has(recorded, each) : has(args, each);

            EXPECT_TRUE(found) << row.file << " " << row.version << " " << each;
        }

        for (const std::string &each : row.absent) {
            EXPECT_FALSE(has(args, each) || has(recorded, each)) << row.file << " " << row.version << " " << each;
        }
    }
}

// Both ports stop on a -gameversion word they do not know, so an older release gets only the words it reads.
TEST_F(ArgumentsOf, ChocolateAndCrispyAreHandedOnlyTheGameVersionsTheyRead) {
    struct Case {
        const char *file;
        const char *version;
        int level;

        // Empty for none on the line.
        std::string word;
    };

    constexpr int V1_2 = Dialect::GAME_VERSIONS;
    constexpr int V1_5 = Dialect::GAME_VERSIONS + 1;
    constexpr int V1_666 = Dialect::GAME_VERSIONS + 2;
    constexpr int V1_9 = Dialect::GAME_VERSIONS + 5;

    const std::vector<Case> chocolate = {
            {"chocolate-doom", "", V1_5, "1.5"},
            {"chocolate-doom", "3.1.1", V1_5, "1.5"},
            {"chocolate-doom", "3.1.0", V1_5, ""},
            {"chocolate-doom", "3.1.0", V1_2, "1.2"},
            {"chocolate-doom", "3.0.1", V1_2, ""},
            {"chocolate-doom", "3.0.1", V1_666, "1.666"},
            {"chocolate-doom", "2.1.0", V1_666, "1.666"},
            {"chocolate-doom", "2.0.0", V1_666, ""},
            {"chocolate-doom", "2.0.0", V1_9, "1.9"},
    };

    const std::vector<Case> crispy = {
            {"crispy-doom", "", V1_5, "1.5"},
            {"crispy-doom", "7.1", V1_5, "1.5"},
            {"crispy-doom", "7.0", V1_5, ""},
            {"crispy-doom", "7.0", V1_2, "1.2"},
            {"crispy-doom", "5.6.4", V1_2, "1.2"},
            {"crispy-doom", "5.6.3", V1_2, ""},
            {"crispy-doom", "5.6.3", V1_666, "1.666"},
            {"crispy-doom", "5.0", V1_666, "1.666"},
            {"crispy-doom", "1.1", V1_666, "1.666"},
            {"crispy-doom", "1.0", V1_666, ""},
            {"crispy-doom", "1.0", V1_9, "1.9"},
    };

    for (const std::vector<Case> &cases : {chocolate, crispy}) {
        for (const Case &each : cases) {
            Config config = on(each.file);

            config.engines.front().version = each.version;
            profile(config).complevel = each.level;

            const Strings args = Arguments::of(config);

            if (each.word.empty()) {
                EXPECT_FALSE(has(args, "-gameversion")) << each.file << " " << each.version << " " << each.level;
            } else {
                EXPECT_TRUE(contains(args, {"-gameversion", each.word})) << each.file << " " << each.version;
            }
        }
    }
}

TEST_F(ArgumentsOf, EachChocolateReleaseIsHandedOnlyTheSwitchesItReads) {
    struct Row {
        const char *version;
        Strings present;
        Strings absent;
    };

    const std::vector<Row> rows = {
            {"", {"-config", "-extraconfig", "-savedir", "-noautoload", "-merge"}, {}},
            {"3.1.0", {"-config", "-extraconfig", "-savedir", "-noautoload", "-merge"}, {}},
            {"3.0.1", {"-config", "-extraconfig", "-savedir", "-merge"}, {"-noautoload"}},
            {"3.0.0", {"-config", "-extraconfig", "-savedir", "-merge"}, {"-noautoload"}},
            {"2.3.0", {"-config", "-extraconfig", "-merge"}, {"-noautoload", "-savedir"}},
            {"2.0.0", {"-config", "-extraconfig", "-merge"}, {"-noautoload", "-savedir"}},
    };

    Config config = on("chocolate-doom");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";
    profile(config).setOption(Dialect::Feature::noAutoload, true);
    files(config, {"/mods/a.wad"});

    for (const Row &row : rows) {
        config.engines.front().version = row.version;

        const Strings args = Arguments::of(config);

        for (const std::string &each : row.present) {
            EXPECT_TRUE(has(args, each)) << row.version << " " << each;
        }

        for (const std::string &each : row.absent) {
            EXPECT_FALSE(has(args, each)) << row.version << " " << each;
        }
    }
}

TEST_F(ArgumentsOf, EachCrispyReleaseIsHandedOnlyTheSwitchesItReads) {
    using Row = std::pair<const char *, Strings>;

    const Strings all = {
            "-coop_spawns",
            "-doubleammo",
            "-pistolstart",
            "-levelstat",
            "-noautoload",
            "-flipweapons",
            "-fliplevels",
    };

    const std::vector<Row> rows = {
            {"", all},
            {"7.0", all},
            {"6.0", {"-doubleammo", "-pistolstart", "-levelstat", "-noautoload", "-flipweapons", "-fliplevels"}},
            {"5.11", {"-doubleammo", "-pistolstart", "-levelstat", "-noautoload", "-flipweapons", "-fliplevels"}},
            {"5.10.3", {"-pistolstart", "-levelstat", "-noautoload", "-flipweapons", "-fliplevels"}},
            {"5.9.2", {"-pistolstart", "-levelstat", "-noautoload", "-flipweapons", "-fliplevels"}},
            {"5.9.1", {"-levelstat", "-noautoload", "-flipweapons", "-fliplevels"}},
            {"5.9.0", {"-levelstat", "-noautoload", "-flipweapons", "-fliplevels"}},
            {"5.8.0", {"-noautoload", "-flipweapons", "-fliplevels"}},
            {"5.4", {"-noautoload", "-flipweapons", "-fliplevels"}},
            {"5.3", {"-flipweapons", "-fliplevels"}},
            {"5.2", {"-fliplevels"}},
    };

    Config config = on("crispy-doom");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";

    for (const Dialect::Feature option : {
                 Dialect::Feature::coopSpawns,
                 Dialect::Feature::doubleAmmo,
                 Dialect::Feature::pistolStart,
                 Dialect::Feature::levelstat,
                 Dialect::Feature::noAutoload,
                 Dialect::Feature::flipWeapons,
                 Dialect::Feature::flipLevels,
         }) {
        profile(config).setOption(option, true);
    }

    for (const auto &[version, present] : rows) {
        config.engines.front().version = version;

        const Strings args = Arguments::of(config);

        for (const std::string &each : all) {
            EXPECT_EQ(has(args, each), std::ranges::find(present, each) != present.end()) << version << " " << each;
        }

        EXPECT_TRUE(has(args, "-savedir")) << version;
    }
}

TEST_F(ArgumentsOf, EachCrispyReleaseUpTo5_0IsHandedOnlyTheSwitchesItReads) {
    struct Row {
        const char *version;
        Strings present;
        Strings absent;
    };

    const std::vector<Row> rows = {
            {"5.0", {"-savedir", "-dm3", "-fliplevels", "-file"}, {"-merge"}},
            {"4.3", {"-savedir", "-dm3", "-fliplevels", "-file"}, {"-merge"}},
            {"4.1", {"-savedir", "-dm3", "-fliplevels", "-file"}, {"-merge"}},
            {"4.0", {"-savedir", "-deathmatch", "-fliplevels", "-file"}, {"-dm3", "-merge"}},
            {"3.5", {"-deathmatch", "-fliplevels", "-file"}, {"-savedir", "-dm3", "-merge"}},
            {"1.5", {"-deathmatch", "-fliplevels", "-file"}, {"-savedir", "-dm3", "-merge"}},
            {"1.4", {"-deathmatch", "-fliplevels", "-merge"}, {"-savedir", "-dm3", "-file"}},
            {"1.3", {"-deathmatch", "-fliplevels", "-merge"}, {"-savedir", "-dm3", "-file"}},
            {"1.2", {"-deathmatch", "-merge"}, {"-savedir", "-dm3", "-fliplevels", "-file"}},
            {"1.0", {"-deathmatch", "-merge"}, {"-savedir", "-dm3", "-fliplevels", "-file"}},
    };

    Config config = on("crispy-doom");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";
    profile(config).setOption(Dialect::Feature::flipLevels, true);
    profile(config).multiplayer.gameType = GameType::Deathmatch3;
    profile(config).multiplayer.players = 2;
    files(config, {"/mods/a.wad"});

    for (const Row &row : rows) {
        config.engines.front().version = row.version;

        const Strings args = Arguments::of(config);

        for (const std::string &each : row.present) {
            EXPECT_TRUE(has(args, each)) << row.version << " " << each;
        }

        for (const std::string &each : row.absent) {
            EXPECT_FALSE(has(args, each)) << row.version << " " << each;
        }
    }
}
