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

#include <functional>
#include <memory>
#include <utility>

#include "ttk/toolkit/controls/Button.h"
#include "ttk/toolkit/controls/Fact.h"
#include "ttk/toolkit/controls/Field.h"
#include "ttk/toolkit/controls/Label.h"
#include "ttk/toolkit/controls/MultistateSwitch.h"
#include "ttk/toolkit/controls/Toggle.h"
#include "ttk/toolkit/layout/Box.h"
#include "ttk/toolkit/layout/Pair.h"
#include "ttk/toolkit/layout/Panel.h"
#include "ttk/toolkit/layout/Picture.h"
#include "ttk/toolkit/layout/Rule.h"
#include "ttk/toolkit/layout/Scroll.h"
#include "ttk/toolkit/layout/Spacer.h"
#include "ttk/toolkit/layout/Wrap.h"
#include "ttk/util/Desktop.h"
#include "ttk/util/Format.h"

#include "core/config/Schema.h"
#include "gui/components/Parts.h"
#include "gui/draw/Mark.h"
#include "gui/pages/SettingsPage.h"
#include "gui/services/Filters.h"
#include "gui/state/State.h"

using namespace ttk;

namespace {


// A heading inside a panel.
}

namespace pages {

SettingsPage::Dosbox SettingsPage::dosboxKind(const std::string &path) {
    if (path.empty()) {
        return Dosbox::None;
    }

    if (!Format::is_file(path)) {
        return Dosbox::Missing;
    }

    return Format::same_file(path, State::get().cfg.systemDosbox) ? Dosbox::Detected : Dosbox::Custom;
}

SettingsPage::SettingsPage(Reach *reach) : _reach(reach), _mark(Mark::of(128)) {
    Box *column = append(Box::column());

    column->spacing(16.0);

    Box *head = column->append(Box::column());

    head->spacing(3.0)->pad(Theme::bleed, 0.0);

    head->append(std::make_unique<Label>("Settings"))
            ->font(Theme::palette().headingWeight, Theme::fontDisplay)
            ->tone(&Theme::Palette::text);

    head->append(std::make_unique<Label>("How launching behaves, and where all of it is kept"))
            ->font(400, Theme::fontSmall)
            ->tone(&Theme::Palette::faint);

    _scroll = column->append(std::make_unique<Scroll>());
    _scroll->stretch = 1.0;

    _body = static_cast<Box *>(_scroll->hold(Box::column()));
    _body->spacing(16.0)->pad(Theme::bleed, 0.0, Theme::bleed, 8.0);
    _body->minWidth = 360.0 + (Theme::bleed * 2.0);

    // --- Behaviour ---

    Panel *behaviour = _body->append(std::make_unique<Panel>());
    Box *inside = behaviour->append(Box::column());

    inside->pad(16.0)->spacing(16.0);

    components::panelTitle(inside, "Behaviour");

    Box *fields = inside->append(std::make_unique<Pair>(760.0));

    fields->spacing(Theme::gutter)->cross(Box::Place::End);

    _always = fields->append(std::make_unique<Field>("Always add these arguments", [this](const std::string &value) {
        _reach->config.settings().setAlwaysAdd(value);
    }));

    _always->placeholder("Added to every launch, whatever the profile")->mono();

    _dosbox = fields->append(std::make_unique<Field>(
            "DOSBox", [this](const std::string &value) { _reach->config.settings().setDosbox(value); }));

    _dosbox->placeholder("Only for source ports that are DOS programs")->mono();

    _dosbox->icon(Glyphs::Glyph::Folder, "Browse", [this] {
        _reach->files.open("Select DOSBox",
                           Filters::port(),
                           false,
                           false,
                           false,
                           LastDir::SRC,
                           Picked::first([this](const std::string &path) {
                               _reach->config.settings().setDosbox(path);
                               _reach->touch();
                           }));
    });

    inside->append(std::make_unique<Rule>());

    Box *switches = inside->append(Box::column());

    switches->spacing(18.0);

    Box *first = switches->append(std::make_unique<Pair>(560.0));

    first->spacing(Theme::gutter);

    _closing = first->append(std::make_unique<Toggle>(
            "Close on launch", [this](const bool on) { _reach->config.settings().setAutoClose(on); }));

    _closing->hint = "Quit ZDL4 as soon as the source port has started";

    _paths = first->append(std::make_unique<Toggle>(
            "Show file paths", [this](const bool on) { _reach->config.settings().setShowPaths(on); }));

    _paths->hint = "Show the directory a file came from underneath its name in Games and Add-ons";

    Box *second = switches->append(std::make_unique<Pair>(560.0));

    second->spacing(Theme::gutter);

    _atOnce = second->append(std::make_unique<Toggle>("Open .zdl files as a game", [this](const bool on) {
        _reach->config.settings().setLaunchZdlImmediately(on);
    }));

    _atOnce->hint = "A .zdl opened with ZDL4 starts the game and shows no window. Off, it opens as a profile";

    _perProfile = second->append(std::make_unique<Toggle>(
            "Per profile port config", [this](const bool on) { _reach->config.settings().setProfileConfigs(on); }));

    _perProfile->hint = "Each profile keeps the source port's settings in a file of its own, "
                        "instead of every profile sharing one";

#ifdef _WIN32
    Box *third = switches->append(std::make_unique<Pair>(560.0));

    third->spacing(Theme::gutter);

    _associate = third->append(std::make_unique<Toggle>("Associate .zdl files with ZDL4", [this](const bool on) {
        _reach->config.settings().setZdlAssociated(on);
    }));

    _associate->hint = "Gives .zdl files the ZDL icon, and opening one launches it without showing this window";
#endif

    Box *groups = switches->append(std::make_unique<Pair>(560.0));

    groups->spacing(Theme::gutter);

    _groupLibrary = groups->append(std::make_unique<Toggle>(
            "Group the library", [this](const bool on) { _reach->config.settings().setGroupLibrary(on); }));

    _groupLibrary->hint = "Sort profiles and games into groups you name";

    _groupAddons = groups->append(std::make_unique<Toggle>(
            "Group add-ons", [this](const bool on) { _reach->config.settings().setGroupAddons(on); }));

    _groupAddons->hint = "Sort the add-ons of a profile into groups you name";

    Box *browser = switches->append(std::make_unique<Pair>(560.0));

    browser->spacing(Theme::gutter);

    _fileBrowser = browser->append(std::make_unique<Toggle>(
            "Add-on file browser", [this](const bool on) { _reach->config.settings().setFileBrowser(on); }));

    _fileBrowser->hint = "Lists the add-on files of a folder under the add-ons of a profile";

    _fileBrowserFolder = browser->append(std::make_unique<Field>(
            "", [this](const std::string &value) { _reach->config.settings().setFileBrowserFolder(value); }));

    _fileBrowserFolder->placeholder("The folder to list")->mono();

    _fileBrowserFolder->icon(Glyphs::Glyph::Folder, "Browse", [this] {
        _reach->files.open("Select the folder to list",
                           {},
                           true,
                           false,
                           false,
                           LastDir::WAD,
                           Picked::first([this](const std::string &path) {
                               _reach->config.settings().setFileBrowserFolder(path);
                               _reach->touch();
                           }));
    });

    inside->append(std::make_unique<Rule>());

    const auto choice = [inside](const char *caption, std::function<void(int)> picked) {
        Box *row = inside->append(Box::row());

        row->spacing(12.0)->cross(Box::Place::Centre);
        row->fixedHeight = Theme::control;

        row->append(std::make_unique<Label>(caption))->font(400, Theme::fontBody)->tone(&Theme::Palette::text);
        row->append(std::make_unique<Spacer>());

        return row->append(std::make_unique<MultistateSwitch>(std::move(picked)));
    };

    _startView = choice("Default library page", [this](const int value) {
        _reach->config.settings().setStartView(static_cast<StartView>(value));
    });

    _startView->set_options({
            {.value = static_cast<int>(StartView::Profiles), .label = "Profiles"},
            {.value = static_cast<int>(StartView::Games), .label = "Games"},
    });

    _layout = choice("Layout", [this](const int value) { _reach->config.settings().setWideMode(value != 0); });

    _layout->set_options({
            {.value = 0, .label = "Compact"},
            {.value = 1, .label = "Wide"},
    });

    // --- Configuration ---

    Panel *kept = _body->append(std::make_unique<Panel>());
    Box *where = kept->append(Box::column());

    where->pad(16.0)->spacing(16.0);

    components::panelTitle(where, "Configuration");

    _configFile = where->append(std::make_unique<Fact>("File", ""));
    _configFile->path()->on_click("Show in file explorer",
                                  [] { Desktop::open(Format::directory_of(State::get().cfg.path)); });

    _dataDirectory = where->append(std::make_unique<Fact>("Data directory", ""));
    _dataDirectory->path()->on_click("Profile folders, fetched ports and downloads are kept here",
                                     [] { Desktop::open(State::get().cfg.dataDirectory); });

    Wrap *buttons = where->append(std::make_unique<Wrap>());

    buttons->spacing(8.0, 8.0);

    buttons->append(std::make_unique<Button>("Open a config",
                                             [this] {
                                                 _reach->files.open("Open a config file",
                                                                    Filters::config(),
                                                                    false,
                                                                    false,
                                                                    false,
                                                                    LastDir::CONFIG,
                                                                    Picked::first([this](const std::string &path) {
                                                                        _reach->config.settings().load(path);
                                                                        _reach->touch();
                                                                    }));
                                             }))
            ->glyph(Glyphs::Glyph::Folder)
            ->compact()
            ->tooltip("Work on a different config file from here on");

    buttons->append(std::make_unique<Button>("Save as",
                                             [this] {
                                                 _reach->files.open_save("Save the config as",
                                                                         Filters::config(),
                                                                         LastDir::CONFIG,
                                                                         Format::file_name(State::get().cfg.path),
                                                                         Picked::first([this](const std::string &path) {
                                                                             _reach->config.settings().saveAs(path);
                                                                             _reach->touch();
                                                                         }));
                                             }))
            ->glyph(Glyphs::Glyph::Save)
            ->compact()
            ->tooltip("Write this config somewhere else and work on it there from now on");

    _adopt = buttons->append(std::make_unique<Button>("Use as the user config", [this] {
        _reach->ask("Use this as the user config?",
                    "This config replaces the one ZDL4 opens by default, at "
                            + Format::pretty_path(State::get().cfg.path) + ".",
                    "Replace it",
                    false,
                    [this] { _reach->config.settings().adoptAsUserConfig(); });
    }));

    _adopt->glyph(Glyphs::Glyph::Check)->compact()->tooltip("Make this the one ZDL4 opens by default");

    buttons
            ->append(std::make_unique<Button>(
                    "Clear",
                    [this] {
                        _reach->ask("Clear everything?",
                                    "Every profile, every game and every source port is removed. Nothing on disk "
                                    "is touched, but this config is emptied and cannot be got back.",
                                    "Clear everything",
                                    true,
                                    [this] { _reach->config.settings().clearEverything(); });
                    }))
            ->kind(Button::Kind::Danger)
            ->glyph(Glyphs::Glyph::Trash)
            ->compact()
            ->tooltip("Empties this config. Every profile with the files and settings in it, every "
                      "game, and every source port. The wads and the ports themselves are left where "
                      "they are");

    where->append(std::make_unique<Rule>());

    Box *portable = where->append(Box::column());

    portable->spacing(4.0);

    _portable = portable->append(std::make_unique<Toggle>(
            "Portable mode", [this](const bool on) { _reach->config.settings().setPortableWanted(on); }));

    _portable->hint = "Keeps the config, profile folders, fetched ports and downloads next to the program";

    _pending = portable->append(std::make_unique<Label>("Takes effect the next time ZDL4 starts"));
    _pending->font(400, Theme::fontSmall)->tone(&Theme::Palette::warning);
    _pending->set_visible(false);

    // --- Downloads ---

    Panel *shelf = _body->append(std::make_unique<Panel>());
    Box *cache = shelf->append(Box::column());

    cache->pad(16.0)->spacing(14.0);

    components::panelTitle(cache, "Downloads");

    Box *row = cache->append(Box::row());

    row->spacing(14.0)->cross(Box::Place::Centre);

    Box *told = row->append(Box::column());

    told->spacing(6.0);
    told->stretch = 1.0;

    _downloads = told->append(std::make_unique<Fact>("Directory", ""));
    _downloads->path()->on_click("Show in file explorer",
                                 [] { Desktop::open(State::get().downloads.downloadDirectory); });

    _kept = told->append(std::make_unique<Label>());
    _kept->font(400, Theme::fontSmall)->tone(&Theme::Palette::faint);

    _empty = row->append(std::make_unique<Button>("Clear", [this] {
        _reach->ask("Clear the downloads?",
                    "The archives ZDL4 fetched are deleted. Every port already unpacked stays "
                    "where it is, and anything fetched after this comes down the wire afresh.",
                    "Clear",
                    true,
                    [this] { _reach->downloads.clearDownloads(); });
    }));

    _empty->kind(Button::Kind::Danger)->glyph(Glyphs::Glyph::Trash)->compact();

    // --- The footer ---

    Panel *about = _body->append(std::make_unique<Panel>());

    about->fixedHeight = 76.0;

    Box *footer = about->append(Box::row());

    footer->pad(16.0, 0.0)->spacing(14.0)->cross(Box::Place::Centre);

    Picture *mark = footer->append(std::make_unique<Picture>(_mark));

    mark->fixedWidth = 40.0;
    mark->fixedHeight = 40.0;

    Box *said = footer->append(Box::column());

    said->spacing(2.0)->align(Box::Place::Centre);
    said->stretch = 1.0;

    _version = said->append(std::make_unique<Label>());
    _version->font(600, Theme::fontBody)->tone(&Theme::Palette::text);

    _blurb = said->append(std::make_unique<Label>());
    _blurb->font(400, Theme::fontSmall)->tone(&Theme::Palette::faint);

    footer->append(std::make_unique<Button>("About",
                                            [this] {
                                                _reach->showAbout();

                                                _reach->touch();
                                            }))
            ->compact();
}

void SettingsPage::sync() {
    const State::Cfg &cfg = State::get().cfg;

    if (!_measured) {
        _measured = true;

        _reach->downloads.measure();
    }

    if (_always->text() != cfg.alwaysAdd) {
        _always->set_text(cfg.alwaysAdd);
    }

    const std::string dosbox = cfg.dosbox.empty() ? cfg.systemDosbox : cfg.dosbox;

    if (_dosbox->text() != dosbox) {
        _dosbox->set_text(dosbox);
    }

    switch (dosboxKind(dosbox)) {
        case Dosbox::None:
            _dosbox->badge("Not found", Pill::Kind::Warning);
            break;
        case Dosbox::Missing:
            _dosbox->badge("Missing", Pill::Kind::Danger);
            break;
        case Dosbox::Detected:
            _dosbox->badge("Detected", Pill::Kind::Success);
            break;
        case Dosbox::Custom:
            _dosbox->badge("Custom", Pill::Kind::None);
            break;
    }

    _closing->set_checked(cfg.autoClose);
    _paths->set_checked(cfg.showPaths);
    _atOnce->set_checked(cfg.launchZdlImmediately);
#ifdef _WIN32
    _associate->set_checked(cfg.zdlAssociated);
#endif
    _perProfile->set_checked(cfg.profileConfigs);
    _groupLibrary->set_checked(cfg.groupLibrary);
    _groupAddons->set_checked(cfg.groupAddons);
    _fileBrowser->set_checked(cfg.fileBrowser);
    _fileBrowserFolder->set_visible(cfg.fileBrowser);

    if (_fileBrowserFolder->text() != cfg.fileBrowserFolder) {
        _fileBrowserFolder->set_text(cfg.fileBrowserFolder);
    }

    _portable->set_checked(cfg.portableWanted);
    _pending->set_visible(cfg.portableWanted != cfg.portableRunning);

    _startView->set_current(static_cast<int>(cfg.startView));
    _layout->set_current(cfg.wideMode ? 1 : 0);

    _configFile->set_value(cfg.path);
    _dataDirectory->set_value(cfg.dataDirectory);

    _adopt->set_visible(cfg.openedByHand);

    _downloads->set_value(State::get().downloads.downloadDirectory);
    _kept->set_text(State::get().downloads.cachedText
                    + " kept · what a port was fetched from stays here, so fetching it again "
                      "does not bring it down twice");

    _empty->set_enabled(State::get().downloads.cached);
    _empty->tooltip(State::get().downloads.cached
                            ? "Delete what was downloaded. The ports already unpacked are left alone"
                            : "There is nothing being kept");

    _version->set_text("ZDL4 " + State::get().sys.version);
    _blurb->set_text("A launcher for Doom engine source ports · " + State::get().sys.runtime);
}

}
