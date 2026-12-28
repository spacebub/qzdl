qzdl_test(core_launch_command
        Addons.cpp
        Arguments.cpp
        Command.cpp
        Dialect.cpp
        Flags.cpp
        Netgame.cpp
        Options.cpp
        Launch.h
        arguments/ArgumentsTest.h
        arguments/Files.cpp
        arguments/Maps.cpp
        arguments/Monsters.cpp
        arguments/Options.cpp
        arguments/Releases.cpp
        arguments/Replay.cpp
        arguments/Saves.cpp)
qzdl_test(core_launch_dos Dos.cpp DosFiles.cpp Launch.h)
qzdl_test(core_launch_run
        Launcher.cpp
        PortSaves.cpp
        Storage.cpp
        Launch.h
        saves/Boom.cpp
        saves/Chocolate.cpp
        saves/Dsda.cpp
        saves/Eternity.cpp
        saves/Helion.cpp
        saves/PortSavesTest.h
        saves/Woof.cpp
        saves/Zdoom.cpp
        saves/ZdoomWindows.cpp)

qzdl_test_spawns(core_launch_command)
qzdl_test_spawns(core_launch_dos)
qzdl_test_spawns(core_launch_run)

if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    qzdl_test(core_launch_flatpak Flatpak.cpp Launch.h)
endif ()

if (NOT WIN32)
    qzdl_test(core_launch_shortcut ShortcutXdg.cpp)
endif ()
