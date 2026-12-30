<p align="center">
  <a href="https://zdl4.com">
    <picture>
      <source media="(prefers-color-scheme: dark)" srcset="assets/logo-dark.svg">
      <img src="assets/logo-light.svg" alt="ZDL4" width="360">
    </picture>
  </a>
</p>

<p align="center">A launcher for Doom engine source ports.</p>

<p align="center">
  <a href="https://zdl4.com">Website</a> · <a href="https://github.com/spacebub/qzdl/releases/latest">Download</a> · <a href="CHANGELOG.md">Changelog</a>
</p>

<p align="center">
  <a href="https://github.com/spacebub/qzdl/actions/workflows/ci.yml"><img src="https://github.com/spacebub/qzdl/actions/workflows/ci.yml/badge.svg?branch=master" alt="Tests"></a>
  <a href="https://github.com/spacebub/qzdl/actions/workflows/release.yml"><img src="https://github.com/spacebub/qzdl/actions/workflows/release.yml/badge.svg" alt="Release"></a>
  <a href="https://github.com/spacebub/qzdl/releases/latest"><img src="https://img.shields.io/github/v/release/spacebub/qzdl" alt="GitHub release"></a>
  <a href="https://github.com/microsoft/winget-pkgs/tree/master/manifests/s/spacebub/qzdl"><img src="https://img.shields.io/winget/v/spacebub.qzdl" alt="winget"></a>
</p>

<p align="center">
  <img src="assets/screenshots/library-groups.webp" alt="The library with profiles in groups, in the dark and the light theme">
</p>

Pick a source port, a game, your mods, the map and the skill, and ZDL4 saves it all as a profile. After that, it is one click to play. The [features page](https://zdl4.com/features) shows everything it can do.

## Install

Grab the build for your system from the [releases page](https://github.com/spacebub/qzdl/releases/latest), or on Windows:

```
winget install spacebub.qzdl
```

ZDL4 is only the launcher. The game data (IWADs/IPK3s) is yours to get separately. ZDL4 can download many of the source ports for you.

## Quick start

1. Open **Engines** and add the source ports you have, or fetch one under **Get more**. Games go on the games shelf in the library.
2. On the library, press **New profile**, or click a game to play it as it is.
3. Pick a port and a game, add PWADs or patches under **Add-ons**, and press **Launch**.

## Custom launch commands

The profile page builds the command line. To write it yourself, turn on **Override** in the **Command line** tab. The field starts with the command ZDL4 would run, so you edit a line rather than start from blank. These words stand for what the page already knows:

| Word            | Stands for                                             |
|-----------------|--------------------------------------------------------|
| `{source_port}` | the source port this profile is set to                 |
| `{game}`        | the game this profile is set to                        |
| `{addon_n}`     | an add-on from the list, `{addon_1}` up to `{addon_n}` |
| `{profile}`     | the profile folder, which holds the four below         |
| `{cfgdir}`      | the port config written for this profile               |
| `{extracfg}`    | a vanilla port's second config, `-extra` on the name   |
| `{savedir}`     | the saves folder, `{profile}/saves`                    |
| `{replaydir}`   | the replays folder, `{profile}/replays`                |
| `{savefile}`    | the save this profile is set to load                   |

A word with nothing to fill it, such as `{addon_3}` on a profile with two add-ons, is flagged under the field, and the profile will not launch until it is fixed. Everything else is passed on as typed.

## Settings and files

Settings are in `~/.config/qzdl` on Linux and `%APPDATA%\qZDL` on Windows. The website lists [the other folders](https://zdl4.com/features#files). For a portable setup, turn on portable mode in Settings, and everything is kept next to the executable.

## Building

See [COMPILE.md](COMPILE.md).

## License

Copyright (c) 2023-2026 spacebub  
Copyright (c) 2018-2019 Lcferrum  
Copyright (c) 2004-2012 ZDL Software Foundation  

GNU General Public License, version 3. See [LICENSE](LICENSE).

Uses the SDL, Blend2D, miniz, stb, md5, sha256 and yyjson libraries. See [AUTHORS](AUTHORS.md).
