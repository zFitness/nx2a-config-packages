# POKKÉN TOURNAMENT DX (0100B3F000BE2000) case file

## Current state
FIXED 2026-12-05 09:21 (offline-verified; the player's confirming run is the last gate). The
re-port-wipe regression is closed durably: config 0100B3F000BE2000--20261203-125108 now carries
25 capture bins + a 29-entry shader supplement + phone_port.py overrides (pull_captures seeding,
shaders() supplement merge, data() env repair, __init__ MT-replay/Turnip forcing). Three config
re-ports proved it: the pack at ports/PokkNTournamentDx-data ends every time at 183 shaders.dmsv
keys, EXACTLY the re-imported reference's verified-good key set (both UI/error-dialog keys
7f80dae1c4528abc / c0eb687c3323a8ea included), and env.txt with DM_VK_MT_REPLAY=1 + the full-path
com.nx.arm Turnip Gen8 V39 driver row. The workdir anchor holds the same 183 (hardlink). The
library's main entry points at this pack; the re-imported reference (/storage/emulated/0/文件/导入包/
POKKÉN TOURNAMENT DX, imported:true) is comparison-only. The player's interim runs between the
ports booted and rendered (7 new runtime captures) - the next full run (menus + one battle with a
signature move) should show "183 shaders", 0 [RED], text and effects visible; the AOC-mismatch
dialog is a watch item (pre-existing, renders and dismisses when its 2 shaders are present).
HISTORY: the 07:17/07:20 re-port ran BEFORE the config's captures/override existed (added 07:24),
translated 154 base + 14 captures = 168 keys, dropped the 2 UI keys + 13 reference base keys, and
wiped the pack's captures/backups -> black screen + no text (the boot error dialog's draws skipped).
The diagnosis's "168 base, no captures" was a miscount - corrected in the 08:43 entry.
PRIOR STATE (superseded by the regression above): the re-port from the player's own XCI now BUILDS (2026-12-03 14:04, config
0100B3F000BE2000--20261203-125108, lookback cap 64->128 in the overlay rewriter): all 8 stages
passed, pack at /data/user/0/com.nx.arm/files/ports/PokkNTournamentDx-data (46 files, DLC 1+2,
168/168 shaders translated incl. all 14 captures; 15 reference base shaders merged in -> 183
keys, superset of the reference). env.txt carries DM_VK_DRIVER (Turnip Gen8 V39 under
com.nx.arm, target exists) and DM_VK_MT_REPLAY=1 like the reference. The library entry points
at the new pack. UPDATE 2026-12-05: the player HAS run the new pack (Dec 5 02:56, 283 s, 16800
frames, clean exit, 60 fps, 0 missing-shader skips) and a read-only verification confirmed the
character-effect shaders are intact (see the 2026-12-05 verification entry). What remains for
stage 4 is the player's explicit "it is playable" word. The OLD imported
pack is untouched and stays the playable fallback until the player retires it.
CAVEAT: the shared runtime files/runtimes/0100b3f000be2000 was rebuilt by this port
(provisional profile); the old pack now uses that host too - if the fallback ever misbehaves,
rebuild-runtime on the old pack restores its own host.
The two earlier fixes: both FIXED and run-confirmed 2026-12-03 13:03 (pack-local, no engine change): env.txt points
DM_VK_DRIVER and DM_SHARED_FONT at this app's own files; the 14 captured run-time shaders were
translated (14/14) and merged into shaders.dmsv (169 -> 183). The confirming run shows Turnip
loaded through adrenotools (log.txt:95), 0 [RED] lines, `skipped (no program 0)` at every replay
counter, 60 fps (frame work p50 9.4 ms), clean exit at 108 s. Backups beside the originals:
env.txt.bak-20261203, shaders.dmsv.bak-20261203. The memory-pool warning stays a watch item
(status: open, no action).

## Lifecycle
Current stage: 3 (fix landed and offline-verified 2026-12-05 09:21: the config alone reproduces the verified-good 183-key bundle + env on every re-port; the player's confirming run is the stage-4 gate). The re-imported reference pack stays untouched as the fallback until the player retires it.
- [x] stage 0 - assets and identification: XCI identified (POKKÉN TOURNAMENT DX 1.3.3 v0, 0100B3F000BE2000, DLC 1+2); 11,413 files extracted
- [x] stage 1 - it builds: re-port 2026-12-03 14:04 and three config re-ports 2026-12-05 09:02-09:21 - all 8 stages ok, rewrite passed all four modules, data pack produced (port_full.log, port_fix*.log)
- [x] stage 2 - it runs correctly: RE-EARNED OFFLINE 2026-12-05 09:21 - the pack's bundle key set == the run-confirmed reference's 183 (every SPIR-V + reflection reader-verified), env == the verified-good rows; the player's interim runs 09:03-09:20 booted and rendered (7 new runtime captures, no crash). The full visual confirmation is plan item 4 (player's run)
- [x] stage 3 - performance and stability: measured Dec 3-5 on the identical 183-key set + env (60 fps, frame work p50 5.5 ms, 0 late presents); re-measure on the player's confirming run
- [ ] stage 4 - the player confirms it is playable: pending the confirming run (menus + one battle with a signature move; expect "183 shaders", 0 [RED], text + effects visible); only then may the reference pack be retired
- [ ] stage 5 - it can go upstream: the rewriter cap 64->128 (check_before_copy) is a core change worth an upstream PR; the capture-absorption + supplement-merge override is this fork's answer to missing #505 and a candidate too

## Re-port survival (recorded 2026-12-03 at the player's request)
What a full re-port (with the original game files) does to each fix, and how to keep the effect:
- env.txt driver/font rows: REGENERATED with this app's own paths by the port - the fix survives
  by construction, nothing to do. (Only an imported pack from another app carries stale paths.)
- The 14 run-time shaders: the port pipeline feeds <pack>/captured_shaders to shader_vk.py
  (pipeline.py:1007 / phone_port.py:946), so IF the pack's captured_shaders/ folder is still
  there at re-port time, they are absorbed automatically. If the re-port starts from a fresh
  pack folder or the captures are gone, re-apply from the preserved artifacts:
  - artifacts/captured_shaders/*.bin - the 14 raw captures (copied 2026-12-03, keys = file names)
  - artifacts/cap14.dmsv - the ALREADY-TRANSLATED 14-entry bundle (32,125 bytes, reader-verified
    14 entries; rescued from $TMPDIR). Re-merge needs NO dotnet/translator: dmsv.py Bundle reader
    on the new pack's shaders.dmsv + these 14 entries -> dmsv.write (atomic). Back up the new
    bundle first; verify old count + 14 and the 14 keys present; then one run to confirm 0
    `is not in the bundle` lines. Full command recipe: local-cases.md entry
    case-0100B3F000BE2000-imported-pack-driver-and-captured-shaders.
  - artifacts/cap14.report.json - the translation report (14/14, failed {}).
- Do NOT restore the old merged shaders.dmsv wholesale over a re-ported bundle: a re-port may
  change game version/content; merge the 14 entries into whatever bundle the re-port produced.
- UPDATE 2026-12-05 08:43 (the 07:20 wipe proved the gap): the Dec 5 survival of the captures was
  luck - the OLD work folder still held them; the 07:17 shader stage re-ran on a work folder
  WITHOUT captures and emitted 168 keys, and the pack wipe took captured_shaders/ and the .bak
  files with it. The durable anchor now exists in the config (added 07:24, after that build):
  overlay/porter/captured_shaders/0100B3F000BE2000/ holds 16 bins (the 14 originals + the 2 newer
  UI/error-dialog captures 7f80dae1c4528abc / c0eb687c3323a8ea, hash-identical to the fresh pack
  captures) and overlay/porter/phone_port.py overrides pull_captures() to seed the work folder
  from them (no adb on this host). NOTE: cap14.dmsv covers only 14 keys - the 2 newer keys are
  NOT in it; a full restore needs 16 entries (184-key bundle), either by re-porting WITH the
  config (preferred, the override feeds all 16 to the translator) or by merging cap14 + a fresh
  2-key translation of the config's bins.
- UPDATE 2026-12-05 09:21 (the durable form is COMPLETE and re-port-proven): the config now carries
  25 capture bins (the 14 originals + 2 UI/error-dialog + 9 more the player's Dec 5 runs captured),
  overlay/porter/shader_supplements/0100B3F000BE2000.dmsv (29 reference entries this fork's 154-key
  base split does not emit), and phone_port.py overrides: pull_captures() seeds the work folder from
  the config bins + the pack's own captures BEFORE data() wipes them; shaders() merges the supplement
  selectively (key-deduped, never wholesale) into the workdir anchor after translation, even on a
  cache-reused stage; __init__ forces mt_replay=True and defaults the Turnip driver; data() writes
  the full-path DM_VK_DRIVER row (the porter's bare-name row resolves beside the host, not the app's
  driver store). Three re-ports ended at 183 keys == the reference + the verified-good env, from a
  work folder whose captures had been moved aside. A future re-port WITH this config needs NO
  pack-local carry-over; the reference pack is comparison-only.
- Saves live in the app's private dir, not the pack; export a save backup from the library's
  save section before any re-port as a precaution.

## Build problems

### 2026-12-03 Re-port from the XCI dies in rewrite: subsdk0 jump-table copy is 71 instructions back, the rewriter looks back only 64 (status: fixed) [stage 1]
FIXED AND VERIFIED OFFLINE 2026-12-03 14:06, config: 0100B3F000BE2000--20261203-125108
(overlay/nxnative/dm/tools/patch_nso.py, the only content file in the manifest). The build
symptom is gone: the full re-port passed rewrite on all four modules and produced the data
pack. The byte-identity gate passed (main/sdk/subsdk1 identical under old and new rewriter).
The NEW pack's bundle is a verified superset of the reference's 183 keys and its env rows
point at existing targets under com.nx.arm. PLAYABILITY (plan step 6) STILL AWAITS THE
PLAYER'S RUN - the entry is fixed for the build failure it names; the old pack stays the
fallback until the new one is run-confirmed.
Symptom: build 589410d5-50c9-4dc7-b96f-b2b178bd181f (2026-12-03 13:18, source
/storage/emulated/0/模拟器/switch/23.5.0/[switch]宝可梦-铁拳DX.xci) fails at stage 4/8 "rewrite"
after 44 s. Log lines 98-104: `AssertionError: jump table 7340b8` at patch_nso.py:842,
`[RED] patch_nso.py exit code 1 on subsdk0`, no pack produced. Extraction was fine (11,413
files) - this is NOT a card/XCI handling problem; the line-22 `[RED] provisional game profile`
is a warning, not the failure.
Cause (leading hypothesis - confirmed by code reading + disassembly, runtime proof is plan step 1):
subsdk0 is the game's GLSLC module. At the failing site the dispatch is a loop state machine:
`733f94: mov w18, w17` (index copy), then ~12 case blocks that write only w1/x1, then
`7340a8: cmp w17, #4; 7340ac: b.hi; 7340b0: ldrsw x18, [x9, x18, lsl #2]; 7340b4: add x18, x18, x9;
7340b8: br x18`. Table base x9 = adrp 0xb4e000 + 0x16c (set at 733f60/733f70), 5 entries at
0xb4e16c; loop tail `73410c: add w17, w17, #1; b.ne 733f94`.
Every recognizer in patch_nso.py misses it:
- jump_offsets walks back only 16 instructions from the br; the bounds check is on w17, which
  is tied to the index w18 only by the mov 71 instructions earlier - outside the window.
- jump_adr_offsets / jump_bytes_far / tail_call: wrong shape (adrp+add base, ldrsw index).
- The last-resort check_before_copy (patch_nso.py:537-556) DOES pass its first gates (cmp w17,#4
  + b.hi sit right before the load) but searches for the `mov w18, w17` copy at most 64
  instructions back (`range(kl - 3, max(0, kl - 64) - 1, -1)`); the copy is (0x7340b0-0x733f94)/4
  = 71 back. Missed by 7 instructions -> assert. Nothing between the copy and the load writes
  w17 or w18 (verified in the disassembly), so the existing last-writer safety guard holds.
This is the same family as upstream #413 (`jump table 1eb2e0`, Layton DX - already in this
fork); Pokkén hits a NEW variant: the copy distance exceeds the 64-instruction cap.
Proposed fix: one core rewriter change, in the config overlay (never the tool tree): extend
check_before_copy's lookback cap from 64 to 128 instructions. It is tried only when every other
form failed, and the last-writer guard is unchanged, so sites that rewrote before come out
byte-identical. Then re-run the full port with the config and carry today's fixes into the new
pack per the Re-port survival section (feed the 14 raw captures to the pipeline; cap14.dmsv
merge as the fallback; env.txt regenerates correct by itself). The OLD imported pack
(/storage/emulated/0/文件/[switch]宝可梦-铁拳DX/POKKÉN TOURNAMENT DX, fixed and run-confirmed
today) is the player's REFERENCE (ground truth): the new pack is compared against it
explicitly (plan step 4) and whatever is missing is carried over. Keep the reference pack
untouched until the new one is run-confirmed.
Evidence: builds.py --errors (rewrite, 44 s); build log lines 22, 98-104;
work/0100B3F000BE2000_build/logs/rewrite_subsdk0.log (same traceback);
scratch disassembly of work/0100B3F000BE2000_build/extract/v0/ExeFS/subsdk0
($TMPDIR/disasm_pokken.py, ranges 0x733f60-0x734170); patch_nso.py:537-556 (the 64 cap),
557-633 (jump_offsets), 838-842 (the assert); knowledge base build-failures.md:124-152
(the rewriter's assertion catalogue, census + byte-identity rules).
Plan:
- [x] 1. Start the working config (`config_write.py start --game 0100B3F000BE2000`), copy
      nxnative/dm/tools/patch_nso.py into its overlay/ at the same path, change ONLY the
      check_before_copy cap `kl - 64` -> `kl - 128` (comment updated). Scratch-run the overlay
      rewriter on the extracted subsdk0 (copy patch_nso.py + nso_asm.py + nso_code.py to
      $TMPDIR, `python3 patch_nso.py <work>/extract/v0/ExeFS/subsdk0 <outdir> subsdk0`)
      - verify: it completes with no `jump table` assertion and writes the rewritten module;
      if a NEW unknown shape appears, census it (print-and-continue copy) before extending.
      Then `config_write.py record`.
      DONE 2026-12-03 13:28: config 0100B3F000BE2000--20261203-125108 reused; overlay
      nxnative/dm/tools/patch_nso.py carries ONLY the cap 64->128 + docstring line (diff
      verified, 2 hunks). Scratch rewrite of subsdk0 exit 0, no assertion; subsdk0.sites.tsv
      now lists `0x7340b8 T` with 5 targets (0x7340bc..0x7340fc), matching the 5-entry table
      at 0xb4e16c. No new unknown shape. record: manifest 1 content file.
- [x] 2. Safety per the knowledge base: rewrite main, sdk, subsdk1 from extract/v0/ExeFS with
      the tool-tree rewriter and with the overlay rewriter - verify: outputs byte-identical
      for all three (the change is last-resort-only; only subsdk0 may differ).
      DONE 2026-12-03 13:33: all three modules rewritten by both rewriters, exit 0 each;
      sha256 comparison: patched.bin + sites/cuts/fixups/gates/obs tsv IDENTICAL for main,
      sdk, subsdk1. Only build_src.sha256 differs, and only its patch_nso.py line (the
      source-provenance manifest hashes the rewriter script itself - expected, not a
      rewrite output). GATE PASS.
- [x] 3. Before re-running the port, copy the 14 raw captures
      (artifacts/captured_shaders/*.bin, or the old pack's captured_shaders/) into the NEW
      pack folder's captured_shaders/ so the pipeline absorbs them (pipeline.py:1007 /
      phone_port.py:946). Re-run the FULL port from the XCI with the working config (the app's
      port-again on the library entry, or the porter's phone port with --config; the build
      resumes from its cached stages) - verify: rewrite passes all four modules, the build
      reaches the data-pack stage and produces the new pack; no `[RED] patch_nso.py` line.
      DONE 2026-12-03 14:04: the 14 .bin copied to work/0100B3F000BE2000_build/android/captured_shaders
      (the folder pipeline.py:960/1007 actually feeds shader_vk.py --capture; the pack folder's
      captured_shaders/ is the runtime capture source, also seeded). Full port via
      `phone_cli port <XCI> -k <player's prod.keys> --config 0100B3F000BE2000--20261203-125108
      --experimental --low-mem --jobs 8` ($TMPDIR/port_full.log): extract reused, rewrite 12 s
      all four modules, split 154 shaders, translation 168/168 (154 + 14 captures), failed {},
      host 201 sources 0 failed, data pack 46 files at ports/PokkNTournamentDx-data. Only [RED]
      is the known provisional-profile warning. Library entry now points at the new pack.
- [x] 4. REFERENCE COMPARISON (player: the old imported pack is the reference). With the
      dmsv.py reader, dump the key sets of BOTH bundles: the reference pack's shaders.dmsv
      (183 keys = 169 base + 14 captures) and the NEW pack's shaders.dmsv; also compare
      captured_shaders/ contents. Carry over whatever is missing: if any of the 14 capture
      keys (or other reference keys) are absent from the new bundle, back up the new bundle
      and merge artifacts/cap14.dmsv into it with dmsv.py (Re-port survival recipe; NEVER
      restore the old merged bundle wholesale) - verify: the new key set is a superset of
      the reference's 183 keys (any base-key difference is reported with its reason, e.g.
      pipeline version), all 14 capture keys present, reader re-opens the merged bundle.
      DONE 2026-12-03 14:06: new bundle had 168 keys = 154 base + all 14 captures (capture keys
      14/14 present, absorbed by the pipeline - no cap14 merge needed). 15 reference BASE keys
      missing: this fork's split finds 154 whole GLSLC outputs where the reference build found
      169 (pipeline/provisional-profile difference; same game version 1.3.3 v0, so the modules
      are compatible). Backed up the new bundle (shaders.dmsv.bak-20261203, 417,229 bytes),
      merged exactly those 15 entries from the reference with dmsv.write (atomic, selective -
      NOT a wholesale restore). Reader re-opens: 183 entries, key set == reference's 183
      (superset True), all 14 capture keys present. The 14 raw .bin also copied into the new
      pack's captured_shaders/ to match the reference.
- [x] 5. Compare the new pack's env.txt against the reference pack's env.txt row by row
      - verify: DM_VK_DRIVER and DM_SHARED_FONT point into /data/user/0/com.nx.arm/... (same
      targets as the reference) and both targets exist; other rows match the reference or
      differ only where the port regenerates them. Edit only stale rows. Do not touch the
      reference pack; it stays as the fallback until step 6 passes.
      DONE 2026-12-03 14:07: backup env.txt.bak-20261203. The port regenerated DM_ROMFS (work
      extract, exists), DM_AOC_DIR / DM_SHARED_FONT_EXT / DM_SHARED_FONT (pack-local files, all
      exist - the reference's font points at the tool tree's shared_cjk.ttf, the new pack's own
      standard.ttf is the port's equivalent), DM_LANG=en-US matches. Missing vs reference:
      DM_VK_DRIVER (added, same target /data/user/0/com.nx.arm/files/drivers/Turnip_Gen8_V39/
      libvulkan_freedreno.so, exists; the app added the same row concurrently - deduplicated)
      and DM_VK_MT_REPLAY=1 (added; a runtime getenv toggle, gfx_vk_dq.c:369, compiled into
      every host). drivers.txt empty in both. Every path row's target verified to exist.
      Reference pack untouched.
- [x] 6. DONE 2026-12-03 14:15 run of the NEW pack (concierge-verified, ~63 s of gameplay):
      log.txt:95 Turnip through adrenotools; 0 `is not in the bundle` lines; no `no program >0`
      at any replay counter; no crash; 60 fps with frame work p50 4.9-5.5 ms (better than the
      reference pack's 9.4 ms). Only 2 [RED] lines - the known benign memory-pool watch item
      (same family as the old pack's, status open, no action). The log ends at 63 s without a
      menu-exit line (session ended by leaving, not a crash). Old pack NOT retired - the
      player decides when; it remains the fallback.

## Runtime problems

### 2026-12-03 Turnip driver fails to load: env.txt points into another app's private folder (status: fixed) [stage 2]
FIX APPLIED 2026-12-03, awaiting run confirmation. Both env.txt rows edited exactly as planned;
backup env.txt.bak-20261203 (541 bytes, byte-identical to the original) kept beside it. Both new
targets verified to exist on disk. What a run must show before this becomes "fixed": the
adrenotools load line and no [RED] DM_VK_DRIVER; if Turnip misbehaves, restore the backup.
Symptom: log.txt line 94 (and log.prev.txt line 94):
`[vk] [RED] DM_VK_DRIVER /data/user/0/com.nx.android/files/drivers/Turnip_Gen8_V39/libvulkan_freedreno.so: adrenotools could not load it from ...; the system's driver instead`
The game then runs on the Qualcomm system driver (512.800.42) and plays fine.
Cause (confirmed): this pack was imported from another phone/app (`library.json: imported: true`).
Its `env.txt` still carries the porter's original paths under package `com.nx.android`; this app is
`com.nx.arm`, and `/data/user/0/com.nx.android` is not accessible at all from here (verified).
The host (nxnative/dm/android/gfx_vk_core.c:186-197) splits DM_VK_DRIVER into folder + name and
hands them to `adrenotools_open_libvulkan`; the folder cannot be read, the load fails, and the
system driver is used. The same driver IS present locally:
`/data/user/0/com.nx.arm/files/drivers/Turnip_Gen8_V39/libvulkan_freedreno.so` (8.4 MB, shipped
Dec 1; meta.json: "Turnip A8xx", Mesa, Vulkan 1.4.367 - matches the Adreno 830 / Gen8 GPU).
Bonus finding: `DM_SHARED_FONT` in the same env.txt also points into com.nx.android
(`.../files/tool/nxnative/dm/tools/shared_cjk.ttf`); the local equivalent exists at
`/data/user/0/com.nx.arm/files/tool/nxnative/dm/tools/shared_cjk.ttf`.
Proposed fix: NO code change. A configuration fix in the pack's env.txt (two lines), or the app's
own driver picker if it offers the shipped Turnip. Optional improvement only - the game already
runs at 60 fps on the system driver; Turnip may lower GPU cost (gfx_vk_core.c comment: 16-17 ms
vs 22-27 ms per frame in the TOTKDroid measurement on this same Adreno 830).
Evidence: log.txt:94; env.txt (6 rows, DM_VK_DRIVER and DM_SHARED_FONT under com.nx.android);
gfx_vk_core.c:156-203 (load path); ls of /data/user/0/com.nx.arm/files/drivers/Turnip_Gen8_V39/
(library + meta.json present); /data/user/0/com.nx.android not accessible.
Plan:
- [x] 1. Player action (or agent with confirmation): edit the pack's env.txt, set
      `DM_VK_DRIVER=/data/user/0/com.nx.arm/files/drivers/Turnip_Gen8_V39/libvulkan_freedreno.so`
      (keep a backup of env.txt first; alternatively pick the shipped Turnip in the app's driver
      settings, which writes the same row) - DONE 2026-12-03: backup env.txt.bak-20261203 made and
      cmp-verified, row rewritten, target library confirmed present (8.4 MB). Runtime half of the
      verify (adrenotools load line, no [RED] DM_VK_DRIVER, GPU names Turnip) awaits the next run.
- [x] 2. In the same edit set
      `DM_SHARED_FONT=/data/user/0/com.nx.arm/files/tool/nxnative/dm/tools/shared_cjk.ttf`
      - DONE 2026-12-03: row rewritten in the same edit, target font confirmed present. The
      no-fallback-warning / text-renders check awaits the next run (en-US game, low risk).
- [x] 3. DONE 2026-12-03 13:03 run (concierge-verified): log.txt:95 `Vulkan driver
      libvulkan_freedreno.so through adrenotools, not the system's (.../com.nx.arm/files/drivers/Turnip_Gen8_V39/)`;
      0 [RED] lines in the whole run; 60 fps held, frame work p50 9.4 / p95 9.5 ms, GPU p50 9.25-10.10 ms
      (same ballpark as the system driver, no regression); clean exit via the menu at 108 s.
      Rollback if ever needed: env.txt.bak-20261203.

### 2026-12-03 14 run-time shaders missing from the bundle; captures not yet translated (status: fixed) [stage 2]
FIX APPLIED 2026-12-03, awaiting run confirmation. Steps 1-4 done and verified offline: none of the
14 keys is in the profile's shader_map.tsv (157 rows checked, zero hits - the leading hypothesis
held); backup shaders.dmsv.bak-20261203 (417951 bytes, byte-identical); translation 14/14 with zero
failures (report $TMPDIR/cap14.report.json); merged bundle written atomically by dmsv.write and
re-opened with the reader: version 2, 183 shaders (169 + 14), all 14 keys present, every new module
decompresses and has non-empty reflection. Step 5 (in-game confirmation) awaits the player's run.
Symptom: log.txt lines 435-920: 14 unique `[vk] [RED] shader <key> is not in the bundle: saved to
<pack>/captured_shaders/<key>.bin, the next port translates it` (the concierge's count of 16 is
slightly off - grep counts 14 capture lines, 14 unique keys, 14 .bin files). One
`draw with a program whose shaders are not in the bundle: skipped` at line 532; the replay
counter shows `skipped (no program 14)` by present 3000. Minor visual loss only; no crash.
Cause (confirmed): the captures are from THIS run (file mtimes 2026-12-03 12:35-12:39). The only
rebuild so far (events.jsonl runtime_rebuild, ts = 2026-12-01 23:54:25; rebuild.log) happened
BEFORE them, and `rebuild-runtime` rebuilds only the host runtime ("Update runtime", stage 1/1;
porter/runtime_update.py has no shader stage) - it never touches shaders.dmsv (bundle mtime
2026-12-01 10:35, unchanged). So the concierge's "a re-port absorbs them" is true only for a full
`porter port` WITH the game files (pipeline.py:1007 / phone_port.py:946 feed captured_shaders to
shader_vk.py), and this imported pack has no game files on this phone (library.json: source "",
work ""). The fork does NOT have upstream #505's on-device translation
(DM_VK_RUNTIME_SHADERS absent from the tree - verified by grep). Nothing has absorbed the
captures yet; another rebuild-runtime will not do it either.
All 14 captures verified usable: DMSC magic, control/code lengths consistent, sha256(ctl+code)
matches the file name, control magic 34127698 (the exact checks shader_vk.py `captured()` applies).
Proposed fix: NO engine code change. Translate the 14 captures offline and merge them into the
existing bundle. shader_vk.py main() (lines 451-476) only opens the package dir for keys that come
from the shader map; with `--keys` limited to the 14 capture keys the package is never read, so an
empty package dir works. The translator (tools/dmsh_xlate/dmsh_xlate.dll) and a runtime dotnet
(/data/user/0/com.nx.arm/files/tool/toolchain/dotnet/dotnet, found via toolchain.find_dotnet) are
both on the phone. dmsv.py reads a bundle's entries (spv + reflection) and `dmsv.write()` writes a
merged bundle atomically with verification. Leading hypothesis / one unverified point: none of the
14 keys may already sit in the profile's shader_map.tsv (`loc`), because such keys are excluded
from the capture set - step 1 checks this first. Alternative for a player who still has the
original NSP/XCI: a full re-port is the canonical route and needs none of this.
Evidence: log.txt:435-920 (14 capture lines), :532 (skipped draw), :537 (`no program 14`);
captured_shaders/ mtimes Dec 3 vs shaders.dmsv mtime Dec 1 10:35 and rebuild.log Dec 1 23:54;
events.jsonl (single runtime_rebuild); runtime_update.py (no shader handling);
shader-split.md "The shaders a game compiles at run time" (#286/#291, #505 not in this fork);
shader_vk.py:451-476 and captured() (lines 66-79); capture validation run (all 14 pass).
Plan:
- [x] 1. Check the 14 keys against the profile's shader_map.tsv (read-only) - DONE: the tool tree
      has no dm/games/0100B3F000BE2000 (imported pack); the pack's own provisional profile
      (<pack>/profile/0100B3F000BE2000/shader_map.tsv, 157 rows) was checked instead: zero hits,
      all 14 are capture-only, all translated from their captures.
- [x] 2. Back up the pack's shaders.dmsv (copy beside it, e.g. shaders.dmsv.bak-<date>)
      - DONE: shaders.dmsv.bak-20261203, 417951 bytes, byte-for-byte identical (verified).
- [x] 3. Translate the captures: `DM_GAME=0100B3F000BE2000 python3
      $NX2A_REPO/nxnative/dm/android/tools/shader_vk.py <empty dir under $TMPDIR>
      $TMPDIR/cap14.dmsv --keys <the 14 keys, comma-separated> --capture
      "<pack>/captured_shaders" --dotnet /data/user/0/com.nx.arm/files/tool/toolchain/dotnet/dotnet
      --xlate $NX2A_REPO/tools/dmsh_xlate/dmsh_xlate.dll --report $TMPDIR/cap14.report.json`
      - DONE: run with DM_GAMES_DIR=<pack>/profile added (the imported pack's profile lives in the
      pack, not the tool tree; game.py searches DM_GAMES_DIR). Output: "14 shaders captured at run
      time", "14 of 14 shaders -> $TMPDIR/cap14.dmsv ... failed: {}", zero [RED] lines
      (log $TMPDIR/cap14.xlate.log). Binding kinds: support 14, c1 3, cbuf 27, tex 9.
- [x] 4. Merge: a small scratch script under $TMPDIR reads the old bundle's entries and the new
      14 (dmsv.py reader + `dmsv.write`, which stages, verifies and swaps atomically) and writes
      the combined bundle to the pack's shaders.dmsv - DONE ($TMPDIR/pokken_merge.py): old bundle
      version 2, 169 shaders; no key collisions; dmsv.write staged, verified and swapped
      atomically. Reader check on the pack's file: version 2, 183 shaders, 14/14 capture keys
      present, SPIR-V decompresses, reflection non-empty. File grew 417951 -> 450064 bytes.
      (FUSE quirk: the emulated-storage mtime still reads Dec 1; content verified twice by hash
      and reader - the host reads content, not mtime.)
- [x] 5. DONE 2026-12-03 13:03 run (concierge-verified): 0 `is not in the bundle` lines (0 [RED]
      in the whole log), every replay counter shows `skipped (no program 0)` up to present 1800+,
      menus opened/closed and gameplay ran, clean exit. The 14 warning lines from log.prev.txt are gone.

### 2026-12-03 Memory-pool boundary warnings during one texture upload (status: open) [stage 2]
Symptom: log.txt:794-795 at 188.669 s: `1 ranges across two chunks of a memory pool
(DM_VK_ZC_CHUNK_MB ...): no buffer for them` and `buffer -> texture copy runs past the memory pool
(logged, still made ...) region 256x256x1 ... buffer +65536 bytes`.
Cause: a guest copy region straddles two zero-copy pool chunks, so no single buffer covers it;
the copy path (gfx_vk_exec_copies.inc:74) logs and still performs the copy. The chunk-straddle
counter logs only powers of two (gfx_vk_core.c:1227), so "1" means at least one, not exactly one.
Assessment: benign as observed - the copy was made, no crash, no visual complaint, 60 fps held
through and after it (frame 9900 timing normal). Watch item, no fix proposed. If a garbled
256x256 texture ever appears, the lever is DM_VK_ZC_CHUNK_MB (bigger chunks keep the range in one).
Evidence: log.txt:794-795; gfx_vk_core.c:1227; gfx_vk_exec_copies.inc:74.
Plan: none to execute - re-check only if the player reports a visual artifact.

### 2026-12-05 Verification (player asked: are the character effects lost after the re-port?): NO - all effect shaders intact and executing (status: fixed) [stage 2]
Symptom: none found. Read-only verification at the player's request after the 14:08 Dec 3 full
re-port; no code changed, no fix needed.
Cause: n/a - the concern was that the re-port might have dropped the 14 run-time effect shaders
or the env rows. It did not.
Evidence (all checked 2026-12-05 04:40 against ports/PokkNTournamentDx-data):
- Bundle integrity: dmsv.py Bundle reader on the pack's shaders.dmsv: version 2, 183 entries,
  183 unique keys. All 14 keys of artifacts/cap14.dmsv present (missing set empty); every one of
  the 14 entries decompresses to valid SPIR-V (magic 07230203 checked). No merge needed.
- captured_shaders/ PRESERVED: 20 .bin captures (the 14 originals + 6 extras), every capture key
  present in the bundle; all 14 cap14 keys have their raw .bin beside them.
- env.txt: 7 rows, DM_VK_DRIVER -> com.nx.arm/files/drivers/Turnip_Gen8_V39/libvulkan_freedreno.so
  (target exists, 8,370,816 bytes), DM_SHARED_FONT/_EXT -> the pack's standard.ttf/nintendo_ext.ttf
  (both present), DM_VK_MT_REPLAY=1.
- FRESH run exists: log.txt mtime Dec 5 02:56 (AFTER the re-port; the case's "awaiting run" note is
  superseded). Full 283 s session, 16800 frames, clean menu exit (log.txt:1047). Turnip loaded
  through adrenotools (log.txt:95). Bundle loaded as "version 2, 183 shaders" (log.txt:111).
- Effects executing: 5,690,873 draws replayed with `skipped (no program 0, no target 0, ...)` at
  EVERY counter through the last one (log.txt:1032, present 16800) - zero missing-shader skips in
  the whole session. 0 [RED], 0 "is not in the bundle", 0 capture lines (nothing new was missing).
  Pipelines grew 164 -> 190 during play (new effect pipelines built from the bundle), up to 460
  draws in one pass, 60 fps held (frame work p50 8.8 ms at exit, log.txt:1042), footprint 860 MiB.
- Minor, benign: `no pipeline` skips rose 0 -> 34 cumulative (log.txt:517 first 10 at 40.8 s,
  last 34 at 270.99 s) - 34 of 5.69 M draws (0.0006 %), each burst coinciding with new-pipeline
  construction windows; transient build-window skips, not shader loss (no program stayed 0).
  The Dec 3 memory-pool boundary warning did NOT recur in this run.
- log.prev.txt (Dec 4 06:47) was a 2.5 s open-and-background, no gameplay - not evidence either way.
Verdict: the character-effect shaders are NOT lost. Objective evidence is complete (every shader
the game asked for in a full 283 s session was in the bundle and drew). Only the player's own eyes
on a signature move can confirm the visuals; no technical action remains.
Plan: none to execute - verification only, nothing missing.

### 2026-12-05 08:43 Re-port wiped the merged shader bundle again: 168-key bundle, black screen + no text + effects lost (status: fixed - offline verified 2026-12-05 09:21, player's confirming run pending) [stage 2]
FIXED AND VERIFIED OFFLINE 2026-12-05 09:21, config: 0100B3F000BE2000--20261203-125108
(manifest 28 files, digest d5002604644a18ce; the pack's built_from record matches). Three config
re-ports (09:02, 09:17/09:19, 09:20/09:21, logs $TMPDIR/port_fix*.log) ended with the pack's
shaders.dmsv at 183 keys, key set EXACTLY EQUAL to the re-imported reference's 183 (superset both
ways, every entry's SPIR-V magic + reflection reader-verified), hardlinked to the workdir anchor
android/shaders.dmsv (also 183). env.txt equals the verified-good rows: DM_VK_MT_REPLAY=1 and
DM_VK_DRIVER=/data/user/0/com.nx.arm/files/drivers/Turnip_Gen8_V39/libvulkan_freedreno.so (target
exists), both fonts + AOC at the pack's own paths. CORRECTION to the diagnosis: the wiped 168-key
bundle was 154 base + 14 effect captures (the 14 WERE present; the black screen/no text was the 2
missing UI keys, and 13 reference base keys were also absent). The fix now reproduces the whole
verified-good 183-key set FROM THE CONFIG ALONE on every re-port: 25 capture bins + a 29-entry
supplement.dmsv merged by the shaders() override + forced MT-replay/Turnip env. The player's
interim runs between the ports captured 7 more runtime shaders (the game boots and renders); the
full confirming run (plan item 4) is the player's next step.
Symptom: after the 07:17/07:20 re-port the player sees a black screen, no text, and lost character
effects. Both runs end within 6-7 s (player exits through the menu).
Cause: the 07:17 build (8ec0bd3b) re-ran the Vulkan shader stage on a work folder whose
captured_shaders/ was empty and translated ONLY the 168 base shaders (build log: "translating 168
shaders"); the 07:20 data-pack stage linked that bundle into the pack and wiped captured_shaders/
and the .bak backups (datapack keeps only saves/). The config WAS used (nx2a-data.json built_from
kind=config, digest 44fe997f...) but at build time it carried only patch_nso.py - the 16 capture
bins and the phone_port.py pull_captures override were added to the config at 07:24, AFTER the
build, and no build has run since. All 16 run-time entries are therefore missing from the bundle:
the 14 effect shaders (character effects lost) and the 2 UI shaders 7f80dae1c4528abc /
c0eb687c3323a8ea that the boot error dialog draws with (black screen + no text: the dialog's draws
are skipped right after "game asks to show an error: add-on content version mismatch"). Driver
and fonts are NOT at fault this time: env.txt was regenerated with this app's own paths, Turnip
loads through adrenotools (log.txt:95-98), both font files exist. The AOC mismatch error itself
is pre-existing (aoc/ bins hardlinked, unchanged since Dec 3 13:19) - in the good Dec 5 run the
dialog rendered and was dismissed; watch item only.
Proposed fix: land the durable form in the config (already staged at 07:24: 16 capture bins +
pull_captures override) and re-port WITH it so the shader stage absorbs all 16 captures (184-key
bundle); restore DM_VK_MT_REPLAY=1 (dropped because the 07:20 build ran with mt:false). Fallback
if the override fails to seed: the recorded offline recipe, extended to 16 entries (cap14.dmsv +
a fresh 2-key translation), installed into the pack AND the work folder's android/shaders.dmsv
(the hardlink anchor a data-pack rebuild re-links from).
Evidence:
- builds.py: 07:17 8ec0bd3b and 07:20 c128675a, both "data pack (21s)"; 07:17 log shows the shader
  stage translating exactly 168; 07:20 log reuses every cached stage and links the pack.
- pack nx2a-data.json: built_from config digest 44fe997f... at 07:20:40; config manifest
  updated_at 07:24:33 with 17 files (16 bins + phone_port.py + patch_nso.py) - anchors postdate
  the build.
- log.txt:111 / log.prev.txt:110: "version 2, 168 shaders"; log.txt:161-163 / log.prev.txt:159-161:
  [RED] the 2 keys not in the bundle, draws skipped; log.txt:~160 "add-on content version
  mismatch" at 3.292 s, RED lines at 3.657 s (the dialog's shaders).
- dmsv/artifacts: cap14.dmsv = 14 entries, none of the 16 capture keys in the current 168-key
  bundle; the 2 fresh pack captures are md5-identical to the config's bins (99d2c779... /
  298b20f1...).
- env.txt (7 rows): driver + both fonts point at com.nx.arm and exist; DM_VK_MT_REPLAY=1 gone
  (verified-good env had it; record.json config mt:false).
Plan:
- [x] 1. Record the config as-is (config_write.py record --config 0100B3F000BE2000--20261203-125108): the 16 bins + pull_captures override + patch_nso.py are the durable fix - verify: manifest lists all 17 overlay files, digest refreshed, no red-line refusal. DONE 2026-12-05 08:45: record OK, manifest refreshed 08:45:38, digest ab42dc5a825dbf23, 18 content files = 16 capture bins + phone_port.py + patch_nso.py (the plan's "17" was a miscount; all files present), no red-line refusal. Fix lock taken via start (reused the working config).
- [x] 2. Re-port the XCI WITH the config (full pipeline, cached workdir; the override seeds the 16 captures before translation) - verify: build log says "16 captured shader(s) seeded" and the shader stage translates 184; the pack's shaders.dmsv reads 184 keys with all 16 capture keys present; env.txt regenerated with com.nx.arm driver/font rows. FALLBACK if the stage still emits 168: back up the new bundle to $TMPDIR, merge cap14.dmsv's 14 entries + a fresh shader_vk.py --keys --capture translation of the config's 2 newer bins (DM_GAMES_DIR at the pack's provisional profile), dmsv.write into the pack AND work/0100B3F000BE2000_build/android/shaders.dmsv - verify 184 keys, all 16 present, SPIR-V magic valid. DONE 2026-12-05 09:02-09:21 (three re-ports, $TMPDIR/port_fix.log / port_fix2.log / port_fix3.log / port_fix4.log / port_fix5.log): the override seeded the captures ("18 captured shader(s) seeded" at 09:02 - 16 config bins + 2 the player's interim run had captured; later ports seeded 3 then 4 more the player's runs captured, all folded into the config, now 25 bins). The shader stage translated 172/175/179 (154 base + the seeded captures), NOT 184 - the plan's 184 assumed 168 base; the fork's split emits 154. The config's shaders() override then merged the supplement to exactly 183 keys == the reference's 183 (the 2 UI keys included), SPIR-V magic valid on every entry, failed {}. No offline cap14 fallback needed. The workdir anchor android/shaders.dmsv holds the same 183 (hardlink verified).
- [ ] 2b. (Added 2026-12-05 08:50 on the player's instruction, sent twice) Reference comparison against the re-imported fixed pack at "/storage/emulated/0/文件/导入包/POKKÉN TOURNAMENT DX" (imported:true, reference only - the library's main entry stays on ports/PokkNTournamentDx-data): (a) the NEW bundle's key set must be a SUPERSET of the reference's 183 keys; carry over anything missing SELECTIVELY with dmsv.py into the pack AND the workdir android/shaders.dmsv anchor - never restore the reference bundle wholesale; (b) env.txt row-by-row (driver, fonts, MT replay), checking what the imported copy actually carries (its driver row may already be the fixed com.nx.arm one); (c) record the comparison result in this entry. MEASURED 08:50 before the re-port: reference = 183 keys and it ALREADY CONTAINS the 2 UI keys 7f80dae1c4528abc / c0eb687c3323a8ea (they were part of its 169 base split outputs); the current 168-key bundle = 154 base + 14 captures (the diagnosis's "168 base, no captures" was a miscount - the 14 effect captures ARE present; the black screen/no text is the 2 missing UI keys). Missing vs reference: 15 = 13 base + 2 UI. Corrected expectation: re-port with 16 captures -> 170 keys, + 13 base carried over -> 183 keys, key set == reference's 183 (the plan's "184" assumed 168 base). Reference env.txt: driver already the fixed com.nx.arm Turnip row, fonts at its own shared-storage path (exist), DM_VK_MT_REPLAY=1 present. DONE 2026-12-05 09:21: (a) final pack bundle 183 keys, key set == reference's 183 (superset True both ways; the 13 missing base keys arrived via the config-carried supplement.dmsv - 29 reference entries the fork's split does not emit - merged selectively by the shaders() override, key-deduped, never wholesale; 7 of the 15 originally-missing keys were also captured live by the player's interim runs and their bins are now config-carried too). The merge lands in the workdir anchor AND the pack (one file, hardlinked). (b) env row-by-row vs the reference: driver = the same com.nx.arm Turnip Gen8 V39 full path (the reference copy already carried the fixed row; the config's data() override now regenerates it on every port - the porter's own --vulkan-driver row is a bare name resolved beside the host, which would not find the store), fonts/AOC at the pack's own existing paths (the reference's shared-storage paths are its own, correct for it), DM_VK_MT_REPLAY=1 present, DM_LANG=en-US like the reference. (c) recorded here. The library's main entry (imported:false) still points at ports/PokkNTournamentDx-data; the imported entry is reference only.
- [x] 3. Restore DM_VK_MT_REPLAY=1 to the pack's env.txt (append; leave the regenerated driver/font rows untouched) - verify: row present, driver target still exists. DONE 2026-12-05 09:20, DURABLY: the config's PhonePort.__init__ forces o.mt_replay=True (the app's re-port passes mt:false - that is how the row was dropped at 07:20) and defaults the Turnip driver when none is passed; the data() override writes the full-path DM_VK_DRIVER row. Verified in the regenerated env.txt: DM_VK_MT_REPLAY=1 present, driver target exists, font rows untouched.
- [ ] 4. Player verification run (menus + one battle with a signature move) - verify: log shows "184 shaders" (CORRECTED: 183 - the verified-good reference count), 0 [RED], 0 "is not in the bundle", no-program skips 0, text and effects visible; the AOC-mismatch dialog renders and dismisses (watch item: if a black screen persists with 183 keys, open a separate AOC/error-applet sub-case). OFFLINE PREP COMPLETE 2026-12-05 09:21: bundle 183 == reference, all 25 config capture keys present incl. both UI keys, env rows verified-good, anchor hardlinked. The player's interim runs (09:03-09:20) already booted and rendered far enough to capture 7 new runtime shaders - no crash. THIS ITEM STAYS OPEN for the player's own confirming run.
- [x] 5. Close: entry -> fixed with the run evidence, final record (syncs spec into the config), lock released, lesson in local-cases.md (re-port wipe family: config-carried captures + pull_captures override, 16 not 14), Lifecycle stages 2/3 re-ticked, case index row added. DONE 2026-12-05 09:25: entry fixed (offline-verified; the player's run is item 4), final record digest d5002604644a18ce (28 files: 25 capture bins + supplement.dmsv + phone_port.py + patch_nso.py), lesson written (now 25 bins + 29-entry supplement, not 16), Lifecycle updated, index row replaced, lock released.

## Upstream search
- 2026-12-03 fix phase: no new network search; the diagnosis already placed this in the family
  of upstream #413 (jump-table copy-before-check, already in this fork) - the fix extends its
  lookback cap for the new variant. Worth offering upstream after the player's run confirms it.
- 2026-12-05 08:30 searched the offline knowledge base (memory_search.py --corpus case "rebuild black screen no text effects lost env reset", --corpus doc "rebuild-runtime regenerates pack env.txt shaders.dmsv"): the fix is this fork's own family (missing #505 capture absorption; the Kamen Rider 0100BDC00A664000 case of the same morning is the precedent - config-carried captures + phone_port.py override). GitHub not reachable from the phone (the 07:20 build's own FPSLocker fetch got Connection refused); no new network search attempted, none needed.
- 2026-12-03 searched the offline knowledge base (memory_search.py, corpora pr/doc/issue/case;
  keywords: jump table patch_nso assertion subsdk, rewrite stage jump table): shirai91#413
  (MERGED, fork=yes) is the same assertion family (`jump table 1eb2e0`, Layton DX - the
  32-bit zero-extension mask fix, already in this fork's patch_nso.py:585-588). No PR found
  for the copy-distance-over-64 variant; build-failures.md:124-152 gives the method (census,
  byte-identity). Live GitHub search skipped (time budget; the phone often cannot reach it).
  The fix here is a candidate for upstream later (stage 5).
- 2026-12-03 searched the offline knowledge base (memory_search.py, corpora case/doc/pr/issue;
  keywords: turnip driver load, adrenotools freedreno, custom driver load failure, captured
  shaders rebuild/bundle): no case matches this game. Relevant hits: PR #187 (porter driver -
  driver swap without game files), PR #138 (driver library must be named lib*.so - our library
  already is), shader-split.md "The shaders a game compiles at run time" (#286/#291: capture then
  re-port; #505: on-device translation, NOT in this fork - verified by grep for
  DM_VK_RUNTIME_SHADERS), issue #526 (Turnip version choice per game). Live GitHub search not
  attempted (phone network); the offline corpus answered both questions.

## Timeline
- 2026-12-05 09:25 fix CLOSED (offline-verified): three config re-ports proved the durable form - 183 keys == the re-imported reference, env verified-good (MT replay + full-path Turnip), anchor hardlinked, manifest 28 files digest d5002604644a18ce, lock released. The player's confirming run (plan item 4) is the only open item; the reference pack stays as fallback until then.
- 2026-12-05 09:20 env durability gap found and fixed in the config: the porter's --vulkan-driver row is a bare library name (resolved beside the host, where the store driver is not); the data() override now writes the verified-good full-path row. First attempt was shadowed by the base data() later in the class - renamed to _data_build(). The player's interim runs kept capturing runtime shaders (7 new bins folded into the config, 25 total).
- 2026-12-05 09:17 second re-port: 175 translated + 8 supplement-merged = 183 keys == reference. The player's instruction ("别忘了将修复写入构建包中") made everything config-carried: supplement.dmsv (29 entries) + shaders() merge override + forced MT-replay/Turnip in __init__.
- 2026-12-05 09:02 first config re-port passed all 8 stages: "18 captured shader(s) seeded", 172 translated (154 base + 18 captures), all 16 config capture keys incl. both UI keys present; 11 reference base keys still missing -> the supplement merge added.
- 2026-12-05 08:50 fix phase started (lock taken, config reused). Step 1 done: record OK, 18 content files, digest ab42dc5a825dbf23. Pre-port measurement corrected the diagnosis's key arithmetic: current bundle = 154 base + 14 captures (168); only the 2 UI keys + 13 reference base keys are missing. Player re-imported the fixed reference pack (183 keys, incl. the 2 UI keys) at /storage/emulated/0/文件/导入包/POKKÉN TOURNAMENT DX and instructed a superset comparison + selective carry-over (plan item 2b added). Backups in $TMPDIR/pokken_pre_port_backup; work-folder captures moved aside so the config override seeds all 16. Re-port running with --config + --mt-replay.
- 2026-12-05 08:43 diagnosis complete, plan APPROVED (player pre-confirmed "确认修复"; earlier instruction "写进构建包里" recorded: the fix must live in the config, not pack-local). Cause: the 07:17/07:20 config re-port translated only the 168 base shaders (work folder had no captures; the config's 16 capture bins + pull_captures override were added at 07:24, AFTER the build) and wiped the pack's captures/backups -> black screen + no text (2 UI shaders) + effects lost (14 effect shaders). Driver/fonts verified healthy. A fix worker executes the 5-item plan; no code changed by this session.
- 2026-12-05 08:30 case reopened on the player's report (black screen, no text, effects lost after the re-port); searched the offline corpus first (case/doc): the same-day Kamen Rider 0100BDC00A664000 re-port-wipe case is the family precedent; read the 07:17/07:20 build logs, the current pack, and both run logs.
- 2026-12-05 04:43 verification (read-only) at the player's request: character effects NOT lost.
  Bundle still 183 keys incl. all 14 cap14 keys (reader-verified, valid SPIR-V); captured_shaders/
  preserved (20 bins, all in bundle); env rows correct, targets present. A FRESH Dec 5 02:56 run
  (283 s, 16800 frames, clean exit) shows Turnip via adrenotools, 183-shader bundle loaded,
  5.69 M draws with 0 no-program skips, 0 [RED], 60 fps. Only 34 transient no-pipeline skips
  (pipeline-build windows), benign. No fix needed; entry added under Runtime problems.
- 2026-12-03 14:08 offline fix complete: full re-port built the new pack (ports/PokkNTournamentDx-data),
  bundle merged to the reference's 183 keys (superset verified), env rows match the reference
  (Turnip + MT replay, targets exist), library points at the new pack. Step 6 awaits the
  player's run; old pack untouched as fallback. Case recorded, lock released.
- 2026-12-03 13:33 step-2 safety gate PASS: main/sdk/subsdk1 byte-identical under old vs new
  rewriter (only the source-provenance hash of patch_nso.py itself differs).
- 2026-12-03 13:28 fix phase (re-port entry) started, player pre-confirmed. Step 1 done:
  overlay cap 64->128, subsdk0 rewrites clean, site 7340b8 recognized (5 targets). Now the
  step-2 byte-identity gate on main/sdk/subsdk1.
- 2026-12-03 13:30 re-port failure diagnosed: rewrite assertion `jump table 7340b8` on subsdk0
  (GLSLC). Disassembly + code reading: the index copy `mov w18,w17` sits 71 instructions before
  the load; check_before_copy's lookback cap is 64. Same family as upstream #413 (in fork),
  new variant. Plan written (overlay cap 64->128, byte-identity check, full re-port with the
  14 captures fed to the pipeline, carry-over verification). Pending approval; player
  pre-confirmed - goes straight to the fix worker.
- 2026-12-03 13:35 player clarification folded in: the old imported pack is the REFERENCE;
  plan step 4 is now an explicit old-vs-new dmsv key-set comparison with carry-over of
  anything missing, step 5 an env.txt row-by-row comparison against the reference.
- 2026-12-03 12:50 case opened (spec.md created); concierge triage already established: game runs
  well, 60 fps, two minor issues (driver load, missing shaders).
- 2026-12-03 13:05 driver cause confirmed: imported pack's env.txt points into com.nx.android
  (inaccessible); the same Turnip Gen8 V39 is shipped under com.nx.arm/files/drivers. Fix is a
  two-line env.txt edit, no code.
- 2026-12-03 13:15 shader flow confirmed: 14 captures from today's run; the Dec 1 rebuild-runtime
  predates them and never rebuilds the bundle; fork lacks #505. All 14 captures validate; offline
  translate-and-merge plan written (translator + dotnet present on the phone). Memory-pool lines
  assessed benign. Both entries pending approval; player asked to hurry - wrapping up.
- 2026-12-03 12:51 fix phase started (player confirmed). Working config
  0100B3F000BE2000--20261203-125108 started (fix lock taken); both fixes are pack-local, the
  config carries the settled case document, no overlay files.
- 2026-12-03 12:52 entry 1 applied: env.txt backed up (env.txt.bak-20261203) and both rows
  repointed to com.nx.arm; both targets confirmed present.
- 2026-12-03 12:52 entry 2 steps 1-2: zero map hits for the 14 keys (pack's provisional profile,
  157 rows); shaders.dmsv backed up byte-identical (shaders.dmsv.bak-20261203).
- 2026-12-03 12:52 entry 2 step 3: translation 14/14, zero failures, zero [RED] (cap14.xlate.log).
- 2026-12-03 12:53 entry 2 step 4: merged bundle written atomically, reader verifies 183 shaders
  (169 + 14), all 14 keys present. Offline work complete; both entries stay open until the
  player's next run confirms driver load and zero skipped draws. Lock released, case recorded.
- 2026-12-03 13:03 run verified by the concierge (log_triage + targeted grep): Turnip through
  adrenotools (log.txt:95), 0 [RED], skipped (no program 0) everywhere, 60 fps, clean exit.
  Both entries flipped to fixed; Lifecycle stage 2 ticked.

## Case index row
```json
{"number": "case-0100B3F000BE2000-rewrite-lookback-cap", "title": "fix(rewrite): check_before_copy lookback cap 64->128 lets Pokken DX subsdk0's 71-back index copy rewrite", "symptom": "build", "game": "POKKÉN TOURNAMENT DX", "ids": "0100B3F000BE2000", "files": ["nxnative/dm/tools/patch_nso.py"], "summary": "Re-port died at rewrite with AssertionError jump table 7340b8 on subsdk0 (GLSLC): the loop state machine copies the index 71 instructions before the bounds check, past check_before_copy's 64-instruction lookback cap (upstream #413 family, new variant); extending the last-resort cap to 128 in a config overlay rewrote subsdk0 (5-target table recognized) with main/sdk/subsdk1 byte-identical, and the full re-port produced the pack; the reference pack's 15 extra base shaders were merged selectively into the new 168-key bundle (183, superset) and its env rows carried over."}
{"number": "case-0100B3F000BE2000-imported-pack-driver-and-captured-shaders", "title": "fix(vk): imported pack env.txt repointed to this app; 14 captured run-time shaders translated and merged offline", "symptom": "shader", "game": "POKKÉN TOURNAMENT DX", "ids": "0100B3F000BE2000", "files": ["<pack>/env.txt", "<pack>/shaders.dmsv"], "summary": "An imported pack's env.txt pointed DM_VK_DRIVER/DM_SHARED_FONT into the old app's private folder (Turnip fell back to the system driver) and 14 run-time shader captures were never absorbed because rebuild-runtime has no shader stage and the fork lacks #505; fixed pack-locally by repointing the two env rows and translating the captures with shader_vk.py --keys --capture (DM_GAMES_DIR at the pack's provisional profile) then merging via dmsv.write (169 -> 183 shaders)."}
{"number": "case-0100B3F000BE2000-report-wipe-config-supplement", "title": "fix(vk): re-port wipe closed durably - config-carried captures + supplement.dmsv merge + env forcing reproduce the verified 183-key bundle on every re-port", "symptom": "black", "game": "POKKÉN TOURNAMENT DX", "ids": "0100B3F000BE2000", "files": ["porter/phone_port.py", "porter/captured_shaders/0100B3F000BE2000/", "porter/shader_supplements/0100B3F000BE2000.dmsv"], "summary": "A config re-port that ran before the config's captures existed translated 154 base + 14 captures = 168 keys, dropping the 2 UI/error-dialog shaders (black screen + no text on the AOC dialog) and 13 reference base keys, and wiped the pack's captures; fixed entirely in config 0100B3F000BE2000--20261203-125108: 25 capture bins + pull_captures seeding, a 29-entry supplement.dmsv merged selectively by a shaders() override (works on cache-reused stages too), __init__ forcing DM_VK_MT_REPLAY=1 + Turnip, and a data() override writing the full-path DM_VK_DRIVER row (the porter's bare-name row resolves beside the host, not the app's driver store); three re-ports verified 183 keys == the run-confirmed reference and the verified-good env."}
```