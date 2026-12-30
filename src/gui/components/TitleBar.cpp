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

#include "ttk/draw/Pixels.h"
#include "ttk/draw/Typeface.h"
#include "ttk/toolkit/controls/GlyphButton.h"

#include "gui/components/TitleBar.h"
#include "gui/draw/Mark.h"
#include "gui/state/State.h"

using namespace ttk;

namespace {

constexpr double BRAND_LEFT = 16.0;
constexpr double BRAND_TALL = 16.0;
constexpr double BRAND_WIDE = BRAND_TALL * Mark::WORDMARK_ASPECT;

Glyphs::Glyph shadeGlyph(const Theme::Mode mode) {
    switch (mode) {
        case Theme::Mode::Light:
            return Glyphs::Glyph::Light;
        case Theme::Mode::Dark:
            return Glyphs::Glyph::Dark;
        default:
            return Glyphs::Glyph::System;
    }
}

const char *shadeHint() {
    const Theme::Mode &mode = Theme::mode();

    if (mode == Theme::Mode::System) {
        return "Following the desktop. Click for the light theme";
    }

    return mode == Theme::Mode::Light ? "Light theme. Click for the dark one"
                                      : "Dark theme. Click to follow the desktop again";
}

}

namespace components {

TitleBar::TitleBar(Reach *reach) : _reach(reach), _page(State::get().sys.page), _mode(Theme::mode()) {
    _takesPointer = true;

    _tabs.emplace_back(State::Page::Library, "Library");
    _tabs.emplace_back(State::Page::Profile, "Profile");
    _tabs.emplace_back(State::Page::Engines, "Engines");
    _tabs.emplace_back(State::Page::Settings, "Settings");

    // The opening page is lit outright rather than faded in by the first sync.
    for (Tab &tab : _tabs) {
        tab.on.set(tab.key == _page ? 1.0F : 0.0F);
    }

    _shade = append(std::make_unique<GlyphButton>(shadeGlyph(_mode), [this] { _reach->cycleShade(); }));
    _shade->tooltip(shadeHint());

    _minimize = append(std::make_unique<GlyphButton>(Glyphs::Glyph::Minimize, [this] { _reach->shell.minimize(); }));

    _maximize =
            append(std::make_unique<GlyphButton>(Glyphs::Glyph::Maximize, [this] { _reach->shell.toggle_maximize(); }));

    _close = append(std::make_unique<GlyphButton>(Glyphs::Glyph::Close, [this] { _reach->shell.stop(); }));

    _close->tone(&Theme::Palette::muted, Theme::Tone{BLRgba32(0xffffffff)})->wash(Theme::Tone{BLRgba32(0xffff5470)});
}

void TitleBar::sync() {
    if (const State::Page page = State::get().sys.page; page != _page) {
        _page = page;

        for (Tab &tab : _tabs) {
            tab.on.toward(tab.key == page ? 1.0F : 0.0F, now(), 0.14, Anim::Curve::CubicOut);
        }

        wake();
    }

    // The shade button cycles system, light and dark, and says which it is on.
    if (const Theme::Mode mode = Theme::mode(); mode != _mode) {
        _mode = mode;

        _shade->glyph(shadeGlyph(mode));
        _shade->tooltip(shadeHint());
    }

    _maximize->glyph(_reach->shell.maximized() ? Glyphs::Glyph::Restore : Glyphs::Glyph::Maximize);

    // sync() runs on every touch of the state tree, and the bar is the dearest thing
    // on the window to repaint: the tweens and the buttons say when they changed, so
    // only the badge is left to compare.
    if (const bool badge = State::get().cfg.engines.empty(); badge != _tabs[2].badge) {
        _tabs[2].badge = badge;

        invalidate(BLRect{_box.x, _box.y, _box.w, Theme::barHeight});
    }
}

void TitleBar::arrange(Typeface &type) {
    const BLFont &face = type.at(400, Theme::fontBody);

    // The controls, at the far edge.
    constexpr double side = Theme::controlSmall;
    double x = _box.x + _box.w - 8.0 - side;

    _close->place(BLRect{x, _box.y + ((Theme::barHeight - side) / 2.0), side, side}, type);

    x -= side + 2.0;
    _maximize->place(BLRect{x, _box.y + ((Theme::barHeight - side) / 2.0), side, side}, type);

    x -= side + 2.0;
    _minimize->place(BLRect{x, _box.y + ((Theme::barHeight - side) / 2.0), side, side}, type);

    x -= side + 8.0;
    _shade->place(BLRect{x, _box.y + ((Theme::barHeight - side) / 2.0), side, side}, type);

    // The tabs, over the middle or beside the brand when the window is narrow.
    double total = 0.0;

    for (Tab &tab : _tabs) {
        tab.width = type.width(face, tab.label);
        total += tab.width + 30.0 + 2.0;
    }

    total = std::max(0.0, total - 2.0);

    double at = std::max(_box.x + BRAND_LEFT + BRAND_WIDE + 22.0,
                         std::min(_box.x + ((_box.w - total) / 2.0), x - total - 16.0));

    for (Tab &tab : _tabs) {
        tab.box = BLRect{at, _box.y, tab.width + 30.0, Theme::barHeight};

        at += tab.box.w + 2.0;
    }
}

bool TitleBar::draggable(const double x, const double y) const {
    if (y >= _box.y + Theme::barHeight) {
        return false;
    }

    for (const Tab &tab : _tabs) {
        if (x >= tab.box.x && x < tab.box.x + tab.box.w) {
            return false;
        }
    }

    return x < _shade->box().x;
}

void TitleBar::paint(const Painter &painter) {
    const Theme::Palette &palette = Theme::palette();
    const BLRect bar{_box.x, _box.y, _box.w, Theme::barHeight};

    painter.fill(bar, palette.background);
    painter.fill(BLRect{bar.x, bar.y + bar.h - 1.0, bar.w, 1.0}, palette.border);

    if (const BLRect brand{bar.x + BRAND_LEFT, bar.y + ((bar.h - BRAND_TALL) / 2.0), BRAND_WIDE, BRAND_TALL};
        painter.needed(brand)) {
        const int tall = static_cast<int>(std::lround(BRAND_TALL * Pixels::scale()));

        if (_brand.height() != tall || _brandDark != palette.dark) {
            _brand = Mark::wordmark(tall, palette.dark);
            _brandDark = palette.dark;
        }

        const Pixels::Window window(painter.context());
        const BLRect at = window.box(brand);

        painter.context().blit_image(BLPoint{at.x, at.y}, _brand);
    }

    for (size_t index = 0; index < _tabs.size(); ++index) {
        const Tab &tab = _tabs[index];

        if (!painter.needed(tab.box)) {
            continue;
        }

        const double on = tab.on.value();
        const bool lit = std::cmp_equal(index, _over);

        painter.label(painter.font(on > 0.5 ? 600 : 400, Theme::fontBody),
                      tab.box,
                      Align::Centre,
                      tab.label,
                      on > 0.5 || lit ? palette.text : palette.faint);

        if (on > 0.0) {
            const double wide = tab.width + 12.0;

            painter.round(BLRect{tab.box.x + ((tab.box.w - wide) / 2.0), tab.box.y + tab.box.h - 2.0, wide, 2.0},
                          1.0,
                          Theme::alpha(palette.accent, on));
        }

        if (tab.badge && on <= 0.5) {
            painter.circle(BLPoint{tab.box.x + tab.box.w - 11.0, tab.box.y + 16.0}, 3.0, palette.accent);
        }
    }

    Widget::paint(painter);
}

bool TitleBar::press(const Pointer &at) {
    return at.y < _box.y + Theme::barHeight && !draggable(at.x, at.y);
}

void TitleBar::release(const Pointer &at) {
    for (const Tab &tab : _tabs) {
        if (at.x >= tab.box.x && at.x < tab.box.x + tab.box.w && at.y >= tab.box.y && at.y < tab.box.y + tab.box.h) {
            _reach->go(tab.key);

            return;
        }
    }
}

bool TitleBar::key(const Key &pressed) {
    if (pressed.code != Code::Left && pressed.code != Code::Right) {
        return pressed.code == Code::Return || pressed.code == Code::Space;
    }

    const auto found = std::ranges::find(_tabs, State::get().sys.page, &Tab::key);
    const int at = found == _tabs.end() ? -1 : static_cast<int>(found - _tabs.begin());
    const int last = static_cast<int>(_tabs.size()) - 1;
    const int to = pressed.code == Code::Left ? std::max(at - 1, 0) : std::min(at + 1, last);

    if (to != at && to >= 0) {
        _reach->go(_tabs[static_cast<size_t>(to)].key);
    }

    return true;
}

void TitleBar::hover(const Pointer &at) {
    int over = -1;

    for (size_t index = 0; index < _tabs.size(); ++index) {
        const BLRect &box = _tabs[index].box;

        if (at.x >= box.x && at.x < box.x + box.w && at.y >= box.y && at.y < box.y + box.h) {
            over = static_cast<int>(index);
        }
    }

    if (over != _over) {
        _over = over;

        invalidate();
    }
}

Cursor TitleBar::cursor_at(double /*x*/, double /*y*/) const {
    return _over >= 0 ? Cursor::Pointer : Cursor::Default;
}

void TitleBar::leave() {
    Widget::leave();

    _over = -1;
}

bool TitleBar::advance(const double now) {
    bool live = false;

    for (Tab &tab : _tabs) {
        const bool running = tab.on.live() || tab.lit.live();

        tab.on.advance(now);
        tab.lit.advance(now);

        live = live || running;
    }

    if (live) {
        invalidate(BLRect{_box.x, _box.y, _box.w, Theme::barHeight});
    }

    return live;
}

}
