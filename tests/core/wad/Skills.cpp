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
#include <vector>

#include <gtest/gtest.h>

#include "Bytes.h"
#include "core/wad/MapFile.h"
#include "core/wad/Skills.h"
#include "support/Sandbox.h"

namespace {

namespace fs = std::filesystem;
namespace Bytes = tests::Bytes;

using Names = std::vector<std::string>;

Names shown(const std::vector<Skills::Edit> &edits) {
    std::vector<Skills::Edit> list = Skills::ofGame(Skills::Game::doom);

    Skills::apply(list, edits);

    return Skills::shown(list);
}

Names parsed(const std::string &mapinfo, const std::string &language = {}) {
    std::vector<Skills::Edit> edits = Skills::parse(mapinfo);

    Skills::translate(edits, language);

    Names names;

    for (const Skills::Edit &each : edits) {
        names.push_back(each.id + "=" + each.name);
    }

    return names;
}

TEST(Skills, OnlySkillBlocksAndClearskillsAtTheTopCount) {
    const std::string mapinfo = R"(
// skill commented { Name = "No" }
/* skill blocked { Name = "No" } */
episode MAP01 { name = "Not a skill" }
map MAP01 "Entry" { next = "MAP02" }
clearskills
skill Easy { AmmoFactor = 2 PicName = "M_EASY" Name = "Gentle" MustConfirm = "Sure?" }
skill pics { PicName = "M_PICS" }
)";

    EXPECT_EQ(parsed(mapinfo), (Names{"=", "Easy=Gentle", "pics="}));
}

TEST(Skills, ClearskillsEmptiesAndAKnownIdReplacesInPlace) {
    EXPECT_EQ(shown({{.id = "HARD", .name = "Harder"}, {.id = "extra", .name = "Extra"}}),
              (Names{"I'm too young to die.",
                     "Hey, not too rough.",
                     "Hurt me plenty.",
                     "Harder",
                     "Nightmare!",
                     "Extra"}));
    EXPECT_EQ(shown({{.id = "baby", .name = "Lost"}, {.id = {}, .name = {}}, {.id = "one", .name = {}}}),
              (Names{"one"}));
}

TEST(Skills, ADollarNameIsLookedUpInTheEnglishStrings) {
    const std::string mapinfo = R"(
skill mine { Name = "$MY_SKILL" }
skill theirs { Name = "$THEIRS" }
skill stock { Name = "$SKILL_NIGHTMARE" }
skill lost { Name = "$NOWHERE" }
)";
    const std::string language = R"(
[fr]
MY_SKILL = "Le mien";
THEIRS = "Les leurs";
[enu default]
// a comment
$ifgame(doom) MY_SKILL = "Mine, " "all mine";
)";

    EXPECT_EQ(parsed(mapinfo, language), (Names{"mine=Mine, all mine", "theirs=", "stock=Nightmare!", "lost="}));
}

TEST(Skills, EachGameHasTheNamesOfItsMenu) {
    const auto named = [](const Names &lumps) { return Skills::shown(Skills::ofGame(Skills::gameOf(lumps))); };

    EXPECT_EQ(named({"MAP01", "PLAYPAL"}).front(), "I'm too young to die.");
    EXPECT_EQ(named({"E1M1", "MUS_E1M1", "TITLE"}).back(), "Black Plague Possesses Thee");
    EXPECT_EQ(named({"MAP01", "ENDSTRF"}).at(2), "Veteran");
    EXPECT_EQ(named({"E1M1", "W94_1", "POSSH0M0"}).at(3), "Extreme Ooze");
    EXPECT_EQ(named({"MAP01", "W94_1"}).front(), "I'm too young to die.");
    EXPECT_EQ(named({"MAP01", "WINNOWR", "MUS_E1M1"}), (Names{"V. Easy", "Easy", "Medium", "Hard", "V. Hard"}));
    EXPECT_EQ(named({"PLAYPAL"}), (Names{"V. Easy", "Easy", "Medium", "Hard", "V. Hard"}));
}

class SkillFiles : public ::testing::Test {
protected:
    fs::path folder = tests::Sandbox::scratch("skills");

    [[nodiscard]] fs::path written(const std::string &name, const std::string &bytes) const {
        const fs::path path = folder / name;

        Bytes::write(path, bytes);

        return path;
    }
};

TEST_F(SkillFiles, ZmapinfoWinsOverMapinfoInTheSameFile) {
    const std::vector<Bytes::Lump> lumps = {
            {.name = "MAPINFO", .bytes = R"(skill plain { Name = "Plain" })"},
            {.name = "ZMAPINFO", .bytes = R"(skill zdoom { Name = "$Z" })"},
            {.name = "LANGUAGE", .bytes = "[enu]\nZ = \"Zed\";\n"},
    };
    const fs::path pk3 =
            written("both.pk3",
                    Bytes::zip({
                            {.name = "mapinfo.txt", .bytes = R"(skill plain {})", .method = Bytes::STORED},
                            {.name = "zmapinfo.txt", .bytes = R"(skill zip {})", .method = Bytes::DEFLATED},
                    }));

    const std::string both = written("both.wad", Bytes::wad("PWAD", lumps)).string();
    const MapFile::Maps &wad = MapFile::maps(both);

    ASSERT_EQ(wad.skills.size(), 1U);
    EXPECT_EQ(wad.skills.front().id, "zdoom");
    EXPECT_EQ(wad.skills.front().name, "Zed");

    EXPECT_EQ(MapFile::maps(pk3.string()).skills.front().id, "zip");
}

}
