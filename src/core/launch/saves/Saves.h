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

#include <filesystem>
#include <string>
#include <string_view>

#include "core/config/Config.h"
#include "core/launch/Dialect.h"
#include "core/launch/KnownPorts.h"

namespace PortSaves {

#ifndef _WIN32
// The folders as the port sees them. A Flatpak has its own.
[[nodiscard]] std::filesystem::path homeOf(const std::filesystem::path &file);
[[nodiscard]] std::filesystem::path dataHome(const std::filesystem::path &file);
[[nodiscard]] std::filesystem::path configHome(const std::filesystem::path &file);
#else
[[nodiscard]] std::wstring userName();
[[nodiscard]] std::filesystem::path savedGames();
[[nodiscard]] std::filesystem::path documents();
[[nodiscard]] std::filesystem::path appData();
#endif

[[nodiscard]] bool isFile(const std::filesystem::path &path);
[[nodiscard]] std::string cfgValue(const std::filesystem::path &cfg, std::string_view key);
[[nodiscard]] std::filesystem::path boomPrefs(const Port::Known &known, const std::filesystem::path &file);
[[nodiscard]] std::filesystem::path
dotFolderOrPrefs(const Dialect::Traits &traits, const Port::Known &known, const std::filesystem::path &file);

// The folder each family saves in. Empty for none.
[[nodiscard]] std::filesystem::path zdoomFolder(const Config &config,
                                                const Dialect::Traits &traits,
                                                const Port::Known &known,
                                                const std::filesystem::path &file);
[[nodiscard]] std::filesystem::path
helionFolder(const Dialect::Traits &traits, const Port::Known &known, const std::filesystem::path &file);
[[nodiscard]] std::filesystem::path
prboomFolder(const Dialect::Traits &traits, const Port::Known &known, const std::filesystem::path &file);
[[nodiscard]] std::filesystem::path woofFolder(const Config &config,
                                               const Dialect::Traits &traits,
                                               const Port::Known &known,
                                               const std::filesystem::path &file);
[[nodiscard]] std::filesystem::path dsdaFolder(const Config &config,
                                               const Dialect::Traits &traits,
                                               const Port::Known &known,
                                               const std::filesystem::path &file);
[[nodiscard]] std::filesystem::path chocolateFolder(const Config &config,
                                                    const Dialect::Traits &traits,
                                                    const Port::Known &known,
                                                    const std::filesystem::path &file);
[[nodiscard]] std::filesystem::path
eternityFolder(const Config &config, const Dialect::Traits &traits, const std::filesystem::path &file);

[[nodiscard]] std::string zipEntry(const std::filesystem::path &archive, const char *name);
[[nodiscard]] std::string savedGame(Dialect::Dialect dialect, const std::filesystem::path &save);

}
