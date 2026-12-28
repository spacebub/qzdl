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

#include <cstddef>
#include <functional>
#include <mutex>
#include <utility>
#include <vector>

#include "ttk/dialogs/DialogLayer.h"
#include "ttk/notices/Toasts.h"
#include "ttk/shell/Shell.h"
#include "ttk/toolkit/overlays/Tips.h"

#include "gui/components/Frame.h"
#include "gui/components/LogDock.h"
#include "gui/components/Reach.h"
#include "gui/components/TitleBar.h"
#include "gui/pages/EnginesPage.h"
#include "gui/pages/LibraryPage.h"
#include "gui/pages/ProfilePage.h"
#include "gui/pages/SettingsPage.h"
#include "gui/state/State.h"
#include "support/Canvas.h"

namespace bench {

// The timers of a Shell that is never started, and what is posted kept until a benchmark drains it.
class Posts final : public ttk::Clock {
public:
    explicit Posts(ttk::Clock &timers) : _timers(timers) {}

    int every(const double seconds, std::function<void()> what) override {
        return _timers.every(seconds, std::move(what));
    }

    int after(const double seconds, std::function<void()> what) override {
        return _timers.after(seconds, std::move(what));
    }

    void cancel(const int id) override { _timers.cancel(id); }

    void post(std::function<void()> what) override {
        const std::scoped_lock hold(_guard);

        _posted.push_back(std::move(what));
    }

    // Runs what was posted so far, as a turn of the frame loop would, and says how much that was.
    std::size_t drain() {
        std::vector<std::function<void()>> taken;

        {
            const std::scoped_lock hold(_guard);

            taken.swap(_posted);
        }

        for (const std::function<void()> &what : taken) {
            what();
        }

        return taken.size();
    }

private:
    ttk::Clock &_timers;
    std::mutex _guard;
    std::vector<std::function<void()>> _posted;
};

// App without the window: the same services, the same tree and the same sync,
// mounted in a Canvas. The Shell it holds is never started.
class Rig {
public:
    explicit Rig(Canvas &canvas);
    ~Rig();

    Rig(const Rig &) = delete;
    Rig &operator=(const Rig &) = delete;
    Rig(Rig &&) = delete;
    Rig &operator=(Rig &&) = delete;

    void sync();

    void go(State::Page page);

    // Puts back what a benchmark before this one left on the shared rig. The shelf
    // filter decides what the whole library is built from, so a stale one makes a
    // number depend on which file ran first.
    void forget();

    // Settles what the page is built from: the art thread goes quiet and the first
    // frame is out, so timing starts from the same picture every run. Called after
    // the fixture is in and the page is synced.
    void ready();

    // The clock a second on in one frame, so every switch and fold a step started has ended.
    void still();

    ConfigBridge &config() { return _config; }

    // What the config bridge posts from its threads.
    Posts &posts() { return _posts; }
    ttk::Notifier &notify() { return _notifier; }
    Runs &runs() { return _runs; }

    Canvas &canvas() { return _canvas; }

    ttk::Root &ui() { return _canvas.ui(); }

    pages::LibraryPage &library() { return *_library; }
    pages::ProfilePage &profile();
    pages::EnginesPage &enginesPage();
    pages::SettingsPage &settings();

    ttk::DialogLayer &dialogs() { return *_dialogs; }

private:
    void build();


    Canvas &_canvas;

    ttk::Shell _shell;
    Posts _posts{_shell};

    ttk::Notifier _notifier;
    IwadArt _art;
    Runs _runs;
    ConfigBridge _config;
    ttk::FilePicker _files;
    Downloads _downloads;

    Reach _reach;

    components::Frame *_frame = nullptr;
    components::TitleBar *_bar = nullptr;
    components::LogDock *_logs = nullptr;
    ttk::Widget *_pages = nullptr;
    ttk::DialogLayer *_dialogs = nullptr;
    ttk::Toasts *_toasts = nullptr;
    ttk::Tips *_tips = nullptr;

    pages::LibraryPage *_library = nullptr;
    pages::ProfilePage *_profile = nullptr;
    pages::EnginesPage *_enginesView = nullptr;
    pages::SettingsPage *_settings = nullptr;

    bool _dirty = true;
};

// One rig for the process: the State and the Session it drives are singletons,
// so two of them would fight over the same tree.
Rig &shared();

}
