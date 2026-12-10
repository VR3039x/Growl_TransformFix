# Third-party notices

This repository contains original source only. Nothing below is redistributed here: no Skyrim
data, no Growl assets, no SKSE binaries, no CommonLibSSE-NG source. Builds require the user to
obtain each component from its own source.

## CommonLibSSE-NG

- Source: `https://github.com/alandtse/CommonLibSSE-NG`, branch `ng`, tag `v16.12.0`
- Licence: GPL-3.0-or-later, with the Modding Exception and the GPL-3.0 Linking Exception.
  See `COPYING.txt` and `EXCEPTIONS.md` in that repository.
- Not vendored here. The README explains where to put it and which revision to use.

That licence decides this repository's licence. Upstream states it directly: a plugin that
statically links CommonLibSSE NG forms a combined work with it and must itself be licensed
under GPL-3.0-or-later or a GPL-compatible licence. This project therefore ships under
GPL-3.0-or-later. See `LICENSE`.

## SKSE, Skyrim Script Extender

- Source: `https://skse.silverlock.org/`, by Ian Patterson, Stephen Abel and Paul Connelly.
- Not redistributed. Required at runtime, and its headers are reached through CommonLibSSE-NG.

## Address Library for SKSE Plugins

- Source: `https://www.nexusmods.com/skyrimspecialedition/mods/32444`, by meh321.
- Not redistributed. Required at runtime for the game version in use.

## Growl - Werebeasts of Skyrim

- Source: `https://www.nexusmods.com/skyrimspecialedition/mods/31245`, by Enai Siaion.
- Not redistributed. This plugin reads one of Growl's records at runtime and, behind a switch
  that is off by default, changes a condition operator in memory for the current session. It
  writes nothing to Growl's plugin and ships none of Growl's files.

## Build tooling

vcpkg ports `spdlog`, `directxtk` and `rapidcsv` are fetched at configure time by the user, not
committed. Each carries its own licence in its own repository.