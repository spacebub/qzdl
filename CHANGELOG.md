# Changelog

## 4.8.1 - 2026-12-30

### Changed

- Editing a profile, reading the game output and working in dialogs are lighter on the CPU
- The new ZDL4 logo replaces the icon and the name in the title bar
- The globe button in the About dialog and the publisher link of the Windows installer open the new website, zdl4.com

## 4.8.0 - 2026-12-28

### Added

- The file browser and the Add files dialog gray out files the source port cannot load and mark them unsupported. A drop leaves such files out and says so
- Folders can be picked as add-ons only on ports that load folders
- Basic Odamex support, the Flatpak included. A profile can join a server by address
- Every Zandronum and Skulltag game mode can be hosted, with instagib and buckshot and the limit on points, wins, duels, waves or lives that the mode uses
- A Zandronum or Skulltag server can get a name, passwords to connect and to play, a separate limit on players, and switches for the server list, the local network and UPnP
- Passwords can be set for joining a Zandronum or Skulltag server
- UZDoom 5.0.0 and later can host and join with a password, and a host can let in players whose files differ
- Multiplayer passwords are kept as plain text and show in the command line
- The Wide layout in Settings lets pages use the full width of the window (#20)

### Changed

- The game type of a hosted game is now a dropdown
- Resizing the window with the library open is faster, and the art on the cards stays sharp while you do it
- Scrolling the add-on list, folding groups and folders, dropping cards and sliding panels open are much lighter on the CPU
- Hosting shows and passes only the limits the game type uses, so co-op no longer offers a frag limit
- Duplicate tics stop at the highest number the port takes
- The port no longer gets add-ons it cannot load. They stay in the profile, marked unsupported, and load again when you go back to a port that takes them
- The map list shows only maps from add-ons the port loads
- Woof, Nugget Doom, Cherry Doom, Nyan Doom, Eternity and ZDoom list more versions. If you picked one by hand, check that it still matches yours

### Fixed

- Getting UZDoom on Windows no longer downloads its debug files in place of the port. If you updated to UZDoom 5.0.4 or 5.0.5 with ZDL4, press Fetch again on its card, since the older version is still in place

## 4.7.2 - 2026-12-07

### Changed

- Profile sections and the bar at the bottom of the window repaint far less as they slide

### Fixed

- The library search no longer keeps showing the old search in its "Nothing called that" message while you
  type more
- Library cards, group headings and text no longer tear by a line while a page scrolls at 150% display scale

## 4.7.1 - 2026-12-06

### Added

- The file browser can pick a whole folder as an add-on. Click the plus at the end of the folder
  row, or Ctrl+click the folder
- The Skill list shows the skill names of the game, such as Hurt me plenty for Doom
- The Skill list shows the skills a mod defines on ports that read them, such as GZDoom
- The Players and Duplicate tics steppers take a typed number. Click the value to type

### Changed

- The profile page has a tidier layout. The command line and the output of each game share a bar at
  the bottom of the window
- The port and the game are highlighted while a profile has none set
- Only the game that closed last keeps its output tab. Older output still opens from its profile
- Log the game's output is now called Capture output
- The Filter box of the library and the file browser is now called Search
- Profile sections scroll into view as they open and slide smoothly to their new size
- The page tabs at the top show a pointing hand

### Fixed

- The file browser lists every folder. A large subfolder no longer hides the folders after it,
  and folders without add-ons show too
- The file browser no longer holds up the window while it reads a large folder or a whole drive.
  A folder is read when it opens
- The file browser search finds files deep in folders that were never opened
- The minus button of a stepper, such as Duplicate tics, no longer stays greyed out after the value
  changes
- Dragging a profile into or out of the last library group no longer leaves a ghost of the New
  profile tile behind
- The Map list no longer shows broken names, such as "ROSTUFF, for mods that put map names in quotes
- The window follows the display scale on Linux and Windows, fractional scales included. It is sharp
  and the normal size, instead of blurry or tiny (#16)

## 4.7.0 - 2026-11-28

### Added

- Profiles, games and add-ons can be sorted into groups. Turn them on in Settings
- Add-ons show by group or in load order. Drag a file onto a group to move it there
- The Library shows profiles and games under their groups. Drag a card onto a group to move it
  there
- The Game list in The run and the profile list show their groups
- A group can be folded, ticked as a whole, renamed, moved or deleted
- Files dropped onto a group join it
- Dragging an add-on near the edge of the list scrolls it
- A file browser under the add-ons lists the files of a folder by subfolder. A click picks a file
  as an add-on. Turn it on in Settings, and give a profile its own folder from the browser menu

### Changed

- "Launch .zdl files at once" is now "Open .zdl files as a game"
- Adding files scrolls the add-on list to them
- Drop-downs show a chevron instead of an arrow
- The drop-downs in The run no longer show tooltips
- The file picker marks a run of files with Shift+click, and all of them with Ctrl+A

### Fixed

- Short tooltips no longer break onto a second line
- The text of a notification no longer runs past its bottom edge
- The Profiles and Games switch no longer leaves a copy of its marker behind in a narrow window
- An open menu or drop-down closes when the page under it scrolls, instead of staying behind
- A card held in the Library stays under the pointer while the shelf scrolls, and drops where it is shown

## 4.6.2 - 2026-11-22

### Added

- Eternity is now part of the Engines catalog and can be downloaded on Windows
- Markdown text files of an add-on show formatted, with headings, lists, tables, code and links

### Changed

- The running tab is now shown even when output capture is off

## 4.6.1 - 2026-11-20

### Added

- A double click on an add-on shows the text files that came with it. These are the text
  files next to it with the same name, and the readmes at the top of a zip, pk3 or folder.
  When there are several, a list comes first. Old DOS and Windows text files show their
  frame lines, quotes and accents correctly
- A folder button on an add-on row opens the folder that holds the add-on
- An eye button on an add-on row shows its text files, as a double click does. The cross that
  removes an add-on is a trash can now
- Create desktop shortcut works on Linux too, as an entry in the applications menu. The profile
  cards offer it as well. Once a profile has a shortcut, both menus offer to remove it, and
  deleting the profile removes it too

### Changed

- A shortcut that cannot launch opens ZDL4 with the reason, in place of a message box on
  Windows and nothing on Linux

## 4.6.0 - 2026-11-20

### Added

- A Gameplay section under General holds the rules a profile is played by. Each setting in it
  shows only for the ports that take it (tinytk 1.14.1)
  - Pistol start and Allow cheats, moved from General
  - A field for each flag word the port reads: dmflags, dmflags2 and dmflags3, compatflags and
    compatflags2, and on Zandronum zadmflags, zacompatflags and the last man standing words.
    A field takes a whole number only. Anything else is marked and left off the command line
  - A pencil in each field opens its words as check boxes in groups. Resting the pointer on a
    box says what it does. A choice of more than two, such as falling damage, gets a switch
    of its own. Bits the port gives no meaning to are kept
  - The complevel on DSDA-Doom, PrBoom+, Woof, Nugget Doom and Helion. On the ZDoom ports a
    compatibility mode, such as Boom or MBF21, fills compatflags and compatflags2. On
    Skulltag it fills compatflags alone
- Eternity takes its own dmflags word
- Gameplay holds the switches each port takes beyond the flag words. Those that turn on sit
  beside Pistol start, and the numbers sit before the flag words. A switch is left out of a
  demo or a netgame where the port would stop on it, and a player who joins leaves them to
  the host
  - Coop things in single player on DSDA-Doom, Nyan Doom, PrBoom+, Woof, Nugget Doom and
    Crispy Doom
  - Turbo on every port but Helion. Game speed on DSDA-Doom, Nyan Doom, Woof, Nugget Doom and
    Eternity
  - Helper dogs on PrBoom+, Woof, Nugget Doom and Eternity
  - Double ammo, mirrored maps and mirrored weapons on Crispy Doom
  - Chained episodes on DSDA-Doom and Nyan Doom, and limit removing on Nyan Doom
  - Deathmatch flags everywhere on the ZDoom ports, and the coop preset on UZDoom
  - Stroller, MBF beta, vanilla mode, skipping OPTIONS lumps and ignoring patch cheats, each
    on the ports that have it
- Deathmatch 3.0 as a game type for hosts on Woof, Nugget Doom and Crispy Doom
- Chocolate Doom and Crispy Doom list the game version they play as, such as Ultimate Doom,
  in place of a complevel. It goes on for demos played back too, which need it
- Woof and Nugget Doom list their autosave among the saves, marked Auto Save, and load it
- An engine can be told which release of its port it is. The engine dialog lists the version
  ranges of the port under Port, and a new engine needs a pick before it is saved. An
  engine with no pick is treated as the latest release, and says so on its card and under
  Source port on the profile page. An engine ZDL4 downloaded is never asked, and always runs as
  the latest release
  - On Windows the engine dialog suggests a version. It reads it from the details of the
    program file
  - A Flatpak engine takes its version from the installed app. ZDL4 reads it again at each
    start, when another config is opened and when engines are detected. The engine dialog
    shows it in place of the list
  - DSDA-Doom is the first port with ranges. A save is loaded only on a release that reads
    `-loadgame`, Chain episodes and Game speed show from 0.26.0 and Pistol start from 0.21.2,
    and Replay warns about a complevel or a skill only on a release that needs one. Up to
    0.28.2 the port ignores the profile save folder while it organizes saves, so Saves lists
    the organized saves then
  - Nyan Doom has ranges from 1.1.0 up to 1.6.1 and later. Nyan Doom stops on any switch it
    does not know, so a save is loaded only from 1.6.1 and Limit removing shows from 1.1.1
  - Helion has ranges from 0.9.0.0 up to 0.9.9.0 and later. An older release gets only the
    switches it reads, such as no `+complevel` before 0.9.9.0, and before 0.9.7.0 its saves
    are listed beside the program
  - Chocolate Doom has ranges from 2.0.0 up to 3.1.1 and later, and Crispy Doom from 1.0 up
    to 7.1 and later. An older release gets only the switches it reads. It offers only the
    game versions it knows, since both ports stop on a name they do not know. Chocolate Doom
    before 3.0.0 and Crispy Doom before 5.0 list their saves from their folder in the home
    folder
  - PrBoom+ has ranges from 2.4.3.1 and earlier up to 2.6.66 and later. An older release gets
    only the switches it reads, such as no Pistol start before 2.6.1um
  - ZDoom has ranges from 2.5.0 and earlier up to 2.8.0 and later. Before 2.8.0 the dmflags
    dialog shows bits 18 and 19 as No mouse look and Big powerups respawn, which is how those
    releases read them. From 2.5.0 each release gets the compatibility mode values it sets
    itself and only the flag bits it reads. ZDoom 2.5.0 gets no compatflags2, and its modes
    fill compatflags alone
  - Eternity has ranges from 3.40.00 up to 4.02.00 and later. From 4.01.00 it starts on a map
    picked by name and continues a demo, and before 4.02.00 it takes the display switches
  - Zandronum has 3.0 to 3.0.1, 3.1, and 3.2 and later. Before 3.1 a player gets no colorset,
    which those releases do not read. Each release gets only the zadmflags, zacompatflags and
    last man standing bits it reads, and 3.0 names bit 8 `sv_forcegldefaults`
  - GZDoom has ranges from 4.3.3 and earlier up to 4.12.1 and later. An older release gets
    `+fullscreen`, `-loadgame` with the full path, no Pistol start or dmflags3, and the
    save and settings folders of that release. Up to 4.7.1 compatflags bit 25 shows as corpse
    gibs, which is what those releases read it as
  - Woof has ranges from 6.1.0 up to 16.0.0 and later, Nugget Doom from 1.0.0 up to 6.0.0
    and later, and Cherry Doom from 1.0.0 up to 2.1.0 and later. An older release goes
    without what it cannot read, such as id24, the autosave, `-recordfromto`, `-dm3` or the
    netgame
  - VKDoom has 0.9, and 25.6.0 and later
  - Skulltag has 0.97d to 0.97d5, 0.98a to 0.98b, and 0.98c to 0.98d
  - UZDoom has 4.14.3 and 5.0.0 and later. 4.14.3 gets `-netmode`, and neither `-coop` nor the
    netgame save folder
  - LZDoom has no ranges and is not asked
- Eternity lists its saves and loads one by slot. The game folder follows the IWAD as the port
  reads it
- Flatpak ports start the game. ZDL4 runs them through `flatpak run` and lets them reach only
  what the launch uses: the IWAD folder and each add-on to read, and the profile, save,
  screenshot and demo folders to write. The command line shows the whole `flatpak run` line
  - The port runs from the installation, branch and arch its file belongs to
  - The Zandronum Flatpak starts the game in place of Doomseeker
  - In a custom command, `{source_port}` stands for the whole `flatpak run` part
  - Launch is off, and says why, when flatpak is missing or the Flatpak is gone

### Changed

- dmflags and dmflags2 moved from Netgame into Gameplay, and the complevel moved from Replay.
  Both now go on every launch, not only when hosting or recording. Profiles keep the values
  they had
- Replay links to the complevel under Gameplay. It warns when the port records only with a
  complevel and none is picked, as DSDA-Doom, Nyan Doom, Woof and Nugget Doom do
- General keeps Level stats and Skip autoload under Files
- Skulltag gets switches, flag words and save folders of its own. The flag dialogs show what
  Skulltag reads each bit as, and the saves are listed
- Zandronum and Skulltag start a server when they host, and the server plays no game. The
  Netgame panel says so, and the player count is the most players the server lets in, up to
  64 on Zandronum and 32 on Skulltag
  - A server loads no save and records or plays no demo. The host gets none of them, and the
    Saves and Replay panels say why. The player name and color are left out too
  - A player who joins gets no skill or map, since the port would start a game of its own
  - Net mode, duplicate tics and extra tics are left out. They tune a peer to peer game, which
    these ports do not play
- UZDoom from 5.0.0 hosts up to 64 players
- A player count above the limit of the port is lowered to the limit on the command line
- An engine ZDL4 downloaded cannot be edited, and zdl.json marks it as managed. A config
  last opened by 4.1 to 4.4.1 lists each downloaded engine twice. The old entry stays and a
  managed one is added beside it
- The engine dialog picks a port, not a dialect. Nugget Doom, Cherry Doom, Nyan Doom and
  Skulltag are listed apart from the ports they share switches with. The first entry, From
  the file name, leaves the port to the file name. zdl.json stores the pick as `program`
- zdl.json carries a format version. ZDL4 brings a config from an older release up to date when
  it reads it
  - A config written by 4.0.0 keeps starting DOSBox in a window, as that release did
  - The file as it was stays beside the config as zdl.json.v8, named for its version, and a
    notice says so
  - A config from a newer ZDL4 is opened and saved too. Its copy is kept the same way, and the
    notice warns that this version drops the settings it does not know
  - A config from 4.0.0 or 4.1.0 named on the command line is opened as the config. It was
    taken for an add-on
  - zdl.json leaves out every setting at its default, so the file is shorter and loads faster
- Pistol start and Allow cheats are left to the host when a player joins a netgame, like the
  other switches under Gameplay
- The Gameplay summary names Pistol start and Allow cheats when they are on
- A port added by browsing is named as the download list names it, such as Woof! or
  DSDA-Doom, and a Flatpak install is named for the port it runs
- The netgame save picker offers only the saves the port writes
- A source port found on this machine is listed as the port it is, not left to the file name
- Source ports on this machine are added on their own only when the engine list is empty, at
  start or when another config is opened. Detect engines on the Engines page looks again at
  any time and adds what the list lacks
- Engine cards mark a Flatpak install. Tags that do not fit fold behind a mark that opens
  them, and the most important ones stay in view
- The Heretic, Hexen and Strife programs of Chocolate Doom and Crispy Doom are ports of their
  own, named for their game, with ranges by release. Each gets only the switches its game
  reads. Hexen gets no patch. Map lists the maps that `-warp` reaches, and `-warp` gets
  the number MAPINFO gives the picked map. Crispy Heretic starts each map with only the wand
  through `-wandstart`. Strife plays every netgame as a deathmatch, and Alt deathmatch adds
  `-altdeath`
- Map shows only for a port that takes one. Monsters offers only the choices the port reads,
  and Netgame offers only the game types the port plays. A pick the port cannot play shows
  as what it plays and stays stored
- The original PrBoom and GLBoom get only the switches they read, and list their saves from
  ~/.prboom. Any other name with prboom or glboom in it, such as PrBoomX, runs as PrBoom+
- PrBoom+ gets helper dogs only from the MBF complevel, where the port keeps them, and long
  tics only in recordings up to complevel 7, where the port writes them
- Every port takes all patches behind one `-deh`, in the order of the add-on list. The ZDoom
  ports read a `.bex` there too
- Solo net shows when a demo is played back or continued too, and goes on the command line
  then. Most ports need it again to play back a demo recorded with it
- The note for a demo name already taken says what the port does with it: records into a
  numbered name beside it, writes over it, goes on from the last save in it, or stops
- The profile summary names the map only when the launch sends it
- A Flatpak DOSBox, such as DOSBox Staging or DOSBox-X, is found when no other DOSBox is, and
  runs DOS ports through `flatpak run` with access to the folders it mounts
- Vanilla Doom, Boom, MBF and Doom Legacy under DOSBox run from a `dos` folder in the profile,
  with a copy of the program there. Each profile keeps its own config and saves, and the first
  run starts the config from the one in the port folder. Saves made before stay in the port
  folder

### Fixed

- A portable folder moved to another place left every fetched port pointing at the old
  path. A fetched port whose file is gone is now pointed at the copy in the new folder
- An update that fetched a port under a new file name dropped the port picked for it
- The Crispy Doom Flatpak was taken for a ZDoom port and launched with ZDoom switches. It
  now launches as Crispy Doom, lists its saves, and is found among the installed ports
- VKDoom lists its saves on the profile page
- An add-on whose file is gone was still passed to the port, and PrBoom+, DSDA-Doom and Woof
  stop on a file they cannot open. It is now left off the command line, and the row stays
  marked missing. A name with no folder still goes to the port as typed
- DSDA-Doom, Nyan Doom, Woof and Nugget Doom stop on a recording with no skill picked.
  Replay now warns when none is picked, as it does for the complevel
- A profile folder on a port that loads saves by slot listed every save file in it. A file
  the port names another way, such as a periodic autosave of Nugget Doom, showed as a slot
  and loaded a different save. The list now holds only the saves a slot loads
- On Windows ZDoom and Zandronum under Program Files keep their settings in AppData. The
  save list now reads the save folder from there
- A port picked by hand is kept for a program whose name no port matches. Picking GZDoom
  for one was taken as the guess and dropped, so its versions never showed
- The saves list follows the port picked by hand. An engine with DSDA-Doom picked lists
  and loads the saves of DSDA-Doom, whatever its file is named
- Joining a Zandronum or Skulltag game passed `-join`, which those ports ignore. A player
  who joins now gets `-connect`
- Cherry Doom was treated as Woof. Replay warned about a complevel Cherry Doom does not
  need, id24 was offered though the port rejects it, and the saves were not listed
- Woof, Nugget Doom and Cherry Doom ignore a save slot above 77 and start a new game. Such a
  save is now left off the command line, and Saves says why
- A Flatpak install of a known port lists its saves. GZDoom, ZDoom and Zandronum read them
  from the folder inside their sandbox
- Replay shows the demo path only when the demo goes on the command line, and its summary
  says why the demo is left out in the words the launch uses
- Saves no longer says the save is left out while a demo is continued on a port that cannot
  continue, or while a recording has no name. The launch loads the save in both cases
- Removing an engine without a data folder could drop every engine from the list
- The GZDoom Flatpak was offered among the installed ports, but it only shows a notice that
  it is no longer maintained. It is no longer offered, and an engine that points at it says so
- A port found once was never offered again, even when installed in another folder or as a
  Flatpak, and an engine removed by hand could not come back. Detect engines finds both
- A custom command passed an add-on or IWAD found beside the port as typed, while the launch
  passed its full path. Both now pass the full path
- Helion was handed every patch, but it reads only the first. It now gets only the first
  patch in the add-on list
- Helion got `-fast`, which releases before 0.9.9.1 do not read. It now gets
  `+sv_fastmonsters 1`, which every release reads
- A demo name with a dot, such as e1m1.max, was recorded without `.lmp` by most ports, so
  Replay never found it. PrBoom+ wrote the second demo of a recording to the home folder.
  Only the ports that add `.lmp` themselves now get the name without it
- A player who joins a Zandronum or Skulltag game records a client demo, which the port names
  `.cld`. Replay now names, lists and plays it back
- MBF under DOSBox deleted the profile config each time it quit. No DOS port is handed
  `-config` any more
- Vanilla Doom under DOSBox found only a game sitting beside it, and stopped on a demo given
  by its path. It now gets a copy of the game and of the demo where it runs
- Under DOSBox, Vanilla Doom, Boom, MBF and Doom Legacy list their saves and load one by slot
- A DOS command line of 126 characters lost its last character
- A file name with `'`, `{`, `}` or `~` reached a DOS port split or mangled. It is now copied
  in under a plain name
- The Heretic, Hexen and Strife ports of Chocolate Doom and Crispy Doom offered to load a save
  but listed none. They now list and load their own saves from the heretic.wad, hexen.wad and
  strife1.wad folders. Heretic loads slots up to 9, Hexen skips the slots it keeps for itself,
  and Strife lists a slot folder once it holds a description
- Chocolate Doom and Crispy Doom tell Freedoom apart by the lumps in the IWAD. A renamed
  Freedoom file now lists the saves of its own folder
- Plutonia and TNT played as an older game version save into the Doom II folder, and Saves
  now lists them from there
- Crispy Doom saves into unknown.wad when No Rest for the Living or the Master Levels play from
  a PWAD. Saves now lists them from there
- Saves lists only the saves the port can load by slot. Woof left a save above slot 77 in the
  list, and DSDA-Doom one above slot 118
- Alt deathmatch on Chocolate Heretic and Hexen and Deathmatch on Chocolate Strife sent a
  switch those games ignore, so the game was hosted as another type. Heretic and Hexen now
  host a deathmatch, and Strife its plain deathmatch
- PrBoom+ took a save slot above 255, which the port reads as a lower slot. It now loads
  slots up to 255
- On Windows the save list of a ZDoom-family port read save_dir only from the ini the port
  writes. While that ini is missing the port reads `<name>.ini` beside the program, and
  GZDoom 4.9 and later first read an older ini that they move to My Games. The save list now
  reads the same ini as the port
- Eternity skipped a `.bex` listed before a `.deh`, and ZDoom before 2.4.1 and Skulltag
  skipped every `.bex` next to a `.deh`. Every patch now loads
- Chocolate Doom, and Crispy Doom before 3.0, quit on a patch whose first line is not the
  header of the game, such as `Patch File for DeHackEd v3.0`. Such a patch is now left out,
  and the add-on list names it and says why
- On Windows GZDoom counts a folder as under Program Files when its path starts with that
  text, with no slash needed after it, and names the ini of a user after the account name.
  The save list now does the same

## 4.5.0 - 2026-11-14

### Added

- A port can be set to a dialect by hand in its engine dialog, for a program whose name does
  not say which port it is. Until one is picked, the dialog shows the dialect the file name
  points to. Ports that ZDL4 downloaded show theirs locked
- A profile that launches on the settings of the port now lists the saves the port keeps for
  its game, and can load one. This works for the ports on the downloads list that run
  without DOSBox, and for Nyan Doom
- Files can be dragged in from a file manager. Each place takes only its own kind of file, and
  shows an outline while files are over it. A toast names any file it leaves out (tinytk 1.12.0)
  - On the Profiles shelf a .zdl file loads as a profile
  - On the Games shelf games are added
  - On the add-on list add-ons and folders go in between the rows under the pointer
  - On the Engines page a program opens the Add engine dialog, filled in from that file
- A General section above Replay. Each setting in it shows only for the ports that take it
  - Pistol start. It is left out of demos and netgames on the ports that would stop on it
  - Allow cheats
  - Skip autoload
  - Music and sound effects, which can each be turned off
  - Window or fullscreen. The ZDoom ports, Woof and Chocolate save this choice in the config
    they launch with
  - Screenshots go where the port puts them, to the profile folder, or to a folder picked by
    hand
- A player name, color and team for netgames on the ZDoom ports, and team deathmatch as a
  game type. The port keeps the name and color in its own settings once they are passed
- Replays can continue a demo on DSDA-Doom, PrBoom+, Woof and Nugget Doom. The port plays
  the demo, and a new one records on from where the player takes over
- A launch prefix, such as mangohud, typed in front of the extra arguments in the same field.
  It runs in front of the launch, DOSBox included
- A pencil in the custom command field opens an editor with room for a long command, and
  the placeholders listed under it
- Environment variables for a profile, edited from a link in the command line header. Every
  launch of the profile runs with them, a custom command too, and the command line shows
  them first
- DSDA-Doom loads a save by slot, which it takes again since 0.30.0. Releases from 0.25.0 up
  to that one stop on the switch
- Nyan Doom is recognised and launches as DSDA-Doom does, with a config file of its own
- Helion takes level stats, and a compatibility level when a demo is recorded
- On Windows, Create desktop shortcut in the profile menu puts a shortcut on the desktop that
  launches the profile without opening ZDL4. The shortcut launches the profile as it is when
  clicked, after a rename too. Once the profile is deleted, it shows a message instead
  (tinytk 1.14.0)
- On Windows, Associate .zdl files with ZDL4 in Settings, and the same option in the installer,
  give `.zdl` files the ZDL icon. Opening one launches it without opening the window, as
  `--launch` does. Turned off in Settings, it stays off when the installer upgrades ZDL4
- Starting ZDL4 with `--launch` and a `.zdl` launches it without opening the window, even
  with Launch .zdl files at once turned off in Settings. A `.zdl` that cannot be read shows a
  message instead, and a config that had to be recovered at the start opens the window to say so

### Changed

- Use the port's config now sits right under Log the game's output in the run settings
- Level stats moved from the run settings into General, beside Pistol start
- The game pickers list only files a source port can take as the game, so patches, demos and
  configs no longer show there
- The ports folder on the Engines page and the downloads folder in Settings are labelled
  Directory, as the profile folder is
- The address of a game to join and its port share one field. Typing a colon after the
  address moves on to the port, and an IPv6 address keeps its colons
- Text fields are as tall as the dropdowns beside them, so a row of both lines up (tinytk 1.9.0)
- The buttons that copy the command line or the game output show two overlapping pages
- Outside Windows, the command line under the panel wraps an argument in single quotes, so a
  double quote inside it, such as in a DOSBox command, shows without a backslash. Anything a
  shell would expand, such as `~` or `*`, is quoted too, so a copied line runs as shown
- Adding an engine opens a dialog that asks only for the program. The name, dialect and
  DOSBox switch are then filled in from it and can be changed before it is added. Outside
  Windows a `.exe`, `.com`, `.bat` or `.cmd` is set to run under DOSBox. The file picker no
  longer asks about DOSBox
- A DOS program named like a port that never ran under DOS, such as `prboom.exe`, is now
  handled as vanilla Doom
- The This config section in Settings is now Configuration. It shows the config file and the
  data directory, where the profile folders, fetched ports and downloads are kept
- Skip the user config at startup is now Portable mode. Turning it on or off moves the setup,
  the config and the profile folders, next to the program or back to the user folders at the
  next start. A line under the switch says so until then, and nothing is deleted in the place
  it leaves. A config that the move replaces is kept as `zdl.json.bak`
- Use as the user config shows only for a config opened by hand

### Fixed

- A DOS port got an extra argument with a space, such as a quoted file name, as two
  arguments. A launch too long for one DOS command line still splits it, since vanilla
  Doom reads the file that carries the rest by spaces alone
- A space typed into a text field could land in the middle of a long text instead of at the
  caret (tinytk 1.11.0)
- Return or Space pressed in the game output dropped the text selected there (tinytk 1.11.0)
- The pill in a section heading, such as the netgame type, cut a longer text short until the
  window was laid out again (tinytk 1.9.0)
- Editing an engine without renaming it left the profile cards on the old settings, such as
  whether the port can host the netgame a card is set up for
- A `zdl.json` that could not be read loaded as an empty config, and closing ZDL4 saved that
  over it. The file is now moved aside to `zdl.json.bad` and a message says so. An empty file
  still counts as a new config
- UDMF maps inside a `.wad` were missing from the map list
- Every port shared one config file per profile, so a switch from GZDoom to DSDA-Doom and back
  rewrote it in another format and lost the binds. Each port family now has its own file in
  the profile folder, such as `dsda.cfg` or `chocolate.cfg`, and ZDoom ports keep
  `<profile>.cfg`. The first launch copies an old file to the new name when another port
  wrote it
- Doom Legacy is no longer handed a config file, since it writes over it without reading it
- Flatpak ports were taken for ZDoom ports, so Woof and DSDA-Doom were handed switches they
  stop on
- On Windows a backslash in typed arguments was taken as an escape, so `C:\dir\file` reached
  the port without its backslashes (tinytk 1.8.3)
- A netgame started from a save handed GZDoom and UZDoom a full path, which they could not
  find. They now get the save name
- UZDoom reads netgame saves only from the netgame save folder, so a save picked anywhere else
  was never found. The field now takes a save name for UZDoom, and the button opens that folder
  instead of a file picker. A UZDoom netgame also skips the save from the Saves panel, since
  UZDoom would stop on it
- A map that the game and its add-ons no longer hold was still passed to the port, and some
  ports stop on that at startup. The profile header no longer shows it either
- Heretic `.hhe` and Strife `.seh` patches were loaded as plain files instead of patches, and
  the add-on picker did not list them
- A crash during a save could leave `zdl.json` empty, and the whole setup was lost. The first
  save of a session now keeps the file it loaded as `zdl.json.bak`. ZDL4 loads that copy when
  the config is empty or cannot be read, and a message says so
- A duplicated profile kept the save picked for the original, which is not in the folder of
  the copy. The copy now starts with no save picked
- A save that was deleted was still passed to the port with `-loadgame`. The launch now
  leaves it out
- Opening the same `.zdl` again added another profile each time, with a new folder and no
  saves. It now opens the profile that was loaded from that file, or saved as it
- The add-on list took a file it already held. Such a file is now skipped
- On Windows the saves and settings of GZDoom, UZDoom, ZDoom, Zandronum and Helion were looked
  for in the default Documents and Saved Games folders. When Windows keeps those folders
  elsewhere, as OneDrive does with Documents, the save list of the port came up empty. ZDL4
  now asks Windows where they are
- A portable setup kept only `zdl.json` beside the executable. The profile folders with
  their port configs and saves, the fetched ports and the downloads stayed in the user data
  folder of that machine. They are now kept beside the executable too. Profile folders found
  in the user data folder are copied over on the first start. Save as and Use as the user
  config copy them back to the user data folder
- Chocolate Doom got add-ons with `-file`, which leaves out the sprites and flats of a PWAD.
  They now go with `-merge`. Crispy Doom keeps `-file`, since it merges by itself
- A demo recorded on Helion was written without `.lmp` and never showed in the replay list
- Skulltag was taken for GZDoom and handed switches it does not know. It now launches as
  ZDoom 2.8 and Zandronum do
- On Windows the game output stayed empty for GZDoom up to 4.13.0, ZDoom 2.8, Zandronum and
  Skulltag. A launch that logs the output now passes them `-stdout`
- A map with two digits in an episode, such as `E1M10`, was not passed to DSDA-Doom, PrBoom+,
  Woof, Nugget Doom or the Eternity Engine. They now get `-warp 1 10`
- A damaged or half-downloaded WAD or PK3 made the launch drop the chosen map. A file that
  cannot be read no longer counts against the choice
- Maps in a WAD stored at the top of a PK3 or zip were missing from the map list. They are
  now listed when the WAD is stored without compression, or is small enough to unpack at once
- A file such as `maps/readme.txt` inside a PK3 showed as a map
- The window opened off screen when it was saved on a display that is no longer connected, and
  a place on a display left of or above the main one was not restored. A window closed while
  maximized now opens maximized again, and returns to the size it had before (tinytk 1.13.0)
- Closing ZDL4 with the close button in its title bar did not save the window position and
  size, nor a change made just before. Every way of closing it now saves

## 4.4.17 - 2026-10-23

### Changed

- Cards keep their art when the filter hides them or a shelf edit leaves them in place.
  Typing in the filter, or duplicating, renaming and deleting a card, no longer rebuilds the
  whole shelf
- A resting card is copied straight into the window instead of blended, and the hover glow
  comes from one sprite shared by the shelf
- The window no longer prevents sleep (tinytk 1.7.2)

### Fixed

- A card could keep the game title after the add-on title arrived. Both are the same size,
  and the card only checked the size

## 4.4.16 - 2026-10-15

### Changed

- Fetched engines are checked against the size and SHA-256 checksum their release lists,
  or a checksum built in for the few that come from elsewhere. A download that does not
  match is thrown away, and one kept for a reinstall is checked again before use
- Engines are only ever fetched over https
- An archive claiming to unpack to more than a gigabyte is refused

### Fixed

- The opening page's tab is lit outright rather than faded in, and the title bar animates
  and restyles only when the page or the shade changes (tinytk 1.5.4)

## 4.4.15 - 2026-10-14

### Changed

- The about dialog's runtime hint names the toolkit and its version
- A card repaints only the parts its animations move, and the tabs outside that strip are
  skipped
- tinytk 1.5.3: damage is tracked as pixel strips and only what changed is repainted, the
  frame is presented on the CPU alone, and on Wayland the compositor receives only the
  rectangles that were painted. A combining mark is drawn centred over its base, and the
  caret and an ellipsis never land on one. On Windows a launch passes its arguments as
  UTF-8, so paths with characters outside ASCII reach the port intact
- The file picker leaves a small gap between selections, and the caret stops blinking when
  the field is not focused

### Fixed

- Refusing a launch while eight run logs are docked no longer crashes
- A launch refused over a running game keeps the game tracked, so it can still be stopped
- Changing only a game's file is saved right away rather than on exit
- Removing a port or a game takes it out of every profile that named it, as the
  confirmation says
- A custom command started from the generated pattern reads back as the launch it came
  from, where backslashes and dollar signs were lost
- A click in the padding under the profile list no longer opens a profile scrolled out of
  view
- A quick second page change no longer leaves two tabs underlined
- The saves panel no longer blames a demo for leaving out a save that is switched off
- A failed move of the config into the user location leaves the open config unstamped
- A legacy `.ini` or `.zdl` with a byte order mark reads its first section, and a
  directory handed as one is refused
- `zdoom32_N` and `zdoom32_SSE2` are recognised as ports
- Switching a file on or off in the add-on list, or removing it, redraws the row at once
  instead of on the next relayout
- A long command line stops at four rows with an ellipsis instead of running past the
  bottom of its preview
- Removing the active profile picks the next one without reading the profile just removed
- Closing a run log while the game still prints no longer leaves its pending flush behind

## 4.4.14 - 2026-10-12

### Changed

- ZDL4 is fully idle when nothing is happening. The window no longer wakes once a second
  to check for repaint
- Only the page on screen is refreshed when something changes, so typing, a running log
  and a download cost less while the other pages are hidden
- Painting and animations no longer allocate memory every frame

### Fixed

- The file picker list now repaints when a single pick moves to another file

## 4.4.13 - 2026-10-10

### Changed

- The engine card update button is now green for better visibility
- The engine card project homepage link is now a glyph and shown for every card 
- The project page button in the settings page is removed and the one in the about dialog
  replaced with the new glyph
- The about dialog no longer shows the configuration file path
- The about dialog now has a scrollable authors section

### Fixed

- Changing the engine of a profile now shows or hides the multiplayer section and updates
  the profile card right away

## 4.4.12 - 2026-10-02

### Changed

- The play button now only shows a halo when hovering the button itself not the hole card

### Fixed

- The card cursor glow is now also rounded along the card edges

## 4.4.11 - 2026-09-26

### Changed

- More performance optimizations:
  - release builds are now optimised for speed sacrificing roughly a megabyte per build
  - the card shadow, the turned card, text wrapping and the running log's filtering are
    much faster now
- ZDL4 is now built with a wlshm bypassing the gpu stack making paints faster and using
  a lot less ram on wayland. X11 and windows use a software framebuffer by default so
  already had these optimizations

## 4.4.10 - 2026-09-26

### Fixed

- Running log now shows a properly rendered output when ansi escape
  sequences are encoutered

## 4.4.9 - 2026-09-24

### Fixed

- Toast messages now behave correctly:
  - The toast progress bar is now flush with the border
  - Toast lifetimes are no longer reset on new toast
  - Toasts now stack properly when multiple are triggered

## 4.4.8 - 2026-09-16

### Changed

- The close button now has a red hover effect
- Config loading and saving times improved 15-30%

### Fixed

- Scrolling with the mouse wheel now works in the add-ons list
- Grabbing the scrollbar no longer grabs nearby items as well
- Cards mid reorder no longer block subsequent reorders while they settle

## 4.4.7 - 2026-09-15

### Added

- Auto close switch in the profile run settings of DOS ports
- A batch file can now be a DOS port

### Changed

- A DOS port runs from its own folder, which DOS/4GW programs need.
  Vanilla Doom, Boom 2.02 and Doom Legacy keep config and saves there
- A pre-Boom port's game is left beside it, pointed at with DOOMWADDIR
  elsewhere, and copied under the searched for name only when misnamed

### Fixed

- Runs under DOSBox toggle now works in the engine edit menu
- Hand pointer shown in the add-ons list where no action is possible
- File picker no longer resets scroll position on selection

## 4.4.6 - 2026-09-14

### Changed

- Deleting a profile removes its folder too with everything in it
- Renaming a profile renames its folder and the configs in it to match
- Rename, Delete and Copy port config wait while the profile's port is
  running, every instance of it included

### Fixed

- Popups (like dropdowns) no longer get rendered full screen if a relayout
  happens mid-action
- Library cards no longer have their images jump around in some situations
- Dock tabs sometimes flickering out of existence

## 4.4.5 - 2026-09-14 - spacebub

### Changed

- A .json on the command line is only opened as a config if it says it
  is one
- Port detection and the downloads folder are measured off the interface
  thread at start-up
- Check again asks GitHub about three ports at a time
- Faster across the board: start-up, resizing, scrolling, typing, the log
  dock and idle, with memory bounded for long sessions

### Fixed

- Space activates a focused button, toggle or dropdown
- The generated command line updates in the same frame as the keystroke,
  and its box grows and shrinks with the lines it needs
- Opening the Engines page no longer makes every later keystroke repaint
  the whole window
- The config file is no longer rewritten on every start-up and profile
  switch when nothing changed
- A word wider than a wrapped line is cut where it fits
- A title screen that cannot be read from the cache says so on stderr

## 4.4.4 - 2026-09-14 - spacebub

### Fixed

- The connection section of the multiplayer settings in profile
  now properly display again
- Fix broken styling in the replay section

## 4.4.3 - 2026-09-13 - spacebub

### Fixed

- Library cards on the first and last column glitching on window resize
- Big performance improvements to rendering in general and introduced a
  rendering FPS cap to not overwork the system with too many useless
  frames while retaining smoothness

## 4.4.2 - 2026-09-13 - spacebub

### Added

- DOS commands now show a status indicator with remaining -c flags since
  dosbox only supports 11 before silently dropping the rest
- Tooltip pills for the command placeholders with text explaining what
  each does
- The status indicator for running games is now also shown on the profile
  header in the profiles page

### Changed

- The profile Launch button no longer shows the command as a tooltip

### Fixed

- Text areas now have their text selectable
- dosbox -exit is properly added via -c exit and now works as expected
- Editing a path now actually saves it
- Downloaded source ports are tracked by id, so repointing one at
  another file is no longer reverted or duplicated on the next start

## 4.4.1 - 2026-09-12 - spacebub

### Fixed

- Icon now properly bundled and displayed where needed
- Click targets of file links and toggles reduced to actual component
  instead of whole occupied space
- Copy config in the Profiles cog now shows proper click target and
  has the correct hover effect for elements
- Fix dynamic relaying of the settings page when shrunk

## 4.4.0 - 2026-09-12 - spacebub

### Added

- Source port detection
- A new pill that shows which engines are managed by zdl instead of
  a faint hint in the card description
- A port found once is offered once. Taking it back out of the list
  keeps it out and is not put back the next time ZDL4 opens
- When no profiles exist added an import action next to the new
  profile button
- File picker now supports file names on save as actions
- It's now possible to copy another profile's source port config
  as long as said profile uses the same port
- Multiplayer now works on the Boom and vanilla lines. Chocolate Doom,
  Crispy Doom, Woof! and Nugget Doom open a game others join and join
  one somebody else is running; PrBoom+ joins a game a prboom-server
  serves. A time limit reaches all of them
- A Public toggle beside the port a hosted game listens on, for the
  Chocolate line's master server listing. Off by default, so a game is
  only found by whoever has the address
- Helion keeps its saves in the profile's own folder like every other
  supported port, and the Saves panel lists them. It also records a
  demo under a netgame's rules
- -levelstat support for ports that accept it

### Changed

- The Multiplayer panel only offers what the profile's own port reads.
  The player count, frag limit, dmflags, starting save, extra tic, net
  mode and duplicate tics each appear only where they mean something,
  and a port with no networked play at all is not offered the panel
- The Saves panel is no longer offered for DSDA-Doom, which has no way
  to be told which save to load
- The System pill in the dosbox location is renamed Detected for
  clarity
- Moved the import from zdl button from settings to the profiles cog
- Added a floppy glyph for save actions
- Wording and formatting of many ui element labels
- Games are now provided the profile dir as execution context which
  makes levelstat and screenshots (when supported) as well as other
  potential port artifacts appear in the profiles dir instead of the
  engine dir
- Complete rework of the DOS profile logic. Profile folders are now
  actually honored and the old .doswaddir in the data root is no
  longer used, it can safely be deleted
- A DOS port is handed the profile's own config as -config where the
  port reads one. Vanilla Doom, Boom 2.02 and Doom Legacy do not, so
  they keep theirs beside the exe, shared by every profile on the port
- Switched the ui code from Slint to Blend2D with SDL. This results in
  better font rendering on windows, better cpu utilization and on most
  systems much lower ram usage. (systems with no software buffer still
  need to load a graphics stack so do consume more ram)

### Fixed

- DSDA-Doom refused to start when a profile named a save to load. The
  port dropped -loadgame and stops on an option it does not know, so
  the launch died before it began
- DeHackEd patches went missing on DSDA-Doom, PrBoom+, Woof! and
  Nugget Doom when a profile loaded both .deh and .bex files. None of
  them has a -bex switch: a BEX patch goes on -deh like any other, and
  the second switch either warned and dropped a set or was ignored
- PrBoom+ was offered MBF21 as a compatibility level. It has none, and
  the number is past the end of the levels it does have
- UZDoom was handed -netmode, which its netcode overhaul removed
- The DOSBox badge in Settings said "Custom" for detected paths when
  it should say Detected
- A window size larger than any screen, left in a hand edited config,
  stopped ZDL4 from starting at all. Sizes are kept to what a window
  can be, and a size is only written back when there is a window to
  measure
- What ZDL4 has to say when it fails on its way up is kept in
  last-run.log, beside the config. A windowed build has no console,
  so until now it went nowhere
- Unhandled errors are now logged
- A failure that ends ZDL4 outright now says so and exits as
  gracefully as possible

## 4.3 - 2026-09-08 - spacebub

### Added

- A Replay panel on the profile page, above Multiplayer. A profile
  either records what is played or plays a recording back, and the
  panel folds away when it does neither
- Demos are kept in a "replays" folder inside the profile's own folder,
  beside its port config and its saves, whether or not the port was
  given a config of its own. What is in there is listed for playback,
  newest first, and a demo from anywhere else can be browsed for
- Source ports ZDL4 lists have first class support and dynamically
  get their command line arguments adjusted. For user imported ports
  the launch arguments can be adjusted from the profiles page
- MBF and Doom Legacy record and play back inside DOSBox: the replays
  folder is mounted as a drive of its own. A name DOS cannot spell is
  said before the launch rather than by it, as is a demo that has been
  deleted since it was picked and a recording about to write over one
- Supported source ports get a new Saves section in the profiles where
  a save game can be directly launched
- {savefile} stands for the save the profile is set to load. A
  profile writing its own command line is handed it along with the
  rest
- {replaydir} stands for the profile's replays folder. A profile
  writing its own command line is handed it along with the rest
- PrBoom+ and Boom are now part of the ZDL4 engine roster with first
  class support
- Better support for custom images. Profiles now show custom packs'
  images as a thumbnail when possible, when not falls back to the
  selected base game's art

### Changed

- The engines page only refreshes the source ports on application start
  instead of every time the page is opened since GitHub is rate limited
  per hour. Check again is still there to force it.

### Fixed

- Badges ran off the edge of a library card when a profile had more to
  say than the card had room for. What fits is drawn, and the rest is
  a count on the end with the words a hover away
- A source port fetched for the first time did not report completion
  and got stuck at 100%.
- Check again did not update already installed ports
- Was not possible to add a directory as an add-on which some ports'
  mods rely on

## 4.2 - 2026-09-08 - spacebub

### Changed

- The interface has been rewritten in Slint, which is compiled into the
  binary: ZDL4 is one file with nothing to carry beside it, and no longer
  needs Qt
- There is no "Default" profile any more. A fresh config carries no
  profiles at all, the last one can be deleted like any other, and
  nothing outside the profile list needs one to be there: a game on the
  library shelf still launches on its own

### Added

- {extracfg} stands for the second config a vanilla port keeps, which
  is the one -extraconfig names. A profile writing its own command
  line is handed it along with the rest
- The words a command can be written with are listed under the field,
  each one hovered for what it stands for

### Fixed

- Use after free bug in the config loading path
- A value longer than the field it is in scrolls with the cursor
  instead of being selected past the edge of the box
- A source port ZDL had fetched no longer has to be fetched again to be
  used. Whatever is unpacked in the data directory is put back into the
  list even for a fresh config. It is still marked as one ZDL fetched,
  and removing it still deletes what was unpacked

## 4.1 - 2026-09-06 - spacebub

### Added

- An Engines page, holding the source ports this config knows about and
  a list of the ones ZDL can fetch. A port is downloaded, unpacked into
  the data directory and added to the list in one press, and updated the
  same way when the project releases something newer
- What is fetched is kept in a "downloads" folder in the data directory
  and used again rather than downloaded twice. Settings says how much is
  being kept and empties it
- MBF and Doom Legacy are among the ports that can be fetched, and are
  set up as DOS programs, so they are launched inside DOSBox
- Zandronum can be fetched too, on Windows: the project's own build
  rather than a GitHub release
- A profile can write its own command line, with {source_port}, {game},
  {addon_1} upwards, {profile}, {cfgdir} and {savedir} standing for what
  the rest of its page would have worked out. A word the profile cannot
  fill in is said under the field and stops the launch
- A profile on a DOS port gives DOSBox the whole screen, which is a
  switch on the profile's own page
- The cards on the Library and Engines pages are put in whatever order
  suits, by dragging one onto the place another is in

### Changed

- Per profile port configs and their saves have moved into a "profiles"
  folder inside the data directory. Configs written by an earlier ZDL
  are not found there and have to be moved by hand: everything under
  ~/.local/share/qzdl (%APPDATA%\qZDL on Windows) that is a profile's
  folder goes into ~/.local/share/qzdl/profiles
- Source ports are set up on the Engines page instead of in Settings,
  which now holds only what launching does and where the config is kept
- Ports older than Boom are no longer handed -iwad, which they have
  never heard of and which made them fail to start. They are pointed at
  the game with $DOOMWADDIR instead, inside DOSBox as well as outside
- A port is handed only the switches it has. A BEX patch goes on as -deh
  where -bex is unknown and as -dehacked on Doom Legacy, Helion is not
  handed -respawn, and +map, +exec and a netgame are the ZDoom family's
- Both kinds of DeHackEd patch now go behind one switch rather than one
  each, since a port reads the first it is given and stops looking

### Fixed

- On windows, window snapping now works.
- A DOS launch no longer loses what DOS cannot name. Anything longer
  than {8}.{3} (aaaaaaaa.bbb), and the game itself where the port has
  no -iwad, is copied into a .doswaddir folder in the data directory
  under a name that works, and that folder is mounted with the rest.
  A port that keeps wads of its own (Doom Legacy's doom3.wad) has them
  carried along, since it looks for those where it was told the game is
- Reduced the memory consumption of the launcher by quite a bit (still
  high because QML :/)

## 4.0 - 2026-09-04 - spacebub

### Changed

- Configuration is now stored as JSON (zdl.json) instead of INI
- The user config now lives in $XDG_CONFIG_HOME/qzdl (~/.config/qzdl)
  instead of the old "Vectec Software" directory. On Windows it stays
  in AppData
- A config from an older ZDL is still read from its previous location,
  migrated automatically on first run and left untouched. .zdl files
  keep their original INI format
- Each profile keeps its own file list and always keeps it, so the
  option to forget the file list on exit is gone
- The config is written a moment after anything changes it rather than
  only on the way out, and opening another one writes what the last
  still owed first, so a session that never gets to close cleanly
  loses nothing
- A .zdl now also carries the profile's name and whether it records
  output or shares the port's settings, in a section of its own that
  other Doom tools pass over.  [zdl.save] is unchanged
- The interface is rewritten in Qt Quick.
- Everything that used to open a dialog now happens over the window
  instead
- A file dialog now remembers where it last landed per kind of file,
  and several external files can be added in one go
- miniz is updated from 3.0.0 to 3.1.2, which fixes a central
  directory offset overflow and an infinite loop in the inflater,
  both on the path a PK3 is read through. It is now built without
  its compressor and zlib shim, since ZDL only ever reads

### Added

- Named launch profiles, selectable from the launch page
- Files and list entries that have been moved or deleted are marked
  as missing rather than failing at launch
- Renaming an IWAD or a source port carries every profile that named
  it along with it
- Each profile can launch the source port on a config file of its own,
  so its controls, video and sound settings are not shared with every
  other profile.  The files are kept in $XDG_DATA_HOME/qzdl
  (~/.local/share/qzdl) and %APPDATA%\qZDL, and a profile can be set
  to bypass its own and use the port's instead
- A source port can be marked as a DOS one, and is then launched
  inside DOSBox rather than run as it is.  The flag is set per
  port, either as it is added or when it is edited afterwards, and
  is shown against the port wherever it is picked and on the cards
  of the profiles that use it
- Where DOSBox itself lives is set once in Settings.  Left empty,
  whichever one the machine already has is used: the PATH is
  searched, and on Windows what is installed under Program Files
  as well
- Launching one mounts every directory the launch names as a drive
  of its own, the port's own being C:, and rewrites the paths it is
  handed to match.  Switches no DOS port has ever taken are left
  off, a command line longer than the 126 characters DOS allows is
  passed in a response file instead, and a name DOSBox would
  shorten to 8.3 is warned about before the port fails to open it
- Nothing that cannot reach a DOS port is offered for one: the
  multiplayer panel, the config file of its own, and the log of
  what it printed are all left out while a profile is on one
- The library opens on profiles or on games, whichever is set in
  Settings
- Settings can tell the user config to stand aside, so a config beside
  the executable is opened instead.  An older ZDL could set that with
  no way back
- Build with -DSANITIZE=ON for the address and undefined sanitizers

### Fixed

- The name an IWAD gives itself in its IWADINFO lump is now read.
- A quoted argument no longer has every backslash in it doubled,
  which reached the source port as a path only Windows' own
  collapsing of repeated separators made work

## 3-2.1 - 2023-02-23 - spacebub

### Added

- New dropdown for no, fast or respawning monsters

### Fixed

- Deathmatch launch command

## 3-2.0 - 2023-02-01 - spacebub

### Changed

- Migrate project to CMake
- Migrate project to Qt6
- Various code improvements/refactor

### Fixed

- Modern linux and windows builds
- Skill command duplication

### Added

- Unity wads for automatic detection

## 3-1.1 - 2019-05-02 - Lcferrum <lcferrum@yandex.com>

### Fixed

- "Extra..." and "Always add..." command line params are now correctly processed on Linux
- Fixed inability to type in file path in savegame selection combobox
- Fixed 'Add directory' dialog showing contents of last used dir instead of dir itself on Linux and post-XP Windows versions
- File filters now work correctly on Linux

### Changed

- Improved map scanning algorithm
- If error occurred during launch, 'Close on launch' checkbox is ignored
- Files passed on command line now replace current external file list
- IWADs can now be deselected in IWAD list for source port to use it's default IWAD
- Environment vars in "Extra..." and "Always add..." command line params will be expanded before being passed to source port binary
- Minor UI and UX improvements

### Added

- Added support for IWADINFO lumps for WAD identification purposes
- Folders are now also scanned for maps
- Backward compatibility with '-warp' parameter - useful for ports that doesn't support '+map'
- More file extensions are added to the file dialog filters and available file associations
- More known IWADs and source ports are added to auto detect algorithms

### Removed

- Removed PWADs from WAD detection algorithm

## 3-1.0 - 2019-02-05 - Lcferrum <lcferrum@yandex.com>

### Fixed

- File associations now work on Win 7+

### Changed

- New versioning scheme to differentiate this fork from original Qt ZDL
- UI design is now closer to original BioHazard's ZDL UI
- DOOMWADDIR is taken into account when using "add WAD" dialogs
- Last used directory is remembered separately for each of the "add file/WAD" dialogs
- Config files containing CCMDs (.cfg) are passed to source port using '+exec' option

### Added

- Automatic naming for added source ports and IWADs
- Drag & drop support for source ports and IWADs lists
- 'Add several files' button for source ports and IWADs lists
- 'Add directory' button for external files list
- Entries in external file list can be "excluded"/"included" with double click
- Server port, time limit and savegame multiplayer options
- Support for PK3 (ZIP) and UDMF (TEXTMAP) maps in map select drop-down list

## 3.2.2.3 - 2014-05-16 - ZDL Software Foundation

- Remember last directory used in the file pane

## 3.2.2.2 - 2012-08-02 - ZDL Software Foundation

- Change behaviour of issue #31, only drop file[0-9]+, changed the option to rememberFilelist
- Default to remembering file list
- Add new function to libzdl: deleteRegex(QString section, QString regex)
- Fixed buggle multiple-file-moving

## 3.2.2.1 - 2012-07-30 - ZDL Software Foundation

- Fix broken config file saving (#32)

## 3.2.2.0 - 2012-07-26 - ZDL Software Foundation

- Option to toggle saving/loading of the PWAD list (31)
- Move lastDir from zdl.save to zdl.general
- Ignore arguments starting with -
- Append .ini file when saving configuration if there is no extension
- ZDL now under the "ZDL Software Foundation"
- Rebrand more to ZDL instead of qZDL
- Specify the configuration backend of libzdl to sunrise
- Add (currently unused) options to libzdl to prevent writing and cloning and accessor APIs

## 3.2.1.1 - 2012-07-24 - ZDL Software Foundation

- Save the last directory used in the file open/save dialogs into zdl.save/lastDir (#20)

## 3.2.1.0 - 2012-07-18 - ZDL Software Foundation

- Fix auto-close not being loaded properly if 'show paths' was checked (#30)
- Enable multiple items to be moved at once in lists (#27)

## 3.2.0.2 - 2012-07-10 - ZDL Software Foundation

- Fix holding of wad files and not closing them (#23)
- Removed DMFlag picker (#26)
- Fix swapped paths in file list (#22)
- Fixed broken advanced multiplayer settings load (#25)

## 3.2.0.1 - 2012-06-27 - ZDL Software Foundation

- Fix the inability to save .ZDL files (issue #21)
- Fix using save dialog instead of open dialog for .ZDL file opening (issue #19)
- Fix bogus update notification after updating (issue #18)

## 3.2.0.0 - 2012-06-08 - ZDL Software Foundation

- Remove 'quote paths' option
- Add option to hide paths in lists
- Populate the maps combobox with map names from the wads
- Change internal branding to ZDL

## 3.0.5.9 - 2012-06-07 - ZDL Software Foundation

- Fix the multiplayer section configuration not loading (issue #17)
- Fix -join not working (issue #17)
- Fix host parameter not added to command line (issue #17)

## 3.0.5.8 - 2012-05-23 - ZDL Software Foundation

- Use native file dialogs instead of Qt
- Show a nice GUI for new versions which shows the changelog
- Check for updates at most once every 24h unless checked manually
- No longer beta

## 3.0.5.7 - 2012-04-27 - ZDL Software Foundation

- Actually fixed GHI #11
- Create the configuration folders if they don't exist
- Save and restore both window size and location

## 3.0.5.6 - 2012-04-22 - ZDL Software Foundation

- Fixed GHI #10: Multiplayer config isn't read on open
- Fixed GHI #11: Alwaysadd configuration option is not loaded

## 3.0.5.5b - 2012-04-19 - ZDL Software Foundation

- Fixed documentation
- Fixed bug in updater where no updates would ever be found

## 3.0.5.5 - 2012-04-18 - ZDL Software Foundation

- Fixed GHI #5: Autoclose doesn't work on Windows https://github.com/qbasicer/qzdl/issues/5
- Fixed GHI #6: Quote Files may have an issue https://github.com/qbasicer/qzdl/issues/6

## 3.0.5.4 - 2012-04-16 - ZDL Software Foundation

- First release
