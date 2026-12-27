# Building and testing the game front ends

The `games` branch hosts the shared runtime used by the static recompilation
ports. The [upstream guide](building.md) covers the emulator. Start from
the game repository for a single-game build. Each game pins this fork at
`third_party/vita3k` and the kit at `third_party/recomp`. Changing a
standalone clone leaves those pins unchanged.

| Game project | Profile and build target |
| --- | --- |
| Soul Sacrifice Delta | [ss-delta](vita3k/games/ss-delta) |
| Utakata | [shinobido2](vita3k/games/shinobido2) |
| Re:NOVA | [re-nova](vita3k/games/re-nova) |
| Vekta Mercenary | [vekta-mercenary](vita3k/games/vekta-mercenary) |

## Windows example

From a fresh Soul Sacrifice Delta checkout, initialize nested dependencies
and build the game without the Qt interface.

```powershell
git submodule update --init --recursive
python -I third_party/recomp/tools/build-vita3k.py --project . --games-only --runtime-tests --target ss-delta
```

Substitute the target from the table for another game. Older kits may lack
`--runtime-tests`. Omit that option if the pinned kit predates the tests. The Windows host
build goes under `build/vita3k-games/bin/RelWithDebInfo`. Follow the game
README to generate native modules from your own inputs. Keep dumps,
generated code, firmware, saves and local paths out of commits.

## Shared runtime changes

Keep common behavior in [game-frontend](vita3k/game-frontend) and title
hooks in the corresponding profile. Review all four profiles when adding
a shared capability. Prefer opt-out defaults and check the
[profile parity test](vita3k/util/tests/profile_parity_tests.cpp). In a
test-enabled build, build the test executable before selecting it in CTest.

```powershell
cmake --build build/vita3k-games --config RelWithDebInfo --target profile_parity_tests
ctest --test-dir build/vita3k-games -C RelWithDebInfo -R '^profile_parity$' --no-tests=error --output-on-failure
```

Parity checks configuration. Run the affected games separately with
isolated test saves to verify behavior. Use a layer prefix such as
`game-frontend:` for shared work or the game name for title-specific work.
The [sync workflow](.github/workflows/sync-submodules.yml) covers ss-delta,
utakata and Re:NOVA. Review the proposed Git pointers in each parent and
check Vekta separately. A parent needs its runtime commit available before
other users can initialize that submodule.
