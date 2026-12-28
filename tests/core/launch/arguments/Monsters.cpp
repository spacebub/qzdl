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

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "ArgumentsTest.h"
#include "core/launch/Arguments.h"
#include "core/launch/Dialect.h"

using namespace launch;

TEST_F(ArgumentsOf, MonstersOneIsNoMonsters) {
    Config config = on("gzdoom");

    profile(config).monsters = 1;

    EXPECT_TRUE(contains(Arguments::of(config), {"-nomonsters"}));
}

TEST_F(ArgumentsOf, MonstersTwoIsFast) {
    Config config = on("gzdoom");

    profile(config).monsters = 2;

    const Strings args = Arguments::of(config);

    EXPECT_TRUE(has(args, "-fast"));
    EXPECT_FALSE(has(args, "-respawn"));
}

TEST_F(ArgumentsOf, MonstersThreeIsRespawn) {
    Config config = on("gzdoom");

    profile(config).monsters = 3;

    const Strings args = Arguments::of(config);

    EXPECT_FALSE(has(args, "-fast"));
    EXPECT_TRUE(has(args, "-respawn"));
}

TEST_F(ArgumentsOf, MonstersFourIsFastAndRespawn) {
    Config config = on("gzdoom");

    profile(config).monsters = 4;

    EXPECT_TRUE(contains(Arguments::of(config), {"-fast", "-respawn"}));
}

TEST_F(ArgumentsOf, APortThatCannotRespawnIsNotAskedTo) {
    Config config = on("helion");

    profile(config).monsters = 4;

    const Strings args = Arguments::of(config);

    EXPECT_TRUE(contains(args, {"+sv_fastmonsters", "1"}));
    EXPECT_FALSE(has(args, "-respawn"));
}

TEST_F(ArgumentsOf, CrispyHereticAndHexenLeaveFastOutOfDemosAndNetgames) {
    for (const char *file : {"crispy-heretic", "crispy-hexen"}) {
        Config config = on(file);

        profile(config).config = "alpha.cfg";
        profile(config).monsters = 2;

        EXPECT_TRUE(has(Arguments::of(config), "-fast")) << file;

        profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};

        Strings args = Arguments::of(config);

        EXPECT_TRUE(has(args, "-record")) << file;
        EXPECT_FALSE(has(args, "-fast")) << file;

        profile(config).replay = {};
        profile(config).multiplayer.gameType = GameType::Coop;
        profile(config).multiplayer.players = 2;
        args = Arguments::of(config);

        EXPECT_FALSE(has(args, "-fast")) << file;
    }

    Config strife = on("crispy-strife");

    profile(strife).config = "alpha.cfg";
    profile(strife).monsters = 2;
    profile(strife).replay = {.mode = ReplayMode::Record, .file = "run1"};

    EXPECT_TRUE(has(Arguments::of(strife), "-fast")) << "Strife takes -fast in a demo";

    for (const char *file : {"chocolate-heretic", "chocolate-hexen"}) {
        Config config = on(file);

        profile(config).monsters = 2;

        EXPECT_FALSE(has(Arguments::of(config), "-fast")) << file;
    }
}

// Crispy Heretic and Hexen stop on -fast in a demo or a netgame. Respawn still goes on the line.
TEST_F(ArgumentsOf, RespawnStaysWhenADemoOrANetgameDropsFast) {
    for (const char *file : {"crispy-heretic", "crispy-hexen"}) {
        Config config = on(file);

        profile(config).config = "alpha.cfg";
        profile(config).monsters = 4;
        profile(config).setOption(Dialect::Feature::pistolStart, true);
        profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};

        const Strings args = Arguments::of(config);

        EXPECT_TRUE(has(args, "-record")) << file;
        EXPECT_TRUE(has(args, "-respawn")) << file;
        EXPECT_FALSE(has(args, "-fast")) << file;
        EXPECT_FALSE(has(args, "-wandstart")) << file;

        profile(config).replay = {};
        profile(config).multiplayer.gameType = GameType::Coop;
        profile(config).multiplayer.players = 2;

        const Strings hosted = Arguments::of(config);

        EXPECT_TRUE(has(hosted, "-respawn")) << file;
        EXPECT_FALSE(has(hosted, "-fast")) << file;
    }
}

TEST_F(ArgumentsOf, APortWithoutFastOffersAndPlaysNoFastMonsters) {
    const Dialect::Traits heretic = Dialect::of(on("chocolate-heretic"));
    const Dialect::Traits doom = Dialect::of(on("chocolate-doom"));

    EXPECT_EQ(Arguments::monsterChoices(heretic), (std::vector{1, 3}));
    EXPECT_EQ(Arguments::monsterChoices(doom), (std::vector{1, 2, 3, 4}));
    EXPECT_EQ(Arguments::playedMonsters(2, heretic), 0);
    EXPECT_EQ(Arguments::playedMonsters(4, heretic), 3);
    EXPECT_EQ(Arguments::playedMonsters(3, heretic), 3);
    EXPECT_EQ(Arguments::playedMonsters(1, heretic), 1);
    EXPECT_EQ(Arguments::playedMonsters(4, doom), 4);

    Config config = on("chocolate-heretic");

    profile(config).monsters = 4;

    const Strings args = Arguments::of(config);

    EXPECT_TRUE(has(args, "-respawn"));
    EXPECT_FALSE(has(args, "-fast"));
}

TEST_F(ArgumentsOf, APortWithoutRespawnOffersAndPlaysNoRespawningMonsters) {
    const Dialect::Traits helion = Dialect::of(on("helion"));

    EXPECT_EQ(Arguments::monsterChoices(helion), (std::vector{1, 2}));
    EXPECT_EQ(Arguments::playedMonsters(3, helion), 0);
    EXPECT_EQ(Arguments::playedMonsters(4, helion), 2);
    EXPECT_EQ(Arguments::playedMonsters(2, helion), 2);
    EXPECT_EQ(Arguments::playedMonsters(1, helion), 1);
    EXPECT_EQ(Arguments::playedMonsters(0, helion), 0);

    Config config = on("helion");

    profile(config).monsters = 4;

    const Strings both = Arguments::of(config);

    EXPECT_TRUE(contains(both, {"+sv_fastmonsters", "1"}));
    EXPECT_FALSE(has(both, "-respawn"));

    profile(config).monsters = 3;

    const Strings respawn = Arguments::of(config);

    EXPECT_FALSE(has(respawn, "-respawn"));
    EXPECT_FALSE(has(respawn, "+sv_fastmonsters"));
}

TEST_F(ArgumentsOf, TheMonstersHintSaysWhereFastIsLeftOut) {
    const auto hint = [](const char *file, const char *version) {
        Config config = on(file);

        config.engines.front().version = version;

        return Arguments::monstersHint(Dialect::of(config));
    };

    for (const char *file : {"crispy-heretic", "crispy-hexen"}) {
        EXPECT_TRUE(hint(file, "").starts_with("Monsters move and attack faster. Left out while a demo")) << file;
        EXPECT_EQ(hint(file, "5.10.3"), "") << file;
    }

    for (const char *file : {"crispy-doom", "crispy-strife", "chocolate-heretic", "helion", "gzdoom"}) {
        EXPECT_EQ(hint(file, ""), "") << file;
    }
}
