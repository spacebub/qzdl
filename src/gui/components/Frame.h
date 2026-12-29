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
#pragma once

#include "ttk/toolkit/Widget.h"

#include "gui/components/LogDock.h"
#include "gui/components/TitleBar.h"

namespace components {

// The window layout: the bar across the top, the page centred under it,
// and the dock along the bottom on the profile page or while runs have tabs.
class Frame : public ttk::Widget {
public:
    Frame(TitleBar *bar, Widget *pages, LogDock *dock) : _bar(bar), _pages(pages), _dock(dock) {}

    void arrange(ttk::Typeface &type) override;

    void sync();

protected:
    // The frame paints nothing of its own, and each child repaints where it moved.
    void repaint_moved(const BLRect & /*was*/) const override {}

private:
    TitleBar *_bar;
    Widget *_pages;
    LogDock *_dock;

    bool _wide = false;
};

}
