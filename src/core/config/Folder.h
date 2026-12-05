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

#include <functional>
#include <string>
#include <string_view>

namespace Folder {

// Gets the name of an entry and whether it is a folder, and says whether to read on.
using Visit = std::function<bool(std::string_view name, bool folder)>;

// Gives `visit` the folders and files in `folder`. Hidden folders (a leading dot, or the hidden attribute on Windows)
// and links to folders, junctions included, are left out, and a link to a file counts as a file. A folder that cannot
// be read has no entries.
void read(const std::string &folder, const Visit &visit);

}
