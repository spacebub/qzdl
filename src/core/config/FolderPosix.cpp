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

#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>

#include "core/config/Folder.h"

namespace Folder {

void read(const std::string &folder, const Visit &visit) {
    DIR *dir = opendir(folder.c_str());

    if (dir == nullptr) {
        return;
    }

    const int handle = dirfd(dir);

    // NOLINTNEXTLINE(concurrency-mt-unsafe): each thread reads a stream of its own.
    for (const dirent *entry = nullptr; handle >= 0 && (entry = readdir(dir)) != nullptr;) {
        const std::string_view name = entry->d_name;
        unsigned char type = entry->d_type;
        struct stat about{};

        if (name == "." || name == "..") {
            continue;
        }

        // Some file systems leave the type out, and a link is followed to see whether it ends at a file.
        if (type == DT_UNKNOWN && fstatat(handle, entry->d_name, &about, AT_SYMLINK_NOFOLLOW) == 0) {
            type = IFTODT(about.st_mode);
        }

        if (type == DT_LNK && fstatat(handle, entry->d_name, &about, 0) == 0 && S_ISREG(about.st_mode)) {
            type = DT_REG;
        }

        const bool sub = type == DT_DIR && !name.starts_with('.');

        if ((sub || type == DT_REG) && !visit(name, sub)) {
            break;
        }
    }

    closedir(dir);
}

}
