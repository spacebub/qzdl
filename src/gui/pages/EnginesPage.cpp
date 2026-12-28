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
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "ttk/draw/Glyphs.h"
#include "ttk/toolkit/Root.h"
#include "ttk/toolkit/controls/Button.h"
#include "ttk/toolkit/controls/Fact.h"
#include "ttk/toolkit/controls/GlyphButton.h"
#include "ttk/toolkit/controls/Label.h"
#include "ttk/toolkit/controls/MultistateSwitch.h"
#include "ttk/toolkit/layout/Box.h"
#include "ttk/toolkit/layout/Panel.h"
#include "ttk/toolkit/layout/Scroll.h"
#include "ttk/toolkit/layout/Spacer.h"
#include "ttk/util/Desktop.h"
#include "ttk/util/Format.h"

#include "core/config/Session.h"
#include "core/launch/Dialect.h"
#include "core/wad/FileInfo.h"
#include "gui/components/EngineCard.h"
#include "gui/components/Parts.h"
#include "gui/draw/Cards.h"
#include "gui/draw/DropMark.h"
#include "gui/model/ListsBridge.h"
#include "gui/pages/EnginesPage.h"
#include "gui/services/Filters.h"
#include "gui/state/State.h"

using namespace ttk;

namespace {

// The engine cards sit closer together than the library's, which is why this is not
// Theme::gutter.
constexpr double GUTTER = 16.0;
constexpr double NARROWEST = 330.0;

// The gap above the first row.
constexpr double TOP = 2.0;
constexpr double INSTALLED_ROW = 152.0;
constexpr double BROWSE_ROW = 186.0;

// A pill on an installed card. The value is the importance: the lower, the longer it stays when the pills fold.
enum class EngineTag : std::uint8_t {
    Missing,
    PickVersion,
    Flatpak,
    Dos,
    Managed,
    Detected,
};

struct PillLook {
    State::BadgeSpec spec;
    std::string_view hint;
};

PillLook lookOf(const EngineTag pill) {
    switch (pill) {
        case EngineTag::Missing:
            return {
                    .spec = {.text = "Missing", .kind = State::BadgeKind::Danger, .dot = true},
                    .hint = "",
            };
        case EngineTag::PickVersion:
            return {
                    .spec = {.text = "Pick a version", .kind = State::BadgeKind::Warning, .dot = false},
                    .hint = "Treated as the latest release until a version is picked",
            };
        case EngineTag::Flatpak:
            return {
                    .spec = {.text = "Flatpak", .kind = State::BadgeKind::Muted, .dot = false},
                    .hint = "Runs through flatpak run",
            };
        case EngineTag::Dos:
            return {
                    .spec = {.text = "DOS", .kind = State::BadgeKind::Muted, .dot = false},
                    .hint = "",
            };
        case EngineTag::Managed:
            return {
                    .spec = {.text = "Managed", .kind = State::BadgeKind::None, .dot = false},
                    .hint = "Downloaded and updated by ZDL4",
            };
        case EngineTag::Detected:
            break;
    }

    return {
            .spec = {.text = "Detected", .kind = State::BadgeKind::Success, .dot = false},
            .hint = "",
    };
}

std::vector<EngineTag> pillsOf(const State::NameRow &engine) {
    std::vector<EngineTag> pills;

    // A card keeps its last tags when they fold, so the most important goes last.
    if (engine.detected && !engine.missing) {
        pills.push_back(EngineTag::Detected);
    }

    if (engine.managed) {
        pills.push_back(EngineTag::Managed);
    }

    if (engine.dosbox) {
        pills.push_back(EngineTag::Dos);
    }

    if (engine.flatpak) {
        pills.push_back(EngineTag::Flatpak);
    }

    if (engine.needsVersion) {
        pills.push_back(EngineTag::PickVersion);
    }

    if (engine.missing) {
        pills.push_back(EngineTag::Missing);
    }

    return pills;
}

}

namespace pages {


// The cards, the tile that adds one, and the note under the browse shelf.
class EnginesPage::Shelf : public Widget {
public:
    explicit Shelf(EnginesPage *view) : _view(view) { _takesPointer = true; }

    // The browse cards carry a line more than the installed ones.
    [[nodiscard]] static double rowHeight() { return installed() ? INSTALLED_ROW : BROWSE_ROW; }

    // The shelf owns the grid, so the scroller moves it.
    double natural_height(Typeface & /*type*/, const double width) override {
        _view->_reorder.set_metrics(metrics());
        _view->_reorder.set_row_height(rowHeight());
        _view->_reorder.measure(width);

        const int count = static_cast<int>(_view->_cards.size());
        const bool here = installed();
        const int rows = here ? _view->_reorder.rows_with_adder(count) : _view->_reorder.rows_for(count);

        const double shelf = rows * (_view->_reorder.row_height() + GUTTER);

        return here ? shelf + 26.0 : shelf + 2.0 + 76.0 + 34.0;
    }

    void arrange(Typeface &type) override {
        _view->_reorder.set_row_height(rowHeight());
        _view->_reorder.place(_box);

        const int count = static_cast<int>(_view->_cards.size());

        for (int index = 0; index < count; ++index) {
            components::EngineCard *card = _view->_cards[static_cast<size_t>(index)];
            const int at = _view->_reorder.slot(index);

            const double carryX = index == _view->_reorder.origin() ? _view->_reorder.carry_x() : 0.0;
            const double carryY = index == _view->_reorder.origin() ? _view->_reorder.carry_y() : 0.0;

            const BLRect was = card->box();
            const BLRect cell{_view->_reorder.cell_x(at),
                              _view->_reorder.cell_y(at),
                              _view->_reorder.cell(),
                              _view->_reorder.row_height()};

            // The walk is between two places in the grid, worked out in the grid as
            // it stands now: comparing against where the card was drawn would make
            // a scroll, which moves every cell, look like a reorder.
            if (const int was_at = card->slot(); index != _view->_reorder.origin() && was_at >= 0 && was_at != at) {
                card->slideFrom(
                        _view->_reorder.cell_x(was_at) - cell.x, _view->_reorder.cell_y(was_at) - cell.y, card->now());
            }

            card->setSlot(at);

            const BLRect now{cell.x + carryX + card->slide_x(), cell.y + carryY + card->slide_y(), cell.w, cell.h};

            card->place(now, type);

            if (was.x != now.x || was.y != now.y || was.w != now.w) {
                card->invalidate(was);
                card->invalidate(now);
            }
        }

        if (_view->_kept != nullptr) {
            const double room = std::max(NARROWEST, _box.w - (Theme::bleed * 2.0));
            const int rows = _view->_reorder.rows_for(count);

            _view->_kept->parent()->parent()->place(
                    BLRect{_box.x + Theme::bleed,
                           _box.y + (rows * (_view->_reorder.row_height() + GUTTER)) + 20.0,
                           room,
                           76.0},
                    type);
        }
    }

    void paint(const Painter &painter) override {
        if (installed()) {
            paintAdder(painter);
        }

        const int carried = _view->_reorder.origin() >= 0 ? _view->_reorder.origin() : _view->_settling;

        for (const Ptr &child : children()) {
            if (carried >= 0 && std::cmp_less(carried, _view->_cards.size())
                && child.get() == _view->_cards[static_cast<size_t>(carried)]) {
                continue;
            }

            if (painter.needed(child->box())) {
                child->paint(painter);
            }
        }

        // Last, so a card in hand is over the ones it is being carried past.
        if (carried >= 0 && std::cmp_less(carried, _view->_cards.size())) {
            _view->_cards[static_cast<size_t>(carried)]->paint(painter);
        }
    }

    void hover(const Pointer &at) override {
        const BLRect adder = _view->adderBox();
        const bool over = installed() && at.x >= adder.x && at.x < adder.x + adder.w && at.y >= adder.y
                          && at.y < adder.y + adder.h;

        if (over != _lit) {
            _lit = over;

            invalidate(adder);
        }
    }

    void leave() override {
        Widget::leave();

        _lit = false;
    }

    // Only the adder answers a press, and a keyboard click lands elsewhere.
    [[nodiscard]] bool takes_focus() const override { return false; }

    bool press(const Pointer &at) override {
        const BLRect adder = _view->adderBox();

        return installed() && at.x >= adder.x && at.x < adder.x + adder.w && at.y >= adder.y
               && at.y < adder.y + adder.h;
    }

    void release(const Pointer &at) override {
        const BLRect adder = _view->adderBox();

        if (installed() && at.x >= adder.x && at.x < adder.x + adder.w && at.y >= adder.y && at.y < adder.y + adder.h) {
            _view->addEngine(Engine());
        }
    }

private:
    void paintAdder(const Painter &painter) const {
        const Theme::Palette &palette = Theme::palette();
        const BLRect box = _view->adderBox();

        if (!painter.needed(box)) {
            return;
        }

        painter.round(box, Theme::radius, _lit ? Theme::mix(palette.sunken, palette.hover, 0.85) : palette.sunken);
        painter.outline(box, Theme::radius, 1.0, _lit ? palette.accent : palette.border);

        const double side = Glyphs::span(1.6F);

        Glyphs::draw(painter.context(),
                     Glyphs::Glyph::Plus,
                     BLPoint{box.x + ((box.w - side) / 2.0), box.y + 34.0},
                     1.6F,
                     _lit ? palette.accent : palette.faint);

        painter.label(painter.font(600, Theme::fontBody),
                      BLRect{box.x + 20.0, box.y + 62.0, box.w - 40.0, 20.0},
                      Align::Centre,
                      "Add engine",
                      _lit ? palette.text : palette.muted);

        painter.paragraph(painter.font(400, Theme::fontSmall),
                          BLRect{box.x + 20.0, box.y + 88.0, box.w - 40.0, 0.0},
                          "Point ZDL4 at a source port on this machine.",
                          palette.faint);
    }

    EnginesPage *_view;

    bool _lit = false;
};

ReorderGrid::Metrics EnginesPage::metrics() {
    return {
            .bleed = Theme::bleed,
            .gutter = GUTTER,
            .top = TOP,
            .narrowest = NARROWEST,
            .row_height = INSTALLED_ROW,
            .step = State::get().cfg.wideMode ? Cards::wideStep : Cards::step,
            .header = 0.0,
    };
}

EnginesPage::EnginesPage(Reach *reach) : _reach(reach) {
    Box *column = append(Box::column());

    column->spacing(16.0);

    Box *header = column->append(Box::row());

    header->fixedHeight = 52.0;
    header->cross(Box::Place::Centre);
    header->pad(Theme::bleed, 0.0, Theme::bleed, 0.0);

    Box *head = header->append(Box::column());

    head->spacing(3.0)->align(Box::Place::Centre);
    head->stretch = 1.0;

    _title = head->append(std::make_unique<Label>("Engines"));
    _title->font(Theme::palette().headingWeight, Theme::fontDisplay)->tone(&Theme::Palette::text);

    _note = head->append(std::make_unique<Label>());
    _note->font(400, Theme::fontSmall)->tone(&Theme::Palette::faint);

    Box *tools = header->append(Box::row());

    tools->spacing(14.0)->cross(Box::Place::Centre);

    _find = tools->append(std::make_unique<Label>("Detect engines"));
    _find->tone(&Theme::Palette::muted);
    _find->hint = "Finds engines installed on this machine, adds the ones the list lacks and updates Flatpak versions";
    _find->on_click([this] { _reach->downloads.find(); });

    _recheck = tools->append(std::make_unique<Button>("Check again", [this] { _reach->downloads.refresh(true); }));

    _recheck->glyph(Glyphs::Glyph::Refresh)->compact()->tooltip("GitHub limits requests per hour");

    _which = tools->append(std::make_unique<MultistateSwitch>([this](const int value) {
        State::get().nav.engines = static_cast<State::EnginesTab>(value);

        _reach->touch();
    }));

    _which->set_options({
            {.value = static_cast<int>(State::EnginesTab::Installed), .label = "Installed"},
            {.value = static_cast<int>(State::EnginesTab::Browse), .label = "Get more"},
    });

    _scroll = column->append(std::make_unique<Scroll>());
    _scroll->stretch = 1.0;

    _grid = static_cast<Shelf *>(_scroll->hold(std::make_unique<Shelf>(this)));
    _grid->minWidth = NARROWEST + (Theme::bleed * 2.0);

    // Where to start, not where to stay.
    if (Session::get().config().engines.empty()) {
        State::get().nav.engines = State::EnginesTab::Browse;
    }
}

bool EnginesPage::installed() {
    return State::get().nav.engines == State::EnginesTab::Installed;
}

void EnginesPage::land() {
    const int from = _reorder.origin();
    const int to = _reorder.target();

    if (from < 0) {
        _reorder.landed();

        return;
    }

    // Before the grid forgets the drag, and for the cards the rebuild puts in
    // place of these.
    _settle = _reorder.offsets(_cards);
    _settling = to;

    _reorder.landed();

    if (to != from) {
        _reach->config.lists().moveEngine(from, to);
    }

    wake();
    invalidate();
}

void EnginesPage::settle(const double now) {
    if (_settle.empty()) {
        return;
    }

    if (_settle.size() != _cards.size()) {
        _settling = -1;
        _settle.clear();

        return;
    }

    for (size_t index = 0; index < _cards.size(); ++index) {
        if (const BLPoint &from = _settle[index]; from.x != 0.0 || from.y != 0.0) {
            _cards[index]->slideFrom(from.x, from.y, now);
        }
    }

    _settle.clear();
}

BLRect EnginesPage::adderBox() const {
    const int count = static_cast<int>(_cards.size());

    return BLRect{_reorder.cell_x(count), _reorder.cell_y(count), _reorder.cell(), _reorder.row_height()};
}

void EnginesPage::rebuild() {
    // A rebuild takes a carried card out of the pointer's hand, and no release
    // follows it.
    _reorder.landed();

    _grid->clear();
    _cards.clear();
    _kept = nullptr;

    const bool here = installed();

    _reorder.set_row_height(Shelf::rowHeight());

    if (here) {
        const std::vector<State::NameRow> &engines = State::get().cfg.engines;

        for (size_t index = 0; index < engines.size(); ++index) {
            const State::NameRow &engine = engines[index];
            components::EngineCard *card = _grid->append(std::make_unique<components::EngineCard>());

            card->draggable = true;
            card->name = engine.name;
            card->file = engine.file;
            card->missing = engine.missing;
            card->trouble = engine.missing;

            for (const EngineTag pill : pillsOf(engine)) {
                PillLook look = lookOf(pill);

                card->tags.push_back(std::move(look.spec));
                card->tagHints.emplace_back(look.hint);
            }

            const int at = static_cast<int>(index);
            const std::string name = engine.name;
            const std::string file = engine.file;
            const bool managed = engine.managed;

            if (!managed) {
                const auto editing = [this, at] { _reach->editEngineAt(at); };

                card->opened = editing;

                card->buttons()
                        ->append(std::make_unique<Button>("Edit", editing))
                        ->glyph(Glyphs::Glyph::Edit)
                        ->compact()
                        ->tooltip("Rename or point at another file");
            }

            GlyphButton *folder = card->buttons()->append(std::make_unique<GlyphButton>(
                    Glyphs::Glyph::Folder, [file] { Desktop::open(Format::directory_of(file)); }));

            folder->outlined()->tooltip("Show in file explorer");
            folder->fixedWidth = Theme::controlSmall;

            GlyphButton *bin = card->buttons()->append(
                    std::make_unique<GlyphButton>(Glyphs::Glyph::Trash, [this, at, name, managed] {
                        _reach->ask("Remove \"" + name + "\"?",
                                    managed ? "Everything ZDL4 unpacked is deleted and it goes "
                                              "out of every profile that named it."
                                            : "It goes out of this list and out of every profile that "
                                              "named it. The file itself is left where it is.",
                                    "Remove",
                                    true,
                                    [this, at] { _reach->downloads.forget(at); });
                    }));

            bin->outlined()
                    ->tone(&Theme::Palette::muted, &Theme::Palette::danger)
                    ->tooltip(managed ? "Delete what was fetched and remove from the list"
                                      : "Remove from the list. The file itself is left where it is");
            bin->fixedWidth = Theme::controlSmall;

            card->buttons()->append(std::make_unique<Spacer>());

            card->dragStarted = [this, index](const double x, const double y) {
                _reorder.grabbed(static_cast<int>(index), x, y);
            };

            card->dragMoved = [this](const double x, const double y) {
                _reorder.carried(static_cast<int>(_cards.size()), x, y);
            };

            card->dragEnded = [this] { land(); };

            _cards.push_back(card);
        }

        return;
    }

    const std::vector<State::DownloadRow> &rows = State::get().downloads.rows;

    for (size_t index = 0; index < rows.size(); ++index) {
        const State::DownloadRow &row = rows[index];
        components::EngineCard *card = _grid->append(std::make_unique<components::EngineCard>());

        const bool working =
                row.status == State::DownloadStatus::Fetching || row.status == State::DownloadStatus::Unpacking;
        const bool present = row.status == State::DownloadStatus::Installed;
        const bool behind = present && !row.have.empty() && !row.version.empty() && row.version != row.have;

        card->name = row.name;
        card->blurb = row.blurb;
        card->working = working;
        card->progress = row.status == State::DownloadStatus::Unpacking ? 1.0 : row.progress;
        card->trouble = row.status == State::DownloadStatus::Failed;

        if (row.dos) {
            card->tags.push_back(State::BadgeSpec{.text = "DOS", .kind = State::BadgeKind::Muted, .dot = false});
        }

        if (row.status != State::DownloadStatus::Ready && row.status != State::DownloadStatus::Waiting && !working) {
            // clang-format off
            card->tags.push_back(State::BadgeSpec{
                .text = behind                      ? "Update"
                      : present                     ? "Installed"
                      : row.status == State::DownloadStatus::Checking    ? "Checking"
                      : row.status == State::DownloadStatus::Failed      ? "Failed"
                      : row.status == State::DownloadStatus::Elsewhere   ? "Its own site"
                                                    : "No downloads available",
                .kind = behind || present           ? State::BadgeKind::Success
                      : row.status == State::DownloadStatus::Failed      ? State::BadgeKind::Danger
                      : row.status == State::DownloadStatus::Checking    ? State::BadgeKind::None
                                                    : State::BadgeKind::Warning,
                .dot = false,
            });
            // clang-format on
        }

        // clang-format off
        card->told = !row.error.empty()             ? row.error
                   : row.status == State::DownloadStatus::Elsewhere      ? "Fetched from its own site"
                   : behind                         ? row.have + " here · " + row.version
                                                          + " released"
                   : present                        ? (row.have.empty() ? std::string()
                                                                        : row.have + " here")
                   : row.version.empty()            ? std::string()
                   : !row.sizeText.empty()          ? row.version + " · " + row.sizeText
                                                    : row.version;
        // clang-format on

        const int at = static_cast<int>(index);
        const std::string name = row.name;
        const std::string file = row.file;
        const std::string homepage = row.homepage;

        if (working) {
            card->buttons()
                    ->append(std::make_unique<Button>("Stop", [this, at] { _reach->downloads.cancel(at); }))
                    ->glyph(Glyphs::Glyph::Close)
                    ->compact();
        } else if (row.status != State::DownloadStatus::Elsewhere && row.status != State::DownloadStatus::Unavailable) {
            // clang-format off
            Button *fetch = card->buttons()->append(
                std::make_unique<Button>(behind      ? "Update"
                                         : present   ? "Fetch again"
                                                     : "Install",
                                         [this, at] { _reach->downloads.install(at); }));
            // clang-format on

            fetch->glyph(Glyphs::Glyph::Download)
                    ->compact()
                    ->kind(behind    ? Button::Kind::Success
                           : present ? Button::Kind::Default
                                     : Button::Kind::Primary)
                    ->busy(row.asking)
                    ->tooltip(present ? "Fetch the latest build over the one that is here"
                                      : "Fetch it and add it to the source ports");
        }

        if (present && !working) {
            GlyphButton *folder = card->buttons()->append(std::make_unique<GlyphButton>(
                    Glyphs::Glyph::Folder, [file] { Desktop::open(Format::directory_of(file)); }));

            folder->outlined()->tooltip("Show in file explorer");
            folder->fixedWidth = Theme::controlSmall;

            GlyphButton *bin =
                    card->buttons()->append(std::make_unique<GlyphButton>(Glyphs::Glyph::Trash, [this, at, name] {
                        _reach->ask("Remove " + name + "?",
                                    "Everything ZDL4 unpacked for it is deleted and it is removed "
                                    "from the list. Profiles pointing at it are left without a port.",
                                    "Remove it",
                                    true,
                                    [this, at] { _reach->downloads.remove(at); });
                    }));

            bin->outlined()
                    ->tone(&Theme::Palette::muted, &Theme::Palette::danger)
                    ->tooltip("Delete what was fetched and remove from the list");
            bin->fixedWidth = Theme::controlSmall;
        }

        card->buttons()->append(std::make_unique<Spacer>());

        GlyphButton *site = card->buttons()->append(
                std::make_unique<GlyphButton>(Glyphs::Glyph::Globe, [homepage] { Desktop::open(homepage); }));

        site->outlined()->tooltip("Project page");
        site->fixedWidth = Theme::controlSmall;

        _cards.push_back(card);
    }

    Panel *where = _grid->append(std::make_unique<Panel>());

    where->fixedHeight = 76.0;

    Box *inside = where->append(Box::column());

    inside->pad(16.0, 0.0)->align(Box::Place::Centre);

    _kept = inside->append(std::make_unique<Fact>("Directory", State::get().downloads.directory));
    _kept->path()->on_click("Show in file explorer", [] { Desktop::open(State::get().downloads.directory); });
}

void EnginesPage::sync() {
    const bool here = installed();

    _which->set_current(static_cast<int>(State::get().nav.engines));

    _find->set_visible(here);

    if (const bool finding = State::get().downloads.finding; finding != _finding) {
        _finding = finding;

        _find->tone(finding ? &Theme::Palette::faint : &Theme::Palette::muted);
        _find->invalidate();
    }

    _recheck->set_visible(!here);
    _recheck->busy(State::get().downloads.checking);

    _note->set_text(here ? components::say(State::get().cfg.engines.size(), "source port")
                                    + " · what the profiles are run with"
                    : !State::get().downloads.trouble.empty()
                            ? State::get().downloads.trouble
                            : "Fetched, unpacked and set up here · what each project has released is "
                              "looked up on GitHub");

    _note->tone(!here && !State::get().downloads.trouble.empty() ? &Theme::Palette::danger : &Theme::Palette::faint);

    if (!here && !_asked) {
        _asked = true;

        _reach->downloads.refresh(false);
    }

    // Rebuilt only when what the cards are made of has moved: the rows, not the
    // config revision, which every keystroke on another page bumps.
    std::string mark = std::to_string(static_cast<int>(State::get().nav.engines));

    if (here) {
        for (const State::NameRow &engine : State::get().cfg.engines) {
            mark += '\n' + engine.name + '\t' + engine.file + (engine.missing ? "\tgone" : "")
                    + (engine.dosbox ? "\tdos" : "") + (engine.managed ? "\tmanaged" : "")
                    + (engine.detected ? "\tfound" : "") + (engine.needsVersion ? "\tpick" : "");
        }
    } else {
        for (const State::DownloadRow &row : State::get().downloads.rows) {
            mark += '\n' + row.name + '\t' + std::to_string(static_cast<int>(row.status)) + '\t' + row.version + '\t'
                    + row.have + '\t' + row.error + (row.asking ? "\task" : "");
        }
    }

    if (mark == _mark) {
        // A moving bar is the one thing that changes without rebuilding.
        for (size_t index = 0; index < _cards.size() && !here; ++index) {
            const State::DownloadRow &row = State::get().downloads.rows[index];

            if (_cards[index]->working) {
                _cards[index]->progress = row.status == State::DownloadStatus::Unpacking ? 1.0 : row.progress;

                _cards[index]->invalidate();
            }
        }

        return;
    }

    _mark = std::move(mark);

    rebuild();

    if (root() != nullptr) {
        root()->relayout();
    }
}

void EnginesPage::paint(const Painter &painter) {
    Widget::paint(painter);

    if (_filesOver) {
        DropMark::paint(painter, _scroll->box(), Theme::radius);
    }
}

bool EnginesPage::drag_files(const Pointer &at) {
    if (!installed() || !_scroll->holds(at.x, at.y)) {
        return false;
    }

    if (!_filesOver) {
        _filesOver = true;
        DropMark::invalidate(*this, _scroll->box(), Theme::radius);
    }

    return true;
}

void EnginesPage::drag_files_ended() {
    if (_filesOver) {
        _filesOver = false;
        DropMark::invalidate(*this, _scroll->box(), Theme::radius);
    }
}

bool EnginesPage::drop_files(const std::vector<std::string> &paths, const Pointer &at) {
    if (!installed() || !_scroll->holds(at.x, at.y)) {
        return false;
    }

    const Filters::Dropped files = Filters::split(paths, Filters::port(), false);

    if (!files.left.empty()) {
        _reach->notify.warning(Filters::leftOut(files.left, "a program", "programs"));
    }

    if (files.taken.empty()) {
        return true;
    }

    // The dialog adds one engine, so a drop of several opens on the first.
    if (files.taken.size() > 1) {
        Filters::Names rest;

        for (auto path = files.taken.begin() + 1; path != files.taken.end(); ++path) {
            rest.push_back(std::filesystem::path(*path).filename().string());
        }

        _reach->notify.warning("One engine is added at a time, so " + Filters::listed(rest)
                               + (rest.size() == 1 ? " was" : " were") + " left out.");
    }

    Engine dropped;

    dropped.file = files.taken.front();
    dropped.name = FileInfo::describePort(dropped.file);
    dropped.dosbox = Dialect::dosFromName(dropped.file).value_or(false);

    addEngine(dropped);

    return true;
}

void EnginesPage::addEngine(const Engine &start) const {
    Reach *reach = _reach;

    reach->editEngine("Add engine", start, true, [reach](const Engine &engine) {
        (void)reach->config.lists().addEngine(engine);
    });
}

bool EnginesPage::advance(const double now) {
    settle(now);

    if (root() != nullptr) {
        _grid->arrange(root()->type());
    }

    if (_reorder.dragging()) {
        return true;
    }

    // A card still walking to its gap needs the grid laid out under it.
    const bool walking =
            std::ranges::any_of(_cards, [](const components::EngineCard *card) { return card->sliding(); });

    if (!walking) {
        _settling = -1;
    }

    return walking;
}

}
