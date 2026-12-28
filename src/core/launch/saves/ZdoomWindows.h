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

#pragma once

#include <concepts>
#include <cstdint>
#include <filesystem>

#include "core/launch/Dialect.h"

namespace PortSaves {

// Where a ZDoom port keeps saves on Windows: Saved Games, a Save folder beside the program, or the program folder.
enum class WindowsRoot : std::uint8_t {
    savedGames,
    saveBeside,
    beside,
};

// Where a ZDoom port keeps its ini on Windows. besideForUser is <name>-<user>.ini beside the program, and
// besideShared is <name>.ini there.
enum class WindowsIni : std::uint8_t {
    portable,
    myGames,
    appData,
    besideForUser,
    besideShared,
};

// GZDoom 4.7.0 and later count the program folder as under Program Files when its path starts with the root as text,
// in any case, so C:/Program FilesX counts too. ZDoom 2.8 and older GZDoom try to write a file there instead, and the
// same text test stands in for them.
[[nodiscard]] bool underRoot(const std::filesystem::path &folder, const std::filesystem::path &root);

// Pure, so the Windows rules are tested on every platform.
[[nodiscard]] WindowsRoot windowsRoot(const Dialect::Features &features, bool underProgramFiles, bool portableIni);

// found says whether an ini is on disk. It is asked only about the inis the port reads.
template <std::predicate<WindowsIni> Found>
[[nodiscard]] WindowsIni
windowsIni(const Dialect::Features &features, const bool underProgramFiles, const Found &found) {
    const bool portableNeedsIni = features.has(Dialect::Feature::portableNeedsIni);
    const bool readsPortable = features.has(Dialect::Feature::portableIni) && !(portableNeedsIni && underProgramFiles);

    if (readsPortable && found(WindowsIni::portable)) {
        return WindowsIni::portable;
    }

    if (portableNeedsIni) {
        // Without an ini in My Games the port moves an older one there.
        for (const WindowsIni ini : {WindowsIni::myGames, WindowsIni::besideForUser, WindowsIni::appData}) {
            if (found(ini)) {
                return ini;
            }
        }

        return WindowsIni::besideShared;
    }

    const bool knownFolders = underProgramFiles && !features.has(Dialect::Feature::programFolderOnly);
    const WindowsIni written = knownFolders ? WindowsIni::appData : WindowsIni::besideForUser;

    return found(written) ? written : WindowsIni::besideShared;
}

}
