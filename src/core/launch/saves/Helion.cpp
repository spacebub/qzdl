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

#include <filesystem>
#include <system_error>

#include "ttk/system/Text.h"

#include "core/launch/saves/Saves.h"

using namespace ttk;

namespace PortSaves {

std::filesystem::path
helionFolder(const Dialect::Traits &traits, const Port::Known &known, const std::filesystem::path &file) {
    if (const std::filesystem::path beside = file.parent_path();
        traits.has(Dialect::Feature::savesBesideProgram) || isFile(beside / "config.ini")) {
        return beside;
    }

#ifdef _WIN32
    return savedGames() / known.dataName;
#else
    const std::filesystem::path home = configHome(file);
    const std::filesystem::path lower = home / Text::lower(known.dataName);
    std::error_code code;

    return std::filesystem::is_directory(lower, code) ? lower : home / known.dataName;
#endif
}

}
