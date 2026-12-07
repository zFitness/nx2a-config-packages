# Shin Megami Tensei 5 Vengeance (0100FD401AB0E000) case file

## Current state
Build fixed. The shader split now runs with the game's own Oodle decoder (dmhost built on the phone as a tool; 19,746 shaders in 18:30, no red line), the Vulkan shaders translated (19,942), the host built and the data pack written: `/data/user/0/com.nx.arm/files/ports/5Vengeance-data` (43 files, 0.4 GB, config `0100FD401AB0E000--20261206-205341`). Full build ≈ 27 min. Next: the player launches the game from the app (stage 2) — the profile is provisional (heap keys guessed), and upstream reports a tutorial-battle softlock on the Mac host (seedds #1034/#2345), so a runtime case may open.

## Lifecycle
Current stage: 2 (runtime) — the build is fixed; the player's first run decides stage 2
- [x] stage 0 - assets and identification: done — XCI base (HK, v0, build c60bbee6786a16db...), update v196608 (1.0.3) and 7 licence-only DLCs identified; survey report written
- [x] stage 1 - it builds: done — stages 6-9 all green in the re-run (shader split 19,746 shaders in 18:30 with the local decoder, Vulkan shaders 19,942 in 3:52, host 0:02, data pack 43 files 0.4 GB); pack at files/ports/5Vengeance-data
- [ ] stage 2 - it runs correctly: not reached — the player's first run; the profile is provisional (provisional RED in the build log is the reminder), and seedds #1034/#2345 (tutorial-battle softlock after the first attack) may apply
- [ ] stage 3 - performance and stability: not reached (60 fps FPSLocker config fetch failed offline; retriable when the phone has network)
- [ ] stage 4 - the player confirms it is playable: not reached
- [ ] stage 5 - it can go upstream: not reached (shirai91/nx2android #90 is the open upstream issue this case answers)

## Build problems

### 2026-12-07 Shader split fails: UE4 v11 paks with inline Oodle-compressed shaders get no decoder (status: fixed) [stage 1]
FIXED 2026-12-07, config: `0100FD401AB0E000--20261206-205341` (overlay: `nxnative/dm/gfx/tools/uepak.py`, `porter/phone_port.py`, `porter/pipeline.py`; manifest lists all three).
Verification: the re-run with `--config` printed the new graphics-check line (6 paks named), built dmhost as a tool in 11 s, ran the split with up to 13 serve processes and completed it in 18:30 with 19,746 shaders and zero `[RED] Oodle` lines (the failed run red-stopped on its first Oodle block); stages 7-9 green (Vulkan shaders 19,942 in 3:52, host 0:02 reusing the tool build's objects, data pack 43 files 0.4 GB → files/ports/5Vengeance-data). Remaining REDs are bring-up notes only: provisional profile, offline FPSLocker fetch, no heap check (provisional).
Symptom: build fails at stage 6/9 shader split (~10 min in). Eight identical red lines
`[RED] Oodle- or LZ5-compressed game files: set DM_OODLE_HOST ... and DM_OODLE_MODULES ...`
followed by `RuntimeError: 8 of the 8 forked children failed` and exit 1. The Python
`SemLock`/`FileNotFoundError` traceback in the log is NOT the cause: it is the designed
no-`/dev/shm` fallback (`forkpool.py`) working — `note: no process pool (...) the work runs in
forked children` precedes it, and the 8 red lines are the 8 forked children's deliberate stop
messages (`red()` raises SystemExit, forkpool delivers them to the parent).

Cause: SMT5 Vengeance is Unreal Engine 4 (SDK 15.3.2, markers Unreal/Unreal 4 + CRIWARE). Its
RomFS holds 6 version-11 paks (13.57 GB, pakchunk0..5-Switch.pak) whose shader layout is
**inline** — zero `.ushaderbytecode` shader code archives, one `GlobalShaderCache-Switch.bin`
and ~100 000 `.uexp` cooked packages — and whose entries are **Oodle**-compressed (index not
encrypted). The phone pipeline sets up the game's own Oodle decoder for three shapes only:
shader code archives in v11 paks (`ue_decode` → `device_ue`), legacy v4/v8 paks with LZ5
(`ue_legacy` → `device_ue_legacy`), and GFPAK/Trinity/PKZ archives (`oodle_packs` →
`device_oodle`). Measured on the extracted RomFS, all three counts are 0
(`uepak.shader_archive_sources` → [], `io_shader_tocs` → [], `legacy_decoder_paks` → []),
so `check_graphics` sets no `why`, builds no dmhost, and passes no `DM_OODLE_HOST` /
`DM_OODLE_MODULES` to the split. The split's inline path (`ue_legacy_jobs` takes v11 paks with
`shader_layout() == 'inline'`; `ue_legacy_shaders` reads each member with `pk.read(name,
decode=oodle)`) was written for this shape and would work — its `oodle()` serve mode just needs
the two env vars, which nothing sets for inline+Oodle. First Oodle block → red line in every
worker → build stops.

Proposed fix: teach the phone pipeline the "version-11 pak, shaders inline, Oodle-compressed"
shape: detect it at the graphics check, and before the shader split build the host as a tool
(`oodle_host()` → dmhost, the same local decoder the GFPAK path uses — the phone app's porter IS
the device) and run the split with `DM_OODLE_HOST=<dmhost>` and
`DM_OODLE_MODULES=<self.patched>` (the rewritten modules; the split's `oodle()` serve mode then
decodes Oodle blocks with the game's own OodleLZ_Decompress, one decoder process per worker).
No shader_split.py change needed; no game-profile-only fix exists (the gating is code).
Engine/porter layer → config overlay files: `porter/phone_port.py` (and the same detection in
`porter/pipeline.py` so a PC port gets the loud message), `nxnative/dm/gfx/tools/uepak.py`.

Evidence:
- builds.py: fc366c2f failed at "shader split (597s)"; stages 1-5 fine (nx_extract, update v196608, 7 DLCs, rewrite of main 48.6 MB + sdk + subsdk0 all completed).
- work/.../logs/shader_split.log: `note: no process pool (FileNotFoundError...) the work runs in forked children`, then 8× the Oodle red line (= the children's messages), then the fork_map RuntimeError with the SemLock FileNotFoundError as its chained context.
- Ran the porter's own detection on the extracted RomFS (`extract/v196608/RomFS`): `shader_archive_sources` [], `io_shader_tocs` [], `legacy_decoder_paks` []; per-pak: all 6 ver 11, layout `inline`, 0 `.ushaderbytecode`, entries sampled `{'Oodle': ..., '': ...}` (e.g. pakchunk0: 173 375 files, 82 134 .uexp, 1 global shader cache; pakchunk3: 40 076 files, 19 265 .uexp), index unencrypted. `profile_guess.shader_sources` therefore computes `ue_decode = (False, ...)` and the pipeline skips every decode stage.
- Code: `phone_port.check_graphics` (736-761), `pipeline.check_graphics` (521-556) — the raise loop fires only when a source was detected, so nothing stopped the build; `phone_port.shaders` (931-947) runs the split with `self.env` and no Oodle env; `shader_split.oodle` (1271-1281) red-lines without `DM_OODLE_HOST`/`DM_OODLE_MODULES`; `ue_legacy_jobs`/`ue_legacy_shaders` (1478-1538) handle v11 inline paks with `decode=oodle`; `local_oodle_job` (363-381) shows the local dmhost + `self.patched` invocation the fix reuses; `oodle_host` (346-354) builds dmhost.
- Non-fatal, noted: `[RED] 60 fps: FPSLocker ... could not be fetched (Temporary failure in name resolution)` — the phone had no network at build time; built-in profile patches unaffected. Also two earlier 0-second failed builds in the history (the update NSP 0100FD401AB0E800 alone, which has no base game, and a duplicate tap on the XCI).

Plan:
- [x] 1. Add `uepak.oodle_inline_paks(romfs)` (version-11 paks with `shader_layout() == 'inline'` and at least one Oodle-compressed entry; same shape as `legacy_decoder_paks`) - verified: on the extracted RomFS (extract/v196608/RomFS) it lists all 6 paks (pakchunk0..5-Switch.pak) in 0.2 s; the predicate rejects ''/Zlib/Gzip/LZ4 (a zlib/LZ4 inline game lists none — OCTOPATH TRAVELER itself is not on this phone, so the negative arm is verified at the predicate level, which is the split's native-decode set) and a real census of pakchunk1 confirms the shape (393 files: 388 Oodle, 5 stored, layout inline, version 11).
- [x] 2. `check_graphics` in `phone_port.py` (and `pipeline.py`): when `oodle_inline_paks` is non-empty, say so and set a flag (e.g. `self.ue_inline_why`); no BuildError — the decoder runs locally on the phone - verified: the re-run's log shows the new line at the graphics check ("6 version-11 Unreal pak(s) with the shaders inline ... Oodle-compressed (pakchunk0..5-Switch.pak): the shader split decodes their entries with the game's own decoder built here (dmhost, DM_OODLE_HOST)") and stages 1-4 match the last run exactly; `pipeline.py` raises the loud message for a PC port instead.
- [x] 3. `shaders()` in `phone_port.py`: when the flag is set, build dmhost once (`self.oodle_host()`) and run `nsp.split_shaders` with `DM_OODLE_HOST=<dmhost>` and `DM_OODLE_MODULES=str(self.patched)` added to the env - verified: done through `split_shaders`'s existing `oodle=` seam (a hook that builds dmhost and returns the two vars — called only when the split runs, so a reused split builds no dmhost); `shader_split.log` has no `[RED] Oodle- or LZ5-compressed` line and the split completed (19,746 shaders, 18:30, 13 serve processes at peak).
- [x] 4. Contingency, only if step 3 is too slow on the phone — NOT NEEDED: the split completed in 18:30 with ~5 GB memory free (MemAvailable 507 MB×10 at peak), no memory pressure, no restriction of the serve decode required.
- [x] 5. Full build to the APK - verified: stages 7-9 green — Vulkan shaders ✓ (3:52, 19,942 of 19,942, 246 MB), host ✓ (0:02, the oodle tool build's objects reused by design), data pack ✓ (43 files, 0.4 GB) — app mode packs no APK: the pack is `/data/user/0/com.nx.arm/files/ports/5Vengeance-data` and the app runs the game from it; the player's first run is the next step (stage 2).

Implementation notes (fix landed in config `0100FD401AB0E000--20261206-205341`, overlay copies of `nxnative/dm/gfx/tools/uepak.py`, `porter/phone_port.py`, `porter/pipeline.py`; all py_compile clean, manifest recorded): `phone_port.shaders()` passes the new `ue_inline_oodle()` hook through `split_shaders`'s existing `oodle=` seam ("a function that builds the host and returns DM_OODLE_HOST / DM_OODLE_MODULES; called only when the split runs" — so dmhost is built only when the split is not reused); the hook returns `{'DM_OODLE_HOST': str(dmhost), 'DM_OODLE_MODULES': str(self.patched)}`. The split env keeps the guest LD_LIBRARY_PATH (the phone's rootfs python cannot start without it — verified: `env -u LD_LIBRARY_PATH python3` fails on libm.so.6), and the guest dirs hold versioned glibc sonames only (no unversioned libc.so/libm.so/libdl.so/liblog.so/libz.so/libc++_shared.so shadowing bionic's DT_NEEDED), so the dmhost the split spawns inherits a safe path; `ue_inline_oodle()` chmods dmhost 0o755 like `local_oodle_job` does. `pipeline.py` raises the loud message instead (the PC has no local decoder: the serve pipe cannot run over adb).

## Upstream search
- 2026-12-07 memory_search (case/doc/issue/pr; keywords: build failure, Oodle Unreal pak decoder Android, DM_OODLE_HOST, inline shaders Oodle cooked packages global shader cache, shared material shader code off, Shin Megami Tensei Vengeance): the fork knows the inline shape for LZ4 — nx2androidX PR (zFitness/nx2androidX #103, commit 587afe3c2138) "a version-11 Unreal pak with the shaders inline in the cooked packages" (LZ4 records in .uexp; already in this tree's `ue_legacy_jobs`), shirai91/nx2android #429 (Tetris Effect: Connected, LZ4 inline in IoStore + GlobalShaderCache). The device/local Oodle stages exist since #208 ("device-Oodle stage") after #70/#75 (Octopath Traveler, the old "boots the game in the Mac host" wall). #124 (FINAL FANTASY RESONANCE) covers the IoStore shape. No merged fix covers version-11 inline + Oodle on the phone.
- 2026-12-07 upstream_pr.py (GitHub reachable): "version-11 Unreal pak with the shaders inline in the cooked packages" → shirai91 #484 (Octopath II profile, open), #729 (pak version 7, merged, unrelated), #402 (split does not read modern paks whole, merged), seedds #917 (v8 as legacy, closed). "Shin Megami Tensei Vengeance" (issues) → **shirai91/nx2android #90 (open): "Shin Megami Tensei 5 Vengance Cannot be Ported Yet"** — the same game blocked on the same decoder step, older wording ("needs a step that boots the game in the Mac host (6 Unreal pak(s)...)"); still open, so no upstream fix to copy — this fork's local decoder is the way past it. seedds/nxnative #2345 and #1034 (closed): SMT5V runtime softlock after the first attack in the tutorial battle — evidence the game boots on the Mac host; relevant later at stage 2.

## Timeline
- 2026-12-06 20:29 player started the first build from the builds page (XCI base + update + DLC); 20:39 build failed at shader split (597 s)
- 2026-12-07 case opened; builds.py + log triage: failed at shader split, 8/8 forked children, Oodle red line; SemLock traceback identified as the designed /dev/shm fallback, not the cause
- 2026-12-07 root cause measured on the extracted RomFS: 6 v11 paks, layout inline, Oodle entries, all three decoder detections 0 → pipeline sets no decoder → split red-stops
- 2026-12-07 upstream searched (memory corpus + GitHub): same-shape fixes exist for LZ4 inline and IoStore; SMT5V itself is upstream issue #90 (open, no fix); proposal written, pending approval
- 2026-12-07 player confirmed the fix; working config started (0100FD401AB0E000--20261206-205341); overlay copies of uepak.py / phone_port.py / pipeline.py written and recorded
- 2026-12-07 plan item 1 verified: oodle_inline_paks lists all 6 paks on the extracted RomFS, predicate excludes zlib/LZ4 (negative arm verified at the predicate level; no other Unreal game on this phone)
- 2026-12-07 full port re-run started with --config (fix phase, items 2-5)
- 2026-12-07 plan item 2 verified in the live build log: check_graphics prints the new line (6 version-11 paks, inline+Oodle, dmhost DM_OODLE_HOST) and stages 1-4 match the last run exactly; rewrite reused and passed
- 2026-12-07 dmhost built as a tool in 11 s (stage 6/9), the split is running with 13 serve processes (the game's own OodleLZ_Decompress) and no [RED] Oodle line after 13 min — the previous run red-stopped on its first Oodle block
- 2026-12-07 21:31 ✓ shader split (18:30): 19,746 shaders, zero Oodle red lines — item 3 verified; item 4 contingency not needed (~5 GB free at peak)
- 2026-12-07 21:35 ✓ Vulkan shaders (3:52, 19,942), ✓ host (0:02), ✓ data pack (0:01, 43 files 0.4 GB) → files/ports/5Vengeance-data; full build ≈ 27 min, items 2-5 ticked, entry (status: fixed)
- 2026-12-07 case closed: config recorded (record syncs the settled spec.md into the config), fix lock released (done), lesson in local-cases.md

## Case index row
```json
{"number": "case-0100FD401AB0E000-oodle-inline-v11-paks", "title": "fix(porter): v11 paks with inline Oodle shaders get the local dmhost decoder at the split", "symptom": "build", "game": "Shin Megami Tensei 5 Vengeance", "ids": "0100FD401AB0E000", "files": ["nxnative/dm/gfx/tools/uepak.py", "porter/phone_port.py", "porter/pipeline.py"], "summary": "The build red-stopped at the shader split: UE4 version-11 paks keep the shaders inline in Oodle-compressed cooked packages, a shape none of the three decoder detections counts, so the split ran without DM_OODLE_HOST and every forked child red-lined on its first Oodle block. uepak.oodle_inline_paks() detects the shape; phone_port.check_graphics sets ue_inline_why and shaders() hands split_shaders's oodle= seam a hook that builds dmhost (oodle_host) and returns DM_OODLE_HOST / DM_OODLE_MODULES (the rewritten modules); pipeline.py raises a loud message for PC ports instead. Split then completed: 19,746 shaders in 18:30, build green to the data pack. Upstream: shirai91/nx2android #90 (same game, open)."}
```
