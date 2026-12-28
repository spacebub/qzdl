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

#include <array>
#include <cstddef>
#include <cstdint>

namespace Dialect {

// What a port takes, as far as it is a yes or no. The form of a capability that comes in several
// is a value in Traits, and its bit says whether the port has it at all.
enum class Feature : std::uint8_t {
    // Runs inside DOSBox. Only the Engine and Config overloads of of() can tell.
    dos,

    // Clear when the name matched nothing and these are guesses.
    recognised,

    // Pre-Boom ports find the game through $DOOMWADDIR instead.
    iwad,
    skill,

    // -skill counts through the skills the ZDoom MAPINFO of the loaded files defines.
    mapinfoSkills,

    noMonsters,
    fast,
    warp,

    // Chocolate Doom's second config file.
    extraConfig,

    // Takes -config. A port without it keeps whatever config it writes on its own.
    configFile,

    // ZDoom's own.
    exec,
    map,

    // -warp takes a two digit map after the episode. The ZDoom family and Chocolate read one digit.
    longWarp,

    respawn,

    // Reads -loadgame, in the form Port::loads names.
    loadgame,

    // Takes a folder for its saves. Without it ZDL4 lists the saves where the port keeps them.
    saveFolder,

    pwads,
    deh,

    // Reads only the first patch after -deh, so the launch passes no other.
    onePatch,

    // Quits on a patch whose first line is none of the signatures Traits::patchHeader names.
    strictPatchHeader,

    // Opens a patch for writing though it only reads it, so a Flatpak needs the file writable.
    writesPatches,

    // Records and plays the demo of a profile. record follows from it.
    replays,
    playdemo,
    record,
    timedemo,
    fastdemo,

    // Stops on -record without -complevel. DSDA-Doom also takes the level a COMPLVL lump names.
    recordsWithComplevel,

    // Stops on -record without -skill. Continuing a demo with -recordfromto needs none.
    recordsWithSkill,

    // Stops on -recordfromto without -skill as well.
    continuesWithSkill,

    longtics,
    soloNet,

    // -record gets the name without .lmp, because the port appends .lmp to it or builds a numbered name from it as
    // given. The rest get the whole name, since they add .lmp only to a name without a dot in its last part, or write
    // the exact path.
    recordsBareName,

    // -record into a demo already there records into a numbered name beside it.
    numbersTakenDemo,

    // -record into a demo already there goes on from the last save stored in it.
    continuesTakenDemo,

    // At a vanilla complevel the demo already there is written over or refused, never gone on from.
    restartsVanillaDemo,

    // At a vanilla complevel -record stops on a demo already there.
    stopsOnVanillaDemo,

    // -record stops on a demo already there that holds no save to go on from.
    stopsWithoutSave,

    // A joining client skips -record and records a client demo. It adds .cld to a name without a dot in its last part.
    clientDemo,

    // -recordfromto. Some also insist on -complevel, which the demo header then overrides.
    continues,
    continueComplevel,

    // Writes levelstat.txt with a time per level.
    levelstat,

    pistolStart,

    // +sv_cheats. The rest allow cheats in single player anyway.
    cheats,

    nomusic,
    noAutoload,
    nosfx,

    // A port has both or neither.
    fullscreen,
    windowed,

    // The port saves the display choice, so it outlives the launch.
    displayKept,

    shotdir,

    // The netgame features follow from Port::netgame, except those a dialect decides one by one.
    hosts,
    joins,

    // -host with a player count, the ZDoom way to host.
    hostPlayers,

    // -server and -privateserver, the Chocolate way to host. The first lists the game on the master server.
    hostListed,
    hostUnlisted,

    netPort,
    deathmatch,
    altDeathmatch,

    // Every netgame is a deathmatch, so there is no co-op.
    alwaysDeathmatch,

    // A ZDoom family cvar.
    fragLimit,

    timeLimit,
    savegame,

    extratic,
    dup,

    // UZDoom dropped -netmode.
    netmode,

    // Deathmatch 3.0, with weapons that stay and items that respawn.
    deathmatch3,

    // ZDoom family userinfo: name, color and team.
    player,

    // The colorset cvar, which would otherwise win over the color.
    colorSet,

    teams,

    // +team, which Zandronum takes only once a client is in the game.
    teamPick,

    // In a netgame UZDoom reads saves only from its own netgame folder and ignores -savedir.
    netgameFolder,

    // Hosting starts a server that plays no game itself. The player count caps who may join.
    hostsServer,

    // A client handed a map or a skill starts a game of its own while it connects.
    clientStartsMap,

    // The game modes of Skulltag and Zandronum.
    survival,
    invasion,
    duel,
    terminator,
    lastManStanding,
    teamLms,
    possession,
    teamPossession,
    teamGame,
    captureTheFlag,
    oneFlagCtf,
    skulltagMode,
    domination,

    // Everyone gets one weapon, in any mode but the cooperative ones.
    instagib,
    buckshot,

    pointLimit,
    winLimit,
    duelLimit,
    waveLimit,
    lives,

    // The time limit ends a co-op map too. The rest read it only in deathmatch.
    coopTimeLimit,

    // Caps who plays at once, below the count that may connect.
    maxPlayers,

    serverName,

    // A server asks for the passwords only with the force switches set.
    password,
    forcePassword,
    joinPassword,
    forceJoinPassword,

    // What a client answers with.
    clientPassword,
    clientJoinPassword,

    // The host lets in players whose files differ.
    noVerification,

    unlisted,
    noBroadcast,
    upnp,

    coopSpawns,
    coopPreset,
    alwaysApplyDmflags,
    chainEpisodes,
    doubleAmmo,
    noCheats,
    noOptions,
    limitRemoving,
    vanillaMode,
    mbfBeta,
    stroller,
    flipLevels,
    flipWeapons,
    turbo,
    gameSpeed,
    dogs,

    // The flag words the port reads, in the order of Flags::Word.
    dmflags,
    dmflags2,
    dmflags3,
    zadmflags,
    lmsWeapons,
    lmsSpectators,
    compatflags,
    compatflags2,
    zacompatflags,

    // Compatibility words are saved in the port settings, so they outlive the launch.
    keepsCompatflags,

    // The port reads a flag word with strtol, which caps at 2^31 - 1 where long is 32 bits.
    signedWords,

    // Follows from Port::complevel. A release without it offers no levels.
    complevel,

    // On Windows the port prints to a pipe only when given -stdout.
    stdoutSwitch,

    // Reads compatflags bit 25 as compat_corpsegibs, not compat_vileghosts.
    corpseGibs,

    // Saves go in a folder per game below the save root.
    folderPerGame,

    // Freedoom 1, Freedoom 2 and FreeDM each save in a separate folder. Without it they save with the mission they
    // play, doom.wad or doom2.wad.
    freedoomFolders,

    // NERVE.WAD among the PWADs plays as a mission of its own when it gives the last MAP01 and MAP09.
    // MASTERLEVELS.WAD does the same with MAP01 and MAP21. Both save in unknown.wad. -nosideload and demo playback
    // stop this.
    pwadExpansions,

    // Recording a demo also stops the PWAD expansions.
    recordingStopsExpansions,

    // Off Windows the saves go in a savegames folder inside the folder the port keeps under home.
    savegamesSubfolder,

    // On Windows saves kept beside the program go in a Save folder.
    windowsSaveSubfolder,

    // On Windows a <name>_portable.ini beside the program holds the settings when it is there.
    portableIni,

    // On Windows only a <name>_portable.ini beside the program keeps settings and saves there.
    portableNeedsIni,

    // A savegame_dir setting in the config moves the saves.
    savegameDir,

    // A save_dir setting in the ZDoom ini moves the saves.
    saveDirSetting,

    // On Windows the port never uses the known folders. Settings and saves stay in the program folder, even under
    // Program Files.
    programFolderOnly,

    // Off Windows the settings sit in a dot folder in the home folder, such as ~/.skulltag. Without savesWhereRun
    // the saves go there too.
    homeDotFolder,

    // The saves land in the folder the port runs in, off Windows in a ~.<name> folder there. ZDoom 2.3 joins ~ and
    // the dot folder without a slash, so the tilde is never expanded.
    savesWhereRun,

    // The saves land in the program folder, whatever the platform.
    savesBesideProgram,

    // Eternity keeps saves in a user folder. Without it they go in the base folder, which holds the data the port
    // comes with.
    userFolder,

    // On Linux Eternity makes its user folder in the XDG config folder.
    userFolderInConfigHome,

    // On Linux Eternity looks for its base folder in the install folder before the folder beside the program.
    installedBaseFolder,

    // The save folder switch is ignored while the config keeps dsda_organized_saves on.
    organizedSavesWin,

    // The data root takes one of nine folder slots, so only seven add-on WADs nest below the game.
    dataRootTakesSlot,

    count,
};

struct Features {
    std::array<std::uint64_t, 3> words{};

    constexpr Features() = default;

    // NOLINTNEXTLINE(misc-explicit-constructor): a lone feature stands for a mask in the rows and in a | b.
    constexpr Features(const Feature one) {
        const auto at = static_cast<unsigned>(one);
        words[at / 64] = std::uint64_t{1} << (at % 64);
    }

    [[nodiscard]] constexpr bool has(const Feature one) const {
        const auto at = static_cast<unsigned>(one);

        return ((words[at / 64] >> (at % 64)) & 1U) != 0;
    }

    constexpr Features &operator|=(const Features other) {
        for (std::size_t at = 0; at < words.size(); ++at) {
            words[at] |= other.words[at];
        }

        return *this;
    }

    constexpr Features &operator&=(const Features other) {
        for (std::size_t at = 0; at < words.size(); ++at) {
            words[at] &= other.words[at];
        }

        return *this;
    }

    friend constexpr bool operator==(const Features &, const Features &) = default;
};

static_assert(static_cast<std::size_t>(Feature::count) <= Features().words.size() * 64, "every feature has a bit");

[[nodiscard]] constexpr Features operator|(Features left, const Features right) {
    return left |= right;
}

[[nodiscard]] constexpr Features operator|(const Feature left, const Feature right) {
    return Features(left) | Features(right);
}

[[nodiscard]] constexpr Features operator&(Features left, const Features right) {
    return left &= right;
}

[[nodiscard]] constexpr Features operator~(Features all) {
    for (std::uint64_t &word : all.words) {
        word = ~word;
    }

    return all;
}

}
