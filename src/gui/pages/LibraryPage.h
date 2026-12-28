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
#include "ttk/toolkit/controls/Field.h"
#include "ttk/toolkit/controls/Label.h"
#include "ttk/toolkit/controls/MultistateSwitch.h"
#include "ttk/toolkit/controls/Select.h"
#include "ttk/toolkit/layout/Box.h"
#include "ttk/toolkit/layout/ReorderGrid.h"
#include "ttk/toolkit/layout/Scroll.h"

#include "gui/components/LibraryCard.h"
#include "gui/components/Reach.h"
#include "gui/draw/Band.h"
#include "gui/draw/Cards.h"
#include "gui/state/State.h"

namespace pages {

// The heading, the tools, and a grid of cards that reorder by being
// carried to a gap.
//
// The model only changes once the carried card has walked to where it is going,
// which is what keeps the neighbours from shuffling twice.
class LibraryPage : public ttk::Widget {
public:
    explicit LibraryPage(Reach *reach);

    // Rebuilds the cards from the state.
    void sync();

    bool advance(double now) override;

    void paint(const ttk::Painter &painter) override;

    bool drag_files(const ttk::Pointer &at) override;
    void drag_files_ended() override;
    bool drop_files(const std::vector<std::string> &paths, const ttk::Pointer &at) override;

    [[nodiscard]] static bool profiles();

protected:
    // The page paints nothing of its own but the drop mark, shown only while files are dragged over it, and each
    // child repaints where it moved.
    void repaint_moved(const BLRect & /*was*/) const override {}

private:
    // The scrolled part: the cards, the tile that adds one, and what is said when
    // a filter matches nothing.
    class Shelf;

    // The one place the list changes.
    void land();

    // Walks the cards to their new cells, once the shelf has been rebuilt in the
    // new order.
    void settle(double now);

    void armCarry(components::LibraryCard *card, int index);
    void buildProfile(components::LibraryCard *card, const State::ProfileCard &profile, int index);
    void buildGame(components::LibraryCard *card, const State::NameRow &game, int index);

    // The "new profile" tile at the end of the grid.
    void paintAdder(const ttk::Painter &painter, bool lit) const;

    void addPressed() const;

    void paintNothing(const ttk::Painter &painter) const;

    [[nodiscard]] BLRect adderBox() const;

    [[nodiscard]] BLRect bandBox(size_t section) const;

    // How far `section` shows, from 0 folded to 1 open.
    [[nodiscard]] float shown(size_t section) const;

    // The height of the cards of `section`, all of them open.
    [[nodiscard]] double body(size_t section) const;

    // The height of the cards of `section` as far as they show.
    [[nodiscard]] double height(size_t section) const;

    // Runs the slides of the groups on. Moves what is below a group sliding alone, and repaints the shelf otherwise.
    bool slide(double now);

    // How far the groups sliding open or shut above `section` lift it up the shelf.
    [[nodiscard]] double lift(const size_t section) const { return _lifts[section]; }

    // Sums the lifts for the grid as it is measured now.
    void measureLifts();

    // The section of card `index` while a group slides, or -1. The tile that adds one is the index past the last card.
    [[nodiscard]] int sectionOf(int index) const;

    // What shows of the cards of `section` while it slides.
    [[nodiscard]] BLRect bodyBox(size_t section) const;

    // The section a carried card would join from another one, or -1.
    [[nodiscard]] int litBand() const;

    Reach *_reach;

    ttk::Box *_head = nullptr;
    ttk::Label *_title = nullptr;
    ttk::Label *_note = nullptr;
    ttk::Box *_tools = nullptr;
    ttk::Button *_addEngine = nullptr;
    ttk::Select *_engine = nullptr;
    ttk::Label *_newGroup = nullptr;
    ttk::MultistateSwitch *_shelfSwitch = nullptr;
    ttk::Field *_filter = nullptr;

    ttk::Scroll *_scroll = nullptr;
    Shelf *_grid = nullptr;

    std::vector<components::LibraryCard *> _cards;

    // The groups the cards were built in, empty when the shelf is not grouped.
    std::vector<State::Section> _sections;

    // The profile or game each card was built from.
    std::vector<std::string> _keys;

    // Cards the filter hides, kept on the grid unseen, and what each was built from.
    std::vector<components::LibraryCard *> _spares;
    std::vector<std::string> _spareKeys;

    // What the cards were built from, so a sync only rebuilds on a real change.
    struct Mark {
        State::Shelf shelf{};
        int shelfRev = -1;
        int gameRev = -1;
        bool paths = false;

        bool operator==(const Mark &) const = default;
    };

    Mark _mark;

    // The last title screen the cards were repainted for.
    int _artRev = -1;

    // The last run state the cards' pills were set from.
    int _runRev = -1;

    // The search the shelf was last synced with, which an empty shelf says nothing matched.
    std::string _searched;

    ttk::ReorderGrid _reorder{this, Cards::shelfMetrics()};

    // The section the carried card came from.
    int _fromSection = -1;

    Band::Folds _folds;

    // While slide() lays out the shelf, which repaints what moved itself.
    bool _sliding = false;

    // The lift of each section, then of the shelf end below the last.
    std::vector<double> _lifts;

    // Where the cards were when the drop committed, by their new index.
    std::vector<BLPoint> _settle;

    // The dropped card, while it walks. Drawn over its neighbours.
    int _settling = -1;

    // Files from another program are over the shelf.
    bool _filesOver = false;
};

}
