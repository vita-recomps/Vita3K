# Vita3K games branch

Read the project guide below. If present, also read `AGENTS.local.md`,
`.agents/memory/MEMORY.md` and relevant linked topics before using local
fixtures. Keep durable machine and workflow changes in those private notes.

@AGENTS.local.md

Start with [GAMES.md](GAMES.md) for the target matrix and Windows build
commands. This fork integrates the game front ends on `games`. Use the
[emulator build guide](building.md) for upstream emulator work.

## Where changes belong

- Put shared UI, input and settings in [game-frontend](vita3k/game-frontend).
  Review [Profile](vita3k/game-frontend/profile.h) and all four
  [game profiles](vita3k/games) before changing defaults. Prefer opt-out
  defaults for shared features. Keep title hooks and regional behavior
  inside the relevant game directory.
- Keep general fixes in their owning runtime subsystem. For a renderer
  workaround, characterize the affected backend, GPU, cache state and title.
  Scope exceptions narrowly and document why a general fix cannot work.
- For upstream or Plus backports, check whether an equivalent fix already
  exists. Record the source commit and attribution, preserve licence notices,
  and review differences in fork behavior. Avoid unrelated formatting churn.
- Keep [aot_abi.h](vita3k/cpu/include/cpu/aot_abi.h) in sync with the kit's
  `recomp/runtime/aot_abi.h`. Bump `AOT_ABI_VERSION` in both for interface
  changes and rebuild the runtime and generated modules together.
- Prefix shared commits by layer, for example `game-frontend:` or `Vulkan:`.
  Use `ss-delta:`, `shinobido2:`, `re-nova:` or `vekta-mercenary:` for
  title-specific changes so fleet reports can classify them.

## Validation

1. Build the changed targets against the intended source. A game checkout
   normally compiles its own `third_party/vita3k`. Use an isolated checkout
   for a candidate commit when the user's submodule has local changes.
2. Enable `VITA3K_RUNTIME_TESTS` and build the relevant test targets.
   Follow [GAMES.md](GAMES.md#shared-runtime-changes) for `profile_parity`.
   Inspect [CTest registrations](vita3k/util/tests/CMakeLists.txt) for
   related cases such as `menu_i18n`, `frame_pacing` and `quick_exit`.
   Treat a filter that matched no tests as a coverage gap.
3. For shared behavior, check sibling builds and run affected scenarios
   separately. Compare the same scene before and after renderer changes,
   including cold and warm caches where relevant. Check the affected
   desktop or Android backend. Record missing hardware or fixture coverage.
4. Distinguish native execution from JIT fallback in runtime logs. Keep
   experimental overrides and shader caches isolated from normal play.

## Commits and integration

- Inspect the working tree, index, active branch and remotes first. Preserve
  unrelated work. Review each staged diff and make focused local commits.
- Keep game data, firmware, licences, generated game code, saves, captures,
  logs, signing material, private notes and machine paths out of Git.
  Use isolated copies of saves for tests. Keep installer output private.
- Use the configured noreply identity. Check the outgoing range with the
  kit's `tools/leak-scan.py check <base>..HEAD` from the repository being
  scanned. Keep the pre-push hook enabled. Push only with explicit approval
  to the intended remote and branch. Never force-push shared branches.
- Games pin this repository independently. Verify the exact revision under
  test. Publish authorized shared commits before proposing parent pin
  updates. Keep parent edits, tags and releases within the requested scope.
- The [sync workflow](.github/workflows/sync-submodules.yml) can propose
  changes for ss-delta, utakata and Re:NOVA. Check Vekta separately. Inspect
  the resulting game branch, gitlink diff and checks before merging. Preserve
  game-specific commits when shared and game histories diverge.
- Report the tested revisions, platforms and remaining gaps. For docs-only
  changes, check links, commands against their implementations and
  `git diff --cached --check`. No gameplay run is needed for prose alone.
