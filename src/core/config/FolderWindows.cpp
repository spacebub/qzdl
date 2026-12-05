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

#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "ttk/system/Text.h"

#include "core/config/Folder.h"

namespace Folder {

namespace {

// A volume mounted in a folder carries the junction tag, but is a folder, as a mount is on Linux.
bool linked(const WIN32_FIND_DATAW &data, const std::wstring &path) {
    if (data.dwReserved0 != IO_REPARSE_TAG_MOUNT_POINT) {
        return data.dwReserved0 == IO_REPARSE_TAG_SYMLINK;
    }

    std::array<wchar_t, MAX_PATH> volume{};

    return GetVolumeNameForVolumeMountPointW((path + L"\\").c_str(), volume.data(), static_cast<DWORD>(volume.size()))
           == 0;
}

// GetFileAttributesW reads the link itself, so the target is opened to see where the link ends.
bool endsAtFile(const std::wstring &link) {
    HANDLE target = CreateFileW(link.c_str(),
                                FILE_READ_ATTRIBUTES,
                                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                nullptr,
                                OPEN_EXISTING,
                                FILE_FLAG_BACKUP_SEMANTICS,
                                nullptr);
    BY_HANDLE_FILE_INFORMATION about{};

    if (target == INVALID_HANDLE_VALUE) {
        return false;
    }

    const bool read = GetFileInformationByHandle(target, &about) != 0;

    CloseHandle(target);

    return read && (about.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

}

void read(const std::string &folder, const Visit &visit) {
    if (folder.empty()) {
        return;
    }

    std::wstring wide = ttk::Text::widen(folder);

    wide += wide.ends_with(L'/') || wide.ends_with(L'\\') ? L"" : L"\\";

    const std::size_t stem = wide.size();
    WIN32_FIND_DATAW data{};
    HANDLE find = FindFirstFileExW(
            (wide + L"*").c_str(), FindExInfoBasic, &data, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);

    if (find == INVALID_HANDLE_VALUE) {
        return;
    }

    // Closed even when `visit` throws.
    const std::unique_ptr<void, decltype(&FindClose)> held(find, &FindClose);

    // A name is at most MAX_PATH UTF-16 units, each at most three UTF-8 bytes.
    std::array<char, MAX_PATH * 3> name{};

    do {
        const std::wstring_view entry = data.cFileName;
        const bool directory = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;

        if (entry == L"." || entry == L"..") {
            continue;
        }

        const bool reparse = (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;

        if (reparse) {
            wide.resize(stem);
            wide += entry;
        }

        const bool link = reparse && linked(data, wide);

        // A name with an unpaired surrogate has no UTF-8 spelling to open it by.
        const int size = WideCharToMultiByte(CP_UTF8,
                                             WC_ERR_INVALID_CHARS,
                                             entry.data(),
                                             static_cast<int>(entry.size()),
                                             name.data(),
                                             static_cast<int>(name.size()),
                                             nullptr,
                                             nullptr);

        if (size <= 0) {
            continue;
        }

        const std::string_view text(name.data(), static_cast<std::size_t>(size));
        const bool hidden = text.starts_with('.') || (data.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) != 0;
        const bool sub = directory && !link && !hidden;

        // A link to a file counts when it ends at one.
        if (!directory && link && !endsAtFile(wide)) {
            continue;
        }

        if ((sub || !directory) && !visit(text, sub)) {
            break;
        }
    } while (FindNextFileW(find, &data) != 0);
}

}
