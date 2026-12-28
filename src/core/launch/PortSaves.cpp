/*
 * This file is part of qZDL
 * Copyright (C) 2007-2010  Cody Harris
 * Copyright (C) 2018-2019  Lcferrum
 * Copyright (C) 2023-2026  spacebub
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
#include <cctype>
#include <filesystem>
#include <ranges>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "ttk/system/Text.h"

#include "core/launch/Dialect.h"
#include "core/launch/DosFiles.h"
#include "core/launch/KnownPorts.h"
#include "core/launch/PortSaves.h"
#include "core/launch/Storage.h"
#include "core/launch/saves/Saves.h"

using namespace ttk;

namespace PortSaves {

namespace {

const Engine *launched(const Config &config) {
    return config.findEngine(config.activeProfile().engine);
}

// The port whose saves the launch lists. Null for none.
const Port::Known *listed(const Engine *engine, const Dialect::Traits &traits) {
    const Port::Known &known = Port::known(traits.port);

    if (engine == nullptr) {
        return nullptr;
    }

    return (engine->dosbox ? !known.dos : known.dataName.empty()) ? nullptr : &known;
}

// The slot that -loadgame takes to load this save, or -1. The name is the prefix, the slot and the extension.
int slotOf(const std::string &name, const std::string_view prefix, const Dialect::Traits &traits) {
    static constexpr std::size_t HUB_SLOT_DIGITS = 2;
    static constexpr int HUB_GAME_SLOT = 6;
    static constexpr int HUB_REBORN_SLOT = 7;
    static constexpr int FOLDER_GAME_SLOT = 6;

    const std::string stem = std::filesystem::path(name).stem().string();

    if (!Text::iends_with(name, traits.saveExt) || stem.size() <= prefix.size()
        || !Text::iequals(std::string_view(stem).substr(0, prefix.size()), prefix)) {
        return -1;
    }

    const std::string_view digits = std::string_view(stem).substr(prefix.size());

    if (!std::ranges::all_of(digits,
                             [](const char each) { return std::isdigit(static_cast<unsigned char>(each)) != 0; })) {
        return -1;
    }

    const int slot = Storage::saveSlot(name);

    switch (traits.saveLayout) {
        case Dialect::SaveLayout::file:
            break;
        case Dialect::SaveLayout::hub:
            return digits.size() <= HUB_SLOT_DIGITS && slot != HUB_GAME_SLOT && slot != HUB_REBORN_SLOT ? slot : -1;
        case Dialect::SaveLayout::folder:
            return slot != FOLDER_GAME_SLOT ? slot : -1;
    }

    return slot;
}

using Found = std::vector<std::pair<std::filesystem::file_time_type, std::string>>;

// Each save in folder, named relative to root.
template <typename Keep>
void collect(Found &found, const std::filesystem::path &root, const std::filesystem::path &folder, const Keep &keep) {
    std::error_code code;

    for (std::filesystem::directory_iterator walk(folder, code), end; walk != end && !code; walk.increment(code)) {
        std::error_code asked;

        if (keep(*walk)) {
            found.emplace_back(walk->last_write_time(asked), walk->path().lexically_relative(root).generic_string());
        }
    }
}

std::vector<std::string> newestFirst(Found found) {
    std::ranges::sort(found, [](const auto &left, const auto &right) {
        return left.first != right.first ? left.first > right.first : Text::natural_less(left.second, right.second);
    });

    std::vector<std::string> names;

    names.reserve(found.size());

    for (auto &name : found | std::views::values) {
        names.push_back(std::move(name));
    }

    return names;
}

}

std::filesystem::path folder(const Config &config) {
    const Dialect::Traits traits = Dialect::of(config);
    const Engine *engine = launched(config);
    const Port::Known *known = listed(engine, traits);

    if (known == nullptr) {
        return {};
    }

    const std::filesystem::path file(engine->file);

    switch (traits.dialect) {
        case Dialect::Dialect::gzdoom:
        case Dialect::Dialect::uzdoom:
        case Dialect::Dialect::zdoom:
        case Dialect::Dialect::zandronum:
            return zdoomFolder(config, traits, *known, file);
        case Dialect::Dialect::helion:
            return helionFolder(traits, *known, file);
        case Dialect::Dialect::prboom:
            return prboomFolder(traits, *known, file);
        case Dialect::Dialect::woof:
            return woofFolder(config, traits, *known, file);
        case Dialect::Dialect::dsda:
            return dsdaFolder(config, traits, *known, file);
        case Dialect::Dialect::chocolate:
            return chocolateFolder(config, traits, *known, file);
        case Dialect::Dialect::eternity:
            return eternityFolder(config, traits, file);
        case Dialect::Dialect::odamex:
            return {};
        case Dialect::Dialect::boom:
        case Dialect::Dialect::legacy:
        case Dialect::Dialect::doom: {
            if (!traits.has(Dialect::Feature::recognised)) {
                return {};
            }

            // A DOS port saves where it runs.
            const std::filesystem::path run = DosFiles::runFolder(config, config.activeProfile());

            return run.empty() ? file.parent_path() : run;
        }
    }

    return {};
}

std::vector<std::string> saves(const Config &config) {
    const Dialect::Traits traits = Dialect::of(config);
    const Port::Known *known = listed(launched(config), traits);
    const std::filesystem::path root = folder(config);

    if (known == nullptr || root.empty()) {
        return {};
    }

    Found found;

    switch (traits.dialect) {
        case Dialect::Dialect::gzdoom:
        case Dialect::Dialect::uzdoom:
        case Dialect::Dialect::zdoom:
        case Dialect::Dialect::zandronum:
        case Dialect::Dialect::helion: {
            const std::string game = std::filesystem::path(config.activeIwadFile()).filename().string();

            if (game.empty()) {
                return {};
            }

            const auto keep = [&game, &traits](const std::filesystem::directory_entry &save) {
                std::error_code asked;

                return save.is_regular_file(asked) && Text::iends_with(save.path().filename().string(), traits.saveExt)
                       && Text::iequals(savedGame(traits.dialect, save.path()), game);
            };

            collect(found, root, root, keep);

            if (traits.has(Dialect::Feature::folderPerGame)) {
                std::error_code code;

                for (std::filesystem::directory_iterator walk(root, code), end; walk != end && !code;
                     walk.increment(code)) {
                    std::error_code asked;

                    // Netgame saves load from elsewhere.
                    if (walk->is_directory(asked) && !Text::iequals(walk->path().filename().string(), "netgame")) {
                        collect(found, root, walk->path(), keep);
                    }
                }
            }

            break;
        }
        case Dialect::Dialect::prboom:
        case Dialect::Dialect::woof:
        case Dialect::Dialect::dsda:
        case Dialect::Dialect::chocolate:
        case Dialect::Dialect::eternity:
        case Dialect::Dialect::odamex:
        case Dialect::Dialect::boom:
        case Dialect::Dialect::legacy:
        case Dialect::Dialect::doom:
            collect(found, root, root, [&config, &traits](const std::filesystem::directory_entry &save) {
                return slotSave(config, traits, save);
            });

            break;
    }

    return newestFirst(std::move(found));
}

int loadSlot(const Config &config, const Dialect::Traits &traits, const std::string &name) {
    if (!traits.loadsBy(Dialect::SaveNames::slot)) {
        return -1;
    }

    if (Dialect::isAutosave(traits, name)) {
        return Dialect::AUTOSAVE_SLOT;
    }

    if (const Port::Known *known = listed(launched(config), traits); known != nullptr && !known->slotPrefix.empty()) {
        return slotOf(name, known->slotPrefix, traits);
    }

    return Storage::saveSlot(name);
}

bool slotSave(const Config &config, const Dialect::Traits &traits, const std::filesystem::directory_entry &entry) {
    const std::string name = entry.path().filename().string();
    std::error_code asked;

    const bool there = traits.saveLayout == Dialect::SaveLayout::folder ? Storage::saveThere(traits, entry.path())
                                                                        : entry.is_regular_file(asked);

    return there && Text::iends_with(name, traits.saveExt) && loadSlot(config, traits, name) >= 0
           && !Storage::pastLastSlot(traits, name);
}

std::string slotLabel(const Config &config, const Dialect::Traits &traits, const std::string &name) {
    if (Dialect::isAutosave(traits, name)) {
        return "Auto Save";
    }

    const int slot = loadSlot(config, traits, name);

    return slot < 0 ? std::string() : "Slot " + std::to_string(slot);
}

std::string loadName(const Config &config, const std::filesystem::path &save) {
    if (const Dialect::Traits traits = Dialect::of(config);
        listed(launched(config), traits) == nullptr || !traits.has(Dialect::Feature::folderPerGame)) {
        return {};
    }

    const std::filesystem::path relative = save.lexically_relative(folder(config));

    if (relative.empty() || !relative.has_parent_path() || *relative.begin() == "..") {
        return {};
    }

    return "../" + relative.generic_string();
}

}
