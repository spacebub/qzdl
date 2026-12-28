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

#include "ttk/draw/Theme.h"
#include "ttk/toolkit/Root.h"

#include "gui/components/Frame.h"
#include "gui/components/LogDock.h"
#include "gui/components/TitleBar.h"
#include "gui/state/State.h"

using namespace ttk;

namespace components {

namespace {

constexpr double PAGE_WIDTH = 1180.0;

}

void Frame::sync() {
    if (const bool wide = State::get().cfg.wideMode; wide != _wide) {
        _wide = wide;

        root()->relayout();
    }
}

void Frame::arrange(Typeface &type) {
    const double width = _box.w;
    const double height = _box.h;

    _bar->place(BLRect{_box.x, _box.y, width, Theme::barHeight}, type);

    const double page = std::min(width - (Theme::pageMargin * 2.0), _wide ? width : PAGE_WIDTH);
    const double dock = _dock->wanted(type, page - (Theme::bleed * 2.0), height);
    const double top = _box.y + Theme::barHeight + Theme::pageTop;
    const double room = _box.y + height - top - (dock > 0.0 ? dock + 20.0 : Theme::pageMargin);

    _pages->place(BLRect{_box.x + ((width - page) / 2.0), top, page, std::max(0.0, room)}, type);

    // As wide as the content of the page, which sits in from its edges.
    _dock->place(BLRect{_box.x + ((width - page) / 2.0) + Theme::bleed,
                        _box.y + height - dock - 12.0,
                        page - (Theme::bleed * 2.0),
                        dock},
                 type);
}

}
