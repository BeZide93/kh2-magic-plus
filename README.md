# KH2 Magic Plus

Experimental KingdomAPI v2 plugin for KH2FM on Windows x64, Steam profile only. Uses its own spell registry, menu state, cooldowns and hit scheduling. The six native spell slots are untouched. This preview uses the INFORMATION bar for Magic II. It does not yet add a tab inside the stock command list.

## Installation and first test

1. Install [KingdomAPI](https://github.com/TopazTK/KingdomAPI) as the host in the OpenKH mod root's `dll` directory. This repository does not distribute the host or game files.
2. Extract the [Windows build artifact](../../actions) into that mod root. Check that `dll/kingdomapi/MagicPlus.dll` and `MagicPlus.ini` are together. Configuration is read once on launch. Back up your INI before updating.
3. Start with `EnableGameplay=0`. Use a separate test save, enter a normal field battle and press F6. Inspect `dll/kingdomapi/MagicPlus.log`. A supported session reports a matched profile, state 3, plausible MP and at least one foe in battle. No log usually means the host did not load the DLL or the folder is unwritable. Stop if the profile or scene checks fail.
4. Only after a clean diagnostic, set `EnableGameplay=1` and restart. Try Ice Lance on one normal foe, inspect the ATKP line and compare the MP change. Do not save during testing. The code calls experimental native functions and can crash. Switch back to 0 or remove the plugin to disable.
5. For Proton, use the same Windows x64 DLL inside the prefix. ARM translation, Steam Deck and other mods have not been tested.

| Action | Keyboard | XInput controller 1 |
|---|---|---|
| Open or close Magic II | F6 | Hold L3 and tap Up |
| Previous or next | Left or Right | Hold L3 and tap Left or Right |
| Cast | Enter | Hold L3 and tap Down |
| Cancel | Esc | Hold L3 and tap B |

These inputs are observed, not consumed. Native bindings can also fire. The menu closes on pause. Costs leave at least 1 MP to avoid interfering with MP Charge.

| Spell | MP | Cooldown | Targeting |
|---|---:|---:|---|
| Chain Lightning | 16 | 2 s | Up to four distinct nearby enemies in sequence |
| Firestorm | 22 | 4 s | Five pulses around the player, up to four targets per pulse |
| Ice Lance | 12 | 1.5 s | Up to five targets along the nearest enemy's direction |
| Frost Nova | 18 | 2.4 s | Up to eight enemies near the player |
| Flare | 26 | 3.5 s | Delayed blast at the first target's starting position |
| Thunder Rain | 28 | 4.5 s | Six nearest-target pulses |

The spells select targets geometrically and use existing attack parameters. No line-of-sight test, unique spell animations or custom PAX files yet. A strike request does not guarantee damage. Compare HP before and after against the actual game. A value of -1 means the actor was no longer readable as a live target.

## Development

MSVC x64 and CMake 3.20+. See [CI](.github/workflows/build.yml) for exact commands. Portable tests can run with `g++ -std=c++20 tests/test.cpp -o test && ./test`. The loader smoke test runs in a foreign executable and must stay inert. No external runtime library besides Windows and the host.

See [ROADMAP.md](ROADMAP.md) for milestones and evidence.

## Optional host build

The [separate host workflow](../../actions/workflows/host.yml) builds upstream KingdomAPI commit [2215153](https://github.com/TopazTK/KingdomAPI/tree/2215153e9cc47ec079c0bba9efc508abb26da9bb) with MSVC v143. Both plugins share one host at `dll/KingdomAPI.dll`. The archive contains its source and license. Use only one host. The upstream host itself patches menus, file handling and save checks at startup, even when both plugins are in diagnostic mode. Keep a backup and test the host in isolation first.
