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

#include <initializer_list>
#include <span>
#include <stop_token>
#include <string>
#include <unordered_map>
#include <vector>

#include "ttk/util/Clock.h"

#include "core/config/FileBrowser.h"
#include "gui/model/Bridge.h"
#include "gui/services/Worker.h"

// The file browser under the add-ons of the active profile. Folders are read and searched on a worker, and what it
// finds is posted back to the interface thread.
class BrowserBridge : public Bridge {
public:
    BrowserBridge(ttk::Clock *clock, ttk::Notifier *notifier, ConfigBridge *hub)
        : Bridge(notifier, hub), _clock(clock) {}

    ~BrowserBridge();

    BrowserBridge(const BrowserBridge &) = delete;
    BrowserBridge &operator=(const BrowserBridge &) = delete;
    BrowserBridge(BrowserBridge &&) = delete;
    BrowserBridge &operator=(BrowserBridge &&) = delete;

    // Lists the folder again only when the folder in effect moved. The picks are marked on every call.
    void push();

    // Unfolding lists the folder again.
    void setOpen(bool open);

    // Lets go of the rows once the band has slid shut.
    void drop();

    // Each change starts a new search below the folder.
    void setFilter(const std::string &value);

    // Unfolding a folder not read yet reads it.
    void fold(const std::string &path, bool folded);

    // The profile lists this folder in place of the one in Settings.
    void setOwnFolder(const std::string &folder);

    // Every row that is to be in the file list, as FileBrowser::pick places them.
    void applyPicks(const std::vector<std::string> &paths) const;

private:
    [[nodiscard]] static const std::string &folderInEffect();

    void list(const std::string &folder);
    void reset();

    void read(const std::string &folder);
    void arrive(const std::string &folder, std::vector<FileBrowser::Entry> found);

    void search();
    static void took(std::vector<FileBrowser::Entry> found);

    // Marks the picks on the rows in `lists`. True when a mark moved.
    static bool markPicks(std::initializer_list<std::span<State::BrowserRow>> lists);
    static void match();

    ttk::Clock *_clock;

    std::string _listed;

    // Folded or not, by path, for every folder turned this session.
    std::unordered_map<std::string, bool> _folds;

    // Asked to stop when what they read for is replaced, which drops what they post after.
    std::stop_source _reading;
    std::stop_source _searching;

    // Last, so its thread is joined before the rest is torn down.
    Worker _worker;
};
