# KH2 Magic Plus

KingdomAPI v2 migration preview for KH2FM on Windows x64. Variant B keeps the six extra spells in an independent Magic II catalog. This build can inspect the original command IDs and display the catalog. Casting, live MP costs, damage and shortcuts are still pending.

## First test

1. Use the original [KingdomAPI](https://github.com/TopazTK/KingdomAPI/tree/2215153e9cc47ec079c0bba9efc508abb26da9bb) in the active OpenKH mod root at `dll/KingdomAPI.dll`. Close KH2 and back up your previous plugin and INI outside the plugin directory.
2. Extract the MagicPlus-KAPI-preview-x64 artifact into that root. Keep exactly one copy of `dll/kingdomapi/MagicPlus.dll` with `MagicPlus.ini` beside it. Leave `Preview=0` for the first run. The old EnableGameplay key is ignored.
3. Enter a field with Sora on a test save. Hold L3 and tap D-pad Up once. Inspect `dll/kingdomapi/MagicPlus.log` for the latest session, eight symbol results, `mode=diagnostic`, the world and room, then six stock command IDs. An ID can be zero. Confirm the results against your spell unlocks.
4. Open and close a menu and change rooms. Check the log for blocked state and room changes. If a symbol is missing, a fault appears or field state looks wrong, stop here and keep the log. If no log appears, check the active mod path, folder permissions and that the host loaded the plugin.
5. For the information bar preview, set `Preview=1` under `[Mod]` and restart. Hold L3 and tap Up to open or close, Left or Right to browse and Down to inspect the planned pulse or target limit and cooldown. A room or player change resets the selection. Compare the stock command IDs before and after browsing.

The preview uses the game's pad state and Western message encoding. It does not consume controller input, so normal game actions can also fire. There are no F-key or XInput shortcuts. Set Preview back to 0 and restart for diagnostics, or remove the plugin DLL to unload it on next launch.

## Runtime and tests

The plugin links symbols through the [KingdomAPI non-rerouting interface](https://codeberg.org/TopazTK/KingdomAPI/wiki/Getting-Started) during initialization. There is no Steam address fallback. Missing core imports leave the callback inactive. A missing information window only disables the preview. Initialization keeps the module loaded because the pinned host can retain callbacks after unloading a rejected binary.

Use MSVC x64 and CMake 3.20+ with C++20. Run these commands from the repository root.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --verbose
cmake --install build --config Release --prefix out
```

Only install from `out/`. The build directory contains a test double named KingdomAPI.dll that must never go into the game. CI builds the pinned upstream separately and checks its export table without executing its initialization code. For that check locally, add `-DKAPI_REFERENCE=C:/path/to/KingdomAPI.dll` while configuring. Other compilers build the portable mechanics tests only.

See [ROADMAP.md](ROADMAP.md) for what still needs testing inside KH2, including Proton.
