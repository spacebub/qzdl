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

#include <filesystem>
#include <string>
#include <tuple>

#include <gtest/gtest.h>

#include "ArgumentsTest.h"
#include "core/launch/Arguments.h"
#include "core/launch/Dialect.h"
#include "support/Sandbox.h"

using namespace launch;

TEST_F(ArgumentsOf, AMapxxWarpOnAMapxxGameIsTheNumber) {
    Config config = on("gzdoom");

    profile(config).warp = "map07";

    EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "07"}));
}

TEST_F(ArgumentsOf, AnExmyWarpOnAnEpisodicGameIsTheEpisodeAndMap) {
    Config config = on("gzdoom");

    config.iwads.front().file = episodic().string();
    profile(config).warp = "E2M3";

    EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "2", "3"}));
}

TEST_F(ArgumentsOf, AWarpTheGameCannotNumberGoesToMapOnAZdoomPort) {
    Config config = on("gzdoom");

    files(config, {episodic().string()});
    profile(config).warp = "E2M3";

    const Strings args = Arguments::of(config);

    EXPECT_TRUE(contains(args, {"+map", "E2M3"}));
    EXPECT_FALSE(has(args, "-warp"));
}

TEST_F(ArgumentsOf, AWarpNoLoadedFileHoldsIsDropped) {
    Config config = on("chocolate-doom");

    config.iwads.front().file = episodic().string();
    files(config, {launch::wad(tests::Sandbox::root() / "launch" / "sigil.wad", "PWAD", {"E5M1"}).string()});
    profile(config).files.front().enabled = false;
    profile(config).warp = "E5M1";

    EXPECT_FALSE(has(Arguments::of(config), "-warp"));

    profile(config).files.front().enabled = true;

    EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "5", "1"}));
}

TEST_F(ArgumentsOf, AWarpIsTrustedWhenNotEveryFileCouldBeAsked) {
    Config config = on("gzdoom");

    files(config, {episodic().string()});
    profile(config).iwad.clear();
    profile(config).warp = "MAP05";

    EXPECT_TRUE(contains(Arguments::of(config), {"+map", "MAP05"})) << "no game to ask";

    profile(config) = launch::single("/games/gzdoom").activeProfile();
    files(config, {"/mods/gone.wad"});
    profile(config).warp = "E5M1";

    EXPECT_TRUE(contains(Arguments::of(config), {"+map", "E5M1"})) << "an add-on that cannot be read";

    profile(config).files.clear();
    profile(config).extra = "-file /mods/typed.wad";

    EXPECT_TRUE(contains(Arguments::of(config), {"+map", "E5M1"})) << "files typed as arguments";
}

TEST_F(ArgumentsOf, AWarpOnlyAnAddOnMarkedGoneCouldHoldIsDropped) {
    Config config = on("chocolate-doom");

    config.iwads.front().file = episodic().string();
    files(config, {"/mods/sigil.wad"});
    profile(config).warp = "E5M1";

    EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "5", "1"})) << "an add-on that cannot be read";

    profile(config).files.front().gone = true;

    EXPECT_FALSE(has(Arguments::of(config), "-warp"));
}

TEST_F(ArgumentsOf, AWarpIsMatchedWithoutCase) {
    Config config = on("chocolate-doom");

    config.iwads.front().file = episodic().string();
    profile(config).warp = "e2m3";

    EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "2", "3"}));
}

TEST_F(ArgumentsOf, TheMapsKeyFollowsWhatThePortLoads) {
    Config config = on("gzdoom");

    files(config, {"/mods/a.wad", "/mods/b.pk3"});

    const std::string both = Arguments::mapsKey(config);

    config.engines.front().file = "/games/crispy-doom";

    EXPECT_NE(Arguments::mapsKey(config), both);
}

TEST_F(ArgumentsOf, AWarpTheGameCannotNumberIsDroppedOnAPortWithoutMap) {
    Config config = on("dsda-doom");

    profile(config).warp = "SECRET";

    const Strings args = Arguments::of(config);

    EXPECT_FALSE(has(args, "+map"));
    EXPECT_FALSE(has(args, "-warp"));
}

TEST_F(ArgumentsOf, AWarpWithNoGameGoesToMap) {
    Config config = on("gzdoom");

    profile(config).iwad.clear();
    profile(config).warp = "MAP01";

    EXPECT_EQ(Arguments::of(config), (Strings{"+map", "MAP01"}));
}

TEST_F(ArgumentsOf, MapsGathersTheGameAndEnabledFilesInNaturalOrder) {
    Config config = on("gzdoom");

    config.iwads.front().file = episodic().string();

    const fs::path scratch = tests::Sandbox::scratch("arguments-maps");
    const fs::path extra = launch::wad(scratch / "extra.wad", "PWAD", {"MAP10", "MAP02", "E1M1"});
    const fs::path hidden = launch::wad(scratch / "hidden.wad", "PWAD", {"MAP99"});

    profile(config).files = {{.file = extra.string()}, {.file = hidden.string(), .enabled = false}};

    EXPECT_EQ(Arguments::maps(config), (Strings{"E1M1", "E2M1", "E2M3", "MAP02", "MAP10"}));
}

TEST_F(ArgumentsOf, MapsOfAProfileWithNothingIsEmpty) {
    Config config = on("gzdoom");

    profile(config).iwad.clear();

    EXPECT_TRUE(Arguments::maps(config).empty());
}

TEST_F(ArgumentsOf, EternityWarpsToANumberOrFrom4_01_00ToAName) {
    Config config = on("eternity");

    files(config, {launch::wad(tests::Sandbox::root() / "launch" / "named.wad", "PWAD", {"START"}).string()});
    profile(config).warp = "MAP29";

    EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "29"}));

    profile(config).warp = "START";

    EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "START"}));
    EXPECT_FALSE(has(Arguments::of(config), "+map"));

    config.iwads.front().file = episodic().string();
    profile(config).warp = "E2M3";

    EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "2", "3"}));

    config.engines.front().version = "4.00.00";

    EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "2", "3"}));

    profile(config).warp = "START";

    EXPECT_FALSE(has(Arguments::of(config), "-warp"));
    EXPECT_FALSE(has(Arguments::of(config), "START"));
}

TEST_F(ArgumentsOf, AWarpIsTrustedWhenAnAddOnIsDamaged) {
    Config config = on("gzdoom");

    config.iwads.front().file = episodic().string();
    profile(config).warp = "E5M1";

    const fs::path cut = tests::Sandbox::root() / "launch" / "cut.wad";

    launch::write(cut, std::string("PWAD\x01\0\0\0\0\x10\0\0", 12));
    files(config, {cut.string()});

    EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "5", "1"}));

    profile(config).files.front().file = launch::wad(cut.parent_path() / "whole.wad", "PWAD", {"E5M2"}).string();

    EXPECT_FALSE(has(Arguments::of(config), "-warp"));
}

TEST_F(ArgumentsOf, AMergedAddOnStillCountsAsTypedFiles) {
    Config config = on("chocolate-doom");

    config.iwads.front().file = episodic().string();
    profile(config).extra = "-merge /mods/typed.wad";
    profile(config).warp = "E5M1";

    EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "5", "1"}));
}

TEST_F(ArgumentsOf, AnEpisodeMapWithTwoDigitsWarpsOnAPortThatTakesIt) {
    for (const char *file : {"dsda-doom", "prboom-plus", "woof", "nugget-doom", "eternity", "helion"}) {
        Config config = on(file);

        config.iwads.front().file =
                launch::wad(tests::Sandbox::root() / "launch" / "long-episode.wad", "IWAD", {"E1M1", "E1M10"}).string();
        profile(config).warp = "E1M10";

        const Strings args = Arguments::of(config);

        EXPECT_TRUE(contains(args, {"-warp", "1", "10"})) << file;
        EXPECT_FALSE(has(args, "+map")) << file;

        profile(config).warp = "E1M1";

        EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "1", "1"})) << file;
    }
}

TEST_F(ArgumentsOf, AnEpisodeMapWithTwoDigitsGoesToMapOnAPortThatReadsOneDigit) {
    for (const char *file : {"gzdoom", "uzdoom", "zdoom", "zandronum", "skulltag"}) {
        Config config = on(file);

        config.iwads.front().file =
                launch::wad(tests::Sandbox::root() / "launch" / "long-episode.wad", "IWAD", {"E1M1", "E1M10"}).string();
        profile(config).warp = "E1M10";

        const Strings args = Arguments::of(config);

        EXPECT_TRUE(contains(args, {"+map", "E1M10"})) << file;
        EXPECT_FALSE(has(args, "-warp")) << file;

        profile(config).warp = "E1M1";

        EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "1", "1"})) << file;
    }
}

TEST_F(ArgumentsOf, AnEpisodeMapWithTwoDigitsIsDroppedOnAPortWithNeitherWay) {
    for (const char *file : {"chocolate-doom", "crispy-doom", "mbf"}) {
        Config config = on(file);

        config.iwads.front().file =
                launch::wad(tests::Sandbox::root() / "launch" / "long-episode.wad", "IWAD", {"E1M1", "E1M10"}).string();
        profile(config).warp = "E1M10";

        const Strings args = Arguments::of(config);

        EXPECT_FALSE(has(args, "-warp")) << file;
        EXPECT_FALSE(has(args, "+map")) << file;

        profile(config).warp = "E1M1";

        EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "1", "1"})) << file;
    }
}

TEST_F(ArgumentsOf, AnEpisodeMapNumberNeedsNoLeadingZero) {
    Config config = on("gzdoom");

    config.iwads.front().file =
            launch::wad(tests::Sandbox::root() / "launch" / "zero-episode.wad", "IWAD", {"E1M1", "E1M05"}).string();
    profile(config).warp = "E1M05";

    const Strings args = Arguments::of(config);

    EXPECT_FALSE(has(args, "-warp"));
    EXPECT_TRUE(contains(args, {"+map", "E1M05"}));
}

TEST_F(ArgumentsOf, HereticWarpsByEpisodeAndMapAndStrifeByMapNumber) {
    for (const char *file : {"chocolate-heretic", "crispy-heretic"}) {
        Config config = on(file);

        config.iwads.front().file = episodic().string();
        profile(config).warp = "E2M3";

        EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "2", "3"})) << file;
    }

    for (const char *file : {"chocolate-strife", "crispy-strife"}) {
        Config config = on(file);

        profile(config).warp = "MAP07";

        EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "07"})) << file;
    }
}

TEST_F(ArgumentsOf, HexenWarpsByTheWarptransOfThePickedMap) {
    for (const char *file : {"chocolate-hexen", "crispy-hexen"}) {
        Config config = on(file);

        config.iwads.front().file = hexen().string();
        profile(config).warp = "MAP02";

        EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", hexen().string(), "-warp", "5"})) << file;

        profile(config).warp = "map03";

        EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", hexen().string(), "-warp", "3"})) << file;
    }
}

TEST_F(ArgumentsOf, HexenMapsAreTheMapsItsWarpReaches) {
    const fs::path scratch = tests::Sandbox::scratch("arguments-hexen-maps");
    const fs::path patch = launch::withMapInfo(scratch / "patch.wad", "PWAD", {"MAP04"}, "map 4 \"Added\"\n");
    const fs::path deh = scratch / "names.deh";

    launch::write(deh, "Patch File for DeHackEd v3.0\n");

    Config config = on("crispy-hexen");

    config.iwads.front().file = hexen().string();

    EXPECT_EQ(Arguments::maps(config), (Strings{"MAP01", "MAP02", "MAP03"}));

    // The MAPINFO of the add-on replaces the one in the IWAD.
    profile(config).files = {{.file = deh.string()}, {.file = patch.string()}};

    EXPECT_EQ(Arguments::maps(config), (Strings{"MAP04"}));

    profile(config).files.back().enabled = false;

    EXPECT_EQ(Arguments::maps(config), (Strings{"MAP01", "MAP02", "MAP03"}));

    config.engines.front().file = "/games/chocolate-heretic";
    config.iwads.front().file = episodic().string();

    EXPECT_EQ(Arguments::maps(config), (Strings{"E1M1", "E2M1", "E2M3"}));
}

TEST_F(ArgumentsOf, AHexenPickOutsideTheListIsHandedNoWarp) {
    for (const char *file : {"chocolate-hexen", "crispy-hexen"}) {
        Config config = on(file);

        config.iwads.front().file = hexen().string();

        for (const char *map : {"MAP07", "E1M1", "MAP"}) {
            profile(config).warp = map;

            EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", hexen().string()})) << file << ' ' << map;
        }

        // A switch to an IWAD without MAPINFO leaves a stored pick out.
        profile(config).warp = "MAP02";
        config.iwads.front().file = iwad();

        EXPECT_TRUE(Arguments::maps(config).empty()) << file;
        EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad()})) << file;

        // The pick stays stored, so another port still starts on it.
        config.engines.front().file = "/games/chocolate-doom";

        EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "02"})) << file;
    }
}

TEST_F(ArgumentsOf, OnlyAPortWithWarpOrMapTakesAMap) {
    for (const char *file : {
                 "gzdoom",
                 "chocolate-heretic",
                 "chocolate-hexen",
                 "chocolate-strife",
                 "crispy-heretic",
                 "crispy-hexen",
                 "crispy-strife",
         }) {
        EXPECT_TRUE(Arguments::takesMap(Dialect::of(on(file)))) << file;
    }

    Dialect::Traits without = Dialect::of(on("gzdoom"));

    without.features &= ~(Dialect::Feature::warp | Dialect::Feature::map);

    EXPECT_FALSE(Arguments::takesMap(without));
}

TEST_F(ArgumentsOf, TheStartedMapIsThePickTheLineSends) {
    Config config = on("gzdoom");

    EXPECT_EQ(notesOf(config).startedMap, "");

    profile(config).warp = "MAP02";

    EXPECT_EQ(notesOf(config).startedMap, "MAP02");

    // Without a game Chocolate Doom gets no -warp numbers and reads no map name.
    config.engines.front().file = "/games/chocolate-doom";
    profile(config).iwad.clear();

    EXPECT_FALSE(has(Arguments::of(config), "MAP02"));
    EXPECT_EQ(notesOf(config).startedMap, "");

    for (const char *file : {"chocolate-hexen", "crispy-hexen"}) {
        config = on(file);
        config.iwads.front().file = hexen().string();
        profile(config).warp = "MAP02";

        EXPECT_EQ(notesOf(config).startedMap, "MAP02") << file;

        profile(config).warp = "MAP07";

        EXPECT_EQ(notesOf(config).startedMap, "") << file;
    }
}

TEST_F(ArgumentsOf, TheStartedMapFindsRelativeFilesBesideThePort) {
    const fs::path port = tests::Sandbox::scratch("arguments-started-map");

    launch::withMapInfo(port / "beside.wad", "PWAD", {"MAP04"}, "map 4 \"Beside\" warptrans 9\n");

    Config config = on("chocolate-hexen");

    config.engines.front().file = (port / "chocolate-hexen").string();
    config.iwads.front().file = hexen().string();
    profile(config).warp = "MAP04";
    profile(config).files = {{.file = "beside.wad"}};

    EXPECT_EQ(notesOf(config).startedMap, "MAP04");
    EXPECT_EQ(Arguments::maps(config), (Strings{"MAP04"}));
    EXPECT_TRUE(contains(Arguments::of(config, port), {"-warp", "9"}));
}

TEST_F(ArgumentsOf, HexenWithNoGameNamedReadsOnlyTheAddOns) {
    const fs::path scratch = tests::Sandbox::scratch("arguments-hexen-no-game");
    const fs::path addon = launch::withMapInfo(scratch / "addon.wad", "PWAD", {"MAP04"}, "map 4 \"Added\"\n");

    for (const char *file : {"chocolate-hexen", "crispy-hexen"}) {
        Config config = on(file);

        profile(config).iwad.clear();
        profile(config).warp = "MAP04";

        EXPECT_TRUE(Arguments::maps(config).empty()) << file;
        EXPECT_FALSE(has(Arguments::of(config), "-warp")) << file;

        profile(config).files = {{.file = addon.string()}};

        EXPECT_EQ(Arguments::maps(config), (Strings{"MAP04"})) << file;
        EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "4"})) << file;
        EXPECT_FALSE(has(Arguments::of(config), "-iwad")) << file;
    }
}

TEST_F(ArgumentsOf, AFileTypedOnTheLineCarriesTheLastHexenMapInfo) {
    const fs::path scratch = tests::Sandbox::scratch("arguments-hexen-typed");
    const fs::path typed =
            launch::withMapInfo(scratch / "typed.wad", "PWAD", {"MAP04"}, "map 4 \"Typed\" warptrans 9\n");

    for (const char *file : {"chocolate-hexen", "crispy-hexen"}) {
        Config config = on(file);

        config.iwads.front().file = hexen().string();
        profile(config).warp = "MAP04";
        profile(config).extra = "-file " + typed.string();

        EXPECT_EQ(Arguments::maps(config), (Strings{"MAP04"})) << file;
        EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "9"})) << file;
        EXPECT_EQ(notesOf(config).startedMap, "MAP04") << file;

        profile(config).extra.clear();
        config.general.alwaysAdd = "-skill 2 -FILE " + typed.string() + " -nomusic";

        EXPECT_EQ(Arguments::maps(config), (Strings{"MAP04"})) << file;
        EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "9"})) << file;

        // The words of Extra follow those of Always add, so they run on in the same group.
        config.general.alwaysAdd = "-merge";
        profile(config).extra = typed.string();

        EXPECT_EQ(Arguments::maps(config), (Strings{"MAP04"})) << file;
    }
}

// The port finds a bare typed name in the IWAD folder too, as the launch hands it that folder as DOOMWADDIR.
TEST_F(ArgumentsOf, ATypedHexenFileIsFoundBesideTheGame) {
    const fs::path typed = launch::withMapInfo(
            hexen().parent_path() / "beside.wad", "PWAD", {"MAP04"}, "map 4 \"Beside\" warptrans 9\n");

    Config config = on("chocolate-hexen");

    config.iwads.front().file = hexen().string();
    profile(config).warp = "MAP04";
    profile(config).extra = "-file " + typed.filename().string();

    EXPECT_EQ(Arguments::maps(config), (Strings{"MAP04"}));
    EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "9"}));

    fs::remove(typed);
}

TEST_F(ArgumentsOf, TheMapsKeyTellsTheHexenPortsApart) {
    Config chocolate = on("chocolate-hexen");
    Config crispy = on("crispy-hexen");

    for (Config *config : {&chocolate, &crispy}) {
        config->iwads.front().file = hexen().string();
        profile(*config).extra = "-file typed.wad";
    }

    EXPECT_NE(Arguments::mapsKey(chocolate), Arguments::mapsKey(crispy)) << "one merges the add-ons, one files them";
}

// The game adds a skill, then the add-on replaces Nightmare and adds one with a picture only, and three past the
// nine the port can start.
TEST_F(ArgumentsOf, AZdoomPortOffersTheSkillsOfTheFilesInLoadOrder) {
    const fs::path scratch = tests::Sandbox::scratch("arguments-skills");
    const fs::path game = launch::filled(scratch / "heretic.wad",
                                         "IWAD",
                                         {
                                                 {.name = "E1M1", .bytes = {}},
                                                 {.name = "MUS_E1M1", .bytes = {}},
                                                 {.name = "ZMAPINFO", .bytes = R"(skill extra { Name = "Extra" })"},
                                         });
    const fs::path addon = launch::filled(
            scratch / "addon.wad",
            "PWAD",
            {
                    {
                            .name = "MAPINFO",
                            .bytes = R"(skill Nightmare { Name = "Hell" } skill more { PicName = "M_MORE" })"
                                     " skill a {} skill b {} skill c {}",
                    },
            });

    Config gzdoom = on("gzdoom");
    Config chocolate = on("chocolate-heretic");

    for (Config *config : {&gzdoom, &chocolate}) {
        config->iwads.front().file = game.string();
        profile(*config).files.push_back({.file = addon.string(), .enabled = true, .gone = false, .group = 0});
    }

    const Strings heretic = {
            "Thou needeth a Wet-Nurse",
            "Yellowbellies-R-Us",
            "Bringest Them Oneth",
            "Thou art a Smite-Meister",
            "Black Plague Possesses Thee",
    };

    EXPECT_EQ(Arguments::skills(gzdoom),
              (Strings{heretic[0], heretic[1], heretic[2], heretic[3], "Hell", "Extra", "more", "a", "b"}));
    EXPECT_EQ(Arguments::skills(chocolate), heretic);
    EXPECT_NE(Arguments::mapsKey(on("gzdoom")), Arguments::mapsKey(on("chocolate-doom")));

    profile(gzdoom).files.front().enabled = false;

    EXPECT_EQ(Arguments::skills(gzdoom).back(), "Extra");
}

// Chocolate Hexen merges the add-ons, which loads them ahead of the -file group. Crispy Hexen hands them over in the
// first -file group, and the port reads no later one.
TEST_F(ArgumentsOf, OnlyTheFirstGroupOfEachSwitchLoads) {
    const fs::path scratch = tests::Sandbox::scratch("arguments-hexen-groups");
    const fs::path addon = launch::withMapInfo(scratch / "addon.wad", "PWAD", {"MAP04"}, "map 4 \"Added\"\n");
    const fs::path typed = launch::withMapInfo(scratch / "typed.wad", "PWAD", {"MAP05"}, "map 5 \"Typed\"\n");

    for (const auto &[file, merged, filed] :
         {std::tuple("chocolate-hexen", "MAP04", "MAP05"), std::tuple("crispy-hexen", "MAP04", "MAP04")}) {
        Config config = on(file);

        config.iwads.front().file = hexen().string();
        profile(config).files = {{.file = addon.string()}};
        profile(config).extra = "-merge " + typed.string();

        EXPECT_EQ(Arguments::maps(config), (Strings{merged})) << file;

        profile(config).extra = "-file " + typed.string();

        EXPECT_EQ(Arguments::maps(config), (Strings{filed})) << file;
    }
}

TEST_F(ArgumentsOf, AHexenAddOnNamedMapInfoIsTheLastMapInfo) {
    const fs::path scratch = tests::Sandbox::scratch("arguments-hexen-lump");
    const fs::path text = scratch / "MAPINFO.txt";
    const fs::path inside = launch::withMapInfo(scratch / "patch.dat", "PWAD", {"MAP04"}, "map 4 \"Inside\"\n");

    launch::write(text, "map 2 \"Only\" warptrans 7\n");

    Config config = on("chocolate-hexen");

    config.iwads.front().file = hexen().string();
    profile(config).warp = "MAP02";
    profile(config).files = {{.file = text.string()}};

    EXPECT_EQ(Arguments::maps(config), (Strings{"MAP02"}));
    EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "7"}));

    // Any other file that does not end in wad is one lump named after it, so the WAD inside goes unread.
    profile(config).files = {{.file = inside.string()}};

    EXPECT_EQ(Arguments::maps(config), (Strings{"MAP01", "MAP02", "MAP03"}));
}
