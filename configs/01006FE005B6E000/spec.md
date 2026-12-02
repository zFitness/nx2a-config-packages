# Sky Force Reloaded (01006FE005B6E000) case file
(Chinese release name: 傲气雄鹰)

## Current state
The build now passes all 7 stages and produces the data pack at
`/data/user/0/com.nx.arm/files/ports/SkyForceReloaded-data` (36 files, 88 MB, stamped `v196608` / 1.1.1,
`built_from` the config, not a derived profile). The config
`01006FE005B6E000--upstream-pr385` holds: the re-based `unityfs.py` (2017.4 Shader + ComputeShader
layouts), the re-based `hle_oe.c` (old-SDK language code), the package's `hle_account.c`, and the
rewriter's `dm/games/01006FE005B6E000/patches.py` (the deferred-callback null-vtable cut, build ID
`f35d3df7cc780649936627e857327153`, 4 cuts). The module build-ID check now runs (the version is
registered) and passes.

The game has still never run on this phone. The crash fix (`patches.py`) is verified on the phone the
package came from; this phone's first launch is the player's own launch from the game page (stage 2).

The build ran under the game's imported build pack, not the stock tree:
`$NX2A_CONFIGS/01006FE005B6E000--upstream-pr385` (from upstream PR #385, base_code_version
`0.4.1@99c66f25`, plus the gamespec zip of 2026-12-02 08:28). Its five overlay files no longer
match the current engine tree.

## Lifecycle
Current stage: 2 (it runs correctly - waiting for the player's first launch)
- [x] stage 0 - assets and identification: dump found (base NSP + update `[UPD][v1.1.1] ... [v196608].nsp`), the config's profile tables present
- [x] stage 1 - it builds: build of 2026-12-02 11:39 passes 7/7 stages, `compiled 201 sources, 0 failed`, `3,062 shaders`, pack stamped `v196608` 1.1.1, no `[RED]` line
- [ ] stage 2 - it runs correctly: no run on this phone yet; the deferred-callback null-vtable cut is in the pack (`mods/main.cuts.tsv`, 4 cuts under `f35d3df7cc780649936627e857327153`), the crash it answers was verified on the phone the package came from - the player's first launch has to confirm it here
- [ ] stage 3 - performance and stability: nothing measured
- [ ] stage 4 - the player confirms it is playable: not reached
- [ ] stage 5 - it can go upstream: not reached

## Build problems
### 2026-12-02 the host stage does not compile: the imported pack's stale `gfx_vk_exec_state.inc`/`gfx_vk_exec_draws.inc` overlays replace the current engine's state shadow (status: fixed) [stage 1]

Verification (2026-12-02 11:39, `python3 -m porter.phone_cli port ... --config 01006FE005B6E000--upstream-pr385 --jobs 8`,
log `/data/user/0/com.nx.arm/files/tmp/port-sfr4.log`): all 7 stages pass - `extract v196608` (reused),
`rewrite` (main, subsdk0, sdk), `shader split: 3,062 shaders` (compute 12), `Vulkan shaders 3,062 of
3,062, 11 MB`, `host: compiled 201 sources, 0 failed` (`logs/android_host.log`), `data pack: 36 files,
0.1 GB`. No `[RED]` line and no `derived` line in the log; `mods/main.cuts.tsv` carries the 4 cuts
under `f35d3df7cc780649936627e857327153` and `mods/main.patched.bin` at `0x1deb740` reads
`40fdffb4 080040f9 08fdffb4 010540f9 20001fd6`; `nx2a-data.json` says `version v196608`, `display
1.1.1`, `built_from.kind config`. The build problem is closed by the build; stage 2 stays open for
the player's launch (see Lifecycle).
Config: `01006FE005B6E000--upstream-pr385`

Symptom: Pressing build on the game's page runs stages 1-5 cleanly (extract v196608 -> rewrite ->
shader split -> 3,062 shaders translated) and then stage 6/7 `host` dies after 79 s. Build
`fb46d2c0-9d32-480c-9186-41d1684125fe`, log `$NX2A_HOME/builds/fb46d2c0-.../log.txt`.

First error (log line 81, `android_host.log`):
```
gfx_vk_exec_pipelines.inc:64:50: error: use of undeclared identifier 'g_sync_pipe_span_ns'
static int sync_pipe_live(uint64_t now) { return g_sync_pipe_span_ns ? now - g_sync_pipe_t0 < ... }
```
The last lines of the log are the same family at `gfx_vk_exec_pipelines.inc:92, 97, 120`
(`g_sync_pipe_ns`, `g_sync_pipe_ns_used`, `g_sync_pipe_frame`), then
`fatal error: too many errors emitted`, `20 errors generated`,
`compiled 201 sources, 1 failed: android/gfx_vk_exec.c`, `[RED] build.py exit code 1`.

Cause: the compile that failed was a **config build**, not the stock tree. The staged copy in
`$TMPDIR/nx2a-cfgbuild-.../nx2a-build-.../` is the engine tree with the pack's `overlay/` laid over
it, and its `gfx_vk_exec_state.inc` is the pack's file, not the tree's: the compiler's own note
points at `gfx_vk_exec_state.inc:215: static int g_xs_vp, g_xs_vp_pass, g_xs_vp_draw;`, and
that line is in the overlay copy, while the current tree's `gfx_vk_exec_state.inc` has no
`g_xs_vp_pass` at all. The overlay's file is a pre-update generation of the engine:

| overlay file | overlay lines | current tree lines | lines only in the overlay |
|---|---|---|---|
| `nxnative/dm/android/gfx_vk_exec_state.inc` | 586 | 194 | 405 |
| `nxnative/dm/android/gfx_vk_exec_draws.inc` | 974 | 380 | 600 |
| `nxnative/dm/host/hle_oe.c` | 263 | 268 | 26 |
| `nxnative/dm/gfx/tools/unityfs.py` | 387 | 411 | 27 |
| `nxnative/dm/host/hle_account.c` | 115 | 113 | 4 |

The variable that is undeclared is declared in the **current tree's** `gfx_vk_exec_state.inc:97`
(`static uint64_t g_sync_pipe_ns, g_sync_pipe_ns_used, g_sync_pipe_frame, g_sync_pipe_span_ns, g_sync_pipe_t0;`)
and set from `DM_VK_SYNC_PIPE_MS` / `DM_VK_SYNC_PIPE_SPAN_MS` at line 189. The file that uses it
(`gfx_vk_exec_pipelines.inc`) is **not** in the pack's overlay, so it comes from the current tree,
which is newer than the pack's file: the pack's `gfx_vk_exec_state.inc` predates the sync-pipe
budget. A whole-file overlay of an older generation therefore removes the declarations the newer
includer needs.

`manifest.json` still claims `base_refs.state: "exact"` for those files, but the recorded digests
are those of the tree at ingestion time and no longer match it:

| file | manifest base_refs digest | current tree digest |
|---|---|---|
| `dm/android/gfx_vk_exec_state.inc` | 162ce9ba… | aa5b6da6… |
| `dm/android/gfx_vk_exec_draws.inc` | 89ca9d6b… | 850ceae9… |
| `dm/gfx/tools/unityfs.py` | 5b7cef0f… | 4308576b… |
| `dm/host/hle_oe.c` | ac2af8cf… | 8cf3a9a6… |
| `dm/host/hle_account.c` | 675fee91… | 675fee91… (unchanged) |

What each overlay file still earns its place with, measured against the current tree:

- `gfx_vk_exec_state.inc` / `gfx_vk_exec_draws.inc`: the only changes in them are the
  `DM_VK_X_WINPASS` instrument (`wp_on()` default OFF in the state shadow, and the guest's Y sign
  put back in the forced viewport). `grep -rl WINPASS` over the whole current `nxnative/dm` finds
  **nothing**: the current tree does not ship that instrument at all, so both changes are obsolete
  and the pack is carrying two full files for nothing.
- `hle_oe.c`: the pack adds the old-SDK language code table (`lang_old_code`, `DM_LANG_SDK4`) and
  `oe::GetDesiredLanguage` logging. The current tree has moved the other way: it now carries
  `DM_DISPLAY_SIZE` in `oe::GetDefaultDisplayResolution` (`hle_oe.c:136-161`), which the pack's
  copy does **not** have - so this overlay would also revert a feature the tree gained.
- `unityfs.py`: the pack adds `SHADER_2017_4` (`SHADER_2018_3` minus
  `; map<data:pair(string,PPtr<Texture>)>~ m_NonModifiableTextures`, line 205) plus the
  `KNOWN_TREES` row for type hash `266d53113fa30d2b858f2768f92eaa14`. The current tree's
  `KNOWN_TREES` has 2018.3, 2019.4, 2020.3, 2022.3 and 6000.0 but **not** 2017.4, so this change
  is still needed - the shader split of this game depends on it (the pack's own case document,
  `configs/01006FE005B6E000--upstream-pr385/spec.md:85-160`).
- `hle_account.c`: the pack removes the `h_acc_AcCtor` `HLE_FORCE` stub that upstream #385 says
  makes the game jump through NULL+8 at boot (`sig=11 addr=0x8`). The tree's file is byte-identical
  to the pack's base, so this overlay still applies cleanly and is still needed.

So: one root cause (a pack overlay of an older engine generation laid over a newer tree), one
first error, and one file of the five still correct as it stands.

Proposed fix: re-base the pack's overlay onto the current tree - drop the two obsolete `.inc`
overlays, and rebuild the `unityfs.py` and `hle_oe.c` overlays from the current tree with only
their still-needed hunk re-applied; keep `hle_account.c` untouched. All of it lands in the
config, never in the tool tree.

Evidence:
- `builds.py --errors`: failed build `fb46d2c0`, stage `host` (79 s); first error the
  `g_sync_pipe_span_ns` line above.
- `log.txt` (118 lines): stages 1-5 pass (`Vulkan shaders 3,062 of 3,062 shaders`), stage 6/7
  `host` prints the `android_host.log` tail with the 20 errors and `[RED] build.py exit code 1`.
- The compiler note `gfx_vk_exec_state.inc:215: 'g_xs_vp_pass' declared here` identifies the
  staged file as the overlay copy (the tree has no `g_xs_vp_pass`), i.e. a config build.
- Staged path `$TMPDIR/nx2a-cfgbuild-8rtemmiz/nx2a-build-plw0la4d/nxnative/...` = config build.
- The declared/used split above (`state.inc` overlay vs `pipelines.inc` from the tree) and the
  digest table show the version skew.
- `configs/01006FE005B6E000--upstream-pr385/manifest.json`: `base_code_version 0.4.1@99c66f25`,
  `updated_at 2026-12-02T08:28:58`, 13 files, `base_refs ... state: exact`.

Plan:
- [x] 1. Preserve the pack's own case document before anything rewrites it: copy `configs/01006FE005B6E000--upstream-pr385/spec.md` to `$NX2A_HOME/gamespec/01006FE005B6E000/pack-spec-imported.md` - verify: the copy exists and `wc -l` is over 600 (the picture, font and language rounds of 2026-11-25 are kept).
- [x] 2. Start the game's working config: `python3 $NX2A_REPO/tools/config_write.py start --game 01006FE005B6E000 --description "Sky Force Reloaded 1.1.1 builds again: the pack overlay is re-based on the current engine"` - verify: it prints `01006FE005B6E000--upstream-pr385` (reuse, not a new folder) and no `busy:`.
- [x] 3. Drop the two obsolete `.inc` overlays: remove `overlay/nxnative/dm/android/gfx_vk_exec_state.inc` and `overlay/nxnative/dm/android/gfx_vk_exec_draws.inc` from the config - verify: `find` shows neither file, and the build no longer stages a `state.inc` of 586 lines.
- [x] 4. Re-base `unityfs.py`: copy the current `$NX2A_REPO/nxnative/dm/gfx/tools/unityfs.py` into `overlay/nxnative/dm/gfx/tools/unityfs.py`, then re-apply only the pack's addition (the `SHADER_2017_4` line after `SHADER_2018_3` and the `('Shader', SHADER_2017_4)` row for `266d53113fa30d2b858f2768f92eaa14` in `KNOWN_TREES`) - verify: `python3 -m py_compile` is clean and a diff against the tree shows only those two added spots.
- [x] 5. Re-base `hle_oe.c`: copy the current `$NX2A_REPO/nxnative/dm/host/hle_oe.c` into `overlay/nxnative/dm/host/hle_oe.c`, then re-apply only the old-SDK language hunk (`lang_old_code` table, the `DM_SDK_OLD(...) && !DM_LANG_SDK4` branch in `oe::GetDesiredLanguage` and its once-per-run log line), leaving the tree's `DM_DISPLAY_SIZE` code in place - verify: the overlay holds both `DM_DISPLAY_SIZE` and `lang_old_code`, and a diff against the tree shows only the language hunk.
- [x] 6. Leave `overlay/nxnative/dm/host/hle_account.c` as it is - verify: `sha256sum` of the tree's file still equals the manifest's `base_refs` digest `675fee91…`, and the overlay contains no `AsyncContextC1Ev` `HLE_FORCE` row.
- [x] 7. Refresh the manifest: `python3 $NX2A_REPO/tools/config_write.py record --config 01006FE005B6E000--upstream-pr385` - verify: `manifest.json`'s `files` lists exactly the 3 remaining overlay files plus the 7 profile tables, and every `base_refs.state` reads `exact` against the current tree's digests.
- [x] 8. Rebuild with the config: `python3 -m porter.phone_cli port "<the game folder>" --config 01006FE005B6E000--upstream-pr385 --jobs 8` (or press build on the game's page) - verify: the host stage ends with `compiled <n> sources, 0 failed` and no `[RED]`, and the build reaches the APK stage instead of stopping at 6/7.
- [ ] 9. Install and launch once - NOT ATTEMPTED by this worker: the fix uid cannot start an activity (SecurityException, no adb). This is the player's own first launch from the game page; verify: `log.txt` reaches the first account `AsyncContext` and past it with no `sig=11 addr=0x8`, the shader split reports 3,062 shaders, and the game's text follows the app language.
- [x] 10. Land the reference fix package's rewriter cuts: `overlay/nxnative/dm/games/01006FE005B6E000/patches.py` (a new file - the rewriter globs `dm/games/*/patches.py`, it does not read the profile folder) - verify: `python3 -m py_compile` clean, and `mods/main.cuts.tsv` lists build ID `f35d3df7cc780649936627e857327153` with the 4 cuts.
- [x] 11. Replace `overlay/nxnative/dm/host/hle_account.c` with the package's version (AsyncContext C1 restored, `NintendoAccountAuthorizationRequestContext` C1/D1 left to the SDK) - verify: the overlay digest is `fd7a402d…` (the package's manifest) and the tree's baseline is still `675fee91…` (`exact`).
- [x] 12. Re-baseline the manifest on the current tree: `config_store.record_files(..., keep_base=False)` - verify: `unityfs.py` `exact` `4308576b…`, `hle_oe.c` `exact` `8cf3a9a6…`, `hle_account.c` `exact` `675fee91…`, `patches.py` `absent`; `config_store.drift()` empty.
- [x] 13. First rebuild (11:31) - verify: went further than before but the shader split printed `[RED] ... ComputeShader ... class 72 (type hash 20291e020d10074c35d8286f5191593f) has no type tree available` and only 3,050 shaders (compute 0): the re-base had dropped the pack's third `unityfs.py` addition.
- [x] 14. Re-apply the pack's `COMPUTE_2017_4` layout and its `KNOWN_TREES` row (`20291e020d10074c35d8286f5191593f`) - verify: `shader split: 3,062 shaders (compute 12, pixel 1451, vertex 1599)`, `compute shader answers 12 rows`, no `[RED]` in `logs/shader_split.log`.
- [x] 15. Register the version the folder actually uses (the player's request): one `build	v196608	1.1.1	…` row added beside the pack's `v1` row, and `shader_versions` moved to `v196608` (without it the porter still derives a profile for a missing shader version); the profile's `shader_map.tsv` and `shader_facts.tsv` refreshed from this phone's own split (they lacked the 12 compute rows, so the non-derived build refused them) - verify: no `[RED] ... is not a version game profile` line, no `derived game profile` line, the module build-ID check runs and passes, the pack is stamped `v196608` 1.1.1, and the cuts still land.

### The reference fix package (applied with the compile fix, 2026-12-02)

The player supplied `$NX2A_HOME/import/01006FE005B6E000-config.zip`, a config-style bundle (manifest +
`overlay/` + `profile/` + its own case document), not a gamespec package - both ingest paths refused
its layout. It is the **runtime** crash fix from another phone (verified there: 182.2 s, 10,500 frames,
0 crash lines), not this compile fault; `base_code_version 0.4.1`, `hle_account.c` baseline digest
`675fee91…` = this phone's tree, so it was built on this code version.

- `profile/01006FE005B6E000/patches.py` (in the package under `profile/`, but the rewriter loads
  `CUTS` only from `dm/tools/sdk_patches.py` and `dm/games/*/patches.py` in the tree -
  `DM_GAMES_DIR` is not globbed for patches) landed at
  `overlay/nxnative/dm/games/01006FE005B6E000/patches.py`. The folder has no `game.tsv`, and
  `dm/games/game.py find_dir` requires one, so it does not hijack the profile lookup (checked).
  Cuts: build ID `f35d3df7cc780649936627e857327153`, at `main+0x1deb740..0x1deb750` - the game's
  deferred-callback thunk checks the object for null but not its vtable (`SIGSEGV addr=0x8
  pc=main+0x1deb748`); the 4-word cut adds the missing vtable check and leaves the good path
  unchanged.
- `overlay/nxnative/dm/host/hle_account.c`: replaces this config's overlay of the same path (the old
  one had dropped the `AsyncContext` C1 takeover and taken over the polymorphic
  `NintendoAccountAuthorizationRequestContext` C1/D1; the package restores the first and drops the
  second, upstream #385's rule). The package's own case says this file was **not** the cause - it is
  kept as the verified hygiene variant.

The package's own case document is preserved at `$NX2A_HOME/gamespec/01006FE005B6E000/pack-spec-imported.md`
(727 lines), not copied over this file.

Note for the record: the first re-base dropped the pack's third `unityfs.py` addition
(`COMPUTE_2017_4`, type hash `20291e020d10074c35d8286f5191593f`); the shader split then refused 12
`ComputeShader` objects in `Data/Resources/unity default resources` (`[RED]` + 3,050 instead of 3,062
shaders). Plan item 14 re-applied it.

Version registration (the player's request of 2026-12-02, plan item 15): the folder's update NSP is
`[UPD][v1.1.1] ... [v196608].nsp`, so the porter's tag is `v196608`, while the profile registered the
same 1.1.1 build only as `v1` - hence `[RED] v196608 is not a version game profile ...` and a derived
profile, which also skipped the module build-ID check. The profile now carries both rows (same module
IDs: `main=f35d3df7…`, `subsdk0=73f98f5f…`, `sdk=d9554752…`) and `shader_versions v196608`, and its
`shader_map.tsv` / `shader_facts.tsv` were refreshed from this phone's split (they lacked the 12
compute rows, which the non-derived build checks byte for byte).

## The cancelled 1-second build (separate, not the cause)
Build `64190a78-89f2-4c83-aeb4-ec4401cce5eb` (11:06, 1 s) stopped at `survey: code modules` with
`已取消` (cancelled) - a player cancel of the survey, with no error line. It is a different run
from the 11:07 build: the survey said `no game profile for 01006FE005B6E000: surveying first`,
while the build that followed already had a profile (`game profile: 01006FE005B6E000 Sky Force
Reloaded (Android: playable, tested on v1 Xiaomi 14 ...)`), which came from the pack's
`profile/01006FE005B6E000/game.tsv`. The profile survey was therefore not needed and the game
went straight to the port. Separate cause, no fault of its own.

## Upstream search
- 2026-12-02 searched the knowledge base (`memory_search.py`: `undeclared identifier host build gfx_vk_exec`,
  `overlay base code version drift stale rebuild`, corpus doc/case/pr) and GitHub
  (`upstream_pr.py --query "undeclared identifier gfx_vk_exec compile" --game "Sky Force Reloaded"`):
  no PR or issue matches this signature - a stale pack overlay over a newer tree is a local
  condition, not an upstream defect. The upstream entry for this game is `shirai91/nx2android#385`
  "feat(profile): Sky Force Reloaded plays on Android", **closed, unmerged** - it is the source of
  this pack (the profile tables, the `SHADER_2017_4` layout and the `hle_account.c` boot fix), so
  there is no newer upstream version of the pack to import instead.
- 2026-12-02 (fix phase) the crash fix that came with the package is the upstream #385 rule itself
  ("do not take over a polymorphic constructor"): it needed no further upstream search, the package's
  own case verified it on its phone (0 crash lines, 182.2 s, 10,500 frames).

## Timeline
- 2026-12-02 11:07 build `fb46d2c0` failed at stage 6/7 `host` (79 s); log read, first error
  `gfx_vk_exec_pipelines.inc:64: use of undeclared identifier 'g_sync_pipe_span_ns'`.
- 2026-12-02 11:06 build `64190a78` cancelled during the profile survey (1 s) - separate, benign.
- 2026-12-02 (case opened) found the build was a config build under
  `01006FE005B6E000--upstream-pr385`; the compiler's own file/line note proves the staged
  `gfx_vk_exec_state.inc` is the pack's 586-line overlay, not the tree's 194-line file.
- 2026-12-02 compared every overlay file with the current tree: only `hle_account.c` is still
  aligned; the two `.inc` overlays carry nothing but the removed `DM_VK_X_WINPASS` instrument;
  `unityfs.py`'s 2017.4 layout and `hle_oe.c`'s old-SDK language code are still needed.
- 2026-12-02 searched the knowledge base and GitHub; the pack's upstream (#385) is closed, no
  newer version of it exists. Wrote the plan below - waiting for the player.
- 2026-12-02 11:13 fix phase started: pack case document preserved as `pack-spec-imported.md` (727
  lines); working config `01006FE005B6E000--upstream-pr385` reused (lock taken).
- 2026-12-02 11:20 the two obsolete `.inc` overlays removed (their only content was the
  `DM_VK_X_WINPASS` instrument, which the current tree does not ship); `unityfs.py` and `hle_oe.c`
  re-based on the current tree with only their still-needed hunks re-applied; the package's
  `patches.py` and `hle_account.c` landed in the config.
- 2026-12-02 11:25 manifest re-baselined on the current tree (`drift()` empty); first rebuild passed
  the host stage (`compiled 201 sources, 0 failed`) and produced a pack, but the shader split reported
  `[RED] ... ComputeShader ... has no type tree available` and 3,050 shaders: the re-base had dropped
  the pack's `COMPUTE_2017_4` layout.
- 2026-12-02 11:31 `COMPUTE_2017_4` re-applied: 3,062 shaders (compute 12) again; pack produced, the
  cut landed. Only notice left: `[RED] v196608 is not a version game profile ... registers (v1
  1.1.1)` - the profile's version tag, pre-existing.
- 2026-12-02 11:36 the player asked to register the version the folder uses. Added the `v196608`
  build row; the porter then refused the profile's `shader_map.tsv`/`shader_facts.tsv` (they lacked
  the 12 compute rows), so they were refreshed from this phone's split together with
  `shader_versions v196608`.
- 2026-12-02 11:39 final rebuild: 7/7 stages, no `[RED]`, no derived profile, module build-ID check
  passes, 3,062 shaders, `compiled 201 sources, 0 failed`, pack stamped `v196608` 1.1.1, 4 cuts under
  `f35d3df7…`. Build problem closed; stage 2 waits for the player's launch.

## Case index row
```json
{"number": "case-01006FE005B6E000-overlay-rebase-and-null-vtable-cut", "title": "fix(build): re-base an imported pack's overlay on the current engine and land its rewriter cut", "symptom": "build", "game": "Sky Force Reloaded", "ids": "01006FE005B6E000", "files": ["nxnative/dm/gfx/tools/unityfs.py", "nxnative/dm/host/hle_oe.c", "nxnative/dm/host/hle_account.c", "nxnative/dm/games/01006FE005B6E000/patches.py", "profile/01006FE005B6E000/game.tsv", "profile/01006FE005B6E000/shader_map.tsv", "profile/01006FE005B6E000/shader_facts.tsv"], "summary": "A pack's full-file overlays of an older engine generation removed declarations the newer tree's includer needed (host stage: undeclared g_sync_pipe_span_ns) and its profile registered the update as v1 where the folder says v196608; re-basing the two still-needed overlays on the current tree, dropping the two obsolete .inc ones, landing the pack's rewriter cuts at dm/games/<id>/patches.py and refreshing the shader tables gave a clean 7/7 build with 201 sources compiled, 3,062 shaders and the null-vtable cut in the pack."}
```
