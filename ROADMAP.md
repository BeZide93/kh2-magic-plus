# Magic Plus roadmap

Status for 0.1.0. Checked boxes describe code or offline tests. In-game verification has its own entries.

## Phase 1 — Host and diagnosis

- [x] KingdomAPI game 2 / version 2 exports, Windows build, profile checks and diagnostic log
- [ ] Verify actual Steam startup, room changes, pause, death and resume
- [ ] Verify ARM64 Proton with Panacea and existing Lua bindings

## Phases 2 and 5 — Variant B

- [x] Independent catalog, six targeting patterns, separate cooldowns, live MP check and charge
- [x] Magic II selection in the native information bar and gamepad controls
- [x] Steam VM adapter for attack creation, targeted strike and destruction
- [x] Offline coverage for target geometry, cost, cooldown, cancellation of failed starts and all six patterns
- [ ] Prove actual damage and exactly one MP charge per cast. Compare all six stock spells before and after
- [ ] Verify Drive Forms, hit immunity and repeated casts. Check whether attack resources are freed after 100 casts
- [ ] Integrate with native command cursor and block conflicting game input
- [ ] Add distinct PAX, casting motions, unlock progression and shortcut assignment

## Shared combat code

[Survivors](https://github.com/BeZide93/kingdom-hearts-survivors) uses the same source snapshot. Keep combat.hpp and steam.hpp in sync when changing the adapter. Both plugins build independently.

## Evidence and assumptions

- [KingdomAPI loader](https://github.com/TopazTK/KingdomAPI/blob/mother/main.cpp) and [Magic interface](https://github.com/TopazTK/KingdomAPI/blob/mother/include/kingdom2/yasui/libys/magic.h)
- [OpenKH battle data](https://openkh.dev/kh2/file/type/00battle.html) and [BDX references](https://github.com/thundrio-kh/kh2-ai-decomp/tree/b89a02966494aab1b5feeb80a75e503fd6d80e93/bdscript/magic). Attack parameter candidates 248, 249 and 502 come from spell scripts.
- [Steam actor layout](https://github.com/TCM-Murray/Kingdom-Hearts-II-Coop-Multiplayer/blob/0bac33afbd8cc2c9d76750a102a52ab0cf9847fb/src/dll/game.hpp) and [VM conventions](https://github.com/TCM-Murray/Kingdom-Hearts-II-Coop-Multiplayer/blob/0bac33afbd8cc2c9d76750a102a52ab0cf9847fb/src/dll/world_census.cpp). The plugin assumes these offsets match the game loaded by KingdomAPI. Signature checks reject known mismatches, but cannot prove compatibility. No PS2 address is used.

## Verification history

- [x] 2026-12-24 · [Windows x64 build and DLL load test](https://github.com/BeZide93/kh2-magic-plus/actions/runs/51591609440). [Upstream host build](https://github.com/BeZide93/kh2-magic-plus/actions/runs/51592333355) also passed. The host has not been started inside KH2.
- [x] Added a Windows memory fixture for actor handles, field and menu gates, invalid lists and compare-and-swap MP debit. See [CI](https://github.com/BeZide93/kh2-magic-plus/actions/workflows/build.yml) for the latest results.
