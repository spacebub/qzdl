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
#include <cstddef>
#include <filesystem>
#include <iterator>
#include <numeric>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "ttk/util/Format.h"

#include "gui/model/BrowserBridge.h"
#include "gui/model/ConfigBridge.h"
#include "gui/services/Filters.h"

using namespace ttk;

namespace {

State::BrowserRow rowOf(FileBrowser::Entry &entry, const std::uint32_t depth) {
    State::BrowserRow row{std::move(entry), false, false, 0, 0};

    row.depth = depth;

    return row;
}

// An assignment of {} keeps the buffer.
template <typename Item>
void release(std::vector<Item> &held) {
    std::vector<Item>().swap(held);
}

bool isAddon(const std::string_view name) {
    return Addons::typeOf(name) != Addons::Type::none;
}

void changed() {
    ++State::get().browser.rev;
    State::get().touch();
}

}

BrowserBridge::~BrowserBridge() {
    _reading.request_stop();
    _searching.request_stop();
}

const std::string &BrowserBridge::folderInEffect() {
    static const std::string none;

    if (!config().general.fileBrowser) {
        return none;
    }

    const std::string &own = active().fileBrowserFolder;

    return own.empty() ? config().general.fileBrowserFolder : own;
}

void BrowserBridge::push() {
    State::BrowserState &state = State::get().browser;
    const std::string &folder = folderInEffect();
    const bool open = config().general.fileBrowserOpen;
    const bool own = !active().fileBrowserFolder.empty();
    std::string shown = Format::from_path(folder);
    bool moved = open != state.open || own != state.ownFolder || shown != state.folder;

    state.open = open;
    state.ownFolder = own;
    state.folder = std::move(shown);

    // A folded band keeps the rows it slides away until the slide ends, and lists the folder again when it opens.
    if (folder.empty()) {
        drop();
    } else if (open && folder != _listed) {
        list(folder);
        moved = true;
    } else {
        moved = markPicks({state.rows, state.found}) || moved;
    }

    if (moved) {
        changed();
    }
}

void BrowserBridge::drop() {
    if (_listed.empty()) {
        return;
    }

    _listed.clear();
    reset();
    search();
    changed();
}

void BrowserBridge::list(const std::string &folder) {
    reset();
    _listed = folder;
    read(folder);
    search();
}

void BrowserBridge::reset() {
    State::BrowserState &state = State::get().browser;

    _reading.request_stop();
    _reading = std::stop_source();

    release(state.rows);
    release(state.found);
    release(state.shown);
    state.files = 0;
    state.reads = 0;
    ++state.listing;
}

void BrowserBridge::read(const std::string &folder) {
    ++State::get().browser.reads;

    _worker.run([this, clock = _clock, stop = _reading.get_token(), folder] {
        std::vector<FileBrowser::Entry> listed =
                stop.stop_requested() ? std::vector<FileBrowser::Entry>() : FileBrowser::list(folder, isAddon);

        clock->post([this, stop, folder, found = std::move(listed)] mutable {
            if (!stop.stop_requested()) {
                arrive(folder, std::move(found));
            }
        });
    });
}

void BrowserBridge::arrive(const std::string &folder, std::vector<FileBrowser::Entry> found) {
    State::BrowserState &state = State::get().browser;
    std::vector<State::BrowserRow> &rows = state.rows;
    std::vector<State::BrowserRow> made;
    size_t at = 0;
    std::uint32_t depth = 0;

    --state.reads;

    if (folder != _listed) {
        const auto owner = std::ranges::find(rows, folder, &State::BrowserRow::path);

        at = static_cast<size_t>(owner - rows.begin()) + 1;
        depth = owner->depth + 1;

        // Unfolded again before the first read came back.
        if (owner->end != at) {
            return;
        }
    }

    made.reserve(found.size());

    for (FileBrowser::Entry &entry : found) {
        state.files += entry.folder ? 0 : 1;
        made.push_back(rowOf(entry, depth));
        made.back().end = entry.folder ? at + made.size() : 0;
    }

    markPicks({made});

    for (State::BrowserRow &row : rows) {
        row.end += row.end >= at ? made.size() : 0;
    }

    rows.insert(rows.begin() + static_cast<std::ptrdiff_t>(at),
                std::make_move_iterator(made.begin()),
                std::make_move_iterator(made.end()));

    // A folder opens as it was last turned this session, else when it holds a pick.
    for (size_t row = at; row < at + made.size(); ++row) {
        if (rows[row].folder) {
            const auto known = _folds.find(rows[row].path);

            rows[row].folded = known != _folds.end() ? known->second : rows[row].picks == 0;

            if (!rows[row].folded) {
                read(rows[row].path);
            }
        }
    }

    match();
    changed();
}

void BrowserBridge::search() {
    State::BrowserState &state = State::get().browser;

    _searching.request_stop();
    _searching = std::stop_source();

    state.searching = !state.filter.empty() && !_listed.empty();
    state.cut = false;

    // The matches of the last keystroke stay until the next search gives its own.
    if (!state.searching) {
        release(state.found);
        ++state.listing;

        return;
    }

    std::vector<std::string> open;

    for (const State::BrowserRow &row : state.rows) {
        if (row.folder && !row.folded) {
            open.push_back(row.path);
        }
    }

    _worker.run([clock = _clock,
                 stop = _searching.get_token(),
                 folder = _listed,
                 needle = state.filter,
                 first = std::move(open)] {
        if (stop.stop_requested()) {
            return;
        }

        bool matched = false;
        const bool cut =
                FileBrowser::search(folder, needle, isAddon, first, stop, [&](std::vector<FileBrowser::Entry> batch) {
                    matched = true;
                    clock->post([stop, found = std::move(batch)] mutable {
                        if (!stop.stop_requested()) {
                            took(std::move(found));
                        }
                    });
                });

        clock->post([stop, cut, matched] {
            if (stop.stop_requested()) {
                return;
            }

            State::BrowserState &now = State::get().browser;

            now.searching = false;
            now.cut = cut;

            if (!matched) {
                release(now.found);
                ++now.listing;
                match();
            }

            changed();
        });
    });
}

void BrowserBridge::took(std::vector<FileBrowser::Entry> found) {
    State::BrowserState &state = State::get().browser;

    state.found.clear();
    state.found.reserve(found.size());

    for (FileBrowser::Entry &entry : found) {
        state.found.push_back(rowOf(entry, entry.depth));
    }

    ++state.listing;

    markPicks({state.found});
    match();
    changed();
}

bool BrowserBridge::markPicks(const std::initializer_list<std::span<State::BrowserRow>> lists) {
    if (std::ranges::all_of(lists, [](const std::span<State::BrowserRow> rows) { return rows.empty(); })) {
        return false;
    }

    constexpr auto SEPARATOR = static_cast<char>(std::filesystem::path::preferred_separator);
    const std::vector<FileEntry> &files = active().files;
    std::vector<std::string> keys;
    std::unordered_set<std::string_view> listed;
    std::unordered_map<std::string_view, int> below;

    // Of the keys in listed and below. The key of a row whose hash is not here is never read.
    std::unordered_set<size_t> hashes;
    bool moved = false;

    // Reserved, so the views into the keys stay valid.
    keys.reserve(files.size());

    for (const FileEntry &entry : files) {
        const std::string_view key = keys.emplace_back(fileKey(entry.file));

        if (!listed.insert(key).second) {
            continue;
        }

        hashes.insert(std::hash<std::string_view>{}(key));

        for (size_t cut = key.rfind(SEPARATOR); cut != std::string_view::npos && cut > 0;
             cut = key.rfind(SEPARATOR, cut - 1)) {
            ++below[key.substr(0, cut)];
            hashes.insert(std::hash<std::string_view>{}(key.substr(0, cut)));
        }
    }

    for (const std::span<State::BrowserRow> rows : lists) {
        for (State::BrowserRow &row : rows) {
            const bool near = hashes.contains(row.hash);
            const std::string key = near ? row.key() : std::string();
            const bool picked = near && listed.contains(key);
            const auto under = near && row.folder ? below.find(key) : below.end();
            const int picks = under != below.end() ? under->second : 0;

            moved = moved || row.picked != picked || row.picks != picks;
            row.picked = picked;
            row.picks = picks;
        }
    }

    return moved;
}

void BrowserBridge::match() {
    State::BrowserState &state = State::get().browser;
    const std::vector<State::BrowserRow> &rows = state.rows;

    state.shown.clear();

    if (!state.filter.empty()) {
        state.shown.resize(state.found.size());
        std::ranges::iota(state.shown, 0);

        return;
    }

    for (size_t at = 0; at < rows.size(); ++at) {
        state.shown.push_back(static_cast<int>(at));

        if (rows[at].folder && rows[at].folded) {
            at = rows[at].end - 1;
        }
    }
}

void BrowserBridge::setOpen(const bool open) {
    config().general.fileBrowserOpen = open;

    if (open) {
        _listed.clear();
    }

    _hub->scheduleSave();
    push();
}

void BrowserBridge::setFilter(const std::string &value) {
    State::get().browser.filter = value;

    search();
    match();
    changed();
}

void BrowserBridge::fold(const std::string &path, const bool folded) {
    std::vector<State::BrowserRow> &rows = State::get().browser.rows;
    const auto at = std::ranges::find(rows, path, &State::BrowserRow::path);

    // Listed away while it slid.
    if (at == rows.end()) {
        return;
    }

    at->folded = folded;
    _folds.insert_or_assign(path, folded);

    if (!folded && at->end == static_cast<size_t>(at - rows.begin()) + 1) {
        read(path);
    }

    match();
    changed();
}

void BrowserBridge::setOwnFolder(const std::string &folder) {
    active().fileBrowserFolder = folder;

    _hub->scheduleSave();
    push();
}

void BrowserBridge::applyPicks(const std::vector<std::string> &paths) const {
    const State::BrowserState &state = State::get().browser;
    std::vector<std::string> rows;

    // Only the rows in the file list can leave it, and the marks say which those are.
    for (const State::BrowserRow &row : state.filter.empty() ? state.rows : state.found) {
        if (row.picked) {
            rows.push_back(row.key());
        }
    }

    if (folderInEffect().empty() || !FileBrowser::pick(active().files, rows, paths)) {
        return;
    }

    _hub->scheduleSave();
    _hub->lists().push();
    _hub->panels().pushSave();
    _hub->profile().touch();
}
