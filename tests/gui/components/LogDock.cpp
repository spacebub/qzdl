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
#include <vector>

#include <gtest/gtest.h>

#include "ttk/draw/Theme.h"
#include "ttk/notices/Notice.h"
#include "ttk/system/Process.h"
#include "ttk/toolkit/controls/GlyphButton.h"
#include "ttk/toolkit/controls/TextView.h"
#include "ttk/toolkit/layout/Scroll.h"

#include "Mount.h"
#include "gui/components/CommandPanel.h"
#include "gui/components/LogDock.h"
#include "gui/state/State.h"
#include "support/Rig.h"

namespace {

constexpr double STRIP = components::LogDock::STRIP;

// The open panel in the default window, under its cap.
constexpr double PANEL = 300.0;
constexpr double TALL = 1200.0;

// Never handed out by the process table, so stopping it reaches nothing.
constexpr ttk::Process::Id NOBODY = 987654321;

class LogDockTest : public parts::Settled {
protected:
    components::LogDock &dock() { return rig().logs(); }

    double wanted(const double tall) { return dock().wanted(canvas().type(), dock().box().w, tall); }

    // A run that would not start, docked and shown.
    void refused(const std::string &key, const std::string &title) {
        rig().runs().refused(key, title, "No such file.");
        rig().runs().show(key);
        rig().turn();
        canvas().run(20);
    }

    // A run still going, which ZDL4 has to ask before it closes.
    void running(const std::string &key, const std::string &title) {
        rig().runs().began(key, title, "doom -iwad doom.wad", NOBODY, ttk::Process::NOTHING);
        rig().runs().show(key);
        rig().turn();
        canvas().run(20);
    }

    ttk::TextView &view() { return *parts::find<ttk::TextView>(&dock()); }

    ttk::GlyphButton &copy() { return *parts::hinted<ttk::GlyphButton>(&dock(), "Copy all of it"); }

    ttk::GlyphButton &fold() {
        const bool shut = parts::hinted<ttk::GlyphButton>(&dock(), "Open it") != nullptr;

        return *parts::hinted<ttk::GlyphButton>(&dock(), shut ? "Open it" : "Fold it away");
    }

    double middle() { return dock().box().y + (STRIP / 2.0); }

    // A tab is its dot, its name and its word, then the cross after it. The strip starts 6 in.
    BLRect tab(const size_t index) {
        const State::RunsState &runs = State::get().runs;
        const BLFont &bold = canvas().type().at(600, ttk::Theme::fontSmall);
        const BLFont &small = canvas().type().at(400, ttk::Theme::fontTiny);
        double x = dock().box().x + 6.0;

        for (size_t at = 0;; ++at) {
            const std::string &key = runs.docked[at];
            const State::RunState state = rig().runs().lastOf(key);
            const char *word = state == State::RunState::Failed      ? "failed"
                               : state == State::RunState::Launching ? "starting"
                                                                     : "closed";
            const double wide =
                    41.0 + canvas().type().width(bold, rig().runs().titleOf(key)) + canvas().type().width(small, word);

            if (at == index) {
                return BLRect{x, middle() - 15.0, wide, 30.0};
            }

            x += wide + 24.0 + 3.0 + 8.0;
        }
    }

    static BLPoint cross(const BLRect &tab) { return BLPoint{tab.x + tab.w + 12.0, tab.y + 15.0}; }

    void clickTab(const BLRect &tab) { parts::click(rig().ui(), tab.x + 20.0, tab.y + 15.0); }

    void clickCross(const BLRect &tab) {
        const BLPoint at = cross(tab);

        parts::click(rig().ui(), at.x, at.y);
        rig().turn();
    }

    // The state dot, 10 in from the left edge of the tab.
    int dot(const BLRect &tab, const BLRgba32 tone) {
        const BLRectI around{static_cast<int>(tab.x) + 11, static_cast<int>(tab.y + 15.0) - 2, 5, 5};

        return parts::count_near(canvas(), around, tone, 40);
    }

    void addLines(const int count) {
        for (int at = 0; at < count; ++at) {
            State::get().runs.lines.push_back(State::LogRow{.line = "line " + std::to_string(at)});
        }

        dock().sync();
    }
};

class CommandTabTest : public LogDockTest {
protected:
    void SetUp() override {
        LogDockTest::SetUp();

        parts::install(rig(), parts::onEngine("gzdoom"));
        rig().go(State::Page::Profile);
        rig().turn();
    }

    void clickCommand() {
        parts::click(rig().ui(), dock().box().x + 40.0, middle());
        rig().turn();
        canvas().run(20);
    }

    components::CommandPanel &panel() { return *parts::find<components::CommandPanel>(&dock()); }
};

TEST_F(CommandTabTest, TheProfilePageShowsTheStripWithNoRun) {
    EXPECT_TRUE(dock().visible());
    EXPECT_DOUBLE_EQ(wanted(TALL), STRIP);
    EXPECT_FALSE(panel().visible());
}

TEST_F(CommandTabTest, TheTabOpensAndFoldsTheCommand) {
    clickCommand();

    EXPECT_TRUE(panel().visible());
    EXPECT_DOUBLE_EQ(wanted(TALL), STRIP + PANEL);

    clickCommand();

    EXPECT_FALSE(panel().visible());
}

TEST_F(CommandTabTest, ALogTakesThePanelFromTheCommand) {
    clickCommand();
    refused("game:Doom", "Doom");

    EXPECT_FALSE(panel().visible());
    EXPECT_EQ(State::get().runs.showing, "game:Doom");
}

TEST_F(CommandTabTest, OtherPagesShowOnlyTheRuns) {
    clickCommand();
    rig().go(State::Page::Library);
    rig().turn();

    EXPECT_FALSE(dock().visible());

    refused("game:Doom", "Doom");

    EXPECT_TRUE(dock().visible());
    EXPECT_FALSE(panel().visible());
}

TEST_F(CommandTabTest, ClickingThePreviewOpensTheCommand) {
    parts::click(rig().ui(), dock().box().x + 300.0, middle());
    rig().turn();

    EXPECT_TRUE(panel().visible());
}

TEST_F(CommandTabTest, RunsGetARowUnderTheCommand) {
    refused("game:Doom", "Doom");
    rig().runs().hide();
    rig().turn();
    canvas().run(20);

    EXPECT_DOUBLE_EQ(dock().box().h, STRIP + 36.0);

    parts::click(rig().ui(), dock().box().x + 20.0, dock().box().y + STRIP + 15.0);
    rig().turn();

    EXPECT_EQ(State::get().runs.showing, "game:Doom");
}

TEST_F(CommandTabTest, TheCommandSlidesOpenAndKeepsShowingWhileItSlidesShut) {
    parts::click(rig().ui(), dock().box().x + 40.0, middle());
    rig().turn();
    canvas().run(4);

    EXPECT_GT(wanted(TALL), STRIP);
    EXPECT_LT(wanted(TALL), STRIP + PANEL);

    canvas().run(20);
    parts::click(rig().ui(), dock().box().x + 40.0, middle());
    rig().turn();
    canvas().run(4);

    EXPECT_TRUE(panel().visible());
    EXPECT_GT(wanted(TALL), STRIP);

    canvas().run(20);

    EXPECT_FALSE(panel().visible());
    EXPECT_DOUBLE_EQ(wanted(TALL), STRIP);
}

TEST_F(CommandTabTest, EveryFrameOfASlideLooksLikeAFullOneAndRepaintsOnlyPart) {
    for (int turn = 0; turn < 2; ++turn) {
        parts::click(rig().ui(), dock().box().x + 40.0, middle());
        rig().turn();

        for (int frame = 0; frame < 12; ++frame) {
            const std::size_t painted = canvas().run(1);
            const parts::Ink off = parts::mismatch(canvas());

            EXPECT_EQ(off.pixels, 0U) << "frame " << frame << ' ' << off;

            // The first steps are long, and uncover more than they keep.
            if (frame >= 4) {
                EXPECT_LT(painted, static_cast<std::size_t>(dock().box().w * dock().box().h)) << "frame " << frame;
            }
        }

        canvas().run(10);
    }
}

TEST_F(CommandTabTest, APanelTakesAShareOfTheWindowWithAFloor) {
    clickCommand();

    EXPECT_DOUBLE_EQ(wanted(900.0), STRIP + 270.0);
    EXPECT_DOUBLE_EQ(wanted(600.0), STRIP + 240.0);
}

TEST_F(CommandTabTest, ANewCommandRepaintsThePreviewLikeAFullFrame) {
    canvas().full();
    rig().config().profile().setExtra("-fast");
    rig().turn();

    const parts::Ink off = parts::mismatch(canvas());

    EXPECT_EQ(off.pixels, 0U) << off;
}

TEST_F(LogDockTest, IsHiddenAndTakesNoRoomWhileNothingIsDocked) {
    EXPECT_FALSE(dock().visible());
    EXPECT_DOUBLE_EQ(wanted(TALL), 0.0);
}

TEST_F(LogDockTest, AShownRunOpensThePanelOverItsTab) {
    refused("game:Doom", "Doom");

    EXPECT_TRUE(dock().visible());
    EXPECT_DOUBLE_EQ(wanted(TALL), STRIP + PANEL);
}

TEST_F(LogDockTest, FoldingKeepsTheTabAndDropsThePanel) {
    refused("game:Doom", "Doom");
    rig().runs().hide();
    rig().turn();
    canvas().run(20);

    EXPECT_TRUE(dock().visible());
    EXPECT_DOUBLE_EQ(wanted(TALL), STRIP);
}

TEST_F(LogDockTest, TheCopyButtonShowsOnlyWithALog) {
    refused("game:Doom", "Doom");

    EXPECT_TRUE(copy().visible());

    rig().runs().hide();
    rig().turn();
    canvas().run(20);

    EXPECT_FALSE(copy().visible());
}

TEST_F(LogDockTest, TheFoldButtonEndsTheStripAndCopySitsOverTheOutput) {
    refused("game:Doom", "Doom");

    const BLRect &box = dock().box();

    EXPECT_DOUBLE_EQ(fold().box().x + fold().box().w, box.x + box.w - 6.0);
    EXPECT_DOUBLE_EQ(fold().box().y, middle() - 15.0);
    EXPECT_DOUBLE_EQ(copy().box().x + copy().box().w, box.x + box.w - 14.0);
    EXPECT_GT(copy().box().y, box.y + STRIP);
}

TEST_F(LogDockTest, TheFoldButtonOpensTheFirstRunWhenFolded) {
    refused("game:Doom", "Doom");
    refused("game:Heretic", "Heretic");
    rig().runs().hide();
    rig().turn();
    parts::click(rig().ui(), fold());
    rig().turn();

    EXPECT_EQ(State::get().runs.showing, "game:Doom");
}

TEST_F(LogDockTest, TheViewHoldsTheShownRunsLines) {
    refused("game:Doom", "Doom");

    EXPECT_FALSE(State::get().runs.lines.empty());
    EXPECT_EQ(view().rows(), State::get().runs.lines.size());
}

TEST_F(LogDockTest, NewLinesAreAddedToTheEnd) {
    refused("game:Doom", "Doom");

    const size_t was = view().rows();

    addLines(3);

    EXPECT_EQ(view().rows(), was + 3);
}

TEST_F(LogDockTest, LinesGoneOffTheFrontGoFromTheView) {
    refused("game:Doom", "Doom");
    addLines(4);

    State::RunsState &runs = State::get().runs;

    runs.lines.erase(runs.lines.begin(), runs.lines.begin() + 2);
    runs.linesDropped += 2;
    dock().sync();

    EXPECT_EQ(view().rows(), runs.lines.size());
}

TEST_F(LogDockTest, LinesDroppedAndAddedAtOnceKeepTheCount) {
    refused("game:Doom", "Doom");
    addLines(4);

    State::RunsState &runs = State::get().runs;

    runs.lines.erase(runs.lines.begin(), runs.lines.begin() + 3);
    runs.linesDropped += 3;
    addLines(5);

    EXPECT_EQ(view().rows(), runs.lines.size());
}

TEST_F(LogDockTest, ANewGenerationReplacesEveryRow) {
    refused("game:Doom", "Doom");
    addLines(6);

    State::RunsState &runs = State::get().runs;

    runs.lines = {State::LogRow{.line = "fresh"}};
    runs.linesDropped = 0;
    ++runs.lineGeneration;
    dock().sync();

    EXPECT_EQ(view().rows(), 1U);
}

TEST_F(LogDockTest, ShowingAnotherRunReplacesEveryRow) {
    refused("game:Doom", "Doom");
    addLines(6);
    refused("game:Heretic", "Heretic");

    EXPECT_EQ(view().rows(), State::get().runs.lines.size());
}

TEST_F(LogDockTest, TheCopyButtonIsOffWithNothingToCopy) {
    refused("game:Doom", "Doom");

    EXPECT_TRUE(copy().enabled());

    State::get().runs.lines.clear();
    ++State::get().runs.lineGeneration;
    dock().sync();

    EXPECT_FALSE(copy().enabled());
}

TEST_F(LogDockTest, CopyingSaysSoInANotice) {
    refused("game:Doom", "Doom");

    const size_t was = rig().notify().messages().size();

    parts::click(rig().ui(), copy());

    ASSERT_EQ(rig().notify().messages().size(), was + 1);
    EXPECT_EQ(rig().notify().messages().back().severity, ttk::Severity::Success);
    EXPECT_EQ(rig().notify().messages().back().body, "The output is on the clipboard.");
}

TEST_F(LogDockTest, TheFoldButtonFoldsTheLog) {
    refused("game:Doom", "Doom");
    parts::click(rig().ui(), fold());
    rig().turn();
    canvas().run(20);

    EXPECT_TRUE(State::get().runs.showing.empty());
    EXPECT_DOUBLE_EQ(wanted(TALL), STRIP);
}

TEST_F(LogDockTest, ClickingAFoldedTabShowsItsLog) {
    refused("game:Doom", "Doom");
    rig().runs().hide();
    rig().turn();
    clickTab(tab(0));

    EXPECT_EQ(State::get().runs.showing, "game:Doom");
}

TEST_F(LogDockTest, ClickingTheShownTabFoldsIt) {
    refused("game:Doom", "Doom");
    clickTab(tab(0));

    EXPECT_TRUE(State::get().runs.showing.empty());
}

TEST_F(LogDockTest, TabsAreLaidAlongTheBottomInTheOrderTheyDocked) {
    refused("game:Doom", "Doom");
    refused("game:Heretic", "Heretic");
    rig().runs().hide();
    rig().turn();

    clickTab(tab(1));

    EXPECT_EQ(State::get().runs.showing, "game:Heretic");

    rig().turn();
    clickTab(tab(0));

    EXPECT_EQ(State::get().runs.showing, "game:Doom");
}

TEST_F(LogDockTest, RunsThatDoNotFitWrapOntoMoreRows) {
    for (const char *each : {"a", "b", "c", "d", "e", "f"}) {
        refused(std::string("game:") + each, std::string(30, 'W'));
    }

    rig().runs().hide();
    rig().turn();
    canvas().run(20);

    const double tall = dock().box().h;

    EXPECT_GT(tall, STRIP);
    EXPECT_DOUBLE_EQ(std::fmod(tall - STRIP, 36.0), 0.0) << "each row is a tab and a gap tall";

    parts::click(rig().ui(), dock().box().x + 20.0, dock().box().y + tall - 21.0);

    EXPECT_FALSE(State::get().runs.showing.empty()) << "a tab on the last row answers a click";
}

TEST_F(LogDockTest, TheCrossClosesARunThatHasEnded) {
    refused("game:Doom", "Doom");
    clickCross(tab(0));

    EXPECT_TRUE(rig().asks.empty());
    EXPECT_TRUE(State::get().runs.docked.empty());
    EXPECT_FALSE(dock().visible());
}

TEST_F(LogDockTest, TheCrossAsksBeforeStoppingARunStillGoing) {
    running("game:Doom", "Doom");
    clickCross(tab(0));

    ASSERT_EQ(rig().asks.size(), 1U);
    EXPECT_EQ(rig().asks.front().title, "Quit Doom?");
    EXPECT_EQ(rig().asks.front().accept, "Quit");
    EXPECT_TRUE(rig().asks.front().danger);
    EXPECT_EQ(rig().runs().stateOf("game:Doom"), State::RunState::Launching);
}

TEST_F(LogDockTest, AcceptingTheAskStopsTheRun) {
    running("game:Doom", "Doom");
    clickCross(tab(0));

    ASSERT_EQ(rig().asks.size(), 1U);

    rig().asks.front().accepted();

    EXPECT_EQ(rig().runs().stateOf("game:Doom"), State::RunState::Stopping);
}

TEST_F(LogDockTest, TheCrossOnAStoppingRunForcesWithoutAsking) {
    running("game:Doom", "Doom");
    rig().runs().close("game:Doom");
    rig().turn();
    clickCross(tab(0));

    EXPECT_TRUE(rig().asks.empty());
}

TEST_F(LogDockTest, OnlyTheStripTakesAPress) {
    refused("game:Doom", "Doom");

    const BLRect &box = dock().box();

    EXPECT_FALSE(dock().press(ttk::Pointer{.x = box.x + 100.0, .y = box.y + STRIP + 100.0}));
    EXPECT_TRUE(dock().press(ttk::Pointer{.x = box.x + 100.0, .y = box.y + 10.0}));
}

TEST_F(LogDockTest, IsNoTabStop) {
    refused("game:Doom", "Doom");

    EXPECT_FALSE(dock().takes_focus());
}

TEST_F(LogDockTest, ARunThatWouldNotStartHasADangerDot) {
    refused("game:Doom", "Doom");
    canvas().full();

    EXPECT_GT(dot(tab(0), ttk::Theme::palette().danger), 0);
}

TEST_F(LogDockTest, ARunLaunchingHasAnAccentDot) {
    running("game:Doom", "Doom");
    canvas().full();

    EXPECT_GT(dot(tab(0), ttk::Theme::palette().accent), 0);
    EXPECT_EQ(dot(tab(0), ttk::Theme::palette().danger), 0);
}

TEST_F(LogDockTest, ADotThatChangesRepaintsLikeAFullFrame) {
    running("game:Doom", "Doom");
    canvas().full();
    rig().runs().close("game:Doom");
    rig().turn();

    const parts::Ink off = parts::mismatch(canvas());

    EXPECT_EQ(off.pixels, 0U) << off;
}

TEST_F(LogDockTest, HoveringATabAndItsCrossRepaintsLikeAFullFrame) {
    refused("game:Doom", "Doom");
    rig().runs().hide();
    rig().turn();
    canvas().full();

    const BLRect first = tab(0);
    const BLPoint shut = cross(first);

    rig().ui().motion(first.x + 20.0, first.y + 10.0);
    canvas().frame();
    rig().ui().motion(shut.x, shut.y);
    canvas().frame();

    const parts::Ink off = parts::mismatch(canvas());

    EXPECT_EQ(off.pixels, 0U) << off;
}

TEST_F(LogDockTest, HoveringTheCrossTurnsItToDanger) {
    refused("game:Doom", "Doom");
    canvas().full();

    const BLPoint shut = cross(tab(0));
    const BLRectI around{static_cast<int>(shut.x) - 6, static_cast<int>(shut.y) - 6, 12, 12};

    EXPECT_EQ(parts::count_near(canvas(), around, ttk::Theme::palette().danger, 60), 0);

    rig().ui().motion(shut.x, shut.y);
    canvas().frame();

    EXPECT_GT(parts::count_near(canvas(), around, ttk::Theme::palette().danger, 60), 0);
}

TEST_F(LogDockTest, LinesArrivingRepaintLikeAFullFrame) {
    refused("game:Doom", "Doom");
    canvas().full();
    addLines(40);
    canvas().frame();

    const parts::Ink off = parts::mismatch(canvas());

    EXPECT_EQ(off.pixels, 0U) << off;
}

TEST_F(LogDockTest, TheViewFollowsTheEndAsLinesArrive) {
    refused("game:Doom", "Doom");
    addLines(200);
    canvas().frame();

    const ttk::Scroll &scroll = *parts::find<ttk::Scroll>(&dock());

    EXPECT_GT(scroll.offset(), 0.0);
    EXPECT_TRUE(scroll.at_end());

    addLines(20);
    canvas().frame();

    EXPECT_TRUE(scroll.at_end());
}

TEST_F(LogDockTest, AViewScrolledBackStaysPutAsLinesArrive) {
    refused("game:Doom", "Doom");
    addLines(200);
    canvas().frame();

    const ttk::Scroll &scroll = *parts::find<ttk::Scroll>(&dock());
    const BLPoint inside = parts::middle(scroll.box());

    rig().ui().wheel(5.0, inside.x, inside.y);
    canvas().run(30);

    const double held = scroll.offset();

    ASSERT_FALSE(scroll.at_end());

    addLines(20);
    canvas().frame();

    EXPECT_DOUBLE_EQ(scroll.offset(), held);
}

TEST_F(LogDockTest, LinesGoneOffTheFrontKeepAScrolledBackViewOnItsRows) {
    refused("game:Doom", "Doom");
    addLines(200);
    canvas().frame();

    const ttk::Scroll &scroll = *parts::find<ttk::Scroll>(&dock());
    const BLPoint inside = parts::middle(scroll.box());

    rig().ui().wheel(5.0, inside.x, inside.y);
    canvas().run(30);

    const double held = scroll.offset();
    State::RunsState &runs = State::get().runs;

    runs.lines.erase(runs.lines.begin(), runs.lines.begin() + 10);
    runs.linesDropped += 10;
    dock().sync();

    EXPECT_DOUBLE_EQ(scroll.offset(), held - (10.0 * view().row_height(canvas().type())));
}

}
