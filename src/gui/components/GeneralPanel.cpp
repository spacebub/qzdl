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
#include <cstddef>
#include <filesystem>
#include <string>
#include <system_error>

#include "ttk/draw/Glyphs.h"
#include "ttk/draw/Theme.h"
#include "ttk/toolkit/layout/Rule.h"
#include "ttk/util/Desktop.h"

#include "core/config/Profile.h"
#include "gui/components/GeneralPanel.h"
#include "gui/components/Parts.h"
#include "gui/services/Filters.h"
#include "gui/state/State.h"

using namespace ttk;

namespace components {

using Dialect::Feature;

namespace {

// The width of the caption column, which lines the controls up under each other.
constexpr double CAPTION = 132.0;

}

GeneralPanel::GeneralPanel(Reach *reach)
    : CollapsiblePanel("General", [reach](const bool open) { reach->config.panels().setGeneralOpen(open); }),
      _reach(reach) {
    Box *body = CollapsiblePanel::body();

    // A line of the form under a rule: the caption in a column of its own, then the controls.
    const auto line = [body](const char *caption, const double tall) {
        Box *made = body->append(Box::column());

        made->spacing(12.0);
        made->append(std::make_unique<Rule>());

        Box *row = made->append(Box::row());

        row->fixedHeight = tall;
        row->spacing(24.0)->cross(Box::Place::Centre);

        Label *named = row->append(std::make_unique<Label>(caption));

        named->section();
        named->fixedWidth = CAPTION;

        return made;
    };

    const auto controls = [](const Box *of) { return static_cast<Box *>(of->children().back().get()); };

    const auto toggles = [this, &controls](const Box *into, const Options::Group shown) {
        for (std::size_t at = 0; at < Options::ALL.size(); ++at) {
            if (Options::ALL[at].group == shown) {
                _toggles[at] = controls(into)->append(optionToggle(_reach->config, Options::ALL[at]));
            }
        }
    };

    _files = line("Files", Theme::controlSmall);
    toggles(_files, Options::Group::files);

    _sound = line("Sound", Theme::controlSmall);
    toggles(_sound, Options::Group::sound);

    _display = line("Display", Theme::control);

    _mode = controls(_display)->append(std::make_unique<MultistateSwitch>(
            [this](const int value) { _reach->config.profile().setDisplay(static_cast<Display>(value)); }));

    _mode->set_options({
            {.value = static_cast<int>(Display::Port), .label = "Port"},
            {.value = static_cast<int>(Display::Window), .label = "Window"},
            {.value = static_cast<int>(Display::Fullscreen), .label = "Fullscreen"},
    });

    _screenshots = line("Screenshots", Theme::control);

    Box *shots = controls(_screenshots);

    _shots = shots->append(std::make_unique<MultistateSwitch>([this](const int value) {
        const auto picked = static_cast<Screenshots>(value);

        _reach->config.profile().setScreenshots(picked);

        // Custom with nowhere to go yet asks for the folder at once.
        if (picked == Screenshots::Custom && State::get().cfg.screenshotPath.empty()) {
            pickFolder();
        }
    }));

    _shots->set_options({
            {.value = static_cast<int>(Screenshots::Port), .label = "Port"},
            {.value = static_cast<int>(Screenshots::Profile), .label = "Profile"},
            {.value = static_cast<int>(Screenshots::Custom), .label = "Custom"},
    });

    _where = shots->append(std::make_unique<Label>());
    // The path and the field take what the row has left, so a short row shortens them, not the caption.
    _where->stretch = 1.0;
    _where->path()->on_click([] {
        const std::string &folder = State::get().cfg.screenshotPath;
        std::error_code made;

        if (folder.empty()) {
            return;
        }

        std::filesystem::create_directories(std::filesystem::path(folder), made);
        Desktop::open(folder);
    });
    _where->hint = "Show in file explorer";

    _folder = shots->append(std::make_unique<Field>(
            "", [this](const std::string &value) { _reach->config.profile().setScreenshotFolder(value); }));

    _folder->placeholder("No folder picked yet, so the port picks one")->mono();
    _folder->icon(Glyphs::Glyph::Folder, "Browse", [this] { pickFolder(); });
    _folder->minWidth = 0.0;
    _folder->stretch = 1.0;
}

void GeneralPanel::pickFolder() const {
    _reach->files.open("Select a screenshots folder",
                       {},
                       true,
                       false,
                       false,
                       LastDir::GENERAL,
                       Picked::first([this](const std::string &path) {
                           _reach->config.profile().setScreenshotFolder(path);
                           _reach->touch();
                       }));
}

void GeneralPanel::sync() {
    const State::Cfg &cfg = State::get().cfg;
    const Dialect::Features &features = cfg.features;
    const auto offers = [&features](const Options::Group group) {
        return std::ranges::any_of(Options::ALL, [&features, group](const Options::Option &option) {
            return option.group == group && features.has(option.feature);
        });
    };
    const bool files = offers(Options::Group::files);
    const bool sound = offers(Options::Group::sound);

    set_visible(files || sound || features.has(Feature::fullscreen) || features.has(Feature::shotdir));
    set_open(cfg.generalOpen);

    _files->set_visible(files);
    _sound->set_visible(sound);

    for (std::size_t at = 0; at < Options::ALL.size(); ++at) {
        if (_toggles[at] != nullptr) {
            syncOption(_toggles[at], at);
        }
    }

    _display->set_visible(features.has(Feature::fullscreen));
    _mode->set_current(static_cast<int>(cfg.display));
    _mode->hint = features.has(Feature::displayKept)
                          ? "Window or fullscreen for this profile. The port keeps the choice in its settings, "
                            "and Port runs it as it last ran"
                          : "Window or fullscreen for this profile. Port runs it as the port is set";

    _screenshots->set_visible(features.has(Feature::shotdir));
    _shots->set_current(static_cast<int>(cfg.screenshots));

    // The port keeps its own under Port, so there is no directory to show.
    _where->set_visible(cfg.screenshots == Screenshots::Profile);
    _where->set_text(cfg.screenshotPath);
    _folder->set_visible(cfg.screenshots == Screenshots::Custom);

    if (_folder->text() != cfg.screenshotFolder) {
        _folder->set_text(cfg.screenshotFolder);
    }
}

}
