# Persona 5 Royal — Asian release (01004B10157F2000) case file

Game file: `女神异闻录5v1.0.2.nsp` (12.81 GB, merged dump, update 1.0.2 in the same file).
Engine: Atlus GFD / "Needle", NVN, CRI middleware (NOT Unreal — see the evidence below).
Main module build ID: `d4b150b29a931cd381e2a30318fc299f` — the same binary as the
`01005CA01580E000` (US/EU) release that already has a working profile on this phone.

## Current state
**Round 6 (06:11 run, `../ports/Persona5Royal-data/log.txt`, 124 640 B, 228.3 s, 5999 presents): the port builds, boots, plays, the UI and
the scenes it covers draw, and the shader bundle now carries the captures (`version 2, 30454 shaders … 148.2 MB` = 30,418 + the 36, and
`skipped (no program 0)` — the 879 433-draw skip class of round 5 is gone; `compute pipelines made ahead: 2 of 2`, `dispatches 123 515`).
What is left is the battle scenes' 3D geometry in part black, and the log names the class: **14 shader keys are not in the bundle and all
14 are pixel shaders** (captured 06:08-06:11, so brand new in this run). A missing pixel shader is the *silent* case in this engine —
the draw is not counted as skipped, it runs with no fragment stage and a colour write mask of 0, so the pass clears and nothing paints
(black). `skipped (no pipeline 788)` is *not* this: every one of the 788 is the asynchronous-pipeline-build queue (a draw left out for a
few presents while a background thread compiles), 0.13 per present and 0.017 % of 4 643 672 draws — incidental. The next step is one App
build with the 14 captures in the build tree's `android/captured_shaders/`, then a walk into the same battle.**

Round 5 detail (for the record, now `fixed`): it launches and holds, the UI draws, the 3D scenes were black because 25-52 % of all draws
were skipped for a shader the bundle lacked (`no program` 879 433 at present 7200), no compute work of any kind ever ran (0 compute
shaders in the bundle), and the 36 captured shaders that would supply them had never been translated. The
`/ports/Persona5Royal-data/profile/01004B10157F2000/game.tsv` `render_cond on` switch is a no-op for this title: its census line only
prints under `DM_VK_TRACE_PASS=-2`, and the game calls no conditional-render entry point.

Round 4 detail (for the record): **It launches and runs (round 3's assert fix holds: no CRASH in `../ports/Persona5Royal-data/log.txt`, 05:38) but the picture is
wrong: 27 distinct shaders the game sets are in no game file, so the bundle cannot have them; the host captured them and skipped
those draws. Round 4 staged the 27 captures where the next port reads them — the player's re-port merges them into the bundle
(path (b) of the three; the second CPK and a dropped-record theory are both ruled out with measurements below).**

Round 3 detail (the crash, for the record): **fixed and rebuilt (2026-11-26, round 3).** The crash was not an
SDK-16 object size and not the game's own accounting: the fork's `nvn_tex_layout` treated only
`NVN_TEXTURE_FLAGS_LINEAR` (0x10) as a linear layout, so a **linear render target** (`LINEAR_RENDER_TARGET`,
0x40 — which the host's own Metal path *does* create as a linear texture over the pool buffer) was sized with
the block-linear tile algorithm. GFD asks `nvnTextureBuilderGetStorageSize` for its 16×16 R8G8B8A8 surface-info
texture (stride 128, flags 0x44), gets 1024, computes the same texture itself as 16 rows × 128 = 2048, and
asserts `ctx.memorySize <= localmemsetupinfo.memorySize` — exactly the measured 2× (`x8 = 0x800` vs
`x23 = 0x400`). `nvn_tex.c` now counts 0x40 as linear (mask 0x50) in the layout and in the level offset/GOB
helpers, so the answer this title gets is 2048, the number its own provision expects. Runtime rebuilt
(`compiled 204 sources, 0 failed`, `libdmplay.so` 2,262 KB stripped) with the new answer proven in the binary;
the one-run `DM_PROBE` lines are out of the pack's `env.txt` again, and the player's relaunch proved it: the game runs and reaches
frames. **The player's next step is the re-port from the App's build page, which now carries the 27 captured shaders (see the first
runtime entry).**
"Needle" shader cache is in the fork and verified offline: the nine `GFDNXHHPRESET*.GSC` caches inside
`CPK/ALL_ASIA.CPK` yield **30,418 shaders (1,104 vertex, 29,314 pixel, 0 compute)**, exactly what the
earlier round measured, and a full offline run of the split writes the tables with every source reading
`/CPK/ALL_ASIA.CPK/BASE/GFDNXHHPRESET<n>.GSC#NEEDLE@0x…`. A game profile for this title now exists in the
player's profile layer. **The player's next step is a rebuild from the App's build page.**

Earlier failure, for the record: build `55704f92-83f5-4178-9a4c-34139bbee000`, failed 2026-11-26 03:49
after 1091 s in stage 5/8 with `shaders: 0 (); sources ;`.

## Build problems
### 2026-11-26 `shader split` finds 0 shaders: this fork has no reader for the Atlus GFD "Needle" shader cache (`GFDNXHHPRESET*.GSC`) (status: fixed)

**Symptom.** Stage 5/8 `shader split` ends with `shaders: 0 (); sources ;` and the build stops
with the `found no shaders` red line. No shader package, no tables, no APK.

**Cause.** The shaders of this game are in nine Atlus GFD shader-cache files that sit *inside*
the RomFS's CRI CPK archive, in a record format nothing in this fork parses:

- RomFS is only four files: `CPK/ALL_ASIA.CPK` (13.6 GB), `CPK/PATCH1.CPK` (33 MB),
  `app_config/fiber_version.txt`, `app_config/region_asia.txt`. `PATCH1.CPK` holds one movie.
- `ALL_ASIA.CPK` is read fine: `cpk.py` lists **74,113 entries**, and it holds
  `BASE/GFDNXHHPRESET1..8.GSC` (≈18.8 MB each) and `BASE/GFDNXHHPRESET_INIT.GSC` (1.5 MB) —
  nine shader caches, **30,418 shaders in total**.
- The container layer is *not* the problem. `shader_split.py` already reads CPKs
  (`cpk_jobs` line 616 → `cpk_shaders` line 637 → `scan_blob` line 644) and the failed build
  spent ~16 minutes (03:52:11 → 04:08:10) decoding and scanning the whole 13.6 GB archive.
  It found nothing because `scan_blob` (line 1611) only recognises `BAHS`, `MSHD`,
  `BNSH\0\0\0\0`, `MGFX`, `SLCT`, `PGDAT`, PlatinumGames stage magics and the archives
  handled elsewhere — a `.GSC` record matches none of them.
- The `.GSC` record format (measured on the extracted files, not guessed):
  file magic `GFS0` + a `GSC0` block; then, per shader, an `HHNEEDLE` record whose name
  string is the builder's path (`…\shader_output_binary_NX64I\tmp_shaderlist_0.txt.tmp\
  2D_STANDARD_0_1_1b0002_c00000_0_0_3fffffc8_3fffffc8.vs_NX64I_sbin.tmp_txt`) followed by an
  `HNSHV002` tag and a fixed header block, and then the payload: an NVN **control section**
  (`0x98761234`, length field at +0x20 = `0x850`) with the NVN **code area**
  (`0x12345678`) immediately after it.
  All **30,418** records pass `shader_split.py`'s own `check()` with no exception:
  control length `0x850` (inside `ctl_len`'s 0x760…0x880 range), the code magic directly at
  the control section's end, and `ctl+0x704` equal to the code length. 1,104 vertex +
  29,314 pixel, 0 compute, and no two shaders share a key.

**Proposed fix** (no code changed yet — this is the plan to approve):

1. `$NX2A_REPO/nxnative/dm/gfx/tools/shader_split.py`, a new reader
   `needle_shaders(d, label)` (~20 lines, written in the style of `mshd_shaders`, line 258):
   walk the `0x98761234` control-section magics, take the control length from `+0x20`, require
   `0x12345678` immediately after it, take the code length from `ctl+0x704`, strip the preceding
   `HHNEEDLE` record for the label, and emit `(f'{label}#NEEDLE@{hdr:#x}', stage, ctl, code)`
   after `check()`. Stage from `sph_stage(code)`.
2. `scan_blob`, right after the `MSHD` / `BAHS` lines (line 1616-1617), add one dispatch line:
   `if d[:4] == b'GFS0': out.extend(needle_shaders(d, label)); return`.
   This covers both a loose `.GSC` and the CPK entries, because `cpk_shaders` already calls
   `scan_blob` on every decoded entry — no change to `cpk.py` or `cpk_jobs` is needed.
3. `SINGLE_STAGE` (line 1640): add `'#NEEDLE@'`. Each record is one stage and this game has no
   PC version to pair with, so the vertex shaders get their pairing through
   `separable_pairs` exactly as the other single-stage sources do.
4. Game profile: add `$NX2A_HOME/profiles/01004B10157F2000/game.tsv`, derived from the existing
   `01005CA01580E000` profile (same main build ID `d4b150b2…`), with
   `romfs_marker CPK/ALL_ASIA.CPK`, `shader_groups /CPK/=cpk /app_config/=appconfig`,
   `mem_used 0x4c00000`. **Do not touch the `01005CA01580E000` profile** — add a new folder.
   This also removes the `provisional game profile: values guessed` red line and the SDK-13
   guesswork, because the same binary has a validated profile there.

**Evidence.**
- `builds/55704f92…/log.txt`: `shader split` stage, `shaders: 0 (); sources ;` in
  `logs/shader_split.log`, then the red line. `shader/pkg.partial/tables/*.tsv` are empty
  (1 facts row, 3 map rows, pairs header only).
- `cpk.py ALL_ASIA.CPK` → 74,113 entries; `GFDNXHHPRESET*.GSC` present; the nine files
  extracted and parsed: 30,418 control-section/code-area pairs, all valid.
- Engine identity, from `main`'s own string table: `GFDNXHH.GSC`, `GFDNXHHPp%d.GSC`,
  `GFDNXHHPRESET.GSC`, `GFDNXHHPRESET_INIT.GSC`, `gfdShaderCacheLoadBgThread`,
  `program/extlib2/gfd/target/ms9`, `nvnProgramSetShaders` / `nvnProgramSetShadersExt`,
  `…\ps4\src\pssl\binary_needleNX64\gfdClearVp.sbin` — Atlus's GFD library compiled from
  PSSL for `NX64`. `main` contains the string `Unreal` **0 times**, so the survey's
  "Unreal 4 (main)" marker is a false positive and no Unreal/pak/ushaderbytecode route applies.
- The player's own `profiles/01005CA01580E000/` (US/EU release, same main build ID) has tables
  with **30,646** shaders whose sources read
  `/CPK/ALL_USEU.CPK/BASE/GFDNXHHPRESET1.GSC#NEEDLE@0x1001098` — the reader's label convention
  and the expected order of magnitude for this game, from a profile that was built with the
  reader. Our Asia archive gives 30,418, i.e. the same format with a different locale's data.
- The knowledge base's `references/shader-split.md` container table lists CRI CPK as read here
  and attributes "the GFD `HNSHV002` shader caches" to upstream `#179`; its reference counts
  table gives "Persona 5 Royal 30 646", which matches what I counted from the files.

**What the log will say when it works** (acceptance criterion):
```
shaders: 30418 (vertex 1104, pixel 29314); sources /CPK/ALL_ASIA.CPK/BASE/GFDNXHHPRESET1.GSC#… 40xx, …
compute shader answers 0 rows; variation pairs 0
```
and the build continues past stage 5/8 into the Vulkan shader translation instead of exiting 1.
Concretely: `shader_split.log` matches `shaders: 30418 (` (not `shaders: 0`),
`tables/shader_map.tsv` holds 30,418 data rows (+ header) with every source reading
`/CPK/ALL_ASIA.CPK/BASE/GFDNXHHPRESET<n>.GSC#NEEDLE@0x…`, and stage 6/8 starts.

**Honest limits of this plan.**
- I could not read upstream `#179`'s diff (this phone has no DNS for `raw.githubusercontent.com`,
  and `tools/upstream_pr.py` is not in this checkout), so the reader is written from the format
  as measured here, not copied. The format is fully verified, so this is the small risk.
  The measured facts are enough to write it; the label convention comes from the working profile.
- The fix unblocks the shader stage only. 30,418 shaders must then be translated to MSL on the
  phone, which will take a long time (the existing P5R profile was brought up on the Mac), and
  the port stays experimental: SDK 13 vs the host's SDK 16 object sizes, and `mem_used 0x4c00000`
  (76 MB) over the 64 MB the pool deduction assumes, are still open risks of their own.
- A shader-less port is a black screen, so this has to be fixed rather than worked around.

**What was done (2026-11-26, player approved the plan with "嗯，重新构建吗" = yes, go ahead).**

1. `$NX2A_REPO/nxnative/dm/gfx/tools/shader_split.py:276` — new reader `needle_shaders(d, label)`, written in
   `mshd_shaders`' style: it walks the `0x98761234` control-section magics, takes the control length at
   `+0x20` (0x850 here), requires the code-area header immediately after the control section, takes the code
   length from `ctl+0x704`, and emits `(f'{label}#NEEDLE@{c:#x}', stage, ctl, code)` after `check()`. The
   stage is `sph_stage(code)` (or `cs` on the compute magic). A candidate whose control length or code header
   does not fit is skipped, not fatal — the magic is only four bytes in a 19 MB blob.
2. `shader_split.py:1638` — one dispatch line in `scan_blob`, after the `MSHD` line:
   `if d[:4] == b'GFS0': out.extend(needle_shaders(d, label)); return`. The record prefix was checked against
   the extracted cache (`4746533 0` = `GFS0`, then `GSC0`), not guessed. Both a loose `.GSC` and the CPK
   entries are covered, because `cpk_shaders` already calls `scan_blob` per decoded entry — `cpk.py` and
   `cpk_jobs` are unchanged.
3. `shader_split.py:1661` — `'#NEEDLE@'` added to `SINGLE_STAGE`, so the 1,104 vertex shaders get their
   pairing through `separable_pairs` (cover of 2 pixel shaders) instead of `var_pairs`.
4. `$NX2A_HOME/profiles/01004B10157F2000/` — a new profile, derived from `01005CA01580E000` (same main build
   ID `d4b150b2…`, so the same memory keys, `pad_layout`, `zip_store`), with this release's
   `title_id/program_id`, `name Persona 5 Royal`, `romfs_marker CPK/ALL_ASIA.CPK`, the same
   `shader_groups /CPK/=cpk /app_config/=appconfig`, and `shader_note` naming the Needle caches. The existing
   `01005CA01580E000` profile is untouched. The plan's four files are `game.tsv`, the three stub tables the
   porter itself writes for a profile without a split (`bf_want.tsv`, `pso_manifest.tsv`,
   `shader_map.tsv.conflicts.tsv`) and **the three shader tables, which must come from this folder's own
   files**: `split_shaders` compares them with what the split produces (`build_ipa_from_nsp.py:1437`) and
   stops the build when they differ, and the US/EU tables are made from `ALL_USEU.CPK` (30,646 shaders).
   They were therefore generated by running the split once over this RomFS (see the verification below).

**Verification (no build started, nothing installed).**

- `python3 -m py_compile shader_split.py` → OK.
- Reader, offline: `scan_blob` (the split's own dispatch, not `needle_shaders` directly) over the nine
  `.GSC` entries of `ALL_ASIA.CPK`, extracted on demand with `cpk.read` — **30,418 shaders, 1,104 vs /
  29,314 ps**, per file 4058 / 3803 / 3937 / 3958 / 3557 / 3773 / 3355 / 3607 / 370.
- Whole stage, offline: `shader_split.py <ROMFS> <ExeFS/main> <pkg> <3 tables>` on this build folder's
  `extract/v1` (19 min, J=4) ended with
  `shaders: 30418 (pixel 29314, vertex 1104); sources cpk 30418; compute shader answers 0 rows; variation pairs 2208`
  and `tables/shader_map.tsv` holds 30,418 data rows, all labelled `/CPK/ALL_ASIA.CPK/BASE/GFDNXHHPRESET<n>.GSC#NEEDLE@0x…`
  (PRESET1 4,055 … `_INIT` 370). Package: `ps_cpk.bin` 135 MB, `vs_cpk.bin` 4.5 MB.
- Profile: `porter.profiles.by_title(0x01004B10157F2000)` returns the new folder (no `android.tsv`, so the
  porter takes its experimental route and writes one); `build_mismatch('v65536')` is empty, so the port is
  neither provisional nor derived and the split's table comparison is the one that guards it; `<work>/shader/pkg`
  does not exist, so the stage is entered rather than reused.
- Still unproven by this round: that the rebuild's split reproduces these tables byte for byte (same code,
  same RomFS and main — the writer sorts its rows, "the same input gives byte-identical output", line 2155).
  If it does not, the stage stops with `the split shader tables differ from game profile 01004B10157F2000's`
  and the fix is to delete the three tables from the profile (the next successful split fills them).

## Runtime problems
### 2026-11-26 Round 5: the black 3D scenes are skipped draws, and the bundle has never had a single capture in it — no port has run since round 4 staged them (status: fixed)

**Verified (06:11 run, the player's own build and relaunch).** All four acceptance criteria of this entry's plan came out: `shader bundle …
version 2, 30454 shaders (30454 zstd-compressed), 148.2 MB` (30 418 + the 36 captures, `log.txt:109`); no `draw with a program whose
shaders are not in the bundle` line at all and `skipped (no program 0)` in all ten replay reports (`log.txt:199 … :801`);
`compute pipelines made ahead: 2 of 2 compute shaders in 29 ms` (`:122`) with `dispatches 123 515` at present 6000; and no black 3D
scene of the *whole-pass* kind remains. The next gap is a different one and is filed as round 6 below.

**Symptom (06:00 run, `../ports/Persona5Royal-data/log.txt`, 124 KB, 180 presents).** It runs, the UI draws, the 3D scenes are
black. Two `[RED]` lines looked like the cause and are not: `the surface offers no format 0 for the window texture: its picture is
lighter` (1.464 s — the swapchain's own note, the panel did show frames: `on-screen … 300 frames, dropped 0`) and the single
`dispatch with no compute shader in the bundle: skipped` (109.361 s, a compute path, see below).

**The render-conditional switch is in effect and it is not this title's problem (question 1 of the round).**
- The census line cannot print on a normal run. `gfx_vk_exec_render_cond.inc:39` logs `--- render condition mode …` only inside
  `if (g_x_tracepass == -2)`, and `gfx_vk_exec_state.inc:161-167` sets `-2` from **`DM_VK_TRACE_PASS=-2`** or **`DM_VK_LIST_AT=<present>`**
  — both environment-only debug switches (they are not in `dm/games/settings.tsv`, and neither is in this pack's `env.txt`). The
  other line, `render conditions: %u addresses written by occlusion reports so far` (`:17`), needs ≥ 4096 distinct
  occlusion-report addresses. So **the absence of the line proves nothing about the switch** — it is a trace-pass debug line that the
  round's plan mistook for a census.
- The switch is nevertheless compiled in, proven from the binaries: `runtimes/01004b10157f2000/libdmplay.so` (05:54) contains
  `render conditions:` **2**× and `the host draws anyway` **0**×; the port's own `work/01004B10157F2000_build/android/host/libdmplay.so`
  (05:11) has the opposite (0 / 2). Those two `ONCE_LOG` fall-backs (`hle_nvn.c:2801`, `:2805`) are the `render_cond off` branch and
  the compiler dropped them, i.e. `DM_GAME_RENDER_COND = 1` in the runtime the player loaded. (Their absence is therefore *expected*
  with the switch on, not evidence of anything.)
- Nothing in this game's own calls depends on it: the NVN per-frame census lists every entry point with a non-zero call count and the
  log names no `CommandBufferSetRenderEnable` / `…SetRenderEnableConditional` at all (frames `1`, `2`, `3`, the only frames whose
  names are printed, `hle_nvn.c:1665`). So `render_cond on` changes nothing here; it may stay, it is harmless, and no extra key or
  `DM_…` setting would make the black scenes go away.

**Cause: a quarter to a half of all draws are dropped for a missing shader, and no compute work of any kind ever runs.** The replay
census is cumulative, present 600 → 7200 (`gfx_vk_present.c:1247`; `draws` counts *drawn* draws, the skips are counted beside it):

| present | drawn | skipped `no program` | share of attempts | `dispatches` |
|---|---|---|---|---|
| 600 | 7 613 | 8 401 | 52 % | 0 |
| 3000 | 24 413 | 42 001 | 63 % | 0 |
| 4200 | 675 004 | 263 819 | 28 % | 0 |
| 7200 | 2 620 292 | 879 433 | 25 % | 0 |

The counter is `g_vkst.skip_prog`, incremented at `gfx_vk_exec_draws.inc:154` when **`!S.sh[0]`** — the *vertex* stage of the bound
program (`bind_program`, `gfx_vk_exec_pipelines.inc:20-31` clears `S.sh[]` for the bound stage mask and leaves NULL for any key the
bundle does not have). The one `draw with a program whose shaders are not in the bundle: skipped` line is `VKRED_ONCE(50, …)`, once per
process, and it lands in the same millisecond as the first group of `is not in the bundle` lines (1.443 s) — the first draw after such a
program was bound. `no target` is 0 and `no pipeline` 32→78, i.e. incidental.
The dispatch side is structural: `dispatch()` returns before `g_vkst.dispatches++` when `S.sh[5]` (compute) is NULL
(`gfx_vk_exec_xfb.inc:494`), `dispatches 0` in every one of the twelve reports, and the bundle's own inventory says why —
`compute pipelines made ahead: 0 of 0 compute shaders` (1.251 s): **the bundle holds no compute shader at all**, because the nine GFD
caches hold none (30,418 = 1,104 vs / 29,314 ps). A missing *pixel* shader does not skip the draw: it is drawn with no fragment stage and
no colour written (`gfx_vk_exec_draws.inc:152-154`), which is the other half of "3D black, UI fine".

**What is still missing, counted against the bundle (question 3).** This run names **36** distinct keys, and all 36 are already in the
pack's `captured_shaders/` (every line says `captured … by an earlier run`); validated with `shader_vk.py`'s own rules on the phone:
**36 of 36** pass (DMSC, control magic `0x98761234`, SHA256(control+code)[:16] = the name) — **28 pixel, 6 vertex, 2 compute**
(`6601414b49fb0a19`, `6ad47de9a3c6f402`). The 9 that are in the pack but **not** staged in
`work/01004B10157F2000_build/android/captured_shaders/` (27 there) are all pixel:
`15c22db609a22f7a 182d049810161046 2da625210250f2e8 489e075ef5eac7ec 66a18b51ae398480 819d7db85f81d1c1 88f28ec34c70b3d0 9ab00bc1ad8aff6c c2abda55068b6940`.
The decisive number: the bundle still reads `30418 shaders` (1.211 s) = exactly the split's own count, so **not one capture has ever been
translated** — and that is consistent with the dates: the pack was made (`nx2a-data.json`, `shaders.dmsv`) at **05:10-05:11**, the
staged captures were written at **05:33**, the runtime at 05:54. **The re-port round 4 asked for has not been run yet.**

**Proposed fix (cheapest, one player action): one build from the App's build page, with the folder completed first.**
1. Copy the 9 files above from `../ports/Persona5Royal-data/captured_shaders/` into
   `work/01004B10157F2000_build/android/captured_shaders/` (36 there), so one build covers the whole set instead of round-tripping
   for the pixel shaders. Nothing else changes: no engine file, no profile, no runtime rebuild.
2. Run the port again (App mode, no `--install`). That is enough for the captures to be picked up: `porter/pipeline.py:1162` sets
   `cap = self.aw / 'captured_shaders'` (`self.aw` = `<build>/android`), `:1188` passes it to `shader_vk.py --capture`, `:1176` keeps
   `('files', sorted(cap.glob('*.bin')))` in the stage's input key (so the stage re-runs instead of reusing 05:10's bundle), and
   `pull_captures` (`:1208-1216`), the only part that needs adb, runs only with `--install` — which the App's mode is not. The folder is
   in the build tree, which is what makes this work without adb.
3. Relaunch. Acceptance, all three in one run: `shader bundle … 30454 shaders` (30,418 + 36), **no** `is not in the bundle` line,
   `skipped (no program …)` ≈ 0 in the present-600 report, and `dispatches` > 0 with `compute pipelines made ahead: 2 of 2`.

**Evidence.** `log.txt:109` (bundle 30,418), `:113` (0 compute), `:141-149` + `:297-308` + the rest (36 keys), the twelve
`replay up to present …` lines (`:203 … :791`, the table above), `:159` (the swapchain note), `:155` (the NVN frame census, no
`SetRenderEnable`); `runtimes/01004b10157f2000/libdmplay.so` vs `work/…/android/host/libdmplay.so` byte search; the 36 pack captures
re-validated and staged-vs-pack diffed on the phone; `nx2a-data.json` `made 05:11`.

**Honest limits.** (i) If the picture is still black with `no program` at 0 and dispatches running, the next suspect is the pixel side
(the 28 missing ps draws with no fragment stage) and the measurement would be a `DM_VK_TRACE_PASS` trace of one scene pass, not another
blind build. (ii) The set grows as the game goes further (27 → 36 in one session); play to the first save and re-port once rather than
re-porting per key. (iii) The 2 compute shaders have never been exercised on this device — if the dispatch path has its own defect it
will show up in the first run after the build.

### 2026-11-26 Round 6: the battle scenes' 3D is partly black because 14 pixel shaders are missing from the bundle, and a missing pixel shader paints nothing without being counted (status: pending approval)

**Symptom (06:11 run).** The game builds, boots, plays (5999 presents shown, `on-screen … 300 frames, dropped 0/3`, footprint 1328 MiB) and
the shader bundle is complete for everything the GFD caches plus the 36 staged captures hold. The player reports many places still black
**when the game switches to a battle scene**: part of the 3D is missing while the rest of the UI draws.

**Question 1 — what the 788 `no pipeline` skips are: the asynchronous pipeline build, not a failure.** The counter is incremented at one
place, `nxnative/dm/android/gfx_vk_exec_draws.inc:315` (`if (!p) { g_vkst.skip_pipe++; return 0; }`), and `p` comes from
`graphics_pipeline()` (`gfx_vk_exec_pipelines.inc:95`), which returns `VK_NULL_HANDLE` for exactly four reasons. Three of them would
print something, and **none of those lines exists in this log**:

| reason (file:line) | line it would leave | in this log |
|---|---|---|
| a key queued for a background compile (`PIPE_PENDING`, `:99`) | none — by design | this is the 788 |
| `async_pipe()` queued it just now (`:92`) | none — by design | the same, first frame |
| vertex format without vertex-buffer support (`build_pipeline`, `:204-206`) | `[RED] graphics pipeline skipped: vertex attribute …` | **absent** |
| `vkCreateGraphicsPipelines` failed (`:283`) | `[RED] [vk] graphics pipeline failed (%d): shaders …` | **absent** |

So no pipeline was *refused*: every one of the 788 is a draw left out while its pipeline compiles on the two `vk async pipe` threads
(`:60-91`), and it returns a few presents later. The shape of the numbers says the same: the skip total only ever grows where new
pipelines appear — 36 at present 600 (66 pipelines), 221 at 1200 (436), 228/229/460/514/539/539/712/788 as the pipeline count climbs
66 → 436 → 660 → 884 → 971 — about 0.8 skipped draws per newly met pipeline, and at present 1800→4800 the skip total is flat at 228-539
while the game draws 1.0-3.8 million draws. A refused pipeline would grow every frame; this does not.

**Question 2 — the 788 are incidental, and much too small to be the battle scene.** 788 skips against 4 643 672 drawn draws is **0.017 %**,
0.13 per present; the battle scene's own draw rate is 668-1030 draws a frame (`replay per frame … 923 draws` at present 5400). Nothing
disappears here for more than a few presents, and `no target 0`, `no image 0`, `never drawn 0` throughout.

**Cause — the 14 missing shaders, all pixel, and this engine's silent-black case.** The log names **14 distinct keys** as `is not in the
bundle` and writes every one into `../ports/Persona5Royal-data/captured_shaders/` (`:355-360`, `:613`, `:710`, `:746-749`, `:757`, `:762`):

- **all 14 are pixel shaders.** Read from the captures themselves (DMSC header, control section, code area, then `shader_stage.sph_stage`
on the code area): SPH word 0 = `0x65462` in all 14, code areas 512 / 768 / 1024 / 1280 B — a small family of variations, not 14 unrelated
materials. Count by size: 5 × 512, 3 × 768, 4 × 1024, 2 × 1280.
- **they arrive exactly where the picture changes scene.** Six of them are captured inside 3 ms at 43.507-43.509 s, the moment draws per
frame step from 48 (present 600) to 668 (present 1200) and on to 1030 — the switch from a UI screen into the dense 3D scene. The other
eight come one or two at a time at 137.3, 187.2, 200.2 (2), 200.8 (2), 206.0 and 207.0 s, i.e. as the game reaches further into the scene,
which is what a scene's own program set being bound for the first time looks like.
- **a missing pixel shader is invisible to every counter this engine has.** `gfx_vk_exec_draws.inc:154` increments `skip_prog` only when
`!S.sh[0]` — the **vertex** stage. A program whose fragment stage is the missing one keeps `S.prog_ok` true and is drawn:
`:254` (`outputs = … : 0`) and `:257` (`k.wmask[i] = … : 0`) make every colour write mask 0, i.e. the draw runs, the pipeline is made,
and not one texel is written. The pass still clears (`clears folded 25 234`), so the area the material covers is exactly the clear colour:
black. This is the same mechanism round 5's `no program` class covered *visibly*, minus the counter — which is why `no program 0` and
"black places in the battle" can both be true at the same time.
- Not provable from this log alone: that a draw used each of the 14 (the capture is written at the shader *bind*, not at a draw). What is
provable: `skip_prog` is 0 across 4.6 M draws, so no program whose *vertex* stage was missing was ever drawn, i.e. these 14 lost their
fragment stage only, and the group of six lands on the scene switch the player describes.

**Proposed fix (data only, no engine file, no profile, no runtime rebuild — the player may be playing, so nothing is changed now).**
1. Copy the 14 files from `../ports/Persona5Royal-data/captured_shaders/` into
   `work/01004B10157F2000_build/android/captured_shaders/` (36 there now, none of the 14 among them — checked key by key).
2. One build from the App's build page (`shader_vk.py --capture` reads that folder; `pipeline.pull_captures` needs `--install`, which
   App mode is not, so the copy in step 1 is what makes the build see them — round 5's own path, proven).
3. Relaunch and walk into the same battle. Acceptance in one run: `shader bundle … 30468 shaders` (30 454 + 14), **no** `is not in the
   bundle` line, `skipped (no program 0)` still 0, and the battle's black areas gone.

**If black remains after that build (next action then, not now):** the cheapest probe needs no rebuild — `DM_VK_PIPE_LOG=1` is a *live*
switch (`gfx_vk_exec_pipelines.inc:210-216`, `getenv` per build) that prints one line per pipeline with its three shader keys. A pipeline
line whose second key is `0000000000000000` **is** a draw painted with no fragment stage; count them in the battle and compare with the 14
keys. (Its limit: only the first 600 pipelines, so it is a scene-restart probe; `DM_VK_TRACE_PASS=<n>` over the battle pass is the
fallback.) A permanent improvement would be to count draws with a bound program but no fragment stage in the replay census next to
`no program` — that is an engine change (`gfx_vk_exec_draws.inc:154`) and is **not** proposed here, the data fix comes first.

**Evidence.** `../ports/Persona5Royal-data/log.txt` — `:109` bundle 30 454; `:122` 2 of 2 compute; `:355-360`, `:613`, `:710`, `:746-749`,
`:757`, `:762` the 14 keys; `:199`, `:340`, `:415`, `:453`, `:597`, `:634`, `:674`, `:714`, `:764`, `:801` the ten replay reports (skip
`no pipeline` 36/221/228/229/460/514/539/539/712/788, `no program 0`, `no target 0`, `draws` 4 643 672, `pipelines` 66→971, `dispatches`
123 515); `:341` `replay per frame … 923 draws`; no `[RED] graphics pipeline` line anywhere in the file. Captures: 14 files in
`../ports/Persona5Royal-data/captured_shaders/` (mtime 06:08-06:11, all from this run), each `DMSC` + `nctl 0x850` + code, stage `ps`,
SPH0 `0x65462`; 0 of the 14 present in `work/01004B10157F2000_build/android/captured_shaders/` (36 files). Code paths:
`gfx_vk_exec_draws.inc:152-154`, `:254`, `:257`, `:315`; `gfx_vk_exec_pipelines.inc:60-107`, `:204-206`, `:283`; `porter/pipeline.py:1162,
:1188, :1215`.

**Honest limits.** (i) The 14 are what this 228 s session reached; the set grows as the game is played further (27 → 36 → 14 new), so the
right rhythm is *play to the next save, then one build*, not a build per key. (ii) A material can also lose its geometry for other reasons
(cull, depth, a colour target the Adreno refuses), and this log has no per-draw witness for the battle pass — the fix above is the one the
evidence names, not a proof that no second cause exists. (iii) Round 5's `render_cond on` profile switch stays; it is still a no-op for
this title.

### 2026-11-26 The wrong picture: 27 shaders the game sets are in no game file, so only the host's capture folder can supply them (status: fixed — superseded by rounds 5 and 6)

**Symptom.** `../ports/Persona5Royal-data/log.txt` (05:38, 180 lines), first at 1.438 s: eight distinct
`[vk] [RED] shader <key> is not in the bundle: captured in …/captured_shaders/<key>.bin by an earlier run, the next port translates it`
and one `[RED] [vk] draw with a program whose shaders are not in the bundle: skipped`; the skipped draw is the wrong picture. The
bundle itself loaded fine: `shader bundle … version 2, 30418 shaders`, i.e. every shader the nine GFD caches hold. The pack's
`captured_shaders/` holds **27** files — all 27 appear in `log.prev.txt` (the earlier, longer run), 8 of them again in this one.

**What is missing (the category).** 27 distinct keys, all re-validated on the phone with `shader_vk.py`'s own rules (DMSC header,
`0x98761234` control section of 0x850 bytes, SHA256(control + code)[:8] equal to the file's name): **19 pixel, 6 vertex, 2 compute**.
They are a class the GFD caches cannot hold, and not a set the split dropped:

- **The caches hold no compute shader at all** (30,418 = 1,104 vs / 29,314 ps, 0 cs), yet the game sets 2 compute shaders and
  issues compute work with them (`compute pipelines made ahead: 0 of 0 compute shaders` — the bundle had none to make). The other 25
  are its small utility shaders (code areas 256 … 5,888 bytes, most 512–1,792).
- **Every record the caches hold, the split took**: each of the nine decoded caches contains exactly as many `0x98761234` control
  magics as the reader made records — 4058 / 3803 / 3937 / 3958 / 3557 / 3773 / 3355 / 3607 / 370 = **30,418 = 30,418**, so no record
  was skipped (`needle_shaders`' `ctl_len`/code-header test rejects none of them).
- **None of the 27 is in any game file.** A 96-byte run of each captured code area was searched with `bytes.find` in all nine decoded
  caches, in `ExeFS/main`, `sdk` and `subsdk0`, in `PATCH1.CPK`, and in the 30,418-record package
  (`shader/pkg/ps_cpk.bin`, `vs_cpk.bin`): **not found in any of them**.
- **The second CPK is not a second archive of caches.** `PATCH1.CPK` has **one** entry, `PATCH1/MOVIE/MOV000.USM` (32,973,056 bytes)
  — a movie. `ALL_ASIA.CPK`'s 74,113 entries hold the nine `BASE/GFDNXHH*.GSC` caches and nothing else shader-shaped, and the split
  scans every decoded entry of that CPK already.

So these are shaders the game produces/patches at run time: no file in the RomFS can supply them and no reader can find them.

**Proposed fix — path (b), the host's capture folder, verified in this fork (it is what the log line promises).**

1. `nxnative/dm/android/gfx_vk_shader.c:97-135`: `vk_shader_missing()` writes `DM_ROOT/captured_shaders/<key>.bin` — `"DMSC"`,
   u32 control length, u32 code length, the control section the key hashed, the code area — only when a draw misses the key and the
   code still hashes to it (`shader_set` keeps a copy of the control section from `nvnProgramSetShaders`, so it is really the game's).
2. `porter/pipeline.py:1208 pull_captures()`: pulls that folder into `<build>/android/captured_shaders`, **but only with `--install`**
   (an adb device) — in the App's own mode it never runs, which is why the 27 files sat in the pack and never reached the build.
3. `porter/pipeline.py:1176 input_key()` includes `('files', sorted(cap.glob('*.bin')))`, so the captures are an input of the bundle:
   adding them invalidates the reuse key and the stage runs again.
4. `porter/pipeline.py:1188` runs `shader_vk.py … --capture <that folder>`; `shader_vk.py:57 captured()` validates each file
   (magic, lengths, control magic, SHA256(control+code) = name, stage) and turns it into the package's own record;
   `shader_vk.py:409` adds them to the key list, so they are translated into `shaders.dmsv` beside the 30,418.

Xenoblade Chronicles 3's effect and model shaders came in exactly this way (the comment in `gfx_vk_shader.c` names it: hundreds of
shaders whose code is in no game file, a black silhouette drawn until the captures were translated).

**What was done (data only; no engine file, no profile, no runtime touched, no build started).** Because this pack runs in the App's
mode, `pull_captures` never runs, so the 27 files were copied from the pack's `captured_shaders/` into
`<work>/01004B10157F2000_build/android/captured_shaders/` — the folder `pull_captures`, `input_key` and `--capture` all read, and one
that the porter keeps from port to port (`self.aw = self.work/'android'`, never wiped between builds). All 27 were re-validated after
the copy with the rules of 4 above: **27 of 27 pass, 19 ps / 6 vs / 2 cs**.

**Next measurement (the player's, on the App's build page).** Run the port for this game again. The `Vulkan shaders` stage
re-translates the whole bundle (the capture folder is part of its input key, there is no partial mode), which gives
`shader bundle … 30445 shaders`; the other stages reuse what is on disk. Then launch.
Acceptance: no `is not in the bundle` line in `log.txt`, and the bundle's own count is 30,445.

**Honest limits.** (i) The set grows as the game goes further — 27 across two runs, the game was only 7 s in; each new key means another
capture and another re-port round, so it is cheaper to play a little (title screen, a save, the first scene) and then re-port once.
(ii) 2 of the 27 are compute shaders, the first the bundle has ever had: the compute path is exercised for the first time and may have
its own problem. (iii) A capture's control section is taken as the game passed it (0x850 of 0x880 bytes) — enough for the key, but if a
future title keys on the last bytes the validation in `shader_vk.py` would have to widen, not this case.

**Evidence.** `../ports/Persona5Royal-data/log.txt:141-149` (this run's 8 keys + the skipped draw), `:124` (the bundle's 30,418),
`log.prev.txt` (all 27), `../ports/Persona5Royal-data/captured_shaders/*.bin` (27, 2,396–8,028 bytes each);
`work/01004B10157F2000_build/android/captured_shaders/` (the 27 staged); `cpk.files(PATCH1.CPK)` → 1 entry; the nine caches decoded and
counted (30,418 magics = 30,418 records); `shader/pkg/{ps,vs}_cpk.bin` searched for the 27 code areas (absent).

### 2026-11-26 The launch assert: a linear render target was sized as a block-linear tile, so GFD's surface-info memory came out at half of what the game computed (status: fixed)

**Symptom.** Launch → the logo never appears; 0.95 s in the process dies at `main+0x1028fbc`
(`CRASH sig=4`, `pc == lr`, no `[RED]`, 0 presents). The pc is the `unreachable` tail of the game's own assert
printer, reached from `main+0x10189f4` — `RsdxDevice11.cpp:3262`, `SetupSurfaceInfoMemoryInside`,
`ctx.memorySize <= localmemsetupinfo.memorySize`. The port's no-op `nn::diag` take-over leaves the handler
slot null, so the message is never printed (round 2).

**Cause (round 3, read from the guest's code and the host's, not guessed).** The probe run
(`DM_PROBE=main:0x10189d0`) gave `x8 = 0x800` and `x23 = 0x400`, and the disassembly says which is which:
`cmp x8, x23; b.ls` is `ctx.memorySize <= localmemsetupinfo.memorySize`, so **x8 = `ctx.memorySize` = 2048**
(it is `[sp+0x2e8]`, the field `main+0x1011cb8` writes as the sum of the per-level sizes) and
**x23 = `localmemsetupinfo.memorySize` = 1024** (a block the game allocated from its own arena).

- `main+0x1012990` builds GFD's surface-info description and fills in `[info+0x78] = nvnTextureBuilderGetStorageSize(builder)`
  (`main+0x131628c` → the NVN slot at `main+0x2210798`) and `[info+0x70] = nvnTextureBuilderGetStorageAlignment`
  (slot `main+0x22107a0`). The builder it fills (`main+0x13144a0`) is a **16×16, 1 level, R8G8B8A8
  (GFD `0xb01` → NVN `0x25`)** texture with **stride 128** and **flags 0x44 = IMAGE|LINEAR_RENDER_TARGET**
  (`main+0x1314674` sets the stride to `align(width×4, 128)`, `main+0x13146a8` sets the flags).
- The game's own size for the same texture (`main+0x1026e70`, called per level from `main+0x1011cb8`) is
  `height × align(width × bpp, line_align)` with `line_align = nvnDeviceGetInteger(0x39) = 128`
  (`g_devinfo[0x39]`): 16 × 128 = **2048**. NVN says the same thing the game does, because a
  `LINEAR_RENDER_TARGET` texture's rows are the stride apart (the host's own `tex_linear`, nvn_mtl.m:1862,
  already puts a Metal texture over the pool at `stride × height` for exactly that flag).
- The host's `nvn_tex_layout` (nvn_tex.c:114 until this round) tested **only** `flags & 0x10` (LINEAR) for the
  linear branch, so this texture fell into the block-linear path and `GetStorageSize` answered
  1 GOB × 2 = **1024** — half, because block-linear rounds the 64-byte row to one GOB while the game rounds it
  to the 128-byte stride. 2048 > 1024 → the assert fires.
- The no-op `nn::diag` hid all of it (round 2's step 2 is still worth doing, separately).

**Proposed fix (what was done, player-confirmed "那开始吧").** One rule, in the layout the port already shares
with the Metal path:

1. `nxnative/dm/gfx/nvn/nvn_tex.c:118` — `if (d->flags & 0x10)` → `if (d->flags & 0x50)`: `LINEAR_RENDER_TARGET`
   (0x40) is a linear layout too, so the row pitch is the game's stride (`o->align` stays 128 for 0x40).
2. `nvn_tex.c:153` and `:162` — `nvn_tex_level_offset` / `nvn_tex_level_gobs` return 0 for the same mask
   (a linear texture has one level and no GOBs), so the helpers stay consistent with the layout.
3. `nxnative/dm/gfx/nvn/hle_nvn.c:330-343` — `log_lrt()`: one line (max 4 per run) in
   `nvnTextureBuilderGetStorageSize` naming a linear-render-target texture, its stride and the size it was
   given, so a future size disagreement of this class is visible in `log.txt` instead of silent.

No profile change: the answer is arithmetic in the host, and the profile format still has no NVN-size knob.

**Verification.**
- `python3 -m porter rebuild-runtime ../ports/Persona5Royal-data` → `compiled 204 sources, 0 failed`, then
  `linked …/host/libdmplay.so`, `stripped …: 2262 KB`, `Runtime updated: …/ports/Persona5Royal-data`.
  (The first attempt died in `ld.lld` with a SIGSEGV after the same successful compile — a linker crash on this
  phone, not a source error; the identical re-run linked. No `--allow-profile-drift` was needed or asked for;
  the porter only noted `The game profile changed since this pack was built`, which is its normal staging note
  for a pack whose profile was imported after the build.)
- `runtimes/01004b10157f2000/libdmplay.so`, 2,316,584 bytes, mtime 2026-11-26 05:28 — byte-searched: the new
  format string `linear render target %ux%ux%u format %#x stride %u: storage %zu (rows at the stride, not
  block-linear)` is at offset 466,125 (and `rows at the stride, not block-linear` at 466,190), so the rebuilt
  runtime carries the change.
- The number itself: for this descriptor the fixed layout takes the linear branch and returns
  `stride × height = 128 × 16 = 2048`, which is exactly the guest's `16 × align(16×4, 128) = 2048`, so
  `ctx.memorySize <= localmemsetupinfo.memorySize` now holds (`0x800 <= 0x800`).
- Not yet observed on the phone: whether this title has further asserts behind this one (the `nn::diag`
  no-op still swallows their messages) and whether 0x40-sized textures elsewhere in the library change
  anything visible — they only get a *larger* reported storage, which is what the Metal path already maps.
- The pack's `env.txt` has `DM_PROBE` / `DM_PROBE_ALL` removed again (backup: `env.txt.bak.p5probe`).

**Evidence.** `../ports/Persona5Royal-data/log.txt:104` (the probe line) and `:106` (the crash);
`main.patched.bin` @ `0x10189cc..0x10189f8` (the assert and its operands), `0x1012990`, `0x1011cb8`
(`str x23,[x8,#0x2e0]` = the summed field), `0x13144a0` (the builder filler, stride at `0x1314694`, flags at
`0x1314674`), `0x131628c`/`0x13162e8` (the two NVN slots), `0x1026e70` (the per-level size), the NVN
name→GOT map from the game's own loader at `main+0x1310560` (`0x2210798 = nvnTextureBuilderGetStorageSize`,
`0x22107a0 = GetStorageAlignment`, `0x220b828 = SetStride`, `0x220b830 = SetFlags`), and the GFD→NVN format
table at `main+0x2206718` (`0xb01 → 0x25`).

### 2026-11-26 (round 2) The crash read from the binary, before the probe (status: fixed — superseded by the entry above)

**Symptom.** Launch → the logo never appears. 0.95 s in the process dies:
`CRASH sig=4 addr=main+0x1028fbc pc=main+0x1028fbc lr=main+0x1028fbc sp=0x7a6239f5b0 thread '<pid>'`.
No `[RED]` line, 0 presents, frame 0. Both runs on the phone (`log.txt` 05:12, `log.prev.txt` 04:5x)
stop at the same pc, the same `sp` and the same register set: this is not intermittent.

**How far the guest got (log.txt, before the crash).** `nnosInitialize` → `nninitInitializeSdkModule`
(6 take-overs, all no-ops, among them `nndiagStartup` and `diag::InitializeApplicationAbortObserver`) →
`nninitStartup` → `[mem] heap 3.13 GB (heap region 3.25 GB)` → `nnMain` → `fs mount app0` (read-only) →
`oe::SetPerformanceConfiguration` (ignored) ×2 → `oe::SetFocusHandlingMode` → `ToCalendarTime` →
`[nvn] depth mode near`, `[nvn] window origin upper left` → `[vk]` Adreno 740, Vulkan 1.3.128, driver
512.676.1, timeline semaphores, BC, ASTC → 6 memory pools up to 1418 MB → `[nvn] window builder present
interval 1 (from libdmplay.so+0xc2610)` → `[nvn] WindowInitialize swap chain 2 textures, interval 1,
first 1920x1080 format 0x25` → `[nvn] TextureViewSetSwizzle not identity (2 2 2 1)` → three
`[vk] memory pool ... +0x2000000` (32 MB each) → the trap. There are **zero** `[RED]` lines. The three
guest threads (`update`, `render`, `resource`) exist and are all parked on condvars; the `main thread`
had run 0.64 s of CPU: not one frame was ever submitted.

**Cause (read off the binary, not guessed).**

1. The instruction at the crash pc *is* `0xe7ffdefe` — in `android/patched_v65536/main.patched.bin` at
offset `0x1028fbc` the four bytes are `fe de ff e7`, i.e. the game's own compiler-emitted **unreachable
trap**. It is not a host `brk`/`svcBreak`, not a rewriter site, not a gate, not an unpatched import:
`main.sites.tsv` has no relocation site at `0x1028fbc`, `main.fixups.tsv` patches nothing there, and the
rewriter's gates sit at `patch_off 0x3200000` (`0x3235xxx`, nine of them for `main`) — a different
region. `0xe7ffdefe` occurs 114× in main, 270× in sdk, 307× in subsdk0: it is ordinary compiler
padding, not something the port inserted. (The SDK's own aborts are `brk #0` = `0xd4200000`, 279 of
them in main — the crash is none of those.)
2. The trap is the tail of the game's **assert printer** at `main+0x1028f70`:
`ldr x8,[x8,#0xd50]` off `main+0x220b000` → the assert-handler pointer; non-null ⇒ tail-call it with
(file, line, function, condition); null ⇒ `adrp/add` the format string at `main+0x15b1f87`
("`\n\nassertion failed. file %s line(%d) function(%s) condition(%s)\n\n`"), `bl main+0x1028ea0`, then
fall into `0xe7ffdefe`. That is why `lr == pc`: the `bl` at `0x1028fb8` set `lr = 0x1028fbc`, and the
trap is the instruction at that address — not a call to itself.
3. The handler slot is null because the port takes `nn::diag` over as a **no-op** (`init takeover:
nndiagStartup (no-op)`, `init takeover: diag::InitializeApplicationAbortObserver (no-op)` in this very
log). Consequence, and the reason this case was hard to read: **the message the game wanted to print
never reaches `log.txt`**; the assert turns into a silent SIGILL.
4. Which assert: `main.sites.tsv` is silent, but the code is not — `bl main+0x1028f70` has exactly one
reachable caller on this path, `main+0x10189f4`, and it passes
file `D:/project/fiber/build/release/17_nx_release/program/library/needle/build/Rsdx/source/Graphics11/Device/RsdxDevice11.cpp`,
line **3262**, function **`SetupSurfaceInfoMemoryInside`**, condition
**`ctx.memorySize <= localmemsetupinfo.memorySize`** (strings at `main+0x15ad093`, `+0x1595d08`,
`+0x156fa59`). Immediately before it: `ldr x8,[sp,#0x2e8]` (`0x10189cc`), `cmp x8,x23`, `b.ls` past the
assert — so the game found the size it tracks in the Rsdx device context **larger** than the
surface-info memory it is about to set up. Both numbers are computed inside this same function
(`bl main+0x1011cb8` fills the local structure; `x23` is the value handed to the setup core at
`0x10188b4`), i.e. the game's own accounting disagreed with itself, which on the Switch it does not.
At the crash `x23 = 0x400`: the local requirement is **1024 bytes**. The ctx value was in `x8`, which the
assert's own `bl` clobbered — `x28 = 0x438` is the likely value but **I did not read it**, so it is not
claimed here (step 1 below reads it in one run).
5. The guest was 0.95 s from a cold start and had just made a window, a swap chain and three NVN memory
pools: the assert is about **surface-info memory accounting at device setup**, i.e. the first place
where the port's NVN answers meet the game's own layout arithmetic.

**Candidates, and what kills or keeps them.**
- **A — a host-answered NVN memory size / pool grant that disagrees with the game's accounting
  (kept, leading).** The last three log lines are host pool grants, and the assert compares a tracked
  size with a locally computed one; the fork has four upstream cases of exactly this class (`#233`
  "the command memory size was summed on every call", `#152`/`#60`/`#350` "every empty-pool grant took
  a whole 256 KB segment"). Nothing yet names the call, which is why step 1 exists.
- **B — a wrong NVN object size/layout for SDK 13 (kept, second).** The title is `nnSdk-13_3_2` (log)
  while the host was converted to SDK 16 sizes, and this profile is the provisional one. A host-filled
  struct read by the game at SDK-13 offsets would make a size field disagree by a few words exactly
  like this. Not proven: no other symptom of a wrong layout yet (relocations bound, device, window,
  swap chain and texture-view swizzle all came up), and 0x438 vs 0x400 is a 56-byte step, which fits a
  struct-size difference but also fits a count × stride difference.
- **C — killed: a rewriter trap, a gate, or an unpatched import.** See 1 above: no site, no fixup, gates
  elsewhere, the trap is the game's own padding, its `lr` is the return of a normal `bl`, and every
  weak import that was bound to 0 is logged by name (`glslcCompile*`, `nnosGetDefaultUserExceptionStack
  ForApplication`) long before this point; a call through one of those would fault at pc = 0, not here.
- **D — killed: a missing service, the shared font, an account/diag stub** (`#287`, `#311`, `#385`).
  Those crash in `sdk+…` inside the service call, and the shared-font ones fault on glyph lookup with a
  `[RED]`/`x1 = 0x25a1` signature. This log has no `[RED]` at all and the fault is inside `main`'s own
  code with the guest far past all of them.
- **E — killed as the trigger: the heap / `mem_reserve` guess.** The heap came up (3.13 GB of a 3.25 GB
  region), the guest ran 0.95 s of real work, and the assert is about a 1 KB structure, not the heap.
  `mem_used 0x4c00000` over the 64 MB deduction stays an **open risk for later** (the rewrite is
  bigger than the pool assumes), but it is not what kills this run.

**Proposed fix — three steps, in this order. No engine code was changed and nothing was rebuilt in this
round** (`rebuild-runtime` would overwrite the runtime the running game has mapped).

1. **Read the two numbers (no code change, no rebuild, one run — the player's step).** Add one line to
the data pack's `env.txt` (it is the app's runtime env file, `KEY=VALUE` per line):
   `DM_PROBE=main:0x10189d0`
   That is the `cmp x8, x23` straight after the sizes are loaded; `DM_PROBE` puts a `brk` there, prints
   `x0..` registers and a backtrace, runs the original instruction from a trampoline and carries on, so
   the run then dies exactly as now but the log carries **x8 = `ctx.memorySize`** and
   **x23 = `localmemsetupinfo.memorySize`** (plus the module map). Remove the line afterwards. This one
   run decides A against B and costs nothing.
2. **Make the game's asserts audible (host change, needs a rebuild — the generic fix).** In the host the
   `nn::diag` take-overs leave the game's own assert-handler slot (`main+0x220bd50`) null, so *every*
   Atlus assert becomes `0xe7ffdefe` with no explanation. Stop taking over
   `diag::InitializeApplicationAbortObserver` (or take it over and install a handler that prints the
   four arguments the game passes and returns), so `log.txt` shows
   `assertion failed. file … line … function … condition …` instead of a silent SIGILL. This is worth
   having whatever this one assert turns out to be: it is the difference between a 5-minute diagnosis
   and this one.
3. **The size fix itself; where it lands depends on step 1.**
   - If `x23` (the local requirement) is what the **host** granted/returned and `x8` is the game's own
     expectation → the port is granting a different NVN memory size than the game computed: fix in the
     nvn layer (`nxnative/dm/gfx/nvn/hle_nvn.c`, the pool/builders and `nvn_obj.h`), the `#233`/`#152`/
     `#60`/`#350` class.
   - If `x8` is larger because the host wrote an **SDK-16-sized object** into a struct the game reads
     with SDK-13 offsets → fix the object size table for this title's SDK (host change).
     **A profile-only fix does not exist for B**: the profile keys this fork reads are only identity,
     files, memory (`mem_reserve/mem_alias/mem_stack/app_pool/sys_resource/mem_used`), shader and app
     rows — I checked `nxnative/dm/games/**/game.tsv`, there is no NVN-size knob. So this round cannot
     promise a profile-only fix; it promises a measured one.
   - If the two numbers differ by a **count** (a limit the host answers, e.g. render-target or sampler
     counts — the KB's `#256` "answer 32 per stage" shape) → the fix is that answer, host side.

**Evidence.** `../ports/Persona5Royal-data/log.txt` (181 lines; the crash is at line 103) and `log.prev.txt`
(same pc/sp); `work/01004B10157F2000_build/android/patched_v65536/main.patched.bin` @ `0x1028fbc` =
`0xe7ffdefe`, @ `0x1028f70` = the assert printer, @ `0x10189f4` = the assert call site with the four
arguments, strings at `main+0x15b1f87`, `+0x15ad093`, `+0x1595d08`, `+0x156fa59`; `main.sites.tsv`
(4761 rows, none at the crash pc), `main.fixups.tsv`, `main.gates.tsv` (9, at `0x3235xxx`);
`profiles/01004B10157F2000/game.tsv` vs `profiles/01005CA01580E000/game.tsv` (same binary, same memory
keys — so the working profile offers no key to copy for this).

**What I could not determine.** (i) The `ctx.memorySize` value itself (clobbered by the assert's call) —
step 1 reads it. (ii) Which host call produced the disagreement, hence A vs B, hence the exact line the
fix touches: step 1 and step 2 are there to answer that. (iii) Whether the trap also fires on the
US/EU release: it is the *same binary* (`d4b150b2…`) but that profile was brought up on the Mac, not on
Android, so its `README.md` says nothing about this path. (iv) Whether further asserts follow once
this one is passed — the debug build's assert density in GFD is high, and with the message swallowed we
would not see them either.

## Upstream search
- 2026-11-26 (round 6) searched the knowledge base for both halves of this round: `kb_search.py "no pipeline skipped async pipeline
  background draw left out"` — **no entry**; and `--local "fragment shader missing black"`, which returns Splatoon 3's black-frame
  rounds. The one reusable fact from that local case: its `skipped (no pipeline 198)` was also **flat across presents 12 000 / 12 600 /
  13 200** (`gamespec/0100C2500FC20000/spec.md:125`), i.e. the same asynchronous-build class, and that case also ruled it out as a cause
  of a black frame. No case on this phone covers "a missing pixel shader paints nothing and is not counted". GitHub was not tried again:
  `tools/` still holds only `dmsh_xlate` (`upstream_pr.py` is absent) and the phone has no DNS for GitHub. No upstream PR is needed for
  this round either: the capture → pull → `shader_vk.py --capture` path is in the fork already (written for Xenoblade Chronicles 3), and
  round 5 proved it end to end on this device (30 418 → 30 454 shaders).
- 2026-11-26 (round 5) searched the knowledge base for this round's two questions: `kb_search.py "shader not in the bundle skipped"
  --symptom black`, `--local "black screen"`. The runtime-symptom side has **no entry** for "draws skipped as `no program`"; the
  `--local` search returned only Splatoon 3's black-frame cases (colour-target format / write mask / render area — not this: this
  title's skips are counted as `no program`, before any pipeline exists) and SSBU's font case. GitHub was not tried: `tools/` holds
  only `dmsh_xlate` (`upstream_pr.py` is absent) and the phone still has no DNS for GitHub, so this round is phone-local evidence
  only. The mechanism needed is already in the fork (`gfx_vk_shader.c` capture → `pipeline.pull_captures` → `shader_vk.py
  --capture`), written for Xenoblade Chronicles 3, so no upstream PR is required for the proposed step.
- 2026-11-26 (round 4) searched the knowledge base for the capture mechanism and for this symptom: `kb_search.py "captured shaders
  not in the bundle runtime capture"`, `"shader is not in the bundle"`, `"Xenoblade captured shaders translate next port"`,
  `"many shaders missing from bundle wrong picture"`, and `--local "shader not in the bundle"` — **no entry, and no case on this
  phone**. GitHub was not tried: `tools/upstream_pr.py` is not in this checkout (only `dmsh_xlate` and `kb_search.py` are under
  `tools/`) and `raw.githubusercontent.com` has no DNS here. The mechanism is not missing from this fork, though: `gfx_vk_shader.c`,
  `pipeline.py` and `shader_vk.py` all carry it and name Xenoblade Chronicles 3 as the game it was written for, so the likely
  upstream PR (P5R's `#179`, the profile + masked texture clears + cross-chunk copies) is not needed for this.
- 2026-11-26 (round 3) searched the knowledge base again for this class: `kb_search.py "LINEAR_RENDER_TARGET
  linear texture stride storage size"` and `"GetStorageSize"` — **no entry**; `--local` for the assert and the
  2× shape — **no case on this phone**. GitHub was not tried again: `raw.githubusercontent.com` has no DNS here
  and `tools/upstream_pr.py` is not in this checkout, so the fix above is written from the guest's and the
  host's own code, not copied from a PR. If upstream has a case, it would be "a LINEAR_RENDER_TARGET texture is
  laid out linearly" in `nvn_tex.c`; the fork's `nvn_mtl.m` and `hle_nvn.c` already treat 0x40 as linear in
  five places, so the layout was the one place left behind.
- 2026-11-26 (round 2) searched the port-failures knowledge base for this crash: `kb_search.py
  "SIGILL brk trap startup crash SDK nvn object size"`, `"assertion failed"`, `"memorySize surface
  info assert"`, `"NVN object size SDK 13 provisional profile"`, `--local "SIGILL trap at startup"`, and
  read `--docs --section "Crash"` (the whole runtime crash table). **No case carries this signature.**
  The closest shapes are `#233` ("the command memory size was summed on every call" — nvn memory-size
  bookkeeping), `#152`/`#60`/`#350` ("every empty-pool grant took a whole 256 KB segment"), and `#256`
  ("the host answered 128 for a per-stage sampler count" → answer 32) — all host-side NVN answers that
  disagreed with the game's own arithmetic. Also read `--docs --section "Crashes and boots"`
  (device-findings.md) for a phone-side match: none.
- 2026-11-26 (round 2) could not search GitHub again: `raw.githubusercontent.com` has no DNS on this
  phone and `tools/upstream_pr.py` is not in this checkout, so upstream `shirai91/nx2android` was read
  only through the knowledge base. If a PR covers "GFD/Rsdx `SetupSurfaceInfoMemoryInside` asserts on a
  provisional SDK-13 profile" it is not in the index (387 PRs); the index's Persona entry, `#179`, is
  the profile + masked texture clears + cross-chunk buffer copies, i.e. the shader/table side, not
  this.
- 2026-11-26 searched the port-failures knowledge base (`kb_search.py --docs "shader split found
  no shaders"`, plus a grep for `GFD|Atlus|Persona|GSC`). Found: `references/shader-split.md`
  lists CRI CPK as read in this fork and credits upstream `#179` with "the GFD `HNSHV002` shader
  caches"; the reference counts table gives "Persona 5 Royal 30 646"; the checksum list names
  `.GSC` as one of the magics to grep the RomFS for. No entry describes the record layout, and
  no reader for `GFS0`/`HHNEEDLE`/`HNSHV002` exists anywhere in `$NX2A_REPO` (grep for
  `HNSHV002|HHNEEDLE|GFS0|GFDNX` over every `.py`/`.c`: no hit).
- 2026-11-26 could not search GitHub: `raw.githubusercontent.com` has no DNS on this phone
  (`Temporary failure in name resolution`, the same reason the FPSLocker fetch failed), and
  `tools/upstream_pr.py` / `fetch.py` are not present in `$NX2A_HOME`. So: **PR `shirai91/
  nx2android#179`** ("Persona 5 Royal: Android profile, masked texture clears, cross-chunk
  buffer copies", state CLOSED, title ID `01005CA01580E000`) is named by the knowledge base as
  the one that carries this game's shader-cache reader and its profile — that is my pointer for
  the player, but I have **not seen its diff**, so it must not be claimed as a ready-made
  patch until someone opens it. Its file list (case index row 179) is the profile tables plus
  `nxnative/dm/android/gfx_vk_exec.c`, i.e. the *table* side of the shader cache.
- The practical shortcut, already on this phone: `profiles/01005CA01580E000/` holds the tables
  built by that reader for the same binary (30,646 shaders, `#NEEDLE@` labels). If a reader is
  ported and its labels match, this title's tables will come out the same way.

## Timeline
- 2026-11-26 06:20 round 6 opened on the player's 06:11 run (124 640 B, 228.3 s, 5999 presents). Round 5 verified and closed `fixed`
  (bundle 30 454, `no program 0`, 2 of 2 compute, 123 515 dispatches). Triage: not the `no pipeline` class — all 788 of those are the
  asynchronous pipeline build (0.017 % of 4 643 672 draws, 0.13/present, and no `[RED] graphics pipeline failed/skipped` line in the
  file proves no pipeline was refused). Found the real class: 14 keys `is not in the bundle`, all 14 pixel shaders (SPH0 0x65462, code
  512-1280 B), captured at 06:08-06:11, six of them within 3 ms at the 48 → 668 draws/frame scene switch at 43.51 s.
- 2026-11-26 06:24 the mechanism read in the engine: a missing pixel shader is drawn with `S.sh[1] == NULL`, so `outputs` 0 and every
  `wmask` 0 (`gfx_vk_exec_draws.inc:254,:257`) — painted nothing, counted nowhere (`skip_prog` at `:154` tests the *vertex* stage only).
  That is why `no program 0` and "black places in the battle" can both be true.
- 2026-11-26 06:26 checked the build tree: `work/01004B10157F2000_build/android/captured_shaders/` holds 36 files and **none** of the
  14 new keys, so the next build cannot pick them up by itself. Round 6 plan written (copy 14 → one App build → 30 468 shaders → same
  battle), with `DM_VK_PIPE_LOG=1` named as the no-rebuild probe if black survives. No file changed, no rebuild: status `pending
  approval`.
- 2026-11-26 06:00 the player's run (180 presents) has the black 3D scenes: the failed `render_cond` census is explained (it is a
  trace-pass line, `DM_VK_TRACE_PASS=-2` / `DM_VK_LIST_AT` only), the switch is proven compiled in (the off-branch strings are gone
  from `runtimes/…/libdmplay.so`), and the real cause is counted: `no program` skips 8 401/600 → 879 433/7 200 presents
  (25-52 % of draws), `dispatches 0` in all twelve reports, bundle still 30,418 shaders with 0 compute.
- 2026-11-26 round 5 opened. Compared the sets: 36 keys missing now (28 ps / 6 vs / 2 cs), all 36 in the pack, 9 not yet staged in
  `work/01004B10157F2000_build/android/captured_shaders/` (27 there); the pack's `shaders.dmsv` (05:10) predates the staging (05:33), so
  the round-4 re-port never ran.
- 2026-11-26 plan written: copy the 9 files, one App build (`shader_vk.py --capture` reads the build tree; `pull_captures` needs
  `--install`, which App mode is not), relaunch, acceptance = 30,454 shaders + no missing-shader line + `no program` ≈ 0 + dispatches > 0.
  No engine file, profile or runtime touched; status `pending approval`.
- 2026-11-26 05:38 the player's relaunch runs: frames come up, no CRASH — round 3 holds. But `shader … is not in the bundle` (8 keys)
  and one skipped draw at 1.438 s.
- 2026-11-26 round 4 opened. Counted the captures: 27 distinct keys over the two runs (8 in this one), all validated.
- 2026-11-26 the second RomFS CPK checked: `PATCH1.CPK` is one movie, `ALL_ASIA.CPK`'s only shader entries are the nine `.GSC`
  caches — path (a) dead.
- 2026-11-26 the nine caches decoded and counted again: 30,418 `0x98761234` magics, 30,418 records taken → nothing dropped; and the
  27 captured code areas are in none of the nine caches, nor in `main`/`sdk`/`subsdk0`/`PATCH1.CPK`/the package → path (c) dead.
- 2026-11-26 the porter's capture round trip read end to end (`gfx_vk_shader.c` write, `pipeline.pull_captures`, `input_key`,
  `shader_vk.py --capture`) — it is real and it is path (b); `pull_captures` runs only with `--install`, which the App's mode is not.
- 2026-11-26 the 27 captures copied into `<work>/01004B10157F2000_build/android/captured_shaders/` and re-validated (27/27, 19 ps /
  6 vs / 2 cs). No engine or profile file changed, no runtime rebuilt, no build started.
- 2026-11-26 05:12 the port builds and installs; the first launch dies 0.95 s in at `main+0x1028fbc`
  (`CRASH sig=4`), no `[RED]` line, 0 presents. A second run stops at the same pc and the same `sp`.
- 2026-11-26 round 2 opened (read-only: no engine change, no rebuild — the runtime is mapped by the
  running game). The trap byte pattern is `0xe7ffdefe` in `main.patched.bin` @ `0x1028fbc`; the rewriter
  patched nothing there (no site, no fixup; gates are at `0x3235xxx`).
- 2026-11-26 the trap resolves to the tail of the game's own assert printer `main+0x1028f70` (handler
  slot null → print → `unreachable`), and the printer is reached from `main+0x10189f4`: file
  `RsdxDevice11.cpp`, line 3262, `SetupSurfaceInfoMemoryInside`, condition
  `ctx.memorySize <= localmemsetupinfo.memorySize`.
- 2026-11-26 the null handler is explained by the port's no-op `nn::diag` take-overs in this very log —
  the assert message never reaches `log.txt`, which is why the crash looked like a bare SIGILL.
- 2026-11-26 candidates A (host NVN size/grant) and B (SDK-13 object size) kept, C/D/E killed with the
  evidence written up; plan (probe → make asserts audible → fix the size) written, status
  `pending approval`. Nothing changed, nothing built.
- 2026-11-26 case opened: build `55704f92…` failed in `shader split`, `shaders: 0`.
- 2026-11-26 RomFS is four files, two CRI CPKs; `ALL_ASIA.CPK` lists 74,113 entries — the CPK
  layer reads fine, so the container is not the problem.
- 2026-11-26 found `BASE/GFDNXHHPRESET1..8.GSC` + `_INIT.GSC` (154 MB) and confirmed them
  against `main`'s own strings (`GFDNXHHPRESET%d.GSC`, `gfdShaderCacheLoadBgThread`,
  `nvnProgramSetShaders`): Atlus GFD "Needle", not Unreal (`Unreal` appears 0 times in main).
- 2026-11-26 extracted all nine caches: 30,418 control-section + code-area pairs, every one
  passing the split's own `check()`; 1,104 vs, 29,314 ps, no duplicates.
- 2026-11-26 the player's `01005CA01580E000` profile (same main build ID) shows the label
  convention `…#NEEDLE@0x…` and 30,646 shaders — the reader exists upstream, not in this fork.
- 2026-11-26 root cause written up; fix (reader + dispatch line + `SINGLE_STAGE` entry +
  derived profile) proposed, status `pending approval`. No code changed, no build started.

- 2026-11-26 04:18 fix approved by the player ("嗯，重新构建吗" = yes, go ahead). Original `shader_split.py`
  copied to `orig/nxnative/dm/gfx/tools/shader_split.py`.
- 2026-11-26 04:20 `needle_shaders()` + the `GFS0` dispatch line + `'#NEEDLE@'` in `SINGLE_STAGE` written,
  `py_compile`d, and proven on the nine `.GSC` entries: 30,418 shaders (1,104 vs / 29,314 ps).
- 2026-11-26 04:20 profile `profiles/01004B10157F2000/game.tsv` added (from the US/EU profile, same build
  IDs, `romfs_marker CPK/ALL_ASIA.CPK`); `porter.profiles.by_title` finds it, `build_mismatch` is empty.
- 2026-11-26 04:21→04:40 the whole split run offline over this build folder's `extract/v1` (19 min, J=4):
  `shaders: 30418 (pixel 29314, vertex 1104); sources cpk 30418; variation pairs 2208`. Its three tables
  copied into the new profile, so the rebuild's split compares against tables made from this release's files.
- 2026-11-26 04:45 fix round closed: status `fixed`, nothing built or installed — the player rebuilds from
  the App's build page.

- 2026-11-26 05:20 round 3 (fix) opened; the player approved ("那开始吧"). Read the probe line
  (`x0=0x800 x8=0x800 x23=0x400 x28=0x438`) and settled the register question from the assert's own code:
  `cmp x8, x23; b.ls` = `ctx.memorySize <= localmemsetupinfo.memorySize`, so x8 = ctx = 2048, x23 = local = 1024.
- 2026-11-26 05:22 mapped the guest's NVN slots by reading its loader at `main+0x1310560` (name → GOT entry):
  `0x2210798 = nvnTextureBuilderGetStorageSize`, `0x22107a0 = GetStorageAlignment`. The provision the game
  allocates from is the host's storage-size answer, not a pool grant.
- 2026-11-26 05:24 found the texture: 16×16 R8G8B8A8 (GFD 0xb01 → NVN 0x25), stride 128, flags
  IMAGE|LINEAR_RENDER_TARGET (0x44). The game computes 16 × 128 = 2048 by its own arithmetic; the host's
  `nvn_tex_layout` gave the block-linear 1024 because it only tested `flags & 0x10` (LINEAR) for the linear
  layout — while `nvn_mtl.m`/`hle_nvn.c` already treat 0x40 as linear in five other places.
- 2026-11-26 05:27 originals copied to `orig/`; `nvn_tex.c:118/153/162` (`0x10` → `0x50`) and `hle_nvn.c:330`
  (`log_lrt`) changed. Pack `env.txt`: `DM_PROBE` / `DM_PROBE_ALL` removed.
- 2026-11-26 05:28 `rebuild-runtime` → `compiled 204 sources, 0 failed` (the first link attempt segfaulted in
  `ld.lld`; the re-run linked), `libdmplay.so` 2,262 KB stripped, runtime updated. The new log string is in
  `runtimes/01004b10157f2000/libdmplay.so` at offset 466,125 — the change is in the binary.
- 2026-11-26 05:30 status `fixed`; the player relaunches the game (no re-port, no reinstall).

## Case index row
Round 6 (the battle scenes' black 3D — the missing pixel shaders, and why nothing counted them):
```json
{"number": "case-01004B10157F2000-missing-pixel-shaders-silent-black", "title": "fix(porter): translate the 14 pixel shaders the game sets that the bundle lacks — a missing pixel shader paints nothing and is counted nowhere, which is the battle scenes' remaining black 3D", "symptom": "black", "game": "Persona 5 Royal (Asian release)", "ids": "01004B10157F2000", "files": [], "summary": "The battle scenes' 3D is partly black while `skipped (no program 0)`: 14 keys are `is not in the bundle`, all pixel shaders (SPH0 0x65462, code 512-1280 B), captured at 06:08-06:11 with six of them inside 3 ms of the switch to 668 draws a frame; a missing fragment stage keeps `S.prog_ok` true and the draw runs with `outputs` 0 and every colour write mask 0 (gfx_vk_exec_draws.inc:254,:257), so the pass clears and nothing paints and skip_prog (:154) counts only the vertex stage — `skipped (no pipeline 788)` is a different, harmless class (the asynchronous pipeline build, 0.017 % of 4 643 672 draws, no pipeline failure line in the log); the fix is the 14 files copied into <build>/android/captured_shaders and one App build (30454 -> 30468)."}
```
Round 5 (the black 3D scenes — the skipped draws counted, one build is the measurement) — **fixed, verified**:
```json
{"number": "case-01004B10157F2000-black-scenes-skipped-draws", "title": "fix(porter): the port never ran after the captures were staged, so the bundle still has no capture in it — 25-52 % of draws are skipped as 'no program' and no compute dispatch ever runs", "symptom": "black", "game": "Persona 5 Royal (Asian release)", "ids": "01004B10157F2000", "files": [], "summary": "The 3D scenes are black because the replay drops 8 401 of 15 000 draws in the first 600 presents (879 433 by present 7200) as 'no program' — the bound program's vertex shader key is not in the bundle — and because the bundle holds 0 compute shaders so every dispatch is skipped (dispatches 0 in all twelve reports); the 36 keys it lacks are all in the pack's captured_shaders/ (28 ps / 6 vs / 2 cs) but the bundle still reads 30 418 shaders because the port was made at 05:10, 22 minutes before the captures were staged, so the fix is one App build with the 36 files in <build>/android/captured_shaders (shader_vk.py --capture reads it; pull_captures needs --install, which App mode is not); the render_cond census line is a DM_VK_TRACE_PASS=-2 trace line and proves nothing about that switch, which is compiled in and does nothing for this title."}
```
Round 4 (the missing shaders — staged, the player's re-port is the measurement):
```json
{"number": "case-01004B10157F2000-captured-shaders-merge", "title": "fix(porter): merge the device's captured_shaders into the bundle — 27 shaders Persona 5 Royal sets are in no game file (2 of them compute, which the GFD caches never hold)", "symptom": "missing", "game": "Persona 5 Royal (Asian release)", "ids": "01004B10157F2000", "files": [], "summary": "27 distinct shaders the game sets (19 ps, 6 vs, 2 cs) are in none of the nine GFD caches, main/sdk/subsdk0, PATCH1.CPK or the 30,418-shader package, so the bundle cannot carry them and every draw they belong to is skipped; the host's own capture folder supplies them, and because pipeline.pull_captures only runs with --install (not the App's mode) the 27 files were staged into <build>/android/captured_shaders so the next port's shader_vk.py --capture translates them into shaders.dmsv."}
```

Round 3 (the runtime fix, fixed and rebuilt — awaiting the player's relaunch):
```json
{"number": "case-01004B10157F2000-linear-render-target-storage", "title": "fix(nvn): size a LINEAR_RENDER_TARGET texture linearly (rows at its stride) so GFD's surface-info memory is not half of what the game computes", "symptom": "crash", "game": "Persona 5 Royal (Asian release)", "ids": "01004B10157F2000", "files": ["nxnative/dm/gfx/nvn/nvn_tex.c", "nxnative/dm/gfx/nvn/hle_nvn.c"], "summary": "The launch died at the tail of the game's own assert prefix (RsdxDevice11.cpp:3262, ctx.memorySize <= localmemsetupinfo.memorySize, ctx 2048 vs local 1024) because nvn_tex_layout counted only NVN_TEXTURE_FLAGS_LINEAR (0x10) as linear, so a 16x16 R8G8B8A8 LINEAR_RENDER_TARGET surface-info texture with stride 128 was sized as one block-linear GOB (1024) instead of 16 rows x 128 (2048); the mask is now 0x50 (LINEAR | LINEAR_RENDER_TARGET), matching what nvn_mtl.m already maps, and the runtime was rebuilt."}
```

Round 2 (the runtime case, provisional - the fix is not verified yet; the round is `pending approval`):
```json
{"number": "case-01004B10157F2000-rsdx-surface-info-assert", "title": "fix(nvn): the game's own GFD/Rsdx assert ctx.memorySize <= localmemsetupinfo.memorySize fires at the first surface-info setup, and the port's no-op nn::diag takeover turns it into a silent SIGILL", "symptom": "crash", "game": "Persona 5 Royal (Asian release)", "ids": "01004B10157F2000", "files": ["nxnative/dm/host/hle_diag.c", "nxnative/dm/gfx/nvn/hle_nvn.c"], "summary": "The port dies 0.95 s in at pc=0xe7ffdefe, the tail of the game's own assert printer (RsdxDevice11.cpp:3262, SetupSurfaceInfoMemoryInside, ctx.memorySize <= localmemsetupinfo.memorySize) with the local requirement at 0x400; the assert handler slot is null because nn::diag's init is a no-op, so the message is never printed and the trap reads as a bare SIGILL - the plan is a DM_PROBE=main:0x10189d0 run to read both sizes, then make asserts audible, then fix the size (host NVN, not profile)"}
```

Round 1 (closed, fixed and verified offline):
```json
{"number": "case-01004B10157F2000-gfd-needle-shaders", "title": "fix(shader): read the Atlus GFD Needle shader cache (GFDNXHHPRESET*.GSC inside the CRI CPK) so the split finds Persona 5 Royal's 30418 shaders", "symptom": "shader", "game": "Persona 5 Royal (Asian release)", "ids": "01004B10157F2000", "files": ["nxnative/dm/gfx/tools/shader_split.py"], "summary": "The shader split found 0 shaders because this fork had no reader for the GFS0/HHNEEDLE/HNSHV002 records of the Atlus GFD shader cache (NVN control section + code area) that RomFS keeps inside CPK/ALL_ASIA.CPK; a needle_shaders reader dispatched from scan_blob on the GFS0 magic finds all 30,418 (1,104 vs / 29,314 ps), and a profile derived from the US/EU one with tables made from this release's own files gets the build past stage 5/8."}
```

## Red lines
- Never delete or overwrite the player's data packs or game profiles (the existing
  `01005CA01580E000` profile stays untouched; this title gets a new folder).
- Game files and keys never go into the case file.
- No code changes without the player's confirmation: this file only holds the plan.
- If a case run for this game is already going, do not start another.
- 2026-11-26 04:45 the appended fix-round timeline moved into "Timeline" above.

## Timeline (fix round, kept for the record)
- 2026-11-26 04:18 fix approved by the player ("嗯，重新构建吗" = yes, go ahead). Original shader_split.py
  copied to orig/nxnative/dm/gfx/tools/shader_split.py.
- 2026-11-26 04:19 `needle_shaders()` + the `GFS0` dispatch line + `'#NEEDLE@'` in SINGLE_STAGE written and
  `py_compile`d. First offline run proved the record layout (control length at +0x20, code header right
  after it, code length at ctl+0x704): **30,418 shaders, 1,104 vs / 29,314 ps** from the nine
  `.GSC` entries of `ALL_ASIA.CPK`, labels `/CPK/…/BASE/GFDNXHHPRESET<n>.GSC#NEEDLE@0x…`.
- 2026-11-26 04:20 profile `profiles/01004B10157F2000/game.tsv` added (derived from the US/EU profile, same
  build IDs, `romfs_marker CPK/ALL_ASIA.CPK`); `porter.profiles.by_title(0x01004B10157F2000)` finds it.
