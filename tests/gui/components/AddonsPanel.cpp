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
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "ttk/draw/Theme.h"
#include "ttk/toolkit/controls/GlyphButton.h"
#include "ttk/toolkit/controls/Label.h"
#include "ttk/toolkit/controls/MultistateSwitch.h"
#include "ttk/toolkit/controls/Pill.h"

#include "Mount.h"
#include "core/config/Session.h"
#include "gui/components/AddonsPanel.h"
#include "gui/state/State.h"
#include "support/Corpus.h"
#include "support/Rig.h"
#include "support/Sandbox.h"

namespace {

constexpr BLRect SPOT{20.0, 20.0, 560.0, 420.0};

Config grounded(const int files) {
    Config made = tests::Fixtures::grounded(3, files);

    made.general.showPaths = false;
    made.engines.front().dosbox = false;

    return made;
}

// With the switch in Settings, and a group when `group` is set.
Config sorting(const bool group, const int files = 5) {
    Config made = grounded(files);

    made.general.groupAddons = true;

    if (group) {
        made.profiles.front().fileGroups = {{.id = 1, .name = "Maps", .collapsed = false}};
        made.profiles.front().files.front().group = 1;
    }

    return made;
}

class AddonsPanelTest : public parts::Screened {
protected:
    AddonsPanelTest() {
        wide = 800;
        tall = 520;
    }

    components::AddonsPanel *make(Config what = grounded(5), const BLRect &spot = SPOT) {
        parts::install(rig(), std::move(what));

        _panel = parts::place(screen(), std::make_unique<components::AddonsPanel>(&rig().reach()), spot);

        sync();

        return _panel;
    }

    void sync() {
        rig().shell().advance(0.0);
        _panel->sync();
        screen().ui().relayout();
        screen().frame();
    }

    ttk::Pill &loaded() { return *parts::find<ttk::Pill>(_panel); }

    ttk::GlyphButton &add() { return *parts::hinted<ttk::GlyphButton>(_panel, "Add files"); }

    ttk::GlyphButton &clear() {
        return *parts::hinted<ttk::GlyphButton>(_panel, "Remove every file from this profile");
    }

    components::AddonList &list() { return *parts::find<components::AddonList>(_panel); }

    ttk::MultistateSwitch &view() { return *parts::find<ttk::MultistateSwitch>(_panel); }

    ttk::Label *newGroup() { return parts::labelled(_panel, "New group"); }

    // The pill sizes itself to what it says, so a pill saying the same is as wide.
    double widthOf(const std::string &text) {
        ttk::Pill said(text);

        said.kind(ttk::Pill::Kind::Muted)->dot(false);

        return said.natural_width(screen().type());
    }

    static std::vector<FileEntry> &files() { return Session::get().config().activeProfile().files; }

    // Moves the profile to an engine of `port`.
    void use(const Port::Port port) {
        Session::get().config().engines.push_back({.name = "Other", .file = "/games/other", .port = port});
        rig().config().profile().setEngine("Other");
        sync();
    }

    components::AddonsPanel *_panel = nullptr;
};

TEST_F(AddonsPanelTest, SaysHowManyOfTheFilesAreLoaded) {
    make(grounded(5));

    EXPECT_TRUE(loaded().visible());
    EXPECT_DOUBLE_EQ(loaded().natural_width(screen().type()), widthOf("3 of 5 loaded"));
}

TEST_F(AddonsPanelTest, SaysOnlyTheCountWhenEveryFileIsLoaded) {
    Config what = grounded(3);

    for (FileEntry &entry : what.profiles.front().files) {
        entry.enabled = true;
    }

    make(std::move(what));

    EXPECT_DOUBLE_EQ(loaded().natural_width(screen().type()), widthOf("3 loaded"));
}

TEST_F(AddonsPanelTest, TheCountFollowsACheckClicked) {
    make(grounded(5));
    parts::click(screen().ui(), list().box().x + 33.0, list().box().y + 17.0);
    sync();

    EXPECT_DOUBLE_EQ(loaded().natural_width(screen().type()), widthOf("4 of 5 loaded"));
}

// Synced and painted without a layout: the pointer stays on the row, so only the sync can repaint it.
TEST_F(AddonsPanelTest, ACheckClickedRepaintsTheRow) {
    make(grounded(5));

    const double x = list().box().x + 33.0;
    const double y = list().box().y + 17.0;

    screen().ui().motion(x, y);
    screen().frame();

    parts::click(screen().ui(), x, y);
    _panel->sync();
    screen().frame();

    const parts::Ink off = parts::mismatch(screen());

    EXPECT_EQ(off.pixels, 0U) << off;
}

TEST_F(AddonsPanelTest, SaysNothingWithNoFiles) {
    make(grounded(0));

    EXPECT_FALSE(loaded().visible());
}

TEST_F(AddonsPanelTest, ClearIsOffWithNoFiles) {
    make(grounded(0));

    EXPECT_FALSE(clear().enabled());
}

TEST_F(AddonsPanelTest, ClearAsksFirst) {
    make();
    parts::click(screen().ui(), clear());

    ASSERT_EQ(rig().asks.size(), 1U);
    EXPECT_EQ(rig().asks.front().title, "Clear the file list?");
    EXPECT_TRUE(rig().asks.front().danger);
    EXPECT_EQ(files().size(), 5U);
}

TEST_F(AddonsPanelTest, AcceptingTheClearEmptiesTheList) {
    make();
    parts::click(screen().ui(), clear());

    ASSERT_EQ(rig().asks.size(), 1U);

    rig().asks.front().accepted();
    sync();

    EXPECT_TRUE(files().empty());
    EXPECT_FALSE(loaded().visible());
    EXPECT_FALSE(clear().enabled());
}

TEST_F(AddonsPanelTest, AddOpensAPickerForManyFiles) {
    make();
    parts::click(screen().ui(), add());

    EXPECT_TRUE(rig().files().state().open);
    EXPECT_EQ(rig().files().state().title, "Add files");
    EXPECT_TRUE(rig().files().state().multiple);
}

TEST_F(AddonsPanelTest, ThePickerOffersFoldersOnlyWhereThePortLoadsThem) {
    make();
    parts::click(screen().ui(), add());

    EXPECT_TRUE(rig().files().state().folders);

    rig().files().dismiss();
    use(Port::Port::chocolate);
    parts::click(screen().ui(), add());

    EXPECT_FALSE(rig().files().state().folders);
}

TEST_F(AddonsPanelTest, ThePickerGraysWhatThePortDoesNotLoad) {
    const std::filesystem::path folder = tests::Sandbox::scratch("picker-types");

    for (const char *name : {"a.wad", "b.pk3"}) {
        std::ofstream(folder / name) << "x";
    }

    make();
    use(Port::Port::chocolate);
    parts::click(screen().ui(), add());
    rig().files().go(folder.string());

    const std::vector<ttk::FilePicker::Row> &rows = rig().files().state().entries;

    ASSERT_EQ(rows.size(), 2U);
    EXPECT_EQ(rows[0].refused, "");
    EXPECT_EQ(rows[1].refused, "unsupported");
}

TEST_F(AddonsPanelTest, AFileThePortDoesNotLoadStaysAndIsNotCounted) {
    Config made = grounded(3);

    std::vector<FileEntry> &entries = made.profiles.front().files;

    entries[0] = {.file = tests::Corpus::pwad(0).string(), .enabled = true, .gone = false, .group = 0};
    entries[1] = {.file = tests::Corpus::pk3().string(), .enabled = true, .gone = false, .group = 0};
    entries.resize(2);
    make(std::move(made));

    EXPECT_DOUBLE_EQ(loaded().natural_width(screen().type()), widthOf("2 loaded"));

    use(Port::Port::chocolate);

    EXPECT_EQ(files().size(), 2U);
    EXPECT_DOUBLE_EQ(loaded().natural_width(screen().type()), widthOf("1 of 2 loaded"));

    const parts::Ink off = parts::mismatch(screen());

    EXPECT_EQ(off.pixels, 0U) << off;
}

TEST_F(AddonsPanelTest, FilesPickedGoOnTheEndOfTheList) {
    make(grounded(2));
    parts::click(screen().ui(), add());

    const std::string picked = tests::Corpus::pwad(3).string();

    rig().files().choose({picked});

    ASSERT_EQ(files().size(), 3U);
    EXPECT_EQ(files().back().file, picked);
    EXPECT_TRUE(files().back().enabled);
}

TEST_F(AddonsPanelTest, FilesPickedScrollTheListToTheEnd) {
    for (const bool group : {false, true}) {
        make(sorting(group, 12));
        parts::click(screen().ui(), add());
        rig().files().choose({tests::Corpus::pwad(2).string(), tests::Corpus::pwad(3).string()});
        sync();

        ASSERT_TRUE(list().scrollable());
        EXPECT_DOUBLE_EQ(list().offset(), std::floor(list().reach() - list().box().h));
    }
}

TEST_F(AddonsPanelTest, TheHeadingButtonsSitAtTheRightEdge) {
    make();

    EXPECT_DOUBLE_EQ(clear().box().x + clear().box().w, SPOT.x + SPOT.w - 16.0);
    EXPECT_DOUBLE_EQ(add().box().x + add().box().w + 8.0, clear().box().x);
    EXPECT_LT(loaded().box().x + loaded().box().w, add().box().x);
}

TEST_F(AddonsPanelTest, TheListFillsThePanelUnderTheHeading) {
    make();

    const BLRect &held = list().box();

    EXPECT_DOUBLE_EQ(held.x, SPOT.x + 16.0 + 6.0);
    EXPECT_DOUBLE_EQ(held.w, SPOT.w - 32.0 - 12.0);
    EXPECT_GE(held.y, add().box().y + add().box().h + 12.0);
    EXPECT_DOUBLE_EQ(held.y + held.h, SPOT.y + SPOT.h - 16.0 - 6.0);
}

TEST_F(AddonsPanelTest, ANarrowerPanelNarrowsTheList) {
    make(grounded(5), BLRect{20.0, 20.0, 300.0, 420.0});

    EXPECT_DOUBLE_EQ(list().box().w, 300.0 - 44.0);
    EXPECT_DOUBLE_EQ(clear().box().x + clear().box().w, 20.0 + 300.0 - 16.0);
}

TEST_F(AddonsPanelTest, ARefreshedCountRepaintsLikeAFullFrame) {
    make();
    screen().full();
    parts::click(screen().ui(), list().box().x + 33.0, list().box().y + 17.0);
    sync();

    const parts::Ink off = parts::mismatch(screen());

    EXPECT_EQ(off.pixels, 0U) << off;
}

TEST_F(AddonsPanelTest, TheSwitchesShowNeitherTheViewNorTheLinkWhileOff) {
    make();

    const ttk::Label &title = *parts::labelled(_panel, "Add-ons");

    EXPECT_FALSE(view().visible());
    EXPECT_FALSE(newGroup()->visible());
    EXPECT_DOUBLE_EQ(title.box().x + title.box().w + 8.0, loaded().box().x);
    EXPECT_DOUBLE_EQ(_panel->least(screen().type()), components::AddonsPanel::LEAST);
}

TEST_F(AddonsPanelTest, TheLinkShowsWithTheSwitchAndTheViewOnceThereIsAGroup) {
    make(sorting(false));

    EXPECT_FALSE(view().visible());
    EXPECT_TRUE(parts::visibleToTheRoot(newGroup()));

    make(sorting(true));

    EXPECT_TRUE(parts::visibleToTheRoot(&view()));
    EXPECT_TRUE(parts::visibleToTheRoot(newGroup()));
}

TEST_F(AddonsPanelTest, TheViewSitsBesideTheTitleAndTheLinkBeforeThePill) {
    make(sorting(true));

    const ttk::Label &title = *parts::labelled(_panel, "Add-ons");

    EXPECT_DOUBLE_EQ(view().box().x, title.box().x + title.box().w + 8.0);
    EXPECT_DOUBLE_EQ(view().box().h, ttk::Theme::controlSmall);
    EXPECT_DOUBLE_EQ(newGroup()->box().x + newGroup()->box().w + 8.0, loaded().box().x);
}

TEST_F(AddonsPanelTest, TheViewSwitchPicksTheView) {
    make(sorting(true));
    parts::click(screen().ui(), view().box().x + view().box().w - 20.0, view().box().y + 16.0);
    sync();

    EXPECT_EQ(State::get().nav.addons, State::AddonView::LoadOrder);
    EXPECT_TRUE(State::get().cfg.fileSections.empty());
    EXPECT_EQ(view().current(), static_cast<int>(State::AddonView::LoadOrder));
}

TEST_F(AddonsPanelTest, NewGroupAsksForANameAndAddsTheGroup) {
    make(sorting(false));
    parts::click(screen().ui(), *newGroup());

    ASSERT_EQ(rig().prompts.size(), 1U);
    EXPECT_EQ(rig().prompts.front().title, "New group");

    rig().prompts.front().accepted("Maps");
    sync();

    ASSERT_EQ(Session::get().config().activeProfile().fileGroups.size(), 1U);
    EXPECT_EQ(Session::get().config().activeProfile().fileGroups.front().name, "Maps");
    EXPECT_TRUE(view().visible());
}

TEST_F(AddonsPanelTest, TheHeadFitsAtTheFloor) {
    for (const bool group : {false, true}) {
        make(sorting(group));

        const double floor = _panel->least(screen().type());

        make(sorting(group), BLRect{20.0, 20.0, floor, 420.0});

        ttk::Label &title = *parts::labelled(_panel, "Add-ons");

        EXPECT_GT(floor, components::AddonsPanel::LEAST);
        EXPECT_DOUBLE_EQ(title.box().w, title.natural_width(screen().type()));
        EXPECT_DOUBLE_EQ(newGroup()->box().x + newGroup()->box().w + 8.0, loaded().box().x);
        EXPECT_DOUBLE_EQ(clear().box().x + clear().box().w, 20.0 + floor - 16.0);
    }
}

class AddonsPanelOnThePage : public parts::Settled {};

TEST_F(AddonsPanelOnThePage, ThePageReadsTheMeasuredFloor) {
    parts::install(rig(), sorting(true));
    rig().go(State::Page::Profile);
    rig().turn();

    const auto *panel = parts::find<components::AddonsPanel>(&rig().profile());
    const double wide = panel->minWidth;

    EXPECT_DOUBLE_EQ(wide, panel->least(canvas().type()));

    rig().config().settings().setGroupAddons(false);
    rig().turn();

    EXPECT_DOUBLE_EQ(panel->minWidth, components::AddonsPanel::LEAST);
    EXPECT_LT(panel->minWidth, wide);
}

TEST_F(AddonsPanelOnThePage, ThePillWidensWithWhatItSays) {
    Config what = grounded(3);

    for (FileEntry &entry : what.profiles.front().files) {
        entry.enabled = true;
    }

    parts::install(rig(), std::move(what));
    rig().go(State::Page::Profile);
    rig().turn();

    auto *panel = parts::find<components::AddonsPanel>(&rig().profile());

    ASSERT_NE(panel, nullptr);

    ttk::Pill &loaded = *parts::find<ttk::Pill>(panel);
    const BLRect &list = parts::find<components::AddonList>(panel)->box();

    parts::click(rig().ui(), list.x + 33.0, list.y + 17.0);
    rig().turn();

    ASSERT_FALSE(Session::get().config().activeProfile().files.front().enabled);
    EXPECT_DOUBLE_EQ(loaded.box().w, loaded.natural_width(canvas().type()));
}

TEST_F(AddonsPanelOnThePage, TheListReachesNoFurtherOnceAFileIsRemoved) {
    parts::install(rig(), grounded(12));
    rig().go(State::Page::Profile);
    rig().turn();

    const components::AddonList &list = *parts::find<components::AddonList>(&rig().profile());
    const BLRect box = list.box();

    parts::click(rig().ui(), box.x + box.w - 19.0, box.y + 17.0);
    rig().turn();

    ASSERT_EQ(Session::get().config().activeProfile().files.size(), 11U);
    EXPECT_DOUBLE_EQ(list.reach(), 11 * components::AddonList::rowHeight());
}

TEST_F(AddonsPanelOnThePage, TheListReachesTheFilesAdded) {
    parts::install(rig(), grounded(12));
    rig().go(State::Page::Profile);
    rig().turn();

    const components::AddonList &list = *parts::find<components::AddonList>(&rig().profile());

    rig().config().lists().addFiles({tests::Corpus::pwad(2).string(), tests::Corpus::pwad(3).string()});
    rig().turn();

    EXPECT_DOUBLE_EQ(list.reach(), 14 * components::AddonList::rowHeight());
}

}

TEST_F(AddonsPanelTest, ShowsThePatchWarningOnlyWhileThereIsOne) {
    make();

    const std::string said = "bare.deh is left out of the launch.";

    EXPECT_EQ(parts::labelled(_panel, said), nullptr);

    State::get().cfg.patchWarning = said;
    _panel->sync();

    ttk::Label *note = parts::labelled(_panel, said);

    ASSERT_NE(note, nullptr);
    EXPECT_TRUE(parts::visibleToTheRoot(note));

    State::get().cfg.patchWarning.clear();
    _panel->sync();

    EXPECT_FALSE(note->visible());
}

TEST_F(AddonsPanelTest, APatchLeftOutOfTheLaunchIsNotCountedAsLoaded) {
    make(grounded(5));

    std::vector<State::FileRow> &rows = State::get().cfg.files;
    const auto ticked = std::ranges::find(rows, true, &State::FileRow::loaded);

    ASSERT_NE(ticked, rows.end());

    ticked->leftOut = true;
    _panel->sync();

    EXPECT_DOUBLE_EQ(loaded().natural_width(screen().type()), widthOf("2 of 5 loaded"));

    ticked->leftOut = false;
    _panel->sync();

    EXPECT_DOUBLE_EQ(loaded().natural_width(screen().type()), widthOf("3 of 5 loaded"));
}
