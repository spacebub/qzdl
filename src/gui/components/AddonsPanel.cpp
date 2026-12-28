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
#include <utility>

#include "ttk/draw/Glyphs.h"
#include "ttk/draw/Pixels.h"
#include "ttk/draw/Theme.h"
#include "ttk/toolkit/Root.h"
#include "ttk/toolkit/layout/Box.h"
#include "ttk/toolkit/layout/Spacer.h"

#include "core/launch/Addons.h"
#include "gui/components/AddonsPanel.h"
#include "gui/components/BrowserBand.h"
#include "gui/components/Parts.h"
#include "gui/draw/Band.h"
#include "gui/model/GroupsBridge.h"
#include "gui/services/Filters.h"
#include "gui/state/State.h"

using namespace ttk;

namespace components {

// The add-on list over the file browser. Open, the list takes a third and the band the rest. Folded, the band is
// its header line at the bottom.
class AddonsPanel::Split : public Widget {
public:
    static constexpr double GAP = 4.0;

    explicit Split(Reach *reach)
        : files(append(std::make_unique<AddonList>(reach))),
          band(append(std::make_unique<BrowserBand>(reach, [this] { slide(); }))) {}

    void arrange(Typeface &type) override {
        const double list = listHeight();

        files->place(BLRect{_box.x, _box.y, _box.w, list}, type);
        band->place(BLRect{_box.x, _box.y + list + GAP, _box.w, std::max(0.0, _box.h - list - GAP)}, type);
    }

    // Lays out a step of the slide. The band and the gap over it move as they are, and cover or uncover the list.
    void slide() {
        const BrowserRows &rows = band->rows();
        const double was = files->box().h;
        const double from = files->offset();
        const double rowsFrom = rows.offset();
        const bool bars = files->scrollable();
        const bool rowBars = rows.scrollable();

        arrange(root()->type());

        const double is = files->box().h;

        // The rows are as wide as their scroll bar leaves them, and an empty list centres what it says.
        if (State::get().cfg.addonLines.empty() || files->scrollable() != bars || rows.scrollable() != rowBars
            || rows.offset() != rowsFrom) {
            invalidate();

            return;
        }

        Band::shift(*this, _box, _box.y + std::min(was, is), from - files->offset(), is - was);
        invalidate(BLRect{_box.x, band->box().y, _box.w, Band::LINE});
        invalidate(BLRect{_box.x + _box.w - Theme::lane, _box.y, Theme::lane, _box.h});
    }

    void sync(const bool browsing) const {
        files->sync();
        band->set_visible(browsing);
        band->sync();

        if (listHeight() != files->box().h && root() != nullptr) {
            root()->relayout();
        }
    }

    [[nodiscard]] double listHeight() const {
        if (!band->visible()) {
            return _box.h;
        }

        const double folded = _box.h - GAP - Band::LINE;
        const double open = _box.h / 3.0;

        return std::floor((folded + ((open - folded) * band->shown())) * Pixels::scale()) / Pixels::scale();
    }

    AddonList *files;
    BrowserBand *band;
};

AddonsPanel::AddonsPanel(Reach *reach) : _reach(reach) {
    Box *inside = append(Box::column());

    inside->pad(16.0)->spacing(12.0);

    Box *head = inside->append(Box::row());

    _head = head;
    head->spacing(8.0)->cross(Box::Place::Centre);
    head->fixedHeight = Theme::controlSmall;

    _title = panelTitle(head, "Add-ons");

    _view = head->append(std::make_unique<MultistateSwitch>([this](const int value) {
        _reach->config.lists().setAddonView(static_cast<State::AddonView>(value));
        _reach->touch();
    }));
    _view->compact()->set_options({
            {.value = static_cast<int>(State::AddonView::Groups), .label = "Groups", .badge = false},
            {.value = static_cast<int>(State::AddonView::LoadOrder), .label = "Load order", .badge = false},
    });

    _spacer = head->append(std::make_unique<Spacer>());

    _newGroup = head->append(std::make_unique<Label>("New group"));
    _newGroup->tone(&Theme::Palette::muted);
    _newGroup->hint = "Add a group to sort the add-ons into";
    _newGroup->on_click([this] {
        _reach->prompt("New group", "Name", "New group", "Create", [this](const std::string &named) {
            _reach->config.groups().add(GroupsBridge::List::Files, named);
        });
    });

    _loaded = head->append(std::make_unique<Pill>());
    _loaded->kind(Pill::Kind::Muted)->dot(false);

    GlyphButton *add = head->append(std::make_unique<GlyphButton>(Glyphs::Glyph::Plus, [this] {
        const Addons::Type types = State::get().cfg.addons;

        _reach->files.open(
                "Add files",
                Filters::addon(),
                false,
                Addons::has(types, Addons::Type::folder),
                true,
                LastDir::WAD,
                [this](const std::vector<std::string> &paths, bool) {
                    _reach->config.lists().addFiles(paths);
                    _split->files->sync();
                    _split->files->scroll_to(_split->files->reach());
                    _reach->touch();
                },
                {},
                {},
                [types](const std::string_view name) {
                    return Addons::takes(types, Addons::typeOf(name)) ? std::string()
                                                                      : std::string(Filters::UNSUPPORTED);
                });
    }));

    add->tooltip("Add files");
    add->fixedWidth = Theme::controlSmall;

    _clearFiles = head->append(std::make_unique<GlyphButton>(Glyphs::Glyph::Trash, [this] {
        _reach->ask("Clear the file list?",
                    "Every file in this profile's list is removed. The files themselves are left "
                    "alone, and the rest of the profile is untouched.",
                    "Clear",
                    true,
                    [this] { _reach->config.lists().clearFiles(); });
    }));

    _clearFiles->tone(&Theme::Palette::muted, &Theme::Palette::danger)->tooltip("Remove every file from this profile");
    _clearFiles->fixedWidth = Theme::controlSmall;

    Panel *trough = inside->append(std::make_unique<Panel>());

    trough->inset = true;
    trough->stretch = 1.0;

    Box *lane = trough->append(Box::column());

    lane->pad(6.0);

    _split = lane->append(std::make_unique<Split>(reach));
    _split->stretch = 1.0;

    _note = inside->append(std::make_unique<Label>());
    _note->font(400, Theme::fontSmall)->tone(&Theme::Palette::warning)->wrap();
    _note->set_visible(false);
}

void AddonsPanel::sync() const {
    const State::Cfg &cfg = State::get().cfg;

    _split->sync(cfg.fileBrowser);

    // The view sits beside the title while it shows, and the title takes the spare room while it does not.
    _title->stretch = cfg.addonsGrouped ? 0.0 : 1.0;
    _spacer->set_visible(cfg.addonsGrouped);
    _view->set_visible(cfg.addonsGrouped);
    _view->set_current(static_cast<int>(State::get().nav.addons));
    _newGroup->set_visible(cfg.groupAddons);

    const auto loads = std::ranges::count_if(cfg.files, [&cfg](const State::FileRow &row) {
        return row.loaded && !row.leftOut && Addons::takes(cfg.addons, row.type);
    });

    _loaded->set_visible(!cfg.files.empty());
    _loaded->set_text(std::cmp_equal(loads, cfg.files.size())
                              ? std::to_string(cfg.files.size()) + " loaded"
                              : std::to_string(loads) + " of " + std::to_string(cfg.files.size()) + " loaded");

    _clearFiles->set_enabled(!cfg.files.empty());

    _note->set_visible(!cfg.patchWarning.empty());
    _note->set_text(cfg.patchWarning);
}

double AddonsPanel::least(Typeface &type) const {
    return _newGroup->visible() ? std::max(LEAST, _head->natural_width(type) + 32.0) : LEAST;
}

}
