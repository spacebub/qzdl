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

#include "ttk/draw/Anim.h"
#include "ttk/toolkit/controls/GlyphButton.h"
#include "ttk/toolkit/controls/TextView.h"
#include "ttk/toolkit/layout/Scroll.h"

#include "gui/components/CommandPanel.h"
#include "gui/components/Reach.h"

namespace components {

// The bar along the bottom of the window. On the profile page it opens with the Command line tab of the
// profile and a preview of the command. A tab for each run follows on every page, and opens its output.
class LogDock : public ttk::Widget {
public:
    static constexpr double STRIP = 42.0;

    explicit LogDock(Reach *reach);

    void sync();

    // How tall it is `wide` across in a window `tall` high, nothing while hidden.
    [[nodiscard]] double wanted(ttk::Typeface &type, double wide, double tall);

    void arrange(ttk::Typeface &type) override;

    // The panel slides open and shut under the strip.
    bool clips(BLRect &region) const override;

    void paint(const ttk::Painter &painter) override;

    // Only the strip answers a press, and a keyboard click lands elsewhere.
    [[nodiscard]] bool takes_focus() const override { return false; }

    [[nodiscard]] ttk::Cursor cursor_at(double x, double y) const override;

    bool press(const ttk::Pointer &at) override;
    void release(const ttk::Pointer &at) override;
    void hover(const ttk::Pointer &at) override;
    void leave() override;

    bool advance(double now) override;

private:
    struct Tab {
        std::string key;
        std::string label;
        std::string word;
        double named = 0.0;
        BLRect box{};
        BLRect shut{};
    };

    // What the pointer is over on the strip.
    static constexpr int NOTHING = -2;
    static constexpr int COMMAND = -1;

    [[nodiscard]] bool opened() const { return _commandOpen || !_open.empty(); }

    // Lays out the tabs, wrapping the runs onto more rows, and answers how tall the strip is.
    double layStrip(ttk::Typeface &type, const BLRect &box);

    void openCommand(bool open);

    void closeTab(const Tab &tab) const;

    void syncLines();

    Reach *_reach;

    std::vector<Tab> _tabs;

    CommandPanel *_commandPanel = nullptr;
    ttk::GlyphButton *_preview = nullptr;
    ttk::GlyphButton *_fold = nullptr;
    ttk::GlyphButton *_copy = nullptr;
    ttk::Scroll *_scroll = nullptr;
    ttk::TextView *_output = nullptr;

    BLRect _commandTab{};
    double _strip = STRIP;
    double _panel = 0.0;
    BLRect _well{};

    ttk::Anim::Tween _slide;

    // What the strip was laid out from.
    std::string _mark;

    std::string _open;
    std::string _commandLine;

    bool _onProfile = false;
    bool _commandOpen = false;

    int _over = NOTHING;
    bool _overShut = false;

    // Which run the rows in the view came from.
    std::string _showing;

    size_t _lines = 0;

    // How many rows had gone off the front when the view last saw the lines.
    size_t _dropped = 0;

    // Which run of lines the rows above came from.
    int _generation = -1;

    int _rev = -1;
};

}
