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

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "ArgumentsTest.h"
#include "core/launch/Arguments.h"
#include "core/launch/Command.h"
#include "core/launch/KnownPorts.h"
#include "core/launch/Storage.h"
#include "support/Sandbox.h"

using namespace launch;

TEST_F(ArgumentsOf, HereticAndStrifePatchesGoToDehOnTheirOwnPort) {
    for (const auto &[port, patch] :
         {std::pair{"crispy-heretic", "/mods/a.hhe"}, std::pair{"crispy-strife", "/mods/b.SEH"}}) {
        Config config = on(port);

        files(config, {"/mods/a.hhe", "/mods/b.SEH", "/mods/c.deh"});

        EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-deh", patch})) << port;
    }
}

TEST_F(ArgumentsOf, AddOnsThePortDoesNotLoadAreLeftOut) {
    const std::string folder = tests::Sandbox::scratch("arguments-unsupported").string();
    Config config = on("crispy-doom");

    files(config, {"/mods/a.wad", "/mods/b.pk3", "/mods/c.7z", folder, "/mods/readme"});
    Storage::markGoneAddons(profile(config));

    for (FileEntry &entry : profile(config).files) {
        entry.gone = false;
    }

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-file", "/mods/a.wad", "/mods/readme"}));

    config.engines.front().file = "/games/gzdoom";

    EXPECT_EQ(Arguments::of(config),
              (Strings{"-iwad", iwad(), "-file", "/mods/a.wad", "/mods/b.pk3", "/mods/c.7z", folder, "/mods/readme"}));
}

namespace {

struct Patched {
    std::string headed;
    std::string bare;
    std::string bareBex;
};

// One patch with the DeHackEd header in CRLF lines, and two without.
Patched patched() {
    const fs::path folder = tests::Sandbox::scratch("arguments-patch-header");

    launch::write(folder / "headed.deh", "Patch File for DeHackEd v3.0\r\nDoom version = 21\r\n");
    launch::write(folder / "bare.deh", "Thing 1 (Player)\nHit points = 200\n");
    launch::write(folder / "bare.bex", "[STRINGS]\nGOTARMOR = Armor!\n");

    return {
            .headed = (folder / "headed.deh").string(),
            .bare = (folder / "bare.deh").string(),
            .bareBex = (folder / "bare.bex").string(),
    };
}

}

// Chocolate and Crispy before 3.0 quit on a patch whose first line is no header of the game.
TEST_F(ArgumentsOf, APatchWithoutTheHeaderIsLeftOutWhereThePortQuitsOnIt) {
    const Patched patches = patched();
    const auto line = [&patches](const char *port, const char *version) {
        Config config = on(port);

        config.engines.front().version = version;
        files(config, {patches.bare, patches.headed, patches.bareBex});

        return Arguments::of(config);
    };

    EXPECT_EQ(line("chocolate-doom", ""), (Strings{"-iwad", iwad(), "-deh", patches.headed}));
    EXPECT_EQ(line("chocolate-doom", "2.0.0"), (Strings{"-iwad", iwad(), "-deh", patches.headed}));
    EXPECT_EQ(line("crispy-doom", "2.3"), (Strings{"-iwad", iwad(), "-deh", patches.headed}));
    EXPECT_EQ(line("crispy-doom", "1.0"), (Strings{"-iwad", iwad(), "-deh", patches.headed}));

    for (const char *version : {"", "3.0", "5.12.0"}) {
        EXPECT_EQ(line("crispy-doom", version),
                  (Strings{"-iwad", iwad(), "-deh", patches.bare, patches.headed, patches.bareBex}))
                << version;
    }

    EXPECT_EQ(line("gzdoom", ""), (Strings{"-iwad", iwad(), "-deh", patches.bare, patches.headed, patches.bareBex}));
}

TEST_F(ArgumentsOf, OnlyAHeaderOfItsOwnGameKeepsAPatchOnChocolate) {
    const fs::path folder = tests::Sandbox::scratch("arguments-patch-game");
    const std::string heretic = (folder / "heretic.hhe").string();
    const std::string strife = (folder / "strife.seh").string();
    const std::string doom = (folder / "doom.deh").string();

    launch::write(heretic, "Patch File for HHE v1.0\nThing 1\n");
    launch::write(strife, "Patch File for SeHackEd v0.4\nThing 1\n");
    launch::write(doom, "Patch File for DeHackEd v2.3\nThing 1\n");

    const auto line = [&](const char *port) {
        Config config = on(port);

        files(config, {heretic, strife, doom});

        return Arguments::of(config);
    };

    EXPECT_EQ(line("chocolate-heretic"), (Strings{"-iwad", iwad(), "-deh", heretic}));
    EXPECT_EQ(line("chocolate-strife"), (Strings{"-iwad", iwad(), "-deh", strife}));
    EXPECT_EQ(line("chocolate-doom"), (Strings{"-iwad", iwad(), "-deh", doom}));
    EXPECT_EQ(line("crispy-heretic"), (Strings{"-iwad", iwad(), "-deh", heretic}));
}

// The port drops a CR only before a line feed, and a first line without a line feed still counts.
TEST_F(ArgumentsOf, TheHeaderIsReadAsThePortReadsTheFirstLine) {
    const fs::path folder = tests::Sandbox::scratch("arguments-patch-line");
    const auto kept = [&folder](const char *name, const std::string_view bytes) {
        const fs::path patch = folder / name;

        launch::write(patch, bytes);

        Config config = on("chocolate-doom");

        files(config, {patch.string()});

        return has(Arguments::of(config), patch.string());
    };

    EXPECT_TRUE(kept("crlf.deh", "Patch File for DeHackEd v3.0\r\nThing 1\r\n"));
    EXPECT_TRUE(kept("lf.deh", "Patch File for DeHackEd v2.3\nThing 1\n"));
    EXPECT_TRUE(kept("alone.deh", "Patch File for DeHackEd v3.0"));
    EXPECT_FALSE(kept("cr.deh", "Patch File for DeHackEd v3.0\r"));
    EXPECT_FALSE(kept("spaced.deh", "Patch File for DeHackEd v3.0 \n"));
    EXPECT_FALSE(kept("indented.deh", " Patch File for DeHackEd v3.0\n"));
    EXPECT_FALSE(kept("empty.deh", ""));
    EXPECT_FALSE(kept("lower.deh", "patch file for dehacked v3.0\n"));
    EXPECT_FALSE(kept("bom.deh", "\xEF\xBB\xBFPatch File for DeHackEd v3.0\nThing 1\n"));
    EXPECT_FALSE(kept("blank.deh", "\nPatch File for DeHackEd v3.0\nThing 1\n"));
    EXPECT_FALSE(kept("long.deh", "Patch File for DeHackEd v3.0" + std::string(100, ' ') + "\n"));

    // The port skips a NUL, and the cap counts it, so a line padded past the cap matches nothing.
    EXPECT_TRUE(kept("nul.deh", std::string("Patch File for\0 DeHackEd v3.0\n", 30)));
    EXPECT_FALSE(kept("padded.deh", "Patch File for DeHackEd v3.0" + std::string(100, '\0') + "\n"));
    EXPECT_FALSE(kept("nuls.deh", std::string(std::size_t{1} << 20U, '\0')));
}

// A patch written again is read again.
TEST_F(ArgumentsOf, ThePatchHeaderIsReadAgainWhenTheFileChanges) {
    const fs::path patch = tests::Sandbox::scratch("arguments-patch-rewritten") / "changing.deh";
    Config config = on("chocolate-doom");

    files(config, {patch.string()});

    launch::write(patch, "Thing 1 (Player)\n");

    EXPECT_FALSE(has(Arguments::of(config), patch.string()));

    launch::write(patch, "Patch File for DeHackEd v3.0\nThing 1 (Player)\n");

    EXPECT_TRUE(has(Arguments::of(config), patch.string()));

    launch::write(patch, "Thing 2 (Trooper)\n");

    EXPECT_FALSE(has(Arguments::of(config), patch.string()));
}

TEST_F(ArgumentsOf, APatchThatCannotBeReadIsLeftToThePort) {
    Config config = on("chocolate-doom");

    files(config, {"/mods/nowhere.deh"});

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-deh", "/mods/nowhere.deh"}));
    EXPECT_TRUE(notesOf(config).patchWarning.empty());
}

TEST_F(ArgumentsOf, ThePatchWarningNamesEachPatchLeftOutAndSaysWhy) {
    const Patched patches = patched();
    Config config = on("chocolate-doom");

    files(config, {patches.bare, patches.headed});

    EXPECT_EQ(notesOf(config).patchWarning,
              "bare.deh is left out of the launch. The port quits on a patch unless its first line is Patch File for "
              "DeHackEd v2.3 or v3.0.");

    files(config, {patches.bareBex});

    EXPECT_EQ(notesOf(config).patchWarning,
              "bare.deh and bare.bex are left out of the launch. The port quits on a patch unless its first line is "
              "Patch File for DeHackEd v2.3 or v3.0.");

    Config heretic = on("chocolate-heretic");

    const std::string foreign = (tests::Sandbox::scratch("arguments-foreign") / "headed.hhe").string();

    launch::write(foreign, "Patch File for DeHackEd v3.0\n");
    files(heretic, {foreign});

    EXPECT_EQ(notesOf(heretic).patchWarning,
              "headed.hhe is left out of the launch. The port quits on a patch unless its first line is Patch File "
              "for HHE v1.0 or v1.1.");

    profile(config).files.back().enabled = false;

    EXPECT_EQ(notesOf(config).patchWarning,
              "bare.deh is left out of the launch. The port quits on a patch unless its first line is Patch File for "
              "DeHackEd v2.3 or v3.0.");

    Config crispy = on("crispy-doom");

    files(crispy, {patches.bare});

    EXPECT_TRUE(notesOf(crispy).patchWarning.empty());

    crispy.engines.front().version = "2.3";

    EXPECT_FALSE(notesOf(crispy).patchWarning.empty());

    // A typed command loads what it names.
    profile(config).set(Switch::customCommand, true);
    profile(config).command = "{source_port} -iwad {game}";

    EXPECT_FALSE(notesOf(config).patchWarning.empty());
    EXPECT_TRUE(Command::shown(config).notes.patchWarning.empty());
}

TEST_F(ArgumentsOf, OnlyEnabledFilesAreLoaded) {
    Config config = on("gzdoom");

    profile(config).files = {
            {.file = "/mods/a.wad"},
            {.file = "/mods/b.wad", .enabled = false},
            {.file = "/mods/c.pk3"},
    };

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-file", "/mods/a.wad", "/mods/c.pk3"}));
}

TEST_F(ArgumentsOf, AMissingFileIsPassedAsWritten) {
    Config config = on("gzdoom");

    files(config, {"nowhere.wad"});

    EXPECT_TRUE(contains(Arguments::of(config, tests::Sandbox::scratch("arguments-port")), {"-file", "nowhere.wad"}));
}

TEST_F(ArgumentsOf, AnAddOnMarkedGoneIsLeftOffWhateverItsKind) {
    Config config = on("gzdoom");

    files(config, {"/mods/a.wad", "/mods/b.pk3", "/mods/c.deh", "/mods/d.bex", "/mods/e.cfg", "/mods/f.lmp"});

    for (FileEntry &entry : profile(config).files) {
        entry.gone = true;
    }

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad()}));
}

TEST_F(ArgumentsOf, AnAddOnBesideOneMarkedGoneStays) {
    Config config = on("gzdoom");

    files(config, {"/mods/a.wad", "/mods/b.wad", "/mods/c.deh", "/mods/d.deh"});
    profile(config).files[0].gone = true;
    profile(config).files[2].gone = true;

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-file", "/mods/b.wad", "-deh", "/mods/d.deh"}));
}

TEST_F(ArgumentsOf, OnlyTheAddOnsFoundGoneAreLeftOff) {
    const fs::path folder = tests::Sandbox::scratch("arguments-gone");
    const fs::path kept = folder / "kept.wad";

    launch::write(kept, "PWAD");

    Config config = on("gzdoom");

    files(config, {kept.string(), (folder / "gone.wad").string(), "nowhere.wad"});
    Storage::markGoneAddons(profile(config));

    EXPECT_EQ(Arguments::of(config, tests::Sandbox::scratch("arguments-port")),
              (Strings{"-iwad", iwad(), "-file", kept.string(), "nowhere.wad"}));
}

TEST_F(ArgumentsOf, ARelativeFileBesideThePortIsMadeWhole) {
    const fs::path port = tests::Sandbox::scratch("arguments-beside");

    launch::write(port / "mod.wad", "PWAD");

    Config config = on("gzdoom");

    files(config, {"mod.wad"});

    EXPECT_TRUE(contains(Arguments::of(config, port), {"-file", (port / "mod.wad").string()}));
}

TEST_F(ArgumentsOf, ARelativeGameBesideThePortIsMadeWhole) {
    const fs::path port = tests::Sandbox::scratch("arguments-game");

    launch::write(port / "freedoom.wad", "IWAD");

    Config config = on("gzdoom");

    config.iwads.front().file = "freedoom.wad";

    EXPECT_EQ(Arguments::of(config, port), (Strings{"-iwad", (port / "freedoom.wad").string()}));
}

// A ZDoom port reads the format of a patch from the content. ZDoom before 2.4 drops every -bex after a -deh.
TEST_F(ArgumentsOf, ZdoomPortsTakeEveryPatchBehindOneDehInListOrder) {
    const auto line = [](const char *port, const char *version, const Strings &patches) {
        Config config = on(port);

        config.engines.front().version = version;
        files(config, patches);

        return Arguments::of(config);
    };

    for (const char *port : {"gzdoom", "uzdoom", "lzdoom", "zdoom", "zandronum", "skulltag"}) {
        EXPECT_EQ(line(port, "", {"/mods/a.bex", "/mods/b.deh"}),
                  (Strings{"-iwad", iwad(), "-deh", "/mods/a.bex", "/mods/b.deh"}))
                << port;
        EXPECT_EQ(line(port, "", {"/mods/a.deh", "/mods/b.bex", "/mods/c.deh"}),
                  (Strings{"-iwad", iwad(), "-deh", "/mods/a.deh", "/mods/b.bex", "/mods/c.deh"}))
                << port;
    }

    EXPECT_EQ(line("zdoom", "2.1.0", {"/mods/a.deh", "/mods/b.bex"}),
              (Strings{"-iwad", iwad(), "-deh", "/mods/a.deh", "/mods/b.bex"}));
}

TEST_F(ArgumentsOf, EachPatchSwitchAppearsOnceWithEveryFileBehindIt) {
    Config config = on("gzdoom");

    files(config, {"/mods/one.deh", "/mods/two.deh"});

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-deh", "/mods/one.deh", "/mods/two.deh"}));
}

TEST_F(ArgumentsOf, APortThatReadsBexThroughDehHasOneSwitchForBoth) {
    Config config = on("prboom-plus");

    files(config, {"/mods/b.deh", "/mods/a.bex"});

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-deh", "/mods/b.deh", "/mods/a.bex"}));
}

TEST_F(ArgumentsOf, EternityReadsEveryPatchBehindOneDeh) {
    const auto line = [](const Strings &patches) {
        Config config = on("eternity");

        files(config, patches);

        return Arguments::of(config);
    };

    EXPECT_EQ(line({"/mods/a.bex", "/mods/b.deh"}), (Strings{"-iwad", iwad(), "-deh", "/mods/a.bex", "/mods/b.deh"}));
    EXPECT_EQ(line({"/mods/b.deh", "/mods/a.bex"}), (Strings{"-iwad", iwad(), "-deh", "/mods/b.deh", "/mods/a.bex"}));
    EXPECT_EQ(line({"/mods/a.deh", "/mods/b.bex", "/mods/c.deh"}),
              (Strings{"-iwad", iwad(), "-deh", "/mods/a.deh", "/mods/b.bex", "/mods/c.deh"}));
    EXPECT_EQ(line({"/mods/a.bex", "/mods/b.bex"}), (Strings{"-iwad", iwad(), "-deh", "/mods/a.bex", "/mods/b.bex"}));
}

TEST_F(ArgumentsOf, APortWithOneSwitchForBothKindsAppliesThePatchesInListOrder) {
    for (const char *port :
         {"prboom-plus", "dsda-doom", "woof", "nugget-doom", "cherry-doom", "chocolate-doom", "crispy-doom"}) {
        Config config = on(port);

        files(config, {"/mods/a.deh", "/mods/b.bex", "/mods/c.deh"});

        EXPECT_EQ(Arguments::of(config),
                  (Strings{"-iwad", iwad(), "-deh", "/mods/a.deh", "/mods/b.bex", "/mods/c.deh"}))
                << port;
    }
}

TEST_F(ArgumentsOf, DoomLegacyPatchesWithDehacked) {
    Config config = on("doomlegacy");

    files(config, {"/mods/a.deh"});

    EXPECT_EQ(Arguments::of(config), (Strings{"-dehacked", "/mods/a.deh"}));

    files(config, {"/mods/b.bex", "/mods/c.deh"});

    EXPECT_EQ(Arguments::of(config), (Strings{"-dehacked", "/mods/a.deh", "/mods/b.bex", "/mods/c.deh"}));
}

TEST_F(ArgumentsOf, APortThatTakesNoPatchIsHandedNone) {
    Config config = on("doom2");

    files(config, {"/mods/a.deh", "/mods/b.bex", "/mods/c.wad"});

    EXPECT_EQ(Arguments::of(config), (Strings{"-file", "/mods/c.wad"}));
}

TEST_F(ArgumentsOf, PatchExtensionsAreReadWithoutCase) {
    Config config = on("gzdoom");

    files(config, {"/mods/A.DEH"});

    EXPECT_TRUE(contains(Arguments::of(config), {"-deh", "/mods/A.DEH"}));
}

TEST_F(ArgumentsOf, AConfigFileIsExecutedOnAZdoomPort) {
    Config config = on("gzdoom");

    files(config, {"/mods/binds.cfg", "/mods/keys.cfg"});

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "+exec", "/mods/binds.cfg", "+exec", "/mods/keys.cfg"}));
}

TEST_F(ArgumentsOf, AConfigFileIsDroppedOnAPortWithoutExec) {
    Config config = on("dsda-doom");

    files(config, {"/mods/binds.cfg"});

    EXPECT_FALSE(has(Arguments::of(config), "/mods/binds.cfg"));
}

TEST_F(ArgumentsOf, FilesComeInTheirOwnOrderOfKinds) {
    Config config = on("gzdoom");

    files(config, {"/mods/run.lmp", "/mods/binds.cfg", "/mods/a.deh", "/mods/b.wad"});

    EXPECT_EQ(Arguments::of(config),
              (Strings{"-iwad",
                       iwad(),
                       "-file",
                       "/mods/b.wad",
                       "-deh",
                       "/mods/a.deh",
                       "+exec",
                       "/mods/binds.cfg",
                       "-playdemo",
                       "/mods/run.lmp"}));
}

TEST_F(ArgumentsOf, ChocolateMergesItsAddOns) {
    Config config = on("chocolate-doom");

    files(config, {"/mods/a.wad", "/mods/b.wad", "/mods/c.deh"});

    EXPECT_EQ(Arguments::of(config),
              (Strings{"-iwad", iwad(), "-merge", "/mods/a.wad", "/mods/b.wad", "-deh", "/mods/c.deh"}));
}

TEST_F(ArgumentsOf, CrispyLoadsItsAddOnsWithFile) {
    Config config = on("crispy-doom");

    files(config, {"/mods/a.wad", "/mods/b.wad"});

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-file", "/mods/a.wad", "/mods/b.wad"}));
}

TEST_F(ArgumentsOf, ChocolatePickedForAnUnknownNameMerges) {
    Config config = on("mystery-engine");

    config.engines.front().port = Port::Port::chocolate;
    files(config, {"/mods/a.wad"});

    EXPECT_TRUE(contains(Arguments::of(config), {"-merge", "/mods/a.wad"}));
}

// Helion reads only the first value after -deh and folds a second -deh into the first.
TEST_F(ArgumentsOf, HelionIsHandedOnlyThePatchItLoads) {
    Config config = on("helion");

    files(config, {"/mods/a.wad", "/mods/b.deh", "/mods/c.bex"});

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-file", "/mods/a.wad", "-deh", "/mods/b.deh"}));

    profile(config).files.clear();
    files(config, {"/mods/b.deh", "/mods/c.deh", "/mods/d.deh"});

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-deh", "/mods/b.deh"}));

    profile(config).files.clear();
    files(config, {"/mods/c.bex", "/mods/e.bex"});

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-deh", "/mods/c.bex"}));

    profile(config).files.clear();
    files(config, {"/mods/a.deh", "/mods/b.bex", "/mods/c.deh"});

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-deh", "/mods/a.deh"}));

    profile(config).files.clear();
    files(config, {"/mods/b.bex", "/mods/a.deh", "/mods/c.bex"});

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-deh", "/mods/b.bex"}));

    profile(config).files.clear();
    files(config, {"/mods/a.bex", "/mods/b.hhe", "/mods/c.bex"});
    profile(config).files.front().enabled = false;

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-deh", "/mods/c.bex"}));
}

TEST_F(ArgumentsOf, APortThatReadsEveryPatchIsHandedThemAll) {
    Config config = on("dsda-doom");

    files(config, {"/mods/b.deh", "/mods/c.deh"});

    EXPECT_TRUE(contains(Arguments::of(config), {"-deh", "/mods/b.deh", "/mods/c.deh"}));
}

TEST_F(ArgumentsOf, HexenIsHandedNoPatches) {
    for (const auto &[file, pwads] : {std::pair{"chocolate-hexen", "-merge"}, std::pair{"crispy-hexen", "-file"}}) {
        Config config = on(file);

        files(config, {"/mods/a.deh", "/mods/b.bex", "/mods/c.wad"});

        EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), pwads, "/mods/c.wad"})) << file;
    }
}
