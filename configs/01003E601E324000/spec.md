# DRAGON QUEST III HD-2D Remake (01003E601E324000) case file

## Current state

The port **builds** (phase DONE, 2937 s, exit code 0) and the pack is complete, but the game **dies about one
second into its own startup**, three runs in a row: host boots → modules relocated → `nnosInitialize` →
`nninitStartup` → the SDK refuses Unreal's engine region → the game calls `nn::diag abort` → `FATAL game aborted`
→ SIGABRT → Android sees exit code 1 ("闪退"). No logo, no movie, no title screen; the run never reaches NVN or
Vulkan. Track: runtime (crash at startup), not build.

Investigated: 2026-11-26.

## Build problems

None. The last build is `builds/a6c1e6e1-0d3a-4d67-8600-b8e4d4435f3e`: `"phase":"DONE"`, 2937 s, log ends with the
host compiled and linked, `port_exit.txt` = `port: exit code 0`. The data pack holds all 6 stages' artefacts
(extract, aoc, patched_v262144, shaders.dmsv 1.11 GB, profile/, font/).

## Runtime problems

### 2026-11-26 Babylon: nninitStartup aborts on Unreal's engine region (status: not fixed)

**Symptom.** The process exits within about a second of the surface being created, three times (events.jsonl,
`process exited abnormally (1)` at ts 1795713672658 / 1795713755950 / 1795713763188). The screen shows nothing.
`log.txt` and `log.prev.txt` are byte-identical in the failing part (same request, same result, same abort), so it
is deterministic, not a race.

**Cause.** A three-step chain, all inside `nninitStartup`:

1. **The profile gives Unreal no `-SwitchVirtualAddressSpaceSize=`, so Unreal asks for its default engine region,
   3968 MB.** `game.tsv` has no `game_args` row, so the host hands the game no argument (`main.c`: `DM_GAME_ARGS`,
   the profile's `game_args`, is the default when the command line gives none). Unreal Engine 4.27's
   `nninitStartup` then reserves its uncapped engine address region: the log's request size is `0xf8000000`
   = 3968 MB = 4 GB − 128 MB, the "whole console address space less a small hole" default.
2. **That request is larger than this port's guest layout.** `game.tsv`'s `mem_reserve 0xF0000000` = 3840 MB
   total, of which `mem_alias 0xC8000000` = 3200 MB is the alias region (the log prints 3.12 GB) and
   `mem_stack 0x10000000` = 256 MB. 3968 > 3840 and ≫ 3200, so the SDK's `AddressRegionManager` refuses the
   **first** region request of the process (`0 address regions live, 0.00 GB reserved`) with result `0x1803`
   (`no free range that large left in the alias region`). This is not exhaustion — it is a request that cannot
   ever fit.
3. **The SDK turns the refusal into a guest abort.** `nninitStartup` calls `nn::diag abort` (Result 0, call site
   `sdk+0x133024`), the host prints `FATAL game aborted` and takes the SIGABRT path, and the Android process ends
   with status 1.

The `fwrite` / `libdmplay.so+0xf2d50` frames in the stack scan are the **host's** fatal-message path (it prints the
`[RED]` lines and the backtrace through `stderr`), not a host bug and not the cause: the guest called abort first
(`bt: sdk+0x133024 … main+0xf5ccbc libdmplay.so+0x108c84 …`), and the crash record's `sig=6 … pc=libc.so+0xa785c
(abort+0xac)` is the ordinary `raise(SIGABRT)` of `abort()`.

**Two further walls behind this one (same root: the profile was written for the Mac tree, which does this work in
engine-wide rules; this Android tree does not have them).**

- **The allocator is not cut.** `rewrite_main.log` ends `main {…} cuts 0 obs 0 …`, `rewrite_subsdk0.log` and
  `rewrite_sdk.log` likewise (`cuts 0 obs 0`). The profile has **no** `patches.py` and **no** `ue_malloc.tsv`
  (only README, game.tsv, the shader tables, pso_* and bf_want), so neither the FMallocBinned3 constructor cut nor
  the `OBS_UE_MALLOC` (21) gate exists for `main` build `a6bd61cfb142e663f59f4d92b4ed0474`. On the Mac the same two
  jobs are done by engine-wide rules that this tree does not have at all: `dm/tools/ue_malloc.py` (cut) and
  `dm/tools/ue_region.py` (gate on the store of the region size) — `nxnative/dm/tools/` here contains neither, and
  `settings.tsv`/`dm.h` know `OBS_UE_MALLOC = 21` but no `OBS_UE_REGION`. Consequence: even with the region capped,
  the guest-side `FMallocBinned3` constructor (74 pools × 512 MB = 37 GB, per DRAGON QUEST VII Reimagined's and
  Octopath Traveler 0's `patches.py`) runs against a 2 GB region and starves it.
- **The SDK's node area is not cut.** `sdk_patches.py` in this checkout has no rule matching this game's `sdk`
  build `a5cb2175cad2ca2afdd4c13577dbd079` (no function-matched `MATCH_CUTS` table exists in this file at all), so
  `rewrite_sdk.log` reports `cuts 0`. The SDK therefore keeps its full `0x3fe00000` (~1 GB) node area at the front
  of the 3.125 GB alias region, leaving about 2.1 GB for regions. The Mac profile's README records the cut it
  needs: node area 1 GB → 62 MB, regions aligned to 2 MB, on exactly this `sdk` build.

**Proposed fix.** Two steps. Step 1 is a test that needs no re-port and tells us whether step 2 is the whole
answer; step 2 is the real profile work, in the shape the two Unreal games that already run on this phone use
(DRAGON QUEST VII Reimagined `0100A9D01C446000`, Octopath Traveler 0 `01005270232F2000`).

**Step 1 — cap the engine region, no rebuild (test only).** Append one row to the data pack's `env.txt`
(keep `env.txt.bak` as it is):

```
DM_GAME_ARGS_ADD=-SwitchVirtualAddressSpaceSize=2048
```

`main.c` reads it (`game arguments added by DM_GAME_ARGS_ADD`) and appends it after the profile's arguments, so
the engine region becomes 2048 MB — inside the 3200 MB alias region with room for the node area and the 256 MB
the host keeps for regions made later. Expected in the next `log.txt`: the `[RED] … AllocateAddressRegion
+0xf8000000 refused` / `result 0x1803` pair is gone, and either the run gets past `nninitStartup` (then step 2
is what the next wall is) or it stops on a different, new line. This is a diagnostic, not the delivered fix:
the prologue needs the memory the Mac measured (up to +0.75 GB of the alias region), and 2048 MB is the same
figure DQ VII Reimagined and Octopath Traveler 0 ship.

**Step 2 — the profile's Unreal rows and patches (needs a re-port).**

1. `game.tsv`: add `game_args -SwitchVirtualAddressSpaceSize=2048`. (Sibling rows: `0100A9D01C446000/game.tsv`
   `game_args -SwitchVirtualAddressSpaceSize=2048`, `01005270232F2000/game.tsv` the same.)
2. `ue_malloc.tsv` (new, in `profiles/01003E601E324000/`): one row
   `a6bd61cfb142e663f59f4d92b4ed0474	DRAGON QUEST III HD-2D Remake 1.1.2	UE4_27	0x0	<vtable>	<cut>` —
   `obj 0x0` because UE 4.27 here makes the allocator with `GCreateMalloc` (the gate hands it over in x19), the
   other two offsets measured in this `main`.
3. `patches.py` (new, same folder), keyed by that build ID: a `CUTS` entry nop'ing the `bl` to the
   FMallocBinned3 constructor, and an `OBS` entry `(…, 21, …, …)` right after it (`OBS_UE_MALLOC`, x19 = the new
   object) — byte-for-byte the shape of `0100A9D01C446000/patches.py` (`0x32758dc` cut / `0x32758e4` gate,
   21 slots). The host enforces the pair: `hle_uemalloc.c` logs `main is rewritten without the allocator gate
   (OBS of its patches.py): the allocator would have no vtable` and does nothing if the gate is missing.
4. `nxnative/dm/tools/patch_nso.py`: port the 10-line `obs_calls` rule from PR #104
   (`zFitness/nx2androidX`, merged into `android` 2026-11-25T06:18:55Z, head branch
   `case/0100A3501946E000-ue-region`). Without it a gate placed right after a **cut** `bl` fails the rewriter's
   own assert ("neither at a function entry, after a bl nor before a call"), because the instruction before the
   gate is a NOP, not the original `bl`. This checkout predates that merge (`nxnative/dm/tools/*.py` all dated
   2026-11-24 15:42).
5. `nxnative/dm/tools/sdk_patches.py`: add the node-area cut for `sdk` build
   `a5cb2175cad2ca2afdd4c13577dbd079` — `AddressRegionManager`'s constructor `mov w8/w9,#0x3fe00000` →
   `#0x3e00000` (both the limit and the occupied-area store; PR #104's SDK-12.3.2 entry and Fire Emblem
   Engage's are the two worked examples). If this cut is **not** made, then `game.tsv` must carry
   `node_area 0x3fe00000` (the host's `sa_cap` term, `hle_os.c`), because `game.py`'s default is `0x3e00000`
   and the StandardAllocator cap would then under-count what the node area takes by ~1 GB. Do one or the other,
   never neither.
6. Re-port (the pack's `env.txt` loses the step-1 test row, or keeps it — it is then redundant) and verify.

**What has to be measured before step 2 can be written** (it is not in this tree and must not be guessed): the
four numbers in `main` build `a6bd61cfb142e663f59f4d92b4ed0474` — the `bl` to the FMallocBinned3 constructor
(the cut), the allocator object, its vtable, and (if the `ue_region` gate is preferred over `game_args`) the
store of the region size. Tools: `nxnative/dm/tools/nso_code.py`, `nso_fnmap.py`, `insn_census.py`; the pattern is
DQ VII's row in `profiles/0100A9D01C446000/ue_malloc.tsv`.

**Measured 2026-11-26, and applied.** The four numbers, each from a different read of `main` (build
`a6bd61cfb142e663f59f4d92b4ed0474`, image decompressed to a flat `0x7a35000`, `TEXT_END 0x44fe130`):

1. **The constructor call — `main+0xf5cfa4`, original word `94016a77` (`bl 0xfb7980`).** Found by the object
   size: `mov w0,#0x1c38` (`sizeof(FMallocBinned3)`, the same size DRAGON QUEST VII Reimagined and Octopath
   Traveler 0 have) occurs exactly **once** in the whole image, at `0xf5cf98`, in a 12-instruction function
   `0xf5cf8c` that allocates it, calls a constructor, then returns the object — the `GCreateMalloc` shape. The
   `bl` target resolves to `0xf5cfa4 + (imm << 2) >> 7 = 0xfb7980`, and the only caller of `0xf5cf8c` in the image
   (`0xfc6e10`) stores the returned object into `GMalloc`.
2. **The object — `0x0`, made at the cut.** `GCreateMalloc` allocates it with `w0 = 0x1c38` at `0xf5cf98`; the
   gate hands it over in `x19`, so no fixed object offset (the `ue_malloc.tsv` `obj` column's `0x0`, as DQ VII).
3. **The vtable — `main+0x4fd5040`.** Read off the constructor's own prologue: `adrp x8,#0x4fd5000; add
   x8,x8,#0x40; str x8,[x0]` at `0xfb79a4`–`0xfb79ac`, followed by the zeroing of the pool table at `+0x30`,
   `+0x50`, `+0x90` … (0x20 stride, the 74 `FPaddedPoolInfo` entries). The table holds **exactly 21 slots** and
   every slot lands on the UE4_27 `FMalloc` interface in order: slot 3 tests the request against `0x20 << 12`
   (the 512 MB pool threshold) before touching the pool table, slot 19 is `adrp x0,#0x46c7000; add x0,x0,#0x9d0;
   ret` → the static wide string `L"Binned3"` at `0x46c79d0` (that is `GetDescriptiveName`). The `MallocBinned3`
   *log* string at `0x4607281` is dead (zero xrefs); the wide `Binned3` name is what identifies the vtable.
4. **The region-size store — `main+0xf5ca20`** (not used by this fix, measured for the record): `nninitStartup`'s
   memory init reads its region request from the global `0x5687080` and falls back to the default when it is 0 —
   `ldr x8,[x10,#0x80]; add x9,x8,#0xfff; cmp x8,#0; mov x8,#0xf8000000; and x9,x9,#~0xfff; csel x1,x8,x9,eq;
   str x1,[x10,#0x80]; bl AllocateAddressRegion`. `0xf5ca14` is that 3968 MB default. The switch is parsed by
   `main` itself, in the argument loop at `0xf5c4cc`: `x27 = 0x45c8644` = `"-SwitchVirtualAddressSpaceSize="`,
   and its value is taken as MB (`lsl x8,x0,#0x14`) into the same global at `0xf5c744`/`0xf5c754` when ≤ 0xfff.
   So `game_args` reaches exactly the store the log blames, and the `ue_region` gate is not needed.

**The fix as applied (2026-11-26), status not fixed — verified to the rewrite, not yet to a boot:**

- `profiles/01003E601E324000/game.tsv`: `game_args -SwitchVirtualAddressSpaceSize=2048` under `# ---- Memory ----`,
  with the three facts above in a comment (the switch is `main`'s own, the global it feeds, the 2.81 GB the alias
  region has left once the node area is 62 MB).
- `profiles/01003E601E324000/ue_malloc.tsv` (new): one row
  `a6bd61cfb142e663f59f4d92b4ed0474	DRAGON QUEST III HD-2D Remake 1.1.2	UE4_27	0x0	0x4fd5040	0xf5cfa4`.
- `profiles/01003E601E324000/patches.py` (new): `CUTS` `(0xf5cfa4, '776a0194', '1f2003d5', …)` and `OBS`
  `(0xf5cfa8, 21, 'aa1303e0', …)` for that build — the cut and the `OBS_UE_MALLOC` gate, x19 = the object, the
  exact shape of `0100A9D01C446000/patches.py`.
- `nxnative/dm/tools/patch_nso.py`: PR #104's `obs_calls` rule (the 10-line hunk) — the gate's predecessor is now a
  NOP instead of the original `bl`, and the assert that would have refused it was widened by
  `or off in obs_calls`.
- `nxnative/dm/tools/sdk_patches.py`: the node-area cut for `sdk` build
  `a5cb2175cad2ca2afdd4c13577dbd079` — `mov w8/w9,#0x3fe00000` → `#0x3e00000` at `0x134778` and `0x13480c`. The
  constructor is `sdk+0x134768` and both movs were located as the only two `0x3fe00000` immediates in the image,
  inside that one function (`mov w8,#0x3fe00000; … add x8,x1,x8; str x8,[x0,#0x28]; … bl <page size>`). Both
  offsets and both byte pairs are identical to the `SDK 16.2.4` build already cut here (Brain Memory Training
  Academy) — the same constructor, so the same rule; the build ID differs and had to be added. `node_area
  0x3fe00000` in `game.tsv` is therefore **not** needed: the cut matches `game.py`'s `0x3e00000` default.
- Offline rewrite of both modules with `DM_TARGET=android` before the port: `main {… 'obs': 1 …} cuts 1 obs 1`,
  `sdk {…} cuts 2`; all original bytes asserted, no assert fired.
- Re-port started 2026-11-26 18:34 (extract and DLC reused from the workspace, pack in place). What proves the fix
  is a **run**: the next `log.txt` must show `nninitStartup` returning and the run reaching NVN. Until that log is
  read, the status stays `not fixed`. If it stops again, the next evidence is the first `[RED]` line after
  `nninitStartup` — the allocator gate logs `main is rewritten without the allocator gate` when the gate is
  missing, and `hle_uemalloc.c`'s `alloc:` counters tell a cut allocator from an uncut one.
- `env.txt` test row: not used this time (the durable profile row is written instead); the `DM_VK_ZEROCOPY_LAZY=2`
  and Turnip switch in `env.txt` stay for this run and are dropped once the game boots.

**Evidence.**

```
[dm]    80.942s >>> nninitStartup
[dm]    80.942s [RED] [mem] AllocateAddressRegion +0xf8000000 refused: 0 address regions live, 0.00 GB reserved, region ends up to +0.00 GB of the alias region (3.12 GB), 0.00 GB mapped
[dm]    80.942s [RED] [mem] AllocateAddressRegion result 0x1803 (0x1803: no free range that large left in the alias region)
[dm]    80.942s game called nn::diag abort: Result 0, call site sdk+0x133024
[dm] bt: sdk+0x133024 sdk+0x133014 sdk+0x133008 sdk+0x5c467c sdk+0x57d9bc sdk+0x57db18 main+0xf5ccbc libdmplay.so+0x108c84 …
[dm]    80.942s FATAL game aborted
[dm] CRASH sig=6 addr=0x29b000004640 pc=libc.so+0xa785c(abort+0xac) lr=libc.so+0xa782c(abort+0x7c) sp=0x716640f750 thread 0x4a2a 'nx.android:play'
[dm]    80.942s guest AS 0x7030000000 +0xf0000000  heap 0x7118000000 alias 0x7040000000 stack 0x7108000000
```

- `+0xf8000000` = 3968 MB requested; `+0xf0000000` = 3840 MB reserved (`mem_reserve`), `3.12 GB` alias
  (`mem_alias 0xC8000000`) — the request is bigger than the whole guest block, not just the free part.
- `0 address regions live` — the first region request of the process, so nothing else had consumed the space.
- `rewrite_main.log`: `main {…} cuts 0 obs 0 patch 3648960 PATCH_OFF -0x2000000 slot_refs 64755 gates 57`;
  `rewrite_sdk.log`: `sdk {…} cuts 0 obs 0 patch 609492 PATCH_OFF 0xe10000 slot_refs 13280 gates 106`.
- `profiles/01003E601E324000/` holds no `patches.py`, no `ue_malloc.tsv`; `nxnative/dm/tools/` holds no
  `ue_malloc.py` and no `ue_region.py`.

**Ruled out (with what rules it out).**

- *The environment.* `log.prev.txt` and `log.txt` are identical in the failing part (`+0xf8000000 refused`,
  `0x1803`, `nn::diag abort`, `sdk+0x133024`), and `env.txt` differs from `env.txt.bak` only in
  `DM_VK_ZEROCOPY_LAZY=2` (new) and `DM_VK_DRIVER` Turnip_Gen8_V39 → Turnip_v27.0.0-R3. Both are Vulkan-side
  (`dm/android/gfx_vk_core.c`, `settings.tsv`: a debug switch for which zero-copy pools get their buffer lazily)
  and both act long after `nninitStartup`, which is where the run stops. A driver or a zerocopy switch cannot
  change a guest address-region request made before NVN is opened. The switch is nevertheless undocumented at
  value 2 (`0` / `1` are the documented values) and should be dropped once the game boots, so that a later
  graphics symptom is not blamed on an unknown setting.
- *Host debug output / `fwrite`.* The `fwrite` and `libdmplay.so+0xf2d50` frames belong to the host's fatal
  message writer (`[RED]` lines, then the scan), reached *because* the guest aborted; the guest's own frames
  (`sdk+0x133024`, `main+0xf5ccbc`) are below them in `bt:`.
- *Disk / pack corruption.* 6.0 GB free; the build exited 0 and the pack is complete; the host loads all three
  modules, relocates them (`main: 64860 places a cheat must not write … reloc relative=0 relr=863154 abs/glob=7364`)
  and reaches `nninitStartup`, so the extraction and the rewrite produced loadable modules.
- *The shader archive.* The run dies before any NVN/Vulkan call; `shaders.dmsv` (1.11 GB) and its report are not
  in question yet.

## Upstream search

- 2026-11-26 searched the offline knowledge base (`kb_search.py`) for the logged signature
  (`AllocateAddressRegion`, `address region alias refused`, `Unreal engine region`; layers `profile`/`crash`):
  **PR #104 in this fork is the same case** — `fix(profile): Unreal's 62 GB engine region: the profile names
  rules this tree lacks` (`nx2androidX` a023664c47a0), whose summary quotes the identical line
  `AllocateAddressRegion +0xf8000000 refused`, result `0x1803`, abort in `nninitStartup`. Narrower but different
  shape: shirai91 #453 (alias region exhausted later in play, Fire Emblem Engage) and #119 (alias exhausted at
  startup, but the failure was a SIGSEGV in `hvn` after eight refusals) — neither aborts in `nninitStartup` on
  the first request.
- 2026-11-26 searched GitHub (`api.github.com`, PR 104): **state closed, merged 2026-11-25T06:18:55Z into
  `android`**, head branch `case/0100A3501946E000-ue-region`; files: `nxnative/dm/games/0100A3501946E000/`
  `game.tsv` (+9/−5), `patches.py` (new), `ue_malloc.tsv` (new), `nxnative/dm/tools/patch_nso.py` (+10/−3),
  `nxnative/dm/tools/sdk_patches.py` (+8/−0, the SDK-12.3.2 node-area cut), `tests/test_observation_cut_calls.py`
  (new). **This checkout does not have those tree-side hunks** (`nxnative/dm/tools/*.py` dated 2026-11-24 15:42,
  no `obs_calls` in `patch_nso.py`, no node-area rule for this game's `sdk` build in `sdk_patches.py`), so the
  player may take PR #104's rules instead of re-deriving them — but its *per-game numbers* are Octopath II's, and
  this game needs its own.
- 2026-11-26 local cases (`kb_search.py --local "abort at startup"`): no hit.

## Timeline

- 2026-11-26 17:21 case opened (campaign from the run card of the game page, driver Turnip_v27.0.0-R3, zh-Hans).
- 2026-11-26 17:22 read events.jsonl (three abnormal exits), the pack's `nx2a-data.json`, `env.txt` against
  `env.txt.bak`; the only differences are Vulkan-side and cannot act before `nninitStartup`.
- 2026-11-26 17:26 read `log.txt` and `log.prev.txt`: identical failing part, `AllocateAddressRegion +0xf8000000
  refused` (0x1803) on the first region request, then `nn::diag abort` from `sdk+0x133024`.
- 2026-11-26 17:32 build history: last build `a6c1e6e1` DONE, 2937 s, exit 0 — runtime track, not build.
- 2026-11-26 17:38 rewrite logs: `cuts 0 obs 0` for all three modules — no per-build patch applied; the profile
  has no `patches.py` / `ue_malloc.tsv`, and the tree has no `ue_malloc.py` / `ue_region.py`.
- 2026-11-26 17:44 knowledge base: the same signature is PR #104 of this fork; read its merged diff for the rule
  it adds and the profile shape it uses. Plan written, status pending approval; no code touched.
- 2026-11-26 18:10 measured the four offsets in `main` (constructor call `0xf5cfa4`, object `0x0` via `x19`,
  vtable `0x4fd5040`, region store `0xf5ca20`) and confirmed `main` parses `-SwitchVirtualAddressSpaceSize=`
  (`0xf5c744`).
- 2026-11-26 18:20 wrote `game_args`, `ue_malloc.tsv`, `patches.py`, PR #104's `obs_calls` rule and the `sdk`
  node-area cut (originals copied to `orig/`).
- 2026-11-26 18:30 offline rewrite asserts pass: `main cuts 1 obs 1`, `sdk cuts 2`.
- 2026-11-26 18:34 re-port started; waiting on the build, then on a run log.

## Case index row

```json
{"number": "case-01003E601E324000-ue-engine-region", "title": "fix(profile): Unreal's engine region capped and its allocator cut for DRAGON QUEST III HD-2D Remake", "symptom": "crash", "game": "DRAGON QUEST III HD-2D Remake", "ids": "01003E601E324000", "files": ["nxnative/dm/games/01003E601E324000/game.tsv", "nxnative/dm/games/01003E601E324000/patches.py", "nxnative/dm/games/01003E601E324000/ue_malloc.tsv", "nxnative/dm/tools/patch_nso.py", "nxnative/dm/tools/sdk_patches.py"], "summary": "The game aborted in nninitStartup because the profile gives Unreal no -SwitchVirtualAddressSpaceSize= and the engine's default 3968 MB region cannot fit the 3.2 GB alias region (AllocateAddressRegion 0x1803, nn::diag abort, exit 1); the fix caps the region with game_args, cuts the FMallocBinned3 constructor through ue_malloc.tsv + patches.py (OBS_UE_MALLOC), adds the SDK node-area cut and the rewriter's obs_calls rule that lets a gate sit after a cut call."}
```

## Red lines

- Never delete or overwrite the player's data packs or game profiles. `env.txt.bak` stays as it is; a test row in
  `env.txt` is an append, and the re-port overwrites it anyway.
- Game files and keys never go into the case file.
- No code changes without the player's confirmation: the diagnosis phase only writes the plan.
- If a case run for this game is already going, do not start another (say so to the main session).
