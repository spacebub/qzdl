add_library(qzdl_core STATIC
        # config
        config/Config.cpp
        config/Config.h
        config/ConfigPaths.cpp
        config/ConfigPaths.h
        config/FileBrowser.cpp
        config/FileBrowser.h
        config/Folder.h
        config/Groups.cpp
        config/Groups.h
        config/Import.cpp
        config/Import.h
        config/NonDefault.h
        config/NetTexts.h
        config/Options.h
        config/Profile.cpp
        config/Profile.h
        config/Schema.h
        config/Session.cpp
        config/Session.h
        config/Versions.cpp
        config/Versions.h

        # launch
        launch/Addons.h
        launch/Arguments.cpp
        launch/Arguments.h
        launch/arguments/Files.cpp
        launch/arguments/Line.h
        launch/arguments/Maps.cpp
        launch/arguments/Monsters.cpp
        launch/arguments/Replay.cpp
        launch/Command.cpp
        launch/Command.h
        launch/Dialect.cpp
        launch/Dialect.h
        launch/dialects/Baseline.h
        launch/dialects/Boom.cpp
        launch/dialects/Chocolate.cpp
        launch/dialects/Classic.cpp
        launch/dialects/Dialects.h
        launch/dialects/Helion.cpp
        launch/dialects/Odamex.cpp
        launch/dialects/Woof.cpp
        launch/dialects/Zdoom.cpp
        launch/Dos.cpp
        launch/Dos.h
        launch/DosFiles.cpp
        launch/DosFiles.h
        launch/Feature.h
        launch/Flags.cpp
        launch/Flags.h
        launch/FlatpakRun.h
        launch/KnownPorts.cpp
        launch/KnownPorts.h
        launch/Launcher.cpp
        launch/Launcher.h
        launch/Netgame.cpp
        launch/Netgame.h
        launch/Patches.cpp
        launch/Patches.h
        launch/Port.h
        launch/PortLine.h
        launch/PortSaves.cpp
        launch/PortSaves.h
        launch/saves/Boom.cpp
        launch/saves/Chocolate.cpp
        launch/saves/Dsda.cpp
        launch/saves/Eternity.cpp
        launch/saves/Folders.cpp
        launch/saves/Helion.cpp
        launch/saves/Lumps.h
        launch/saves/SavedGame.cpp
        launch/saves/Saves.h
        launch/saves/Woof.cpp
        launch/saves/Zdoom.cpp
        launch/saves/ZdoomWindows.h
        launch/Shortcut.h
        launch/Storage.cpp
        launch/Storage.h

        # ports
        ports/Archive.cpp
        ports/Archive.h
        ports/Catalog.cpp
        ports/Catalog.h
        ports/Detect.cpp
        ports/Detect.h
        ports/Flatpak.h
        ports/Install.cpp
        ports/Install.h
        ports/Releases.cpp
        ports/Releases.h

        # util
        util/Ansi.cpp
        util/Ansi.h
        util/FileCache.h
        util/FileStamp.cpp
        util/FileStamp.h
        util/FileVersion.cpp
        util/FileVersion.h
        util/Ini.cpp
        util/Ini.h
        util/Md5.h
        util/Sha256.h
        util/Sparse.h

        # wad
        wad/Artwork.cpp
        wad/Artwork.h
        wad/FileInfo.cpp
        wad/FileInfo.h
        wad/HexenMapInfo.cpp
        wad/HexenMapInfo.h
        wad/LibDir.cpp
        wad/LibDir.h
        wad/LibPk3.cpp
        wad/LibPk3.h
        wad/MapFile.cpp
        wad/MapFile.h
        wad/Readmes.cpp
        wad/Readmes.h
        wad/Script.cpp
        wad/Script.h
        wad/Skills.cpp
        wad/Skills.h
        wad/Wad.cpp
        wad/Wad.h)

target_link_libraries(qzdl_core
        PUBLIC
        ttk::json
        chocobo1
        PRIVATE
        qzdl_sanitizers
        miniz
        stb_image)

if (WIN32)
    target_sources(qzdl_core PRIVATE
            config/FolderWindows.cpp
            launch/Association.cpp
            launch/Association.h
            launch/Shortcut.cpp)

    target_link_libraries(qzdl_core PRIVATE shell32 ole32 uuid advapi32 version)
else ()
    target_sources(qzdl_core PRIVATE
            config/FolderPosix.cpp
            launch/ShortcutXdg.cpp)
endif ()

if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(qzdl_core PRIVATE
            launch/FlatpakRun.cpp
            ports/Flatpak.cpp)
endif ()

target_compile_options(qzdl_core PRIVATE ${COMPILE_FLAGS})
