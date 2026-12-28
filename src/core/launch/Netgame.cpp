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
#include <array>
#include <cctype>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "ttk/system/Text.h"

#include "core/config/NetTexts.h"
#include "core/launch/Netgame.h"
#include "core/launch/Storage.h"

namespace Netgame {

using Dialect::Feature;

namespace {

std::string withoutPort(const std::string &host) {
    size_t end = host.size();

    while (end > 0 && std::isspace(static_cast<unsigned char>(host[end - 1])) != 0) {
        --end;
    }

    size_t at = end;

    while (at > 0 && std::isdigit(static_cast<unsigned char>(host[at - 1])) != 0) {
        --at;
    }

    return host.substr(0, at > 0 && host[at - 1] == ':' ? at - 1 : end);
}

// A game type besides co-op, in the order of the list.
struct Mode {
    GameType type;
    Feature feature;
    Dialect::Features reads;
};

constexpr std::array MODES = [] {
    using enum Dialect::Feature;
    using enum GameType;

    constexpr Dialect::Features ARMED = instagib | buckshot;
    constexpr Dialect::Features FRAGS = ARMED | fragLimit | timeLimit;
    constexpr Dialect::Features POINTS = ARMED | pointLimit | timeLimit;
    constexpr Dialect::Features ROUNDS = ARMED | winLimit | lives;

    return std::to_array<Mode>({
            {Survival, survival, lives},
            {Invasion, invasion, waveLimit | lives},
            {Deathmatch, deathmatch, FRAGS},
            {AltDeathmatch, altDeathmatch, FRAGS},
            {Deathmatch3, deathmatch3, FRAGS},
            {TeamDeathmatch, teams, FRAGS},
            {Duel, duel, FRAGS | duelLimit},
            {Terminator, terminator, FRAGS},
            {LastManStanding, lastManStanding, ROUNDS | timeLimit},
            {TeamLastManStanding, teamLms, ROUNDS},
            {Possession, possession, POINTS},
            {TeamPossession, teamPossession, POINTS},
            {TeamGame, teamGame, POINTS},
            {CaptureTheFlag, captureTheFlag, POINTS},
            {OneFlagCtf, oneFlagCtf, POINTS},
            {Skulltag, skulltagMode, POINTS},
            {Domination, domination, POINTS},
    });
}();

// Everything some game type reads and another does not.
constexpr Dialect::Features MODE_READS = [] {
    Dialect::Features out;

    for (const Mode &mode : MODES) {
        out |= mode.reads;
    }

    return out;
}();

// Null for co-op and for none.
const Mode *modeOf(const GameType type) {
    // NOLINTNEXTLINE(readability-qualified-auto): the MSVC array iterator is a class, not a pointer.
    const auto found = std::ranges::find(MODES, type, &Mode::type);

    return found == MODES.end() ? nullptr : &*found;
}

// The limits and weapon choices the port reads in the game type.
Dialect::Features reads(const GameType type, const Dialect::Traits &traits) {
    if (const Mode *mode = modeOf(type); mode != nullptr) {
        return traits.features & mode->reads;
    }

    return type == GameType::Coop && traits.has(Feature::coopTimeLimit) ? Dialect::Features(Feature::timeLimit)
                                                                        : Dialect::Features();
}

// A value that starts with a dash or a plus would end the + command, so it goes in one argument with it.
void addCvar(std::vector<std::string> &args, const std::string &name, const std::string &value) {
    if (value.starts_with('-') || value.starts_with('+')) {
        std::string quoted;

        for (const char each : value) {
            quoted += each == '"' ? std::string("\\\"") : std::string(1, each);
        }

        args.push_back("+" + name + " \"" + quoted + "\"");

        return;
    }

    args.push_back("+" + name);
    args.push_back(value);
}

// Text that goes to a cvar or a switch as typed. Returns whether it went.
bool addText(std::vector<std::string> &args,
             const Dialect::Traits &traits,
             const Feature feature,
             const std::string &value) {
    if (value.empty() || !traits.has(feature)) {
        return false;
    }

    const std::string_view name = Dialect::arg(traits, feature).name;

    if (!name.starts_with('+')) {
        return Dialect::add(args, traits, feature, value);
    }

    addCvar(args, std::string(name.substr(1)), value);

    return true;
}

void addServer(std::vector<std::string> &args, const MultiplayerSettings &mp, const Dialect::Traits &traits) {
    addText(args, traits, Feature::serverName, mp.text(Feature::serverName));

    if (addText(args, traits, Feature::password, mp.text(Feature::password))) {
        Dialect::add(args, traits, Feature::forcePassword);
    }

    if (addText(args, traits, Feature::joinPassword, mp.text(Feature::joinPassword))) {
        Dialect::add(args, traits, Feature::forceJoinPassword);
    }

    if (mp.noVerification) {
        Dialect::add(args, traits, Feature::noVerification);
    }

    if (mp.unlisted) {
        Dialect::add(args, traits, Feature::unlisted);
    }

    if (mp.noBroadcast) {
        Dialect::add(args, traits, Feature::noBroadcast);
    }

    if (mp.upnp) {
        Dialect::add(args, traits, Feature::upnp);
    }
}

std::filesystem::path addHost(std::vector<std::string> &args,
                              const MultiplayerSettings &mp,
                              const Dialect::Traits &traits,
                              const std::filesystem::path &save) {
    const GameType type = played(mp.gameType, traits);

    // +teamplay counts only in a deathmatch.
    if (type == GameType::TeamDeathmatch) {
        Dialect::add(args, traits, Feature::deathmatch);
    }

    if (const Mode *mode = modeOf(type); mode != nullptr) {
        Dialect::add(args, traits, mode->feature);
    }

    if (mp.weapons != Weapons::Normal) {
        Dialect::add(args, traits, mp.weapons == Weapons::Instagib ? Feature::instagib : Feature::buckshot);
    }

    // -privateserver is -server without the master server listing.
    if (!Dialect::add(args, traits, Feature::hostPlayers, std::to_string(players(mp, traits)))) {
        Dialect::add(args, traits, mp.listed ? Feature::hostListed : Feature::hostUnlisted);
    }

    // The port saves the limit, so a server without one is told the count of its connections.
    const int most = maxPlayers(mp, traits);

    Dialect::add(args, traits, Feature::maxPlayers, std::to_string(most > 0 ? most : players(mp, traits)));

    if (!mp.port.empty()) {
        Dialect::add(args, traits, Feature::netPort, mp.port);
    }

    for (const NetTexts::Text &text : NetTexts::ALL) {
        if (MODE_READS.has(text.feature) && !mp.text(text.feature).empty()) {
            Dialect::add(args, traits, text.feature, mp.text(text.feature));
        }
    }

    addServer(args, mp, traits);

    // Ports read only the first -loadgame, and the profile's own save may already be on the line.
    if (!traits.has(Feature::savegame) || mp.savegame.empty() || !save.empty()) {
        return {};
    }

    std::string named = Storage::loadName(mp.savegame, traits.loads);

    return !named.empty() && Dialect::add(args, traits, Feature::loadgame, std::move(named))
                   ? std::filesystem::path(mp.savegame)
                   : std::filesystem::path();
}

void addPlayer(std::vector<std::string> &args,
               const MultiplayerSettings &mp,
               const Dialect::Traits &traits,
               const bool hosting) {
    if (!traits.has(Feature::player)) {
        return;
    }

    if (!mp.playerName.empty()) {
        addCvar(args, "name", mp.playerName);
    }

    if (const std::string color = playerColor(mp.playerColor); !color.empty()) {
        addCvar(args, "color", color);

        if (traits.has(Feature::colorSet)) {
            addCvar(args, "colorset", "-1");
        }
    }

    // A joining player cannot know whether the host plays teams, so the pick goes along anyway.
    if (traits.has(Feature::teamPick) && mp.team >= 0 && (!hosting || mp.gameType == GameType::TeamDeathmatch)) {
        addCvar(args, "team", std::to_string(mp.team));
    }
}

bool offers(const GameType type, const Dialect::Traits &traits) {
    if (type == GameType::Coop) {
        return !traits.has(Feature::alwaysDeathmatch);
    }

    const Mode *mode = modeOf(type);

    return mode != nullptr && traits.has(mode->feature);
}

void addTuning(std::vector<std::string> &args, const MultiplayerSettings &mp, const Dialect::Traits &traits) {
    if (mp.extratic) {
        Dialect::add(args, traits, Feature::extratic);
    }

    if (mp.netmode != -1) {
        Dialect::add(args, traits, Feature::netmode, std::to_string(mp.netmode));
    }

    if (const int tics = dup(mp, traits); tics > 0) {
        Dialect::add(args, traits, Feature::dup, std::to_string(tics));
    }
}

}

std::string playerColor(const std::string &typed) {
    const std::string trimmed = ttk::Text::trim(typed);
    const std::string_view digits = std::string_view(trimmed).substr(trimmed.starts_with('#') ? 1 : 0);

    if (digits.size() != 6 || !std::ranges::all_of(digits, [](const char each) {
            return std::isxdigit(static_cast<unsigned char>(each)) != 0;
        })) {
        return {};
    }

    return "#" + ttk::Text::lower(digits);
}

bool unsupported(const Profile &profile, const Dialect::Traits &traits) {
    const MultiplayerSettings &mp = profile.multiplayer;

    return mp.gameType != GameType::None && !traits.has(mp.players > 0 ? Feature::hosts : Feature::joins);
}

bool inPlay(const Profile &profile, const Dialect::Traits &traits) {
    const MultiplayerSettings &mp = profile.multiplayer;

    return mp.gameType != GameType::None && !unsupported(profile, traits) && (mp.players > 0 || !mp.host.empty());
}

bool joins(const Profile &profile, const Dialect::Traits &traits) {
    return inPlay(profile, traits) && profile.multiplayer.players <= 0;
}

bool recordsClientDemo(const Profile &profile, const Dialect::Traits &traits) {
    return profile.replay.mode == ReplayMode::Record && traits.has(Feature::clientDemo) && joins(profile, traits);
}

std::vector<GameType> gameTypes(const Dialect::Traits &traits) {
    std::vector<GameType> out;

    if (offers(GameType::Coop, traits)) {
        out.push_back(GameType::Coop);
    }

    for (const Mode &mode : MODES) {
        if (traits.has(mode.feature)) {
            out.push_back(mode.type);
        }
    }

    return out;
}

GameType played(const GameType picked, const Dialect::Traits &traits) {
    if (picked == GameType::None || offers(picked, traits) || !traits.has(Feature::deathmatch)) {
        return picked;
    }

    const bool cooperative = picked == GameType::Survival || picked == GameType::Invasion;

    return cooperative && offers(GameType::Coop, traits) ? GameType::Coop : GameType::Deathmatch;
}

int players(const MultiplayerSettings &mp, const Dialect::Traits &traits) {
    const Dialect::Range limit = Dialect::arg(traits, Feature::hostPlayers).range;

    return mp.players > 0 && limit.least < limit.most ? std::clamp(mp.players, limit.least, limit.most) : mp.players;
}

int dup(const MultiplayerSettings &mp, const Dialect::Traits &traits) {
    return std::clamp(mp.dup, 0, Dialect::arg(traits, Feature::dup).range.most);
}

int maxPlayers(const MultiplayerSettings &mp, const Dialect::Traits &traits) {
    return std::clamp(mp.maxPlayers, 0, Dialect::arg(traits, Feature::hostPlayers).range.most);
}

bool hostsServer(const Profile &profile, const Dialect::Traits &traits) {
    return traits.has(Feature::hostsServer) && inPlay(profile, traits) && profile.multiplayer.players > 0;
}

Dialect::Features leftOut(const Profile &profile, const Dialect::Traits &traits) {
    if (hostsServer(profile, traits)) {
        return SERVER_LEAVES_OUT;
    }

    return traits.has(Feature::clientStartsMap) && joins(profile, traits) ? CLIENT_LEAVES_OUT : Dialect::Features();
}

Dialect::Traits launched(const Profile &profile, Dialect::Traits traits) {
    const MultiplayerSettings &mp = profile.multiplayer;
    const Dialect::Features read = reads(played(mp.gameType, traits), traits);

    traits.features &= ~leftOut(profile, traits);

    if (inPlay(profile, traits) && mp.players > 0) {
        traits.features &= ~MODE_READS | read;
    }

    return traits;
}

bool readsNetgameFolder(const Profile &profile, const Dialect::Traits &traits) {
    // A host of one starts no network, so the port reads the ordinary save folder.
    return traits.has(Feature::netgameFolder) && inPlay(profile, traits) && profile.multiplayer.players != 1;
}

std::filesystem::path arguments(std::vector<std::string> &args,
                                const Profile &profile,
                                const Dialect::Traits &asked,
                                const std::filesystem::path &save) {
    const MultiplayerSettings &mp = profile.multiplayer;
    const Dialect::Traits traits = launched(profile, asked);

    // A player count is what makes this side the host.
    const bool hosting = mp.players > 0;

    if (!inPlay(profile, traits)) {
        return {};
    }

    std::filesystem::path loaded;

    if (hosting) {
        loaded = addHost(args, mp, traits, save);
    } else {
        Dialect::add(args, traits, Feature::joins, mp.port.empty() ? mp.host : withoutPort(mp.host) + ":" + mp.port);
        addText(args, traits, Feature::clientPassword, mp.text(Feature::password));
        addText(args, traits, Feature::clientJoinPassword, mp.text(Feature::joinPassword));
    }

    addPlayer(args, mp, traits, hosting);
    addTuning(args, mp, traits);

    return loaded;
}

}
