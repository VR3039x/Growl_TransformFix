# Growl_transformFix

A vampire cannot use Growl's Beast Form. This plugin makes that possible, and logs exactly why
it failed when it fails.

## The problem

Growl ships a werewolf overhaul that reuses the vanilla Beast Form power. If the player is a
Volkihar vampire, or in Vampire Lord form, pressing Beast Form plays the activation sound and
then nothing happens. No animation, no message, no error. It is a silent no-op.

## The cause, from the files

Growl **overrides** the vanilla magic effect that performs the transformation, and adds five
conditions to it. Vanilla has none of them.

| # | Condition | Blocks |
|---|---|---|
| 1 | `GetIsRace(DLC1VampireBeastRace) == 0` | anyone in Vampire Lord form |
| 2 | `HasMagicEffect(self) == 0` | re-entry |
| 3 | `HasKeyword(Vampire) == 0` | **any vampire** |
| 4 | `HasMagicEffect(BeastFormCooldown) != 0` | missing beast-blood passives |
| 5 | `HasSpell(BeastForm) != 0` | not having the power |

Evidence, in order of strength:

1. `Skyrim.esm` record `0x00092C45` is `WerewolfChangeEffect` and carries **zero** `CTDA`
   records. Growl's ESP carries the same FormID, renamed `HRI_Lycan_Effect_BeastForm`, with
   five. Growl added them.
2. `0x0200283A` is the `RACE` record `DLC1VampireBeastRace` in `Dawnguard.esm`.
3. `0x000A82BB` is the keyword Growl's own VMAD calls `VampireKeyword`.
4. A magic effect whose conditions fail is discarded without a message. That matches the
   reported symptom exactly: sound, then nothing.

This is Growl's design, not a bug. Vanilla also treats vampirism and lycanthropy as mutually
exclusive, and Dawnguard's own `dlc1vampireturnscript` calls `C00.CurePlayer()` on you when you
are bitten.

## What the plugin does

The first release is deliberately small.

- **Audit, always on.** Every time the power is cast it evaluates all five conditions one by one
  and logs pass or fail with names, alongside race, base race, Vampire Lord state, the Vampire
  keyword, and whether Race Compatibility is loaded. One line, one press, no more guessing.
- **Gate, off by default.** One switch, `bAllowVampireTransform`. When on, it rewrites one opCode
  byte on gates 1 and 3 so they can no longer fail. `kEqualTo` becomes `kGreaterThanOrEqualTo`,
  and `>= 0` is true for any boolean result. That is the whole fix.
- **Stuck shift-back breaker, later.** Separate problem: Growl's shift-back spins on an animation
  graph variable that an interrupted clip can leave stuck. Tracked, not solved yet.

It edits a record in memory at load. It writes no ESP, keeps no state in your save, installs no
hooks, and patches no code bytes. Set the switch back to `0` and Growl behaves exactly as before.

## What it does not do

It does not let you be a vampire and a werewolf at the same time in some clever balanced way.
Growl's script has a `VampireCure` property and a function called `GibBeastbloodPlz`, so the
intended path is cure then re-acquire. This plugin just removes the silent wall and lets you
decide. Curing automatically is a switch, and it is off.

## Install

Drop `SKSE/Plugins/Growl_transformFix.dll` and `Growl_transformFix.ini` into a mod folder. No
plugin file, so nothing enters the load order. Needs SKSE and Address Library for your runtime.

The log is written to `Documents\My Games\Skyrim Special Edition\SKSE\Growl_transformFix.log`.
`check-log.ps1` reads it and prints only the useful lines.

## Building

CommonLibSSE-NG is not vendored in this repository. Put it at `lib/commonlibsse-ng` (branch
`ng`, tag `v16.12.0`), then run `build-se.ps1` with `VCPKG_ROOT` set. The build writes
`dist/Growl_transformFix.dll`. `deploy.ps1` copies it to a mod folder given by `-Target`, a
`deploy.local.ps1` beside the script, or the `GROWLFIX_DEPLOY_TARGET` environment variable.

## Status

Phase 0: the audit is complete, and the gate exists but defaults off. Verified so far: it
compiles, it links, and the deployed binary matches the build. Not yet verified in game.

Read the log after the first press. The audit names which condition blocked the transform, and
that answer decides whether the next step is anything at all.

## Licence

GPL-3.0-or-later. This plugin links CommonLibSSE-NG statically, and upstream states that a plugin
which does so forms a combined work and must itself be GPL-3.0-or-later or GPL-compatible. See
`LICENSE` and `THIRD-PARTY-NOTICES.md`.

Nothing third-party is redistributed here: no Skyrim data, no Growl assets, no SKSE binaries, no
CommonLibSSE-NG source.