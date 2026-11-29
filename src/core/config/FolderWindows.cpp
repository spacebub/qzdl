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

#include <filesystem>
#include <system_error>

#include "core/config/Folder.h"

namespace fs = std::filesystem;

namespace Folder {

void read(const std::string &folder, const Visit &visit) {
    std::error_code code;

    for (auto at = fs::directory_iterator(folder, fs::directory_options::skip_permission_denied, code);
         !code && at != fs::directory_iterator();
         at.increment(code)) {
        std::error_code unread;
        const std::string name = at->path().filename().string();
        const bool sub = !name.starts_with('.') && !at->is_symlink(unread) && at->is_directory(unread);

        if ((sub || at->is_regular_file(unread)) && !visit(name, sub)) {
            return;
        }
    }
}

}
