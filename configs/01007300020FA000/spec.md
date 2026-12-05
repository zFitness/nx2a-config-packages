# ASTRAL CHAIN (01007300020FA000) case file

## Current state

Fixed and built. The first port attempt (build `097058c8-0e7e-4f7e-88dc-46df131cc10c`,
2026-12-01 17:41, 60 s) reached the rewrite stage and stopped there: `patch_nso.py` asserted on
`main` in `site_window` while emitting an exit stub (`B()` range check), `[RED] patch_nso.py exit
code 1 on main`, no data pack.

After the fix the whole port runs through: `[3/7] rewrite` in 20 s (no `[RED]`), `[4/7] shader
split` (1,348 shaders), `[5/7] Vulkan shaders` (1,348 of 1,348), `[6/7] host`, `[7/7] data pack` -
`done: /data/user/0/com.nx.arm/files/ports/AstralChain-data` (31 files). `mods/main.fixups.tsv`
carries the intended layout (`PATCH_OFF -0x2000000`, `KEY_PAGE_OFF 0xcce8000`, `IMAGE_SIZE
0xccf0000`, `FPS_STATE_OFF 0xccec000`, 112 frame-step cuts). Nothing has been launched yet, so
the game is at stage 2: it builds, it does not yet have a run behind it.

The cause is not a window shape: the profile carries a frame-step patch for this exact `main`
build, and that patch moves the whole patch area 215 MB above the module base, out of the reach of
the ±128 MB `b`. One line in `patch_nso.py` does the moving; the layout it produces is the one the
Mac side documents (helpers before the base, state page after the key page, `IMAGE_SIZE 0xccf0000`).

## Lifecycle

Current stage: 2 (it runs)
- [x] stage 0 - assets and identification: the card `.nsp` is read, update 1.0.1 (v65536) found,
      `main` (build `4b159f0f7a360669738390ee8657b4f0`) and `sdk` identified, profile imported and
      applied (the build's own log lines 6-8)
- [x] stage 1 - it builds: the rewrite stage passes on `main` (and on `sdk`) after the fix, and the
      port produces the data pack `ports/AstralChain-data` with `mods/main.patched.bin` (the run log
      `port-run.log` in this folder, `[3/7] rewrite` at 18:05:45 with no `[RED]`)
- [x] stage 2 - it runs correctly: the player launched it and reports "没问题了，能进游戏了"; the
      pack log holds 172.6 s / ~7,000 frames with 0 crash lines, `module main loads from
      …/mods/main.patched.bin` (line 5) and `main: frame step in whole vsyncs decided by the host,
      capped at 60 fps` (line 39) - the two on-device lines of plan item 4, both as intended, no
      `frame step state page out of range`. Open numbers, not a case yet: 670 `[longframe]` lines of
      ~7,000 frames, the frame-step probe gave up at present 6964 (CPU -1% on performance cores) and
      the last windows fall to hold 2 ("window frame rate 30 fps"), and one `[RED] [vk] cube view
      refused` at 110.2 s (1024x1024 format 0x8e, 11 levels)
- [ ] stage 3 - performance and stability: untested on the device
- [ ] stage 4 - the player confirms it is playable: untested
- [ ] stage 5 - it can go upstream: nothing proposed there yet

## Build problems

### 2026-12-01 the rewrite stage asserts in `site_window`: the frame-step patch moves the patch area 215 MB from the text (status: fixed) [stage 1]

Symptom: the port stops at stage 4/8 (rewrite) after 60 s. `main` is analysed to the end (385/385
pieces) and then `patch_nso.py` dies:

```
Traceback (most recent call last):
  File ".../dm/tools/patch_nso.py", line 873, in <module>
    st, lo, hi = site_window(wseg); stat('window'); put_branch(lo, st)
  File ".../dm/tools/patch_nso.py", line 405, in site_window
    emit(STRX(S, T)); emit(LDP(S, T, 31, -16)); emit(B(here(), t)); emit(NOP)
  File ".../dm/tools/nso_asm.py", line 4, in B
    off = to - frm; assert -(1 << 27) <= off < (1 << 27) and off % 4 == 0
AssertionError
[RED] patch_nso.py exit code 1 on main
```

`main` is rewritten with `sdk`; `sdk` finishes in the same run (`patch 484024 PATCH_OFF 0xc80000`).
No data pack.

Cause: this `main` needs the patch area **before** the module base (`FAR`): its data ends at
`0xdc4870` and it declares `0xbf21790` of bss, so an appended patch area would start at
`0xccf0000` - past the 112 MB limit of `NEAR_PATCH_OFF`. `FAR` therefore sets
`PATCH_OFF = -FRONT = -0x2000000`, which is correct and within reach of the whole 10.06 MB text
(`TEXT_END 0xa0e7d0`).

But the imported profile's `patches.py` registers `FRAME_STEP` for exactly this build
(`4b159f0f7a360669738390ee8657b4f0`), 112 stubs and a state page. The frame-step block then does

```python
if BUILD_ID in PATCHES['FRAME_STEP'] and NAME == 'main':
    FS_STATE_OFF = KEY_PAGE_OFF + 0x4000                  # 0xccec000
    PATCH_OFF = max(PATCH_OFF, (FS_STATE_OFF + 0x4000 + 0xFFFF) & ~0xFFFF)   # -> 0xccf0000, positive
```

`max()` overwrites the negative front placement with the address after the state page, so the patch
area lands at `+0xccf0000` (215 MB) while the text stays at 0-10.5 MB. Every stub in the module is
then ~209 MB away from the site it returns to - beyond `B()`'s ±128 MB - and the first window in
address order (`0x5785ac`, an `ldaxp`/`stlxp` pair in an exclusive loop) is where it surfaces:

```
STUB win 0x5785ac - 0x5785b4  target 0x5785b8  frm 0xccf0030  off -0xc777a78   (< -0x8000000: assert)
```

The assert at the frame-step block that would have caught this combination is
`assert not FAR and ...` (line 943). It is never reached: the windows are emitted at line 873,
before it. So `FAR` + `FRAME_STEP` is refused by this fork in writing and crashes first in practice.

The loader side already supports the intended layout, so no host change is needed: `read_layout`
accepts a negative `PATCH_OFF` when `IMAGE_SIZE` covers the key page, `map_image`'s `FAR` branch
maps `pre + image_size` anonymous read-write and seals only text and patch area, and
`install_fps_state` asks `fps_state_off + 0x40 <= m->size` and
`fps_state_off >= key_page_off + key_page_size` - a state page after the key page at
`0xccec000` with `IMAGE_SIZE 0xccf0000` satisfies both (0xccec040 <= 0xccf0000).

Evidence (all read from this build's own files):

- `builds/097058c8-0e7e-4f7e-88dc-46df131cc10c/log.txt`: `▶ 阶段 4/8：rewrite`, `rewrite main,
  sdk`, `sdk` progress to 509/511 pieces, then the traceback, `[RED] 退出 1`,
  `移植结束（没有产物）`.
- `work/01007300020FA000_build/logs/rewrite_main.log`: `progress: 0.7 MB of 0.7 MB (385/385
  pieces)` (the whole of `main` analysed, so the shapes are all resolvable - this is not a
  jump-table or window-shape abort), then the same traceback.
- `work/01007300020FA000_build/logs/rewrite_sdk.log`, last line: `sdk {'window': 7, ... 'patch
  484024 PATCH_OFF 0xc80000 ...}` - the same rewriter, a module that is not `FAR` and has no frame
  step, completes; `android/patched_v65536_android.partial/sdk.patched.bin` exists.
- `main`'s header: text size `0xa0e7d0`, data `fo 0x74c64d`, bss `0xbf21790` -> `NEAR_PATCH_OFF
  0xccf0000 > 0x7000000` -> `FAR`.
- The profile that supplies the frame step: `profiles/01007300020FA000/patches.py` line 91
  `FRAME_STEP = {'4b159f0f7a360669738390ee8657b4f0': frame_step}`, 798 lines, 112 sites; its
  README says the same layout in prose ("helpers sit before the module base; frame state is at
  `main+0xccec000`, image size `0xccf0000`").
- Reproduced (the player's `patches.py` copied to `dm/games/01007300020FA000`, the build's own
  staging step, then `DM_TARGET=android python3 dm/tools/patch_nso.py
  <work>/extract/v65536/ExeFS/main <out> main`): the identical traceback, line for line.
- Instrumented scratch copy (`$TMPDIR/instr/p.py`): `DBG PATCH_OFF 0xccf0000 FRONT 0x2000000 FAR
  True BIG_TEXT False FS_STATE_OFF 0xccec000 TEXT_END 0xa0e7d0`, then the first stub
  `0x5785ac -> 0x5785b8 off -0xc777a78`. `BIG_TEXT` is false, so the frame-step rerun path
  (`DM_PATCH_FRONT`) does not engage either.
- Disassembly of the failing window (original `main`, the exclusive loop it belongs to):
  ```
  0x005785a8  add      x16, x11, #0x10
  0x005785ac  ldaxp    x15, x17, [x16]      <- window start (the stub's return target is 0x5785b8)
  0x005785b0  stlxp    w18, x15, x17, [x16]
  0x005785b4  cbnz     w18, #0x5785a8
  0x005785b8  add      x16, x11, #0x10      <- fall-through
  ```
- Probe of the proposed change on a scratch copy (`$TMPDIR/instr/p2.py`): the whole of `main`
  rewrites, `main {'window': 29, 'plain': 5194, ..., 'frame_step': 112, 'spin': 33} cuts 112 ...
  patch 249892 PATCH_OFF -0x2000000`; its fixups are `PATCH_OFF -0x2000000`, `KEY_PAGE_OFF
  0xcce8000`, `IMAGE_SIZE 0xccf0000`, `FILE_IMAGE_LEN 0xdc8000`, `FPS_STATE_OFF 0xccec000`, key
  page inside `IMAGE_SIZE`, 112 frame-step rows in `cuts.tsv`, 29 `W` rows in `sites.tsv`.
- Reach census of that probe: 46 stubs, offsets `+0x25784f8`..`+0x29f112c`, all well inside
  `0x8000000`; the patch area (249892 B) fits the 32 MB front gap
  (`len(patch) <= FRONT - 0x4000`).
- No closed case in this phone's corpus has this shape (searched: "frame step state page patch area
  before base bss assertion"); the nearest is 010001C01D662000 (a jump-table assert, same stage,
  different cause).

Proposed fix (engine, `nxnative/dm/tools/patch_nso.py`; FAR-only, so every module that rewrote
before keeps byte-identical output):

1. In the frame-step block, keep the front placement when `FAR`: the state page joins the image
   (`IMAGE_SIZE = FS_STATE_OFF + 0x4000`) instead of pulling the patch area out of the front.
2. Relax the `frame step state page` assert to the front layout (state page after the key page,
   `FS_STATE_OFF + 0x40 <= IMAGE_SIZE` when `FAR`; the current form when not).

Alternative, if the player prefers the upstream direction: backport PR shirai91#416 (relay
branches for a site whose stub is out of `B`'s reach) - the same class of failure, but a much
larger change that touches every stub emitter, and it does not shorten the 209 MB distance.

Workaround without code, if the player wants to see the game run first: remove `patches.py` from
`profiles/01007300020FA000` (the rewriter then has no frame step, `PATCH_OFF` stays `-0x2000000`
and `main` rewrites - verified by the first repro run). The game then runs at its own frame rate
with no frame-step patch, and the 112 cuts are gone with it.

Plan:
- [x] 1. In the `FRAME_STEP` block of `patch_nso.py`, replace the unconditional
      `PATCH_OFF = max(PATCH_OFF, ...)` with `if FAR: IMAGE_SIZE = FS_STATE_OFF + 0x4000`
      else the present `max()` line - verify: `DM_TARGET=android patch_nso.py <main> <out> main`
      runs to the end and prints `PATCH_OFF -0x2000000` with `'frame_step': 112`
      DONE (2026-12-01 17:58): the run ends exit 0, last line `main {'window': 29, 'plain': 5194,
      ..., 'frame_step': 112, 'spin': 33} cuts 112 ... patch 249892 PATCH_OFF -0x2000000`
      (the same shape as the diagnosis probe: no assertion, full 385/385 pieces).
- [x] 2. Rewrite the `frame step state page` assert for the front layout
      (`FS_STATE_OFF % 0x1000 == 0`, `FS_STATE_OFF >= KEY_PAGE_OFF + KEY_PAGE_SIZE`,
      `FS_STATE_OFF + 0x40 <= (IMAGE_SIZE if FAR else PATCH_OFF)`, drop `not FAR`) - verify: the
      assert passes and `main.fixups.tsv` carries `FPS_STATE_OFF 0xccec000` with `IMAGE_SIZE
      0xccf0000` and `KEY_PAGE_OFF 0xcce8000`
      DONE (2026-12-01 17:58): the assert passes. The fixups are exactly that layout: `PATCH_OFF
      -0x2000000`, `KEY_PAGE_OFF 0xcce8000`, `IMAGE_SIZE 0xccf0000`, `FILE_IMAGE_LEN 0xdc8000`,
      `FPS_STATE_OFF 0xccec000`.
- [x] 3. Confirm the reach margin after the change, not just the absence of the assert: take every
      stub offset (the `W` rows' exit stubs, the `S`/`J`/`T` stub addresses and the frame-step
      remotes) and check each against ±0x8000000 - verify: the largest is `+0x29f112c` (or lower),
      i.e. a margin of >100 MB; if a module ever exceeds it, the case needs the relay plan (#416)
      DONE (2026-12-01 18:00): every `B`/`BL` of the run recorded in a wrapper around `nso_asm`
      (`$TMPDIR/reach/probe.py`, 11714 branches incl. the exit stubs, the spin stubs and the 112
      frame-step remotes): largest `abs` is `-0x29f1150` (a frame-step stub, site `0x9f1938` to
      stub `-0x1fff818`), positive worst `+0x29f112c`, i.e. 43.9 MB against the 134.2 MB limit,
      a margin of 86 MB - matches the diagnosis probe line for line.
- [x] 4. Read `host/loader.c`'s `FAR` path against the new fixups (`read_layout` negative
      `PATCH_OFF` condition, `map_image` `pre + image_size` mapping, `install_fps_state` range
      check) and confirm no host change - verify: on the device the log shows `module main loads
      from ...`, no `frame step state page out of range`, and `main: frame step in whole vsyncs
      decided by the host, capped at 60 fps`
      DONE (2026-12-01 18:02), no host change, checked line by line: `read_layout` accepts a
      negative `PATCH_OFF` because `key_page_off + key_page_size (0xcce8000 + 0x4000)` is `<=
      image_size (0xccf0000)`; `map_image` takes its `patch_off < 0` branch, maps `pre + image_size
      + MODULE_SLACK` anonymous read-write and seals only `[0, text_end)` and the patch area, so
      the state page at `0xccec000` stays read-write; `install_key_page` writes and then
      read-seals the key page and calls `install_fps_state`, whose check
      (`fps_state_off + 0x40 <= size`, `fps_state_off >= key_page_off + key_page_size`) passes
      (`0xccec040 <= 0xccf0000`, `0xccec000 >= 0xccec000`); the patch area (249892 B) fits the
      `pre` gap check. Only the two on-device log lines of the verify remain, and they need a
      launch (stage 2), not a build.
- [x] 5. Regression on a non-`FAR` build that has `FRAME_STEP` (another profile's `main` from the
      device's profiles) with the original and the fixed rewriter - verify: `patched.bin`,
      `fixups.tsv` and `sites.tsv` are byte-identical, so the old layout is untouched
      DONE (2026-12-01 18:04), byte-identical, with a note. No other game on the device holds
      both an extracted `main` and a `FRAME_STEP` entry for its build ID: 8 profiles carry
      `FRAME_STEP`, none of their games is extracted here (all 13 extracted `main`s were checked
      against all 8 build IDs). So the non-`FAR` path was exercised on this `main` with its `bss`
      header field cut to `0x1000` (`NEAR_PATCH_OFF 0xdd0000`, same build ID, so the profile's
      112 frame-step stubs still apply) - that is the exact `else` branch every existing
      frame-step game takes. Original rewriter vs fixed rewriter: `patched.bin`, `fixups.tsv`,
      `sites.tsv`, `cuts.tsv`, `gates.tsv`, `obs.tsv` all byte-identical, `PATCH_OFF 0xdd0000`,
      `FPS_STATE_OFF 0xdcc000` in both. Additionally the untouched paths (this build's `sdk`, a
      real non-`FAR` `main` without a frame step, 01006C5015E84000 `v0`) came out byte-identical
      too.
- [x] 6. Re-run the port of this title (`python3 -m porter port <the .nsp>`) - verify: the log
      passes `[3/7] rewrite` with no `[RED] patch_nso.py`, the run continues into the shader split,
      and `main.patched.bin` in the build workspace has the `FPS_STATE_OFF` row
      DONE (2026-12-01 18:06): the port runs to the end, `done: /data/user/0/com.nx.arm/files/
      ports/AstralChain-data` (31 files). `[3/7] rewrite` took 20 s with no `[RED] patch_nso.py`,
      the run went through `[4/7] shader split` (1,348 shaders), `[5/7] Vulkan shaders` (1,348 of
      1,348), `[6/7] host` and `[7/7] data pack`. `mods/main.fixups.tsv` in the pack carries
      `FPS_STATE_OFF 0xccec000` with `PATCH_OFF -0x2000000`, `IMAGE_SIZE 0xccf0000`; the whole log
      is kept as `port-run.log` in this folder.

## Upstream search

- 2026-12-01 searched the knowledge base (all four corpora) instead of GitHub, which the phone often
  cannot reach: `--corpus case "frame step state page patch area before base bss assertion"` (no
  case of this shape; 010001C01D662000 is the nearest, a different assert), `--corpus doc "the
  rewriter assertion jump table"` (build-failures.md "## The rewriter": the assert is the rewriter's
  unknown shape, but its cause here is a placement bug, not a shape), `--corpus pr "patch area
  before the base B reach stub too far relay"`, `--corpus issue "rewriter assertion patch area
  before base frame step"`.
- Found: **shirai91#416, "feat(rewriter): relay branches for a main whose text is beyond B's
  reach"** - the same failure class (a stub more than ±128 MB from its site because the patch area
  sits before the base; its trigger is 187 MB of text, ours is a patch area pushed past the text).
  It is not in this fork (`grep relay patch_nso.py|nso_asm.py`: nothing). The upstream's own
  arrangement for the frame-step state page is the one this case proposes (the profile's README
  documents it: helpers before the base, state page `main+0xccec000`, image size `0xccf0000`).
- Live `tools/upstream_pr.py` was not needed: the corpus answered the class question; the numbers
  and the fix come from this build.

## Timeline

- 2026-12-01 17:50 case opened. Build `097058c8` read: the rewrite stage asserts on `main` in
  `site_window`; `sdk` finished. Cause found in one pass: the profile's frame-step patch makes
  `patch_nso.py` move the patch area to `+0xccf0000` in a `FAR` module whose text ends at
  `0xa0e7d0`, so every stub is ~209 MB from its site. Reproduced and fixed in a scratch copy;
  the plan is written and waits for the player.
- 2026-12-01 17:52 for the repro the player's `profiles/01007300020FA000/patches.py` was staged
  into `dm/games/01007300020FA000` (the build's own step; the folder is absent between builds)
  and the extracted `main` was rewritten with it - the identical traceback, then with the probe
  change a complete run. Note for the fix phase: `dm/games/01007300020FA000` and the workspace
  `extract/` are still needed for the verification.
- 2026-12-01 17:55 fix phase, the player confirmed. Original `patch_nso.py` kept in
  `orig/nxnative/dm/tools/`; the frame-step placement and its assert changed (FAR keeps the front
  placement, `IMAGE_SIZE` grows over the state page).
- 2026-12-01 18:00 items 1-3 verified: rewrite exit 0, `PATCH_OFF -0x2000000` with `frame_step
  112`, the fixups carry the intended layout, and every branch of the run is at most 43.9 MB from
  its site (86 MB of margin).
- 2026-12-01 18:04 item 4 (no host change; the loader's `FAR` path accepts the layout) and item 5
  (byte-identical on the non-`FAR` path; no other frame-step game is extracted on this device, so
  the branch was exercised on the same `main` with its `bss` field cut to `0x1000`).
- 2026-12-01 18:06 item 6: the port of the title runs through and writes the data pack
  `ports/AstralChain-data` (31 files), rewrite 20 s without `[RED]`, shader split 1,348. Case
  fixed; the game is at stage 2 and waits for the first launch.

- 2026-12-01 18:12 first launch by the player: 172.6 s, no crash, frame step live and capped at
  60 fps; the player reports the game is reachable. Stage 2 ticked.

## Case index row
```json
{"number": "case-01007300020FA000-far-frame-step-front", "title": "fix(rewrite): keep the patch area before the base when a FRAME_STEP build is FAR", "symptom": "build", "game": "ASTRAL CHAIN", "ids": "01007300020FA000", "files": ["nxnative/dm/tools/patch_nso.py"], "summary": "The rewrite asserted in site_window (B beyond +/-128 MB) because the FRAME_STEP block overwrote the FAR front placement with max(), pushing the patch area 215 MB past the text; keeping the front placement and growing IMAGE_SIZE over the state page instead lets the module rewrite and the port build."}
```

## Notes for the fix phase

- The rewriter needs the game profile staged at `dm/games/01007300020FA000/patches.py` for the
  frame step to apply; the port stages it itself, a manual run does not.
- Run the rewriter with `DM_TARGET=android` and `PYTHONPATH` containing
  `/data/user/0/com.nx.arm/files/tool/pylibs` (the `lz4` module) - the porter does both.
- Do not touch `profiles/01007300020FA000/` (player data).

## Fix record

- changed: `nxnative/dm/tools/patch_nso.py` (in `files/`, original in
  `orig/nxnative/dm/tools/patch_nso.py`): the copied profile's byte-for-byte copy was kept, so the
  packer's diff shows the two changed blocks - the frame-step placement and its assert.
- host: no change (plan item 4).
- verification: `[3/7] rewrite` clean, the port produced the data pack, the run log is
  `port-run.log`. Byte-identical regressions in plan item 5.
