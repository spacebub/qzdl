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
#include <cmath>
#include <string>

#include "ttk/draw/Glyphs.h"
#include "ttk/draw/Theme.h"
#include "ttk/toolkit/controls/Button.h"
#include "ttk/toolkit/controls/Label.h"
#include "ttk/toolkit/layout/Scroll.h"
#include "ttk/toolkit/layout/Spacer.h"

#include "gui/pages/ProfilePage.h"
#include "gui/services/Filters.h"
#include "gui/state/State.h"

using namespace ttk;

namespace pages {

namespace {

constexpr double ADDONS_FLOOR = 340.0;

// The share of the page the add-ons take, so the sections under them peek in.
constexpr double ADDONS_SHARE = 0.75;

}

ProfilePage::ProfilePage(Reach *reach) : _reach(reach) {
    Box *column = append(Box::column());

    column->spacing(16.0);

    _head = column->append(std::make_unique<components::ProfileHead>(reach));

    Scroll *scroll = column->append(std::make_unique<Scroll>());

    scroll->stretch = 1.0;

    Box *body = static_cast<Box *>(scroll->hold(Box::column()));

    _body = body;
    body->spacing(16.0)->pad(Theme::bleed, 0.0, Theme::bleed, 8.0);

    Box *top = body->append(Box::row());

    _top = top;
    top->spacing(16.0);

    _addons = top->append(std::make_unique<components::AddonsPanel>(reach));
    _addons->stretch = 1.0;

    _run = top->append(std::make_unique<components::RunPanel>(reach));
    _run->fixedWidth = components::RunPanel::WIDTH;

    _general = body->append(std::make_unique<components::GeneralPanel>(reach));
    _gameplay = body->append(std::make_unique<components::GameplayPanel>(reach));
    _replay = body->append(std::make_unique<components::ReplayPanel>(reach, [this, scroll, body] {
        _reach->config.panels().setGameplayOpen(true);

        // Its top stays put while it opens, so the scroll can be set before the next layout.
        scroll->scroll_to(_gameplay->box().y - body->box().y);
    }));
    _saves = body->append(std::make_unique<components::SavesPanel>(reach));
    _net = body->append(std::make_unique<components::NetPanel>(reach));

    // --- no profiles ---

    _none = append(Box::column());
    _none->spacing(18.0)->align(Box::Place::Centre)->cross(Box::Place::Centre);
    _none->set_visible(false);

    Label *title = _none->append(std::make_unique<Label>("No profiles"));

    title->font(600, Theme::fontMedium)->tone(&Theme::Palette::muted);
    title->fixedWidth = 420.0;

    Label *said = _none->append(std::make_unique<Label>(
            "A profile holds a game, the port it runs on and whatever is loaded over them, under a "
            "name. This config has none."));

    said->font(400, Theme::fontSmall)->tone(&Theme::Palette::faint)->wrap();
    said->fixedWidth = 420.0;

    Box *buttons = _none->append(Box::row());

    buttons->spacing(8.0);
    buttons->fixedWidth = 420.0;
    buttons->fixedHeight = Theme::control;

    buttons->append(std::make_unique<Button>("New profile",
                                             [this] {
                                                 _reach->prompt("New profile",
                                                                "Name",
                                                                "New profile",
                                                                "Create",
                                                                [this](const std::string &named) {
                                                                    _reach->config.profile().addProfile(named);
                                                                });
                                             }))
            ->kind(Button::Kind::Primary)
            ->glyph(Glyphs::Glyph::Plus);

    buttons->append(std::make_unique<Button>("Import a .zdl",
                                             [this] {
                                                 _reach->files.open("Load a .zdl launch config",
                                                                    Filters::zdl(),
                                                                    false,
                                                                    false,
                                                                    false,
                                                                    LastDir::ZDL,
                                                                    Picked::first([this](const std::string &path) {
                                                                        _reach->config.profile().loadZdl(path);
                                                                        _reach->touch();
                                                                    }));
                                             }))
            ->kind(Button::Kind::Ghost)
            ->glyph(Glyphs::Glyph::Download)
            ->tooltip("Read a .zdl launch config in as a profile of its own");

    buttons->append(std::make_unique<Spacer>());
}

void ProfilePage::arrange(Typeface &type) {
    // A floor, not a ceiling: the row grows with whatever The run holds.
    _top->minHeight = std::max(ADDONS_FLOOR, std::floor((_box.h - _head->natural_height(type, _box.w)) * ADDONS_SHARE));

    // Add-ons floor, gap, and the run panel: under this the page is cut, not squeezed.
    _addons->minWidth = _addons->least(type);
    _body->minWidth = _addons->minWidth + 16.0 + components::RunPanel::WIDTH + (Theme::bleed * 2.0);

    Widget::arrange(type);
}

void ProfilePage::sync() const {
    const bool empty = State::get().cfg.profileIndex < 0;

    _none->set_visible(empty);
    children().front()->set_visible(!empty);

    if (empty) {
        return;
    }

    _head->sync();
    _addons->sync();
    _run->sync();
    _general->sync();
    _gameplay->sync();
    _replay->sync();
    _saves->sync();
    _net->sync();
}

}
