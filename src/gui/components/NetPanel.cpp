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
#include <array>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "ttk/draw/Glyphs.h"
#include "ttk/draw/Theme.h"
#include "ttk/toolkit/controls/Pill.h"
#include "ttk/toolkit/layout/Rule.h"
#include "ttk/toolkit/layout/Spacer.h"
#include "ttk/util/Desktop.h"

#include "core/config/Profile.h"
#include "core/launch/Netgame.h"
#include "gui/components/HostField.h"
#include "gui/components/NetPanel.h"
#include "gui/services/Filters.h"
#include "gui/state/State.h"

using namespace ttk;

namespace {

// -netmode takes a number, and -1 leaves it to the port.
constexpr int NETMODE_PORT = -1;

constexpr std::string_view SAVE_LEFT_OUT = "The save from the Saves panel is left out, since the port reads netgame "
                                           "saves only from the netgame save folder.";

struct Swatch {
    std::string_view name;
    std::string_view color;
};

// The team colors, which read well against every map.
constexpr std::array SWATCHES = {
        Swatch{.name = "Blue", .color = "#0000ff"},
        Swatch{.name = "Red", .color = "#ff0000"},
        Swatch{.name = "Green", .color = "#00ff00"},
        Swatch{.name = "Gold", .color = "#ffff00"},
        Swatch{.name = "Black", .color = "#000000"},
        Swatch{.name = "White", .color = "#ffffff"},
        Swatch{.name = "Orange", .color = "#ff8000"},
        Swatch{.name = "Purple", .color = "#ff00ff"},
};

// The ZDoom ports number their default teams in this order.
constexpr std::array TEAMS = {"Blue", "Red", "Green", "Gold", "Black", "White", "Orange", "Purple"};

constexpr int CUSTOM = static_cast<int>(SWATCHES.size());

std::string_view typeLabel(const GameType type) {
    switch (type) {
        case GameType::Coop:
            return "Co-op";
        case GameType::Deathmatch:
            return "Deathmatch";
        case GameType::AltDeathmatch:
            return "Alt deathmatch";
        case GameType::Deathmatch3:
            return "Deathmatch 3.0";
        case GameType::TeamDeathmatch:
            return "Team deathmatch";
        case GameType::Survival:
            return "Survival";
        case GameType::Invasion:
            return "Invasion";
        case GameType::Duel:
            return "Duel";
        case GameType::Terminator:
            return "Terminator";
        case GameType::LastManStanding:
            return "Last man standing";
        case GameType::TeamLastManStanding:
            return "Team last man standing";
        case GameType::Possession:
            return "Possession";
        case GameType::TeamPossession:
            return "Team possession";
        case GameType::TeamGame:
            return "Team game";
        case GameType::CaptureTheFlag:
            return "Capture the flag";
        case GameType::OneFlagCtf:
            return "One-flag CTF";
        case GameType::Skulltag:
            return "Skulltag";
        case GameType::Domination:
            return "Domination";
        case GameType::None:
            break;
    }

    return {};
}

std::vector<std::string> labelsOf(const std::vector<GameType> &types) {
    std::vector<std::string> out;

    out.reserve(types.size());

    for (const GameType type : types) {
        out.emplace_back(typeLabel(type));
    }

    return out;
}

// The server puts the word password in place of a shorter one.
constexpr size_t SHORTEST_PASSWORD = 5;

// A swatch, Custom for any other color, or -1 for none.
int swatchOf(const std::string &color) {
    if (color.empty()) {
        return -1;
    }

    const std::string normal = Netgame::playerColor(color);

    for (size_t at = 0; at < SWATCHES.size(); at++) {
        if (SWATCHES[at].color == normal) {
            return static_cast<int>(at);
        }
    }

    return CUSTOM;
}

}

namespace components {

using Dialect::Feature;

NetPanel::Typed NetPanel::typed(Widget *row, const Feature feature, const std::string &label, const double share) {
    Field *field = row->append(std::make_unique<Field>(
            label, [this, feature](const std::string &value) { _reach->config.panels().setNetText(feature, value); }));

    field->stretch = share;
    field->minWidth = 0.0;

    return {.feature = feature, .field = field};
}

void NetPanel::show(const std::span<const Typed> fields, const bool wanted) {
    const State::Cfg &cfg = State::get().cfg;

    for (const Typed &each : fields) {
        const std::string &text = cfg.netTexts.get(each.feature);

        each.field->set_visible(wanted && cfg.netFeatures.has(each.feature));

        if (each.field->text() != text) {
            each.field->set_text(text);
        }
    }
}

NetPanel::NetPanel(Reach *reach)
    : SummaryPanel("Multiplayer", [reach](const bool open) { reach->config.panels().setMultiplayerOpen(open); }),
      _reach(reach) {
    _role = tools()->append(std::make_unique<MultistateSwitch>([this](const int value) {
        const auto role = static_cast<NetRole>(value);

        follow_open();
        _reach->config.panels().setNetRole(role);
        _reach->config.panels().setMultiplayerOpen(role != NetRole::Alone);
    }));

    _role->set_options({
            {.value = static_cast<int>(NetRole::Alone), .label = "Off"},
            {.value = static_cast<int>(NetRole::Host), .label = "Host"},
            {.value = static_cast<int>(NetRole::Join), .label = "Join"},
    });

    // Last, so it sits against the far edge of the heading.
    _reset = tools()->append(std::make_unique<GlyphButton>(Glyphs::Glyph::Refresh, [this] {
        _reach->ask("Reset the multiplayer settings?",
                    "The side this profile is on, the game it opens and every address, limit and "
                    "flag under it go back to their defaults. The rest of the profile is "
                    "untouched.",
                    "Reset",
                    true,
                    [this] { _reach->config.panels().clearMultiplayer(); });
    }));

    _reset->size(Theme::control)->outlined();
    _reset->fixedWidth = Theme::control;

    Box *body = CollapsiblePanel::body();

    body->append(std::make_unique<Rule>());

    _note = body->append(std::make_unique<Label>());
    _note->font(400, Theme::fontSmall)->tone(&Theme::Palette::faint)->wrap();

    // Hosting.
    _hosting = body->append(std::make_unique<Wrap>());
    _hosting->spacing(20.0, 12.0);

    _gameType = _hosting->append(std::make_unique<Select>("Game type", [this](const int index) {
        if (index >= 0 && std::cmp_less(index, _typesOffered.size())) {
            _reach->config.panels().setGameType(_typesOffered[static_cast<size_t>(index)]);
        }
    }));

    _gameType->fixedWidth = 210.0;

    Box *weapons = _hosting->append(Box::column());

    weapons->spacing(6.0);
    weapons->append(std::make_unique<Label>("Weapons"))->section();

    _weapons = weapons->append(std::make_unique<MultistateSwitch>(
            [this](const int value) { _reach->config.panels().setWeapons(static_cast<Weapons>(value)); }));

    _weapons->set_options({
            {.value = static_cast<int>(Weapons::Normal), .label = "Normal"},
            {.value = static_cast<int>(Weapons::Instagib), .label = "Instagib"},
            {.value = static_cast<int>(Weapons::Buckshot), .label = "Buckshot"},
    });

    _players = _hosting->append(std::make_unique<Stepper>(
            "Players", [this](const int value) { _reach->config.panels().setPlayers(value); }));

    _players->editable()->tooltip("How many the game is opened for, this machine included")->fixedWidth = 170.0;

    _connections = _hosting->append(std::make_unique<Stepper>(
            "Connections", [this](const int value) { _reach->config.panels().setPlayers(value); }));

    _connections->editable()->tooltip("The most people the server lets in")->fixedWidth = 150.0;

    _playing = _hosting->append(std::make_unique<Stepper>(
            "Players", [this](const int value) { _reach->config.panels().setMaxPlayers(value); }));

    _playing->clearable(0, "All")->editable()->tooltip("The rest watch until a place is free")->fixedWidth = 150.0;

    _netPort = _hosting->append(std::make_unique<Field>(
            "Listen on port", [this](const std::string &value) { _reach->config.panels().setNetPort(value); }));

    _netPort->placeholder("Default")->mono();
    _netPort->fixedWidth = 160.0;

    Box *listing = _hosting->append(Box::column());

    listing->spacing(6.0);
    listing->append(std::make_unique<Label>("Listing"))->section();

    _listed = listing->append(
            std::make_unique<Toggle>("Public", [this](const bool on) { _reach->config.panels().setListed(on); }));

    _listed->hint = "Puts the game on the master server's list, where anyone can find it. Off "
                    "keeps it to whoever has the address";
    _listed->fixedHeight = Theme::control;

    _hostPassword = typed(_hosting, Feature::password, "Password to connect", 0.0);
    _hostPassword.field->placeholder("None")->fixedWidth = 200.0;

    Box *files = _hosting->append(Box::column());

    files->spacing(6.0);
    files->append(std::make_unique<Label>("Files"))->section();

    _noVerification = files->append(std::make_unique<Toggle>(
            "May differ", [this](const bool on) { _reach->config.panels().setNoVerification(on); }));

    _noVerification->hint = "Lets in players whose files do not match those of the host. The game may fall out of step";
    _noVerification->fixedHeight = Theme::control;

    // Joining.
    _joining = body->append(Box::row());
    _joining->spacing(12.0);

    _address = _joining->append(std::make_unique<HostField>(
            "Address of the game",
            [this](const std::string &value) { _reach->config.panels().setHost(value); },
            [this](const std::string &value) { _reach->config.panels().setNetPort(value); }));

    _address->stretch = 2.0;

    _answers = {
            typed(_joining, Feature::password, "Password to connect", 1.0),
            typed(_joining, Feature::joinPassword, "Password to play", 1.0),
    };

    for (const Typed &each : _answers) {
        each.field->placeholder("None");
    }

    // This player, on either side.
    _player = body->append(Box::row());
    _player->spacing(12.0)->cross(Box::Place::End);

    _playerName = _player->append(std::make_unique<Field>(
            "Player name", [this](const std::string &value) { _reach->config.panels().setPlayerName(value); }));

    _playerName->placeholder(Dialect::PORTS_OWN);
    _playerName->stretch = 1.0;
    _playerName->input()->hint = "The port keeps the name in its own settings once it is passed";

    _color = _player->append(std::make_unique<Select>("Color", [this](const int index) {
        _customColor = index == CUSTOM;

        if (index == CUSTOM) {
            const std::string now = State::get().cfg.playerColor;

            _reach->config.panels().setPlayerColor(now.empty() ? "#808080" : now);
        } else {
            _reach->config.panels().setPlayerColor(
                    index >= 0 && index < CUSTOM ? std::string(SWATCHES[static_cast<size_t>(index)].color) : "");
        }
    }));

    std::vector<std::string> swatches;

    swatches.reserve(SWATCHES.size() + 1);

    for (const Swatch &each : SWATCHES) {
        swatches.emplace_back(each.name);
    }

    swatches.emplace_back("Custom");

    _color->set_options(std::move(swatches));
    _color->placeholder(Dialect::PORTS_OWN)
            ->clearable()
            ->tooltip("The port keeps the color in its own settings once it is passed");
    _color->fixedWidth = 170.0;

    _hex = _player->append(std::make_unique<Field>(
            "Hex", [this](const std::string &value) { _reach->config.panels().setPlayerColor(value); }));

    _hex->placeholder("#rrggbb")->mono();
    _hex->fixedWidth = 120.0;

    _team = _player->append(
            std::make_unique<Select>("Team", [this](const int index) { _reach->config.panels().setTeam(index); }));

    _team->set_options(std::vector<std::string>(TEAMS.begin(), TEAMS.end()));
    _team->placeholder("Auto")->clearable();
    _team->fixedWidth = 150.0;

    // The rules of a hosted game.
    _rules = body->append(Box::column());
    _rules->spacing(12.0);

    _rules->append(std::make_unique<Rule>());
    _rules->append(std::make_unique<Label>("Rules of the game"))->section();

    Box *limits = _rules->append(Box::row());

    limits->spacing(12.0)->cross(Box::Place::Start);

    _limits = {
            typed(limits, Feature::fragLimit, "Frag limit", 1.0),
            typed(limits, Feature::pointLimit, "Point limit", 1.0),
            typed(limits, Feature::winLimit, "Win limit", 1.0),
            typed(limits, Feature::duelLimit, "Duel limit", 1.0),
            typed(limits, Feature::waveLimit, "Wave limit", 1.0),
            typed(limits, Feature::lives, "Lives", 1.0),
            typed(limits, Feature::timeLimit, "Time limit", 1.0),
    };

    for (const Typed &each : _limits) {
        each.field->placeholder(each.feature == Feature::lives ? Dialect::PORTS_OWN : "None")->mono();
    }

    _limits.back().field->note("In minutes");

    _savegame = _rules->append(std::make_unique<Field>(
            "Start from a save", [this](const std::string &value) { _reach->config.panels().setSavegame(value); }));

    _savegame->placeholder("None · the game starts at its first map")->mono();

    _savegame->icon(Glyphs::Glyph::Folder, "Browse", [this] {
        // A save picked from anywhere else would never be found, so the folder is shown instead.
        if (const std::string &folder = State::get().cfg.netSaveFolder; !folder.empty()) {
            std::error_code code;
            std::filesystem::create_directories(folder, code);
            Desktop::open(folder);

            return;
        }

        _reach->files.open("Select a save game",
                           Filters::save(State::get().cfg.netSaveExt),
                           false,
                           false,
                           false,
                           LastDir::SAVE,
                           Picked::first([this](const std::string &path) {
                               _reach->config.panels().setSavegame(path);
                               _reach->touch();
                           }));
    });

    _saveClash = _rules->append(std::make_unique<Label>(""));

    _saveClash->font(400, Theme::fontSmall)->tone(&Theme::Palette::warning)->wrap();

    // The server a Zandronum host starts.
    _serverRows = body->append(Box::column());
    _serverRows->spacing(12.0);

    _serverRows->append(std::make_unique<Rule>());
    _serverRows->append(std::make_unique<Label>("Server"))->section();

    Box *named = _serverRows->append(Box::row());

    named->spacing(12.0)->cross(Box::Place::Start);

    // The port saves all three in its settings, so an empty field leaves what it has.
    _server = {
            typed(named, Feature::serverName, "Name", 2.0),
            typed(named, Feature::password, "Password to connect", 1.0),
            typed(named, Feature::joinPassword, "Password to play", 1.0),
    };

    for (const Typed &each : _server) {
        each.field->placeholder(Dialect::PORTS_OWN);
    }

    Wrap *reachable = _serverRows->append(std::make_unique<Wrap>());

    reachable->spacing(24.0, 12.0);

    _onMaster = reachable->append(std::make_unique<Toggle>(
            "List on the master server", [this](const bool on) { _reach->config.panels().setUnlisted(!on); }));
    _onLan = reachable->append(std::make_unique<Toggle>(
            "Announce on the local network", [this](const bool on) { _reach->config.panels().setNoBroadcast(!on); }));
    _upnp = reachable->append(std::make_unique<Toggle>("Open the port on the router (UPnP)",
                                                       [this](const bool on) { _reach->config.panels().setUpnp(on); }));

    // The connection, which folds on its own.
    _tuning = body->append(Box::column());
    _tuning->spacing(12.0);

    _tuning->append(std::make_unique<Rule>());

    _tuningHead = _tuning->append(std::make_unique<DisclosureHeading>("Connection", [this] {
        State::get().nav.tuning = !State::get().nav.tuning;

        _reach->touch();
    }));

    Box *knobs = _tuningHead->body()->append(Box::row());

    knobs->spacing(20.0)->cross(Box::Place::End);

    Box *mode = knobs->append(Box::column());

    mode->spacing(6.0);
    mode->append(std::make_unique<Label>("Net mode"))->section();

    _netmode = mode->append(
            std::make_unique<MultistateSwitch>([this](const int value) { _reach->config.panels().setNetmode(value); }));

    _netmode->set_options({
            {.value = NETMODE_PORT, .label = std::string(Dialect::PORTS_OWN)},
            {.value = 0, .label = "Peer to peer"},
            {.value = 1, .label = "Client/server"},
    });

    _dup = knobs->append(std::make_unique<Stepper>("Duplicate tics",
                                                   [this](const int value) { _reach->config.panels().setDup(value); }));

    _dup->clearable(0, "Off")->editable()->tooltip(
            "Sends each tic more than once, which trades bandwidth for a connection that "
            "drops packets");
    _dup->fixedWidth = 170.0;

    Box *extra = knobs->append(Box::column());

    extra->spacing(6.0);
    extra->append(std::make_unique<Label>("Extra tic"))->section();

    _extratic = extra->append(std::make_unique<MultistateSwitch>(
            [this](const int value) { _reach->config.panels().setExtratic(value != 0); }));

    _extratic->set_options({{.value = 0, .label = "Off"}, {.value = 1, .label = "On"}});

    knobs->append(std::make_unique<Spacer>());
}

std::string NetPanel::summary() {
    const State::Cfg &cfg = State::get().cfg;
    const Dialect::Features &features = cfg.netFeatures;

    if (cfg.netRole == NetRole::Alone) {
        return "Off · this profile launches a single player game";
    }

    if (cfg.netUnsupported) {
        return "not a side this port takes";
    }

    if (cfg.netRole == NetRole::Host) {
        const std::string_view who = features.has(Feature::hostsServer) ? " connections" : " players";

        return (features.has(Feature::hostPlayers) ? "for " + std::to_string(cfg.players).append(who)
                                                   : "open to others")
               + (cfg.netPort.empty() ? "" : ", on port " + cfg.netPort);
    }

    if (cfg.host.empty()) {
        return "no address yet";
    }

    return cfg.host + (cfg.netPort.empty() ? "" : ":" + cfg.netPort);
}

std::string NetPanel::tuningSummary() {
    const State::Cfg &cfg = State::get().cfg;
    const Dialect::Features &features = cfg.netFeatures;

    const int mode = features.has(Feature::netmode) ? cfg.netmode : NETMODE_PORT;
    const int dup = features.has(Feature::dup) ? cfg.dup : 0;
    const bool extra = features.has(Feature::extratic) && cfg.extratic;

    if (mode == NETMODE_PORT && dup <= 0 && !extra) {
        return "left to the port";
    }

    std::string said = mode == -1 ? "" : (mode == 0 ? "peer to peer" : "client/server");

    if (dup > 0) {
        said += (said.empty() ? "" : " · ") + std::to_string(dup) + "× tics";
    }

    if (extra) {
        said += (said.empty() ? "" : " · ") + std::string("extra tic");
    }

    return said;
}

void NetPanel::sync() {
    const State::Cfg &cfg = State::get().cfg;
    const Dialect::Features &features = cfg.netFeatures;

    set_visible(features.has(Feature::hosts) || features.has(Feature::joins));

    if (!visible()) {
        return;
    }

    const bool unsupported = cfg.netUnsupported;
    const bool broken = unsupported || (cfg.netRole == NetRole::Join && cfg.host.empty());

    set_open(cfg.multiplayerOpen);
    summarise(summary(), broken);

    pill()->set_visible(cfg.netRole != NetRole::Alone);
    pill()->set_text(cfg.netRole == NetRole::Join ? "Joining" : typeLabel(cfg.gameTypePlayed));
    pill()->kind(broken ? Pill::Kind::Warning : Pill::Kind::None);

    _role->set_current(static_cast<int>(cfg.netRole));
    _reset->set_enabled(cfg.multiplayerSet);
    _reset->tooltip(cfg.multiplayerSet ? "Put every multiplayer setting back to its default"
                                       : "Nothing here has been set");

    const bool hosting = cfg.netRole == NetRole::Host && !unsupported;
    const bool joining = cfg.netRole == NetRole::Join && !unsupported;

    const bool apart = !cfg.netSaveFolder.empty();
    const bool profileSave = cfg.saveEnabled && !cfg.saveFile.empty();

    _hosting->set_visible(hosting);
    _joining->set_visible(joining);

    show(_limits);
    show(_server);
    show(_answers);
    show({&_hostPassword, 1}, !features.has(Feature::hostsServer));

    const bool limited = std::ranges::any_of(_limits, [](const Typed &each) { return each.field->visible(); });

    _limits.front().field->parent()->set_visible(limited);
    _rules->set_visible(hosting && (limited || features.has(Feature::savegame)));
    _serverRows->set_visible(hosting && features.has(Feature::hostsServer));

    if (cfg.netRole == NetRole::Alone) {
        _note->set_visible(true);
        _note->set_text("This profile starts a game for one. Host opens a game other machines "
                        "can connect to; Join connects to one somebody else is running.");
        _note->tone(&Theme::Palette::faint);
    } else if (unsupported) {
        _note->set_visible(true);
        _note->set_text(cfg.netRole == NetRole::Host ? "This port opens no game of its own: a server program beside it "
                                                       "does, and the port joins that. Nothing under here reaches the "
                                                       "launch."
                                                     : "This port has no way to join a game, so nothing under here "
                                                       "reaches the launch.");
        _note->tone(&Theme::Palette::warning);
    } else if (joining && apart && profileSave && !cfg.host.empty()) {
        _note->set_visible(true);
        _note->set_text(SAVE_LEFT_OUT);
        _note->tone(&Theme::Palette::warning);
    } else if (joining) {
        _note->set_visible(true);
        _note->set_text(cfg.host.empty() ? "Without an address there is nothing to join, and the profile "
                                           "launches a single player game."
                        : features.has(Feature::player) ? "How the game is played is the host's to decide. What is set "
                                                          "below goes along with this player."
                                                        : "How the game is played is the host's to decide, so "
                                                          "there is nothing else to set on this side.");
        _note->tone(cfg.host.empty() ? &Theme::Palette::warning : &Theme::Palette::faint);
    } else if (cfg.serverHosted) {
        _note->set_visible(true);
        _note->set_text("This port starts a server when it hosts, and plays no game itself. To play, join it from "
                        "another profile.");
        _note->tone(&Theme::Palette::faint);
    } else {
        _note->set_visible(false);
    }

    if (cfg.gameTypes != _typesOffered) {
        _typesOffered = cfg.gameTypes;
        _gameType->set_options(labelsOf(_typesOffered));
    }

    const auto type = std::ranges::find(_typesOffered, cfg.gameTypePlayed);

    _gameType->set_current(type == _typesOffered.end() ? -1 : static_cast<int>(type - _typesOffered.begin()));

    _weapons->parent()->set_visible(features.has(Feature::instagib));
    _weapons->set_current(static_cast<int>(cfg.weapons));

    const int swatch = swatchOf(cfg.playerColor);

    // Picking Custom keeps the hex field open, even while it is empty or holds a preset's color.
    if (_colorProfile != cfg.profileKey) {
        _colorProfile = cfg.profileKey;
        _customColor = swatch == CUSTOM;
    } else if (swatch == CUSTOM) {
        _customColor = true;
    }

    const int shown = _customColor ? CUSTOM : swatch;

    _player->set_visible(features.has(Feature::player) && (hosting || joining));

    if (_playerName->text() != cfg.playerName) {
        _playerName->set_text(cfg.playerName);
    }

    _color->set_current(shown);
    _hex->set_visible(shown == CUSTOM);

    if (shown == CUSTOM && _hex->text() != cfg.playerColor) {
        _hex->set_text(cfg.playerColor);
    }

    _team->set_visible(features.has(Feature::teamPick) && (joining || cfg.gameType == GameType::TeamDeathmatch));
    _team->set_current(cfg.team);
    _team->tooltip(joining ? "Counts only when the host plays team deathmatch" : "The side this player takes");

    const bool server = features.has(Feature::hostsServer);

    _players->set_visible(features.has(Feature::hostPlayers) && !server);
    _connections->set_visible(server);
    _playing->set_visible(features.has(Feature::maxPlayers));

    for (Stepper *each : {_players, _connections, _playing}) {
        each->range(cfg.playerRange.least, cfg.playerRange.most);
    }

    _players->set_value(cfg.players);
    _connections->set_value(cfg.players);
    _playing->set_value(cfg.maxPlayers);

    const auto noted = [&cfg](const Typed &each, const std::string_view otherwise) {
        const size_t length = cfg.netTexts.get(each.feature).size();

        each.field->note(length > 0 && length < SHORTEST_PASSWORD ? "Too short, the server would use \"password\""
                                                                  : otherwise);
    };

    noted(_server[1], "Five characters or more");
    noted(_server[2], "Without it people can only watch");

    _onMaster->set_checked(!cfg.unlisted);
    _onLan->set_checked(!cfg.noBroadcast);
    _upnp->set_visible(features.has(Feature::upnp));
    _upnp->set_checked(cfg.upnp);

    _noVerification->parent()->set_visible(features.has(Feature::noVerification));
    _noVerification->set_checked(cfg.noVerification);

    _listed->parent()->set_visible(features.has(Feature::hostListed));
    _listed->set_checked(cfg.listed);

    if (_netPort->text() != cfg.netPort) {
        _netPort->set_text(cfg.netPort);
    }

    _address->set(cfg.host, cfg.netPort);

    _savegame->set_visible(features.has(Feature::savegame));
    _savegame->set_icon_hint(apart ? "Open the netgame save folder" : "Browse");

    if (apart) {
        _savegame->note("Everyone who joins starts in this save. The port reads netgame saves only from the "
                        "netgame save folder, which has one subfolder per game. Type the name of a save from the "
                        "subfolder for this game.");
    } else if (cfg.netSaveByName) {
        _savegame->note("Everyone who joins starts in this save. The port looks the name up in the save folder.");
    } else {
        _savegame->note("Everyone who joins starts in this save.");
    }

    _saveClash->set_text(apart ? SAVE_LEFT_OUT
                               : "The Saves panel names a save too. A port loads only one, and the save from the "
                                 "Saves panel wins.");
    _saveClash->set_visible(features.has(Feature::savegame) && profileSave && (apart || !cfg.savegame.empty()));

    if (_savegame->text() != cfg.savegame) {
        _savegame->set_text(cfg.savegame);
    }

    const bool tunable =
            cfg.netRole != NetRole::Alone && !unsupported
            && (features.has(Feature::extratic) || features.has(Feature::netmode) || features.has(Feature::dup));

    const bool turned = State::get().nav.tuning;

    _tuning->set_visible(tunable);

    _tuningHead->set_open(turned);
    _tuningHead->set_said(turned ? std::string() : tuningSummary());

    _netmode->parent()->set_visible(features.has(Feature::netmode));
    _netmode->set_current(std::clamp(cfg.netmode, NETMODE_PORT, 1));

    _dup->set_visible(features.has(Feature::dup));
    _dup->range(cfg.dupRange.least, cfg.dupRange.most);
    _dup->set_value(cfg.dup);

    _extratic->parent()->set_visible(features.has(Feature::extratic));
    _extratic->set_current(cfg.extratic ? 1 : 0);
}

}
