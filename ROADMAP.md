# Magic Plus roadmap

## 0.2.0 preview · Original KingdomAPI v2

- [x] Replace the Steam address map, VM traps and XInput polling with non-rerouting imports. Use priority 1 and a distinct binary label.
- [x] Log field transitions and inspect six stock command slots with YS::MAGIC::GetCommand.
- [x] Display the independent Magic II catalog, costs and timing in the optional information window.
- [x] Test plugin load, missing bindings, input edges, blocked frames and room changes with a test host. Compare requested export names with the pinned upstream DLL in Windows CI.
- [ ] Verify on KH2FM. Check logged room numbers, menu and event gates, stock IDs before and after browsing, Western text, Drive Forms, death and resume.
- [ ] Verify coexistence with Survivors and test Panacea under ARM64 Proton.

## Variant B · Casting

- [x] Keep the separate six-spell catalog, targeting patterns, cooldowns and cost checks in combat.hpp. The offline tests exercise these mechanics.
- [ ] Identify a supported command dispatch and target path. Inspect YS::PLAYER::_OVR_exec_command_player and the original spell scripts before considering a reroute. A command lookup alone cannot cast a spell.
- [ ] Prototype one Ice Lance with a verified API or game-script path. Prove one MP debit on success, zero on failure, target validity, damage and cleanup over 100 casts.
- [ ] Connect the other five spells. Test immunity, cancellation and all six original spells.
- [ ] Integrate with native command navigation and shortcuts, resolve input conflicts, then add unlocks, distinct effects and motions.

## References

The previous 0.1.0 Steam adapter was unverified in-game. Its raw calls are retired in this preview. Follow the [Windows checks](https://github.com/BeZide93/kh2-magic-plus/actions/workflows/build.yml) and [host source](https://github.com/TopazTK/KingdomAPI/tree/2215153e9cc47ec079c0bba9efc508abb26da9bb/include/kingdom2). The [spell scripts](https://github.com/thundrio-kh/kh2-ai-decomp/tree/b89a02966494aab1b5feeb80a75e503fd6d80e93/bdscript/magic) supply candidate attack parameters only. Keep the shared combat and import helpers aligned with [Survivors](https://github.com/BeZide93/kingdom-hearts-survivors).
