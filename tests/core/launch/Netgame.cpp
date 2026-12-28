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
#include <vector>

#include <gtest/gtest.h>

#include "core/config/Config.h"
#include "core/launch/Dialect.h"
#include "core/launch/Netgame.h"

namespace {

using Strings = std::vector<std::string>;

Strings argumentsOf(const char *file, const MultiplayerSettings &mp, const std::filesystem::path &save = {}) {
    Profile profile;

    profile.multiplayer = mp;

    Strings args;

    std::ignore = Netgame::arguments(args, profile, Dialect::of(std::filesystem::path(file)), save);

    return args;
}

MultiplayerSettings hosting(const GameType type, const int players = 4) {
    MultiplayerSettings mp;

    mp.gameType = type;
    mp.players = players;

    return mp;
}

MultiplayerSettings joining(const std::string &host, const std::string &port = {}) {
    MultiplayerSettings mp;

    mp.gameType = GameType::Coop;
    mp.host = host;
    mp.port = port;

    return mp;
}

}

TEST(Netgame, UnsupportedMeansThePortDoesNotTakeTheSide) {
    const auto unsupported = [](const char *file, const MultiplayerSettings &mp) {
        Profile profile;

        profile.multiplayer = mp;

        return Netgame::unsupported(profile, Dialect::of(std::filesystem::path(file)));
    };

    EXPECT_FALSE(unsupported("gzdoom", hosting(GameType::Coop)));
    EXPECT_FALSE(unsupported("gzdoom", joining("10.0.0.9")));
    EXPECT_TRUE(unsupported("prboom-plus", hosting(GameType::Coop)));
    EXPECT_FALSE(unsupported("prboom-plus", joining("10.0.0.9")));
    EXPECT_TRUE(unsupported("odamex", hosting(GameType::Coop)));
    EXPECT_FALSE(unsupported("odamex", joining("10.0.0.9")));
    EXPECT_TRUE(unsupported("helion", joining("10.0.0.9")));
    EXPECT_FALSE(unsupported("helion", MultiplayerSettings{}));
}

TEST(Netgame, OnlyAJoiningZandronumOrSkulltagClientRecordsAClientDemo) {
    const auto records = [](const char *file, const MultiplayerSettings &mp) {
        Profile profile;

        profile.multiplayer = mp;
        profile.replay.mode = ReplayMode::Record;

        return Netgame::recordsClientDemo(profile, Dialect::of(std::filesystem::path(file)));
    };

    EXPECT_TRUE(records("zandronum", joining("10.0.0.9")));
    EXPECT_TRUE(records("skulltag", joining("10.0.0.9")));
    EXPECT_FALSE(records("zandronum", hosting(GameType::Coop)));
    EXPECT_FALSE(records("zandronum", MultiplayerSettings{}));
    EXPECT_FALSE(records("gzdoom", joining("10.0.0.9")));

    Profile playing;

    playing.multiplayer = joining("10.0.0.9");
    playing.replay.mode = ReplayMode::Play;

    EXPECT_FALSE(Netgame::recordsClientDemo(playing, Dialect::of(std::filesystem::path("zandronum"))));
}

TEST(Netgame, NoGameTypeAddsNothing) {
    MultiplayerSettings mp = hosting(GameType::None);

    mp.extratic = true;
    mp.dup = 2;

    EXPECT_TRUE(argumentsOf("gzdoom", mp).empty());
}

TEST(Netgame, AZdoomHostWaitsForItsPlayerCount) {
    EXPECT_EQ(argumentsOf("gzdoom", hosting(GameType::Coop, 3)), (Strings{"-host", "3"}));
}

TEST(Netgame, DeathmatchAndAltdeathPrecedeTheHostSwitch) {
    EXPECT_EQ(argumentsOf("gzdoom", hosting(GameType::Deathmatch)), (Strings{"-deathmatch", "-host", "4"}));
    EXPECT_EQ(argumentsOf("gzdoom", hosting(GameType::AltDeathmatch)), (Strings{"-altdeath", "-host", "4"}));
}

TEST(Netgame, AZdoomHostSetsEveryCvarInOrder) {
    MultiplayerSettings mp = hosting(GameType::Deathmatch, 2);

    mp.port = "5029";
    mp.setText(Dialect::Feature::fragLimit, "20");
    mp.setText(Dialect::Feature::timeLimit, "10");

    EXPECT_EQ(argumentsOf("gzdoom", mp),
              (Strings{"-deathmatch",
                       "-host",
                       "2",
                       "-port",
                       "5029",
                       "+set",
                       "fraglimit",
                       "20",
                       "+set",
                       "timelimit",
                       "10"}));
}

TEST(Netgame, AZdoomHostLoadsTheNetgameSaveWhenNoOtherIsOnTheLine) {
    MultiplayerSettings mp = hosting(GameType::Coop, 2);

    mp.savegame = "net.zds";

    EXPECT_EQ(argumentsOf("gzdoom", mp), (Strings{"-host", "2", "-loadgame", "net.zds"}));
    EXPECT_EQ(argumentsOf("gzdoom", mp, "/saves/own.zds"), (Strings{"-host", "2"}));
}

TEST(Netgame, APickedSaveIsHandedAsTheNameThePortLooksFor) {
    MultiplayerSettings mp = hosting(GameType::Coop, 2);

    mp.savegame = "/home/player/saves/net.zds";

    EXPECT_EQ(argumentsOf("uzdoom", mp), (Strings{"-host", "2", "-loadgame", "net.zds"}));
    EXPECT_EQ(argumentsOf("zdoom", mp), (Strings{"-host", "2", "-loadgame", "/home/player/saves/net.zds"}));
}

TEST(Netgame, AServerLoadsNoSaveAndHasNoPlayerOfItsOwn) {
    MultiplayerSettings mp = hosting(GameType::Coop, 2);

    mp.savegame = "/home/player/saves/net.zds";
    mp.playerName = "Doom Guy";
    mp.playerColor = "#ff8000";

    for (const char *file : {"zandronum", "skulltag"}) {
        EXPECT_EQ(argumentsOf(file, mp), (Strings{"-host", "2", "+sv_maxplayers", "2"})) << file;
    }
}

TEST(Netgame, AServerAndItsClientsTuneNoTics) {
    MultiplayerSettings host = hosting(GameType::Coop, 2);
    MultiplayerSettings client = joining("10.0.0.9");

    for (MultiplayerSettings *mp : {&host, &client}) {
        mp->extratic = true;
        mp->netmode = 1;
        mp->dup = 3;
    }

    EXPECT_EQ(argumentsOf("zandronum", host), (Strings{"-host", "2", "+sv_maxplayers", "2"}));
    EXPECT_EQ(argumentsOf("zandronum", client), (Strings{"-connect", "10.0.0.9"}));
}

TEST(Netgame, OnlyAServerLeavesTheSaveReplayAndPlayerOut) {
    const auto leftOut = [](const char *file, const MultiplayerSettings &mp) {
        Profile profile;

        profile.multiplayer = mp;

        return Netgame::leftOut(profile, Dialect::of(std::filesystem::path(file)));
    };

    EXPECT_EQ(leftOut("zandronum", hosting(GameType::Coop)), Netgame::SERVER_LEAVES_OUT);
    EXPECT_EQ(leftOut("skulltag", hosting(GameType::Coop, 1)), Netgame::SERVER_LEAVES_OUT);
    EXPECT_EQ(leftOut("zandronum", joining("10.0.0.9")), Netgame::CLIENT_LEAVES_OUT);
    EXPECT_EQ(leftOut("zandronum", MultiplayerSettings{}), Dialect::Features());
    EXPECT_EQ(leftOut("gzdoom", hosting(GameType::Coop)), Dialect::Features());
    EXPECT_EQ(leftOut("gzdoom", joining("10.0.0.9")), Dialect::Features());
    EXPECT_EQ(leftOut("odamex", joining("10.0.0.9")), Netgame::CLIENT_LEAVES_OUT);
    EXPECT_EQ(leftOut("odamex", hosting(GameType::Coop)), Dialect::Features());
}

TEST(Netgame, AZdoomPortTakesEveryTuningSwitch) {
    MultiplayerSettings mp = hosting(GameType::Coop, 2);

    mp.extratic = true;
    mp.netmode = 1;
    mp.dup = 3;

    EXPECT_EQ(argumentsOf("gzdoom", mp), (Strings{"-host", "2", "-extratic", "-netmode", "1", "-dup", "3"}));
}

TEST(Netgame, UnsetTuningAddsNothing) {
    MultiplayerSettings mp = hosting(GameType::Coop, 2);

    mp.netmode = -1;
    mp.dup = 0;

    EXPECT_EQ(argumentsOf("gzdoom", mp), (Strings{"-host", "2"}));
}

TEST(Netgame, UzdoomIsNotHandedNetmode) {
    MultiplayerSettings mp = hosting(GameType::Coop, 2);

    mp.netmode = 0;

    EXPECT_EQ(argumentsOf("uzdoom", mp), (Strings{"-host", "2"}));
}

TEST(Netgame, AChocolateHostIsAPrivateServerUnlessListed) {
    MultiplayerSettings mp = hosting(GameType::Coop, 2);

    EXPECT_EQ(argumentsOf("chocolate-doom", mp), (Strings{"-privateserver"}));

    mp.listed = true;

    EXPECT_EQ(argumentsOf("chocolate-doom", mp), (Strings{"-server"}));
}

TEST(Netgame, AChocolateHostTimesWithTimerAndSkipsZdoomCvars) {
    MultiplayerSettings mp = hosting(GameType::Deathmatch, 2);

    mp.setText(Dialect::Feature::fragLimit, "20");
    mp.setText(Dialect::Feature::timeLimit, "10");
    mp.savegame = "net.dsg";
    mp.extratic = true;
    mp.netmode = 1;
    mp.dup = 2;

    EXPECT_EQ(argumentsOf("chocolate-doom", mp),
              (Strings{"-deathmatch", "-privateserver", "-timer", "10", "-dup", "2"}));
}

TEST(Netgame, APrboomPortCannotHost) {
    EXPECT_TRUE(argumentsOf("prboom-plus", hosting(GameType::Coop, 2)).empty());
}

TEST(Netgame, APortWithoutNetgamesAddsNothing) {
    EXPECT_TRUE(argumentsOf("dsda-doom", hosting(GameType::Coop, 2)).empty());
    EXPECT_TRUE(argumentsOf("dsda-doom", joining("10.0.0.1")).empty());
}

TEST(Netgame, EachFamilyJoinsWithItsOwnSwitch) {
    EXPECT_EQ(argumentsOf("gzdoom", joining("10.0.0.1")), (Strings{"-join", "10.0.0.1"}));
    EXPECT_EQ(argumentsOf("chocolate-doom", joining("10.0.0.1")), (Strings{"-connect", "10.0.0.1"}));
    EXPECT_EQ(argumentsOf("zandronum", joining("10.0.0.1")), (Strings{"-connect", "10.0.0.1"}));
    EXPECT_EQ(argumentsOf("prboom-plus", joining("10.0.0.1")), (Strings{"-net", "10.0.0.1"}));
}

TEST(Netgame, AJoinAddsThePortToTheHost) {
    EXPECT_EQ(argumentsOf("gzdoom", joining("10.0.0.1", "5029")), (Strings{"-join", "10.0.0.1:5029"}));
}

TEST(Netgame, AJoinReplacesAPortAlreadyOnTheHost) {
    EXPECT_EQ(argumentsOf("gzdoom", joining("doom.example:666", "5029")), (Strings{"-join", "doom.example:5029"}));
}

TEST(Netgame, AJoinDropsTrailingSpaceFromTheHost) {
    EXPECT_EQ(argumentsOf("gzdoom", joining("doom.example  ", "5029")), (Strings{"-join", "doom.example:5029"}));
}

TEST(Netgame, AJoinKeepsTheLastOctetOfAnAddress) {
    EXPECT_EQ(argumentsOf("gzdoom", joining("192.168.1.20", "5029")), (Strings{"-join", "192.168.1.20:5029"}));
}

TEST(Netgame, AJoinWithNoHostJoinsNothing) {
    EXPECT_TRUE(argumentsOf("gzdoom", joining("")).empty());
}

namespace {

GameType played(const char *file, const GameType picked) {
    return Netgame::played(picked, Dialect::of(std::filesystem::path(file)));
}

std::vector<GameType> offered(const char *file) {
    return Netgame::gameTypes(Dialect::of(std::filesystem::path(file)));
}

}

TEST(Netgame, EachPortOffersTheGameTypesItPlays) {
    using enum GameType;

    EXPECT_EQ(offered("gzdoom"), (std::vector{Coop, Deathmatch, AltDeathmatch, TeamDeathmatch}));
    EXPECT_EQ(offered("chocolate-doom"), (std::vector{Coop, Deathmatch, AltDeathmatch}));
    EXPECT_EQ(offered("crispy-doom"), (std::vector{Coop, Deathmatch, AltDeathmatch, Deathmatch3}));

    for (const char *file : {"chocolate-heretic", "chocolate-hexen", "crispy-heretic", "crispy-hexen"}) {
        EXPECT_EQ(offered(file), (std::vector{Coop, Deathmatch})) << file;
    }

    for (const char *file : {"chocolate-strife", "crispy-strife"}) {
        EXPECT_EQ(offered(file), (std::vector{Deathmatch, AltDeathmatch})) << file;
    }
}

TEST(Netgame, APickThePortDoesNotOfferPlaysAsDeathmatch) {
    using enum GameType;

    for (const char *file : {"chocolate-heretic", "chocolate-hexen", "crispy-heretic", "crispy-hexen"}) {
        EXPECT_EQ(played(file, Coop), Coop) << file;
        EXPECT_EQ(played(file, Deathmatch), Deathmatch) << file;
        EXPECT_EQ(played(file, AltDeathmatch), Deathmatch) << file;
        EXPECT_EQ(played(file, Deathmatch3), Deathmatch) << file;
        EXPECT_EQ(played(file, TeamDeathmatch), Deathmatch) << file;
    }

    for (const char *file : {"chocolate-strife", "crispy-strife"}) {
        EXPECT_EQ(played(file, Coop), Deathmatch) << file;
        EXPECT_EQ(played(file, Deathmatch), Deathmatch) << file;
        EXPECT_EQ(played(file, AltDeathmatch), AltDeathmatch) << file;
        EXPECT_EQ(played(file, Deathmatch3), Deathmatch) << file;
        EXPECT_EQ(played(file, TeamDeathmatch), Deathmatch) << file;
    }

    EXPECT_EQ(played("gzdoom", TeamDeathmatch), TeamDeathmatch);
    EXPECT_EQ(played("crispy-doom", Deathmatch3), Deathmatch3);
    EXPECT_EQ(played("chocolate-doom", Deathmatch3), Deathmatch);
    EXPECT_EQ(played("chocolate-strife", None), None);
}

TEST(Netgame, StrifeHostsCoopAsADeathmatchWithNoSwitch) {
    for (const char *file : {"chocolate-strife", "crispy-strife"}) {
        EXPECT_EQ(argumentsOf(file, hosting(GameType::Coop)), (Strings{"-privateserver"})) << file;
        EXPECT_EQ(argumentsOf(file, hosting(GameType::AltDeathmatch)), (Strings{"-altdeath", "-privateserver"}))
                << file;
    }
}

TEST(Netgame, TeamDeathmatchIsDeathmatchWithTeamplay) {
    MultiplayerSettings mp = hosting(GameType::TeamDeathmatch);

    mp.team = 2;

    const Strings args = argumentsOf("gzdoom", mp);

    EXPECT_EQ(Strings(args.begin(), args.begin() + 3), (Strings{"-deathmatch", "+teamplay", "1"}));
    EXPECT_NE(std::ranges::search(args, Strings{"+team", "2"}).begin(), args.end());
}

TEST(Netgame, AHostOutsideTeamsKeepsItsTeamToItself) {
    MultiplayerSettings mp = hosting(GameType::Deathmatch);

    mp.team = 2;

    const Strings args = argumentsOf("gzdoom", mp);

    EXPECT_EQ(std::ranges::find(args, "+team"), args.end());
    EXPECT_EQ(std::ranges::find(args, "+teamplay"), args.end());
}

TEST(Netgame, AJoiningPlayerHandsOnItsTeamAnyway) {
    MultiplayerSettings mp = joining("10.0.0.7");

    mp.team = 0;

    const Strings args = argumentsOf("uzdoom", mp);

    EXPECT_NE(std::ranges::search(args, Strings{"+team", "0"}).begin(), args.end());
}

TEST(Netgame, ZandronumPlaysTeamsButTakesNoTeamPick) {
    MultiplayerSettings mp = hosting(GameType::TeamDeathmatch);

    mp.team = 1;

    const Strings args = argumentsOf("zandronum", mp);

    EXPECT_NE(std::ranges::search(args, Strings{"+teamplay", "1"}).begin(), args.end());
    EXPECT_EQ(std::ranges::find(args, "+team"), args.end());
}

TEST(Netgame, SkulltagJoinsAServerWithConnect) {
    EXPECT_EQ(argumentsOf("skulltag", joining("10.0.0.9", "10667")), (Strings{"-connect", "10.0.0.9:10667"}));
    EXPECT_EQ(argumentsOf("skulltag", hosting(GameType::Coop)), (Strings{"-host", "4", "+sv_maxplayers", "4"}));
}

TEST(Netgame, AHostIsOpenedForNoMoreThanThePortTakes) {
    EXPECT_EQ(argumentsOf("gzdoom", hosting(GameType::Coop, 40)), (Strings{"-host", "8"}));
    EXPECT_EQ(argumentsOf("zandronum", hosting(GameType::Coop, 40)), (Strings{"-host", "40", "+sv_maxplayers", "40"}));
    EXPECT_EQ(argumentsOf("skulltag", hosting(GameType::Coop, 40)), (Strings{"-host", "32", "+sv_maxplayers", "32"}));
    EXPECT_EQ(argumentsOf("gzdoom", hosting(GameType::Coop, 3)), (Strings{"-host", "3"}));

    const MultiplayerSettings joiner = joining("10.0.0.9");

    EXPECT_EQ(Netgame::players(joiner, Dialect::of(std::filesystem::path("gzdoom"))), 0);
}

TEST(Netgame, SkulltagTakesTheColorWithoutAColorSet) {
    MultiplayerSettings mp = joining("10.0.0.7");

    mp.playerColor = "#ff8000";

    EXPECT_EQ(argumentsOf("skulltag", mp), (Strings{"-connect", "10.0.0.7", "+color", "#ff8000"}));
}

TEST(Netgame, ZandronumBefore3_1TakesTheColorWithoutAColorSet) {
    Profile profile;

    profile.multiplayer = joining("10.0.0.7");
    profile.multiplayer.playerColor = "#ff8000";

    const auto argumentsAt = [&profile](const char *version) {
        Engine engine;
        engine.file = "/ports/zandronum";
        engine.version = version;

        Strings args;

        std::ignore = Netgame::arguments(args, profile, Dialect::of(engine), {});

        return args;
    };

    EXPECT_EQ(argumentsAt("3.0.1"), (Strings{"-connect", "10.0.0.7", "+color", "#ff8000"}));
    EXPECT_EQ(argumentsAt("3.1"), (Strings{"-connect", "10.0.0.7", "+color", "#ff8000", "+colorset \"-1\""}));
}

TEST(Netgame, TheNameAndColorGoWithTheColorSetCleared) {
    MultiplayerSettings mp = joining("10.0.0.7");

    mp.playerName = "Doom Guy";
    mp.playerColor = "#ff8000";

    const Strings args = argumentsOf("gzdoom", mp);

    EXPECT_NE(std::ranges::search(args, Strings{"+name", "Doom Guy", "+color", "#ff8000", "+colorset \"-1\""}).begin(),
              args.end());
}

TEST(Netgame, ANameStartingWithADashStaysOneArgument) {
    MultiplayerSettings mp = joining("10.0.0.7");

    mp.playerName = "-=X=-";

    const Strings args = argumentsOf("gzdoom", mp);

    EXPECT_NE(std::ranges::find(args, "+name \"-=X=-\""), args.end());
}

TEST(Netgame, OnlyTheZdoomFamilyIsHandedANameOrTeam) {
    MultiplayerSettings mp = joining("10.0.0.7");

    mp.playerName = "Doomguy";
    mp.playerColor = "#ff8000";
    mp.team = 1;

    for (const char *file : {"chocolate-doom", "woof", "prboom-plus"}) {
        const Strings args = argumentsOf(file, mp);

        EXPECT_EQ(std::ranges::find(args, "+name"), args.end()) << file;
        EXPECT_EQ(std::ranges::find(args, "+team"), args.end()) << file;
    }
}

TEST(Netgame, NoNetgameHandsOnNoName) {
    MultiplayerSettings mp;

    mp.playerName = "Doomguy";

    EXPECT_TRUE(argumentsOf("gzdoom", mp).empty());
}

TEST(Netgame, AJoinWithoutAnAddressHandsOnNoName) {
    MultiplayerSettings mp = joining("");

    mp.playerName = "Doomguy";
    mp.playerColor = "#ff8000";

    EXPECT_TRUE(argumentsOf("gzdoom", mp).empty());
}

TEST(Netgame, ANameStartingWithAPlusStaysOneArgumentWithItsQuotesEscaped) {
    MultiplayerSettings mp = joining("10.0.0.7");

    mp.playerName = "+say \"hi\"";

    const Strings args = argumentsOf("gzdoom", mp);

    EXPECT_NE(std::ranges::find(args, "+name \"+say \\\"hi\\\"\""), args.end());
}

TEST(Netgame, ZandronumOffersEveryModeInTheOrderOfTheList) {
    using enum GameType;

    const std::vector want{
            Coop,
            Survival,
            Invasion,
            Deathmatch,
            AltDeathmatch,
            TeamDeathmatch,
            Duel,
            Terminator,
            LastManStanding,
            TeamLastManStanding,
            Possession,
            TeamPossession,
            TeamGame,
            CaptureTheFlag,
            OneFlagCtf,
            Skulltag,
            Domination,
    };

    EXPECT_EQ(offered("zandronum"), want);
    EXPECT_EQ(offered("skulltag"), want);
}

TEST(Netgame, EachZandronumModeIsHostedWithItsOwnSwitch) {
    using enum GameType;

    const std::vector<std::pair<GameType, Strings>> modes{
            {Survival, {"+survival", "1"}},
            {Invasion, {"+invasion", "1"}},
            {Duel, {"-duel"}},
            {Terminator, {"-terminator"}},
            {LastManStanding, {"-lastmanstanding"}},
            {TeamLastManStanding, {"-teamlms"}},
            {Possession, {"-possession"}},
            {TeamPossession, {"-teampossession"}},
            {TeamGame, {"-teamgame"}},
            {CaptureTheFlag, {"-ctf"}},
            {OneFlagCtf, {"-oneflagctf"}},
            {Skulltag, {"-skulltag"}},
            {Domination, {"+domination", "1"}},
    };

    for (const auto &[type, spelled] : modes) {
        Strings want = spelled;

        want.insert(want.end(), {"-host", "4", "+sv_maxplayers", "4"});

        EXPECT_EQ(argumentsOf("zandronum", hosting(type)), want) << spelled.front();
        EXPECT_EQ(played("gzdoom", type), type == Survival || type == Invasion ? Coop : Deathmatch) << spelled.front();
    }
}

TEST(Netgame, AHostPassesOnlyTheLimitsItsGameTypeReads) {
    using Dialect::Feature;
    using enum GameType;

    const auto passed = [](const char *file, const GameType type) {
        MultiplayerSettings mp = hosting(type);

        mp.weapons = Weapons::Instagib;

        for (const Feature each : {
                     Feature::fragLimit,
                     Feature::pointLimit,
                     Feature::winLimit,
                     Feature::duelLimit,
                     Feature::waveLimit,
                     Feature::lives,
                     Feature::timeLimit,
             }) {
            mp.setText(each, "7");
        }

        Strings out;

        for (const std::string &each : argumentsOf(file, mp)) {
            if (each.ends_with("limit") || each.ends_with("lives") || each == "+instagib") {
                out.push_back(each);
            }
        }

        return out;
    };

    EXPECT_EQ(passed("gzdoom", Coop), Strings{});
    EXPECT_EQ(passed("gzdoom", TeamDeathmatch), (Strings{"fraglimit", "timelimit"}));
    EXPECT_EQ(passed("zandronum", Coop), (Strings{"timelimit"}));
    EXPECT_EQ(passed("zandronum", Survival), (Strings{"+sv_maxlives"}));
    EXPECT_EQ(passed("zandronum", Invasion), (Strings{"+wavelimit", "+sv_maxlives"}));
    EXPECT_EQ(passed("zandronum", Duel), (Strings{"+instagib", "fraglimit", "timelimit", "+duellimit"}));
    EXPECT_EQ(passed("zandronum", LastManStanding), (Strings{"+instagib", "timelimit", "+winlimit", "+sv_maxlives"}));
    EXPECT_EQ(passed("zandronum", TeamLastManStanding), (Strings{"+instagib", "+winlimit", "+sv_maxlives"}));
    EXPECT_EQ(passed("zandronum", Domination), (Strings{"+instagib", "timelimit", "+pointlimit"}));
}

TEST(Netgame, AServerTakesItsNamePasswordsAndListing) {
    MultiplayerSettings mp = hosting(GameType::Coop, 8);

    mp.maxPlayers = 4;
    mp.unlisted = true;
    mp.noBroadcast = true;
    mp.upnp = true;
    mp.setText(Dialect::Feature::serverName, "Phobos base");
    mp.setText(Dialect::Feature::password, "hunter22");
    mp.setText(Dialect::Feature::joinPassword, "-letmein");

    EXPECT_EQ(argumentsOf("zandronum", mp),
              (Strings{"-host",
                       "8",
                       "+sv_maxplayers",
                       "4",
                       "+sv_hostname",
                       "Phobos base",
                       "+sv_password",
                       "hunter22",
                       "+sv_forcepassword",
                       "1",
                       "+sv_joinpassword \"-letmein\"",
                       "+sv_forcejoinpassword",
                       "1",
                       "-private",
                       "-nobroadcast",
                       "-upnp"}));
    EXPECT_EQ(argumentsOf("gzdoom", mp), (Strings{"-host", "8"}));
}

TEST(Netgame, AZandronumClientAnswersWithThePasswords) {
    MultiplayerSettings mp = joining("10.0.0.9");

    mp.setText(Dialect::Feature::serverName, "Phobos");
    mp.setText(Dialect::Feature::password, "hunter22");
    mp.setText(Dialect::Feature::joinPassword, "letmein");

    EXPECT_EQ(argumentsOf("zandronum", mp),
              (Strings{"-connect", "10.0.0.9", "+cl_password", "hunter22", "+cl_joinpassword", "letmein"}));
    EXPECT_EQ(argumentsOf("gzdoom", mp), (Strings{"-join", "10.0.0.9"}));
}

TEST(Netgame, AServerWithoutAPlayerLimitLiftsTheOneThePortSaved) {
    MultiplayerSettings mp = hosting(GameType::Coop, 8);

    mp.maxPlayers = 4;

    EXPECT_EQ(argumentsOf("zandronum", mp), (Strings{"-host", "8", "+sv_maxplayers", "4"}));

    mp.maxPlayers = 0;

    EXPECT_EQ(argumentsOf("zandronum", mp), (Strings{"-host", "8", "+sv_maxplayers", "8"}));
}

TEST(Netgame, ACooperativeModeAPortLacksPlaysAsCoop) {
    EXPECT_EQ(played("uzdoom", GameType::Survival), GameType::Coop);
    EXPECT_EQ(played("chocolate-doom", GameType::Invasion), GameType::Coop);
    EXPECT_EQ(played("chocolate-strife", GameType::Survival), GameType::Deathmatch) << "Strife has no co-op";
    EXPECT_EQ(played("uzdoom", GameType::Duel), GameType::Deathmatch);
}

TEST(Netgame, UzdoomPassesOnePasswordOnBothSides) {
    MultiplayerSettings host = hosting(GameType::Coop, 2);
    MultiplayerSettings joiner = joining("10.0.0.9");

    for (MultiplayerSettings *each : {&host, &joiner}) {
        each->noVerification = true;
        each->setText(Dialect::Feature::password, "abc");
        each->setText(Dialect::Feature::joinPassword, "unread");
    }

    EXPECT_EQ(argumentsOf("uzdoom", host), (Strings{"-host", "2", "-password", "abc", "-noverification"}));
    EXPECT_EQ(argumentsOf("uzdoom", joiner), (Strings{"-join", "10.0.0.9", "-password", "abc"}));
    EXPECT_EQ(argumentsOf("gzdoom", host), (Strings{"-host", "2"}));
    EXPECT_EQ(argumentsOf("gzdoom", joiner), (Strings{"-join", "10.0.0.9"}));
}

TEST(Netgame, DuplicateTicsStayInsideTheLimitOfThePort) {
    const auto tics = [](const char *file, const int typed) {
        MultiplayerSettings mp = hosting(GameType::Coop, 2);

        mp.dup = typed;

        return argumentsOf(file, mp).back();
    };

    EXPECT_EQ(tics("uzdoom", 9), "3");
    EXPECT_EQ(tics("uzdoom", 2), "2");
    EXPECT_EQ(tics("gzdoom", 9), "5");
    EXPECT_EQ(tics("zdoom", 9), "5");
    EXPECT_EQ(tics("chocolate-doom", 9), "9");
    EXPECT_EQ(tics("woof", 9), "9");
}
