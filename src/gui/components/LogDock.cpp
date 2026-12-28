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
#include <utility>

#include "ttk/draw/Glyphs.h"
#include "ttk/draw/Typeface.h"
#include "ttk/toolkit/Root.h"
#include "ttk/toolkit/controls/GlyphButton.h"
#include "ttk/toolkit/layout/Scroll.h"
#include "ttk/util/Clipboard.h"

#include "gui/components/LogDock.h"
#include "gui/model/ProfileBridge.h"
#include "gui/state/State.h"

using namespace ttk;

namespace {

constexpr double PAD = 6.0;
constexpr double GAP = 4.0;
constexpr double TAB = 30.0;
constexpr double BUTTON = 30.0;
constexpr double SHUT = 24.0;

// A run tab is a chip that holds its close button, a little in from its right edge.
constexpr double CHIP_END = 3.0;
constexpr double CHIP_GAP = 8.0;

// The open panel takes this share of the window, from FLOOR up to PANEL.
constexpr double FLOOR = 240.0;
constexpr double PANEL = 300.0;
constexpr double SHARE = 0.3;

// The shortest a run name is cut to when it is wider than a row.
constexpr double NAME = 40.0;

BLRgba32 dotTone(const State::RunState status) {
    const Theme::Palette &palette = Theme::palette();

    if (status == State::RunState::Launching) {
        return palette.accent;
    }

    if (status == State::RunState::Running) {
        return palette.success;
    }

    if (status == State::RunState::Stopping || status == State::RunState::Failed) {
        return palette.danger;
    }

    return palette.faint;
}

const char *wordOf(const State::RunState status) {
    switch (status) {
        case State::RunState::Launching:
            return "starting";
        case State::RunState::Running:
            return "running";
        case State::RunState::Stopping:
            return "stopping";
        case State::RunState::Failed:
            return "failed";
        case State::RunState::Closed:
        case State::RunState::None:
            break;
    }

    return "closed";
}

bool inside(const BLRect &box, const double x, const double y) {
    return x >= box.x && x < box.x + box.w && y >= box.y && y < box.y + box.h;
}

}

namespace components {

LogDock::LogDock(Reach *reach) : _reach(reach) {
    _takesPointer = true;

    set_visible(false);

    _commandPanel = append(std::make_unique<CommandPanel>(reach));
    _commandPanel->set_visible(false);

    _preview = append(std::make_unique<GlyphButton>(Glyphs::Glyph::Copy, [this] {
        Clipboard::write(State::get().cfg.commandLine);
        _reach->notify.success("The command line is on the clipboard.");
    }));
    _preview->size(26.0)->tooltip("Copy the command line");

    _fold = append(std::make_unique<GlyphButton>(Glyphs::Glyph::Chevron, [this] {
        if (opened()) {
            openCommand(false);
            _reach->runs.hide();
        } else if (_onProfile) {
            openCommand(true);
        } else if (!_tabs.empty()) {
            _reach->runs.show(_tabs.front().key);
        }
    }));
    _fold->size(BUTTON)->turn(180.0);

    _copy = append(std::make_unique<GlyphButton>(Glyphs::Glyph::Copy, [this] {
        Clipboard::write(_reach->runs.text());
        _reach->notify.success("The output is on the clipboard.");
    }));
    _copy->size(BUTTON)->tooltip("Copy all of it");
    _copy->set_visible(false);

    _scroll = append(std::make_unique<Scroll>());
    _scroll->set_visible(false);

    _output = static_cast<TextView *>(_scroll->hold(std::make_unique<TextView>()));

    _output->face(Typeface::mono, Theme::fontTiny)->ink([](const size_t row) {
        const State::RunsState &runs = State::get().runs;
        const Theme::Palette &palette = Theme::palette();

        return row < runs.lines.size() && runs.lines[row].own ? palette.accent : palette.muted;
    });
}

double LogDock::wanted(Typeface &type, const double wide, const double tall) {
    if (!visible()) {
        return 0.0;
    }

    // Laid out where the bar is, so a call outside the frame layout leaves the tabs where they are drawn.
    const double strip = layStrip(type, BLRect{_box.x, _box.y, wide, 0.0});

    _panel = std::clamp(std::round(tall * SHARE), FLOOR, PANEL);

    return strip + std::round(_panel * _slide.value());
}

void LogDock::openCommand(const bool open) {
    if (open == _commandOpen) {
        return;
    }

    _commandOpen = open;

    if (open) {
        _reach->runs.hide();
    }

    _reach->touch();
}

void LogDock::sync() {
    const State::RunsState &runs = State::get().runs;

    _onProfile = State::get().sys.page == State::Page::Profile && State::get().cfg.profileIndex >= 0;

    // A log opened anywhere takes the panel, and only the profile page has the command.
    if (!runs.showing.empty() || !_onProfile) {
        _commandOpen = false;
    }

    // Only what changes the layout is in the mark: a tab is measured from its name and its word.
    std::string mark = std::to_string(static_cast<int>(_onProfile)) + std::to_string(static_cast<int>(_commandOpen))
                       + runs.showing;

    for (const std::string &key : runs.docked) {
        mark += '\n' + key + '\t' + _reach->runs.titleOf(key) + '\t' + wordOf(_reach->runs.lastOf(key));
    }

    if (mark != _mark) {
        _mark = std::move(mark);

        _open = runs.showing;

        _tabs.clear();

        for (const std::string &key : runs.docked) {
            _tabs.push_back(
                    Tab{.key = key, .label = _reach->runs.titleOf(key), .word = wordOf(_reach->runs.lastOf(key))});
        }

        set_visible(_onProfile || !_tabs.empty());

        // Folding keeps what the panel showed until it has slid shut.
        if (opened()) {
            _commandPanel->set_visible(_commandOpen);
            _copy->set_visible(!_open.empty());
            _scroll->set_visible(!_open.empty());
        }

        _slide.toward(opened() ? 1.0F : 0.0F, now(), 0.22, Anim::Curve::CubicOut);

        if (_slide.live()) {
            wake();
        }

        _preview->set_visible(_onProfile && !_commandOpen);
        _fold->tooltip(opened() ? "Fold it away" : "Open it");

        if (root() != nullptr) {
            root()->relayout();
        }

        invalidate();
    }

    if (_commandOpen) {
        _commandPanel->sync();
    }

    if (std::string line = ProfileBridge::commandShown(); _onProfile && line != _commandLine) {
        _commandLine = std::move(line);
        _preview->set_enabled(!State::get().cfg.commandLine.empty());

        invalidate(_well);
    }

    _copy->set_enabled(!runs.lines.empty());

    syncLines();

    if (runs.rev != _rev) {
        _rev = runs.rev;

        // The tabs carry a dot per state, and the open log says since when.
        invalidate();
    }
}

void LogDock::syncLines() {
    const State::RunsState &runs = State::get().runs;

    // The rows stay while the panel slides shut, and the next log shown is read afresh.
    if (runs.showing.empty()) {
        _generation = -1;

        return;
    }

    // Only what changed since is handed over: the log is thousands of rows, and a
    // batch usually only adds to its end. The view follows the end until somebody
    // scrolls back.
    const bool restarted = runs.showing != _showing || runs.lineGeneration != _generation;
    const size_t gone = restarted ? 0 : std::min(runs.linesDropped - _dropped, _lines);

    if (!restarted && gone == 0 && runs.lines.size() == _lines - gone) {
        return;
    }

    const size_t from = restarted ? 0 : _lines - gone;

    _showing = runs.showing;
    _generation = runs.lineGeneration;
    _dropped = runs.linesDropped;
    _lines = runs.lines.size();

    std::vector<std::string> rows;

    rows.reserve(runs.lines.size() - from);

    for (size_t row = from; row < runs.lines.size(); ++row) {
        rows.push_back(runs.lines[row].line);
    }

    if (restarted) {
        _output->set_rows(std::move(rows));
    } else {
        _output->drop_rows(gone);
        _output->add_rows(std::move(rows));
    }

    if (root() != nullptr) {
        Typeface &type = root()->type();

        _scroll->refit(type, static_cast<double>(gone) * _output->row_height(type));

        if (restarted) {
            _scroll->scroll_to(_scroll->reach());
        }
    }
}

double LogDock::layStrip(Typeface &type, const BLRect &box) {
    const BLFont &bold = type.at(600, Theme::fontSmall);
    const BLFont &small = type.at(400, Theme::fontTiny);
    const double left = box.x + PAD;
    const double right = box.x + box.w - PAD - BUTTON - GAP;
    const auto top = [&box](const int row) { return box.y + PAD + (row * (TAB + PAD)); };

    double x = left;

    _commandTab = BLRect{};

    if (_onProfile) {
        _commandTab = BLRect{x, top(0), 10.0 + Glyphs::span(1.0F) + 7.0 + type.width(bold, "Command line") + 10.0, TAB};
        x += _commandTab.w + GAP;
    }

    // On the profile page the command has the first row to itself and the runs start on the next.
    int row = _onProfile ? 1 : 0;
    double at = left;

    for (Tab &tab : _tabs) {
        const double fixed = 10.0 + 7.0 + 7.0 + 7.0 + type.width(small, tab.word) + 10.0;

        tab.named =
                std::max(NAME, std::min<double>(type.width(bold, tab.label), right - left - fixed - SHUT - CHIP_END));

        const double wide = fixed + tab.named;

        if (at + wide + SHUT + CHIP_END > right && at > left) {
            ++row;
            at = left;
        }

        tab.box = BLRect{at, top(row), wide, TAB};
        tab.shut = BLRect{at + wide, top(row) + ((TAB - SHUT) / 2.0), SHUT, SHUT};
        at += wide + SHUT + CHIP_END + CHIP_GAP;
    }

    _well = _onProfile && !_commandOpen ? BLRect{x, top(0), right - x, TAB} : BLRect{};

    // No run leaves the profile page with the command row alone.
    if (_tabs.empty()) {
        row = 0;
    }

    return PAD + ((row + 1) * (TAB + PAD));
}

void LogDock::arrange(Typeface &type) {
    _strip = layStrip(type, _box);

    _fold->place(BLRect{_box.x + _box.w - PAD - BUTTON, _box.y + PAD, BUTTON, BUTTON}, type);

    if (_preview->visible()) {
        _preview->place(BLRect{_well.x + _well.w - 28.0, _well.y + 2.0, 26.0, 26.0}, type);
    }

    // At full height while it slides, cut off by the bottom of the bar.
    const BLRect body{_box.x + 14.0, _box.y + _strip + 12.0, _box.w - 28.0, _panel - 12.0 - 14.0};

    if (_commandPanel->visible()) {
        _commandPanel->place(body, type);
    }

    if (_scroll->visible()) {
        _copy->place(BLRect{body.x + body.w - BUTTON, body.y - 2.0, BUTTON, BUTTON}, type);

        const BLRect output{body.x, body.y + 34.0, body.w, body.h - 34.0};

        // A view at the end stays at the end through a resize.
        const bool ending = _scroll->at_end();

        _scroll->place(BLRect{output.x + 8.0, output.y + 8.0, output.w - 16.0, output.h - 16.0}, type);

        if (ending) {
            _scroll->scroll_to(_scroll->reach());
        }
    }
}

bool LogDock::clips(BLRect &region) const {
    region = _box;

    // Only while sliding, when the panel reaches past the bottom.
    return _slide.live();
}

void LogDock::paint(const Painter &painter) {
    const Theme::Palette &palette = Theme::palette();
    const BLFont &bold = painter.font(600, Theme::fontSmall);
    const BLFont &small = painter.font(400, Theme::fontTiny);
    const double side = Glyphs::span(1.0F);

    // A touch of the accent sets the bar apart from the panels of the page.
    painter.round(_box, Theme::radius, palette.raised);
    painter.outline(_box, Theme::radius, 1.0, Theme::mix(palette.borderStrong, palette.accent, 0.5));

    if (_onProfile) {
        if (_commandOpen) {
            painter.round(_commandTab, Theme::radiusSmall, palette.accentSoft);
        }

        const BLRgba32 ink = _commandOpen ? palette.accent : _over == COMMAND ? palette.text : palette.muted;

        Glyphs::draw(painter.context(),
                     Glyphs::Glyph::Terminal,
                     BLPoint{_commandTab.x + 10.0, _commandTab.y + ((TAB - side) / 2.0)},
                     1.0F,
                     ink);

        painter.label(bold,
                      BLRect{_commandTab.x + 10.0 + side + 7.0, _commandTab.y, _commandTab.w, TAB},
                      Align::Start,
                      "Command line",
                      ink);
    }

    if (_preview->visible() && painter.needed(_well)) {
        const BLFont &mono = painter.font(Typeface::mono, Theme::fontTiny);
        const BLRect text{_well.x + 10.0, _well.y, _well.w - 10.0 - 34.0, _well.h};

        painter.round(_well, Theme::radiusSmall, palette.sunken);
        painter.outline(_well, Theme::radiusSmall, 1.0, palette.border);
        // clang-format off
        painter.label(mono,
                      text,
                      Align::Start,
                      painter.type().elide(mono, _commandLine, static_cast<float>(text.w)),
                      !State::get().cfg.commandTrouble.empty() ? palette.danger
                      : ProfileBridge::launchable()            ? palette.muted
                                                               : palette.faint);
        // clang-format on
    }

    for (size_t index = 0; index < _tabs.size(); ++index) {
        const Tab &tab = _tabs[index];
        const bool showing = tab.key == _open;
        const bool over = std::cmp_equal(index, _over);
        const BLRgba32 ink = showing ? palette.accent : over && !_overShut ? palette.text : palette.muted;

        const BLRect chip{tab.box.x, tab.box.y, tab.shut.x + SHUT + CHIP_END - tab.box.x, TAB};

        if (!painter.needed(chip)) {
            continue;
        }

        painter.round(chip, Theme::radiusSmall, showing ? palette.accentSoft : palette.surface);
        painter.outline(chip, Theme::radiusSmall, 1.0, showing ? palette.accent : palette.borderStrong);

        painter.circle(
                BLPoint{tab.box.x + 10.0 + 3.5, tab.box.y + (TAB / 2.0)}, 3.5, dotTone(_reach->runs.lastOf(tab.key)));

        const double left = tab.box.x + 10.0 + 7.0 + 7.0;

        painter.label(bold,
                      BLRect{left, tab.box.y, tab.named, TAB},
                      Align::Start,
                      painter.type().elide(bold, tab.label, static_cast<float>(tab.named) + 1.0F),
                      ink);

        painter.label(small,
                      BLRect{left + tab.named + 7.0, tab.box.y, tab.box.x + tab.box.w - left - tab.named, TAB},
                      Align::Start,
                      tab.word,
                      palette.faint);

        Glyphs::draw(painter.context(),
                     Glyphs::Glyph::Close,
                     BLPoint{tab.shut.x + ((SHUT - side) / 2.0), tab.shut.y + ((SHUT - side) / 2.0)},
                     1.0F,
                     over && _overShut ? palette.danger : palette.faint);
    }

    // The panel slides out from under the outline rather than over it.
    painter.push(BLRect{_box.x + 1.0, _box.y + 1.0, _box.w - 2.0, _box.h - 2.0});

    if (_slide.value() > 0.0F) {
        painter.fill(BLRect{_box.x + 1.0, _box.y + _strip, _box.w - 2.0, 1.0}, palette.border);
    }

    if (const BLRect body{_box.x + 14.0, _box.y + _strip + 12.0, _box.w - 28.0, _panel - 12.0 - 14.0};
        _scroll->visible() && painter.needed(body)) {
        const BLFont &name = painter.font(600, Theme::fontBody);
        const std::string &title = _reach->runs.titleOf(_showing);
        const double named = painter.width(name, title);

        painter.label(name, BLRect{body.x, body.y, named + 1.0, 26.0}, Align::Start, title, palette.text);
        painter.label(painter.font(400, Theme::fontSmall),
                      BLRect{body.x + named + 10.0, body.y, body.w - named - 10.0 - BUTTON, 26.0},
                      Align::Start,
                      _reach->runs.sinceOf(_showing),
                      palette.faint);

        const BLRect output{body.x, body.y + 34.0, body.w, body.h - 34.0};

        painter.round(output, Theme::radiusSmall, palette.sunken);
        painter.outline(output, Theme::radiusSmall, 1.0, palette.border);
    }

    Widget::paint(painter);
    painter.pop();
}

Cursor LogDock::cursor_at(const double x, const double y) const {
    const bool tab = std::ranges::any_of(
            _tabs, [x, y](const Tab &each) { return inside(each.box, x, y) || inside(each.shut, x, y); });

    return tab || (_onProfile && inside(_commandTab, x, y)) || inside(_well, x, y) ? Cursor::Pointer : Cursor::Default;
}

bool LogDock::press(const Pointer &at) {
    return at.y < _box.y + _strip;
}

void LogDock::closeTab(const Tab &tab) const {
    // A second press forces.
    if (_reach->runs.stateOf(tab.key) == State::RunState::Stopping || !_reach->runs.alive(tab.key)) {
        _reach->runs.close(tab.key);

        return;
    }

    _reach->ask("Quit " + _reach->runs.titleOf(tab.key) + "?",
                "The game is still running. Any unsaved progress will be lost.",
                "Quit",
                true,
                [reach = _reach, key = tab.key] { reach->runs.close(key); });
}

void LogDock::release(const Pointer &at) {
    if (at.y >= _box.y + _strip) {
        return;
    }

    if (_onProfile && inside(_commandTab, at.x, at.y)) {
        openCommand(!_commandOpen);

        return;
    }

    // The preview opens the command it shows.
    if (inside(_well, at.x, at.y)) {
        openCommand(true);

        return;
    }

    for (const Tab &tab : _tabs) {
        if (inside(tab.shut, at.x, at.y)) {
            closeTab(tab);

            return;
        }

        if (inside(tab.box, at.x, at.y)) {
            _reach->runs.toggle(tab.key);

            return;
        }
    }
}

void LogDock::hover(const Pointer &at) {
    int over = NOTHING;
    bool shut = false;

    if (_onProfile && (inside(_commandTab, at.x, at.y) || inside(_well, at.x, at.y))) {
        over = COMMAND;
    }

    for (size_t index = 0; index < _tabs.size(); ++index) {
        if (inside(_tabs[index].box, at.x, at.y) || inside(_tabs[index].shut, at.x, at.y)) {
            over = static_cast<int>(index);
            shut = inside(_tabs[index].shut, at.x, at.y);
        }
    }

    if (over != _over || shut != _overShut) {
        _over = over;
        _overShut = shut;

        invalidate(BLRect{_box.x, _box.y, _box.w, _strip});
    }
}

void LogDock::leave() {
    Widget::leave();

    _over = NOTHING;
    _overShut = false;
}

bool LogDock::advance(const double now) {
    _slide.advance(now);
    _fold->turn(180.0 * (1.0 - _slide.value()));

    // Placed here, ahead of the page over it, as all but the bottom edge moves with the top one.
    Typeface &type = root()->type();
    const BLRect was = _box;
    const double tall = wanted(type, was.w, parent()->box().h);

    place(BLRect{was.x, was.y + was.h - tall, was.w, tall}, type);

    const double top = std::min(was.y, _box.y);
    const double foot = _box.y + _box.h - Theme::radius;

    shift(BLRect{was.x, top, was.w, foot - top}, _box.y - was.y);
    invalidate(BLRect{was.x, foot, was.w, Theme::radius});

    _fold->invalidate();
    root()->reflow();

    if (_slide.live()) {
        return true;
    }

    if (!opened()) {
        _commandPanel->set_visible(false);
        _copy->set_visible(false);
        _scroll->set_visible(false);
        _output->set_rows({});
    }

    return false;
}

}
