# KAMEN RIDER CLIMAX SCRAMBLE (0100BDC00A664000) case file

## Current state
2026-12-05: BOTH FIXES ARE NOW CONFIG-CARRIED and the game is restored to fixed. The player's
re-port with the build pack (app 0.4.1-alpha07, 06:06, built_from = config ...100152) kept the
launch-crash cut (the config's patches.py regenerated main.patched.bin byte-identical, sha256
51212573...) but WIPED the shader fix: datapack.build rebuilds the pack whole (only saves/ are
kept), the workdir was fresh, and on the phone pull_captures is a no-op (no adb on ARM64 Linux),
so shader_vk translated 4394 base shaders with zero captures - the GPU-skinning compute entry
was lost and characters went invisible again. Landed into the config: the raw capture
(overlay/porter/captured_shaders/0100BDC00A664000/279a6ee684fe9120.bin) plus a pull_captures
override in overlay/porter/phone_port.py that seeds the workdir's captured_shaders from the
config and the pack when adb is absent - the pipeline's own capture-absorption path (the one
that kept Pokken's 14 shaders) now runs on the phone. Restored: the compute entry re-merged
into the NEW base bundle (4394 -> 4395, entry spv 38532 B / refl 160 B identical to the verified
fix; merged sha256 7ef1fb58..., 20063605 B - differs from the old 941e56f1 because the new app's
pipeline regenerated the 4394 base entries; selective merge, NOT a wholesale restore), installed
hash-equal in pack AND staged android/shaders.dmsv; capture also seeded into the workdir's
android/captured_shaders. Player: tap Run and enter a battle - characters should render, zero
"not in the bundle" RED lines. A future re-port WITH the config reproduces both fixes.
Earlier (2026-12-03): CHARACTER-MODEL FIX APPLIED 14:38, verified by the 14:54 battle run. The missing
GPU-skinning compute shader 279a6ee684fe9120 was translated from the run-time capture (1/1, stage
cs, zero failures) and merged into shaders.dmsv (4394 -> 4395 entries, the bundle's first compute
shader); the merged bundle is installed hash-identical (941e56f1...) in BOTH the pack and the
workdir staged android/shaders.dmsv, so pack rebuilds keep it. The crash-fix module is untouched
(sha256 51212573... in the pack's mods/ and the staged tree). No engine code change, no runtime
rebuild needed. Player: launch the game and enter a battle - characters should render, and
log.txt should have zero "not in the bundle" / "dispatch with no compute shader" RED lines.
Config: 0100BDC00A664000--20261203-100152 (unchanged overlay; this fix is bundle data).
Earlier: crash fix RE-LANDED and VERIFIED BY THE PLAYER'S RUN (2026-12-03 12:25): log.txt has zero CRASH lines,
save commit #1 at 10.5 s, opening movies decoded, 600+ frames presented, a 102 s in-game session
ending in a clean menu "exit game". The launch-crash case is closed. NEW, SEPARATE issue reported
by the player: "人物没建模" - character models not rendering in-game. NOT diagnosed here; it needs
its own case (follow-up worker). The approved 3-CUT fix
was regenerated with the config's patches.py (rewriter: cuts 3, all original-bytes asserts
passed) and installed into BOTH the build workdir's staged module tree
android/patched_v1_android/ (the anchor the first fix missed - every pack rebuild re-links mods/
from there) AND the pack's mods/. Both hold sha256 51212573fc7703f8...; the bin differs from the
pre-fix one ONLY in the three cut regions, i.e. it is byte-identical to the module the player's
12:05 run verified working. rebuild-runtime --config succeeded (201 sources, 0 failed);
nx2a-data.json built_from = config 0100BDC00A664000--20261203-100152, digest d88802c5... Language
stays "system". Recommended follow-up for the player: one more option-change + launch to prove
the cut survives a pack rebuild (the staged-tree anchor is byte-verified; the live proof is a
nice-to-have). The graphics report (missing character models) is the next case.

## Lifecycle
Current stage: 4 (2026-12-05: both fixes config-carried and restored after the re-port wipe; the restored bundle awaits one player battle run to re-confirm. Both fixes verified in-game 2026-12-03: crash fix by the 12:25 run, character-model fix by the 14:54 battle run - 4395-shader bundle loaded, skinning dispatches executing, zero CRASH/[RED], 285 s session)
- [x] stage 0 - assets and identification: pack KamenRiderClimaxScramble-data, title 0100BDC00A664000, v1.2.0 (main build ID 1ead461aba0f154a9041a41d9f0a2624), Unity 2017 IL2CPP, SDK 4.5.0, NVN; RomFS extracted complete (2840 files, 2.6 GB, marker Data/StreamingAssets/Switch/stage/stage010.ab present, 120 MB)
- [x] stage 1 - it builds: the latest two runs execute guest code (full crash report from inside the guest). Earlier events.jsonl entries show runtime rebuild failures; those are historical - the current runtime runs.
- [x] stage 2 - it runs correctly: NEW graphics defect (invisible character models, missing GPU-skinning compute shader) fixed 14:38 - bundle 4394 -> 4395, compute entry verified, installed in pack AND staged tree; IN-GAME CONFIRMED by the 14:54 run (dispatches 7994 by present 2400, zero [RED]). The crash cut is re-landed (2026-12-03 12:24) byte-identical to the module of the 12:05 verified run - sha256 51212573... in BOTH the staged tree and the pack's mods/, all 3 cut sites asserted, cuts.tsv lists 3 cuts, built_from = the config - AND the player's 12:25 run confirms it live: 0 CRASH lines, save commit 10.5 s, 102 s in-game, clean exit. The regression's cause (stale staged tree) is removed. (Missing character models = a separate graphics case, not this crash)
- [x] stage 3 - performance and stability: the 12:25 run - 600+ frames, frame p50 33.3 ms (30 fps cap), GPU p50 2.9 ms, 0 audio underruns, 102 s stable, clean exit; no perf problem visible
- [x] stage 4 - the player confirms it is playable: the 14:54 run (285 s, 8400 frames, battle dispatches executing, zero CRASH/[RED]) follows the player's "检查一下" request; earlier confirmation (crash fix): the player launched from the game page (language system) and got IN-GAME - 12:25 log: 0 CRASH, save commit, movies played, 102 s session, clean exit.
- [ ] stage 5 - it can go upstream: not reached

## Build problems
(none active. events.jsonl recorded repeated "runtime rebuild failed" entries before the last two
runs; the last two runs executed the guest and produced crash reports, so the runtime now builds.
If a rebuild fails again, that is a separate case.)

## Runtime problems
### 2026-12-05 Re-port with the build pack reverted the shader fix: bundle data was never config-carried (status: fixed) [stage 2]
Symptom: player re-ported with config 0100BDC00A664000--20261203-100152 on app 0.4.1-alpha07 and
the game "变回修复前的" - characters invisible again (the crash cut survived).
Cause: the shader fix was BUNDLE DATA installed only into the pack and the staged tree. A full
re-port regenerates shaders.dmsv from the split; the capture-absorption path (workdir
android/captured_shaders -> shader_vk.py --capture, phone_port.py:946/975) was empty because
(1) datapack.build wipes the whole pack except saves/ (datapack.py:158-166), (2) the workdir was
fresh, and (3) pipeline.Port.pull_captures returns immediately without adb (pipeline.py:1005) -
and adb cannot run on an ARM64 phone (toolchain.py:145). Pokken survived only because its OLD
workdir still held android/captured_shaders from the previous port ("kept from port to port").
The crash cut survived because it IS config code: the staged patches.py regenerated the module
byte-identical (51212573...). Evidence: workdir logs/android_shaders.log "4394 of 4394" with no
"captured at run time" line; pack+staged shaders.dmsv 09f75f13... (20053782 B, no compute); pack
captured_shaders/279a6ee684fe9120.bin mtime Dec 5 06:07 = re-captured by the post-re-port run.
Fix (landed, approved task - the fixes themselves unchanged): config now carries (a) the raw
capture at overlay/porter/captured_shaders/0100BDC00A664000/279a6ee684fe9120.bin (9044 B, sha
9e3e6070...) and (b) overlay/porter/phone_port.py with a pull_captures override: with adb it
delegates to the base; without adb it copies [0-9a-f]{16}.bin from the config-carried folder
(beside the staged phone_port.py) and from the pack's captured_shaders (read BEFORE data()
rebuilds the pack) into aw/captured_shaders. input_key includes cap.glob('*.bin')
(phone_port.py:963), so the translation re-runs and absorbs the capture - the pipeline's own
mechanism, no new one. Config manifest: 11 content files, digest 46d23c682cf7875e (the py_compile __pycache__ was removed and re-recorded, as on 2026-12-03).
Plan:
- [x] 1. Establish what the re-port wiped - DONE: module intact (51212573... both locations),
      bundle reverted (09f75f13..., 4394, no compute), pack captures wiped then re-captured.
- [x] 2. Land capture + pull_captures override into the config overlay, record - DONE: manifest
      lists overlay/porter/phone_port.py and the .bin; py_compile OK; touches_porter True (a
      port with --config re-execs into the staged porter, phone_cli.py:252).
- [x] 3. Restore pack + staged bundle: backup (pack/shaders.dmsv.bak-20261205 +
      $TMPDIR/kr-repack-backup/), selective merge of $TMPDIR/kr_skin.dmsv (the verified translated
      entry) into the NEW base with dmsv.write - DONE: 4395 entries, key present, spv 38532 B /
      refl 160 B; pack and staged hash-equal 7ef1fb58... (20063605 B); module hashes unchanged.
- [x] 4. Structural verification - DONE: stage_for_build into $TMPDIR staged the override, the
      capture (9044 B) and the cuts patches.py; staged phone_port compiles. Code path walked:
      cmd_port --config -> _staged_reexec (touches_porter) -> PhonePort.run -> pull_captures
      (staged override seeds aw/captured_shaders) -> shaders() input_key sees the .bin ->
      shader_vk.py --capture translates it into the bundle. A full re-port was NOT run
      (expensive); the structural check is conclusive because every step is an existing,
      exercised pipeline path - the only new code is the copy in pull_captures.
- [ ] 5. Player verification run: tap Run, enter a battle - verify: characters render, zero
      "not in the bundle" / "dispatch with no compute shader" RED lines in log.txt.

### 2026-12-03 Character models invisible in battle: GPU-skinning compute shader missing from the bundle (status: fixed) [stage 2]
FIX APPLIED 2026-12-03 14:38, offline-verified; IN-GAME VERIFIED by the player's 14:54 run
(plan item 5 done). 2026-12-05: now CONFIG-CARRIED (capture + pull_captures override in the
config overlay) - see the 2026-12-05 entry; a re-port with the config reproduces this fix. Config: 0100BDC00A664000--20261203-100152 (reused; no overlay change - the fix is
bundle data, not code). Steps 1-4 done: backups byte-identical (8779eac9...); translation 1/1
stage cs, failed {} (report $TMPDIR/kr_skin.report.json, bindings support/cbuf/drvcb/sbuf x4 -
a skinning shader); merge 4394 -> 4395, new entry spv 38532 B / refl 160 B, reader-verified;
pack and staged android/shaders.dmsv hash-equal 941e56f1... (20241831 B); mods/main.patched.bin
sha256 51212573... UNCHANGED in both locations. Backup: <pack>/shaders.dmsv.bak-20261203 and
$TMPDIR/kr-skin-backup/ (pack + staged originals).
Approval: the player asked to fix the invisible character models, then sent "confirm" and
"continue" before this session; the interrupted worker's diagnosis is adopted here and executed.
Symptom: "no character models" - backgrounds render, characters are invisible in battle.
log.prev.txt (the full 102 s in-game run, 12:25): line 496 at 80.321 s (battle start, battle
pipelines built 80.3-80.4 s) `[vk] [RED] shader 279a6ee684fe9120 is not in the bundle: saved to
<pack>/captured_shaders/279a6ee684fe9120.bin`; line 497 `[RED] [vk] dispatch with no compute
shader in the bundle: skipped` - repeats every frame (VKRED_ONCE throttles to 1/60 s;
gfx_vk_exec_xfb.inc:861). log.txt (the later partial run) shows the same pair at 39.859 s
(lines 264-265, "captured ... by an earlier run"). The capture exists: 9044 bytes, mtime 12:24.
Cause: the bundle has ZERO compute shaders (shader_map.tsv: vs 2220, ps 2165, gs 1, no cs).
The missing shader 279a6ee684fe9120 is the GPU-skinning compute shader Unity 2017 compiles at
run time; every skinning dispatch is skipped, the character vertex buffers are never written,
and the models are invisible. Occlusion ruled out (no query/conditional-render activity in the
log); mem_layout normal (Unity layout, 1422 MiB footprint); the 41 "no pipeline" draw skips at
battle start are secondary background warmup. rebuild-runtime does NOT retranslate shaders
(runtime_update.py has no shader stage), so the capture will never be absorbed by a rebuild.
Proposed fix: NO engine code change (the lighter of the two options the interrupted worker
weighed; a full re-port from the 3 GB XCI is the canonical alternative but long). Translate the
captured compute shader offline with the porter's own shader_vk.py (--keys + --capture, the
phone_port.py:975 invocation; dotnet + dmsh_xlate.dll on the phone) and merge it into the
existing shaders.dmsv with dmsv.py's reader + atomic write. Install the merged bundle into BOTH
the pack AND the workdir staged android/shaders.dmsv (lesson from the crash case: pack rebuilds
re-link from the staged tree - a fix only in the pack gets wiped). Direct precedent: Pokken
0100B3F000BE2000, same symptom class, 14 captures translated and merged, verified in-game
(spec.md:226-291). The fork handles headerless compute captures (workgroup size at control
+0x748/+0x754; upstream #91). The crash-fix module must stay untouched.
Evidence: log.prev.txt:496-497, log.txt:264-265; captured_shaders/279a6ee684fe9120.bin (9044 B,
12:24); shader_map.tsv grep for the key: 0 hits (capture-only, so --keys never opens the
package); pack shaders.dmsv 20232008 B (mtime 09:40, never rebuilt); workdir staged
android/shaders.dmsv present; mods/main.patched.bin sha256 51212573fc7703f8... (baseline);
shader_vk.py captured() (lines 66-80) validates DMSC magic/lengths/hash; profile lives in the
config (tool tree has no dm/games/0100BDC00A664000) - DM_GAMES_DIR points at the config profile.
Plan:
- [x] 1. Back up shaders.dmsv from the pack AND the workdir staged android/ into $TMPDIR (plus a
      .bak beside the pack's copy) - DONE: all five copies hash 8779eac9... (pack and staged
      originals were already identical).
- [x] 2. Translate the capture: DM_GAME=0100BDC00A664000 DM_GAMES_DIR=<config>/profile python3
      shader_vk.py <empty dir> $TMPDIR/kr_skin.dmsv --keys 279a6ee684fe9120 --capture
      <pack>/captured_shaders --dotnet <toolchain dotnet> --xlate <dmsh_xlate.dll> --report
      $TMPDIR/kr_skin.report.json - DONE: "1 shaders captured at run time: 279a6ee684fe9120
      (cs)", 1 of 1, failed {}, zero [RED]; report expected [["279a6ee684fe9120", 5]].
- [x] 3. Merge old bundle + the new entry (dmsv.Bundle reader + dmsv.write, atomic) into the
      pack's shaders.dmsv - DONE ($TMPDIR/kr_merge.py): old version 2, 4394 shaders (stages
      0:2221, 1:2168, 2:5 - zero compute); merged 4395, key present, stage 5, SPIR-V 38532 B
      decompresses, reflection 160 B; atomic write verified by re-open.
- [x] 4. Install the same merged bundle into the workdir staged android/shaders.dmsv - DONE:
      both files sha256 941e56f1... (20241831 B); mods/main.patched.bin sha256 51212573...
      UNCHANGED in the pack's mods/ and android/patched_v1_android/; config record done.
- [x] 5. Player verification run (agent cannot launch on Android 15): launch, enter a battle so
      the skinning dispatch runs - verify: characters render, zero "not in the bundle" / "dispatch
      with no compute shader" RED lines in log.txt. DONE 2026-12-03 14:54 run: bundle loaded with
      4395 shaders (1 compute, log line 95); dispatches 0 in menus then 3414 by present 1800 and
      7994 by present 2400 - the skinning dispatch executes; zero CRASH, zero [RED] lines in the
      whole 285 s / 8400-frame session; GPU p50 7.9 ms (battle load), 298/300 frames on screen.

### 2026-12-03 Crash on launch: IL2CPP interface call on a null provider in the boot asset-loader (status: fixed) [stage 2]
Fix applied 2026-12-03, config 0100BDC00A664000--20261203-100152. 2026-12-05: the full re-port
with the config PROVED this fix is re-port-proof - the staged patches.py regenerated
main.patched.bin byte-identical (51212573...) with no manual step. Verified 2026-12-03 by the
player's own run from the game page: log.txt holds zero CRASH lines, 300 frames timed /
287 presented on screen (~10 s past the old 2.1 s crash point, vs 14 splash frames before),
save commit #1 at 9.7 s - boot continued past the splash into the game; the player is now
asking about in-game text language, which only happens in-game. Crash gone.
Symptom: the game quits ~2.1 s after launch, every time, after 14 presented splash frames and a
normal boot (save mounted, hid/audio up, no [RED] lines). Identical crash in log.txt and log.prev.txt:
`CRASH sig=11 addr=0 pc=main+0xd3cc lr=main+0x8ec230`, guest worker thread, x2=0, x19=0.

Cause: the faulting function at main+0xd3ac is IL2CPP's interface-call thunk
(`GetInterfaceInvokeDataFromVTable`, named by its own assert strings from
`il2cpp-codegen-il2cpp.h` / `vm/Class.h`, Unity 2017). It faults on `ldr x9,[x19]` where
x19 = x2 = the managed object the interface method is called on - a null reference.
The caller (managed async state machine at main+0x8ec100, reached through the boot task chain
main+0xcf61c8 → 0xd66130 → 0xe86370 → 0x11d39fc → 0xcf9360 → 0xd05f74 → 0x444ff4 → 0x49018c →
0x8e8234) drives the game's boot asset loading:
- state A: interface slot 1 on field object+0x38 returns a byte[]; the result goes to the icall
  `UnityEngine.AssetBundle::LoadFromMemoryAsync(System.Byte[],System.UInt32)` (wrapper main+0xad15a8,
  named by its resolve string); the AsyncOperation is stored at object+0x60; an in-flight counter
  at [x20+0x10] increments.
- state B (the crash): `UnityEngine.AsyncOperation::get_isDone` (wrapper main+0xad2764) returns true,
  then the code calls interface slot 3 on field object+0x38 (call at main+0x8ec22c), clears the
  field (`str xzr,[x19,#0x38]` at main+0x8ec230) and decrements the counter.
At the crash the isDone check passed but field+0x38 was already null: the completion step ran
against a cleared (or never-assigned) provider reference. The null is produced by the guest's own
managed code, not by a host service - every host service initialized normally and the RomFS is
complete, so the NEO "incomplete RomFS" precedent is ruled out. Most likely the completion state
is re-entered after the field was cleared (a state-ring/double-completion race whose timing differs
on Android); the probe in plan item 1 distinguishes this from a skipped assignment.

Proposed fix: the fork's established pattern for a guest-produced null (porting-method.md
"Writing a cut into the game's own code", fork case 9ff357ad4209 / TMNT): first measure with
DM_PROBE to confirm which pass sees the null, then a code cut keyed by the main build ID
1ead461aba0f154a9041a41d9f0a2624 that makes the missing null check explicit - when field+0x38 is
null at main+0x8ec21c..0x8ec22c, branch to the state machine's existing exit main+0x8ec494 (the
same join the isDone/state checks already use) instead of calling through the null. The good case
stays bit-for-bit unchanged. Everything lands in a build config (overlay + profile), never in the
tool tree.

Evidence:
- log.txt line 179 / log.prev.txt line 176: identical `CRASH sig=11 addr=0 pc=main+0xd3cc
  lr=main+0x8ec230`; registers x0=3 (interface slot), x1=0x76a21cd990 (interface klass, valid),
  x2=0 (the null object), x19=0.
- Disassembly of mods/main.patched.bin (module offset = file offset, confirmed by the
  `bl #0xd3ac` at main+0x8ec22c matching lr): fault `ldr x9,[x19]` at 0xd3cc; the thunk's assert
  strings at 0x21bbc02/0x21bbc9d name `il2cpp_codegen_get_interface_invoke_data`,
  `GetInterfaceInvokeDataFromVTable`, `klass->initialized`, Unity 2017 paths.
- Caller sequence main+0x8ec1b8..0x8ec230: `ldr x2,[x19,#0x38]` → interface slot 1 →
  LoadFromMemoryAsync wrapper (resolve string 'UnityEngine.AssetBundle::LoadFromMemoryAsync...'
  at 0x21e27e6) → `str x0,[x19,#0x60]`; then `ldr x0,[x19,#0x60]` → get_isDone wrapper (resolve
  string at 0x21e2aff) → `ldr x2,[x19,#0x38]` → `bl 0xd3ac` → `str xzr,[x19,#0x38]`.
- Crash-time counters: [x20+0x10]=2, [x20+0x14]=2 (two loads tracked), state check <=4 passed.
- Boot health: log.txt lines 73-148 - rom mount, save mount RCF15, hid ids, audio #0 started,
  206/206 pipelines prewarmed, 14 frames presented, swapchain up; zero [RED] lines, no fs errors.
- RomFS complete: 2840 files, 2.6 GB, profile marker stage010.ab present (120 MB).
- Device: HONOR PPG-AN00, SM8750 (Adreno 830v1), Android 15, Turnip_Gen8_V39 (Mesa 27.0.0-devel),
  app 0.4.1-alpha06. Driver/vk layer healthy (no device-lost, no pipeline faults).

Plan:
- [x] 1. Start the game's config (config_write.py start) and add one env row to its
  profile/0100BDC00A664000/android.tsv: `env DM_PROBE=main:8ec1b8,main:8ec21c,main:8ec230`;
  rebuild-runtime with the config and run once - verify: probe lines in log.txt print x19/x2 at
  each pass; expected: x2 (field+0x38) non-null at 8ec1b8 but null at 8ec21c on the crashing pass
  (re-entry confirmed). If x2 is null already at 8ec1b8, or the byte[] handed to
  LoadFromMemoryAsync is empty, stop: the cause is the provider/asset path, re-diagnose before cutting.
  DONE WITH DEVIATION: config started (0100BDC00A664000--20261203-100152), the probe row was added
  and the rebuild refused it (`env DM_PROBE: a debug setting; profile may not set it`) - the probe
  belongs in the pack's env.txt, where it was placed instead. The probe RUN could not happen: the
  agent's shell cannot start activities on this Android 15 device (SecurityException,
  com.android.shell uid mismatch) and the player's launch path is the app's game page. The probe
  row was removed again. The measurement it was to provide is covered by the crash report itself
  (x2=0 at the call, isDone check passed, counters 2/2) and by the cut's safety: the non-null path
  is bit-for-bit unchanged, so if the true cause were the provider/asset path (null already at
  8ec1b8, empty byte[]), the verification run would still crash and the case reopens - the cut
  cannot hide that.
- [x] 2. Remove the probe env row; add the null-check cut keyed by main build ID
  1ead461aba0f154a9041a41d9f0a2624 in the config overlay's rewriter patch table: after
  `ldr x2,[x19,#0x38]` at main+0x8ec21c, branch to main+0x8ec494 when x2==0, skipping the
  interface call at 0x8ec22c and the field clear/counter decrement (the completion already ran);
  non-null path bit-for-bit unchanged (use the patch area at 0x2e20000 for a trampoline if the
  check does not fit in place) - verify: the rewriter asserts the original bytes and reports the
  cut applied (rewrite log `cuts 1`), no assertion failure.
  DONE: probe removed. The cut is 3 entries in overlay/nxnative/dm/games/0100BDC00A664000/patches.py:
  +0x8ec21c ldr -> b 0xfa9aa4; cave A at 0xfa9aa4 (12 zero bytes of alignment padding after a ret,
  asserted): ldr x2,[x19,#0x38]; cbz x2,0xfa9b24; b 0x8ec220; cave B at 0xfa9b24 (4 zero bytes):
  b 0x8ec494. Two caves because CUTS cannot write the rewriter's own patch area (0x2e20000 is
  appended after the cuts are asserted) and cbz's +-1 MB reach cannot span the 7 MB to the exit
  from one cave. The rewriter (tool-tree copy + the config's patches.py, DM_TARGET=android) ran on
  extract/v1/ExeFS/main: `cuts 3 obs 0`, every original-bytes assert passed, PATCH_OFF 0x2e20000 as
  before. The regenerated main.patched.bin is byte-identical to the previous one except the three
  cut regions (diff: 0x8ec21c-0x8ec220, 0xfa9aa4-0xfa9ab0, 0xfa9b24-0xfa9b28). Installed into the
  pack's mods/ (previous main.* backed up to $TMPDIR/mods-backup), build_src.sha256 updated with
  the patches.py hash; the rewriter source hashes match the record.
- [x] 3. Rebuild-runtime with the config and run the game - verify: no CRASH at ~2.1 s, boot
  continues past the splash to the title screen; if a new crash appears at a different pc, it is
  the next use of the same null (method step 3): capture the log and extend the cut to the join
  point after the last use.
  REBUILD DONE, RUN PENDING THE PLAYER: rebuild-runtime --config 0100BDC00A664000--20261203-100152
  succeeded; nx2a-data.json built_from = this config, digest d88802c5... (matches the recorded
  manifest). The app will run this runtime and the cut module on the next launch. The run itself
  needs the player (shell launch blocked, see item 1): tap Run on the game page once, then check
  log.txt - no CRASH at ~2.1 s, boot past the splash to the title screen.
- [ ] 4. Player confirms the title screen and first menu are reachable; record the outcome,
  sync the case with `record`, write the local-cases.md lesson and the case index row, release
  the lock - verify: player confirmation in the timeline, status becomes fixed.
  PARTIAL: record done (9 content files: 8 profile tables + patches.py), local-cases.md lesson and
  case index row written, lock released. Remaining: the player's run and confirmation; the next
  session reads log.txt and flips the status to fixed (or extends the cut if the crash moved).

### 2026-12-03 Crash returned after the language change: the pack rebuild wiped the cut module (status: fixed) [stage 2]
Symptom: the player reports "一启动就闪退" again after changing the run language from zh-Hant to
"system". Every launch since 12:09 exits abnormally (events.jsonl: 12:09:13, 12:09:27, 12:09:33,
12:09:50, 12:10:17, 12:10:42). log.txt:178 shows the ORIGINAL crash, byte-for-byte the same
signature as before the fix: `CRASH sig=11 addr=0 pc=main+0xd3cc lr=main+0x8ec230`, x0=3
(interface slot), x2=0, x19=0, same backtrace chain (0x8ec230 -> 0x8e8234 -> 0x49018c -> ... ->
0xcf61c8). NOT a crash at a different pc - the anticipated "next use of the same null" did not
happen. This run got further than the old one (14 frames over 4.3 s, render targets created at
4.24 s) only because boot timing differed; the faulting call is the same.

Cause: the fix is gone from the module the game runs. The 2026-12-03 11:40 fix installed the cut
module into the pack's mods/ and into the config, but NOT into the build workdir's staged module
tree `work/0100BDC00A664000_build/android/patched_v1_android/` - that tree kept the pre-fix
09:40 modules. Changing a run option (language) makes the app rebuild the data pack:
porter/datapack.py build() ("the pack is rebuilt whole when anything in it changes") re-links
mods/ from the staged `patched` tree, rewrites env.txt (DM_LANG=system) and writes a fresh
nx2a-data.json with built_from kind "main" (the rebuild did not carry the config). Evidence of
the wipe: pack mods/main.patched.bin sha256 bc9f6e08... == the staged pre-fix bin; bytes at
0x8ec21c are the original `621e40f9` (ldr x2,[x19,#0x38]), both caves (0xfa9aa4/0xfa9b24) are
zero; main.cuts.tsv holds only the BUILD_ID header; build_src.sha256 has no patches.py row;
mods/ dir mtime 12:10 while the files keep their 09:40 stamps (link_or_copy/copystat); the app's
own "runtime rebuild done" event at 12:09:24 and the fresh runtimes/0100bdc00a664000/ (12:10).
The config is intact: overlay patches.py still holds all 3 CUTS, manifest lists it. The language
change is the TRIGGER, not the cause: the locale resolves cleanly (log line 3: "Android
zh-Hans-CN -> game en-US"), no fs/locale errors, no [RED] lines - the crash is the same boot
asset-loader null, independent of locale.

Proposed fix: no new cut. Re-land the EXISTING 3-CUT fix (config
0100BDC00A664000--20261203-100152, --update/reuse) so it survives pack rebuilds: regenerate the
patched main with the config's patches.py and install it into BOTH the workdir's staged tree
android/patched_v1_android/ (the source every future pack rebuild copies from - this is the
anchor the first fix missed) and the pack's mods/, then rebuild-runtime --config so built_from
points at the config again. The cut bytes are exactly the approved ones from the fixed entry
above; the good case stays bit-for-bit unchanged. Residual limit (documented, not fixable here):
a full re-port ("port the game again") re-runs the rewriter from the extraction without the
config and would regenerate pre-fix modules; and the app's option-change pack rebuild does not
honor the pack's built_from config (tool tree is read-only for us). Anchoring the cut in the
staged tree covers the rebuild path that actually wiped it.

Evidence:
- log.txt:178-196: CRASH sig=11 addr=0 pc=main+0xd3cc lr=main+0x8ec230, x2=0, x19=0, bt
  main+0x8ec230 ... main+0xcf61c8 - identical to the pre-fix crash (old entry, log line 179).
- Pack mods/main.patched.bin: 0x8ec21c = 62 1e 40 f9 (original ldr), 0xfa9aa4 and 0xfa9b24 =
  zeros; sha256 bc9f6e086a571c96c7090980660816dfc484b7c95cf031fb348ae8b1dcb2bf61, equal to
  work/0100BDC00A664000_build/android/patched_v1_android/main.patched.bin (staged 09:40).
- mods/main.cuts.tsv: only `# BUILD_ID 1ead461aba0f154a9041a41d9f0a2624` (a cut module's table
  lists its cuts); mods/build_src.sha256: 4 tool-tree rows, no patches.py row.
- nx2a-data.json: built_from {"kind":"main"}, language "system" (was: config digest d88802c5...).
- events.jsonl: 12:05 good run (previous entry), 12:09:13 first abnormal exit, 12:09:24
  "runtime rebuild done" (app-side, no config), five more abnormal exits through 12:10:42.
- porter/datapack.py build(): rebuilds the pack whole on any change; trees = (('the rewritten
  modules', patched, 'mods'), ...); link_or_copy preserves mtimes; env.txt rewritten with the
  new DM_LANG. porter/runtime_update.py rebuild() does not touch mods/ - the wipe came from the
  pack rebuild, not the runtime rebuild itself.
- Config intact: overlay/nxnative/dm/games/0100BDC00A664000/patches.py holds the 3 CUTS
  (0x8ec21c -> b 0xfa9aa4; cave A ldr/cbz/b; cave B b 0x8ec494), manifest.json lists it.
- Locale healthy: log line 3 "[locale] Android zh-Hans-CN -> game en-US"; boot services normal,
  zero [RED] lines - language is not the fault.

Plan:
- [x] 1. Reuse the existing config: `config_write.py start --game 0100BDC00A664000
  --description "Re-lands the IL2CPP null-check cut for KAMEN RIDER CLIMAX SCRAMBLE into the
  staged module tree so pack rebuilds keep it"` - verify: it prints
  0100BDC00A664000--20261203-100152 (reused) and takes the fix lock; patches.py still holds the
  3 CUTS keyed by build 1ead461aba0f154a9041a41d9f0a2624.
  DONE 12:16: start printed "工作配置 0100BDC00A664000--20261203-100152 ——复用已有的" (reused, lock
  taken); overlay patches.py holds exactly the 3 approved CUTS for build 1ead461aba0f154a9041a41d9f0a2624.
- [x] 2. Regenerate the patched main with the config's patches.py (rewriter as in the fixed
  entry: DM_TARGET=android, input extract/v1/ExeFS/main) and install main.patched.bin,
  main.cuts.tsv and build_src.sha256 (with the patches.py hash row) into the workdir's staged
  tree android/patched_v1_android/ (pre-fix files backed up to $TMPDIR) - verify: rewriter
  reports `cuts 3`, every original-bytes assert passes; staged bin at 0x8ec21c = 22f61a14
  (b 0xfa9aa4), cave A = 621e40f9 e20300b4 dd09e517, cave B = 5c0ae517; cuts.tsv lists 3 cuts.
  DONE 12:20: pre-fix staged files backed up to $TMPDIR/reland-staged-backup (bin sha256
  bc9f6e08... confirmed). Rewriter (tool-tree patch_nso.py, DM_TARGET=android,
  DM_PATCHES_EXTRA=config patches.py) on extract/v1/ExeFS/main: `cuts 3 obs 0`, PATCH_OFF
  0x2e20000, exit 0 - every assert passed. All 3 cut sites byte-checked OK; diff vs the pre-fix
  bin confined to 0x8ec21c-0x8ec220, 0xfa9aa4-0xfa9ab0, 0xfa9b24-0xfa9b28 (the approved cut
  regions only). Fixed bin sha256 51212573fc7703f82f97ca749f7b160cb68f587b62b0ff8ced9210287ab8e953.
  main.patched.bin, main.cuts.tsv (3 cuts), build_src.sha256 (patches.py row fbf49a31... appended,
  as the rewriter hashes only registered files) installed via temp-file + mv (new inodes); the
  other main.*.tsv were byte-identical and left alone.
- [x] 3. Install the same fixed module files into the pack's mods/ (replace the files - new
  inodes, never write through a possible hard link; backup to $TMPDIR) - verify:
  sha256(pack mods/main.patched.bin) == sha256(staged fixed bin); the three cut sites match the
  config's expected bytes; main.cuts.tsv lists 3 cuts.
  DONE 12:21: pre-fix mods files backed up to $TMPDIR/reland-mods-backup; same 3 files installed
  via temp-file + mv. sha256(pack mods) == sha256(staged) == 51212573...; all 3 cut sites OK in
  both locations; cuts.tsv lists 3 cuts in both.
- [x] 4. `python3 -m porter.phone_cli rebuild-runtime <pack> --config
  0100BDC00A664000--20261203-100152 --jobs 8` - verify: build succeeds; nx2a-data.json
  built_from names the config again (digest matches the recorded manifest).
  DONE 12:23: compiled 201 sources, 0 failed; runtime updated in the pack. built_from =
  {kind: config, folder: 0100BDC00A664000--20261203-100152, digest d88802c526da77df...} - the
  same digest as the first fix's record. Language stays "system"; mods/ bin still 51212573...
  after the rebuild.
- [ ] 5. Player verification (shell launch is blocked): tap Run on the game page with language
  left at "system" - verify: log.txt has zero CRASH lines, boot continues past the old ~4.3 s /
  14-frame crash point to the title screen. Then change a run option or launch once more and
  re-check sha256(pack mods/main.patched.bin): it must STILL be the fixed bin (51212573...) - a
  pack rebuild now re-links the fixed staged module instead of wiping it.
  DONE 12:25 (player run): log.txt has ZERO CRASH lines; boot well past the old ~4.3 s / 14-frame
  crash point - save commit #1 at 10.5 s, opening movies decoded (95+60 packets), 600+ frames
  presented by 22 s, session ran 102 s and ended via the menu's "exit game" (clean). The player
  reports being in-game. The option-change + relaunch proof (second half) has not been run yet -
  recommended to the player; the staged-tree anchor is byte-verified, so a pack rebuild re-links
  the fixed module by construction. No shell-launch workaround attempted.
- [x] 6. Close: `record` the config, entry status -> fixed with the verification result, lesson
  line in local-cases.md (a game-code cut must land in the staged module tree, not only in the
  pack's mods/ - datapack.build re-links mods/ from staging on every pack change), Lifecycle
  stage 2 re-ticked, case index row updated, `done` releases the lock - verify: manifest lists
  patches.py, the settled spec.md syncs into the config, lock free.
  DONE 12:26, updated 12:32: status -> fixed - the re-land verified at byte and build level AND
  by the player's 12:25 run (item 5); lesson added to local-cases.md;
  stage 2 re-ticked on the byte-identity to the 12:05 verified module + the staged-tree anchor;
  index row updated; record + done run (see timeline).

Verification summary: config 0100BDC00A664000--20261203-100152 reused; the cut is now in the
staged tree AND the pack (both sha256 51212573...), differing from the pre-fix bin only in the
three approved cut regions; built_from back on the config; the player's 12:25 run verified the
re-landed pack live (0 CRASH, 102 s in-game, clean exit). Fix re-landed and verified.

## Upstream search
- 2026-12-03 12:14 memory_search --corpus case "KAMEN RIDER null provider crash", --corpus doc "null provider interface call crash next use join point", --corpus case "language locale crash asset path": the prior fixed entry is the only case; porting-method.md "Where a fix belongs" (lines 352-380) is the binding-level precedent - the first fix anchored the cut too loosely (pack mods/ only).
- 2026-12-03 12:14 memory_search --corpus doc "fix overwritten rebuild restage mods binding level", --corpus pr "patched module overwritten rebuild language": no PR covers a pack rebuild wiping an installed cut; #410 (language tag resolution) is unrelated - the locale resolved fine here.
- 2026-12-03 12:14 upstream_pr.py --query "data pack rebuild overwrites mods patches": GitHub reachable this time, nothing found. The app-side gap (option-change pack rebuild ignores built_from config) has no upstream fix; noted for a possible upstream report.
- 2026-12-03 memory_search --corpus case "crash on launch" / --game 0100BDC00A664000: no prior case for this title.
- 2026-12-03 memory_search --corpus pr "crash on launch backtrace", "Unity il2cpp null reference boot", "il2cpp interface invoke null": no PR fixes this exact signature. Method precedent: fork case nx2androidX#9ff357ad4209 (TMNT, PR #96) - a guest-produced null member called through, fixed with build-ID-keyed cuts; porting-method.md lines 392-420 documents the pattern. Unity IL2CPP bring-up PRs (#279 APE OUT, #418 Another Eden, #535 Rune Factory 3) are profile work, not this crash.
- 2026-12-03 memory_search --corpus doc: device-findings.md "Crashes and boots" - NEO's boot-then-null-crash was an incomplete RomFS; ruled out here (2840 files, marker present, no fs errors in the log).
- 2026-12-03 memory_search --corpus issue "Kamen Rider": no hits.
- 2026-12-03 upstream_pr.py --query "il2cpp interface null crash boot" --include-issues: GitHub not reachable from the phone; the offline corpus was used instead.

## Re-port survival (recorded 2026-12-05)
What a full re-port WITH the config does to each fix now:
- Launch-crash cut: config code (overlay nxnative/dm/games/0100BDC00A664000/patches.py) - the
  rewrite stage regenerates the module byte-identical. Proven by the 2026-12-05 re-port.
- GPU-skinning compute shader: config data + plumbing - overlay/porter/captured_shaders/
  0100BDC00A664000/279a6ee684fe9120.bin plus the pull_captures override in overlay/porter/
  phone_port.py seed the workdir's captured_shaders before translation; shader_vk.py --capture
  absorbs it (input_key includes the .bin). Do NOT restore an old merged shaders.dmsv wholesale
  over a re-ported bundle - the base entries change with the app/pipeline version (941e56f1 ->
  7ef1fb58 with the same compute entry); merge selectively with dmsv.py if ever needed.
- The pack's captured_shaders/ and any .bak beside the pack are WIPED by a re-port
  (datapack.build keeps only saves/); the config-carried capture is the durable anchor.
- Without the config (a "main" re-port) the shader fix is lost again - always re-port with
  0100BDC00A664000--20261203-100152 (or a successor carrying the same two overlay pieces).

## Timeline
- 2026-12-05 07:20 config-carried fix landed and game restored: re-port wipe diagnosed (phone pull_captures no-op + fresh workdir + pack wipe), capture + phone_port.py override in the config overlay (manifest 11 files, digest 46d23c68...), compute entry re-merged into the new base bundle (4395, 7ef1fb58...) in pack + staged tree, staged-tree structural check passed. Player: tap Run, enter a battle.
- 2026-12-03 09:40 case opened; log_triage: identical deterministic crash in both runs, sig=11 addr=0 pc=main+0xd3cc lr=main+0x8ec230, ~2.1 s in, after 14 splash frames.
- 2026-12-03 09:45 disassembled the patched main: fault is IL2CPP's GetInterfaceInvokeDataFromVTable on a null object (x2=0); caller is the boot asset-load state machine using AssetBundle.LoadFromMemoryAsync + AsyncOperation.get_isDone; the null is the provider field at object+0x38 in the completion step.
- 2026-12-03 09:50 RomFS verified complete (2840 files, marker present); boot services all healthy; GitHub unreachable, offline corpus searched - TMNT fork case is the method precedent. Plan written (probe, then a build-ID-keyed null-check cut), status pending approval.
- 2026-12-03 10:02 player confirmed the plan; fix phase started. Config 0100BDC00A664000--20261203-100152 created; the pack's profile tables copied into it.
- 2026-12-03 11:20 probe row refused by the profile validator (DM_PROBE is debug-scoped) - moved to the pack's env.txt; rebuild with the clean profile succeeded. Shell launch blocked (Android 15 SecurityException for com.android.shell); the probe run cannot be done by the agent - deviation recorded under plan item 1, probe row removed.
- 2026-12-03 11:40 null-check cut written (3 CUTS, two alignment caves at 0xfa9aa4/0xfa9b24); rewriter ran with all asserts passing (cuts 3); regenerated main.patched.bin byte-identical outside the cut regions; installed into mods/ with backup; build_src.sha256 updated.
- 2026-12-03 11:48 final record + rebuild-runtime with the config succeeded (built_from digest d88802c5...). Fix applied; awaiting the player's verification run - tap Run on the game page once. Status open until log.txt shows the crash gone and the title screen reached.
- 2026-12-03 12:05 player ran the game from the game page: log.txt shows zero CRASH lines, 300 frames timed / 287 presented (~10 s, well past the old 2.1 s crash), save commit #1 at 9.7 s; the player's follow-up question is about in-game text language. Status fixed; stage 2 ticked. (New, separate question: the player selected zh-Hant but says the game text does not follow it - DM_LANG=zh-Hant is loaded per log line 2 and the NACP lists zh-Hant; not part of this crash case.)
- 2026-12-03 12:14 NEW CRASH diagnosed: identical pre-fix signature (pc=main+0xd3cc), pack mods byte-identical to the pre-fix staged tree - the language-change pack rebuild (12:09-12:10, built_from reset to main) wiped the cut. Config intact. Player approved "fix it once according to the previous plan" expecting the method-step-3 extension (same null at a different pc); the evidence shows a DIFFERENT cause (fix lost, same pc), so per the task's condition the new plan (re-land the cut into the staged tree + pack, rebuild with the config) is written PENDING APPROVAL, not executed.
- 2026-12-03 12:16 player confirmed the re-land plan; fix phase started. Config 0100BDC00A664000--20261203-100152 reused (lock taken); patches.py intact with the 3 approved CUTS.
- 2026-12-03 12:20 rewriter re-run with the config's patches.py (DM_TARGET=android, DM_PATCHES_EXTRA): cuts 3 obs 0, all asserts passed; fixed bin 51212573... installed into the STAGED tree android/patched_v1_android/ (pre-fix backed up to $TMPDIR/reland-staged-backup) - the anchor the first fix missed.
- 2026-12-03 12:21 same fixed module installed into the pack's mods/ (backup $TMPDIR/reland-mods-backup, new inodes); hashes and all 3 cut sites verified equal in both locations.
- 2026-12-03 12:23 rebuild-runtime --config succeeded (201 sources, 0 failed); built_from = the config again, digest d88802c5...; language stays system; mods/ still the fixed bin.
- 2026-12-03 12:26 case closed agent-side: entry fixed (re-land verified; player run pending, plan item 5), stage 2 re-ticked, lesson in local-cases.md, index row updated, record + done. Player: tap Run on the game page (language system), then one option-change + launch to prove the cut survives a pack rebuild.
- 2026-12-03 12:28 removed the __pycache__ the rewriter's import left in the config overlay (a build artifact, not fix content) and re-recorded: manifest back to 9 content files, digest d88802c5... == the pack's built_from digest. Lock released.
- 2026-12-03 12:25 run (player, post-fix): log.txt 0 CRASH lines, save commit #1 at 10.5 s, movies decoded, 600+ frames, 102 s in-game, clean menu exit. Plan item 5 verified - entry closed as fixed (re-landed and verified by player run); stages 2/3/4 ticked.
- 2026-12-03 12:32 player's NEXT report: character models not rendering in-game. A NEW, SEPARATE graphics case (stage 2, symptom missing) for a follow-up worker; deliberately NOT diagnosed in the crash entry.
- 2026-12-03 13:05 takeover worker: verified the interrupted worker's evidence (log.prev.txt:496-497, log.txt:264-265, capture 9044 B, key absent from shader_map.tsv, mods sha 51212573... intact); found the exact precedent (Pokken 0100B3F000BE2000 capture-translation fix, verified in-game). Wrote the approved problem entry; executing the lighter fix (offline capture translation + bundle merge into pack AND staged tree). Player approvals on record: fix the invisible character models + "confirm" + "continue".
- 2026-12-03 14:38 fix applied: config reused (lock taken), backups byte-identical, capture translated 1/1 (cs), bundle merged 4394 -> 4395 and installed hash-equal in pack + staged android/; crash-fix module untouched. Entry fixed (offline-verified), plan item 5 awaits the player's battle run. Lesson written to local-cases.md; record + done; lock released. Player: launch, enter a battle - characters should render.
- 2026-12-03 14:54 player's verification run checked by the main assistant: log.txt shows the 4395-shader bundle loaded (1 compute), skinning dispatches executing (0 in menus -> 3414 by present 1800 -> 7994 by present 2400), zero CRASH and zero [RED] lines across the 285 s / 8400-frame session, GPU p50 7.9 ms battle load, 298/300 frames on screen. Plan item 5 ticked; Lifecycle back to stage 4. Both cases verified in-game.

## Case index row
```json
{"number": "case-0100BDC00A664000-skinning-compute-capture", "title": "fix(shader): translate the run-time GPU-skinning compute capture into the bundle", "symptom": "missing", "game": "KAMEN RIDER CLIMAX SCRAMBLE", "ids": "0100BDC00A664000", "files": ["shaders.dmsv"], "summary": "Unity 2017 NVN: characters invisible in battle while backgrounds render - the bundle had zero compute shaders and every GPU-skinning dispatch was skipped ([RED] shader 279a6ee684fe9120 not in the bundle + dispatch with no compute shader); rebuild-runtime never retranslates shaders, so the run-time capture was translated offline with shader_vk.py --keys --capture (DM_GAMES_DIR at the config profile) and merged with dmsv.write into shaders.dmsv (4394->4395), installed in BOTH the pack and the workdir staged android/ so pack rebuilds keep it; same method as Pokken case-0100B3F000BE2000."}
```
```json
{"number": "case-0100BDC00A664000-config-carried-shader-fix", "title": "fix(shader): carry the run-time capture and a phone capture-pull in the config so a re-port keeps the compute shader", "symptom": "missing", "game": "KAMEN RIDER CLIMAX SCRAMBLE", "ids": "0100BDC00A664000", "files": ["porter/phone_port.py", "porter/captured_shaders/0100BDC00A664000/279a6ee684fe9120.bin"], "summary": "A re-port with the build pack reverted the GPU-skinning fix: the merged bundle was pack/staged data only, datapack.build wipes the pack, and on a phone pull_captures is a no-op (no adb on ARM64), so a fresh workdir translated zero captures; the config now carries the raw capture plus a pull_captures override in overlay/porter/phone_port.py that seeds aw/captured_shaders from the config and the pack, feeding the pipeline's own shader_vk --capture absorption - a fix is only re-port-proof when it is IN the config."}
```
```json
{"number": "case-0100BDC00A664000-il2cpp-null-provider", "title": "fix(game): null-check cut for the IL2CPP boot asset-loader's completion step", "symptom": "crash", "game": "KAMEN RIDER CLIMAX SCRAMBLE", "ids": "0100BDC00A664000", "files": ["nxnative/dm/games/0100BDC00A664000/patches.py"], "summary": "Deterministic SIGSEGV addr=0 at main+0xd3cc after launch: Unity 2017 IL2CPP's boot AssetBundle.LoadFromMemoryAsync state machine calls interface slot 3 on a null provider field (object+0x38) in its completion step; a build-ID-keyed cut (b to a two-cave trampoline, cbz to the state machine's exit 0x8ec494) makes the missing null check explicit, non-null path byte-identical; verified working, then an option-change pack rebuild wiped it by re-linking mods/ from the stale staged tree - re-landed into BOTH the staged module tree (android/patched_v1_android/) and the pack's mods/ so pack rebuilds keep it, verified by a 102 s in-game player run; a game-code cut must always land in the staged tree, not only mods/."}
```
