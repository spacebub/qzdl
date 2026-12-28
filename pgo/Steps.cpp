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
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "ttk/dialogs/ConfirmDialog.h"
#include "ttk/dialogs/DialogLayer.h"
#include "ttk/dialogs/FilePickerDialog.h"
#include "ttk/dialogs/PromptDialog.h"
#include "ttk/draw/Theme.h"
#include "ttk/toolkit/Event.h"
#include "ttk/toolkit/controls/Button.h"
#include "ttk/toolkit/controls/Check.h"
#include "ttk/toolkit/controls/Field.h"
#include "ttk/toolkit/controls/GlyphButton.h"
#include "ttk/toolkit/controls/MultistateSwitch.h"
#include "ttk/toolkit/controls/Select.h"
#include "ttk/toolkit/controls/Toggle.h"
#include "ttk/toolkit/layout/Scroll.h"
#include "ttk/toolkit/overlays/Menu.h"

#include "Steps.h"
#include "core/config/Config.h"
#include "core/config/Import.h"
#include "core/config/Options.h"
#include "core/config/Schema.h"
#include "core/config/Session.h"
#include "core/launch/Arguments.h"
#include "core/launch/Command.h"
#include "core/launch/Dialect.h"
#include "core/launch/Flags.h"
#include "core/launch/KnownPorts.h"
#include "core/launch/Storage.h"
#include "core/ports/Archive.h"
#include "core/ports/Catalog.h"
#include "core/ports/Detect.h"
#include "core/ports/Install.h"
#include "core/ports/Releases.h"
#include "core/util/Ansi.h"
#include "core/util/Ini.h"
#include "core/util/Md5.h"
#include "core/util/Sha256.h"
#include "core/wad/Artwork.h"
#include "core/wad/FileInfo.h"
#include "core/wad/MapFile.h"
#include "gui/components/AddonList.h"
#include "gui/components/AddonsPanel.h"
#include "gui/components/ArgumentsField.h"
#include "gui/components/BrowserBand.h"
#include "gui/components/CommandPanel.h"
#include "gui/components/EngineCard.h"
#include "gui/components/LibraryCard.h"
#include "gui/components/LogDock.h"
#include "gui/dialogs/AboutDialog.h"
#include "gui/dialogs/CommandDialog.h"
#include "gui/dialogs/CopyConfigDialog.h"
#include "gui/dialogs/EditCommandDialog.h"
#include "gui/dialogs/EntryDialog.h"
#include "gui/dialogs/EnvironmentDialog.h"
#include "gui/dialogs/FlagsDialog.h"
#include "gui/draw/Band.h"
#include "gui/model/ConfigBridge.h"
#include "gui/model/ProfileBridge.h"
#include "gui/pages/EnginesPage.h"
#include "gui/pages/LibraryPage.h"
#include "gui/pages/ProfilePage.h"
#include "gui/pages/SettingsPage.h"
#include "gui/services/Filters.h"
#include "gui/services/Runs.h"
#include "gui/state/State.h"
#include "support/Corpus.h"
#include "support/Fixtures.h"
#include "support/Sandbox.h"

namespace fs = std::filesystem;

namespace {

using components::EngineCard;
using components::LibraryCard;
using pgo::Drive;
using pgo::World;

// The space AddonList leaves above every section but the first.
constexpr double SECTION_GAP = 8.0;

// The options of the General section, flipped and put back.
constexpr std::array GENERAL_OPTIONS = {
        Dialect::Feature::pistolStart,
        Dialect::Feature::cheats,
        Dialect::Feature::noAutoload,
        Dialect::Feature::nomusic,
        Dialect::Feature::nosfx,
};

State::Cfg &cfg() {
    return State::get().cfg;
}

Config &config() {
    return Session::get().config();
}

ttk::Theme::Mode modeOf(const std::string &theme) {
    if (theme == ThemeMode::DARK) {
        return ttk::Theme::Mode::Dark;
    }

    if (theme == ThemeMode::LIGHT) {
        return ttk::Theme::Mode::Light;
    }

    return ttk::Theme::Mode::System;
}

// The ones on the shelf, not those the filter hides.
std::vector<LibraryCard *> cards(Drive &drive) {
    std::vector<LibraryCard *> shown = pgo::all<LibraryCard>(&drive.rig().library());

    std::erase_if(shown, [](const LibraryCard *card) { return !card->visible(); });

    return shown;
}

// A spot on a card clear of its play button and its badges.
BLPoint onCard(const LibraryCard *card) {
    const BLRect box = card->box();

    return BLPoint{box.x + (box.w / 2.0), box.y + 40.0};
}

// The corner the pointer rests in when it is off everything.
void park(Drive &drive) {
    drive.move(4.0, drive.canvas().height() - 4.0);
    drive.rest();
}

void act(Drive &drive, LibraryCard *card, const std::string &label) {
    for (const ttk::Menu::Row &row : card->actions) {
        if (row.label == label && !row.disabled) {
            card->triggered(row.action);

            return;
        }
    }

    drive.check(false, "the card offers " + label);
}

// Clicks the New group link in `from` and names the group. False when no prompt came.
bool newGroup(Drive &drive, ttk::Widget *from, const std::string &name) {
    const size_t prompts = drive.rig().prompts.size();

    if (const ttk::Label *link = pgo::captioned<ttk::Label>(from, "New group"); link != nullptr) {
        drive.click(link);
    }

    drive.check(drive.rig().prompts.size() > prompts, "groups: New group asks for a name");

    if (drive.rig().prompts.size() == prompts) {
        return false;
    }

    drive.rig().prompts.back().accepted(name);
    drive.rest();

    return true;
}

// The largest scrollable area in `from`, or null.
ttk::Scroll *scrollOf(ttk::Widget *from) {
    ttk::Scroll *found = nullptr;

    for (ttk::Scroll *each : pgo::all<ttk::Scroll>(from)) {
        if (each->scrollable() && (found == nullptr || each->box().h > found->box().h)) {
            found = each;
        }
    }

    return found;
}

// Whether any scrollable area in `from` is scrolled down.
bool scrolled(ttk::Widget *from) {
    return std::ranges::any_of(pgo::all<ttk::Scroll>(from),
                               [](const ttk::Scroll *each) { return each->scrollable() && each->offset() > 0.0; });
}

// Three notches down and back up over the largest scrollable area, each glide run
// to its end. A list inside the page takes the wheel over it, as it does for a player.
void scrollThrough(Drive &drive, ttk::Widget *from, const char *where) {
    const ttk::Scroll *scroll = scrollOf(from);

    if (scroll == nullptr) {
        return;
    }

    const BLPoint at = pgo::middle(scroll->box());

    for (int notch = 0; notch < 3; ++notch) {
        drive.wheel(-3.0, at.x, at.y);
        drive.turnFor(0.12);
    }

    drive.rest();
    drive.check(scrolled(from), std::string(where) + ": the wheel scrolled the page");

    for (int notch = 0; notch < 3; ++notch) {
        drive.wheel(3.0, at.x, at.y);
        drive.turnFor(0.12);
    }

    drive.rest();
}

// Across each box, `down` from its top, in steps a pointer makes between two frames.
void sweep(Drive &drive, const std::vector<BLRect> &boxes, const double down, const double step) {
    for (const BLRect &box : boxes) {
        const int count = static_cast<int>((box.w + 16.0) / step);

        for (int at = 0; at <= count; ++at) {
            drive.move(box.x - 8.0 + (at * step), box.y + down);
        }
    }
}

// Clicks the bottom bar `x` in from its left: on the strip, or on the row of run tabs the profile page puts under it.
void clickBar(Drive &drive, const double x, const bool runs = false) {
    const BLRect box = drive.rig().logs().box();
    const double strip = components::LogDock::STRIP;

    drive.click(box.x + x, runs ? box.y + strip + 15.0 : box.y + (strip / 2.0));
    drive.rest();
}

bool commandShown(Drive &drive) {
    const std::vector<components::CommandPanel *> panels = pgo::all<components::CommandPanel>(&drive.rig().logs());

    return !panels.empty() && panels.front()->visible();
}

void startup(Drive &drive, const World & /*world*/) {
    // As qzdl_gui.cpp and App::start: the session finds the user config, the saved
    // settings are applied, the services push it and the window settles.
    Session &session = Session::get();

    std::ignore = session.start({});

    const GeneralSettings &general = session.config().general;

    ttk::Theme::set_mode(modeOf(general.theme));

    State::get().nav.shelf = general.startView == StartView::Games ? State::Shelf::Games : State::Shelf::Profiles;

    drive.rig().config().reload();
    drive.rig().downloads().relist();
    drive.rig().go(State::Page::Library);
    drive.rig().ready();
    drive.rest();

    drive.check(cards(drive).size() == session.config().profiles.size(), "startup: a card per profile");
}

void idle(Drive &drive, const World & /*world*/) {
    drive.idle(static_cast<int>(drive.hz() * 2.0));
}

void libraryHover(Drive &drive, const World & /*world*/) {
    const std::vector<LibraryCard *> shelf = cards(drive);

    if (shelf.empty()) {
        return;
    }

    // Along the first rows, a card in a few frames and a pause on every third.
    for (size_t at = 0; at < shelf.size() && at < 9; ++at) {
        sweep(drive, {shelf[at]->box()}, shelf[at]->box().h * 0.45, 9.0);

        if (at % 3 == 0) {
            drive.idle(24);
        }
    }

    // Wandering inside one card, which is where the pointer spends most of its time.
    const BLRect box = shelf.front()->box();

    for (int step = 0; step < 48; ++step) {
        drive.move(box.x + 40.0 + (step * 3.0), box.y + 60.0 + ((step % 7) * 2.0));
    }

    drive.idle(30);
    park(drive);
}

void libraryScroll(Drive &drive, const World & /*world*/) {
    scrollThrough(drive, &drive.rig().library(), "library");
}

void libraryFilter(Drive &drive, const World & /*world*/) {
    const std::vector<ttk::Field *> fields = pgo::all<ttk::Field>(&drive.rig().library());

    if (fields.size() != 1) {
        drive.check(false, "library: one filter field");

        return;
    }

    const size_t whole = cfg().shelfProfiles.size();

    drive.ui().focus(fields.front()->input());
    drive.turn();
    drive.type("anci");
    drive.rest();

    drive.check(cfg().filter == "anci", "library: the filter follows the keys");

    if (whole > 1) {
        drive.check(cfg().shelfProfiles.size() < whole, "library: the filter narrowed the shelf");
    }

    for (int at = 0; at < 4; ++at) {
        drive.key(ttk::Code::Backspace);
    }

    drive.rest();
    drive.check(cfg().filter.empty(), "library: the filter cleared");

    drive.ui().focus(nullptr);
    drive.turn();
}

void libraryShelves(Drive &drive, const World & /*world*/) {
    State::get().nav.shelf = State::Shelf::Games;
    State::get().touch();
    drive.rest();

    const std::vector<LibraryCard *> games = cards(drive);

    drive.check(games.size() == config().iwads.size(), "library: a card per game");

    std::vector<BLRect> boxes;

    for (size_t at = 0; at < games.size() && at < 4; ++at) {
        boxes.push_back(games[at]->box());
    }

    sweep(drive, boxes, 40.0, 12.0);
    drive.idle(20);
    park(drive);

    State::get().nav.shelf = State::Shelf::Profiles;
    State::get().touch();
    drive.rest();
}

void libraryReorder(Drive &drive, const World & /*world*/) {
    std::vector<LibraryCard *> shelf = cards(drive);

    if (shelf.size() < 3 || !shelf.front()->draggable) {
        return;
    }

    const std::string first = config().profiles.front().name;
    const BLPoint from = onCard(shelf[0]);
    const BLRect onto = shelf[2]->box();

    drive.drag(from.x, from.y, onto.x + (onto.w / 2.0) + 30.0, from.y, 14);
    drive.rest();

    drive.check(config().profiles.front().name != first, "library: the drop reordered the profiles");

    // And back, so the sitting goes on with the shelf as it was.
    shelf = cards(drive);

    if (shelf.size() >= 3) {
        const BLPoint back = onCard(shelf[2]);
        const BLRect head = shelf[0]->box();

        drive.drag(back.x, back.y, head.x + (head.w / 2.0) - 30.0, back.y, 14);
        drive.rest();
    }

    // Grouped: a new group takes the first card, a card is carried from the ungrouped onto its band, and the band
    // folds and opens again. The group stays and the switch goes back off.
    ConfigBridge &bridge = drive.rig().config();

    bridge.settings().setGroupLibrary(true);
    drive.rest();

    if (!newGroup(drive, &drive.rig().library(), "Megawads")) {
        return;
    }

    const Group &made = config().profileGroups.back();

    bridge.library().dropProfile(0, 0, 0);
    drive.rest();

    const auto cardOf = [&drive](const int index) -> LibraryCard * {
        const std::string &name = cfg().shelfProfiles[static_cast<size_t>(index)].name;

        for (LibraryCard *card : cards(drive)) {
            if (card->title == name) {
                return card;
            }
        }

        return nullptr;
    };

    const std::vector<State::Section> &sections = cfg().shelfProfileSections;
    LibraryCard *held = sections.size() == 2 ? cardOf(0) : nullptr;
    LibraryCard *carried = sections.size() == 2 ? cardOf(sections[1].first) : nullptr;

    drive.check(held != nullptr && carried != nullptr, "library: the shelf shows the new group and the ungrouped");

    if (held == nullptr || carried == nullptr) {
        bridge.settings().setGroupLibrary(false);
        drive.rest();

        return;
    }

    const std::string name = carried->title;
    const BLPoint pick = onCard(carried);
    const BLPoint band{held->box().x + 200.0, held->box().y - Band::STRIP + (Band::LINE / 2.0)};

    drive.drag(pick.x, pick.y, band.x, band.y, 14);
    drive.rest();

    drive.check(std::ranges::count(config().profiles, made.id, [](const Profile &each) { return each.slot.group; }) == 2
                        && cfg().shelfProfiles[1].name == name,
                "library: the card carried onto the band joined the group");

    for (const bool folded : {true, false}) {
        drive.click(band.x, band.y);
        drive.rest();

        drive.check(made.collapsed == folded, "library: a click on the band folds and opens the group");
    }

    bridge.settings().setGroupLibrary(false);
    drive.rest();
}

void libraryActions(Drive &drive, const World & /*world*/) {
    std::vector<LibraryCard *> shelf = cards(drive);

    if (shelf.empty()) {
        return;
    }

    const size_t count = config().profiles.size();

    act(drive, shelf.front(), "Duplicate");
    drive.rest();

    shelf = cards(drive);

    drive.check(shelf.size() == count + 1, "library: duplicate added a card");

    if (shelf.size() != count + 1) {
        return;
    }

    const size_t prompts = drive.rig().prompts.size();

    act(drive, shelf.back(), "Rename");
    drive.turn();

    if (drive.rig().prompts.size() > prompts) {
        drive.rig().prompts.back().accepted("Renamed copy");
        drive.rest();
    }

    const size_t asks = drive.rig().asks.size();

    shelf = cards(drive);

    act(drive, shelf.back(), "Delete");
    drive.turn();

    if (drive.rig().asks.size() > asks) {
        drive.rig().asks.back().accepted();
        drive.rest();
    }

    drive.check(cards(drive).size() == count, "library: delete took the copy away");
}

void openProfile(Drive &drive, const World & /*world*/) {
    const std::vector<LibraryCard *> shelf = cards(drive);

    if (shelf.empty()) {
        drive.tab(State::Page::Profile);
    } else {
        const BLPoint at = onCard(shelf[std::min<size_t>(1, shelf.size() - 1)]);

        drive.click(at.x, at.y);
    }

    drive.rest();
    drive.check(State::get().sys.page == State::Page::Profile && drive.rig().hasProfile(), "profile: the page opened");
}

void profileEdit(Drive &drive, const World & /*world*/) {
    if (!drive.rig().hasProfile()) {
        return;
    }

    if (config().profiles.empty()) {
        drive.idle(10);

        return;
    }

    pages::ProfilePage &page = drive.rig().profile();
    ConfigBridge &bridge = drive.rig().config();
    const int opened = cfg().profileIndex;

    // The Command line tab of the bar, open while the command changes, so the preview in it follows every key.
    sweep(drive, {drive.rig().logs().box()}, components::LogDock::STRIP / 2.0, 24.0);
    clickBar(drive, 40.0);

    drive.check(commandShown(drive), "profile: the command tab opens the command");

    // Typing into the prefix and the extra arguments, with the preview recomputed per keystroke.
    if (const std::vector<components::ArgumentsField *> fields =
                pgo::all<components::ArgumentsField>(&drive.rig().logs());
        !fields.empty()) {
        const components::ArgumentsField *field = fields.front();

        drive.ui().focus(field->prefix());
        drive.turn();
        drive.key('a', true);
        drive.type("gamemoderun");
        drive.rest();

        drive.ui().focus(field->extra());
        drive.turn();
        drive.key('a', true);
        drive.type("-fast -respawn -nomonsters");
        drive.rest();

        drive.check(cfg().extra == "-fast -respawn -nomonsters", "profile: the extra arguments follow the keys");
        drive.check(cfg().commandLine.contains("gamemoderun") && cfg().commandLine.contains("-respawn"),
                    "profile: the command preview caught up");

        bridge.profile().setPrefix("");
        drive.ui().focus(nullptr);
        drive.turn();
    } else {
        drive.check(false, "profile: a prefix and extra arguments field");
    }

    // Variables, which lead the preview.
    bridge.profile().setEnvironment({{.name = "MANGOHUD", .value = "1"}, {.name = "DXVK_HUD", .value = "\"fps\""}});
    drive.rest();
    drive.check(cfg().commandLine.starts_with("MANGOHUD=1"), "profile: the variables lead the preview");
    bridge.profile().setEnvironment({});
    drive.rest();

    // Override: the command typed by hand, its placeholders filled per keystroke.
    bridge.profile().setCommandOverride(true);
    drive.rest();

    if (const auto *typed = pgo::captioned<ttk::Field>(&drive.rig().logs(), "The command"); typed != nullptr) {
        drive.ui().focus(typed->input());
        drive.turn();
        drive.key(ttk::Code::End);
        drive.type(" -file {addon_1} +set  name 'Doom Guy'");
        drive.rest();

        drive.check(cfg().command.ends_with("+set  name 'Doom Guy'"), "profile: the command keeps every keystroke");

        drive.ui().focus(nullptr);
        drive.turn();
    } else {
        drive.check(false, "profile: a command field under Override");
    }

    bridge.profile().setCommandOverride(false);
    drive.rest();

    clickBar(drive, 40.0);

    drive.check(!commandShown(drive), "profile: the command tab folds the command");

    // The General section: the options and where screenshots go.
    for (const Dialect::Feature feature : GENERAL_OPTIONS) {
        bridge.panels().setOption(feature, true);
        drive.turn();
    }

    bridge.profile().setDisplay(Display::Window);
    drive.turn();
    bridge.profile().setDisplay(Display::Fullscreen);
    drive.turn();
    bridge.profile().setScreenshots(Screenshots::Profile);
    drive.turn();
    bridge.profile().setScreenshots(Screenshots::Custom);
    drive.turn();
    bridge.profile().setScreenshotFolder("shots");
    drive.turn();
    bridge.profile().setScreenshots(Screenshots::Port);
    bridge.profile().setScreenshotFolder("");
    bridge.profile().setDisplay(Display::Port);

    for (const Dialect::Feature feature : GENERAL_OPTIONS) {
        bridge.panels().setOption(feature, false);
    }

    drive.rest();

    for (int skill = 1; skill <= 5; ++skill) {
        bridge.profile().setSkill(skill);
        drive.turn();
    }

    for (int monsters = 0; monsters < 3; ++monsters) {
        bridge.profile().setMonsters(monsters);
        drive.turn();
    }

    bridge.profile().setWarp("MAP07");
    drive.rest();
    bridge.profile().setWarp("");
    drive.rest();

    // Every engine in turn: a port each, which decides what the panels offer.
    const std::string engine = cfg().engine;

    for (const Engine &each : config().engines) {
        bridge.profile().setEngine(each.name);
        drive.rest();
    }

    bridge.profile().setEngine(engine);
    drive.rest();

    bridge.panels().setMultiplayerOpen(true);
    drive.rest();
    bridge.panels().setGameType(GameType::Coop);
    drive.turn();
    bridge.panels().setPlayers(4);
    drive.turn();
    bridge.panels().setHost("10.0.0.7");
    drive.turn();
    bridge.panels().setNetPort("5030");
    drive.turn();
    bridge.panels().setPlayerName("Doomguy");
    drive.turn();
    bridge.panels().setPlayerColor("#ff8000");
    drive.turn();
    bridge.panels().setGameType(GameType::TeamDeathmatch);
    drive.turn();
    bridge.panels().setTeam(1);
    drive.turn();
    bridge.panels().clearMultiplayer();
    drive.turn();
    bridge.panels().setMultiplayerOpen(false);
    drive.rest();

    bridge.panels().setReplayOpen(true);
    drive.rest();
    bridge.panels().setReplayMode(ReplayMode::Record);
    drive.turn();
    bridge.panels().setReplayFile("second-run");
    drive.turn();
    bridge.panels().setReplayMode(ReplayMode::Play);
    drive.turn();
    bridge.panels().setReplayMode(ReplayMode::Continue);
    drive.turn();
    bridge.panels().setReplaySource("second-run");
    drive.turn();
    bridge.panels().setReplayMode(ReplayMode::Off);
    drive.turn();
    bridge.panels().setReplayOpen(false);
    drive.rest();

    bridge.panels().setSaveOpen(true);
    drive.rest();
    bridge.panels().setSaveEnabled(true);
    drive.turn();
    bridge.panels().setSaveEnabled(false);
    drive.turn();

    // On the port's own settings the saves come from where the port keeps them, asked on every edit.
    bridge.profile().setSharedConfig(true);
    drive.rest();
    bridge.panels().setSaveEnabled(true);
    drive.turn();

    for (int skill = 1; skill <= 3; ++skill) {
        bridge.profile().setSkill(skill);
        drive.turn();
    }

    bridge.panels().setSaveEnabled(false);
    bridge.profile().setSharedConfig(false);
    drive.rest();
    bridge.panels().setSaveOpen(false);
    drive.rest();

    scrollThrough(drive, &page, "profile");

    // Other profiles, as the chooser picks them.
    const int count = static_cast<int>(config().profiles.size());

    for (int at = 1; at <= 4 && at < count; ++at) {
        bridge.profile().setProfileIndex(at);
        drive.rest();
    }

    bridge.profile().setProfileIndex(opened);
    drive.rest();
}

// The flag words typed and ticked, the rules and the compatibility list, on a port of each family.
void gameplayOn(Drive &drive, ConfigBridge &bridge) {
    pages::ProfilePage &page = drive.rig().profile();
    ttk::DialogLayer &layer = drive.rig().dialogs();

    if (const auto *word = pgo::captioned<ttk::Field>(&page, Flags::name(Flags::Word::dmflags));
        word != nullptr && word->visible()) {
        drive.ui().focus(word->input());
        drive.turn();
        drive.key('a', true);
        drive.type("2113540");
        drive.rest();

        drive.check(config().activeProfile().flag(Flags::Word::dmflags) == "2113540",
                    "gameplay: the word follows the keys");

        drive.ui().focus(nullptr);
        drive.turn();
    }

    for (const Options::Option &option : Options::ALL) {
        if (option.place != Options::Place::rules || !Dialect::of(config()).has(option.feature)) {
            continue;
        }

        if (option.kind == Options::Kind::toggle) {
            bridge.panels().setOption(option.feature, true);
        } else {
            bridge.panels().setNumber(option.feature, "150");
        }

        drive.turn();
    }

    const int offered = std::min<int>(8, static_cast<int>(cfg().compatibilityNames.size()));

    for (int at = 1; at < offered; ++at) {
        bridge.panels().setCompatibility(at);
        drive.turn();
    }

    for (const Flags::Family family : {Flags::Family::gameplay, Flags::Family::compatibility}) {
        const bool shown = std::ranges::any_of(Flags::ALL, [family](const Flags::Word word) {
            return Flags::info(word).family == family && cfg().features.has(Flags::feature(word));
        });

        if (!shown) {
            continue;
        }

        ttk::Dialog *dialog = layer.show(std::make_unique<dialogs::FlagsDialog>(
                family, Dialect::of(config()), config().activeProfile().flags, [&bridge](const Flags::Edits &edits) {
                    bridge.panels().setFlags(edits);
                }));

        drive.rest();

        const std::vector<ttk::Check *> checks = pgo::all<ttk::Check>(dialog);

        for (size_t at = 0; at < checks.size() && at < 6; ++at) {
            drive.click(checks[at]);
        }

        drive.wheel(-3.0, pgo::middle(dialog->box()).x, pgo::middle(dialog->box()).y);
        drive.rest();

        if (const std::vector<ttk::Button *> buttons = pgo::all<ttk::Button>(dialog); !buttons.empty()) {
            drive.click(buttons.back());
        }

        if (layer.covered()) {
            layer.dismiss();
        }

        drive.rest();
        drive.check(!layer.covered(), "gameplay: the flags dialog closed on Save");
    }

    Flags::Edits cleared;

    for (const Flags::Word word : Flags::ALL) {
        cleared.emplace_back(word, std::string());
    }

    bridge.panels().setFlags(cleared);
    bridge.panels().setCompatibility(0);

    for (const Options::Option &option : Options::ALL) {
        if (option.place != Options::Place::rules) {
            continue;
        }

        if (option.kind == Options::Kind::toggle) {
            bridge.panels().setOption(option.feature, false);
        } else {
            bridge.panels().setNumber(option.feature, "");
        }
    }

    drive.rest();
}

void profileGameplay(Drive &drive, const World & /*world*/) {
    if (!drive.rig().hasProfile() || config().profiles.empty()) {
        return;
    }

    ConfigBridge &bridge = drive.rig().config();
    const std::string engine = cfg().engine;

    bridge.panels().setGameplayOpen(true);
    drive.rest();

    for (const char *name : {"GZDoom", "DSDA-Doom", "Chocolate Doom", "Zandronum"}) {
        if (std::ranges::none_of(config().engines, [name](const Engine &each) { return each.name == name; })) {
            continue;
        }

        bridge.profile().setEngine(name);
        drive.rest();

        gameplayOn(drive, bridge);
    }

    bridge.profile().setEngine(engine);
    drive.rest();
    bridge.panels().setGameplayOpen(false);
    drive.rest();
}

void profileFiles(Drive &drive, const World &world) {
    if (!drive.rig().hasProfile() || config().profiles.empty()) {
        return;
    }

    ConfigBridge &bridge = drive.rig().config();
    const std::vector<components::AddonList *> lists = pgo::all<components::AddonList>(&drive.rig().profile());

    if (lists.size() != 1) {
        drive.check(false, "profile: one add-on list");

        return;
    }

    // As drops from the picker arrive: the four add-ons past the ones every profile has.
    const std::vector<std::string> &addons = world.addons();

    bridge.lists().addFiles({addons[8], addons[9], addons[10], addons[11]});
    drive.rest();

    const size_t count = config().activeProfile().files.size();

    drive.check(count >= 4, "profile: the add-ons were added");

    // The rows: the check, the grip and the cross.
    const BLRect box = lists.front()->box();
    const double row = components::AddonList::rowHeight();
    const auto rowY = [&](const int at) { return box.y + (at * row) + (row / 2.0); };

    drive.click(box.x + 33.0, rowY(1));
    drive.rest();
    drive.click(box.x + 33.0, rowY(1));
    drive.rest();

    const std::string first = config().activeProfile().files.front().file;

    drive.drag(box.x + 10.0, rowY(0), box.x + 10.0, rowY(2), 10);
    drive.rest();

    drive.check(config().activeProfile().files.front().file != first, "profile: the grip reordered the files");

    drive.click(box.x + box.w - 19.0, rowY(0));
    drive.rest();

    drive.check(config().activeProfile().files.size() == count - 1, "profile: the cross removed a file");

    for (int at = 0; at < 4; ++at) {
        for (int step = 0; step * 40.0 < box.w - 5.0; ++step) {
            drive.move(box.x + 5.0 + (step * 40.0), rowY(at));
        }
    }

    park(drive);

    bridge.lists().moveFile(0, 2);
    drive.turn();
    bridge.lists().setFileEnabled(0, false);
    drive.turn();
    bridge.lists().setFileEnabled(0, true);
    drive.turn();
    bridge.lists().clearFiles();
    drive.rest();
    bridge.lists().addFiles({addons[0], addons[1], addons[2]});
    drive.rest();

    // Grouped: a group made, a file carried onto it by its body, the group folded and opened, then a carry by the
    // grip in load order. The group stays and the switch goes back off.
    bridge.settings().setGroupAddons(true);
    drive.rest();

    if (!newGroup(drive, &drive.rig().profile(), "Maps")) {
        return;
    }

    const auto lineY = [&](const size_t line) {
        const std::vector<State::AddonLine> &lines = cfg().addonLines;
        const auto height = [&lines, row](const size_t at) { return lines[at].file < 0 ? Band::LINE : row; };
        double y = lists.front()->box().y + (std::max(0, lines[line].section) * SECTION_GAP);

        for (size_t at = 0; at < line; ++at) {
            y += height(at);
        }

        return y + (height(line) / 2.0);
    };

    const Group &maps = config().activeProfile().fileGroups.back();
    const double nameX = lists.front()->box().x + 120.0;

    drive.check(cfg().addonLines.size() == 5, "profile: a header for the group and the ungrouped over three files");

    if (cfg().addonLines.size() != 5) {
        bridge.settings().setGroupAddons(false);
        drive.rest();

        return;
    }

    drive.drag(nameX, lineY(2), nameX, lineY(0), 10);
    drive.rest();

    drive.check(config().activeProfile().files.front().group == maps.id,
                "profile: the file carried onto the group joined it");

    for (const bool folded : {true, false}) {
        drive.click(nameX, lineY(0));
        drive.rest();

        drive.check(maps.collapsed == folded, "profile: a click on the header folds and opens the group");
    }

    const std::vector<components::AddonsPanel *> panels = pgo::all<components::AddonsPanel>(&drive.rig().profile());
    const std::vector<ttk::MultistateSwitch *> views =
            panels.empty() ? std::vector<ttk::MultistateSwitch *>{} : pgo::all<ttk::MultistateSwitch>(panels.front());

    drive.check(views.size() == 1, "profile: the add-ons offer the two views");

    if (views.size() == 1) {
        views.front()->key(ttk::Key{.code = ttk::Code::Right});
        drive.rest();

        drive.check(State::get().nav.addons == State::AddonView::LoadOrder, "profile: the switch shows the load order");

        const std::string top = config().activeProfile().files.front().file;

        drive.drag(box.x + 10.0, rowY(0), box.x + 10.0, rowY(2), 10);
        drive.rest();

        drive.check(config().activeProfile().files.front().file != top, "profile: the grip reordered the load order");

        views.front()->key(ttk::Key{.code = ttk::Code::Left});
        drive.rest();
    }

    bridge.settings().setGroupAddons(false);
    drive.rest();
}

// The file browser over the mods folder: the band opened by its header, the folders unfolded, files picked and dropped
// by a click, a folder picked by its plus, the filter typed and cleared, the band folded again.
void profileBrowser(Drive &drive, const World &world) {
    if (!drive.rig().hasProfile() || config().profiles.empty()) {
        return;
    }

    ConfigBridge &bridge = drive.rig().config();
    const State::BrowserState &browser = State::get().browser;
    const auto settle = [&drive, &browser] {
        drive.until([&browser] { return browser.reads == 0 && !browser.searching; });
        drive.rest();
    };

    const std::string engine = config().activeProfile().engine;

    // It loads every kind of add-on, folders too, so each row can be picked.
    bridge.profile().setEngine("GZDoom");
    bridge.settings().setFileBrowserFolder(world.modsDirectory().generic_string());
    bridge.settings().setFileBrowser(true);
    settle();

    components::BrowserBand &band = *pgo::all<components::BrowserBand>(&drive.rig().profile()).front();
    components::BrowserRows &rows = *pgo::all<components::BrowserRows>(&drive.rig().profile()).front();
    constexpr double ROW = components::BrowserRows::ROW;

    const auto header = [&drive, &band] { drive.click(band.box().x + 60.0, band.box().y + 15.0); };

    const auto rowY = [&rows](const int line) { return rows.box().y + (line * ROW) + (ROW / 2.0) - rows.offset(); };

    const auto clickLine = [&](const int line, const double x) {
        drive.click(x, rowY(line));
        settle();
    };

    // The first line in view whose row passes `wanted`, or -1.
    const auto lineWhere = [&](const auto &wanted) {
        const std::vector<State::BrowserRow> &listed = browser.filter.empty() ? browser.rows : browser.found;

        for (int line = 0; std::cmp_less(line, browser.shown.size()); ++line) {
            const double y = rowY(line);

            if (y > rows.box().y && y + (ROW / 2.0) <= rows.box().y + rows.box().h
                && wanted(listed[static_cast<size_t>(browser.shown[static_cast<size_t>(line)])])) {
                return line;
            }
        }

        return -1;
    };

    const auto folded = [](const State::BrowserRow &row) { return row.folder && row.folded; };
    const double name = rows.box().x + 100.0;
    const size_t count = config().activeProfile().files.size();

    // The band sits under the add-on list, down the page.
    const BLRect page = drive.rig().profile().box();

    for (int notch = 0; notch < 12 && band.box().y + Band::LINE > page.y + page.h; ++notch) {
        drive.wheel(-3.0, pgo::middle(page).x, pgo::middle(page).y);
        drive.rest();
    }

    header();
    settle();

    drive.check(browser.open && !browser.shown.empty(), "browser: the header opens the band on the folder");

    // Every folder in view unfolded by a click, each slide run to its end.
    for (int at = 0; at < 8 && lineWhere(folded) >= 0; ++at) {
        clickLine(lineWhere(folded), name);
    }

    drive.check(lineWhere(folded) < 0, "browser: the clicks unfold the folders");

    std::vector<BLRect> lines;

    for (int line = 0; line < 4 && std::cmp_less(line, browser.shown.size()); ++line) {
        lines.emplace_back(rows.box().x, rowY(line) - (ROW / 2.0), rows.box().w, ROW);
    }

    sweep(drive, lines, ROW / 2.0, 40.0);

    // A file picked and dropped again, then a folder picked by its plus and dropped.
    const int file = lineWhere([](const State::BrowserRow &row) { return !row.folder && !row.picked; });
    const int folder = lineWhere([](const State::BrowserRow &row) { return row.folder && !row.picked; });

    drive.check(file >= 0 && folder >= 0, "browser: a file and a folder in view to pick");

    for (const auto &[line, x] : {std::pair{file, name}, std::pair{folder, rows.box().x + rows.box().w - 18.0}}) {
        if (line >= 0) {
            clickLine(line, x);
            drive.check(config().activeProfile().files.size() == count + 1, "browser: a click picks the row");
            clickLine(line, x);
        }
    }

    drive.check(config().activeProfile().files.size() == count, "browser: the picks were dropped again");

    scrollThrough(drive, &rows, "browser");

    // The filter, searched again on every key, and a file picked from what it found.
    drive.ui().focus(pgo::all<ttk::Field>(&band).front()->input());
    drive.turn();
    drive.type("evit");
    settle();

    const int found = lineWhere([](const State::BrowserRow &row) { return !row.folder; });

    drive.check(found >= 0, "browser: the filter finds the file");

    if (found >= 0) {
        clickLine(found, name);
        drive.check(config().activeProfile().files.size() == count + 1, "browser: a click picks the file found");
        clickLine(found, name);
    }

    for (int at = 0; at < 4; ++at) {
        drive.key(ttk::Code::Backspace);
    }

    settle();
    drive.ui().focus(nullptr);
    drive.turn();

    park(drive);
    header();
    settle();

    drive.check(!browser.open, "browser: the header folds the band");

    bridge.settings().setFileBrowser(false);
    bridge.profile().setEngine(engine);
    drive.rest();
}

void dialogs(Drive &drive, const World &world) {
    tests::Rig &rig = drive.rig();
    ttk::DialogLayer &layer = rig.dialogs();

    const auto up = [&](std::unique_ptr<ttk::Dialog> dialog) {
        ttk::Dialog *raw = layer.show(std::move(dialog));

        drive.rest();

        return raw;
    };

    const auto down = [&] {
        layer.dismiss();
        drive.rest();
    };

    const auto accept = [&](ttk::Widget *dialog) {
        const std::vector<ttk::Button *> buttons = pgo::all<ttk::Button>(dialog);

        if (!buttons.empty()) {
            drive.click(buttons.back());
        }

        drive.rest();
    };

    up(std::make_unique<dialogs::AboutDialog>());
    drive.idle(12);
    down();

    up(std::make_unique<dialogs::CommandDialog>([] {}));
    drive.idle(12);
    down();

    bool accepted = false;

    accept(up(std::make_unique<ttk::ConfirmDialog>(
            "Delete this profile?", "Its folder goes with it.", "Delete", true, [&accepted] { accepted = true; })));

    drive.check(accepted && !layer.covered(), "dialogs: the confirmation was accepted");

    std::string named;

    up(std::make_unique<ttk::PromptDialog>(
            "New profile", "Name", "New profile", "Create", [&named](const std::string &typed) { named = typed; }));
    drive.key('a', true);
    drive.type("Ultimate");
    drive.key(ttk::Code::Return);
    drive.rest();

    drive.check(named == "Ultimate" && !layer.covered(), "dialogs: the prompt took the name");

    std::string edited;

    ttk::Dialog *entry = up(std::make_unique<dialogs::EntryDialog>(
            "Edit Doom",
            GameEntry{.name = "Doom", .file = world.games().empty() ? std::string() : world.games().front().file},
            rig.files(),
            [&edited](const GameEntry &game) { edited = game.name; }));

    // The name has focus and is selected once open, so the typing replaces it.
    drive.type("Doom Registered");
    accept(entry);

    drive.check(edited == "Doom Registered", "dialogs: the entry saved the name");

    // An engine: the port stepped to another one by key, then a version for it.
    bool picked = false;

    ttk::Dialog *engine = up(std::make_unique<dialogs::EntryDialog>(
            "Add engine",
            Engine{
                    .name = "",
                    .file = config().engines.empty() ? std::string() : config().engines.front().file,
                    .dosbox = false,
                    .port = {},
                    .managed = false,
                    .detected = false,
                    .version = {},
            },
            true,
            rig.files(),
            [&picked](const Engine &added) { picked = added.port != Port::Port::unknown; }));

    for (ttk::Select *select : pgo::all<ttk::Select>(engine)) {
        drive.ui().focus(select);
        drive.key(ttk::Code::Down);
        drive.rest();
    }

    accept(engine);
    drive.check(picked, "dialogs: the engine was added with a port picked");

    // The variables of a profile: a row added and filled, then saved.
    std::vector<EnvVariable> variables;

    ttk::Dialog *environment = up(std::make_unique<dialogs::EnvironmentDialog>(
            std::vector<EnvVariable>{{.name = "MANGOHUD", .value = "1"}},
            [&variables](std::vector<EnvVariable> saved) { variables = std::move(saved); }));

    if (const std::vector<ttk::Button *> buttons = pgo::all<ttk::Button>(environment); !buttons.empty()) {
        drive.click(buttons.front());
        drive.rest();
        drive.type("DXVK_HUD");

        if (const std::vector<ttk::Field *> rows = pgo::all<ttk::Field>(environment); rows.size() >= 4) {
            drive.ui().focus(rows[3]->input());
            drive.type("\"fps,frametime\"");
        }
    }

    accept(environment);
    drive.check(variables.size() == 2, "dialogs: the variables were saved");

    // The custom command in its editor, saved with Return.
    std::string command;

    up(std::make_unique<dialogs::EditCommandDialog>("{source_port} -iwad {game}",
                                                    [&command](const std::string &saved) { command = saved; }));
    drive.key(ttk::Code::End, true);
    drive.type(" -file {addon_1}");
    drive.key(ttk::Code::Return);
    drive.rest();

    drive.check(command == "{source_port} -iwad {game} -file {addon_1}" && !layer.covered(),
                "dialogs: the command editor saved on Return");

    if (!config().profiles.empty()) {
        ProfileBridge::pushConfigDonors();

        std::string donor;
        ttk::Dialog *copy =
                up(std::make_unique<dialogs::CopyConfigDialog>([&donor](const std::string &id) { donor = id; }));
        const std::vector<ttk::Scroll *> rows = pgo::all<ttk::Scroll>(copy);

        if (!rows.empty() && !cfg().configDonors.empty()) {
            const BLRect box = rows.front()->box();

            drive.click(box.x + 40.0, box.y + 23.0);
            accept(copy);
        } else {
            down();
        }
    }

    // The picker over the games folder: a look down the list, one marked and taken.
    rig.files().open("Add games", Filters::game(), false, false, true, LastDir::WAD, [](const auto &, bool) {});

    ttk::Dialog *picker = up(std::make_unique<ttk::FilePickerDialog>(rig.files()));

    rig.files().go(world.gamesDirectory().string());
    drive.rest();

    drive.check(rig.files().state().entries.size() == world.games().size(), "dialogs: the picker lists the games");

    if (const std::vector<ttk::Scroll *> rows = pgo::all<ttk::Scroll>(picker); !rows.empty()) {
        const BLRect box = rows.front()->box();

        for (int at = 0; at < 5; ++at) {
            drive.move(box.x + 100.0, box.y + 17.0 + (at * 34.0));
        }

        drive.wheel(-2.0, pgo::middle(box).x, pgo::middle(box).y);
        drive.rest();
    }

    if (!world.games().empty()) {
        rig.files().mark(world.games().front().file);
        drive.rest();
    }

    rig.files().choose_marked();
    drive.turn();

    if (!rig.files().state().open) {
        layer.dismiss();
    }

    drive.rest();
    drive.check(!layer.covered(), "dialogs: the picker closed on its choice");

    rig.notify().info("A game was added to the library.", "Added");
    rig.notify().success("The command line is on the clipboard.");
    rig.notify().warning("This profile has no source port to run.", "Nothing to launch");
    rig.notify().error("Could not write the config.", "Not saved");
    drive.turnFor(6.0);
    drive.rest();
}

void launch(Drive &drive, const World &world) {
    if (config().profiles.empty()) {
        return;
    }

    tests::Rig &rig = drive.rig();
    ConfigBridge &bridge = rig.config();
    Runs &runs = rig.runs();

    const auto profileOn = [&](const int engine) {
        const std::vector<Profile> &profiles = config().profiles;

        for (size_t at = 0; at < profiles.size(); ++at) {
            if (profiles[at].engine == world.engines()[static_cast<size_t>(engine)].name) {
                return static_cast<int>(at);
            }
        }

        return -1;
    };

    const auto closed = [&](const std::string &key) {
        return drive.until([&] { return runs.stateOf(key) == State::RunState::Closed; }, 8.0);
    };

    // A profile on the chatty port, recording the game's output into the bar.
    const int chatty = profileOn(World::CHATTY);

    if (chatty >= 0) {
        drive.tab(State::Page::Profile);
        bridge.profile().setProfileIndex(chatty);
        drive.rest();
        bridge.profile().setCaptureOutput(true);
        drive.turn();

        const std::string key = ConfigBridge::profileKey(config().activeProfileId);

        bridge.profile().launch();
        drive.turn();

        drive.check(runs.stateOf(key) == State::RunState::Launching, "launch: the port is launching");

        runs.show(key);
        drive.rest();

        drive.check(closed(key), "launch: the chatty port closed");
        drive.turnFor(0.2);

        bool seen = false;
        bool clean = true;

        for (const State::LogRow &row : State::get().runs.lines) {
            seen = seen || row.line == "Init: subsystem 47 ready";
            clean = clean && !row.line.contains('\033');
        }

        drive.check(seen && clean, "launch: the bar shows the port's lines with the escapes gone");

        if (const ttk::Scroll *log = scrollOf(&rig.logs()); log != nullptr) {
            const BLPoint at = pgo::middle(log->box());

            drive.wheel(3.0, at.x, at.y);
            drive.rest();
            drive.wheel(-3.0, at.x, at.y);
            drive.rest();
        }

        // The output copied, folded by its button, then opened and folded again from its tab under the command tab.
        if (const auto *copy = pgo::hinted<ttk::GlyphButton>(&rig.logs(), "Copy all of it"); copy != nullptr) {
            drive.click(copy);
        }

        if (const auto *fold = pgo::hinted<ttk::GlyphButton>(&rig.logs(), "Fold it away"); fold != nullptr) {
            drive.click(fold);
            drive.rest();
        }

        drive.check(State::get().runs.showing.empty(), "launch: the fold button folds the output");

        sweep(drive, {rig.logs().box()}, components::LogDock::STRIP + 15.0, 16.0);

        for (const bool shown : {true, false}) {
            clickBar(drive, 20.0, true);

            drive.check(State::get().runs.showing.empty() != shown,
                        "launch: a click on the run tab opens and folds it");
        }

        park(drive);
        runs.close(key);
        drive.rest();
    }

    // From the library: the play button on a card, and a game run on its own.
    drive.tab(State::Page::Library);

    if (const std::vector<LibraryCard *> shelf = cards(drive); chatty >= 0 && std::cmp_less(chatty, shelf.size())) {
        shelf[static_cast<size_t>(chatty)]->played();
        drive.turn();

        drive.check(closed(ConfigBridge::profileKey(config().profiles[static_cast<size_t>(chatty)].id)),
                    "launch: the card's play button ran the port");
    }

    if (!config().iwads.empty()) {
        const std::string game = config().iwads.front().name;

        bridge.library().launchGame(game);
        drive.turn();

        drive.check(closed(ConfigBridge::gameKey(game)), "launch: a game ran on the library's port");
    }

    drive.rest();

    // A port that holds on, stopped from its tab.
    if (const int waiting = profileOn(World::WAITING); waiting >= 0) {
        bridge.profile().setProfileIndex(waiting);
        drive.rest();
        bridge.profile().setCaptureOutput(true);
        drive.turn();

        const std::string key = ConfigBridge::profileKey(config().activeProfileId);

        bridge.profile().launch();
        drive.turnFor(0.6);

        drive.check(runs.alive(key), "launch: the waiting port stays up");

        runs.close(key);
        drive.turn();

        drive.check(runs.stateOf(key) == State::RunState::Stopping, "launch: closing asks the port to stop");
        drive.check(closed(key), "launch: the stopped port closed");

        runs.close(key);
        drive.rest();
    }

    // A DOS port, staged and run under DOSBox.
    if (const int dos = profileOn(World::DOS); dos >= 0) {
        bridge.profile().setProfileIndex(dos);
        drive.rest();

        const std::string key = ConfigBridge::profileKey(config().activeProfileId);

        bridge.profile().launch();
        drive.turn();

        drive.check(closed(key), "launch: the DOS port ran under DOSBox");

        runs.close(key);
        drive.rest();
    }
}

void engines(Drive &drive, const World & /*world*/) {
    drive.tab(State::Page::Engines);
    drive.check(State::get().sys.page == State::Page::Engines && drive.rig().hasEnginesPage(),
                "engines: the page opened");

    if (!drive.rig().hasEnginesPage()) {
        return;
    }

    pages::EnginesPage &page = drive.rig().enginesPage();
    std::vector<EngineCard *> shelf = pgo::all<EngineCard>(&page);

    for (size_t at = 0; at < shelf.size() && at < 6; ++at) {
        sweep(drive, {shelf[at]->box()}, 24.0, 12.0);
        drive.idle(8);
    }

    park(drive);

    if (shelf.size() >= 3 && shelf.front()->draggable) {
        const std::string first = config().engines.front().name;
        const BLRect from = shelf[0]->box();
        const BLRect onto = shelf[2]->box();

        drive.drag(from.x + 60.0, from.y + 30.0, onto.x + (onto.w / 2.0) + 30.0, from.y + 30.0, 14);
        drive.rest();

        drive.check(config().engines.front().name != first, "engines: the drop reordered the engines");

        shelf = pgo::all<EngineCard>(&page);

        if (shelf.size() >= 3) {
            const BLRect back = shelf[2]->box();
            const BLRect head = shelf[0]->box();

            drive.drag(back.x + 60.0, back.y + 30.0, head.x + (head.w / 2.0) - 30.0, back.y + 30.0, 14);
            drive.rest();
        }
    }

    // Editing an engine, answered as the window would.
    shelf = pgo::all<EngineCard>(&page);

    if (shelf.size() > 1) {
        const size_t edits = drive.rig().engineEdits.size();

        shelf[1]->opened();
        drive.turn();

        if (drive.rig().engineEdits.size() > edits) {
            const tests::EngineEdit &asked = drive.rig().engineEdits.back();

            asked.accepted(asked.engine);
            drive.rest();
        }
    }

    State::get().nav.engines = State::EnginesTab::Browse;
    State::get().touch();
    drive.rest();

    const std::vector<EngineCard *> rows = pgo::all<EngineCard>(&page);

    drive.check(!rows.empty(), "engines: the catalogue has rows");

    for (size_t at = 0; at < rows.size() && at < 4; ++at) {
        sweep(drive, {rows[at]->box()}, 24.0, 24.0);
    }

    scrollThrough(drive, &page, "engines");

    drive.rig().downloads().measure();
    drive.rest();

    State::get().nav.engines = State::EnginesTab::Installed;
    State::get().touch();
    drive.rest();
    park(drive);
}

void settings(Drive &drive, const World & /*world*/) {
    drive.tab(State::Page::Settings);
    drive.check(State::get().sys.page == State::Page::Settings && drive.rig().hasSettings(),
                "settings: the page opened");

    if (!drive.rig().hasSettings()) {
        return;
    }

    pages::SettingsPage &page = drive.rig().settings();

    if (const std::vector<ttk::Field *> fields = pgo::all<ttk::Field>(&page); !fields.empty()) {
        drive.ui().focus(fields.front()->input());
        drive.turn();
        drive.key('a', true);
        drive.type("-nomusic");
        drive.rest();

        drive.check(config().general.alwaysAdd == "-nomusic", "settings: the arguments follow the keys");

        drive.ui().focus(nullptr);
        drive.turn();
    }

    for (const char *hint : {
                 "Quit ZDL4 as soon as",
                 "Show the directory a file came from",
                 "Each profile keeps the source port's settings",
                 "Sort profiles and games into groups you name",
                 "Sort the add-ons of a profile into groups you name",
         }) {
        auto *toggle = pgo::hinted<ttk::Toggle>(&page, hint);

        if (toggle == nullptr) {
            drive.check(false, std::string("settings: a switch hinting ") + hint);

            continue;
        }

        for (int flip = 0; flip < 2; ++flip) {
            drive.ui().focus(toggle);
            drive.key(ttk::Code::Space);
            drive.rest();
        }
    }

    if (const std::vector<ttk::MultistateSwitch *> switches = pgo::all<ttk::MultistateSwitch>(&page);
        !switches.empty()) {
        switches.front()->key(ttk::Key{.code = ttk::Code::Right});
        drive.rest();
        switches.front()->key(ttk::Key{.code = ttk::Code::Left});
        drive.rest();
    }

    for (const ttk::Button *button : pgo::all<ttk::Button>(&page)) {
        if (button->visible()) {
            const BLPoint at = pgo::middle(button->box());

            drive.move(at.x, at.y);
        }
    }

    park(drive);
    scrollThrough(drive, &page, "settings");
}

void theme(Drive &drive, const World & /*world*/) {
    const ttk::Theme::Mode was = ttk::Theme::mode();

    for (int cycle = 0; cycle < 3; ++cycle) {
        ttk::Theme::cycle_mode();
        drive.ui().damage_all();
        drive.rest();

        // A look round the shelf in the new palette.
        const std::vector<LibraryCard *> shelf = cards(drive);
        std::vector<BLRect> boxes;

        for (size_t at = 0; at < shelf.size() && at < 3; ++at) {
            boxes.push_back(shelf[at]->box());
        }

        sweep(drive, boxes, 40.0, 16.0);
        park(drive);
    }

    ttk::Theme::set_mode(was);
    drive.ui().damage_all();
    drive.rest();
}

void resize(Drive &drive, const World & /*world*/) {
    const int width = drive.canvas().width();
    const int height = drive.canvas().height();

    // A corner dragged in and back out: a relayout and a whole frame per step.
    for (int step = 1; step <= 6; ++step) {
        drive.canvas().resize(width - (step * 24), height - (step * 12));
        drive.ui().relayout();
        drive.turn();
    }

    drive.rest();

    for (int step = 5; step >= 0; --step) {
        drive.canvas().resize(width - (step * 24), height - (step * 12));
        drive.ui().relayout();
        drive.turn();
    }

    drive.rest();
    drive.check(drive.canvas().width() == width && drive.canvas().height() == height,
                "resize: the window is back to its size");
}

void persist(Drive &drive, const World & /*world*/) {
    // The autosave the last edit scheduled, then the write on the way out.
    drive.rig().shell().advance(0.5);
    drive.turn();
    drive.rig().config().flush();

    std::string error;

    drive.check(Session::get().save(&error), "persist: the config was written: " + error);

    std::error_code code;

    drive.check(fs::file_size(Session::get().path(), code) > 0, "persist: the config file has content");
}

constexpr std::array STEPS = std::to_array<pgo::Step>({
        {"startup", startup},
        {"idle", idle},
        {"library-hover", libraryHover},
        {"library-scroll", libraryScroll},
        {"library-filter", libraryFilter},
        {"library-shelves", libraryShelves},
        {"library-reorder", libraryReorder},
        {"library-actions", libraryActions},
        {"open-profile", openProfile},
        {"profile-edit", profileEdit},
        {"profile-gameplay", profileGameplay},
        {"profile-files", profileFiles},
        {"profile-browser", profileBrowser},
        {"dialogs", dialogs},
        {"launch", launch},
        {"engines", engines},
        {"settings", settings},
        {"theme", theme},
        {"resize", resize},
        {"persist", persist},
});

// What a port prints between two escapes, as the Ansi benchmark spells it.
std::string decorated() {
    const std::string clean = "\0337\033[24;0H\033[0J\0338";
    const std::string bar =
            "\0337\033[24;0H\033[2K[" + std::string(30, '=') + std::string(48, '.') + "\033[24;80H]\0338";
    std::string out;

    for (int at = 0; at < 64; at++) {
        out += clean;
        out += "\033[38;2;223;223;223m";
        out += tests::Fixtures::words(8 + (at % 5), static_cast<unsigned>(at) + 1U);
        out += "\033[0m\r\n";
        out += bar;
    }

    return out;
}

}

namespace pgo {

std::span<const Step> steps() {
    return STEPS;
}

void core(const World &world, Tally &tally) {
    std::size_t items = 0;

    const auto ok = [&tally](const bool value, const char *what) {
        if (!value) {
            tally.failed.emplace_back(what);
        }
    };

    const fs::path scratch = tests::Sandbox::scratch("core");

    // The config as a start and a save handle it, at the sizes people have.
    for (const auto &[engines, profiles, addons] :
         {std::tuple{8, 12, 3}, std::tuple{12, 40, 8}, std::tuple{32, 64, 16}}) {
        const Config made = tests::Fixtures::shaped(engines, profiles, addons);
        const fs::path at = scratch / ("shaped-" + std::to_string(profiles) + ".json");

        ok(made.save(at), "core: a shaped config saves");

        for (int rep = 0; rep < 3; ++rep) {
            Config loaded;

            ok(loaded.load(at) && std::cmp_equal(loaded.profiles.size(), profiles), "core: a shaped config loads");

            const Config copy = loaded;

            items += copy.profiles.size();
        }
    }

    // A legacy config, read the once a migration happens, and the .zdl a profile is shared as.
    {
        Config imported;

        ok(Import::loadLegacyFile(tests::Corpus::ini(), imported), "core: the legacy config imports");

        const Profile profile = world.config(4, 3).profiles[1];
        const fs::path zdl = scratch / "shared.zdl";
        Profile back;

        ok(Import::saveZdlFile(zdl, profile) && Import::loadZdlFile(zdl, back) && back.name == profile.name,
           "core: a .zdl round-trips");

        Ini ini;

        ok(ini.read(tests::Corpus::ini()) && ini.write(scratch / "copy.ini"), "core: an ini round-trips");

        items += 3;
    }

    // The launch line for every port, which the preview builds per keystroke.
    {
        Config launching = world.config(8, 4);

        for (const Profile &profile : launching.profiles) {
            launching.setActiveProfile(profile.id);

            std::ignore = Dialect::of(launching);

            for (int key = 0; key < 4; ++key) {
                std::ignore = Arguments::of(launching);
                std::ignore = Command::pattern(launching);
                std::ignore = Command::shown(launching);

                ++items;
            }

            std::ignore = Storage::saves(launching);
            std::ignore = Storage::replays(launching);
            std::ignore = Storage::configFile(launching);
        }

        launching.setActiveProfile(launching.profiles.front().id);
        launching.activeProfile().set(Switch::customCommand, true);
        launching.activeProfile().command = "{source_port} -iwad {game} -file {addon_1} -skill 4";

        ok(!Command::custom(launching).empty(), "core: a custom command resolves");

        std::ignore = Command::line(launching);
    }

    // Game files: every add-on's maps, cold and then cached, and the titles the cards show.
    for (int pass = 0; pass < 2; ++pass) {
        for (const std::string &file : world.addons()) {
            items += MapFile::maps(file).names.size();
        }
    }

    for (const GameEntry &game : world.games()) {
        const Artwork::Title title = Artwork::titleOf(game.file);
        int wide = 0;
        int tall = 0;

        Artwork::measure(title, wide, tall);

        ok(!Artwork::decode(title).empty(), "core: a title screen decodes");

        std::ignore = Artwork::paletteOf(game.file);
        std::ignore = FileInfo::describeIwad(game.file);

        if (const auto opened = MapFile::open(game.file); opened != nullptr) {
            std::ignore = opened->mapNames();
            std::ignore = opened->lumpNames();
            std::ignore = opened->isGame();
            std::ignore = opened->lump("PLAYPAL");
            std::ignore = opened->iwadinfoName();
        }

        ++items;
    }

    for (const Engine &engine : world.engines()) {
        std::ignore = FileInfo::describePort(engine.file);

        ++items;
    }

    if (!world.games().empty()) {
        ok(!md5File(world.games().front().file).empty(), "core: a file hashes");
        ok(!sha256File(world.games().front().file).empty(), "core: a file digests");

        std::ignore = md5Text(decorated());
    }

    // A fetched port: hashed, unpacked and placed, and the catalogue it came from.
    {
        std::string error;

        ok(Archive::extract(tests::Corpus::pk3(), scratch / "unpacked", &error), "core: a zip extracts");

        for (const Catalog::Download &download : Catalog::downloads()) {
            std::ignore = Catalog::pattern(download);
            std::ignore = Catalog::directory(download);
            std::ignore = Catalog::find(Catalog::id(download));
            std::ignore = Install::stampedVersion(download);

            ++items;
        }

        if (const Catalog::Download *gzdoom = Catalog::find("gzdoom"); gzdoom != nullptr) {
            const std::string body =
                    R"({"tag_name":"g4.14.2","assets":[)"
                    R"({"name":"gzdoom-4-14-2-linux-x86_64.tar.xz","browser_download_url":"https://example.invalid/g.tar.xz","size":1},)"
                    R"({"name":"gzdoom-4-14-2-linux-portable.zip","browser_download_url":"https://example.invalid/g.zip","size":4096}]})";
            const Install::Release release = Install::parseRelease(body, *gzdoom);

            std::ignore = Install::downloadName(*gzdoom, release.asset);
            std::ignore = Install::secure(release.url);
            std::ignore = Install::fileNameOf(release.url);
        }

        const Releases::Answer answer{
                .port = Port::Port::gzdoom,
                .version = "4.14.2",
                .url = "https://example.invalid/g.zip",
                .asset = "gzdoom-4-14-2-linux-portable.zip",
                .verdict = 0,
                .note = "",
                .checked = Releases::now(),
                .size = 4096,
                .sha256 = "",
        };

        Releases::write({&answer, 1});

        ok(!Releases::read().empty() && Releases::fresh(answer.checked), "core: the release cache round-trips");
    }

    std::ignore = Detect::unlisted(world.engines(), Detect::ports());
    std::ignore = Detect::dosbox();

    // The game's output as the bar filters it.
    {
        const std::string input = decorated();
        std::string out;

        for (int rep = 0; rep < 20; ++rep) {
            Ansi filter;

            out.clear();
            filter.filter(input, out);

            ++items;
        }

        ok(!out.empty() && !out.contains('\033'), "core: the escapes are filtered out");
    }

    tally.frames = items;
}

}
