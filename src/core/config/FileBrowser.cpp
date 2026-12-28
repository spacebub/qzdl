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
#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <numeric>
#include <thread>
#include <unordered_set>
#include <utility>
#include <vector>

#include "ttk/system/Text.h"

#include "core/config/FileBrowser.h"
#include "core/config/Folder.h"

namespace fs = std::filesystem;

namespace FileBrowser {

namespace {

// Pseudo file systems, where a search from the root would spend its time.
constexpr std::array<std::string_view, 2> SKIPPED = {"/proc", "/sys"};

// How often a search hands back what it found so far.
constexpr std::chrono::milliseconds BATCH{30};

// Reading more folders at once than this gains nothing.
constexpr std::size_t READERS = 8;

// A thread takes about as long to start as a dozen folders take to read. A round of the search starts one thread per
// this many folders it starts from.
constexpr std::size_t SHARE = 16;

// A file the search found, with its path below the folder searched lowered.
struct Hit {
    std::string sort;
    Entry entry;
};

// What a round of the search found below one of the folders it starts from, and the folders it reached.
struct Band {
    std::vector<Hit> hits;
    std::vector<std::string> next;
    std::atomic<bool> finished = false;
};

char lowered(const char letter) {
    return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter;
}

std::string join(const std::string_view folder, const std::string_view name) {
    std::string out;

    out.reserve(folder.size() + 1 + name.size());
    out += folder;
    out += out.ends_with('/') ? "" : "/";
    out += name;

    return out;
}

// The fileKey of a path below a folder in normal form, made without lexically_normal, and its hash.
#ifdef _WIN32
std::string quickKey(const std::string_view path) {
    std::string key = ttk::Text::lower(path);

    std::ranges::replace(key, '/', '\\');

    return key;
}

std::size_t quickHash(const std::string &path) {
    return std::hash<std::string_view>{}(quickKey(path));
}
#else
std::string quickKey(const std::string_view path) {
    return std::string(path);
}

std::size_t quickHash(const std::string &path) {
    return std::hash<std::string_view>{}(path);
}
#endif

// Whether quickKey gives the fileKey of the paths below the folder.
bool keyed(const std::string &folder) {
    const std::string probe = join(folder, "x");

    return fileKey(probe) == quickKey(probe);
}

Entry entryOf(std::string path, const std::uint32_t depth, const bool folder, const bool same) {
    const std::size_t hash = same ? quickHash(path) : std::hash<std::string_view>{}(fileKey(path));
    const Addons::Type type = Addons::typeOf(path, folder);

    return Entry{.path = std::move(path), .hash = hash, .depth = depth, .type = type, .folder = folder};
}

// Display order of two lowered paths below the folder: folders before files at each level, in natural order.
bool before(std::string_view one, std::string_view other) {
    for (;;) {
        const std::size_t end = one.find('/');
        const std::size_t otherEnd = other.find('/');
        const std::string_view part = one.substr(0, end);
        const std::string_view otherPart = other.substr(0, otherEnd);

        if ((end == std::string_view::npos) != (otherEnd == std::string_view::npos)) {
            return otherEnd == std::string_view::npos;
        }

        if (part != otherPart) {
            return ttk::Text::natural_less(part, otherPart);
        }

        if (end == std::string_view::npos) {
            return false;
        }

        one.remove_prefix(end + 1);
        other.remove_prefix(otherEnd + 1);
    }
}

// The hits in display order, each after the folders above it not yet given. The first `sorted` are in order already.
std::vector<Entry> tree(std::vector<Hit> &hits, const std::size_t sorted, const std::size_t skip, const bool same) {
    std::vector<Entry> out;
    std::vector<std::string_view> above;

    std::ranges::sort(hits.begin() + static_cast<std::ptrdiff_t>(sorted), hits.end(), before, &Hit::sort);
    std::ranges::inplace_merge(hits, hits.begin() + static_cast<std::ptrdiff_t>(sorted), before, &Hit::sort);

    for (const Hit &hit : hits) {
        const std::string_view path = hit.entry.path;
        std::uint32_t depth = 0;

        for (std::size_t from = skip, end = path.find('/', from); end != std::string_view::npos;
             from = end + 1, end = path.find('/', from), ++depth) {
            const std::string_view part = path.substr(from, end - from);

            if (depth >= above.size() || above[depth] != part) {
                above.resize(depth);
                above.push_back(part);
                out.push_back(entryOf(std::string(path.substr(0, end)), depth, true, same));
            }
        }

        above.resize(depth);
        out.push_back(hit.entry);
        out.back().depth = depth;
    }

    return out;
}

}

std::vector<Entry> list(const fs::path &folder, const Wanted &wanted, const std::size_t cap) {
    const std::string base = folder.generic_string();
    const bool same = keyed(base);
    std::vector<Entry> found;
    std::vector<std::string> sorts;

    Folder::read(base, [&](const std::string_view name, const bool sub) {
        if (sub || wanted(name)) {
            sorts.push_back(ttk::Text::lower(name));
            found.push_back(entryOf(join(base, name), 0, sub, same));
        }

        return found.size() < cap;
    });

    std::vector<std::size_t> order(found.size());

    std::ranges::iota(order, 0);
    std::ranges::sort(order, [&](const std::size_t one, const std::size_t other) {
        return found[one].folder != found[other].folder ? found[one].folder
                                                        : ttk::Text::natural_less(sorts[one], sorts[other]);
    });

    std::vector<Entry> out;

    out.reserve(found.size());

    for (const std::size_t at : order) {
        out.push_back(std::move(found[at]));
    }

    return out;
}

bool search(const fs::path &folder,
            const std::string_view needle,
            const Wanted &wanted,
            const std::vector<std::string> &first,
            const std::stop_token &stop,
            const std::function<void(std::vector<Entry> found)> &found,
            const std::size_t matches) {
    const std::string base = folder.generic_string();
    const std::size_t skip = base.size() + (base.ends_with('/') ? 0 : 1);
    const bool same = keyed(base);
    const std::string lower = ttk::Text::lower(needle);
    const auto deadline = std::chrono::steady_clock::now() + SEARCH_TIME;
    const std::unordered_set<std::string> done(first.begin(), first.end());
    const std::size_t readers = std::clamp<std::size_t>(std::thread::hardware_concurrency(), 1, READERS);
    std::vector<Hit> hits;
    std::atomic<std::size_t> kept = 0;
    std::atomic<bool> late = false;
    std::size_t given = 0;
    std::chrono::steady_clock::time_point last;

    // With `more` matches found beside the ones kept.
    const auto over = [&](const std::size_t more = 0) {
        return late || stop.stop_requested() || kept + more >= matches;
    };

    const auto give = [&] {
        found(tree(hits, given, skip, same));
        given = hits.size();
        last = std::chrono::steady_clock::now();
    };

    // Reads `at` and the folders below it down to `levels` more into `band`.
    const auto walk = [&](this const auto &self, const std::string &at, const std::size_t levels, Band &band) -> void {
        if (std::chrono::steady_clock::now() >= deadline) {
            late = true;
        }

        if (over(band.hits.size())) {
            return;
        }

        Folder::read(at, [&](const std::string_view name, const bool sub) {
            if (over(band.hits.size())) {
                return false;
            }

            if (!sub) {
                if (!std::ranges::search(name, lower, {}, lowered).empty() && wanted(name)) {
                    std::string path = join(at, name);
                    std::string sort = ttk::Text::lower(std::string_view(path).substr(skip));

                    band.hits.push_back(
                            Hit{.sort = std::move(sort), .entry = entryOf(std::move(path), 0, false, same)});
                }

                return true;
            }

            std::string path = join(at, name);

            if (std::ranges::contains(SKIPPED, path) || done.contains(path)) {
                return true;
            }

            if (levels == 0) {
                band.next.push_back(std::move(path));
            } else {
                self(path, levels - 1, band);
            }

            return true;
        });
    };

    // Twice as deep each round, so shallow matches come first. A round starts from the folders the last one reached,
    // a few at once, and takes what they give in their order, so the cap keeps what a walk one by one would.
    const auto deepen = [&](const std::string &start) {
        std::vector<std::string> reached = {start};

        for (std::size_t from = 0, limit = 0; !reached.empty() && !over(); from = limit + 1, limit = (limit * 2) + 1) {
            std::vector<Band> bands(reached.size());
            std::vector<std::string> next;
            std::atomic<std::size_t> claimed = 0;
            std::size_t merged = 0;

            const auto read = [&](const auto &after) {
                for (std::size_t at = claimed++; at < bands.size() && !over(); at = claimed++) {
                    walk(reached[at], limit - from, bands[at]);
                    bands[at].finished = true;
                    after();
                }
            };

            // Takes what the bands read so far give, up to the first still being read.
            const auto merge = [&] {
                for (; merged < bands.size() && bands[merged].finished && !over(); ++merged) {
                    Band &band = bands[merged];
                    const auto room = static_cast<std::ptrdiff_t>(std::min(band.hits.size(), matches - hits.size()));

                    hits.insert(hits.end(),
                                std::make_move_iterator(band.hits.begin()),
                                std::make_move_iterator(band.hits.begin() + room));
                    next.insert(next.end(),
                                std::make_move_iterator(band.next.begin()),
                                std::make_move_iterator(band.next.end()));
                    kept = hits.size();

                    if (hits.size() > given && std::chrono::steady_clock::now() - last >= BATCH) {
                        give();
                    }
                }
            };

            {
                std::vector<std::jthread> pool;

                for (std::size_t more = std::clamp<std::size_t>(bands.size() / SHARE, 1, readers) - 1; more > 0;
                     --more) {
                    pool.emplace_back([&read] { read([] {}); });
                }

                read(merge);
            }

            merge();
            reached = std::move(next);
        }
    };

    // The folders open in the browser go first, as what they hold is what the user is looking at.
    for (const std::string &start : first) {
        deepen(start);
    }

    deepen(base);

    if (!stop.stop_requested() && hits.size() > given) {
        give();
    }

    return !stop.stop_requested() && over();
}

bool pick(std::vector<FileEntry> &files, const std::vector<std::string> &rows, const std::vector<std::string> &picks) {
    std::vector<std::string> keys;
    std::unordered_set<std::string> listed;
    std::unordered_set<std::string> wanted;
    std::vector<FileEntry> kept;
    std::size_t place = 0;
    std::uint16_t group = 0;

    for (const std::string &path : picks) {
        wanted.insert(fileKey(path));
    }

    keys.reserve(files.size());

    for (const FileEntry &entry : files) {
        keys.push_back(fileKey(entry.file));
    }

    listed.insert(rows.begin(), rows.end());

    kept.reserve(files.size() + picks.size());

    for (std::size_t at = 0; at < files.size(); ++at) {
        FileEntry &entry = files[at];
        const std::string &key = keys[at];

        if (listed.contains(key)) {
            const bool stays = wanted.erase(key) > 0;

            place = kept.size() + (stays ? 1 : 0);
            group = entry.group;

            if (!stays) {
                continue;
            }
        }

        kept.push_back(std::move(entry));
    }

    const bool removed = kept.size() < files.size();
    std::vector<FileEntry> added;

    for (const std::string &path : picks) {
        if (wanted.erase(fileKey(path)) > 0) {
            added.push_back(FileEntry{.file = path, .enabled = true, .gone = false, .group = group});
        }
    }

    kept.insert(kept.begin() + static_cast<std::ptrdiff_t>(place),
                std::make_move_iterator(added.begin()),
                std::make_move_iterator(added.end()));
    files = std::move(kept);

    return removed || !added.empty();
}

}
