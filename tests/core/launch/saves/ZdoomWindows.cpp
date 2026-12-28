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
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "core/launch/Dialect.h"
#include "core/launch/saves/ZdoomWindows.h"

namespace {

using PortSaves::WindowsIni;
using PortSaves::WindowsRoot;

// Each answer in the order: writable without a portable ini, writable with one, under Program Files
// without one, under Program Files with one.
struct WindowsCase {
    const char *file;
    const char *version;
    std::array<WindowsRoot, 4> roots;
    std::array<WindowsIni, 4> inis;
};

constexpr std::array<WindowsRoot, 4> ROOT_BY_INI = {
        WindowsRoot::savedGames,
        WindowsRoot::saveBeside,
        WindowsRoot::savedGames,
        WindowsRoot::savedGames,
};
constexpr std::array<WindowsRoot, 4> SAVE_BESIDE = {
        WindowsRoot::saveBeside,
        WindowsRoot::saveBeside,
        WindowsRoot::savedGames,
        WindowsRoot::savedGames,
};
constexpr std::array<WindowsRoot, 4> BESIDE = {
        WindowsRoot::beside,
        WindowsRoot::beside,
        WindowsRoot::savedGames,
        WindowsRoot::savedGames,
};

constexpr std::array<WindowsRoot, 4> ALWAYS_BESIDE = {
        WindowsRoot::beside,
        WindowsRoot::beside,
        WindowsRoot::beside,
        WindowsRoot::beside,
};

constexpr std::array<WindowsIni, 4> INI_BY_INI = {
        WindowsIni::myGames,
        WindowsIni::portable,
        WindowsIni::myGames,
        WindowsIni::myGames,
};
constexpr std::array<WindowsIni, 4> PORTABLE_FIRST = {
        WindowsIni::besideForUser,
        WindowsIni::portable,
        WindowsIni::appData,
        WindowsIni::portable,
};
constexpr std::array<WindowsIni, 4> NO_PORTABLE = {
        WindowsIni::besideForUser,
        WindowsIni::besideForUser,
        WindowsIni::appData,
        WindowsIni::appData,
};

constexpr std::array<WindowsIni, 4> ALWAYS_FOR_USER = {
        WindowsIni::besideForUser,
        WindowsIni::besideForUser,
        WindowsIni::besideForUser,
        WindowsIni::besideForUser,
};

constexpr std::array WINDOWS_CASES = std::to_array<WindowsCase>({
        {"gzdoom", "", ROOT_BY_INI, INI_BY_INI},
        {"gzdoom", "4.12.1", ROOT_BY_INI, INI_BY_INI},
        {"gzdoom", "4.11.0", ROOT_BY_INI, INI_BY_INI},
        {"gzdoom", "4.9.0", ROOT_BY_INI, INI_BY_INI},
        {"gzdoom", "4.8.0", SAVE_BESIDE, PORTABLE_FIRST},
        {"gzdoom", "4.4.0", SAVE_BESIDE, PORTABLE_FIRST},
        {"gzdoom", "4.3.3", BESIDE, PORTABLE_FIRST},
        {"vkdoom", "", ROOT_BY_INI, INI_BY_INI},
        {"uzdoom", "", ROOT_BY_INI, INI_BY_INI},
        {"uzdoom", "5.0.0", ROOT_BY_INI, INI_BY_INI},
        {"uzdoom", "4.14.3", ROOT_BY_INI, INI_BY_INI},
        {"zdoom", "", BESIDE, NO_PORTABLE},
        {"zdoom", "2.8.1", BESIDE, NO_PORTABLE},
        {"zdoom", "2.8.0", BESIDE, NO_PORTABLE},
        {"zdoom", "2.7.1", ALWAYS_BESIDE, ALWAYS_FOR_USER},
        {"zdoom", "2.7.0", ALWAYS_BESIDE, ALWAYS_FOR_USER},
        {"zdoom", "2.6.1", ALWAYS_BESIDE, ALWAYS_FOR_USER},
        {"zdoom", "2.5.0", ALWAYS_BESIDE, ALWAYS_FOR_USER},
        {"zandronum", "", BESIDE, NO_PORTABLE},
        {"vkdoom", "25.6.0", ROOT_BY_INI, INI_BY_INI},
        {"vkdoom", "0.9", ROOT_BY_INI, INI_BY_INI},
        {"skulltag", "", ALWAYS_BESIDE, ALWAYS_FOR_USER},
        {"skulltag", "0.98a", ALWAYS_BESIDE, ALWAYS_FOR_USER},
        {"skulltag", "0.97d", ALWAYS_BESIDE, ALWAYS_FOR_USER},
});

// Answers the ini rule as if only these inis were on disk.
auto onDisk(const std::vector<WindowsIni> &there) {
    return [there](const WindowsIni ini) { return std::ranges::find(there, ini) != there.end(); };
}

}

TEST(PortSavesWindows, EachZdoomPortAndReleaseFindsItsSavesAndIniWhereItLooks) {
    for (const WindowsCase &each : WINDOWS_CASES) {
        const Engine engine{.name = "Port", .file = std::string("/games/") + each.file, .version = each.version};
        const Dialect::Features features = Dialect::of(engine).features;

        for (size_t at = 0; at < 4; ++at) {
            const bool underProgramFiles = at >= 2;
            const bool portableIni = at % 2 == 1;

            EXPECT_EQ(PortSaves::windowsRoot(features, underProgramFiles, portableIni), each.roots[at])
                    << each.file << " " << each.version << " case " << at;

            const auto found = [portableIni](const WindowsIni ini) {
                return ini != WindowsIni::portable || portableIni;
            };

            EXPECT_EQ(PortSaves::windowsIni(features, underProgramFiles, found), each.inis[at])
                    << each.file << " " << each.version << " case " << at;
        }
    }
}

TEST(PortSavesWindows, SkulltagAndOldZdoomFallBackToTheSharedIniWithoutOneForTheUser) {
    for (const auto &[file, version] : std::to_array<std::pair<const char *, const char *>>({
                 {"skulltag", ""},
                 {"skulltag", "0.98a"},
                 {"skulltag", "0.97d"},
                 {"zdoom", "2.7.1"},
                 {"zdoom", "2.5.0"},
         })) {
        const Engine engine{.name = "Port", .file = std::string("/games/") + file, .version = version};
        const Dialect::Features features = Dialect::of(engine).features;

        for (const bool underProgramFiles : {false, true}) {
            EXPECT_EQ(PortSaves::windowsIni(features, underProgramFiles, onDisk({})), WindowsIni::besideShared)
                    << file << " " << version;
            EXPECT_EQ(PortSaves::windowsIni(features, underProgramFiles, onDisk({WindowsIni::besideForUser})),
                      WindowsIni::besideForUser)
                    << file << " " << version;
        }
    }
}

TEST(PortSavesWindows, ZdoomZandronumAndGzdoomBefore4_9_0ReadTheSharedIniWhileTheOneTheyWriteIsMissing) {
    for (const auto &[file, version] : std::to_array<std::pair<const char *, const char *>>({
                 {"zdoom", ""},
                 {"zdoom", "2.8.1"},
                 {"zdoom", "2.8.0"},
                 {"zandronum", ""},
                 {"gzdoom", "4.8.2"},
                 {"gzdoom", "4.8.0"},
                 {"gzdoom", "4.4.0"},
                 {"gzdoom", "4.3.3"},
         })) {
        const Engine engine{.name = "Port", .file = std::string("/games/") + file, .version = version};
        const Dialect::Features features = Dialect::of(engine).features;

        EXPECT_EQ(PortSaves::windowsIni(features, false, onDisk({WindowsIni::besideForUser})),
                  WindowsIni::besideForUser)
                << file << " " << version;
        EXPECT_EQ(PortSaves::windowsIni(features, false, onDisk({WindowsIni::appData})), WindowsIni::besideShared)
                << file << " " << version;
        EXPECT_EQ(PortSaves::windowsIni(features, true, onDisk({WindowsIni::appData})), WindowsIni::appData)
                << file << " " << version;
        EXPECT_EQ(PortSaves::windowsIni(features, true, onDisk({WindowsIni::besideForUser})), WindowsIni::besideShared)
                << file << " " << version;
    }
}

TEST(PortSavesWindows, GzdoomFrom4_9_0ReadsMyGamesThenTheUserIniThenAppDataThenTheSharedIni) {
    for (const auto &[file, version] : std::to_array<std::pair<const char *, const char *>>({
                 {"gzdoom", ""},
                 {"gzdoom", "4.12.1"},
                 {"gzdoom", "4.9.0"},
                 {"uzdoom", ""},
                 {"vkdoom", ""},
         })) {
        const Engine engine{.name = "Port", .file = std::string("/games/") + file, .version = version};
        const Dialect::Features features = Dialect::of(engine).features;
        const std::vector<WindowsIni> every = {
                WindowsIni::portable,
                WindowsIni::myGames,
                WindowsIni::besideForUser,
                WindowsIni::appData,
        };

        EXPECT_EQ(PortSaves::windowsIni(features, false, onDisk(every)), WindowsIni::portable)
                << file << " " << version;
        EXPECT_EQ(PortSaves::windowsIni(features, true, onDisk(every)), WindowsIni::myGames) << file << " " << version;

        for (const bool underProgramFiles : {false, true}) {
            const auto read = [&features, underProgramFiles](const std::vector<WindowsIni> &there) {
                return PortSaves::windowsIni(features, underProgramFiles, onDisk(there));
            };

            EXPECT_EQ(read({WindowsIni::myGames, WindowsIni::besideForUser, WindowsIni::appData}), WindowsIni::myGames)
                    << file << " " << version;
            EXPECT_EQ(read({WindowsIni::besideForUser, WindowsIni::appData}), WindowsIni::besideForUser)
                    << file << " " << version;
            EXPECT_EQ(read({WindowsIni::appData}), WindowsIni::appData) << file << " " << version;
            EXPECT_EQ(read({}), WindowsIni::besideShared) << file << " " << version;
        }
    }
}

// GZDoom compares its folder, with the slash it ends in, to the start of the root as text in any case.
TEST(PortSavesWindows, AFolderIsUnderProgramFilesWhenItsPathStartsWithTheRoot) {
    const auto under = [](const char *folder, const char *root) { return PortSaves::underRoot(folder, root); };

    EXPECT_TRUE(under("C:/Program Files/GZDoom", "C:/Program Files"));
    EXPECT_TRUE(under("c:/program files/gzdoom", "C:/Program Files"));
    EXPECT_TRUE(under("C:/Program Files", "C:/Program Files"));
    EXPECT_TRUE(under("C:/Program Files", "C:/Program Files/"));
    EXPECT_TRUE(under("C:/Program Files (x86)/GZDoom", "C:/Program Files"));
    EXPECT_TRUE(under("C:/Program FilesX/GZDoom", "C:/Program Files"));
    EXPECT_FALSE(under("C:/Games/GZDoom", "C:/Program Files"));
    EXPECT_FALSE(under("D:/Program Files/GZDoom", "C:/Program Files"));
    EXPECT_FALSE(under("C:/Program Files/GZDoom", ""));
}

TEST(PortSavesWindows, TheIniRuleAsksOnlyAboutTheInisThePortReads) {
    const auto asked = [](const char *file, const char *version, const bool underProgramFiles) {
        const Engine engine{.name = "Port", .file = std::string("/games/") + file, .version = version};
        std::vector<WindowsIni> out;

        (void)PortSaves::windowsIni(Dialect::of(engine).features, underProgramFiles, [&out](const WindowsIni ini) {
            out.push_back(ini);

            return false;
        });

        return out;
    };
    using Inis = std::vector<WindowsIni>;

    EXPECT_EQ(asked("zdoom", "", false), Inis{WindowsIni::besideForUser});
    EXPECT_EQ(asked("zdoom", "", true), Inis{WindowsIni::appData});
    EXPECT_EQ(asked("zdoom", "2.7.1", true), Inis{WindowsIni::besideForUser});
    EXPECT_EQ(asked("skulltag", "", true), Inis{WindowsIni::besideForUser});
    EXPECT_EQ(asked("gzdoom", "4.8.0", true), (Inis{WindowsIni::portable, WindowsIni::appData}));
    EXPECT_EQ(asked("gzdoom", "", false),
              (Inis{WindowsIni::portable, WindowsIni::myGames, WindowsIni::besideForUser, WindowsIni::appData}));
    EXPECT_EQ(asked("gzdoom", "", true), (Inis{WindowsIni::myGames, WindowsIni::besideForUser, WindowsIni::appData}));
}
