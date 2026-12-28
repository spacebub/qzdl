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
#include <array>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <lmcons.h>
#include <shlobj.h>
#endif

#include "ttk/system/Env.h"
#include "ttk/system/Paths.h"

#include "core/launch/saves/Saves.h"
#include "core/ports/Flatpak.h"

using namespace ttk;

namespace PortSaves {

#ifndef _WIN32
namespace {

// An XDG base directory as the port sees it. A Flatpak points them into its own folder.
std::filesystem::path xdg(const std::filesystem::path &file, const char *variable, const char *fallback) {
    if (const std::filesystem::path inside = Flatpak::home(file); !inside.empty()) {
        return inside / (std::string_view(variable) == "XDG_DATA_HOME" ? "data" : "config");
    }

    if (std::string set = Env::get(variable); !set.empty()) {
        return set;
    }

    return Paths::home_directory() / fallback;
}

}

// A Flatpak keeps the folders it persists in its sandbox.
std::filesystem::path homeOf(const std::filesystem::path &file) {
    const std::filesystem::path inside = Flatpak::home(file);

    return inside.empty() ? Paths::home_directory() : inside;
}

std::filesystem::path dataHome(const std::filesystem::path &file) {
    return xdg(file, "XDG_DATA_HOME", ".local/share");
}

std::filesystem::path configHome(const std::filesystem::path &file) {
    return xdg(file, "XDG_CONFIG_HOME", ".config");
}
#else
// As GetUserNameW gives it, with a slash either way made an underscore. Empty when it gives none.
std::wstring userName() {
    std::array<wchar_t, UNLEN + 1> name{};
    auto length = static_cast<DWORD>(name.size());

    if (GetUserNameW(name.data(), &length) == 0) {
        return {};
    }

    std::wstring out(name.data());

    std::ranges::replace(out, L'\\', L'_');
    std::ranges::replace(out, L'/', L'_');

    return out;
}

namespace {

std::filesystem::path knownFolder(REFKNOWNFOLDERID id, const char *fallback) {
    PWSTR raw = nullptr;
    std::filesystem::path folder;

    if (SUCCEEDED(SHGetKnownFolderPath(id, KF_FLAG_DEFAULT, nullptr, &raw)) && raw != nullptr) {
        folder = raw;
    }

    CoTaskMemFree(raw);

    return folder.empty() ? Paths::home_directory() / fallback : folder;
}

}

std::filesystem::path savedGames() {
    static const std::filesystem::path folder = knownFolder(FOLDERID_SavedGames, "Saved Games");

    return folder;
}

std::filesystem::path documents() {
    static const std::filesystem::path folder = knownFolder(FOLDERID_Documents, "Documents");

    return folder;
}

std::filesystem::path appData() {
    static const std::filesystem::path folder = knownFolder(FOLDERID_RoamingAppData, "AppData/Roaming");

    return folder;
}
#endif

bool isFile(const std::filesystem::path &path) {
    std::error_code code;

    return std::filesystem::is_regular_file(path, code);
}

}
