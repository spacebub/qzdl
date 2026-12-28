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
#include <string_view>

#include <gtest/gtest.h>

#include "Same.h"
#include "core/config/Import.h"
#include "core/config/NetTexts.h"
#include "core/util/Ini.h"
#include "support/Corpus.h"
#include "support/Fixtures.h"
#include "support/Sandbox.h"

namespace {

namespace fs = std::filesystem;

constexpr int CORPUS_ENTRIES = 12;

Ini::Section sectionOf(const std::string_view text) {
    const fs::path path = tests::Sandbox::scratch("import-section") / "s.ini";

    same::spill(path, "[zdl.save]\n" + std::string(text));

    Ini ini;

    EXPECT_TRUE(ini.read(path));

    return *ini.section("zdl.save");
}

// What a .zdl holds: the profile less its id, config, launch command and DOS options.
Profile carried() {
    Profile made;

    made.name = "Sunlust \"final\" \xC3\xA9"
                "dition";
    made.iwad = "Doom II";
    made.engine = "GZDoom";
    made.files = {
            {.file = R"(C:\Games\Doom\sunlust.wad)", .enabled = true},
            {.file = "/home/user/mods/a b.pk3", .enabled = false},
            {.file = "/m/c.wad", .enabled = true},
    };
    made.skill = 4;
    made.monsters = 2;
    made.warp = "MAP29";
    made.extra = "-fast +set sv_cheats 1";
    made.set(Switch::dialogOpen, true);
    made.set(Switch::replayOpen, false);
    made.set(Switch::saveOpen, true);
    made.multiplayer = {
            .gameType = GameType::Deathmatch,
            .extratic = true,
            .listed = true,
            .players = 4,
            .netmode = 1,
            .dup = 2,
            .team = 1,
            .host = "10.0.0.7",
            .port = "5030",
            .savegame = "net.zds",
            .playerName = "Doomguy",
            .playerColor = "#ff8000",
    };
    made.multiplayer.weapons = Weapons::Buckshot;
    made.multiplayer.maxPlayers = 6;
    made.multiplayer.unlisted = true;
    made.multiplayer.noBroadcast = true;
    made.multiplayer.upnp = true;
    made.multiplayer.noVerification = true;

    for (const NetTexts::Text &text : NetTexts::ALL) {
        made.multiplayer.setText(text.feature, std::string("typed ") + text.key);
    }

    made.replay = {
            .mode = ReplayMode::Continue,
            .playback = Playback::Timed,
            .longtics = true,
            .soloNet = true,
            .file = "run.lmp",
            .source = "earlier.lmp",
    };
    made.save = {.enabled = true, .file = "save3.zds"};
    made.set(Switch::captureOutput, true);
    made.set(Switch::sharedConfig, true);
    made.setOption(Dialect::Feature::levelstat, true);
    made.setOption(Dialect::Feature::pistolStart, true);
    made.setOption(Dialect::Feature::cheats, true);
    made.complevel = 9;
    made.setFlag(Flags::Word::dmflags, "1024");
    made.setFlag(Flags::Word::compatflags2, "8");
    made.setOption(Dialect::Feature::coopSpawns, true);
    made.setNumber(Dialect::Feature::turbo, "150");
    made.set(Switch::gameplayOpen, true);
    made.setOption(Dialect::Feature::noAutoload, true);
    made.setOption(Dialect::Feature::nomusic, true);
    made.setOption(Dialect::Feature::nosfx, true);
    made.display = Display::Fullscreen;
    made.screenshots = Screenshots::Custom;
    made.screenshotFolder = "/shots";
    made.set(Switch::generalOpen, true);

    return made;
}

class ImportTest : public ::testing::Test {
protected:
    void SetUp() override {
        _dir = tests::Sandbox::scratch("import");

        std::error_code code;

        fs::remove_all(Config::profileFolder("x").parent_path(), code);
    }

    [[nodiscard]] fs::path at(const char *name) const { return _dir / name; }

    [[nodiscard]] const fs::path &folder() const { return _dir; }

    Config legacy(const std::string_view text) {
        const fs::path path = at("legacy.ini");

        same::spill(path, text);

        Config config;

        EXPECT_TRUE(Import::loadLegacyFile(path, config));

        return config;
    }

private:
    fs::path _dir;
};

}

TEST_F(ImportTest, TheCorpusIniBringsEveryGameAndPort) {
    Config config;

    ASSERT_TRUE(Import::loadLegacyFile(tests::Corpus::ini(), config));

    ASSERT_EQ(config.iwads.size(), static_cast<size_t>(CORPUS_ENTRIES));
    ASSERT_EQ(config.engines.size(), static_cast<size_t>(CORPUS_ENTRIES));
}

TEST_F(ImportTest, TheCorpusIniMatchesTheIniItWasReadFrom) {
    Config config;
    Ini ini;

    ASSERT_TRUE(Import::loadLegacyFile(tests::Corpus::ini(), config));
    ASSERT_TRUE(ini.read(tests::Corpus::ini()));

    const Ini::Section *iwads = ini.section("zdl.iwads");
    const Ini::Section *ports = ini.section("zdl.ports");

    ASSERT_NE(iwads, nullptr);
    ASSERT_NE(ports, nullptr);

    for (int at = 0; at < CORPUS_ENTRIES; ++at) {
        const std::string index = std::to_string(at);
        const auto slot = static_cast<size_t>(at);

        EXPECT_EQ(config.iwads[slot].name, iwads->get("i" + index + "n")) << at;
        EXPECT_EQ(config.iwads[slot].file, iwads->get("i" + index + "f")) << at;
        EXPECT_EQ(config.engines[slot].name, ports->get("p" + index + "n")) << at;
        EXPECT_EQ(config.engines[slot].file, ports->get("p" + index + "f")) << at;
    }
}

TEST_F(ImportTest, TheSaveSectionBecomesTheActiveImportedProfile) {
    Config config;

    ASSERT_TRUE(Import::loadLegacyFile(tests::Corpus::ini(), config));

    ASSERT_EQ(config.profiles.size(), 1U);
    EXPECT_EQ(config.profiles.front().name, "Imported");
    EXPECT_EQ(config.profiles.front().skill, 3);
    EXPECT_EQ(config.profiles.front().id.size(), 36U);
    EXPECT_EQ(config.activeProfileId, config.profiles.front().id);
    EXPECT_EQ(config.profiles.front().config, "imported.cfg");
}

TEST_F(ImportTest, EntriesAreOrderedByTheirNumberNotTheirSpelling) {
    const Config config = legacy("[zdl.iwads]\ni10n=Ten\ni10f=/g/10.wad\ni2n=Two\ni2f=/g/2.wad\n"
                                 "i1f=/g/1.wad\ni1n=One\n");

    ASSERT_EQ(config.iwads.size(), 3U);
    EXPECT_EQ(config.iwads[0].name, "One");
    EXPECT_EQ(config.iwads[1].name, "Two");
    EXPECT_EQ(config.iwads[2].name, "Ten");
}

TEST_F(ImportTest, AnEntryWithoutAFileIsDropped) {
    const Config config = legacy("[zdl.ports]\np0n=Nameless file\np1f=/p/gzdoom\n");

    ASSERT_EQ(config.engines.size(), 1U);
    EXPECT_EQ(config.engines.front().file, "/p/gzdoom");
    EXPECT_TRUE(config.engines.front().name.empty());
}

TEST_F(ImportTest, EntryKeysAreReadWithoutCase) {
    const Config config = legacy("[ZDL.IWADS]\nI0N=Doom\nI0F=/g/doom.wad\n");

    ASSERT_EQ(config.iwads.size(), 1U);
    EXPECT_EQ(config.iwads.front().name, "Doom");
}

TEST_F(ImportTest, EntryKeysThatAreNotNumberedAreSkipped) {
    const Config config = legacy("[zdl.iwads]\nixn=X\nixf=/g/x.wad\ni0n=Doom\ni0f=/g/doom.wad\ni0q=odd\n");

    ASSERT_EQ(config.iwads.size(), 1U);
    EXPECT_EQ(config.iwads.front().file, "/g/doom.wad");
}

TEST_F(ImportTest, WindowsPathsAreKeptAsWritten) {
    const Config config = legacy("[zdl.iwads]\ni0n=Doom\ni0f=C:\\Games\\Doom\\DOOM2.WAD\n"
                                 "[zdl.save]\nfile0=D:\\mods\\sunlust.wad\n");

    EXPECT_EQ(config.iwads.front().file, "C:\\Games\\Doom\\DOOM2.WAD");
    EXPECT_EQ(config.profiles.front().files.front().file, "D:\\mods\\sunlust.wad");
}

TEST_F(ImportTest, GeneralSettingsAreRead) {
    const Config config = legacy("[zdl.general]\nalwaysadd=-nomusic\nautoclose=1\nzdllaunch=1\nshowpaths=0\n"
                                 "nouserconf=1\nisimported=1\nimportedfrom=/old/zdl.ini\nimportdate=2020-01-02\n"
                                 "lastDir=/l/g\nwadLastDir=/l/w\nsrcLastDir=/l/s\nsaveLastDir=/l/v\n"
                                 "zdlLastDir=/l/z\niniLastDir=/l/i\nwindowsize=800,600\nwindowpos=-10,20\n");
    const GeneralSettings &general = config.general;

    EXPECT_EQ(general.alwaysAdd, "-nomusic");
    EXPECT_TRUE(general.autoClose);
    EXPECT_TRUE(general.launchZdlImmediately);
    EXPECT_FALSE(general.showPaths);
    EXPECT_TRUE(general.noUserConf);
    EXPECT_TRUE(general.isImported);
    EXPECT_EQ(general.importedFrom, "/old/zdl.ini");
    EXPECT_EQ(general.importDate, "2020-01-02");
    EXPECT_EQ(general.lastDirs.general, "/l/g");
    EXPECT_EQ(general.lastDirs.wad, "/l/w");
    EXPECT_EQ(general.lastDirs.src, "/l/s");
    EXPECT_EQ(general.lastDirs.save, "/l/v");
    EXPECT_EQ(general.lastDirs.zdl, "/l/z");
    EXPECT_EQ(general.lastDirs.config, "/l/i");
    EXPECT_TRUE(general.window.hasSize);
    EXPECT_EQ(general.window.width, 800);
    EXPECT_EQ(general.window.height, 600);
    EXPECT_TRUE(general.window.hasPosition);
    EXPECT_EQ(general.window.x, -10);
    EXPECT_EQ(general.window.y, 20);
}

TEST_F(ImportTest, MissingGeneralSettingsTakeTheirDefaults) {
    const Config config = legacy("[zdl.iwads]\ni0n=Doom\ni0f=/g/doom.wad\n");

    EXPECT_TRUE(config.general.showPaths);
    EXPECT_FALSE(config.general.autoClose);
    EXPECT_FALSE(config.general.noUserConf);
    EXPECT_FALSE(config.general.window.hasSize);
    EXPECT_TRUE(config.general.alwaysAdd.empty());
}

TEST_F(ImportTest, OnlyAOneIsTrue) {
    const Config config = legacy("[zdl.general]\nautoclose=true\nshowpaths=yes\n");

    EXPECT_FALSE(config.general.autoClose);
    EXPECT_FALSE(config.general.showPaths);
}

TEST_F(ImportTest, AWindowPairThatIsNotTwoNumbersIsIgnored) {
    const Config config = legacy("[zdl.general]\nwindowsize=800x600\nwindowpos=a,b\n");

    EXPECT_FALSE(config.general.window.hasSize);
    EXPECT_FALSE(config.general.window.hasPosition);
}

TEST_F(ImportTest, NoSaveSectionMeansNoProfile) {
    const Config config = legacy("[zdl.general]\nalwaysadd=-x\n");

    EXPECT_TRUE(config.profiles.empty());
    EXPECT_TRUE(config.activeProfileId.empty());
}

TEST_F(ImportTest, ImportingReplacesWhatTheConfigHeld) {
    Config config = tests::Fixtures::shaped(4, 4, 4);

    same::spill(at("legacy.ini"), "[zdl.general]\nalwaysadd=-x\n");

    ASSERT_TRUE(Import::loadLegacyFile(at("legacy.ini"), config));

    EXPECT_TRUE(config.profiles.empty());
    EXPECT_TRUE(config.engines.empty());
    EXPECT_EQ(config.general.alwaysAdd, "-x");
}

TEST_F(ImportTest, AMissingFileFailsAndLeavesTheConfigAlone) {
    const Config made = tests::Fixtures::config(2, 1);
    Config config = made;

    EXPECT_FALSE(Import::loadLegacyFile(at("absent.ini"), config));

    same::config(config, made);
}

TEST_F(ImportTest, ASectionGivesEveryProfileSetting) {
    const Profile profile =
            Import::profileFromSection(sectionOf("iwad=Doom II\nport=GZDoom\nskill=4\nmonsters=2\nwarp=MAP29\n"
                                                 "extra=-fast\ndlgmode=open\ndemomode=OPEN\nsavemode=closed\n"
                                                 "gametype=2\nplayers=4\nextratic=1\nnetmode=1\ndup=2\n"
                                                 "host=10.0.0.7\nmp_port=5030\nfraglimit=20\ntimelimit=15\n"
                                                 "weapons=1\nmaxplayers=6\nunlisted=1\npassword=secret\n"
                                                 "dmflags=1024\ndmflags2=2048\nzacompatflags=x\n"
                                                 "savegame=net.zds\nlisted=1\ngameplaymode=open\n"
                                                 "demo=2\ndemofile=run.lmp\ndemoplay=2\ncomplevel=9\nlongtics=1\n"
                                                 "solonet=1\nlevelstat=1\nloadsave=1\nsavefile=s.zds\n"
                                                 "noautoload=1\nmusic=0\nsfx=0\ndisplay=2\n"));

    EXPECT_EQ(profile.iwad, "Doom II");
    EXPECT_EQ(profile.engine, "GZDoom");
    EXPECT_EQ(profile.skill, 4);
    EXPECT_EQ(profile.monsters, 2);
    EXPECT_EQ(profile.warp, "MAP29");
    EXPECT_EQ(profile.extra, "-fast");
    EXPECT_TRUE(profile.on(Switch::dialogOpen));
    EXPECT_TRUE(profile.on(Switch::replayOpen));
    EXPECT_FALSE(profile.on(Switch::saveOpen));

    MultiplayerSettings want{
            .gameType = GameType::Deathmatch,
            .extratic = true,
            .listed = true,
            .players = 4,
            .netmode = 1,
            .dup = 2,
            .host = "10.0.0.7",
            .port = "5030",
            .savegame = "net.zds",
    };

    want.weapons = Weapons::Instagib;
    want.maxPlayers = 6;
    want.unlisted = true;
    want.setText(Dialect::Feature::fragLimit, "20");
    want.setText(Dialect::Feature::timeLimit, "15");
    want.setText(Dialect::Feature::password, "secret");

    EXPECT_EQ(profile.multiplayer, want);
    EXPECT_EQ(profile.replay,
              (ReplaySettings{.mode = ReplayMode::Play,
                              .playback = Playback::Fast,
                              .longtics = true,
                              .soloNet = true,
                              .file = "run.lmp"}));
    EXPECT_EQ(profile.complevel, 9);
    EXPECT_EQ(profile.flag(Flags::Word::dmflags), "1024");
    EXPECT_EQ(profile.flag(Flags::Word::dmflags2), "2048");
    EXPECT_EQ(profile.flag(Flags::Word::zacompatflags), "x");
    EXPECT_TRUE(profile.on(Switch::gameplayOpen));
    EXPECT_TRUE(profile.optionOn(Dialect::Feature::levelstat));
    EXPECT_TRUE(profile.optionOn(Dialect::Feature::noAutoload));
    EXPECT_TRUE(profile.optionOn(Dialect::Feature::nomusic));
    EXPECT_TRUE(profile.optionOn(Dialect::Feature::nosfx));
    EXPECT_EQ(profile.display, Display::Fullscreen);
    EXPECT_EQ(profile.save, (SaveSettings{.enabled = true, .file = "s.zds"}));
}

TEST_F(ImportTest, AnEmptySectionGivesTheDefaults) {
    const Profile profile = Import::profileFromSection(Ini::Section{.name = "zdl.save", .values = {}});
    Profile want;

    want.id = profile.id;
    want.name = profile.name;

    same::profile(profile, want);
}

TEST_F(ImportTest, NumbersThatDoNotParseTakeTheirDefaults) {
    const Profile profile = Import::profileFromSection(sectionOf("skill=hard\nnetmode=x\ncomplevel=\nplayers=+4\n"));

    EXPECT_EQ(profile.skill, 0);
    EXPECT_EQ(profile.multiplayer.netmode, -1);
    EXPECT_EQ(profile.complevel, -1);
    EXPECT_EQ(profile.multiplayer.players, 0);
}

TEST_F(ImportTest, StoredValuesOutOfRangeTakeTheFirstEnumerator) {
    const Profile profile = Import::profileFromSection(sectionOf("gametype=19\ndemo=-1\ndemoplay=7\n"));

    EXPECT_EQ(profile.multiplayer.gameType, GameType::None);
    EXPECT_EQ(profile.replay.mode, ReplayMode::Off);
    EXPECT_EQ(profile.replay.playback, Playback::AsRecorded);
}

TEST_F(ImportTest, FilesAreOrderedByNumberAndAMarkedOneIsDisabled) {
    const Profile profile = Import::profileFromSection(
            sectionOf("file10=/m/k.wad\nfile2d=/m/c.wad\nfile0=/m/a.wad\nFILE1D=/m/b.wad\n"));

    same::files(profile.files,
                {
                        {.file = "/m/a.wad", .enabled = true},
                        {.file = "/m/b.wad", .enabled = false},
                        {.file = "/m/c.wad", .enabled = false},
                        {.file = "/m/k.wad", .enabled = true},
                });
}

TEST_F(ImportTest, FileKeysThatAreNotNumberedAreSkipped) {
    const Profile profile = Import::profileFromSection(sectionOf("file=/m/bare.wad\nfiles=/m/s.wad\nfiled=/m/d.wad\n"
                                                                 "filex=/m/x.wad\nfile0=/m/a.wad\n"));

    same::files(profile.files, {{.file = "/m/a.wad", .enabled = true}});
}

TEST_F(ImportTest, WritingASectionLeavesOutWhatIsUnset) {
    Ini::Section section{.name = "zdl.save", .values = {}};
    const Profile profile;

    Import::profileToSection(profile, section);

    for (const char *key : {
                 "port",
                 "iwad",
                 "skill",
                 "monsters",
                 "warp",
                 "extra",
                 "host",
                 "mp_port",
                 "demofile",
                 "savefile",
                 "file0",
                 "dmflags",
                 "compatflags",
         }) {
        EXPECT_FALSE(section.has(key)) << key;
    }

    EXPECT_EQ(section.get("dlgmode"), "closed");
    EXPECT_EQ(section.get("netmode"), "-1");
    EXPECT_EQ(section.get("complevel"), "-1");
    EXPECT_EQ(section.get("loadsave"), "0");
    EXPECT_EQ(section.get("levelstat"), "0");
    EXPECT_EQ(section.get("noautoload"), "0");
    EXPECT_EQ(section.get("music"), "1");
    EXPECT_EQ(section.get("sfx"), "1");
}

TEST_F(ImportTest, WritingASectionMarksADisabledFile) {
    Ini::Section section{.name = "zdl.save", .values = {}};
    Profile profile;

    profile.files = {{.file = "/m/a.wad", .enabled = true}, {.file = "/m/b.wad", .enabled = false}};

    Import::profileToSection(profile, section);

    EXPECT_EQ(section.get("file0"), "/m/a.wad");
    EXPECT_EQ(section.get("file1d"), "/m/b.wad");
    EXPECT_FALSE(section.has("file1"));
}

TEST_F(ImportTest, ASectionWrittenThenReadGivesTheProfileBack) {
    Ini::Section section{.name = "zdl.save", .values = {}};
    const Profile made = carried();

    Import::profileToSection(made, section);

    Profile back = Import::profileFromSection(section);
    Profile want = made;

    want.name.clear();
    want.set(Switch::captureOutput, false);
    want.set(Switch::sharedConfig, false);
    back.id = want.id;

    same::profile(back, want);
}

TEST_F(ImportTest, AZdlSavedThenLoadedGivesTheProfileBack) {
    const Profile made = carried();

    ASSERT_TRUE(Import::saveZdlFile(at("round.zdl"), made));

    Profile back;

    ASSERT_TRUE(Import::loadZdlFile(at("round.zdl"), back));

    Profile want = made;

    want.id = back.id;

    EXPECT_EQ(back.id.size(), 36U);
    same::profile(back, want);
}

TEST_F(ImportTest, AZdlCarriesNoGroups) {
    Profile made = carried();

    made.slot = {.group = 2, .place = 1};
    made.fileGroups = {{.id = 1, .name = "Maps", .collapsed = true}};
    made.files.front().group = 1;

    ASSERT_TRUE(Import::saveZdlFile(at("grouped.zdl"), made));

    Profile back;

    ASSERT_TRUE(Import::loadZdlFile(at("grouped.zdl"), back));

    EXPECT_EQ(back.slot, Slot{});
    EXPECT_TRUE(back.fileGroups.empty());
    ASSERT_EQ(back.files.size(), made.files.size());
    EXPECT_EQ(back.files.front().group, 0);
    EXPECT_FALSE(same::slurp(at("grouped.zdl")).contains("Maps"));
}

TEST_F(ImportTest, AZdlHoldsTheSaveAndProfileSections) {
    Profile made;

    made.name = "Doom";
    made.files = {{.file = "/m/a.wad", .enabled = false}};

    ASSERT_TRUE(Import::saveZdlFile(at("out.zdl"), made));

    const std::string text = same::slurp(at("out.zdl"));

    using tests::Fixtures::textMode;

    EXPECT_TRUE(text.starts_with(textMode("[zdl.save]\n"))) << text;
    EXPECT_NE(text.find(textMode("\nfile0d=/m/a.wad\n")), std::string::npos) << text;
    EXPECT_NE(text.find(textMode("\n[zdl.profile]\nname=Doom\ncaptureOutput=0\nsharedConfig=0\n")), std::string::npos)
            << text;
}

TEST_F(ImportTest, AZdlWithoutANameIsNamedAfterItsFile) {
    same::spill(at("Ancient Aliens.zdl"), "[zdl.save]\nskill=2\n");

    Profile profile;

    ASSERT_TRUE(Import::loadZdlFile(at("Ancient Aliens.zdl"), profile));

    EXPECT_EQ(profile.name, "Ancient Aliens");
    EXPECT_EQ(profile.skill, 2);
}

TEST_F(ImportTest, AZdlWithABlankNameIsNamedAfterItsFile) {
    same::spill(at("scythe.zdl"), "[zdl.save]\nskill=2\n[zdl.profile]\nname=   \n");

    Profile profile;

    ASSERT_TRUE(Import::loadZdlFile(at("scythe.zdl"), profile));

    EXPECT_EQ(profile.name, "scythe");
}

TEST_F(ImportTest, EachZdlLoadGetsAFreshId) {
    ASSERT_TRUE(Import::saveZdlFile(at("x.zdl"), carried()));

    Profile first;
    Profile second;

    ASSERT_TRUE(Import::loadZdlFile(at("x.zdl"), first));
    ASSERT_TRUE(Import::loadZdlFile(at("x.zdl"), second));

    EXPECT_NE(first.id, second.id);
}

TEST_F(ImportTest, AZdlWrittenFromAProfileThatCameFromAZdlDoesNotNameIt) {
    Profile made = carried();

    made.zdlFile = Config::zdlKey(at("origin.zdl"));

    ASSERT_TRUE(Import::saveZdlFile(at("copy.zdl"), made));

    Profile back;

    ASSERT_TRUE(Import::loadZdlFile(at("copy.zdl"), back));

    EXPECT_TRUE(back.zdlFile.empty());
    EXPECT_FALSE(same::slurp(at("copy.zdl")).contains("origin.zdl"));
}

TEST_F(ImportTest, OnlyAnIconsZdlNamesItsProfile) {
    Profile made = carried();

    made.id = "id-x";

    ASSERT_TRUE(Import::saveZdlFile(at("plain.zdl"), made));
    ASSERT_TRUE(Import::saveZdlFile(at("icon.zdl"), made, true));

    EXPECT_FALSE(same::slurp(at("plain.zdl")).contains("id-x"));
    EXPECT_TRUE(same::slurp(at("icon.zdl")).contains("\nid=id-x"));
}

TEST_F(ImportTest, AnIconsZdlOpensItsProfileWhateverItIsTiedTo) {
    Config config;
    Profile made = carried();
    std::string id;

    made.id = "id-x";
    made.zdlFile = Config::zdlKey(at("elsewhere.zdl"));
    config.profiles.push_back(made);

    ASSERT_TRUE(Import::saveZdlFile(at("icon.zdl"), made, true));

    EXPECT_EQ(Import::openZdlFile(config, at("icon.zdl"), id), Import::ZdlOpen::Known);
    EXPECT_EQ(id, "id-x");
    EXPECT_EQ(config.profiles.size(), 1U);
    EXPECT_EQ(config.profiles.front().zdlFile, Config::zdlKey(at("elsewhere.zdl")));
}

TEST_F(ImportTest, AnIconsZdlOfADeletedProfileOpensNothing) {
    Config config;
    Profile made = carried();
    std::string id;

    made.id = "id-gone";

    ASSERT_TRUE(Import::saveZdlFile(at("icon.zdl"), made, true));

    EXPECT_EQ(Import::openZdlFile(config, at("icon.zdl"), id), Import::ZdlOpen::Orphaned);
    EXPECT_TRUE(config.profiles.empty());
}

TEST_F(ImportTest, OpeningAZdlTwiceAddsOneProfile) {
    Config config;
    std::string first;
    std::string second;

    ASSERT_TRUE(Import::saveZdlFile(at("x.zdl"), carried()));

    EXPECT_EQ(Import::openZdlFile(config, at("x.zdl"), first), Import::ZdlOpen::Added);
    EXPECT_EQ(Import::openZdlFile(config, at("x.zdl"), second), Import::ZdlOpen::Known);

    ASSERT_EQ(config.profiles.size(), 1U);
    EXPECT_EQ(first, config.profiles.front().id);
    EXPECT_EQ(second, first);
    EXPECT_EQ(config.profiles.front().zdlFile, Config::zdlKey(at("x.zdl")));
}

TEST_F(ImportTest, AProfileSavedAsAZdlIsActivatedWhenTheFileIsOpened) {
    Config config;

    config.profiles.push_back(carried());
    config.profiles.front().id = "id-x";

    const std::string id = config.profiles.front().id;

    ASSERT_TRUE(Import::saveZdlFile(at("x.zdl"), config.profiles.front()));
    config.claimZdl(id, at("x.zdl"));
    config.profiles.front().warp = "MAP31";

    std::string opened;

    EXPECT_EQ(Import::openZdlFile(config, at("x.zdl"), opened), Import::ZdlOpen::Known);
    EXPECT_EQ(opened, id);
    ASSERT_EQ(config.profiles.size(), 1U);
    EXPECT_EQ(config.profiles.front().warp, "MAP31");
}

TEST_F(ImportTest, SavingASecondProfileOverAZdlMovesTheClaim) {
    Config config;

    config.profiles.push_back(carried());
    config.profiles.push_back(carried());
    config.profiles.front().id = "id-first";
    config.profiles.back().id = "id-second";

    const std::string first = config.profiles.front().id;
    const std::string second = config.profiles.back().id;

    config.claimZdl(first, at("x.zdl"));
    config.claimZdl(second, at("x.zdl"));

    EXPECT_EQ(config.profileOfZdl(at("x.zdl")), second);
    EXPECT_TRUE(config.profiles.front().zdlFile.empty());
}

TEST_F(ImportTest, AProfileFromOneZdlSavedAsAnotherAnswersOnlyForTheNew) {
    Config config;
    std::string id;

    ASSERT_TRUE(Import::saveZdlFile(at("a.zdl"), carried()));
    ASSERT_EQ(Import::openZdlFile(config, at("a.zdl"), id), Import::ZdlOpen::Added);
    ASSERT_TRUE(Import::saveZdlFile(at("b.zdl"), config.profiles.front()));
    config.claimZdl(id, at("b.zdl"));

    EXPECT_EQ(config.profileOfZdl(at("b.zdl")), id);
    EXPECT_TRUE(config.profileOfZdl(at("a.zdl")).empty());
}

TEST_F(ImportTest, ASecondOpenLeavesTheProfileAsItWasEdited) {
    Config config;
    std::string id;

    ASSERT_TRUE(Import::saveZdlFile(at("x.zdl"), carried()));
    ASSERT_EQ(Import::openZdlFile(config, at("x.zdl"), id), Import::ZdlOpen::Added);

    config.profiles.front().warp = "MAP01";
    config.profiles.front().name = "Renamed";

    ASSERT_EQ(Import::openZdlFile(config, at("x.zdl"), id), Import::ZdlOpen::Known);

    ASSERT_EQ(config.profiles.size(), 1U);
    EXPECT_EQ(config.profiles.front().warp, "MAP01");
    EXPECT_EQ(config.profiles.front().name, "Renamed");
}

TEST_F(ImportTest, AnotherSpellingOfTheSamePathIsTheSameZdl) {
    Config config;
    std::string id;

    ASSERT_TRUE(Import::saveZdlFile(at("x.zdl"), carried()));
    ASSERT_EQ(Import::openZdlFile(config, at("x.zdl"), id), Import::ZdlOpen::Added);

    EXPECT_EQ(Import::openZdlFile(config, folder() / "." / "x.zdl", id), Import::ZdlOpen::Known);
    EXPECT_EQ(Import::openZdlFile(config, folder() / "sub" / ".." / "x.zdl", id), Import::ZdlOpen::Known);
    EXPECT_EQ(config.profiles.size(), 1U);
}

TEST_F(ImportTest, AnotherZdlWithTheSameProfileNameIsANewProfile) {
    Config config;
    std::string first;
    std::string second;

    ASSERT_TRUE(Import::saveZdlFile(at("x.zdl"), carried()));
    ASSERT_TRUE(Import::saveZdlFile(at("y.zdl"), carried()));

    ASSERT_EQ(Import::openZdlFile(config, at("x.zdl"), first), Import::ZdlOpen::Added);
    ASSERT_EQ(Import::openZdlFile(config, at("y.zdl"), second), Import::ZdlOpen::Added);

    ASSERT_EQ(config.profiles.size(), 2U);
    EXPECT_NE(first, second);
    EXPECT_EQ(config.profiles.back().name, config.profiles.front().name + " (2)");
}

TEST_F(ImportTest, AZdlOfADeletedProfileImportsAgain) {
    Config config;
    std::string id;

    ASSERT_TRUE(Import::saveZdlFile(at("x.zdl"), carried()));
    ASSERT_EQ(Import::openZdlFile(config, at("x.zdl"), id), Import::ZdlOpen::Added);

    config.removeProfile(id);

    EXPECT_EQ(Import::openZdlFile(config, at("x.zdl"), id), Import::ZdlOpen::Added);
    EXPECT_EQ(config.profiles.size(), 1U);
}

TEST_F(ImportTest, ADuplicateOfAZdlProfileDoesNotClaimTheFile) {
    Config config;
    std::string id;

    ASSERT_TRUE(Import::saveZdlFile(at("x.zdl"), carried()));
    ASSERT_EQ(Import::openZdlFile(config, at("x.zdl"), id), Import::ZdlOpen::Added);

    config.setActiveProfile(id);

    const std::string copy = config.duplicateActiveProfile("Copy");

    EXPECT_TRUE(config.profiles[static_cast<size_t>(config.indexOfProfile(copy))].zdlFile.empty());
    EXPECT_EQ(config.profileOfZdl(at("x.zdl")), id);
}

TEST_F(ImportTest, AZdlThatCannotBeReadAddsNothing) {
    Config config;
    std::string id;

    EXPECT_EQ(Import::openZdlFile(config, at("absent.zdl"), id), Import::ZdlOpen::Failed);
    EXPECT_TRUE(config.profiles.empty());
}

TEST_F(ImportTest, AZdlWithoutASaveSectionFails) {
    same::spill(at("nosave.zdl"), "[zdl.profile]\nname=X\n");

    Profile profile;

    profile.name = "untouched";

    EXPECT_FALSE(Import::loadZdlFile(at("nosave.zdl"), profile));
    EXPECT_EQ(profile.name, "untouched");
}

TEST_F(ImportTest, AMissingZdlFails) {
    Profile profile;

    EXPECT_FALSE(Import::loadZdlFile(at("absent.zdl"), profile));
}

TEST_F(ImportTest, SavingAZdlUnderAFileFails) {
    same::spill(at("blocker"), "x");

    EXPECT_FALSE(Import::saveZdlFile(at("blocker") / "x.zdl", carried()));
}
