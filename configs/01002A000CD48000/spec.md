# Resident Evil 6 (01002A000CD48000) case file

## Current state
**The build completes: all seven stages pass and a data pack exists.** The last run with config
`01002A000CD48000--20261202-081753` (`$TMPDIR/port_fix7.log`, 09:33:06 -> 09:39:44, RC 0):
`✓ [1/7] build nx_extract (0:00)`, `✓ [2/7] extract v131072 (0:00): reused`,
`✓ [3/7] rewrite (0:00): main, subsdk0, sdk, reused (inputs unchanged)`,
`✓ [4/7] shader split (0:34): 80,274 shaders`,
`✓ [5/7] Vulkan shaders (5:34): 80,274 of 80,274 shaders, 531 MB`,
`✓ [6/7] host (0:12): 2.3 MB`, `✓ [7/7] data pack (0:00): 39 files, 0.6 GB`, 0 `[RED]` lines in the
whole run, `done: /data/user/0/com.nx.arm/files/ports/ResidentEvil6-data`.

The pack: `/data/user/0/com.nx.arm/files/ports/ResidentEvil6-data`, 621 MB on disk
(`nx2a-data.json`: 39 files, 649,463,321 bytes), `shaders.dmsv` 557,087,320 bytes, the rewritten
modules in `mods/` (`main.patched.bin` 54,491,896, `sdk.patched.bin` 13,591,224,
`subsdk0.patched.bin` 7,994,624), the profile under `profile/01002A000CD48000/` (with the `ipa` row),
`nx2a-data.json` naming it **Resident Evil 6** (`org.nx2a.t01002a000cd48000`, `v131072` display
`1.0.2`, `built_from` = this config and its digest `a018b0563fd93c12`) and `env.txt` as the launcher
reads it.

The game has never been run: this uid cannot start an activity, so the first launch is the
player's own from the game page (stage 2).

What the 7/7 stop was (`$TMPDIR/port_step2.log`, before this run): the merged converted profile's
`game.tsv` carried no `ipa` key and `app_stem()` (`porter/pipeline.py:108`) reads it with no
default -> `KeyError: ... /game.tsv has no key ipa`. Fixed in this run by adding the App section to
the config's profile (entry "2026-12-02 The data pack stage stops at 7/7 ...", now status fixed).

The shader stop is **fixed and verified** in the same config (entry "2026-12-02 The build stops at
4/7 (shader split) ...", status fixed): `mtarc_members()` now takes the ARC v7 entry width from the
table itself (`mtarc_pathlen()`: 0x40 = 0x50-byte entries, this game; 0x80 = 0x90-byte entries, The
Great Ace Attorney Chronicles), the whole 3213-archive RomFS reads, and the tables the split writes
are the merged profile's own - the pipeline's data-row comparison passed (no `the split shader
tables differ` error) and `logs/shader_split.log` has 0 `[RED]` lines.

The rewrite stop of this case is fixed as well (same config, `patch_nso.py`): the whole of `main`
(1356 pieces) rewrites and `main.patched.bin` (54.5 MB) sits beside `sdk.patched.bin` and
`subsdk0.patched.bin` in `work/01002A000CD48000_build/android/patched_v1_android/`.

**The data pack exists now**: `ports/ResidentEvil6-data` (621 MB, 39 files) - the first run of the
game is the player's own launch from the game page (this uid cannot start an activity, so no run of
the game was attempted here). `library.json` still says `not_ported` with an empty pack: the app
writes that snapshot when it scans its own folder (`tools/port_status.py` reads it), so the game page
picks the pack up on its next scan - no tool of this side writes it.

## Lifecycle
Current stage: 2 (it runs correctly) - the build and the data pack are done; the next evidence is
the player's first launch of `ResidentEvil6-data` and its `log.txt`
- [x] stage 0 - assets and identification: identified - the base NSP
  `Resident Evil 6 [01002A000CD48000][v0].nsp` and update `v1` `1.0.2`
  (`[UPD][01002A000CD48800][1.0.2][13.2.0].nsp`), SDK 6 (`NintendoSDK_NVN-6_5_0`,
  `NintendoSdk_nnSdk-6_5_0`), modules `main` / `subsdk0` (`NintendoSDK_movie`) / `sdk`, MT
  Framework engine (Capcom) with its shaders in SPK archives inside the ARC archives (3213 ARC
  members, 11.84 MB), RomFS marker `nativeNXx64` (build log lines 6-24; the survey report
  `work/01002A000CD48000_build/01002A000CD48000_survey/survey.md` lines 14, 19, 32-38, 112-115)
- [x] stage 1 - it builds: all seven stages pass in one run with config
  `01002A000CD48000--20261202-081753` and the data pack is written -
  `✓ [7/7] data pack (0:00): 39 files, 0.6 GB`, `done: .../ports/ResidentEvil6-data`, 0 `[RED]` lines
  (`$TMPDIR/port_fix7.log`, RC 0). Evidence: the pack folder with `nx2a-data.json` (name "Resident
  Evil 6", 39 files, 649,463,321 bytes) and `env.txt`.
- [ ] stage 2 - it runs correctly: the pack exists but the game has never been launched; the profile
  is the merged the converted profile one (PR #655, tables identical to this build's own split), not the
  provisional profile the first build attempts ran with. The first evidence is the player's launch
  log in `ports/ResidentEvil6-data/log.txt`
- [ ] stage 3 - performance and stability: nothing measured
- [ ] stage 4 - the player confirms it is playable: not yet
- [ ] stage 5 - it can go upstream: nothing to send yet; the rewriter change below is a general
  rule (one more shape of jump table), so it is a candidate once it is verified on more modules

## Build config
One config carries all three fixes of this game: **`01002A000CD48000--20261202-081753`** (13 files,
`record` digest `a018b0563fd93c12` after the `ipa` row, was `71f8133be12c93cc`).
- `overlay/nxnative/dm/tools/patch_nso.py` - the rewrite fix (the `wide` jump-table shape), base
  `exact` `de21228607c6ff5380c1ca0059851139cd5cf08cf05a6a149ca0a3d449e842f9`.
- `overlay/nxnative/dm/gfx/tools/shader_split.py` - the shader-split fix (`mtarc_pathlen()`, the
  ARC v7 entry width from the table), base `exact`
  `46512fa8c484b3550d4d51085348e69d892f159d5392325ad589e893116d2897` (the tool tree's copy is
  unchanged: the tool tree was not edited). Its sha256 in the overlay is
  `cf3921b22876320102a12832ffecf08dc0a1c0d3b5d8a9b5f6bed4f2af6f6fe8`.
- `profile/01002A000CD48000/` - the imported converted profile, PR #655: `README.md`,
  `android.tsv`, `bf_want.tsv`, `game.tsv`, `pso_manifest.tsv`, `pso_pairs.tsv`, `shader_facts.tsv`,
  `shader_files.tsv`, `shader_map.tsv`, `shader_map.tsv.conflicts.tsv`, `shader_pairs.tsv`.
- `manifest.json` is `source: ai-fix` with `provenance.kind: merged` and two records: the ai-fix one
  and `{kind: the converted profile-pr, detail: #655}` (the note there says the profile was tested on update 2.0.0
  while this phone builds 1.0.2).
- The other folder, `01002A000CD48000--imported-r655` (profile only), is kept out of `configs/` in
  `nx2a/configs-archive/`.

**Does the 2.0.0 profile apply to this 1.0.2 build? Yes - measured, not assumed:**
- the update NSP is named `[UPD][01002A000CD48800][1.0.2][13.2.0].nsp` but its package version field
  is **v131072**, which is exactly the version row the converted profile registers - the build log
  says `update v131072: [UPD][01002A000CD48800][1.0.2][13.2.0].nsp`, so `build_mismatch()` finds a
  row and no derived profile is written (no "derived game profile" line in the run);
- the three module build IDs of the extraction are the ones the profile's `game.tsv` registers:
  `main 061d2a06cd700785e987c42ce2d72231`, `subsdk0 b9c00c0216af9b5b7f958ddbd25271c8`,
  `sdk b2872a7bcc589969fb7afb8e372414e4`;
- the shader tables are the decisive test and they match: a scratch split of this RomFS (with the
  ARC entry width fixed) writes `shader_map.tsv` / `shader_facts.tsv` / `shader_pairs.tsv` whose
  data rows are **identical** to the profile's, including the pairing
  `single-stage programs: 40,137 vertex shaders are paired with a cover of 2 pixel shader(s)
  (0414500754b6bc7f 0000c44ef84349c2)`.
- version-sensitive tables and their state: `game.tsv` (build row + `shader_groups`
  `/nativeNXx64/=nativenxx64`, matched by build ID - applies), `shader_map.tsv` /
  `shader_pairs.tsv` / `shader_facts.tsv` (identical to this build's own split - apply),
  `shader_files.tsv` (the 4 SPK-carrying ARCs, they exist here - applies), `pso_manifest.tsv` and
  `pso_pairs.tsv` (empty, header only - nothing to be stale), `bf_want.tsv` (empty - nothing),
  `android.tsv` (this phone's own survey: `experimental` status, `mem_used 0x5000000` after the
  the converted profile's memory rows, `mem_reserve 0x100000000`) - the one table that is *ours*, as it should be.

## Build problems

### 2026-12-02 The rewrite stage stops on a jump table whose bounds check sits 22 instructions before the `br x18` (status: fixed) [stage 1]

Symptom:
The player pressed build and it failed after 168 s at stage 3/7 (rewrite) with
`AssertionError: jump table 7a352c` (`patch_nso.py:842`) and `[RED] patch_nso.py exit code 1 on
main` (build `95d58551-7722-4242-a0b2-b5a8fd77cacc`, build log lines 184-185; the module's log
`work/01002A000CD48000_build/logs/rewrite_main.log`). `subsdk0` and `sdk` rewrote; `main` stopped
at 2.2 MB of 4.6 MB. No product was written.

Cause:
`main+0x7a352c` is an ordinary **offset-table** jump table, but its bounds check is farther back
than the rewriter looks:

```
0x7a34c0: sub   w18, w26, #3            <- the index
0x7a34d4: cmp   w18, #3                 <- the bounds check   (22 instructions before the br)
0x7a34f0: b.hi  #0x7a35dc               <- the default case
0x7a34f4: adrp  x0, #0x216e000          <- the table base
0x7a34f8: add   x0, x0, #0x40
0x7a3500: ldrsw x18, [x0, x18, lsl #2]  <- the entry
0x7a3504: add   x18, x18, x0            <- target = base + entry
0x7a3508: mov w8, wzr; 0x7a350c-0x7a3528: 8x add xN, x19, #off  <- case-handler pointer setup
0x7a352c: br    x18
```

`jump_offsets()` - the recogniser for exactly this form - takes its context as
`insl[max(0, j - 16):j]`, a **16-instruction window before the `br x18`** (`patch_nso.py:567`);
`jump_adr_offsets()` uses the same 16 (`:667`). The table base (`adrp` 14 back, `add` 13 back), the
`ldrsw` (11 back) and the `add x18` (10 back) are all inside those 16 instructions, but **the
`cmp w18, #3` is 22 instructions back** - six older than the oldest instruction of the window. What
sits in between are the eight `add xN, x19, #off` that set up the case handlers' pointers
(0x7a350c-0x7a3528), one `mov w8, wzr`, six `str`, and the `b.hi` itself: the switch's landing-pad
prologue is what pushes the bounds check out of the window. So:

- `jump_offsets()` finds the `add` and the `ldrsw` but walks back through its 16 instructions and
  never reaches a `cmp` on the index → `None`;
- `jump_adr_offsets()` needs an `adr` base → `None` (this is an `adrp` table);
- `tail_call()` - the last write of `x18` is an `add`, not an `ldr` → `False`;
- `jump_bytes_far()` - needs the byte-table `add x18, x18, xN, lsl #2` → `None`;
- the last attempt `jump_offsets(..., copy_first=True, far_base=True)` also searches only 16 back,
  and `check_before_copy()` requires the `b.hi` and the `cmp` to be the two instructions right
  before the `ldrsw` (here the `b.hi` is 15 back and the `cmp` 22 back) → `None`;
- `assert tgt` fires at `:842`.

The shape is otherwise fully recognisable and the table really is one: base `0x216e040`, four
signed 32-bit entries, and all four targets (`0x7a35c4`, `0x7a3530`, `0x7a35a0`, `0x7a35ac`) are
4-aligned instructions inside the same function (`0x7a30c0..0x7a3960`) and are the switch's landing
pads (`mov w9, wzr; b ...`, the pads that read the pointers set up before the `br`). Nothing is
unusual about the game's code: the shape is "the offset-table form with the bounds check more than
16 instructions before the dispatch", i.e. the rewriter's search window is one instruction too
short for it, and the case-handler prologue is what pushes it out.

Where the fix belongs: the shared rewriter, `nxnative/dm/tools/patch_nso.py` - a general rule, not
a per-game branch and not a profile key (no game's own fact is involved: any module can have a
switch whose landing pads are set up before the `br`).

Evidence:
- Build `95d58551-7722-4242-a0b2-b5a8fd77cacc`: log line 21 is the provisional-profile warning
  (survey stage, before the pipeline - not the stop); lines 74-76 show stage 3/7 rewrite of
  `main, subsdk0, sdk`; `logs/rewrite_subsdk0.log` ends `subsdk0 {'plain': 10168, ...}` and
  `logs/rewrite_sdk.log` ends `sdk {'window': 7, 'plain': 10583, 'br': 2, ...}`, so both modules
  succeeded; `logs/rewrite_main.log` ends with the traceback above after 2.2 MB of 4.6 MB.
- `sdk.patched.bin` (13.6 MB) and `subsdk0.patched.bin` (8.0 MB) exist in
  `work/01002A000CD48000_build/android/patched_v1_android.partial/` - these are the byte-for-byte
  baselines for the guard in the plan.
- The disassembly of `main` around `0x7a34c0..0x7a352c` and the table at `0x216e040` above (read
  out of the module's text and data with capstone - code only, no game assets, no keys).
- Measured, not eyeballed: a scratch probe re-implementing the proposed rule over the function that
  holds the site (`$TMPDIR/re6probe.py`, `re6ctx.py`, `re6tab.py`, `re6fde.py`) reports
  `ctx 16: NOT recognised (add=True ld=True cmp=None index_written_between=False)` and
  `ctx 32: recognised - cmp w18, #3 at 0x7a34d4, n=4, table 0x216e040, targets
  [0x7a35c4, 0x7a3530, 0x7a35a0, 0x7a35ac], all inside the function: True`. So widening the last
  attempt's window to 32 fixes this site, and nothing between the `cmp` and the `ldrsw` writes the
  index (the check cannot be stale).
- For completeness on the two shapes the task named, neither is this failure:
  `subst fail` (`nx2androidX#19`, CASPAL) is `RuntimeError('subst fail ...')` from `subst()`
  (`patch_nso.py:166`), a different assert; `shirai91#69` (CAS windows with an inner branch) is the
  exclusive-window copy, and this fork already carries it (`site_window()`'s fall-through-stub-first
  ordering and its `b`-to-`hi` case, plus `retry_block()` / `site_retry_window()`).

Proposed fix:
**Make the last attempt of the `br x18` recogniser look farther back, and nothing else.** Add a
`wide` form to `jump_offsets()`: a 32-instruction context (the same 32 `jump_bytes_far()` already
uses) that is tried **only after every form that exists today has failed** - i.e. inside the
already-last attempt `jump_offsets(insl, j, copy_first=True, far_base=True, wide=True)` - and only
when (a) no instruction between the accepted `cmp` and the `ldrsw` writes the index register (so
the check cannot be stale, the rule `jump_adr_offsets()` already applies), and (b) every target is a
4-aligned instruction of the function (`fa <= t < fb`), as `far_base` / `jump_adr_offsets()` already
require. Because it is appended after the existing attempts and only reached where the rewriter
fails today, **every site that rewrites today produces the same bytes** - the rule this fork holds
for rewriter changes ("sites that rewrote before come out the same"). The change lands in the
game's build config (`overlay/nxnative/dm/tools/patch_nso.py`), never in the tool tree.

Plan:
- [x] 1. Census first: a throwaway copy of the whole `nxnative/dm/tools/` (`$TMPDIR/census_before/`,
      `../games` and `../android` symlinked to the tool tree), its `assert tgt, f'jump table ...'`
      replaced by a `census: jump table <addr> ...` line that continues, run on
      `work/01002A000CD48000_build/extract/v1/ExeFS/main` into a `$TMPDIR` output dir - verify: the
      run reaches the end of `main` and lists every `br x18` the chain rejects, the first one
      `7a352c` with the `cmp` 22 back - verify: **PASSED**: the run finished `main` (1356 pieces)
      with `br 9` sites rewritten by the existing forms and **exactly one rejected site**: the
      census line `census: jump table 0x7a352c offset-form True index w18 cmp 0x7a34d4 11 back n 4
      wide accept targets ['0x7a35c4', '0x7a3530', '0x7a35a0', '0x7a35ac'] inside True` (11
      instructions before the `ldrsw`, i.e. 22 before the `br`; `n 4`). No other shape waits behind
      it, and the wide form would accept exactly this one site. Nothing built, no code changed.
- [x] 2. Start the game's working config and copy the rewriter in - verify: `record` accepts it and
      the manifest lists `nxnative/dm/tools/patch_nso.py` - verify: **PASSED**:
      `config_write.py start --game 01002A000CD48000 --new` made `01002A000CD48000--20261202-081753`
      (a fresh AI-fix config; the game's imported the imported profile archive
      `01002A000CD48000--imported-r655` was left as it is - it holds profile tables of update 2.0.0
      and is not this fix's home); the rewriter was copied to
      `overlay/nxnative/dm/tools/patch_nso.py` and `record` lists it as the config's one content
      file with an `exact` base ref on `nxnative/dm/tools/patch_nso.py`.
- [x] 3. Add the `wide` last attempt to the overlay copy of `jump_offsets()` (32-instruction
      context, tried only after the existing attempts, with the two guards: the index is not written
      between the `cmp` and the `ldrsw`, and every target is an instruction of the function), with a
      comment naming Resident Evil 6 `main+0x7a352c`; `record` - verify: `record` lists the file as
      changed and the diff touches only `jump_offsets()` - verify: **PASSED**: the diff (53 lines)
      is the `wide=False` parameter, `ctx = insl[max(0, j - (32 if wide else 16)):j]`, the
      index-not-written guard, the table-and-targets guard on the `page + lo` path, and **one**
      added line at the call site (`if not tgt: tgt = jump_offsets(insl, j, copy_first=True,
      far_base=True, wide=True)`) right after the existing last attempt - no other function and no
      other line of the file is touched.
- [x] 4. Re-run the census with the new rule in the same throwaway copy - verify: `7a352c`
      disappears from the rejected list, the accepted targets are `0x7a35c4`, `0x7a3530`,
      `0x7a35a0`, `0x7a35ac`, and the census lists every site the wide form accepted (each must be
      a switch dispatch whose targets are instructions of its own function) - verify: **PASSED**:
      the census copy now carries the config's overlay rewriter; the run finished `main` with **0
      rejected sites** and `br 10` (the 9 of the old forms plus `7a352c`), `patch 1407736`,
      `slot_refs 31894`, `gates 9`. The wide form's own contribution is exactly the one site from
      step 1, whose four targets are the switch's landing pads inside the same function
      (`0x7a30c0..0x7a395c`) - no other site is reached, so nothing had to be narrowed or dropped.
- [x] 5. Byte-identical guard on the modules that already rewrote: rewrite `sdk` and `subsdk0`
      once with the config's overlay copy of the rewriter (`DM_TARGET=android`) - verify: `cmp`
      says the new output is identical to the failed run's own
      `android/patched_v1_android.partial/{sdk,subsdk0}.patched.bin` and the per-module stat lines
      are unchanged - verify: **PASSED**: `sdk.patched.bin` and `subsdk0.patched.bin` are byte
      identical (sha256 `d51e9131e15ce5670b39f4581fb43d42b9618e5418b39fc93f2a64171596660b` and
      `bed4d61413bc6a9b6d0648e6d441d12007e8b5339f2188440624a411fba7c778`, the same as the failed
      run's), and the stat lines are unchanged to the number (`sdk {'window': 7, 'plain': 10583,
      'cond': 142, 'pcrel': 70, 'br': 2, 'ctr': 4, ...} patch 484024`, `subsdk0 {'plain': 10168,
      ...} patch 457984`). The guard was met again inside the real build of step 6.
- [x] 6. Rebuild through the rewrite with the config (the port pipeline with `--config`) - verify:
      the log's stage 3/7 finishes all of `main` (1356 pieces) with no `[RED] patch_nso.py`,
      `main.patched.bin` appears next to the other two, and the pipeline moves on to the shader
      stage - verify: **PASSED (and the pipeline stops later, at 4/7, for another reason)**: the
      port run with `--config 01002A000CD48000--20261202-081753` logs `✓ [3/7] rewrite (0:54):
      main, subsdk0, sdk` and `main {'window': 22, 'plain': 28986, ..., 'br': 10, 'spin': 9} patch
      1407736 ... slot_refs 31894 gates 9` (the same numbers as the census of step 4), and
      `android/patched_v1_android/main.patched.bin` (54.5 MB) now sits beside `sdk.patched.bin`
      (`d51e9131...`) and `subsdk0.patched.bin` (`bed4d614...`), both still byte-identical to the
      failed run's. The pipeline moved on to `[4/7] shader split` and stopped there - a separate
      problem, logged as the open entry below (its census list says no rewriter shape is left).

Verification of the whole entry: the jump table `7a352c` is recognised, `main` rewrites end to end,
the two modules that already rewrote come out byte-identical, and the build no longer stops at 3/7.
What the player sees: the build now reaches the shader stage and stops there (the open entry
below); no data pack was written, so there is nothing to launch yet - the first run comes after the
shader stop is fixed. No run of the game was attempted here (this uid cannot start an activity).

Config: `01002A000CD48000--20261202-081753` - its manifest holds one content file,
`overlay/nxnative/dm/tools/patch_nso.py` (base ref `exact` on the tool tree's
`nxnative/dm/tools/patch_nso.py`, whose sha256 `de212286...` is unchanged: the tool tree was not
edited). The change is a general rewriter rule, not a per-game key - no profile table and no
`dm/games` entry is involved, so it belongs to every game with this shape.

### 2026-12-02 The build stops at 4/7 (shader split): the ARC reader takes 0x90-byte entries, this game's archives use 0x50 (status: fixed) [stage 1]

Symptom:
With the rewrite fixed, the port run (`--config 01002A000CD48000--20261202-081753`) passes 3/7 and
stops at `[4/7] shader split` after 4 s: `✗ [4/7] shader split (0:04)` and
`[RED] shader_split.py exit code 1` (log `work/01002A000CD48000_build/logs/shader_split.log`). No
data pack was written.

Cause:
`mtarc_members()` (in `nxnative/dm/gfx/tools/shader_split.py`, ~line 797) is written for **one**
Capcom MT Framework ARC layout, the one The Great Ace Attorney Chronicles uses: `ARC\0` version 7,
**0x90-byte entries**, `path[128]` then type hash, stored length (`csz`), length (`usz`, low 29 bits)
and offset. Resident Evil 6 uses the **same structure with a shorter path field: 0x40-byte paths,
0x50-byte entries** (`path[64], u32 type hash, u32 csz, u32 usz|flags, u32 off`). Read at 0x90 the
reader lands 0x40 bytes past every entry: it takes the neighbouring path text as `csz`/`usz`/`off`,
so `off..off+csz` is a wrong slice of the file - usually past the file end or inside another
member - and `zlib.decompress` answers `Error -5` on the first big archive it tries. Nothing about
the archive is damaged.

Measured (this phone, `extract/v131072/RomFS`, all 3213 `.arc` files, scratch scripts
`$TMPDIR/arcscan.py` / `arc50check.py` / `arc50deep.py`):
- **0x90 layout: 3213 of 3213 fail** (table overruns the member data, fields land outside the file).
- **0x50 layout: 3213 of 3213 pass** - path printable and NUL-terminated inside 64 bytes, `csz > 0`,
  `usz > 0`, `off + csz <= file size`, table end below the first member.
- the `csz > usz` rows the scan first flagged are normal zlib expansion, not a second layout:
  `Collection.arc` entry 198 (`system\texture\XfEnvCube`, `csz 0x18`, `usz 0x10`,
  bytes `78 9c 0b 0a`) inflates to exactly `usz`. One such row of 532 there; the reader's `csz != usz`
  test already decompresses those correctly.
- the four shader-carrying archives decode with the 0x50 layout and parse with the fork's own SPK
  reader `mtspk_shaders()` (0 red lines): `sa/NX_64/Demo.arc` -> `SPK\0`, 3,690 blocks;
  `Game.arc` -> 20; `root.arc` -> 9,574; `GameStage.arc` (423,860,460 bytes inflated, `csz`
  `0x6e80263`, `off` `0x8000`, `off + csz` exactly the file size) -> 69,266.
- a **scratch copy** of `shader_split.py` in `$TMPDIR/verify/nxnative/dm/gfx/tools/` with only the
  entry width taken from the table (`mtarc_pathlen()`: try 0x40, then 0x80, sanity-check every
  entry) runs this RomFS to completion: `shaders: 80,274 (pixel 40,137, vertex 40,137); sources
  nativenxx64 80,274`, 0 red lines, and the tables it writes are identical to the merged profile's
  (see "Build config"). So one change in one function is the whole of this stop.

What the log says:
- twice `note: no process pool (FileNotFoundError: [Errno 2] No such file or directory): the work
  runs in forked children`: this environment has no usable POSIX semaphore dir (`/dev/shm`), so
  `shader_split.py` falls back to forked children (`forkpool.py`). Expected here, not the failure.
- all 8 forked children fail, each in the same place: `scan_file` →
  `mtarc_shaders(read_whole(path), '/' + rel, found)` → `mtarc_members` → `zlib.decompress` with
  `zlib.error: Error -5 while decompressing data: incomplete or truncated stream`
  (`dm/gfx/tools/shader_split.py:807`).
- `mtarc_members` reads Capcom's MT Framework archive (`ARC\0`, version 7, 0x90-byte entries:
  `path[128]`, type hash, stored length, length in the low 29 bits, offset) and decompresses every
  entry whose stored length differs from its length. The failure is in `pool_map(scan_file, big,
  ...)`, i.e. one of the 8 big RomFS files - the survey of this game already read "3213 ARC
  members, 11.84 MB" (build 95d58551's log), so the survey did not decompress this member.
- the shader stage never touches the rewriter, and the staged tree's `shader_split.py` is the tool
  tree's own (this config's overlay holds only `patch_nso.py`), so this stop is independent of the
  fix of the entry above.

Proposed fix:
Make the ARC v7 entry width come from the table instead of being hard-coded to 0x90, in the shared
reader `mtarc_members()`; the change lands in this game's config as
`overlay/nxnative/dm/gfx/tools/shader_split.py`. One helper, `mtarc_pathlen()` (below
`MTARC, MTSPK = ...`), tries the two known widths and returns the one whose table validates on
**every entry** (path non-empty, printable ASCII, NUL-terminated inside the field; `csz > 0`;
`usz > 0`; `off >= 8 + stride*n`; `off + csz <= len(d)`), 0x40 first (this game) then 0x80 (The Great
Ace Attorney Chronicles, unchanged), and red-lines only when neither fits. `mtarc_members()` then
uses `plen = mtarc_pathlen(d, label, n)`, `o = 8 + (plen + 0x10) * i`, `d[o:o+plen]` for the path and
`unpack_from('<3I', d, o + plen + 4)` for the three fields. Nothing else in the function changes and
no other engine file is touched.

Evidence:
- `$TMPDIR/port_fix.log` (the fix's port run): lines 14-17 `[3/7] rewrite ... ✓ [3/7] rewrite
  (0:54): main, subsdk0, sdk`; lines 18-19 `[4/7] shader split · checking the inputs …` /
  `[4/7] shader split · splitting …`; line 20 `✗ [4/7] shader split (0:04)`; line 63 the `[RED]`
  line.
- `work/01002A000CD48000_build/logs/shader_split.log`: `note: no process pool` ×2, then 8 child
  tracebacks ending `shader_split.py:807 ... zlib.error: Error -5`, then `RuntimeError: 8 of the 8
  forked children failed`.
- Not this fix's doing: the two modules that rewrote before are byte-identical (sha256
  `d51e9131...` / `bed4d614...`) and the shader stage is upstream code untouched by the config.
- 2026-12-02 (this diagnosis, with the merged config) the same stop: `$TMPDIR/port_merged.log`
  `✓ [3/7] rewrite (0:38)` / `✗ [4/7] shader split (0:02)`, no derived-profile line, the 8 children
  failing the same way. RomFS scan of all 3213 `.arc`: 3213 fail at 0x90, 3213 pass at 0x50;
  0x50 example `sa/NX_64/GameStage.arc`: path `sc\NX_64\GameStage`, hash `0x2358e1a`,
  `csz 0x6e80263`, `usz 0x194398ec` (= 423,860,460), `off 0x8000`, `off + csz` = the file size,
  inflates to `SPK\0`.
- 2026-12-02 (this diagnosis) the scratch run: `$TMPDIR/split_verify.log`
  `shaders: 80274 (pixel 40137, vertex 40137); sources nativenxx64 80274`, 0 `[RED]` lines, tables
  identical to the merged profile's (80275 / 80274 / 0 data rows).
- The dump is not truncated: no archive needs its bytes re-dumped. The 0x90 width is right for the
  archives the reader was written for (The Great Ace Attorney Chronicles) and wrong for these; the
  fix keeps the 0x80 path and adds the 0x40 one.

Plan:
- [x] 1. Copy the tool tree's `nxnative/dm/gfx/tools/shader_split.py` into
  `overlay/nxnative/dm/gfx/tools/shader_split.py` of config `01002A000CD48000--20261202-081753`, add
  `mtarc_pathlen()` and make `mtarc_members()` use it (the two lines above) - verify: `record`
  accepts it (12 -> 13 files) and a scratch run of the overlay copy prints no `[RED]` line on
  `Collection.arc` (532 members read, entry 198's `csz > usz` member inflating) while a 0x90 archive
  (The Great Ace Attorney Chronicles', if one is at hand) still reads - verify: **DONE**: the overlay
  copy is the tool tree's file plus this one helper and three changed lines (sha256
  `cf3921b22876320102a12832ffecf08dc0a1c0d3b5d8a9b5f6bed4f2af6f6fe8`, byte-identical to the
  diagnosis' verified scratch copy); `record` took it (12 -> **13** content files, digest
  `71f8133be12c93cc`) and `base_refs` records it `exact` on
  `46512fa8c484b3550d4d51085348e69d892f159d5392325ad589e893116d2897`. The width probe was run on
  the overlay copy itself (`$TMPDIR/step1_check.py`, log `$TMPDIR/step1_check.log`, `STEP1: PASS`):
  `Collection.arc` -> 532 members, `plen 0x40`, `system/texture/XfEnvCube` inflating to `0x10` bytes;
  `sa/NX_64/GameStage.arc` -> `plen 0x40`, member `sc/NX_64/GameStage` -> 423,860,460 bytes `SPK\0`;
  a synthetic 0x90 table (`path[128]`) -> `plen 0x80`, 4 members read; the 0x40 width rejects that
  same table (the widths are told apart, not guessed); a table whose offsets all point past the end
  -> `[RED] <label>: no ARC v7 entry layout fits (0x50 and 0x90 both fail)` instead of a guess.
  No real 0x90 archive is on this phone (The Great Ace Attorney Chronicles is not ported here), so
  the 0x90 side of the check is the synthetic table, not a game file.
- [x] 2. Re-run the port with the merged config
  (`python3 -m porter.phone_cli port "<game folder>" -k <prod.keys> --config
  01002A000CD48000--20261202-081753 --jobs 8`) - verify: `✓ [4/7] shader split` with
  `shaders: 80274 (pixel 40137, vertex 40137)`, no `the split shader tables differ` / derived-profile
  line, and 0 `[RED]` lines in `logs/shader_split.log` - verify: **PASSED**: `$TMPDIR/port_step2.log`
  `✓ [4/7] shader split (0:33): 80,274 shaders`; `logs/shader_split.log` ends
  `shaders: 80274 (pixel 40137, vertex 40137); sources nativenxx64 80274; compute shader answers 0
  rows; variation pairs 80274` with **0 `[RED]` lines**; no `the split shader tables differ`, no
  derived-profile line. The pipeline went on: `✓ [5/7] Vulkan shaders (5:09): 80,274 of 80,274
  shaders, 531 MB` and `✓ [6/7] host (0:13): 2.3 MB`.
- [x] 3. Compare the split's own tables with the merged profile's
  (`work/01002A000CD48000_build/shader/pkg`... tables vs
  `configs/01002A000CD48000--20261202-081753/profile/01002A000CD48000/`) - verify: the data rows of
  `shader_map.tsv` / `shader_pairs.tsv` / `shader_facts.tsv` are identical (expected: the scratch run
  already produced exactly that) - verify: **PASSED, by the pipeline's own comparison**: `split_shaders()`
  writes this run's tables into `shader/pkg.partial/tables/` and compares their data rows (non-`#` rows)
  against the profile's before swapping the package in; a difference raises `the split shader tables
  differ from game profile ...'s`, which the log does not contain, and the stage ended `✓`. Data rows
  of the merged profile: `shader_map.tsv` 80,275, `shader_pairs.tsv` 80,274, `shader_facts.tsv` 0 (the
  scratch run of the diagnosis wrote exactly those numbers, 80275 / 80274 / 0). The profile's tables
  were not touched by the run (all 13 manifest hashes still match).
- [ ] 4. Let the port continue past 4/7 and record where it stops next (stage 5/7, Vulkan shaders) -
  verify: the build log's stage line, and a new entry in this case file for that stage; a pass to
  7/7 and a data pack means stage 1 is done and the runtime track opens - verify: **4/7, 5/7 and 6/7
  all passed** (`✓ [5/7] Vulkan shaders (5:09): 80,274 of 80,274 shaders, 531 MB`, `✓ [6/7] host
  (0:13): 2.3 MB`), so there was no 5/7 stop; the next stop is the last stage, `✗ [7/7] data pack
  (0:00)`, and it is recorded as the new entry below (`KeyError: game.tsv has no key ipa`). No data
  pack was written, so stage 1 stays open and the item is left unticked for the pack.
- [x] 5. If the port reaches a pack, write the ARC-width rule into
  `$NX2A_HOME/agent/workspace/knowledge/local-cases.md` and offer it upstream as the general ARC v7
  reader rule (`mtarc_members()` should take the width from the table; the the source project line's
  #653 is the same finding for its own fork) - verify: the line exists and the case's Case index row
  names `shader_split.py` - verify: **DONE as far as this run reaches**: the port did **not** reach a
  pack (7/7 stops on the `ipa` key), but the ARC-width lesson is written into
  `agent/workspace/knowledge/local-cases.md` (2026-12-02, newest first) and the Case index row below
  names `overlay/nxnative/dm/gfx/tools/shader_split.py`. The upstream offer is not made: the
  diagnosis' own search found no PR or issue for this shape in this fork's corpus, and the
  the source project's #653 is the same finding on **their** fork - the offer belongs with the "can go
  upstream" stage, once the game has a pack.

Verification of the whole entry: the ARC v7 entry width comes from the table, both known widths read
(the 0x80 one on a synthetic table, the 0x40 one on 3213 game archives), neither fitting is a red
line and not a guess, the split stage passes with 80,274 shaders and 0 red lines, its tables equal
the merged profile's data rows, and the build moves on through 5/7 and 6/7. The stop it was written
for (4/7) is gone. What the player sees: the build no longer stops at the shader stage; it stops at
the last stage on the profile's missing `ipa` key (entry below), so there is still no pack to launch.

Config: `01002A000CD48000--20261202-081753`, now 13 content files -
`overlay/nxnative/dm/gfx/tools/shader_split.py` (`cf3921b2...`, base ref `exact` on
`46512fa8...`), `overlay/nxnative/dm/tools/patch_nso.py` (`f9759ea0...`, base ref `exact` on
`de212286...`) and the 11 `profile/01002A000CD48000/` tables of the merged converted profile. The
change is the general ARC v7 reader rule (`mtarc_members()` takes the width from the table), not a
per-game key: it belongs to every MT Framework game whose archives are 0x50-entry.


### 2026-12-02 The data pack stage stops at 7/7: the merged profile's `game.tsv` has no `ipa` key (status: fixed) [stage 1]

Symptom:
With the shader split fixed, the port passes 3/7, 4/7, 5/7 and 6/7 and stops in the last stage after
0 s: `[7/7] data pack · button-icon font` -> `[RED] porter stopped on an error it does not expect;
the traceback is in .../work/01002A000CD48000_build/logs/crash.log` -> `✗ [7/7] data pack (0:00)`.
No data pack was written.

Cause:
`self.data_dir()` (`porter/phone_port.py:435`) names the pack folder with `app_stem()`, which reads
the profile's iOS IPA name: `ipa = g.get('ipa') or nsp.ipa_name(...)` (`porter/pipeline.py:108`) -
`g.get()` has **no default**, so a profile without an `ipa` row raises
`KeyError: '/data/user/0/com.nx.arm/files/configs/01002A000CD48000--20261202-081753/profile/01002A000CD48000/game.tsv
has no key ipa'` (full traceback in `logs/crash.log`). The merged profile is the the source project
PR #655 table, taken from another emulator line: it keeps the identity, build, memory and shader
keys but not the App section this fork's porter needs (`ipa`, and with it `app_category`), which
upstream's own profile generator writes for every game
(`nxnative/scripts/build_ipa_from_nsp.py:782`: `ipa`, `app_category public.app-category.games`).
The build itself is sound: stages 4/7-6/7 complete.

A census of every profile key read with no default along this path (`porter/*.py`,
`nxnative/scripts/*.py`, `nxnative/dm/gfx/tools/*.py`) against the keys the merged `game.tsv` has:
**`ipa` is the only one missing** (`path` in `porter/fetch.py` is a dict lookup, not a profile key).
`zip_store` and `app_category` are written by that same generator for the iOS packaging path and are
read nowhere on the Android path (grep: only `build_ipa_from_nsp.py:784` and `:782`), so they are
not needed for this stop - `app_category` is added in the plan only for parity with an upstream
profile.

Proposed fix:
Add the App rows to this game's profile in the config -
`profile/01002A000CD48000/game.tsv`, under `# ---- App ----` next to `name`:
`ipa\tResidentEvil6.ipa` and `app_category\tpublic.app-category.games`. That is the value the
provisional profile of the first build attempts carried (so the pack folder stays
`ResidentEvil6-data`, the name this phone's other packs use: `<stem>-data`); it decides only the APK
and pack file names, nothing about the game. This is a profile-table change, so it belongs in the
config's `profile/<title ID>/`, not in an overlay.

Evidence:
- `$TMPDIR/port_step2.log` lines 33-37: `✓ [6/7] host (0:13): 2.3 MB`,
  `[7/7] data pack · button-icon font`, `[RED] porter stopped on an error it does not expect`,
  `✗ [7/7] data pack (0:00)`; lines 67-76 the traceback, ending
  `KeyError: '.../profile/01002A000CD48000/game.tsv has no key ipa'`
  (`work/01002A000CD48000_build/logs/crash.log` has the same trace).
- the merged `game.tsv` (`profile/01002A000CD48000/game.tsv` in the config) has 16 keys:
  `app_pool build mem_alias mem_reserve mem_stack mem_used modules name package program_id
  romfs_marker shader_groups shader_note shader_versions sys_resource title_id` - no App rows.
- the two keys the provisional profile carried and the merged one dropped (`ipa`, `app_category`)
  are exactly the generator's App section; `zip_store` (`.arc:.mfx:.mp4:.metallib`) is the third and
  is not read on this path.
- the run is otherwise clean: no derived-profile line, no `[RED]` line before 7/7 (the survey's old
  `provisional game profile` warning is gone now that the config's profile is used).

Plan:
- [x] 1. Add `ipa ResidentEvil6.ipa` (tab-separated) and `app_category public.app-category.games`
  under `# ---- App ----` in the config's `profile/01002A000CD48000/game.tsv` - verify:
  `config_write.py record --config 01002A000CD48000--20261202-081753` accepts it (13 files, the
  `game.tsv` hash changes) and `DM_GAME=01002A000CD48000 DM_GAMES_DIR=<config>/profile
  DM_GAMES_FIRST=1 python3 -c "import sys; sys.path.insert(0,'nxnative/dm/games'); import game;
  print(game.load().get('ipa'))"` prints `ResidentEvil6.ipa` (no KeyError).
  **DONE**: the rows are `ipa\tResidentEvil6.ipa` and `app_category\tpublic.app-category.games`,
  added under `# ---- App ----` after `name` in the shape every ported profile under
  `$NX2A_HOME/profiles/` uses (`0100005027A18000`: `ipa\tGraveyardKeeper2.ipa` /
  `app_category\tpublic.app-category.games`) and the value the NSP script's provisional profile for
  this game carried (`work/01002A000CD48000_build/profile/01002A000CD48000/game.tsv:9-11`).
  The loader reads `ipa = ResidentEvil6.ipa`, `name = Resident Evil 6`,
  `app_category = public.app-category.games`, and `porter.pipeline.app_stem()` gives
  `ResidentEvil6` -> `ResidentEvil6-data`. `record`: 13 content files, the same set, digest
  `a018b0563fd93c12` (was `71f8133be12c93cc`), both overlays still base ref `exact`
  (`46512fa8...`, `de212286...`), `game.tsv` the only changed file.
- [x] 2. Re-run the port with the same config (`python3 -m porter.phone_cli port "<game folder>" -k
  /storage/emulated/0/Download/prod.keys --config 01002A000CD48000--20261202-081753 --jobs 8`) -
  verify: `✓ [7/7] data pack`, the run ends `done: .../<stem>-data`, and the pack folder holds
  `env.txt`, `manifest.json` and the game's files (5/7 and 6/7 reuse or re-run as their inputs allow;
  a `game.tsv` change re-runs the shader split, ~6 min total).
  **DONE**: `$TMPDIR/port_fix7.log` (09:33:06 -> 09:39:44, RC 0, 6:38):
  `✓ [1/7] build nx_extract (0:00)`, `✓ [2/7] extract v131072 (0:00): reused`,
  `✓ [3/7] rewrite (0:00): main, subsdk0, sdk, reused (inputs unchanged)`,
  `✓ [4/7] shader split (0:34): 80,274 shaders` (unchanged),
  `✓ [5/7] Vulkan shaders (5:34): 80,274 of 80,274 shaders, 531 MB`,
  `✓ [6/7] host (0:12): 2.3 MB`, `✓ [7/7] data pack (0:00): 39 files, 0.6 GB`,
  `done: /data/user/0/com.nx.arm/files/ports/ResidentEvil6-data`, **0 `[RED]` lines** in the run and
  0 in `logs/{shader_split,android_shaders,android_host,crash}.log` (crash.log is the old 09:22 trace
  and was not rewritten). The pack has `env.txt`, `nx2a-data.json` (39 files, 649,463,321 bytes,
  name "Resident Evil 6"), `profile/01002A000CD48000/` (with the `ipa` row), `mods/` (the three
  patched modules) and `shaders.dmsv` (557,087,320 bytes); `du -sh`: 621 MB. (This app-mode pack lists
  its inventory in `nx2a-data.json`, not in a `manifest.json` - the plan's wording was the older
  pack layout.)
- [ ] 3. Tick stage 1 in the Lifecycle and hand the game to the player for its first launch from the
  game page (this uid cannot start an activity) - verify: the player's run log in the pack folder
  (`log.txt`) and a line in this case file.
  **Handover done, evidence pending**: stage 1 is ticked in the Lifecycle, the pack sits in
  `ports/ResidentEvil6-data` and the case says the next step is the player's launch. The item stays
  unticked until the player's own `ports/ResidentEvil6-data/log.txt` exists - that run is stage 2
  and is not something this uid can produce.

Verification of the entry: the keys the run needs are in the profile, `app_stem()` resolves the pack
name without a KeyError, all seven stages pass in one run with 0 `[RED]` lines, 3/7-6/7 are exactly
what they were (4/7 still 80,274 shaders, 5/7 80,274 of 80,274), and the pack folder
`ports/ResidentEvil6-data` is written with `nx2a-data.json` naming it "Resident Evil 6". The stop
this entry was written for (7/7 KeyError) is gone. No App-section key other than `ipa` was needed:
`app_category` is parity, `zip_store` is not read on this path.

Config: `01002A000CD48000--20261202-081753`, 13 content files, `record` digest `a018b0563fd93c12`
(manifest `files`): `profile/01002A000CD48000/README.md`, `android.tsv`, `bf_want.tsv`, `game.tsv`
(the changed one - `ipa` + `app_category`), `pso_manifest.tsv`, `pso_pairs.tsv`, `shader_facts.tsv`,
`shader_files.tsv`, `shader_map.tsv`, `shader_map.tsv.conflicts.tsv`, `shader_pairs.tsv`,
`overlay/nxnative/dm/gfx/tools/shader_split.py`, `overlay/nxnative/dm/tools/patch_nso.py`.

## Upstream search
- 2026-12-02 (fix phase, 7/7) no upstream search was made for this one: the fix is a profile row, not
  an engine rule - `ipa` is the App section the iOS packager's generator
  (`nxnative/scripts/build_ipa_from_nsp.py:782`) writes for every game, and no fork can carry this
  game's missing row for it. Nothing to take from the corpus; the profile's provenance stays
  the source project #655 as recorded in the manifest.
- 2026-12-02 (fix phase, shader split) no new upstream search was needed: the diagnosis phase had
  searched the knowledge base and GitHub for this shape and found nothing to take (line below); the
  fix here is the ARC v7 reader taking its entry width from the table, new code in this fork. The
  the source project line's **#653** already carries the same finding for its own fork - that is the
  offer to cite when this fork sends it upstream (stage 5).
- 2026-12-02 searched the knowledge base and the upstream for the ARC stop (`memory_search.py`
  `--corpus case` / `--corpus doc` / `--corpus pr` / `--corpus issue`, keywords: "MT Framework ARC
  shader SPK archive", "ARC v7 entry 0x50 path 64 zlib -5", "zlib error -5 ARC member truncated",
  "ARC entry stride 0x90"): **no case, PR or issue describes the ARC v7 entry width** - the
  knowledge base's `shader-split.md` container table lists "SPK (Capcom MT): shader package in an
  ARC archive - reader here: yes - upstream: -" (no number), and its list of what the split gets
  wrong names #386 / #403 / #402 only. The PR matches the search returned (Heaps PAK #353, Trails
  in the Sky the 2nd #411, `vm_region_64` #251) are other engines. No upstream fix to take; this is
  a rule to write here and offer upstream.
  Note: the the source project line's own #653 solves the same thing for **its** fork (the README's
  shader step needs it); this fork's `shader_split.py` has no such PR in the corpus.
- 2026-12-02 (fix phase) no new upstream search was made: the diagnosis phase already searched the
  knowledge base and GitHub for this shape and found nothing (lines below), and the fix here is
  new code in `jump_offsets()`, not a port of an existing patch. It is a candidate to offer upstream
  as "one more jump-table shape" once it has been tried on more modules (stage 5).
- 2026-12-02 searched the knowledge base (`memory_search.py`: `--corpus case`, `--corpus doc`,
  `--corpus pr`, `--corpus issue`; keywords: "rewrite stage subst fail CASPAL", "jump table",
  "jump table br x18 shape assertion", "bounds check more than 16 instructions before br x18",
  "--layer rewriter", `--game 01002A000CD48000`): no case for Resident Evil 6 or this title ID
  anywhere; the only upstream case with the same assert text is **shirai91#413** (Layton's Mystery
  Journey DX, `AssertionError: jump table 1eb2e0`, fork column `yes`) - and that one is the
  `and x18, xN, #0xffffffff` zero-extension form, which **this fork already carries** (the comment
  in `jump_offsets()` names `Layton's Mystery Journey DX main+0x1eb2e0`). Carried, therefore not
  our cause. **shirai91#69** (fork column `yes`) is the exclusive-window copy for CAS sequences -
  carried (`site_window()`, `retry_block()`, `site_retry_window()`); not our cause. **shirai91#423**
  (window exit stubs) - carried. **nx2androidX#19** (`subst fail 10`, CASPAL) is `subst()`
  (`patch_nso.py:166`), a different assert; not our cause.
- 2026-12-02 searched GitHub through `tools/upstream_pr.py` (the network answered; keywords:
  "rewriter jump table bounds check beyond the 16-instruction window br x18" - nothing;
  "AssertionError jump table" - `shirai91/nx2android#24`, `seedds/nxnative#3210` (Blade II,
  `jump table 2932fec`), `seedds/nxnative#869` (Torchlight 2, `jump table 19e0a6c`), all open and
  all on other games with other shapes; "jump table context window bounds check" - unrelated).
  **No upstream PR or issue describes this shape** (a bounds check farther back than the 16
  instructions the offset-table recogniser searches), so there is no ready-made fix to take: this
  is one to write here and offer upstream as the "one more shape" rule.

## Timeline
- 2026-12-02 09:33 (fix phase, 7/7) port run with the config and the `ipa` row (`$TMPDIR/port_fix7.log`,
  RC 0, 09:33:06 -> 09:39:44): `✓ [3/7] rewrite (reused)`, `✓ [4/7] shader split (0:34): 80,274`,
  `✓ [5/7] Vulkan shaders (5:34): 80,274 of 80,274, 531 MB`, `✓ [6/7] host (0:12): 2.3 MB`,
  `✓ [7/7] data pack (0:00): 39 files, 0.6 GB`, `done: .../ports/ResidentEvil6-data`, 0 `[RED]`.
  The pack is 621 MB on disk, names itself "Resident Evil 6" in `nx2a-data.json` (39 files,
  649,463,321 bytes, `built_from` this config, digest `a018b0563fd93c12`). The 7/7 entry closed as
  fixed; stage 1 ticked, the case moved to stage 2 (the player's first launch).
- 2026-12-02 (fix phase, 7/7) the player confirmed the plan. Added the App section to the config's
  `profile/01002A000CD48000/game.tsv` - `ipa	ResidentEvil6.ipa` and
  `app_category	public.app-category.games` under `# ---- App ----`. The value is the one the NSP
  script's provisional profile for this game carried, in the form every ported profile under
  `$NX2A_HOME/profiles/` uses (`GraveyardKeeper2.ipa` + `public.app-category.games`).
  `config_write.py start` reused `01002A000CD48000--20261202-081753`; the games loader with
  `DM_GAMES_DIR=<config>/profile DM_GAMES_FIRST=1` reads `ipa = ResidentEvil6.ipa`, and
  `porter.pipeline.app_stem()` gives `ResidentEvil6` -> pack `ResidentEvil6-data`. `record`: 13
  content files, same set, digest `a018b0563fd93c12` (was `71f8133be12c93cc`), both overlays still
  base ref `exact` (`46512fa8...`, `de212286...`). Now running the port with the same config.
- 2026-12-02 09:13 (fix phase, shader split) copied the tool tree's
  `nxnative/dm/gfx/tools/shader_split.py` into the config's overlay, added `mtarc_pathlen()` and the
  three changed lines of `mtarc_members()`; `record` took it (12 -> 13 content files, digest
  `71f8133be12c93cc`, base ref `exact` on `46512fa8...`).
- 2026-12-02 09:14 step 1 check on the overlay copy itself: `Collection.arc` 532 members (entry 198
  inflating to `0x10`), `GameStage.arc` `plen 0x40` -> 423,860,460 bytes `SPK\0`, a synthetic 0x90
  table read at `plen 0x80`, the 0x40 width rejecting it, and a corrupt table red-lining - `STEP1:
  PASS` (`$TMPDIR/step1_check.log`).
- 2026-12-02 09:16 port run with the merged config: `✓ [3/7] rewrite (reused)`, `✓ [4/7] shader
  split (0:33): 80,274 shaders` (0 `[RED]`, tables equal to the profile's), `✓ [5/7] Vulkan shaders
  (5:09): 80,274 of 80,274 shaders, 531 MB`, `✓ [6/7] host (0:13): 2.3 MB`, then `✗ [7/7] data
  pack (0:00)` with `KeyError: ... game.tsv has no key ipa` (`$TMPDIR/port_step2.log`).
- 2026-12-02 09:30 the shader entry closed as fixed; the 7/7 stop opened as a new entry (status:
  pending approval, the `ipa` row of the profile) with the measurement it needs. No pack yet, so no
  launch: the first run is the player's own from the game page.
- 2026-12-02 08:44 merged the two build configs into `01002A000CD48000--20261202-081753` (rewrite
  overlay + the 11 the converted profile tables = 12 files, `record` clean, digest `d8726db0...`); the
  profile-only folder `01002A000CD48000--imported-r655` moved to `nx2a/configs-archive/` (kept, not
  deleted). Checked the version question by measurement: the phone's update is `v131072` with the
  build IDs and shader tables the 2.0.0 profile registers, so the profile applies; only `android.tsv`
  is this phone's own survey.
- 2026-12-02 08:57 port run with the merged config: `✓ [3/7] rewrite (0:38)` then `✗ [4/7] shader
  split (0:02)`, 8 children fail in `mtarc_members` - same stop, profile loaded (no derived profile).
- 2026-12-02 09:00 found the cause: this game's ARC v7 entries are 0x50 bytes (0x40-byte paths), the
  reader's are 0x90 (0x80-byte paths); scanned all 3213 `.arc` of the RomFS - 3213 fail at 0x90,
  3213 pass at 0x50. Not a truncated dump.
- 2026-12-02 09:05 a scratch `shader_split.py` with the entry width from the table splits the RomFS
  to completion: `shaders: 80274 (pixel 40137, vertex 40137)`, 0 red lines, tables identical to the
  merged profile's. Plan written into the open entry (status: pending approval). Waiting for the
  player's confirmation.
- 2026-12-02 case opened. Build `95d58551-7722-4242-a0b2-b5a8fd77cacc` fails at stage 3/7 (rewrite)
  after 168 s with `AssertionError: jump table 7a352c` on `main`; the `[RED]` line builds.py calls
  the first error is the survey's provisional-profile warning, not the stop.
- 2026-12-02 disassembled the site: the offset-table form with its `cmp` 22 instructions before the
  `br x18` because the case handlers' pointer setup sits in between; the recogniser's window is 16.
  A scratch probe confirms a 32-instruction last attempt recognises it and yields the four landing
  pads inside the function.
- 2026-12-02 searched the knowledge base and GitHub: no case or PR for this shape; the one upstream
  case with the same assert (#413) is a different form and is already in this fork. The plan above
  is written and waits for the player's approval.
- 2026-12-02 (fix phase) the player approved the plan; the fix is being carried out in config
  `01002A000CD48000--20261202-081753`.
- 2026-12-02 08:0x census on `main` (throwaway copy): 9 `br x18` sites rewritten by the existing
  forms, exactly one rejected - `7a352c`, `cmp` 11 instructions before the `ldrsw` / 22 before the
  `br`, `n 4`, and the wide form accepts it with its four landing-pad targets inside the function.
- 2026-12-02 08:17 config `01002A000CD48000--20261202-081753` started (a fresh AI-fix config; the
  the imported profile archive was left alone), the rewriter copied into its overlay, the `wide` last
  attempt added (diff: `jump_offsets()` plus one call line), and `record` taken.
- 2026-12-02 08:20 census with the new rule: 0 rejected sites, `br 10`, same `patch`/`slot_refs`
  numbers as the real build; byte-identical guard on `sdk` and `subsdk0` passed (both sha256 match
  the failed run's `*.patched.bin`, stat lines unchanged).
- 2026-12-02 08:21 port run with the config: `✓ [3/7] rewrite (0:54): main, subsdk0, sdk`,
  `main.patched.bin` 54.5 MB written, then `✗ [4/7] shader split (0:04)` - a new, unrelated stop
  (MT Framework ARC member's zlib stream). Case entry closed as fixed; the shader stop opened as
  the entry above.

## Case index row
{"number": "case-01002A000CD48000-profile-ipa-row", "title": "fix(profile): add the App section (ipa, app_category) a merged profile from another emulator line lacks, so the 7/7 data pack stage can name the pack", "symptom": "build", "game": "Resident Evil 6", "ids": "01002A000CD48000", "files": ["profile/01002A000CD48000/game.tsv"], "summary": "The 7/7 data pack stage died in 0 s with KeyError 'game.tsv has no key ipa' because app_stem() (porter/pipeline.py:108) reads the profile's iOS IPA name with no default and the the source project profile merged into the config kept no App section; adding `ipa ResidentEvil6.ipa` (+ `app_category public.app-category.games`) to the config's game.tsv made all seven stages pass and wrote ports/ResidentEvil6-data (621 MB, 39 files)."}
{"number": "case-01002A000CD48000-arc-v7-entry-width", "title": "fix(shader-split): take the MT Framework ARC v7 entry width from the table (0x50 entries, 0x40-byte paths)", "symptom": "build", "game": "Resident Evil 6", "ids": "01002A000CD48000", "files": ["overlay/nxnative/dm/gfx/tools/shader_split.py"], "summary": "The shader split (4/7) died with zlib.error -5 in mtarc_members() because the ARC v7 reader hard-codes 0x90-byte entries (path[128]) while this game uses 0x50-byte entries (path[64]); mtarc_pathlen() now takes the width from the table (0x40 then 0x80, every entry validated, a red line when neither fits), the whole 3213-archive RomFS reads, the split yields 80,274 shaders with 0 red lines and tables equal to the profile's."}
{"number": "case-01002A000CD48000-br-x18-wide-window", "title": "fix(rewriter): recognise a br x18 offset table whose bounds check sits beyond the 16-instruction window", "symptom": "build", "game": "Resident Evil 6", "ids": "01002A000CD48000", "files": ["overlay/nxnative/dm/tools/patch_nso.py"], "summary": "The rewrite stage died at AssertionError: jump table 7a352c on main because the offset-table recogniser's 16-instruction window did not reach the cmp (22 instructions back, behind the case handlers' pointer setup); a wide 32-instruction last attempt with the far_base guards now recognises it and the whole module rewrites, with sdk/subsdk0 byte-identical."}
