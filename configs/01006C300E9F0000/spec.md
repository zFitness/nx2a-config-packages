# DRAGON QUEST XI S: Echoes of an Elusive Age – Definitive Edition (01006C300E9F0000) case file

## Current state
The port finishes. Build `6fc36601-20cd-43d0-a06e-85cbab996276` (2026-12-01 16:15) was the last one to
fail, and it failed on a defect of the phone porter's own copy of `check_graphics`, not on the game:
after the five wiring changes below, a full re-run (2026-12-01 16:46, 17 min, rc 0) passes the graphics
check, decodes the four legacy Unreal paks plus the DLC paks, splits 38,892 shaders, translates 38,984
of them and writes `files/ports/DragonQuestXIS-data` (49 files, 0.4 GB, v262144 / 1.0.4, DLC 21-25,
Turnip `libvulkan_freedreno.so` packed). The game has never been launched: it has a data pack, not a
frame on screen yet, so nothing is known about how it runs.

## Lifecycle
Current stage: 3 (it runs; performance and stability next)
- [x] stage 0 - assets and identification: the folder is named, the base NSP `[01006C300E9F0000][v0].nsp`
      and its update `[UPD][v1.0.4] [01006C300E9F0800][v262144].nsz` are read, the profile is the
      shipped experimental one (`v262144`, package `org.nx2a.dragonquestxide`)
- [x] stage 1 - it builds: the re-run of 2026-12-01 16:46 (rc 0) reached `data pack` and wrote
      `files/ports/DragonQuestXIS-data`, 49 files 0.4 GB — the witness is the run log's
      `✓ [9/9] data pack (0:01): 49 files, 0.4 GB` and `done:` line
- [x] stage 2 - it runs correctly: 2026-12-01 16:51-16:54, the player launched the pack and reported
      "跑了一下，没问题"; `ports/DragonQuestXIS-data/log.txt` (219 KB) holds 4,200 presented frames over
      184.6 s with **0 CRASH** lines, and the run ends on the app's own pause
      (`[dm] 184.552s oe focus state → 3`, `graphics suspended: in-flight GPU work drained`), not on a
      fault
- [ ] stage 3 - performance and stability: the first numbers exist and are not yet good — Turnip is in
      place and the driver is loaded
      (`drivers/710_720_722_v4.6-sw`, an a7xx build for this Adreno 730) and `env.txt` carries
      `DM_VK_X_FENCES=1` / `TU_DEBUG=sysmem`; the pack's own
      `env.txt` holds `DM_FPS_TARGET=30`, so the run is near its target and not failing one: `[perf]
      adaptive frame rate` reports frame work p50 29.7-30.4 ms / p90 31.7 ms (30 fps = 33.3 ms budget),
      flat across both halves of the run, no long-frame growth, 12 display resyncs (the `60 fps` in
      that line is the display rate, not the game's target). Open: whether the frame work sits on the
      GPU or elsewhere, and whether 60 fps is reachable on this Adreno 730
- [ ] stage 4 - the player confirms it is playable: not reached
- [ ] stage 5 - it can go upstream: not reached; the five phone-port fixes are candidates (they are a
      defect of the phone copy, not of the game, so every `ue_legacy_decode device` title hits them)

## Build problems

### 2026-12-01 phone port's check_graphics does not know the uel_stamp_ok signature and treats legacy Unreal paks as a Mac-host step (status: fixed) [stage 1]
Symptom: `porter port` on `[01006C300E9F0000][v0].nsp` runs decompress, `nx_extract`, `extract
v262144` and `extract DLC` (5 DLC unpacked), then dies 4 s later in `check_graphics` with a traceback
and `[RED] 退出 1`, no product. `builds.py` labels the failure `extract DLC` because that is the last
stage entered, not because the DLC extraction failed.

Cause: `porter/phone_port.py` carries its own reshaped copy of `Port.check_graphics` (736-798) and it
fell behind the base copy in `porter/pipeline.py` (530-561) when the DRAGON QUEST XI S LZ5 route was
added. Three divergences, and this title — the only title whose profile sets `ue_legacy_decode device`
(`game.tsv:56`, 4 legacy Unreal paks, `profile_guess.build_sources` → `ue_legacy True`) — is the only
one that reaches all of them:

1. `phone_port.py:753` calls `self.uel_stamp_ok(v)` with the version alone. The definition
   (`pipeline.py:767`) is `uel_stamp_ok(self, root, dst)`: the stamp lives in `dst/stamp` and is
   computed from `root`, so the call must walk `self.uel_roots()` the way `pipeline.py:546` does.
   → `TypeError: Port.uel_stamp_ok() missing 1 required positional argument: 'dst'` (the observed
   stop).
2. `phone_port.py:757` builds `why` without `('' if uel_cached else self.uel_why)`
   (`pipeline.py:552` has it), so the legacy route contributes nothing to the "this needs the game's
   own code" decision — and to the build-mismatch guard just below it, which is exactly what protects
   the LZ5 decoder (it runs the game's own code and needs the profile's patches for the right build).
3. `phone_port.py:758` has `for k in ('ue_legacy',) + ...` — `ue_legacy` unconditionally
   (`pipeline.py:561` has `(() if self.uel_why else ('ue_legacy',))`). Even with the TypeError fixed,
   the phone port would answer "needs a step that boots the game in the Mac host" for a game it can
   decode on the device, and stop.

Behind that, the phone port is missing the two pieces of the device path itself:
4. `phone_port.shaders()` (941) has no `if uel_why: self.device_ue_legacy()` — only the
   `ue_why → device_ue` call. `pipeline.py:963` has both. Without it nothing decodes the LZ5 files, and
   the split's `ue_legacy_decoded` finds no `.dec` file and falls back to `pk.read(..., decode=None)`
   on LZ5 files.
5. `device_ue_legacy` (inherited from `pipeline.py:770`) sends each LZ5 job through
   `self.device_oodle_job(...)` (`pipeline.py:806`) directly. On the phone there is no adb at all
   (`toolchain._adb_host_unsupported`: Google ships platform-tools x86-64 only, so `require()` returns
   `'adb': None`), and `Adb(None)` raises `AdbError(NO_ADB)`. The phone has to reach its own
   `oodle_job` dispatcher (`phone_port.py:361`), which runs `local_oodle_job` in-process; `device_ue`
   and `device_oodle` already do exactly that (`phone_port.py:888`, `:823`). `Port` has no
   `oodle_job` at all, so `device_ue_legacy` is the only caller left on the adb-only method.

Proposed fix: bring the phone copy back in step with the base copy in those five places. Everything
the path needs is already there and already compiled into the Android host: `hle_oodle.c` carries
`ue_group_job` ("DMOG"), `build.py:166` compiles every `host/*.c` into `dmhost`, and the split's
`ue_legacy_decoded` (`shader_split.py:1543`) already resolves `<version dir>/ue_legacy/*.dec` and
`<build>/aoc_ue_legacy/*.dec` — including the DLC's own `PresentItem_0N.pak`, which `uel_roots()`
covers and a `versions` loop would miss.

Evidence:
- `[16:15:16] [RED] the profile asks for Mesa's Turnip driver (vulkan_driver turnip), and none was
  found: the device's own driver is used` — a warning, not the stop: the build ran another 64 s and
  four stages past it.
- `[16:16:15] DLC index 21 ... [16:16:16] DLC index 25: [DLC][...][Vests of Success Set][v0].nsp` — the
  DLC stage finished; `work/01006C300E9F0000_build/aoc/{21..25}/` each hold `Content`,
  `PresentItem_0N.uplugin`, and `logs/aoc_25.log` ends `2 files 0.2 MB ... newly written` (clean).
- `[16:16:16] app: DRAGON QUEST XI S ... 1.0.4 (org.nx2a.dragonquestxide)` then
  `[16:16:20] [RED] porter stopped on an error it does not expect`.
- `work/01006C300E9F0000_build/logs/crash.log` and the build log tail:
  `phone_port.py:520 self.check_graphics()` → `phone_port.py:753 uel_cached = self.uel_why and
  all(self.uel_stamp_ok(v) for v in self.versions)` → `TypeError: Port.uel_stamp_ok() missing 1
  required positional argument: 'dst'`.
- `pipeline.py:546` vs `phone_port.py:753`, `pipeline.py:552` vs `phone_port.py:757`,
  `pipeline.py:561` vs `phone_port.py:758`, `pipeline.py:963` vs `phone_port.py:941`,
  `pipeline.py:806` vs `phone_port.py:361`.
- `profiles/01006C300E9F0000/game.tsv:56 ue_legacy_decode device`; a live
  `profile_guess.build_sources()` over the still-extracted `extract/v262144` returns
  `ue_legacy True` ("4 legacy Unreal pak(s)"), `ue_decode False`, `oodle_packs False`,
  `graphics nvn`.
- Storage is not a factor: the build folder's volume has 155 GB free of 450 GB.

Plan:
- [x] 1. `porter/phone_port.py:753`: call the stamp check with its real signature and cover the same
      trees as the base — `uel_cached = self.uel_why and all(self.uel_stamp_ok(rom, dst) for _, rom,
      dst in self.uel_roots())` — verify: a new build passes `check_graphics` with no `TypeError`, and
      `builds.py --last` no longer records the `check_graphics` traceback
- [x] 2. `porter/phone_port.py:757`: add the legacy route to the decision —
      `why = self.oodle_why or ('' if ue_cached else self.ue_why) or ('' if uel_cached else
      self.uel_why)`, matching `pipeline.py:552` — verify: on the same run `self.uel_why` is what the
      16:15:16 copy of the profile's `ue_legacy_decode device` produces, and a build whose `lost` is
      non-empty stops with the "not the build the profile registers" message instead of booting the
      game's own decoder
- [x] 3. `porter/phone_port.py:758`: `for k in (() if self.uel_why else ('ue_legacy',)) + ...` so a
      profile that opted in is not sent to the Mac host — verify: the run no longer stops with "needs a
      step that boots the game in the Mac host (4 legacy Unreal pak(s) ...)"
- [x] 4. `porter/phone_port.py` in `shaders()` before the `ue_why` line: add
      `if getattr(self, 'uel_why', ''): self.device_ue_legacy()`, matching `pipeline.py:963` — verify:
      the log shows the `UE legacy decode` stage with `<pak>: N LZ5 files decoded ... , M can hold
      shaders` per pak, and `extract/v262144/ue_legacy/` plus `<build>/aoc_ue_legacy/` hold `.dec`
      files carrying a `stamp`
- [x] 5. `porter/pipeline.py`: give `Port` the dispatcher (`def oodle_job(self, job, out, bnsh=False):
      return self.device_oodle_job(job, out, bnsh)`, next to `device_oodle_job`) and change
      `device_ue_legacy`'s `self.device_oodle_job(job, jout)` (line 806) to `self.oodle_job(job,
      jout)` — verify: the LZ5 jobs run through `local_oodle_job` on the phone (`dmhost` built at
      `<build>/host`, no `adb not found` in the log), and a desktop port still reaches
      `device_oodle_job` unchanged
- [x] 6. Full re-run to the end: the run passes `shader split` with a non-zero shader count from the
      legacy paks and reaches the `Vulkan shaders` stage — verify: the split's own log names the four
      `.pak` files and the DLC `PresentItem_0N.pak`, the count is not 0, and the run stops (if at all)
      past the graphics check
- [x] 7. Put a Turnip `libvulkan_freedreno.so` in place (`porter config turnip <path>`) before the run
      is judged on speed — verify: the profile-copy line loses its `[RED]`, and `DM_VK_X_FENCES` /
      `TU_DEBUG=sysmem` take effect in the run log

changed: porter/phone_port.py (4 places), porter/pipeline.py (dispatcher + one call site); the
originals are in `orig/porter/`, the changed files in `files/porter/`, both listed in `fix.md`.

Verification (2026-12-01 16:46, full re-run of the port, rc 0, 17 min):
- `check_graphics` passed: the run reaches `app: DRAGON QUEST XI S ... 1.0.4 (org.nx2a.dragonquestxide)` and
  stage 4 rewrite with no `TypeError` and no "needs a step that boots the game in the Mac host". The
  app's own build history (`builds.py`) has no new row because this run was started from the command
  line, not from the app; the run log is `$TMPDIR/dqxi_fixrun.log` (the entry point is the app's own,
  `python3 -m porter.phone_cli port ... --experimental --jobs 8`).
- stage 5/9 `UE legacy decode` (2:52): `263,061 LZ5 files decoded on the device, 2,081 can hold
  shaders` — `pakchunk0-Switch.pak` 146,944 files / 1,094 shader holders, `pakchunk1-Switch.pak`
  116,102 / 987, `pakchunk0-Switch_0_P.pak` 1 / 0, `pakchunk1-Switch_0_P.pak` 4 / 0, and the five DLC
  `PresentItem_00..04.pak` 2 each. `extract/v262144/ue_legacy/stamp` and `aoc_ue_legacy/stamp` are
  written, the `.dec` files sit beside them.
- the jobs ran in process: `logs/android_oodle_job.log` ends `DM_OODLE_JOB: ... decoded with the
  game's LZ5_decompress_safe`, the host as a tool is `<build>/android/host/dmhost`, and the word `adb`
  does not appear in the run log at all (item 5: the dispatcher reaches `local_oodle_job`).
- stage 6/9 `shader split` (0:26): `38,892 shaders`, non-zero and taken from the legacy paks; stage 7/9
  `Vulkan shaders` (4:08) `38,984 of 38,984 shaders, 292 MB`.
- stage 9/9 `data pack` (0:01): 49 files, 0.4 GB → `files/ports/DragonQuestXIS-data`, DLC 21-25,
  `v262144` / 1.0.4. Nothing stopped past the graphics check.
- item 7: the Turnip line lost its `[RED]` ("the profile asks for Mesa's Turnip driver ...: ... is
  packed") and `env.txt` carries `DM_VK_X_FENCES=1`, `TU_DEBUG=sysmem`, `DM_VK_DRIVER=libvulkan_freedreno.so`
  with the driver in the pack's `drivers/`. Speed is still unjudged: this is not a launch.

## Runtime problems
None yet — the port has never produced an APK.

## Upstream search
- 2026-12-01 searched the offline knowledge base (`memory_search.py`; `--corpus case`, `--corpus
  issue`, `--corpus pr`, `--corpus doc`; keywords: "extract DLC stage fails", "build failure", "LZ5
  device decode", "ue_legacy"): no case for this title; `build-failures.md` lists `DLC` as an
  extraction stage only, and `shader-split.md:59` names the legacy LZ5 route (upstream `#76`), which
  this fork has. Nothing in the corpora covers the phone port's own copy of `check_graphics`.
- 2026-12-01 searched GitHub (`tools/upstream_pr.py`, `--include-issues`; queries "ue_legacy LZ5
  device decode phone port", "uel_stamp_ok check_graphics"): nothing. The two hits for the game are
  unrelated to this stop — `seedds/nxnative#626` (iPad frame-buffering freeze, closed) and
  `seedds/nxnative#628` (Japanese version, title ID `010054A0085CA000`).

## Timeline
- 2026-12-01 16:15 build `6fc36601-20cd-43d0-a06e-85cbab996276` starts, decompress + extract +
  extract DLC succeed
- 2026-12-01 16:16:20 the run dies in `check_graphics` with a `TypeError` on `uel_stamp_ok`
- 2026-12-01 (this session) case opened; the app's stage label `extract DLC` checked against the log
  and found to be the last entered stage, not the failure
- 2026-12-01 (this session) the phone copy of `check_graphics` compared with the base copy: five
  divergences, all on the DRAGON QUEST XI S LZ5 route, which only this profile opts into
- 2026-12-01 (this session) `ue_legacy` re-measured live on the extracted RomFS (True, 4 paks);
  `hle_oodle.c` DMOG, `build.py`'s host source glob and the split's `ue_legacy_decoded` confirmed
  present, so the decode path exists and only the phone port's missing wiring is left
- 2026-12-01 (this session) plan written, status pending approval
- 2026-12-01 16:26 fix phase (player confirmed the plan): originals of `porter/phone_port.py` and
  `porter/pipeline.py` kept in `orig/porter/`, the five code changes applied, both files compile
  (`py_compile`). Turnip set to `drivers/710_720_722_v4.6-sw/libvulkan_freedreno.so` (the device is an
  Adreno 730; Turnip_Gen8_V39 is A8xx only, so the a7xx build is the one that matches).
- 2026-12-01 16:30 re-run started (`porter.phone_cli port`, `--experimental --jobs 8`, keys from
  `Download/互传/23.5.0密钥/prod.keys`, out `files/ports`). items 1-3 verified: the run passes
  `check_graphics` with no `TypeError` and no "needs a step that boots the game in the Mac host", and
  item 7: the Turnip line lost its `[RED]` ("is packed"). Stage 4/8 rewrite running.
- 2026-12-01 16:42 items 4-6 verified on the re-run: stage 5/9 `UE legacy decode` (2:52) decoded
  263,061 LZ5 files through the in-process decoder, 2,081 of them can hold shaders, per pak
  (`pakchunk0-Switch.pak` 146,944, `pakchunk1-Switch.pak` 116,102, the five DLC `PresentItem_0N.pak`);
  `extract/v262144/ue_legacy/stamp` and `aoc_ue_legacy/stamp` plus the `.dec` files are there;
  `host/dmhost` is `<build>/android/host/dmhost` and `logs/android_oodle_job.log` shows
  `DM_OODLE_JOB: ... decoded with the game's LZ5_decompress_safe`, no adb anywhere in the log
  (item 5). Stage 6/9 `shader split` (0:26) passed with 38,892 shaders from the legacy paks and the
  run reached stage 7/9 `Vulkan shaders`, translating 38,984 shaders.
- 2026-12-01 16:46 the re-run finished rc 0 in 17 min: `shader split` 38,892 shaders, `Vulkan shaders`
  38,984 of 38,984 (292 MB), `data pack` 49 files 0.4 GB at `files/ports/DragonQuestXIS-data` (DLC
  21-25). Case closes as fixed, stage 1 ticked; the next step is the player's first launch.

## Case index row
{"number": "case-01006C300E9F0000-phone-uelegacy-wiring", "title": "fix(porter): the phone port's check_graphics and shaders() get the ue_legacy decode wiring", "symptom": "build", "game": "DRAGON QUEST XI S: Echoes of an Elusive Age – Definitive Edition", "ids": "01006C300E9F0000", "files": ["porter/phone_port.py", "porter/pipeline.py"], "summary": "The phone port's own copy of check_graphics called uel_stamp_ok without its dst, ignored uel_why in the decision and its stop list, and shaders() never called device_ue_legacy while device_ue_legacy used the adb-only job method; brought onto the base copy's signature, decision, stop list and a shared oodle_job dispatcher, so the LZ5 paks decode in-process and a 17-minute re-run reached the data pack."}
- 2026-12-01 16:51-16:54 first launch by the player: runs, no crash, 4,200 frames / 184.6 s, ends on
  the app's pause; frame work p50 ~30 ms. stage 2 ticked, stage 3 opened with those numbers as its
  baseline
