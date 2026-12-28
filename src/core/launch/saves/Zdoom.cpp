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
#include <cctype>
#include <filesystem>
#include <string>

#include "ttk/system/Env.h"
#include "ttk/system/Paths.h"
#include "ttk/system/Text.h"

#include "core/launch/PortSaves.h"
#include "core/launch/Storage.h"
#include "core/launch/saves/Saves.h"
#include "core/launch/saves/ZdoomWindows.h"
#include "core/util/FileCache.h"
#include "core/util/Ini.h"

using namespace ttk;

namespace PortSaves {

namespace {

// What GZDoom and its forks do to a save_dir: a leading ~, $PROGDIR and other variables are expanded.
std::filesystem::path expanded(const std::string &value, const std::filesystem::path &file) {
    std::string out;

    for (size_t at = 0; at < value.size();) {
        size_t end = at + 1;

        while (value[at] == '$' && end < value.size()
               && (std::isalnum(static_cast<unsigned char>(value[end])) != 0 || value[end] == '_')) {
            end++;
        }

        if (at == 0 && value[0] == '~' && (value.size() == 1 || value[1] == '/' || value[1] == '\\')) {
            out += Paths::home_directory().string();
        } else if (value[at] == '$' && end > at + 1) {
            const std::string name = value.substr(at + 1, end - at - 1);

            out += Text::iequals(name, "PROGDIR") ? file.parent_path().string() : Env::get(name.c_str());
        } else {
            out += value.substr(at, end - at);
        }

        at = end;
    }

    return out;
}

// save_dir from the [GlobalSettings] of a ZDoom ini. Empty when it is not set.
std::filesystem::path saveDir(const std::filesystem::path &ini, const std::filesystem::path &file) {
    static FileCache<std::string, std::filesystem::path> seen;

    if (ini.empty()) {
        return {};
    }

    const std::string &value = seen.get(ini, [&ini] {
        Ini read;

        if (!read.read(ini)) {
            return std::string();
        }

        const Ini::Section *global = read.section("GlobalSettings");

        return global == nullptr ? std::string() : Text::trim(global->get("save_dir"));
    });

    return value.empty() ? std::filesystem::path() : expanded(value, file);
}

#ifdef _WIN32
bool underProgramFiles(const std::filesystem::path &directory) {
    return std::ranges::any_of(std::array{"ProgramFiles", "ProgramFiles(x86)"},
                               [&directory](const char *variable) { return underRoot(directory, Env::get(variable)); });
}

std::filesystem::path portableFile(const Port::Known &known, const std::filesystem::path &file) {
    return file.parent_path() / (Text::lower(known.dataName) + "_portable.ini");
}
#else
// UZDoom keeps to the XDG folders, the others to ~/.config.
bool onXdg(const Port::Known &known) {
    return known.port == Port::Port::uzdoom;
}
#endif

// The default save root of the ZDoom ports, before save_dir and the folder per game.
std::filesystem::path
zdoomRoot(const Dialect::Traits &traits, const Port::Known &known, const std::filesystem::path &file) {
#ifdef _WIN32
    const std::filesystem::path beside = file.parent_path();

    switch (windowsRoot(traits.features, underProgramFiles(beside), isFile(portableFile(known, file)))) {
        case WindowsRoot::savedGames:
            return savedGames() / known.dataName;
        case WindowsRoot::saveBeside:
            return beside / "Save";
        case WindowsRoot::beside:
            break;
    }

    return beside;
#else
    const std::string name = Text::lower(known.dataName);

    if (traits.has(Dialect::Feature::homeDotFolder)) {
        return homeOf(file) / ("." + name);
    }

    const std::filesystem::path own = onXdg(known) ? dataHome(file) / "games" / name : homeOf(file) / ".config" / name;

    return traits.has(Dialect::Feature::savegamesSubfolder) ? own / "savegames" : own;
#endif
}

// Where a port that saves where it runs keeps them, before save_dir.
std::filesystem::path runFolder(const Config &config, const Port::Known &known, const std::filesystem::path &file) {
    const std::filesystem::path run = Storage::plannedRunDirectory(config, file.parent_path());
#ifdef _WIN32
    (void)known;

    return run;
#else
    return run / ("~." + Text::lower(known.dataName));
#endif
}

std::filesystem::path
zdoomIni(const Dialect::Traits &traits, const Port::Known &known, const std::filesystem::path &file) {
    const std::string name = Text::lower(known.dataName);
#ifdef _WIN32
    const std::filesystem::path beside = file.parent_path();
    const auto pathOf = [&](const WindowsIni ini) -> std::filesystem::path {
        switch (ini) {
            case WindowsIni::portable:
                return portableFile(known, file);
            case WindowsIni::myGames:
                return documents() / "My Games" / known.dataName / (name + ".ini");
            case WindowsIni::appData:
                return appData() / known.dataName / (name + ".ini");
            case WindowsIni::besideShared:
                return beside / (name + ".ini");
            case WindowsIni::besideForUser:
                break;
        }

        // Without a user name the port skips this ini.
        const std::wstring user = userName();

        return user.empty() ? std::filesystem::path()
                            : beside / (std::filesystem::path(name).wstring() + L"-" + user + L".ini");
    };

    return pathOf(windowsIni(traits.features, underProgramFiles(beside), [&pathOf](const WindowsIni ini) {
        return isFile(pathOf(ini));
    }));
#else
    const std::filesystem::path own = traits.has(Dialect::Feature::homeDotFolder)
                                              ? homeOf(file) / ("." + name)
                                              : (onXdg(known) ? configHome(file) : homeOf(file) / ".config") / name;

    return own / (name + ".ini");
#endif
}

}

std::filesystem::path zdoomFolder(const Config &config,
                                  const Dialect::Traits &traits,
                                  const Port::Known &known,
                                  const std::filesystem::path &file) {
    const std::filesystem::path moved = traits.has(Dialect::Feature::saveDirSetting)
                                                ? saveDir(zdoomIni(traits, known, file), file)
                                                : std::filesystem::path();

    const std::filesystem::path root = traits.has(Dialect::Feature::savesWhereRun) ? runFolder(config, known, file)
                                                                                   : zdoomRoot(traits, known, file);

    return moved.empty() ? root : moved;
}

std::filesystem::path uzdoomNetgameFolder(const Dialect::Traits &traits, const std::filesystem::path &file) {
    const Port::Known &uzdoom = Port::known(Port::Port::uzdoom);
#ifdef _WIN32
    return zdoomRoot(traits, uzdoom, file) / "NetGame";
#else
    return zdoomRoot(traits, uzdoom, file) / "netgame";
#endif
}

bool underRoot(const std::filesystem::path &folder, const std::filesystem::path &root) {
    // The port compares its folder with the trailing slash it keeps.
    const std::string at = Text::lower(folder.generic_string()) + "/";
    const std::string start = Text::lower(root.generic_string());

    return !start.empty() && at.starts_with(start);
}

WindowsRoot windowsRoot(const Dialect::Features &features, const bool underProgramFiles, const bool portableIni) {
    if (features.has(Dialect::Feature::programFolderOnly)) {
        return WindowsRoot::beside;
    }

    // A port under Program Files never saves beside itself. Older releases cannot write there, and newer
    // ones do not count a portable ini there.
    if (underProgramFiles || (features.has(Dialect::Feature::portableNeedsIni) && !portableIni)) {
        return WindowsRoot::savedGames;
    }

    return features.has(Dialect::Feature::windowsSaveSubfolder) ? WindowsRoot::saveBeside : WindowsRoot::beside;
}

}
