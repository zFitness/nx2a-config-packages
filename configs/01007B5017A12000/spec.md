# Sifu (01007B5017A12000) case file

## Current state
It builds. The rewriter assertion is gone: `main` rewrites to completion (43 windows, 6 of them the `adrp`
shape, `patch 4906744`) and the whole port runs through - `✓ [4/8] rewrite (6:35): main, subsdk0, sdk`,
UE shader decode, shader split (28,368), Vulkan shaders (28,652, 547 MB), host, data pack - and produces
`/data/user/0/com.nx.arm/files/ports/Sifu-data` (38 files, 0.7 GB, build run 2026-12-02 14:37-14:50 with the
config below). Nothing has run on the device yet, so the game's first frame is unmeasured; the two `[RED]`
lines left are profile warnings (provisional profile, no heap check), not failures.
Config: `01007B5017A12000--20261202-140456`.

## Lifecycle
Current stage: 2 (it builds but has not run yet)
- [x] stage 0 - assets and identification: identified and surveyed. Evidence: the log names base
      `Sifu[01007B5017A12000][1.11_641]`, update v1 `Sifu[01007B5017A12800][0.1][393216]`, DLC
      `Sifu[01007B5017A13001][0][2.1.0]`; the survey report and a provisional `game.tsv` were written
      (`work/01007B5017A12000_build/01007B5017A12000_survey/survey.md`, `.../profile/01007B5017A12000/game.tsv`).
      No shipped profile exists for this title (`profiles/01007B5017A12000/` is absent) - the survey's
      provisional one is what the build uses.
- [x] stage 1 - it builds: the `rewrite main` assertion is fixed and the whole port runs to a data pack.
      Evidence: `$TMPDIR/fix/item5_build.log` (`✓ [4/8] rewrite (6:35)`, no `[RED] patch_nso.py exit code`,
      `done: /data/user/0/com.nx.arm/files/ports/Sifu-data`), pack `mods/main.patched.bin` identical to the
      verified copy, `sdk`/`subsdk0` byte-identical to the pre-fix modules.
- [ ] stage 2 - it runs correctly: nothing runs yet. Expected next stops, none of them measured:
      the provisional profile guesses a 62 GB alias region (`mem_reserve 0x1030000000`) and a placeholder
      `build v1`; SDK 13 is not the host's converted SDK 16; the Unreal shaders sit in two paks and must
      be located before the shader stage.
- [ ] stage 3 - performance and stability: nothing to measure.
- [ ] stage 4 - the player confirms it is playable: not reached.
- [ ] stage 5 - it can go upstream: the rewriter change below is a core rule and is upstreamable once
      it is verified on this title and byte-identical on the modules that carry no such window.

## Build problems

### 2026-12-02 the rewriter asserts on an `adrp` inside an exclusive window in `main` (`main+0x2192900`) (status: fixed) [stage 1]
Symptom: build `64b78529-4c94-492f-b7ba-9870ec04ac63` stops at stage 5/9 `rewrite` with
`AssertionError: 0x2192900` from `patch_nso.py:401` in `site_window`, then
`[RED] patch_nso.py exit code 1 on main` and `[RED] 退出 1`; no product. `builds.py` names the stage
`rewrite (660s)`. The `[RED] provisional game profile` line at log line 26 is a warning the build
carries past, not the failure.

Cause: `find_windows()` (patch_nso.py:349) collects every exclusive (ldxr/ldaxr … stxr/stlxr) sequence
that mentions x18, because the guest's x18 has to be replaced by a load from the key page, and that load
cannot sit between the exclusive load and the store - so the whole window is copied into the patch area
and the x18 register is substituted with a stand-in register `S` loaded once in the prologue.
`site_window()` (patch_nso.py:364) then copies each window instruction **as it stands**, one word per
instruction, and asserts when one of them is PC-relative. Sifu's `main` has three such windows; the first
is at `main+0x21928f0`:

```
ldaxr  x9, [x18]              ; 0x21928f0  the atomic word is x18 itself
mov    w24, #0x4000000
cmp    x9, x21
b.ne   0x2192934              ; out of the window (clrex path)
adrp   x18, #0x967b000        ; 0x2192900  x18 re-materialised: the ThreadLocalRegion in the module's bss
add    x18, x18, #0xae0       ;           = 0x967bae0
adrp   x16, #0x8ff9000        ; 0x2192908  a global in bss
add    x16, x16, #0xa00
stlxr  w9, x8, [x18]
```

`adrp` is PC-relative: copied into the patch area (here `PATCH_OFF = -0x2000000`, i.e. before the base)
it would name the wrong page. That is the whole assertion - a new instruction shape, not a bad dump, not
a profile problem.

The assert's one-word-per-instruction assumption is what makes this more than a two-line change: the copy
layout is computed ahead of the body (`exits = copy0 + 4 * len(seg) + 16`, and in-window branch targets
`copy0 + (tgt - lo)`), so an instruction that expands to several words silently misplaces every exit stub
and every in-window branch. A prototype that only replaced the assert emitted a copy whose `b.ne` landed
on the *fall-through* stub instead of the branch-out stub - i.e. the compare-not-equal path would have
continued as if the store had succeeded, the same class of bug as the SMBW enqueue hang that #423 fixed.
So the layout has to be counted before the body is emitted.

Proposed fix: a core rule in the rewriter, `nxnative/dm/tools/patch_nso.py` (no per-game profile entry,
nothing about this title ID in it), in two parts:

1. `site_window()` counts the copy layout first - a map `at[]` from each window instruction's address to
   its address in the copy, and `exits` taken from the real size of the copied body - and takes in-window
   branch targets and exit stubs from that map instead of `copy0 + (tgt - lo)`. Behaviour is unchanged
   while every instruction is one word, which is what makes this step checkable on its own.
2. `adr` / `adrp` are materialised instead of copied: a `movz` plus three `movk` (always 4 words, so the
   count in step 1 is exact and cannot drift from what is emitted) into the substituted register `S` when
   the instruction writes x18, else into its own destination register. `adrp` gives the page base that the
   following `add` completes; `adr` gives the exact address. The same helper and the same
   `at += 4 * pcrel_words(x)` counting go into `site_retry_window()` (patch_nso.py:422), which already
   pre-computes a `pos[]` map and carries the same assertion.
   `bl` / `br` / `blr` / `ret` and a literal `ldr` inside a window keep their assertion: they are not this
   shape and no module here shows them.

Evidence:
- `builds.py --errors`: `rewrite (660s)`, first error `AssertionError: 0x2192900` (log.txt:227).
- The traceback's caller is line 873, the emission pass that runs *after* all analysis finished
  (`progress: ... (1633/1635 pieces)`), so the surviving assertion is not an unfinished disassembly.
- Census of `main` (`extract/v1/ExeFS/main`, 66 468 936 B; build ID `4a5d86da05a4e7bb…`), run on the
  rewriter's own window rule: 43 exclusive windows mention x18, and in them there are **6** `adrp` in
  **3** windows (`0x21928f0`, `0x2192a2c`, `0x2192b68`) and no other unsupported shape - no `adr`, no
  literal `ldr`, no `bl`/`br`/`blr`/`ret`. So this is one shape, six instructions, three windows.
- The three windows are the same code three times (an Unreal/allocator CAS on a global guarded by a
  re-materialised thread pointer); each one's `adrp x18` recomputes the *same* static bss address
  `0x967bae0`, so materialising the value is faithful: the guest code already assumes x18 equals that
  address there (the host's K18 slot starts at 0 and the guest sets x18 from the image itself,
  `thread.c` `guest_thread_init` / `loader.c`).
- Prototype, run from a scratch copy in `$TMPDIR` (the tool tree was not touched): with the two parts
  above, `patch_nso.py main` completes, `exit 0`, `window 43`, `patch 4906744` (48 bytes more = 6 `adrp`
  × 2 extra words), and `main.patched.bin` is written.
- Prototype copy disassembly at `-0x1fff8ac` (the window at `0x21928f0`): `ldaxr x9,[x0]` / `b.ne` to
  `0xfffffffffe000860` / `mov x0,#0xb000; movk x0,#0x967,lsl#16; … ; add x0,x0,#0xae0` (= `0x967bae0`) /
  `mov x16,#0x9000; movk x16,#0x8ff,lsl#16; … ; add x16,x16,#0xa00` (= `0x8ff9a00`) / `stlxr w9,x8,[x0]` /
  fall-through stub `b 0x2192914` / branch-out stub `b 0x2192934`. `b.ne` lands on the branch-out stub
  (the `clrex` path), not on the fall-through one.
- No regression: with the prototype, `subsdk0` and `sdk` rewrite **byte-identical** to the modules the
  failed build already produced (`sha256 8b38b5faae5292d1…` and `c04e4d0677c0028b…`, both matching
  `android/patched_v1_android.partial/`), i.e. the change only fires on a window that carries a
  PC-relative instruction.
- Upstream: no PR or issue has this shape (see "Upstream search"); the closest, #423 (a branch out of a
  window) is already in this fork - the fall-through-stub-first ordering in the code above is its work.

Plan:
- [x] 1. `patch_nso.py`: give `site_window()` the `at[]` copy-layout map and compute `exits` from the real
      body size (in-window branch targets and exit stubs come from `at[]`, `tgt == hi` keeps
      `exits - 16`) - verify: the rewrite of `sdk` and `subsdk0` is byte-identical to
      `android/patched_v1_android.partial/sdk.patched.bin` and `subsdk0.patched.bin`
      (`sha256 c04e4d0677c0028b…` and `8b38b5faae5292d1…`), and `main`'s rewrite still stops at the same
      `AssertionError: 0x2192900` with the same 43 windows.
      DONE 2026-12-02 14:06: `sdk` and `subsdk0` rewrite to `c04e4d0677c0028b…` and `8b38b5faae5292d1…`, byte-identical
      to the partial; `main` still stops at `AssertionError: 0x2192900` at the same point (1633/1635 pieces,
      emission pass) and the window census is unchanged (43 x18 windows, 6 `adrp` in them).
- [x] 2. `patch_nso.py`: add `pcrel_words()` + `emit_pcrel()` (movz + 3 movk of the computed value, into
      `S` when the instruction writes x18) and use them for `adr` / `adrp` in `site_window()`; keep the
      assert for `bl`/`br`/`blr`/`ret`/literal `ldr` - verify: `patch_nso.py main` exits 0, prints
      `window 43 … patch 4906744`, and writes `main.patched.bin`.
      DONE 2026-12-02 14:22: `main {'window': 43, 'pcrel': 699, 'plain': 73188, 'cond': 1003, 'sp': 4, 'br': 8, 'spin': 272}
      cuts 0 obs 0 patch 4906744 PATCH_OFF -0x2000000 slot_refs 75217 gates 272`, exit 0, `main.patched.bin`
      154 820 344 B written, no traceback - the same numbers the prototype produced. `sdk`/`subsdk0` stay
      byte-identical (`c04e4d0677c0028b…`, `8b38b5faae5292d1…`), so the change only fires on a window with a
      PC-relative instruction.
- [x] 3. `patch_nso.py`: the same `pcrel_words()` counting and `emit_pcrel()` in `site_retry_window()`
      (`at += 4 * pcrel_words(x)`, `elif m in ('adr','adrp')` before the assert) - verify: the census run
      still shows 0 retry windows in this `main` and the `sdk`/`subsdk0` identity check of item 1 holds
      (this is the same class of shape in the other copy routine).
      DONE 2026-12-02 14:31: `main` rewrites with exit 0, no `retry_window` key in the stats line (0 retry
      windows in this module, as before) and `main.patched.bin` is byte-identical to item 2's
      (`sha256 176f86413fb1b3a2…`), so the retry path changes nothing on this module; `sdk`/`subsdk0` stay
      `c04e4d0677c0028b…` / `8b38b5faae5292d1…`.
- [x] 4. Verify the three copies in the produced `main.patched.bin` (script over the patch area at
      `PATCH_OFF = -0x2000000`): each `b.ne` lands on the branch-out stub, each materialised pair plus
      the following `add` gives `0x967bae0` and `0x8ff9a00`, the fall-through stub is the first stub and
      branches to `0x2192914` / `0x2192a50` / `0x2192b8c` - verify: the disassembly listing matches.
      DONE 2026-12-02 14:35: script over `main.patched.bin` (`PATCH_OFF -0x2000000`, `FILE_IMAGE_LEN
      0x8ef8000`), RESULT PASS on all three copies (at `-0x1fff8c8`, `-0x1fff850`, `-0x1fff7d8`):
      `ldaxr x9,[x0]` reads the stand-in, `b.ne` lands on the branch-out stub (the second stub, `clrex`
      path), the materialised quads plus their `add` give `0x967bae0` and `0x8ff9a00`, `stlxr w9,x8,[x0]`
      stores through the stand-in, and the stubs come fall-through first (`b 0x2192914` / `0x2192a50` /
      `0x2192b8c`), branch-out second (`b 0x2192934` / `0x2192a70` / `0x2192bac`).
- [x] 5. Run the build again from the builds page (the rewriter is a build-time tool, so no runtime
      rebuild is involved): the port continues past stage 5/9 `rewrite` and reaches the next stage -
      verify: `builds.py --limit 1` shows no `rewrite` failure and the log has no
      `[RED] patch_nso.py exit code`, then note where the build stops next (the provisional profile's
      62 GB alias region and the Unreal shader search are the expected next stops, stage 2).
      DONE 2026-12-02 14:50: `python3 -m porter.phone_cli port "…/Sifu[01007B5017A12000][1.11_641][0][14.1.2].nsz"
      -k …/prod.keys --config 01007B5017A12000--20261202-140456 --experimental` (log
      `$TMPDIR/fix/item5_build.log`) - `✓ [4/8] rewrite (6:35): main, subsdk0, sdk`, no
      `[RED] patch_nso.py exit code`, and the build did not stop at the next stage either: UE shader decode
      found the shaders inside the paks (28,368 split, 28,652 translated, `✓ [7/9] Vulkan shaders (5:01)`),
      `✓ [8/9] host (0:12)`, `✓ [9/9] data pack (0:01): 38 files, 0.7 GB` and `done:
      /data/user/0/com.nx.arm/files/ports/Sifu-data`. The pack's `mods/main.patched.bin` is byte-identical to
      the copy item 4 verified (`sha256 176f86413fb1b3a2…`). Only the two profile `[RED]` warnings are left
      (provisional profile, no heap check). The CLI run writes no `builds/` record (the app does that), so
      `builds.py` still lists the failed build `64b78529…` as the newest.

Verification (what closed it): items 1-4 ran on the staged copy of the engine tree with this config's
overlay, and item 5 is the real build. The gate that matters: `main`, which stopped the build at piece
1633/1635 with `AssertionError: 0x2192900`, now rewrites in 6:35 and the port continues to a data pack
(`/data/user/0/com.nx.arm/files/ports/Sifu-data`) with no `[RED] patch_nso.py exit code` anywhere. The
regression gate: `sdk` and `subsdk0` are byte-identical to the modules the failed build produced
(`c04e4d0677c0028b…`, `8b38b5faae5292d1…`), so a window without a PC-relative instruction is unaffected.
The correctness gate: the three rewritten copies disassemble into the intended shape (item 4, PASS).
Config: `01007B5017A12000--20261202-140456` - one file in its overlay,
`nxnative/dm/tools/patch_nso.py`; its manifest lists that file, and the case document was synced into it.

## Runtime problems
### 2026-12-02 the game has not been started: two provisional-profile warnings are carried past the build (status: open) [stage 2]
Symptom: the build succeeds but prints `[RED] provisional game profile: values guessed from the survey, the
game may not start` and `[RED] no heap check: it boots the game in the Mac host`. Nothing has been measured
on the device yet.
Cause: no shipped profile exists for this title, so the survey's provisional `game.tsv` is what builds it: a
62 GB alias region (`mem_reserve 0x1030000000`, `mem_alias 0x1008000000`) guessed from Unreal's
`nninitStartup`, `build v1` as a placeholder, and a heap that could not be checked (the heap check boots the
game in the Mac host). SDK 13 vs the host's converted SDK 16 is unverified as well.
Proposed fix: none yet - install `Sifu-data` and read the first run's log (`log.txt`) before choosing a fix.
The likely first stops, in order: the alias region being too large for the device (mmap failure), a missing
host hook on an nn call, or a black screen from the Unreal render path. Each has its own diagnosis.
Evidence: `$TMPDIR/fix/item5_build.log` lines 3 and 31 (the two `[RED]` lines), the provisional profile at
`work/01007B5017A12000_build/profile/01007B5017A12000/game.tsv`.
Plan:
- [ ] 1. Install the pack and start the game once, then read the run (log_triage.py on `log.txt`) - verify: the
      log names the first failing call or an fps/frame number, or the game reaches its title screen.

## Upstream search
- 2026-12-02 searched the knowledge base (`memory_search.py`, corpora case / pr / issue; keywords:
  "exclusive window adrp patch_nso assert", "rewriter window adrp x18", "black screen" as a control)
  and the port-failures case index (`references/case-index.tsv`, rows mentioning `window`, `adrp`,
  `pcrel`): no case, PR or issue holds an `adrp`/`adr` **inside** an exclusive window.
  - #423 (MERGED, `fix(rewriter): a give-up branch in an exclusive window takes the fall-through stub`) is
    the closest and is already in this fork; it is what makes the stub ordering right here.
  - #416 (relay branches when text is beyond B's reach), #407 (progress through a big function's pieces),
    #488 (spin cache) are other rewriter PRs, none about PC-relative copies.
  - #202 (`fix(shaders): sign-extend backward ADRP references`) is about `adrp` in the *shader* discovery,
    not the rewriter.
  - nx2androidX#19 (`subst fail` on `CASPAL`) is a different assertion, in `subst()` not `site_window`;
    nx2android#242 is the shader split; nx2android#26 (derived base-only profile exhausting the alias
    window) is a profile-size problem and does not apply: this build never gets to run.
  So there is nothing to take from upstream: the fix is new, and it belongs in the rewriter as a core
  rule (a candidate to send upstream once verified, stage 5).
- GitHub was not queried directly (`tools/upstream_pr.py`) - the offline corpus answered the question and
  the phone's network is unreliable; noted here rather than left implicit.

## Timeline
- 2026-12-02 21:09 build `64b78529-4c94-492f-b7ba-9870ec04ac63` failed at stage 5/9 `rewrite` (660 s),
  `AssertionError: 0x2192900` in `site_window`; the case is opened.
- 2026-12-02 21:2x read `builds.py` + the build log: the stop is `rewrite main`, not the survey and not the
  provisional-profile warning at log line 26; `sdk`/`subsdk0` already rewrote to completion.
- 2026-12-02 21:3x identified the window at `main+0x21928f0` and its three `adrp` (thread pointer
  `0x967bae0` and a bss global `0x8ff9a00` re-materialised between `ldaxr` and `stlxr`).
- 2026-12-02 21:4x census of `main`: 43 x18 windows, 6 `adrp` in 3 of them, no other unsupported shape.
- 2026-12-02 21:5x prototype in `$TMPDIR` (tool tree untouched): the rewrite of `main` completes and the
  three copies disassemble correctly; `sdk`/`subsdk0` stay byte-identical. Plan written, pending approval.

- 2026-12-02 14:05 the fix phase starts: config `01007B5017A12000--20261202-140456` opened, the tree's
  `nxnative/dm/tools/patch_nso.py` copied into its overlay (the tool tree stays untouched).
- 2026-12-02 14:06-14:35 the five plan items, each verified before it was ticked: the `at[]` layout map
  (no behaviour change), `pcrel_words()`/`emit_pcrel()` in `site_window()`, the same in
  `site_retry_window()`, and the disassembly check of all three copies in the rewritten `main` (PASS).
- 2026-12-02 14:37 the build is re-run with the config (`port --config ... --experimental`, source
  `Sifu[01007B5017A12000][1.11_641][0][14.1.2].nsz`); the rewrite stage starts on main, subsdk0, sdk.
- 2026-12-02 14:50 the build finishes: `✓ [4/8] rewrite (6:35)`, UE shader decode, shader split 28,368,
  Vulkan shaders 28,652 (547 MB), host, `✓ [9/9] data pack: 38 files, 0.7 GB` →
  `/data/user/0/com.nx.arm/files/ports/Sifu-data`. The case is fixed; the next step is the player's first run.
- 2026-12-02 14:52 case closed: the fix lives in config `01007B5017A12000--20261202-140456` (overlay
  `nxnative/dm/tools/patch_nso.py`, manifest digest `76456a1dab689aa8`, base ref `exact`), the case document
  was recorded into it, the fix lock was released, and the lesson went to
  `agent/workspace/knowledge/local-cases.md`. The library entry still says `not_ported` (the CLI run does not
  write `library.json`; the app does on its own build), so the pack has to be installed from the ports folder
  or the game rebuilt from the builds page.

## Case index row
```json
{"number": "case-01007B5017A12000-rewriter-adrp-in-window", "title": "fix(rewriter): an adrp inside an exclusive window is materialised, not copied", "symptom": "build", "game": "Sifu", "ids": "01007B5017A12000", "files": ["nxnative/dm/tools/patch_nso.py"], "summary": "Sifu's main stopped the rewrite stage with AssertionError 0x2192900 because site_window copies an exclusive window verbatim and Sifu re-materialises x18 with adrp/add inside one; the copy layout is now counted first and adr/adrp is materialised as movz+movk into the substituted register."}
```
