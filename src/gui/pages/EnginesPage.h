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

#include <string>
#include <vector>

#include <blend2d/blend2d.h>

#include "ttk/toolkit/controls/Button.h"
#include "ttk/toolkit/controls/Fact.h"
#include "ttk/toolkit/controls/Label.h"
#include "ttk/toolkit/controls/MultistateSwitch.h"
#include "ttk/toolkit/layout/ReorderGrid.h"
#include "ttk/toolkit/layout/Scroll.h"

#include "gui/components/EngineCard.h"
#include "gui/components/Reach.h"

namespace pages {

// The source ports that are set up, and
// the ones that can be fetched.
class EnginesPage : public ttk::Widget {
public:
    explicit EnginesPage(Reach *reach);

    void sync();

    bool advance(double now) override;

    void paint(const ttk::Painter &painter) override;

    bool drag_files(const ttk::Pointer &at) override;
    void drag_files_ended() override;
    bool drop_files(const std::vector<std::string> &paths, const ttk::Pointer &at) override;

    [[nodiscard]] static bool installed();

protected:
    // The page paints nothing of its own but the drop mark, shown only while files are dragged over it, and each
    // child repaints where it moved.
    void repaint_moved(const BLRect & /*was*/) const override {}

private:
    [[nodiscard]] static ttk::ReorderGrid::Metrics metrics();

    // One card on either shelf, built from the row it shows.
    class Shelf;

    void rebuild();

    // The one place the list changes.
    void land();

    // Walks the cards to their new cells, once the shelf has been rebuilt in the
    // new order.
    void settle(double now);

    [[nodiscard]] BLRect adderBox() const;

    // Opens the Add engine dialog on `start`.
    void addEngine(const Engine &start) const;

    Reach *_reach;

    ttk::Label *_title = nullptr;
    ttk::Label *_note = nullptr;
    ttk::Label *_find = nullptr;

    // What the find link shows, so it repaints only when a find starts or ends.
    bool _finding = false;

    ttk::Button *_recheck = nullptr;
    ttk::MultistateSwitch *_which = nullptr;

    ttk::Scroll *_scroll = nullptr;
    Shelf *_grid = nullptr;

    std::vector<components::EngineCard *> _cards;

    std::string _mark;

    ttk::ReorderGrid _reorder{this, metrics()};

    // Where the cards were when the drop committed, by their new index.
    std::vector<BLPoint> _settle;

    // The dropped card, while it walks. Drawn over its neighbours.
    int _settling = -1;

    // Files from another program are over the shelf of set-up engines.
    bool _filesOver = false;

    // GitHub is only asked once the browse shelf is opened.
    bool _asked = false;

    // Where the ports are kept, under the browse shelf.
    ttk::Fact *_kept = nullptr;
};

}
