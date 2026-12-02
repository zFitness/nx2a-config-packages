# 闇影詩章‧霸者之戰 (Shadowverse: Champion's Battle) (01004BE012954000) case file

## Current state
**2026-11-26 12:25 - the shader bundle now carries the 80 shaders it was missing (39,360 -> 39,440 entries), the pack is repacked and the
four diagnostic rows are out of `env.txt`. Nothing is left to build; the next launch is the measurement.**
The repack of 12:22-12:25 translated `39,440 of 39,440 shaders, 147 MB` with `failed: {}`; the bundle at
`ports/01004BE012954000-data/shaders.dmsv` holds 39,440 entries and **all 80 capture keys are in it** (checked against the
bundle's own entry table, not against the log). `env.txt` is byte-identical to the pristine copy (591 B, md5 `9424327b...`,
zero diagnostic rows). DLC untouched: `aoc/` holds 10 folders with the same 11 files, `nx2a-data.json` still declares ten,
its `parts.aoc.key` is unchanged (`3997ad43...`), the manifest is 47 files / 305,775,295 B (was 305,665,418; +109,877 = the
80 shaders), `profile_h` and `player_api_revision` unchanged, and the host relinked byte-identically (`d8f6eab1...`), so the
bcat fix of 11:12 is still the installed runtime. What the player does: launch the game once - that run's log is the proof
(the tell is `shader ... is not in the bundle` absent and the `skipped (no program` counters not climbing).

**2026-11-26 12:20 - quality pass over the 33-minute run: no crash, and the gameplay is healthy, with three things the player can notice.**
The 11:30 `CRASH sig=4` did **not** reproduce: the digest of this run (`log.digest.txt`, 6,913 lines - every non-svc
line of the 4.0 GB `log.prev.txt`, corrected on 12:25; not of the 369 MB `log.txt`, whose own non-svc extraction is in the
case folder as `logs-2026-11-26-repack/log.txt.non-svc.txt`) holds no `CRASH`, no `Fatal signal`, no `Break#`, and no
`the signal goes on to the system's handler` marker, so the tombstone switch never fired because the crash itself never
happened. The run rendered 53,400 frames from 468.87 s to 2444.15 s (33 min) at the game's own 30 fps cap (frame time
p50 33.21-33.39 ms in every one of the 178 samples between 479 s and 2264 s), wrote save data 38 times, played a 28 s
H.264+AAC cutscene, and ended in `[hold] the game is held: the app is in the background` - a clean stop, not a fault.
What is worth knowing: (1) **80 shaders the bundle does not contain (the game supplies them at run time) are missing**, so their draws were
skipped (581,006 no-program skips, 4.4% of 13,339,114 draws; the 80 captures are already in `captured_shaders/`) - this
is the known "port once more with the captures" case and is the one action proposed; (2) the **last ~150 s run at
24.2 fps** instead of 30 (p50 34.1-36.2, p95 53-55 ms) while the host replay is 1.6-2.0 ms and the GPU 2.7-3.5 ms -
inside the guest or its wait, not reproduced twice, no action yet; (3) **595 Vulkan memory pools dropped at 25-113 ms
of host time each** (mean 52 ms), which is the recurring micro-stutter, plus 48 `[alias] stale read` events and one
`the surface offers no format 0` notice - all cosmetic. Audio clean (362,000 callbacks, 0 underruns except one silent
pre-start block), no fs errors, no OOM, footprint 1,401-1,879 MiB and **not** climbing. See the newest Runtime problems
entry.

**2026-11-26 11:47 - the tombstone measurement is armed; one launch by the player is the next step.** The pack's
`env.txt` now ends with `DM_CRASH_TOMBSTONE=1` and `DM_THR=1` (see the newest entry under Runtime problems); nothing else
in the pack, the runtime or the profile changed.

**2026-11-26 11:30 - the boot is fixed and the game now plays; it dies 27 s in, in host code, with a smashed frame.**
The run in `log.txt` passes every gate the earlier rounds fought over (`>>> nnMain` 800.662 s, audio out and start
805.30 s, `aoc: reporting 10 add-on contents` 805.613 s, `fs mount save` 805.682 s, `bcat: delivery cache empty (no
entries)` 805.824 s) and then renders a real scene - 819+ frames at 30 fps pacing, 19 draws and ~6 passes a frame,
11 186 draws / 3 623 passes / 315 pipelines, presents shown 599 of 600, footprint 1.75 GB, 35 worker threads, Wwise
audio with 4 000 callbacks and 0 underruns. At 832.135 s, 60-200 ms after a scene-transition burst (three
`a long submission: part 1 sent early` and 128 MB of new Vulkan memory pools), it dies on the host side:
`CRASH sig=4 pc=libc.so+0xbb7d8(pthread_mutex_unlock+0x134) lr=0x7fbc00bbe1 fp=0x318f00000000`. The guest main thread
was healthy in a text-decoding loop when the dump was taken (pc `main+0x2abd070`), so this is **not** the old guest
abort: it is a separate, host-side bug, and the two applied fixes (AOC packer, bcat hook) are verified and stay. What
is missing is the caller behind the bad branch; the one measurement that names it is `DM_CRASH_TOMBSTONE=1` in the
pack's `env.txt`, and it needs one player launch. See the newest Runtime problems entry.

**2026-11-26 11:25 - the HLE-call measurement is armed in the pack, and the 11:14 run is still alive.**
Two rows were appended to the pack's `env.txt` (`DM_IMPORTS=1` and
`DM_HLECOUNT=/data/user/0/com.nx.android/files/ports/01004BE012954000-data/hlecount-exit.tsv`), the old file
kept byte-identical at `orig/env.txt.before-hlecount`. The readings are taken through the pack's own ctl
channel: the line `hlecount <file>` in `/data/user/0/com.nx.android/files/ctl-01004BE012954000.txt`, twice,
10 s apart, each dump written into the pack folder. No engine and no host code was touched. Meanwhile the
11:14 run was measured live (ctl `threads`, 1112.916 s, 20400 frames): its **main thread is parked on a
guest condvar of its own frame loop** (`backtrace: sdk+0xccce8 main+0x25b30b8`, wait #41593, CPU 8.75 s),
every worker at CPU 0.00 s - so no host handler is blocking it, and the `hlecount` diff will show the HLE
fingerprint of that empty loop, not a waiting call. See the newest Runtime problems entry.

**2026-11-26 11:18 - the 11:14 run never reaches the bcat call at all.** It presents one draw and one
pass per frame for 8700+ frames (8400 draws / 8400 passes at 30 fps), never opens audio, never
enumerates the add-on contents, never mounts the save, and stays alive on a black screen (the player
left it there; no `process_exit` after 11:13:00). The run **before** it (11:12:48-11:13:00) did not stop
in bcat either: it faulted 2.4 s after `nnMain` with `CRASH sig=11 addr=0x68 pc=main+0x1779d74`. So two
post-rebuild runs fail in two different places, both **earlier** than the 10:56 pair, and the bcat hook is
inert and unreached (measured, see the newest Runtime problems entry). The next measurement is a
baseline relaunch plus `DM_IMPORTS`/`hlecount`, no code change.

**2026-11-26 11:12 - the fix is in the installed runtime, waiting for one verification run.** The host now
answers `nn::bcat::EnumerateDeliveryCacheDirectory` itself (empty directory, count 0), so the sdk code
that aborted the guest is never entered. `nxnative/dm/host/hle_offline.c` is changed, the runtime was
rebuilt with the player's NDK and installed to `runtimes/01004be012954000/libdmplay.so`
(md5 `d8f6eab1...`, 2313336 bytes, 929 `swforce` takeovers where the old one had 928), and the pack's
`env.txt` is back to the normal six rows (the probe rows are gone). What is missing is the measurement:
only a launch by the player can show whether the boot now gets past the save mount into the title
screen. See the newest Runtime problems entry.

The port builds and installs, and since the packer fix of 10:43 the pack serves all ten add-on
contents its manifest declares (`aoc: reporting 10 add-on contents {201..205,601..605}` in both runs
of 10:56). **The game still kills itself, at the same instruction and with the same backtrace.**
Both fresh foreground runs boot normally - window, 63 frames, audio out (45.639 s), add-on content
list (45.808 s), save mount (45.872 s) - and then abort 123 ms later: `Break#1 reason=0 Result=0` at
45.995 s (`log.txt`) and at 226.759 s (`log.prev.txt`). On the phone this reads as "the game runs for
about a minute, then quits by itself".

So the **add-on content count is measured and refuted** as the trigger (the fix is still worth
keeping: it repaired a real pack defect - the packer was losing DLC folders that carry no files).
The new diagnosis of 11:05 below is where the crash now stands: the abort happens **inside nnSdk
9.3.1**, entered through one imported call the game makes at `main+0x32283dc`, right after the save
mounts. What is missing is the name of that imported entry point. The one measurement that names
it is a probe launch, and since 11:20 that measurement is **armed**: four lines are appended to the
pack's `env.txt` (`DM_PROBE=main:32283d0`, `DM_PROBE_ALL=1`, `DM_FS=1`, `DM_DBG=1`; the old file is kept
at `orig/env.txt`). It needs one foreground launch by the player and produces `[dm] PROBE main+0x32283d0`
blocks in `log.txt` - see the 11:20 entry for what those lines say. The black-screen entry further down is superseded: the foreground runs get past
the stage it stalled at (see its own note).

**2026-11-26 11:08 - the aborting call is named: `nn::bcat::EnumerateDeliveryCacheDirectory`.**
The probe run of 11:05 answered it (see the newest entry under Runtime problems): the pump at
`main+0x32281d0` is the game's bcat delivery-cache scan, its first import call is main's import slot
538 = `nn::bcat::EnumerateDeliveryCacheDirectory(int*, DirectoryName*, int)`, and the host has no
handler for it (only `Initialize`, `MountDeliveryCacheStorage` and `UnmountDeliveryCacheStorage` are
hooked), so the sdk's own implementation ran and aborted because the host's `Mount` stub never
created the delivery-cache storage it requires. A plan is waiting for the player's approval.

**2026-11-26 10:43 - the AOC fix is applied and the data pack is rebuilt with it.** The pack now
carries all ten add-on content folders (`aoc/201-205`, `aoc/601-605`), so the host will log
`aoc: reporting 10 add-on contents` instead of 7. The crash itself is **not yet verified**: the fix
can only be confirmed by a run, and the app's shell has no way to launch the game (`/system/bin/am`
needs the shell uid: `cmd: inaccessible or not found`). The player's next launch is that run. If the
game boots past the point where it used to panic, the AOC table was the trigger and this case is
closed; if it panics again at `main+0x32283e0`, the AOC table is refuted and the next measurement is
`DM_PROBE` around that address (see the entry below).

`log_triage.py` reports "no crash signature in either log". That is a false negative of the tool, not
a clean log: its CRASH regexes look for `CRASH`, `SIGSEGV`, `backtrace`, `fatal`, `assert`, and the
host's own markers for this death are `Break#N reason=` and `bt:`, which none of them match. The
last two lines of both logs are the crash report.

## Build problems
None. `builds.py` shows the data pack built ok (375 s, `54188258-8f4f-4d98-b9b7-2a2e9292289c`), and
`port_exit.txt` says `port: exit code 0`. This is a runtime case.

The build log does carry one warning that matters below:
`[RED] no heap check: it boots the game in the Mac host; the provisional profile keeps its guessed
heap keys` - this game has no hand-checked profile, only the one `profile_guess.py` wrote from the
survey ("Provisional game profile ... not checked by hand").

## Runtime problems
### 2026-11-26 12:25 Fix phase: the 80 captures are compiled into the bundle, and the four diagnostic env rows are gone (status: open - the work is applied and verified by inspection; the skipped draws themselves can only be shown gone by one launch, so this is not marked "fixed")

The player confirmed ("确认修复") the one action of the 12:20 pass. Two jobs, no code change in either.

**A. The captures are in the bundle.** The translator's input is the build folder's own capture folder,
`$NX2A_WORK/01004BE012954000_build/android/captured_shaders/*.bin` - `pipeline.shaders()` puts `('files', sorted(cap.glob('*.bin')))`
into the stage's input key, so the folder is read on every port and **no flag is needed**. The flag that normally fills it is
`--install` (its `pull_captures()` adb-pulls the device's `captured_shaders/` into that folder); adb is not reachable from this
uid, so the 80 files were copied across from the pack's `captured_shaders/` - the same bytes, and all 80 names were checked
against the 80 `is not in the bundle` hashes of the 33-minute log first (exactly equal sets, none extra, none missing).

Repack: `NX2A_RUNTIMES=... python3 -m porter port <the .xci> -o <the pack> -k <prod.keys> -l zh-Hans --experimental
--vulkan-driver .../DD-Turnip_v0.8.0/libvulkan_freedreno.so --progress lines` - the same invocation as the 10:43 build, so
the pack is reproducible. It ran 12:22:30-12:25:00 (2 min 30 s): extract, DLC and rewrite reused, shader split 12 s
(39,356 objects - unchanged, the captures are not in the game's files), **Vulkan shaders 2 min 12 s translating 39,440**,
host relinked (compiled 204 sources, 0 failed, byte-identical md5), data pack 0:00.

Evidence, all read back after the fact rather than assumed:
- `shaders.dmsv`: **39,440 entries** (was 39,360), 154,541,352 B (was 154,431,475; +109,877), version 2; `dmsv.Bundle`
  entry table intersected with the 80 capture names gives **80 of 80 present, none missing**.
- the translator's report (`<build>/android/shaders.dmsv.report.json`): `expected 39,440, failed 0`, and the 80 capture keys
  are 80 of those 39,440 expected - so `check_bundle()`'s inventory check passed in full (it fails the port otherwise).
- `android_shaders.log`: `39440 of 39440 shaders ... failed: {}` - no capture was rejected as truncated, mis-hashed or of an
  unknown stage.
- the pack's file list (`logs-2026-11-26-repack/pack-before.txt` vs `pack-after.txt`): 133 -> 50 files, and the only
  differences are the 80 `captured_shaders/*.bin` leaving (now compiled in), `log.digest.txt` (preserved in the case folder),
  the two runtime caches `vk_pipelines.bin` / `vk_pipeline_cache.bin` (the game regenerates them), `env.txt` and
  `shaders.dmsv`. `mods/` (19 files), `aoc/` (10 folders, 11 files, 202/203/204 empty by design), `profile/` (8 files),
  `overlay/`, `drivers/` (md5 `61226f2c...`, unchanged), `icon.png`, `nintendo_ext.ttf`, `languages.txt`, `drivers.txt` and
  `settings.txt` are all unchanged.
- `nx2a-data.json`: 47 files, 305,775,295 B, `dlc` 201..205 + 601..605 (ten), `parts.aoc.key` `3997ad43...` (identical to
  the previous manifest, i.e. the DLC seed content did not change), `profile_h` `b8e0233c...` and `player_api_revision` 8
  unchanged; the runtime's `build.json` is the same three fields, and `libdmplay.so` is byte-identical (`d8f6eab1...`), so the
  host's bcat fix stays installed.

**B. The four diagnostic rows are out.** The repack writes its own `env.txt` (`datapack.build()` starts from the profile's
rows), so `DM_IMPORTS`, `DM_HLECOUNT`, `DM_CRASH_TOMBSTONE` and `DM_THR` are gone by construction - the rebuilt file had six
rows. One row differed from the pristine copy: the pack writes `DM_VK_DRIVER=libvulkan_freedreno.so` (a bare name the host
resolves beside the runtime) while the pristine file carries the player's page-chosen driver as an absolute path
(`.../drivers/Turnip_Gen8_V39/libvulkan_freedreno.so`, the driver every run of this case has used). To keep the launch
environment identical to the 33-minute run, the pristine `orig/env.txt` was copied over the rebuilt one: `env.txt` is now
**591 B, md5 `9424327b...`, byte-identical to the pristine copy, 0 diagnostic rows**. The player's `settings.txt`
(rumble/docked and their own on-screen button layout, 416 B) was also restored after the repack, because the pack build only
writes that file for `--touch` and would otherwise have left the player's own layout out.

**Evidence preserved before anything regenerated.** `logs-2026-11-26-repack/`: `log.digest.txt` (964,206 B), which is in fact
the non-svc extraction of the **4.0 GB `log.prev.txt`** (md5 `5328df26...`, re-derived byte-identically), `log.txt.non-svc.txt`
(the 369 MB `log.txt`, 2,745 lines / 362,473 B), the raw svc-line count of the giant log (47,106,825), `env.txt` and
`settings.txt` as they were, and the pack file lists before and after. Then both giant logs were deleted: **24 G free**
(was 20 G), no 4 GB file left anywhere. Neither log held a `CRASH`, `Fatal signal` or `Break#` line.

**What did not go to plan / what is still open.** (1) The 12:20 pass called `log.digest.txt` "the digest of `log.txt`"; it is
the digest of `log.prev.txt` - the 33-minute run is the huge log, and the newer 369 MB `log.txt` is a later, shorter run with
32 missing-shader lines that are a subset of the same 80. The findings stand (all 80 hashes agree), only the file name was
wrong, and both logs now have their non-svc extraction in the case folder. (2) The skipped-draw count cannot be shown to have
gone to zero by inspection: `581,006 of 13,339,114 draws` was the last reading, and the proof is the next run's log - the
check is 0 lines of `[vk] [RED] shader <hash> is not in the bundle` (any new hash means new captures to fold in the same way)
and the `skipped (no program ...)` counter flat. (3) The first launch may recompile pipelines: the pack's `vk_pipelines.bin`
and `vk_pipeline_cache.bin` are runtime caches the repack removed, and they refill as the game draws. (4) The 11:30
`CRASH sig=4` is still unexplained - its two switches were removed with the others, so if it returns it must be re-armed.

### 2026-11-26 12:20 Quality pass over the 33-minute run: no crash, gameplay healthy; 80 missing shaders and a 24 fps tail are the only things a player would notice (status: open - approved by the player ("确认修复") and executed at 12:25, see the entry above; findings 2-11 needed no action and none was taken)

Read-only review of the run in the pack's `log.txt` (369,053,943 B, 12:14) through `log.digest.txt` (964,206 B, 6,913
lines, every line that is not an svc trace; the giant `DM_IMPORTS=1` svc noise was deliberately not opened). Nothing was
changed: no code, no pack file, no profile, no runtime.

**The run itself.** Guest start 466.1 s, first scene 489 s, audio out 805.30 s, add-on contents 805.61 s, save mount
805.68 s, last presented frame 53,400 at 2439.927 s, stop `[hold] the game is held: the app is in the background`
2444.147 s (+ `audio suspended`, `[nvn] graphics suspended: in-flight GPU work drained`). **No `CRASH`, no `Fatal
signal`, no `Break#`, no `sig=`, no `the signal goes on to the system's handler (DM_CRASH_TOMBSTONE)` line anywhere in
the digest** - the 11:30 crash did not reproduce on this run (grep hits for "crash" are three boot-time `force
nn::oe::EnableCrashReport` / `nn::diag::AbortObserver` config lines). Note the honest gap: `DM_THR=1` and
`DM_CRASH_TOMBSTONE=1` therefore have **no reading** from this run; the 11:30 `CRASH sig=4` is still unexplained.

Findings, ranked by what the player would actually notice:

**1. 80 shaders are not in the bundle, so their draws were skipped - visible as missing effects/materials.**
`[vk] [RED] shader <hash> is not in the bundle: saved to .../captured_shaders/<hash>.bin, the next port translates it`
appears **80 times**, in clusters: 490 s (9), 491 s (16), 539 s (2), 560 s (3), 693 s (9), 785-789 s (18), 831 s (5),
1009 s (1), 1047 s (1), 2241 s (1), 2358-2371 s (15). `captured_shaders/` holds exactly **80** `.bin` files - the
capture side is complete, only the translation is missing. The cost is measured: `skipped (no program ...)` went from
386,659 at 2,093 s to 571,269 at 2,349 s (**+184,610 skips in 256 s**, peak **3,221 skipped draws/s** in the window
ending 2,254.236 s) and stands at **581,006 of 13,339,114 draws (4.4%)** at the end; the one
`[vk] [RED] draw with a program whose shaders are not in the bundle: skipped` line is the logged instance of that skip.
This is the documented shape of the case (`shader-split.md` "Shaders are missing at run time", `device-findings.md`
"capture them, then port again with `--install`"): a game that builds shaders at run time is black or partly empty on
the first port and complete on the second. **Action now, one re-port**: (re)build the pack with the captures
translated (`porter port ... --install`, i.e. the app's build page again on the same folder); no code change. Cosmetic
until then - nothing crashes; the affected materials simply do not draw.

**2. The last ~150 s run at 24.2 fps instead of 30 - a real but unexplained slowdown.** Every 300-frame window from
479 s to 2,264 s took 10.0 s (30.0 fps, p50 33.2 ms). Then: window ending 2,288.010 s p50 35.66 / p95 53.14, 2,337.584 s
p50 36.16 / p95 54.53, 2,385.367 s p50 33.19 / p95 54.34, 2,427.476 s p50 34.05 / p95 54.42, final window **24.1 fps**
(300 frames in 12.5 s). The host side is *not* the bottleneck: replay 1.63-1.97 ms a frame, GPU busy 2.80-3.53 ms, queue
submit 0.04 ms, `[perf] adaptive frame rate: 60 fps ... late on screen 0 of 64`. The guest's own frame work rose from
p50 33.18 ms to p50 **43.29** ms (p95 53.77), and its call count *fell* (107 functions / 7,243 calls at 17,400 to 84 /
2,364 at 53,400), i.e. more time for less submitted work - the guest misses its 4-vsync slot and slips to 5
(~41.6 ms). Most consistent with the sustained session costing the guest CPU (governor/thermal), which this log cannot
prove: no per-thread CPU was sampled and `thermal -1` means the host got no thermal reading. **No action yet** - it needs a second run of the same screen to tell a scene-specific cost from a session-length one.

**3. 595 Vulkan memory pools dropped mid-frame at 25-113 ms each - the recurring micro-stutter.**
`[vk] memory pools in the last N s: ... 1 dropped (16.0 MB, 25.4 ms)`, `2 dropped (32.0 MB, 56.4 ms)`; 595 pools over 71
of the 74 sample lines, **mean drop cost 52.4 ms, max 112.9 ms** (t=563.091 s, 37 pools / 96.7 ms; 2,140.211 s, 76 /
92.3 ms; 2,281.867 s, 2 / 66.0 ms). These are the bulk of the 528 `[longframe]` entries (p50 67.4, p90 103.2, p99 297.9
ms) that are *not* holds. Cosmetic: about one stuttered frame every few seconds in the heavier scenes, no image loss.
If it ever grates, the pool-kept-buffer/slab policy is the knob (slabs held at 70.9 MB, 8-10 buffers kept all run).

**4. 48 `[vk] [alias] stale read` events - a sampled image that is rendered over later.** Clusters at 856.4, 1217.1,
1335.5, 1430.2, 1444.7, 1482.2, 1541.2, 1585.8, 1697.4, 2138.8-2139.6, 2241.5, 2267.1, 2290.6, 2357.8 (8 in one burst).
The content is a reduction chain (`128x2 fmt 0x29`, `40x22`/`20x11 fmt 0x3f` - an exposure/bloom downscale) whose
memory a `1280x720 fmt 0x35` target covers later (2,357.761 s: `+11858944..+15791104` over eight `128x2` slices). The
host resolves the overlap in the safe direction, so this is cosmetic **unless** a picture ever looks one frame stale in
those passes; it is a hazard the engine side owns, not a game-specific bug.

**5. One `[RED] [vk] the surface offers no format 0 for the window texture: its picture is lighter`** at 468.879 s. The
window surface has no matching format, so the host falls back at present; colours may be marginally lighter than the
Switch. Cosmetic, one line, no action.

**6. `oe::SetPerformanceConfiguration mode=0 cfg=0x20004 / 0x20003 (ignored)`** 10 times (1,217-2,241 s): the game asks
for its docked/boost performance modes and the host does not honour them. Harmless here - the GPU sat at 2.7-10 ms of a
33.3 ms budget - but it is why the host cannot be told to boost when the tail in finding 2 appears.

**7. Audio: clean.** Out #0 opened 805.30 s, **362,000 device callbacks** at 240 frames each, and every 2,000-callback
block reports `0 underruns, 0.0 ms zero-padded` except one: 1,567.954 s on stream **#1**, `5 underruns, 25.0 ms
zero-padded (all before the game's first sound: silence, not a gap)`. Stream #1 is the movie's renderer (opened
1,557.973 s for the cutscene, 48 kHz / 240 samples / CPU-manual, render mean 0.02 ms max 1.41 ms against a 5 ms budget,
465 catch-up renders) - inaudible by construction. No sample-rate complaints, no dropped callbacks.

**8. The movie/audio path works - new evidence for this case.** 1,557.970 -> 1,585.702 s: H.264 1600x900 through
`c2.qti.avc.decoder` (profile 100) plus AAC 2 ch 48 kHz through `c2.android.aac.decoder`, 37 decode/acquire/release
cycles, closed cleanly at 1,585.696 s. First run of this case that proves video playback.

**9. Clean on every other axis.** presents shown **53,399 of 53,400**, `no image 0, never drawn 0`; pipelines 608 ->
**795** (normal growth, no compile stall in any `[longframe]`: `new pipelines 0 + shader libraries 0, 0.0 ms`);
`[vk] images:` 470-567 live / 297-345 MB of textures, 1,955 evicted (normal rotation, no climb); `packaged textures ...
missed 0`; footprint **1,401-1,879 MiB and not climbing** (peak 1,879 at 579 s, 1,820 at the end - the earlier 1.75 GB
figure is the same plateau); no GPU out-of-memory, no allocation failure, no validation/VUID line; **no fs error at all**
(0 `not found`, 0 ENOENT, 0 failed open); save data committed **38** times, every one a clean atomic clone+swap
(278-2,811 us); `[nvn] on-screen` dropped 0-5 per 300 frames; `display timing: 84,600 frames, 205 resyncs, 593 shown a
vsync or more after their time` (0.7%).

**10. Two things in the log that look like faults and are not.** (a) `time: host clock moved +80 s` (1,291.714) and
`+83 s` (2,241.784) each land right after a long hold (73.8 s at 1,192, 82.0 s at 1,869) - the host reconciling the time
the app spent in the background, not a clock fault. (b) The four giant `[longframe]` entries - 5,736.4 ms (1,091.017,
app panel open 1,085.084 -> 1,090.802), 73,763.5 ms (1,192.653), 81,977.4 ms (1,869.411), 435.5 ms (1,199.886, the
player switching frame generation on: `chain ... made in 472.1 ms`) - are all the player, not the game. Frame
generation itself was toggled by the player (on x2 1,199.116, off 1,354.654, on 1,370.822, target 60 fps 1,375.487); the
169 long frames in 1,200-1,299 s sit in that window.

**11. What the run cannot show.** It reached the title screen and beyond - inferred, not named: the digest has no scene
identifier, but the game wrote save data 38 times, played a cutscene, and rendered an interactive 30 fps scene for 33
minutes, none of which happen before the title screen. It does **not** show a card match with a full effect load, a
second session, or anything after 2,444 s, and it cannot confirm the 11:30 crash (not reproduced) or exercise the 135
boot-time `(cut)` / `(out of scope)` service entries the host stubs - friends, `ssl`, BSD sockets, the Nintendo Account
token and `online play session unavailable`, i.e. **online features will not work**; offline story play is unaffected.

Proposed next step: **one pack rebuild with the 80 captures translated** (finding 1). Finding 2 needs a second run before
anything is touched. Nothing else here warrants a code change.
### 2026-11-26 11:47 The tombstone measurement is armed - two `env.txt` rows, and the reading is the system unwinder's caller for the smashed frame (status: open - a measurement armed and pending one launch by the player; data pack only, no engine, no host code and no runtime changed)

What was written into the pack (only these two lines, appended; the 9 existing lines are untouched and in order):

```
DM_CRASH_TOMBSTONE=1
DM_THR=1
```

Pack: `ports/01004BE012954000-data/env.txt`, 696 B -> 726 B (+30 B = the two lines with their newlines), 11 lines,
md5 `547cac16...`; the file ended in a newline before the edit, so no row got glued on.

Backups (all in `orig/`), so a restore is unambiguous:

| path | what it is | size | md5 |
|---|---|---|---|
| `orig/env.txt` | **the pristine file** (as the porter wrote it) - restores the pack to a clean state | 591 B | `9424327b99dacaeed9c645fa51757b93` |
| `orig/env.txt.before-tombstone` | the pack's file just before this edit (carries the 11:25 round's `DM_IMPORTS` / `DM_HLECOUNT`) | 696 B | `d7972390b670bc0dc0b9ea0116c46bdc` |
| `orig/env.txt.tombstone-armed` | the armed file as it is now, kept beside the case | 726 B | `547cac161590bcf092802191b7b38b25` |
| `orig/env.txt.before-hlecount`, `orig/env.txt.probe-armed` | the two earlier rounds' arming files, untouched | 591 / 645 B | (as before) |

**The plan of 11:30 says `env.txt` is the pristine 591 B / md5 `9424327b...` file - that is out of date.** The pack's
`env.txt` has carried the 11:25 round's `DM_IMPORTS=1` and `DM_HLECOUNT=...` since 11:24, so it was 696 B / md5
`d7972390...` at the start of this round. That equality (`9424327b...`, 591 B) holds for `orig/env.txt` only. The 591 B
prefix of the armed file is still byte-identical to `orig/env.txt` (`cmp -n 591`), and the 696 B prefix is byte-identical
to the pre-edit file (`cmp -n 696`): nothing old moved or changed. The two old extra rows are left in place on purpose -
they cost nothing on a run that dies by signal (`DM_HLECOUNT` only writes its file at a clean exit), and removing them
would have made this a two-variable edit.

**Verification in source, done before writing (this entry is the record, not the plan's word):**

1. Both names exist in the settings registry, spelled exactly as written: `nxnative/dm/settings.tsv:21`
   `DM_CRASH_TOMBSTONE<TAB>str<TAB><TAB>debug<TAB>?<TAB>crash.c`, `:250` `DM_THR<TAB>str<TAB><TAB>debug<TAB>?<TAB>main.c`
   (checked with `grep -P '^NAME\t'` and `cat -A`: tabs, no trailing spaces). Type is `str` for both, i.e. the value
   form is free text - see the two readers below for what each does with it.
2. `DM_CRASH_TOMBSTONE=1` is read with `getenv("DM_CRASH_TOMBSTONE") && atoi(getenv(...))` (`host/crash.c:239`), so
   `1` is the exact accepted form (any non-zero number works, `0`/empty disables). The block is lines 236-244:
   `if (sig != SIGALRM && g_old_ok[sig & 31] && ... ) { fprintf("[dm] CRASH: the signal goes on to the system's
   handler (DM_CRASH_TOMBSTONE): see the tombstone"); alarm(0); sigaction(sig, &g_old_sa[sig & 31], NULL); if
   (si->si_code <= 0) raise(sig); return; }` - it restores the handler that was installed before ours and then
   either re-raises (a signal sent by a thread) or **returns, which re-executes the faulting instruction** under that
   handler. Our own `_exit(128 + sig)` is the line after the block, so today's behaviour is the fallback.
3. That "previous handler" really is Android's: `crash_install()` (`host/crash.c:269-288`, the loop at 285-287) installs ours for SIGSEGV,
   SIGBUS, SIGILL, SIGTRAP, SIGABRT and saves the old `sigaction` into `g_old_sa` / sets `g_old_ok` whenever the old one
   was not ours. bionic installs its debuggerd handler in every Android process at libc init, which is before
   `front_player.c`'s `crash_install()`, so `g_old_sa[4]` is the debuggerd handler for this run's SIGILL, and
   `si_code` for an illegal instruction is positive (a fault), so the `return` path is the one taken.
4. `g_old_ok[4]` can only be 0 if no handler at all was installed, and in that case the `if` is false and the run
   behaves exactly as it does today (`_exit`). **The switch cannot make the run worse than today's log.**
5. No library replaced our handler afterwards: `crash_handlers_check()` logs `[RED] crash: the SIGILL handler is not
   ours ...` when it sees a foreign handler, and `log.txt` has no such line.
6. The installed runtime is the build this code is in: `runtimes/01004be012954000/libdmplay.so` (2 313 336 B,
   11:11) contains the strings `DM_CRASH_TOMBSTONE` (twice), `DM_THR`, and
   `the signal goes on to the system's handler (DM_CRASH_TOMBSTONE)` - read out of the shipped `.so`, not the source.
7. `DM_THR=1` is read with `!!getenv("DM_THR")` (`host/main.c:43`, into `g_flag.thr`), so any non-empty value arms it;
   `1` is the exact form. Its effect is in `host/hle_thread.c`: line 770 logs every thread SVC **except 0x0B**
   (`[<handle>] svc <num> x0=.. x1=.. x2=.. x3=..`) and line 785 logs each `CreateThread h=.. entry=.. arg=.. sp=..
   prio=.. core=..`. 0x0B is `SleepThread`, the per-frame hot call, so the excluded case is the noisy one and the
   remaining volume is thread creation/exit - exactly the dating this run needs. It also feeds the guest thread
   table that `crash_set_dump_hook(svc_thread_dump)` puts into every crash dump.
8. The reader of the file is `env_file()` (`android/front_player.c:743-752`): per line, strip `\n`/`\r`/spaces, skip
   empty and `#` lines, split at the first `=`, `setenv` with overwrite. Simulated over the edited file: **10 `setenv`
   calls**, no line without `=`, no duplicate key, no empty value, `DM_CRASH_TOMBSTONE=1` and `DM_THR=1` both present.
   A name that is not in the registry only earns a `[RED] setting ... is not in nxnative/dm/settings.tsv` warning and
   is still exported, so even a registry mismatch could not silently drop it - and there is none.
9. Nothing rewrites `env.txt` at launch: `settings_load()` (`front_player.c:111`) reads `settings.txt` only, and no
   `fopen(".../env.txt", "w")` exists in the tree. The rows are read at start, so this needs a **new** launch.
10. The pack itself is untouched apart from `env.txt`: `aoc/` listing md5 `e2b071fd...` and 11 files, and
    `nx2a-data.json` md5 `1c59cd15...`, identical before and after; `settings.txt` (18 B) not written.

**What evidence will exist after the run, and where:**

- `log.txt` in the pack (the app's stderr, `front_player.c` renames the old one to `log.prev.txt` at start): the full
  host crash dump as it is today (the `CRASH sig=4 ...` line, the register lines, the `*xN:` targets, the `0x100 bytes
  below sp` block, `stack scan sp`/`fp`, and the guest thread table), **plus the new line right after it**:
  `[dm] CRASH: the signal goes on to the system's handler (DM_CRASH_TOMBSTONE): see the tombstone`. That line is the
  proof that the dump above is complete and that the switch took effect - if it is missing, the dump was written and
  the process went to `_exit` exactly as before.
- The system's own report: the process is dumped again under bionic's debuggerd handler, i.e. the crash buffer of
  logcat (`libc : Fatal signal 4 (SIGILL), code .., fault addr .. in tid ..` and, when the system prints one, the
  `DEBUG : *** *** ***` tombstone block with the unwinder's backtrace of **all** threads). That buffer is readable from
  this app's uid - verified (`/system/bin/logcat -d -b crash` returns cleanly) - so it is collectible after the run.
- `/data/tombstones/tombstone_NN` itself is written by the `tombstoned` daemon, but **this uid cannot read it**
  (verified: `ls /data/tombstones` -> `Permission denied`), and `ro.build.type` is `user`, so the tombstone's full
  backtrace may stay on the device and never reach logcat. That is the honest limit of this measurement: the durable
  evidence is the marker line plus whatever the crash buffer keeps. `DM_THR=1` is the insurance - its CreateThread
  lines date thread birth/exit next to the 128 MB pool burst even if no tombstone backtrace appears.
- What it decides: if the unwinder's caller for tid 0x4e84 (`nx.android:play`) is the submit/split path
  (`gfx_vk_core.c:1334-1360`), reading (A) holds and the fix belongs there; if it is the spin-gate stub
  (`0x73c3547340`, `main.gates.tsv`) reading (B) holds and the fix belongs to the rewriter's gate exit. If neither,
  the `CreateThread` timestamps beside the pool burst are the next thing to read.

One operational note for the player: the hand-off ends the process through the system's handler rather than through
`_exit`, so if the picture freezes instead of the game closing, wait ~10 s and force-close - `log.txt` already holds
the whole dump by then (the marker line is written before the hand-off).

No code, no runtime, no profile was changed in this round. Status stays **open**: this is a measurement, armed and
tested for correctness, waiting on one launch that only the player can start (`am start` is refused for this uid).

### 2026-11-26 11:30 The bcat fix holds and the game now runs a live scene for 27 s - it dies in host code with a smashed frame, 60-200 ms after a scene-transition burst (status: open - the measurement it asks for is armed, not a code change waiting for approval; the two applied fixes are kept) - **approved by the player ("确认修复") and armed in the entry above at 11:47; its two switches were removed again at 12:25 because the 33-minute run neither crashed nor read them**

Symptom: the player says the game "闪退了" again. `log.txt` ends on
`CRASH sig=4 addr=libc.so+0xbb7d8(pthread_mutex_unlock+0x134) pc=libc.so+0xbb7d8 lr=0x7fbc00bbe1
sp=0x6e22dc1a50 thread 0x4e84 'nx.android:play'`, then the thread dump, and the log stops there. `sig=4` is SIGILL,
and `addr == pc`, i.e. the faulting *instruction* address, not a data address. `log_triage.py` calls this "no crash
signature" again (known false negative); `shot.py` writes nothing on this host, so the picture is judged from the
replay counters below.

**This is a much later stage than every death before it, and it is a different bug.** The bcat hook is doing its job:
`>>> nnMain 800.662s`, `audio #0 OpenAudioOut 805.299s` /`Start 805.300s`, `aoc: reporting 10 add-on contents`
805.613s, `fs mount save 805.682s`, `bcat: delivery cache empty (no entries) 805.824s` - the four gates that used to
end the run are all passed, in order, with nothing new logged between them. After the save mount the game renders a
real scene: frame 300 at 813.6 s, 600 at 823.6 s, 819 at 831.0 s; **19 draws and ~6 passes per frame, 11 186 draws /
3 623 passes / 315 pipelines up to present 600, presents shown 599 of 600, frame p50 33.31 ms (30 fps pacing),
footprint 1.75 GB, 35 worker threads, `AK::`(Wwise) audio with 4 000 device callbacks and 0 underruns**. That is a
live, drawing, sounding game for ~27 s - the previous best was a boot abort at 46 s, and the run before this one
(`log.prev.txt`) never got past 1 draw per frame / 276-312 MiB and ended on `[hold]` at 1219 s. So the `[hold]` entry
of 11:05 stays superseded: this run shows the game does reach content.

The last 200 ms before the crash: 831.939 / 831.967 / 832.073 s `[vk] a long submission: part 1 sent early` (x3,
`gfx_vk_core.c:1348`, the submission split), 832.135 s `[vk] memory pools ... 8 made (128.0 MB, 65.7 ms; 1 from kept
buffers)`, long frames 68 / 48 / 110 ms at frames 819 / 823 / 824. A scene or asset transition, then the crash.

Cause: **a host-side fault after a corrupted frame - not the guest aborting itself, and not the bcat/sdk path.**

1. The guest main thread was healthy at the moment of the crash: `thread 0x1001 'main thread' ... cpu 5.59s svc 111330
   waits:running/not waiting ... last svc 0x2c`, `registers pc=main+0x2abd070`. Disassembled from
   `patched_v1/main.patched.bin`, that pc is inside a byte loop `ldrb w6,[x1],#1 / add x5,x5,x6 / cmp x6,#0xff /
   tbnz x5,#0x3f`, and `main+0x297c948` - the return address after `bl main+0x2abced0` - is the caller that stores the
   result and returns a bool. That pair is UTF-8 -> UTF-16 text conversion for the frame being drawn. There is **no
   `Break#N reason=` line, no `svcBreak`, no guest exception record, and no `[RED]`** except the known surface-format
   one at 803.154 s. The `0x1001 stack sp+...` block and its single-frame `backtrace: main+0x297c948` are
   `hle_thread.c` `thr_bt()`'s suspension dump of that healthy thread, not the crashing frame.
2. The crashing thread is one of the game's threads on its host pthread (`x27=0x6e5f971000` is the guest-reserved
   marker every guest thread in this dump carries), but its saved frame is destroyed: `lr=0x7fbc00bbe1` is not even
   4-byte aligned, so it cannot be a code address; its low half `bc00bbe1` is exactly the stack word
   `0xffffffffbc00bbe1` that repeats three times in the `0x100 bytes below sp` dump; `fp=0x318f00000000` is also a
   value read out of that dump (`318f00000000`); and `x19-x22` (`0x3c000000c11e498a`, `0x41cf30f5443961f2`,
   `0x36c433b73ed88fa6`, `0x3e76e2a636c433b7`) are built from the float quads printed in those same rows
   (`41cf30f5 4439c4cb`, `3c000000 c195383d`, ...). Callee-saved registers, fp and lr all lifted out of one block of
   float data: a buffer or struct copy ran over the frame.
3. With that frame, the SIGILL is **a branch to a non-entry point**, not a mutex API misuse: `pthread_cond_wait+0x50 =
   0xb9024` in this same libc puts `pthread_mutex_unlock` at about `0xbb6a4`, so `+0x134` sits at or past the end of a
   ~0x130-byte bionic function where no valid entry point exists - an undefined instruction. A real unlock of a bad
   mutex would show a sane fp and stack, and would be SIGSEGV at the mutex address (`x0=0` here) rather than SIGILL at
   pc == si_addr.
4. Not a known fork pattern: `kb_search.py --local` finds no preceding case on this phone, `--docs sigill/mutex` only
   the crash-format sections, and the tree has no open item on unlock/free ordering on a guest-visible path. The one
   object documented to die "destroying dmu" is the movie decoder (`hle_movie.c:695`), and it is **out**: neither log
   has a `[movie] decoder ... created` line, only the force-takeover lines at load.
5. The host code known to be running at that instant is the submission split `vk_cmd_split_()`
   (`nxnative/dm/android/gfx_vk_core.c:1334-1360`, under `g_vk_queue_mu`, line 31), and the gfx layer is where the
   60-odd host mutexes and the slab/pool/zcf allocators live (`gfx_vk_core.c:464, 508, 696, 863, 888`).

Two readings survive, both host-side: (A) a **host structure read as a branch target** - a `vksub_t`, pool entry or
slab record whose pointer/vtable a concurrent write clobbered, so an indirect branch went into libc's text; (B) the
**spin-gate exit** - this game has 48 gates of kind `spin` (`main.gates.tsv`, sites 0x6699c98 ...), the host stub is at
0x73c3547340, and four guest workers (`0x101e`, `0x101d`, `0x101c`, `0x1028`, priority 59, 'Thread_0x...') were parked at
`pc=0x73c354734c`, inside that stub, when the dump was taken; a gate returning to a clobbered target jumps into
host text with garbage registers - exactly this shape.

Confidence: cause class (host-side bad branch target after a frame overwrite; the guest, the bcat call and the sdk are
clear) **high**; which of (A) or (B) **low** - the fork's handler cannot unwind a broken frame, it prints pc/lr/fp only.

Proposed fix - one measurement first, no code change: append `DM_CRASH_TOMBSTONE=1` to the pack's `env.txt`
(`/data/user/0/com.nx.android/files/ports/01004BE012954000-data/env.txt`, which today holds the six normal rows plus
`DM_IMPORTS=1` and `DM_HLECOUNT=...` from the 11:25 round, md5 `d7972390...`; the untouched original is
`orig/env.txt`, md5 9424327b...) and `DM_THR=1` beside it. `crash.c:236-244` already implements the first: after the
dump it restores the previous handler and re-raises, so Android's `debuggerd` writes a full tombstone with the **system
unwinder**, which reads the libraries' unwind tables instead of the x29 chain - the caller name the log is missing.
This is the documented next move for a frame-broken crash (porting-method.md, "Read a crash report"), and it is also
the only way to tell (A) from (B). Then: if the tombstone's caller is the split/submit path, the fix belongs at
`gfx_vk_core.c:1352-1360` (validate `cb_err` / `nmain_sent` before `s->ups[]` and `s->main` are reused after a part was
sent early); if it is the gate stub, the fix belongs to the rewriter's spin-gate exit. `DM_THR=1` dates the thread
creation/exit around the 128 MB burst and shows whether a thread was leaving while another used its block.

Ranking: this is a **separate, new bug, and it is now the only blocker** - keep the AOC packer fix and the bcat hook
(both are verified by this run), and do not re-open the sdk-abort case.

### 2026-11-26 11:25 The HLE-call measurement is armed: two `env.txt` rows, and the readings are two `hlecount` lines 10 s apart (status: open - a measurement, not a fix; data pack only, no engine and no host code changed)

Symptom it is armed for: two post-rebuild runs fail earlier than the 10:56 pair and in two different places
(the 11:12 run faulted `CRASH sig=11 addr=0x68 pc=main+0x1779d74 lr=main+0x5f4394` 2.4 s after `nnMain`, the
11:14 run stays alive on a black screen with one draw and one pass per frame and never prints `audio out`,
`aoc: reporting` or `fs mount save`). The bcat hook is in the installed runtime but was never reached. What
the case was missing is **which HLE service the boot contacts and stops contacting**.

What was done (data pack only):

* Backup: the pack's `env.txt` as it was before this edit is byte-identical at
  `gamespec/01004BE012954000/orig/env.txt.before-hlecount` (md5 `9424327b99dacaeed9c645fa51757b93`, 591 bytes,
  7 lines). Checked after the edit: the first 591 bytes of the new file `cmp` equal to the backup, so the six
  original rows and the porter's comment line are unchanged and in order; the file is now 696 bytes, 9 lines.
* Appended to `../ports/01004BE012954000-data/env.txt`:

```
DM_IMPORTS=1
DM_HLECOUNT=/data/user/0/com.nx.android/files/ports/01004BE012954000-data/hlecount-exit.tsv
```

* A simulated parse of the edited file with `front_player.c`'s own `env_file()` rules (skip empty and `#`
  lines, trim `\n`/`\r`/spaces, split at the **first** `=`, `setenv` both halves) yields exactly **8**
  `setenv` calls: the six original rows plus these two. No quotes, no spaces around `=`, no `export`.
* Path choice, and why it differs from the 11:18 entry's `…/files/hlecount-01004BE012954000.txt`: the pack
  folder is the one place the host process is **proven** able to write - it writes `log.txt` there on every
  run (mtime follows the live run). The ctl token carries its own path, so the `DM_HLECOUNT` value only has
  to be a writable path for the automatic dump at exit; a third dump is a bonus, not the reading.

Source check of the names and value forms (done before writing, because a wrong spelling wastes the only
launch the player can make):

* Both names are rows of `nxnative/dm/settings.tsv`: `DM_HLECOUNT` line 53 (`str`, scope `debug`, `hle_count.c`)
  and `DM_IMPORTS` line 54 (`str`, scope `debug`, `main.c`); neither is a `[RED] setting … is not in
  nxnative/dm/settings.tsv` name (`android/dm_settings.c:41-44` is the only place that line is printed and it
  only fires for unknown `DM_*` names).
* `DM_IMPORTS` is read by presence only, `host/main.c:44`
  (`g_flag.imports = !!getenv("DM_IMPORTS")`), so `=1` is the right form. It makes the loader log
  `force <name>  (<why>)` once per takeover entry the game really binds and
  `forced takeover entry with no reference at all: <name>` for the rest (`host/loader.c:198,207`) - that
  settles on the device whether the bcat entry binds at all - plus `import <name> -> …` for the libc
  passthrough and GL-driver resolutions (`host/hle.c:43,53`).
* `DM_HLECOUNT` is a **path**, read lazily by `getenv` in `host/hle_count.c:16`; it switches every HLE
  resolution (FORCE takeover, HLE table, libc passthrough, unimplemented stub) to a counting stub
  (`hle_count.c:25-40`, installed at load, sealed read-only executable at `loader.c:748`). With it armed,
  `hlecount <file>` (`hle_hid.c:156` → `hlecount_dump`, `hle_count.c:51`) writes the whole table
  `kind<TAB>name<TAB>count` **including zero counts**, plus `SVC 0x<num> <count>` rows, to the file named on
  that line; `hc_write` also logs `DM_HLECOUNT: <n> entries → <path>` into `log.txt`, so every reading leaves
  a line in the run log as well as a TSV.
* The facility is really inside the installed runtime: `runtimes/01004be012954000/libdmplay.so` (11:11,
  2313336 bytes) contains the strings `DM_HLECOUNT`, `DM_HLECOUNT mprotect`, `hlecount ` and
  `DM_HLECOUNT: %u entries → %s`, and `DM_IMPORTS`. So neither row needs a rebuild.
* Code generation is known to work on this device: the counting stubs need `mmap(PROT_READ|PROT_WRITE)` then
  `mprotect(PROT_READ|PROT_EXEC)` (`hle_count.c:30,44`), the same pattern `probe.c:155,165` uses, and the
  probe of 11:08 fired on this phone. Known fail-loud limits, each a single recognisable log line rather
  than a silent no-op: `DM_HLECOUNT mmap`, `DM_HLECOUNT mprotect`, `DM_HLECOUNT more than 8192 entries`
  (`HC_MAX`, `hle_count.c:12`) and `DM_HLECOUNT cannot write <path>`.

How the readings are taken (verified in source, not assumed):

* The channel is the pack's ctl file, the **same** one the 698.787 s thread table came through:
  `DM_CTL=/data/user/0/com.nx.android/files/ctl-<title id>.txt`, set by `android/front_player.c:845`;
  `host/hle_hid.c:130-160` polls it and dispatches on the first token. The token for the HLE counts is
  `hlecount ` (**one space**, then the output path): `hle_hid.c:156`
  `if (!strncmp(line, "hlecount ", 9)) hlecount_dump(line + 9);`.
* **Only lines appended after the host started are read.** `ctl_main` (`hle_hid.c:145-149`) seeks to the end
  of the file when it starts and ignores everything before that. A line written before the launch is
  silently skipped - the readings must be appended while the game is running.
* The output lands in the **file named on the line** (fopen "w", overwritten each dump), not in the log;
  the log only gets the one `DM_HLECOUNT: <n> entries → <path>` line per dump, which is the confirmation that
  the reading was taken.
* No Python tool under `$NX2A_REPO/tools` does this: `tools/` has `builds.py`, `log_triage.py`,
  `port_status.py`, `shot.py`, `mem_layout.py`, `upstream_pr.py` and friends, and none of them mentions
  `hlecount`. The diff of the two TSVs is one awk/python one-liner (below).
* The ctl channel answers only a **foregrounded** game (a backgrounded process is frozen; the 10:52 attempt
  produced nothing, the 698.787 s and the 1112.916 s attempts did).

What the two dumps can and cannot show - stated plainly, because the case file's step 3 assumed more than
the switches can deliver:

* They **can** show which HLE calls the stalled loop makes in a 10 s window (the rising counters), which
  calls exist but are never made (count 0 - including the bcat `FORCE` entry the fix added, which is how
  "the hook never binds" becomes a number instead of an inference), and which boot-stage calls (`fs open`,
  `aoc`, `audren`) are **absent** from a run that should have made them.
* They **cannot** name a call the boot thread is *blocked inside*, because it is not blocked in one: measured
  live this round, the main thread waits on a **guest condvar of its own frame loop**
  (`waits:condvar … wait #41593 last svc 0x1c lr=sdk+0x12b6c74`, `backtrace: sdk+0xccce8 main+0x25b30b8`,
  CPU 8.75 s of 681 s) and every worker thread sits at CPU 0.00 s. The command that names a wait is
  `threads` (no switch needed, `hle_hid.c:157`), and it was taken again this round for that reason.
* Consequence for reading the next log: the thread table answers "where is it parked", the `hlecount` diff
  answers "what does it still call, what did it stop calling". Neither alone names the missing boot step.

Live evidence taken this round on the still-running 11:14 process (ctl `threads` at **1112.916 s**, 20400
frames, still black; `log.txt:1075-1180`):

* `main thread 0x1001 priority 29 core 0 CPU 8.75s svc 24136 waits:condvar addr=0x6d417d9054 … wait #41593`,
  `backtrace: sdk+0xccce8 main+0x25b30b8` - the same frame loop the 698.787 s dump found, ~61 wakeups a
  second, i.e. the frame loop is running and doing nothing else.
* Two unnamed threads `Thread_0x0000006E39EE4490` (0x101c, 0x101d) are `running/not waiting` in
  `main+0x5f44f0 main+0x12e85f0 main+0x15a3a20 main+0x15a4e6c main+0x12e85f0 main+0x3154c4 main+0x1e9c70
  main+0x1c239c main+0x1d2154`, CPU 1.17-1.18 s each, `svc` ~20 700 over 681 s (about 30 a second each);
  `UnityGfxDeviceWorker` (0x1019) is the busiest at 13.20 s CPU.
* `Loading.AsyncRead` (0x1017) and `Loading.PreloadManager` (0x101a) are parked on their own condvars with
  `svc 1` / `svc 17` - the loader threads have never been given work in 681 s.
* 16 job/GC/network threads at CPU 0.00 s, `top yielders: none`.

One dead end closed, so nobody spends a launch on it again: the `shot` ctl request is a **no-op on
Android**. `dm_gfx_shot_at` is an empty stub in `android/gfx_common.c:41` (`{ (void)k; (void)path; }`); the
log line `DM_CTL: screenshot of the next frame → …` is printed by the caller before the stub returns, which
is why the 698.787 s request wrote no file. "The frame is empty" therefore stays a draw-count fact
(1 draw, 1 pass, 8 textures), not a pixel fact, until the picture can be captured some other way.

The two readings exactly as they are taken (paths absolute so they can be pasted as they are):

```
CTL=/data/user/0/com.nx.android/files/ctl-01004BE012954000.txt
D=/data/user/0/com.nx.android/files/ports/01004BE012954000-data
echo "hlecount $D/hlecount-1.tsv" >> $CTL   # reading 1, ~40 s after the tap that starts the game
sleep 10
echo "hlecount $D/hlecount-2.tsv" >> $CTL   # reading 2, then
 echo threads >> $CTL                       # the dump that names the wait (no switch needed)
# confirmation in the run log: two lines "DM_HLECOUNT: <n> entries → <path>"
grep -a "DM_HLECOUNT" $D/log.txt
# what the 10 s window contains (delta) and what exists with a 0 count:
awk -F'\t' 'NR>1{c[$1" "$2]+=$3} END{for(k in c) print c[k], k}' $D/hlecount-2.tsv | sort -rn | head -40
```

What the verification of this measurement looks like: after the player's launch, `log.txt` gains the
`force <name>` / `forced takeover entry with no reference at all: <name>` block at boot and three
`DM_HLECOUNT: <n> entries → <path>` lines (two from the ctl readings, one at exit if the process exits
through the host). The two TSVs are then diffed; a non-zero `FORCE _ZN2nn4bcat31EnumerateDeliveryCacheDirectory…`
row would refute "the boot never reaches bcat".

Not measured, and not claimed: whether the stall is the same failure as the 11:12 fault (the 11:18 entry's
open question). Nothing in this entry is a fix, and the two applied fixes are untouched.


### 2026-11-26 11:18 The boot no longer stops at the bcat call - it never gets there, and the run before it faulted 2.4 s in (status: pending approval - the measurement below is two launches and two env rows, no code change; the two applied fixes are left alone)

Symptom: the 11:14 run (`log.txt`, still being written while this was read) presents 8700+ frames of
**one draw and one pass each** and never prints `audio out`, `aoc: reporting …`, `fs mount save:`, the
hook's `bcat: delivery cache empty (no entries)` or any `Break#`. The run before it (`log.prev.txt`,
mtime 11:12:59, `process_exit` 11:13:00.086 - those two are the same run) ends with
`[dm] CRASH sig=11 addr=0x68 pc=main+0x1779d74 lr=main+0x5f4394` after only 2.45 s of `nnMain`. Both are
11:12 and 11:14 runs, both *after* the rebuild; neither resembles the pair of 10:56.

Cause - what is measured, and what is only suspected:

1. **The installed runtime is the 11:11 build.** Its ELF section `swforce` is 22296 bytes
   (`runtimes/01004be012954000/libdmplay.so`) against 22272 in the previous library
   (`work/…_build/android/host/libdmplay.so.installed-1043`, 10:43); 22296/24 = **929** entries, 22272/24 =
   **928** - exactly one 24-byte entry added, which is the fix phase's own arithmetic. The run says the
   same from the inside: `force: 560 entries hit, 369 not referenced by this game` (560+369 = 929), and the
   library is still `md5 d8f6eab1…`, the file the fix phase installed. So no stale library, and no
   "the new runtime did not load" story.
2. **The hook was never reached, and in this run it was never even bound.** 369 = the *unreferenced*
   bucket, i.e. the added entry is the one entry the game never resolved - expected, because the boot stops
   before the call that would resolve it. The name itself is right, so this is not a typo in the list:
   `android/patched_v1/main.patched.bin` holds exactly one copy of
   `_ZN2nn4bcat31EnumerateDeliveryCacheDirectoryEPiPNS0_13DirectoryNameEi`, character for character what
   `hle_offline.c` now carries. Conclusion: **the bcat fix neither caused nor cured this run** - it is
   still unproven in both directions, and nothing here is evidence against it.
3. **Where the two runs of 11:12/11:14 stop.** Normalised line by line they are identical from `nnMain`
   up to `[vk] vk: loaded 5945… pipeline-cache bytes` (the byte count differs by 24: 594510 vs 594534).
   From there `log.prev.txt` has 4 more lines and the CRASH; `log.txt` has the same shader warm-up and goes
   on. log.txt's last **boot-stage** line is `[nvn] frame 3` / `[vk] swapchain 1080x2376 …` at 432.2 s;
   after that only frame statistics. What is missing is exactly the sequence the 10:56 pair reached
   2.5 s after frame 1: `audio out` (45.639 s), the add-on content list (45.808 s), the save mount
   (45.872 s). Everything the case file says about those two runs is now `unverifiable`: **their logs were
   overwritten** (10:48 → 10:56 → 11:05 → 11:12 → 11:14), so the pre-rebuild baseline cannot be re-read.
4. **The boot thread is not parked in an HLE wait** - measured live, not guessed. The ctl file
   (`DM_CTL`, `hle_hid.c` tails only lines appended *after* startup) took four commands at 698.787 s while
   the game ran: `threads`, `yields`, `passdump 1`, `shot …`. The guest table says:
   `main thread 0x1001 priority 29 … CPU 4.40s svc 11737 … waits:condvar addr=0x6d417d9054 lock word 0
   condvar key 0x6d417d9058=0x1 wait #16799 last svc 0x1c lr=sdk+0x12b6c74`,
   `backtrace: sdk+0xccce8 main+0x25b30b8`; the other 16 guest threads (`Background Job.Worker 0-11`,
   `Job.Worker 0-1`, `GC Finalizer`, `NetworkInterfaceWrapper`) sit at **CPU 0.00 s** on their idle
   condvars. So the main thread is inside its own frame loop (`main+0x25b30b8`) waiting on a condvar the
   game owns, the job system has nothing queued, and `yields` reports `top yielders: none`. It is not a
   loader blocked on a host handler: it is a **scene-less frame loop**. Consistently, the footprint
   *falls* over the run (1132 → 929 → 781 → 763 → 380 → 357 → 343 MiB): the guest is releasing memory, not
   loading it. Engine, from the build survey: Unity 2019.2.15f1 / IL2CPP / NVN / Wwise + FMOD.
5. **What changed is not code.** The host tree has exactly one modified source (`host/hle_offline.c`,
   mtime 11:10; every other file 11-25 02:50), and the two libraries differ only by that one table entry
   and its strings - so the recompile of 204 sources rebuilt the same code. That leaves the pack side
   (`env.txt` restored at 11:11:46) and run-to-run state as the only differences, and it leaves the
   **10:48 black-screen run** unexplained: it had these same numbers (one draw/one pass, no audio, no aoc,
   no save) while the 10:56 pair got past them. The old entry called 10:48 "the same boot sampled in the
   background"; with 11:14 doing it in the foreground too, that explanation is wrong and the stall is
   real and intermittent. The 11:12 fault (guest null-pointer dereference, addr 0x68, with three
   `vk prewarm` threads inside the driver's pipeline compile) is the same intermittency seen from the
   other side; a host-side VK prewarm race is the leading suspicion and is **not** proven.

What is on screen (question 3): 8400 draws, 8400 passes, `most draws in one pass 1`, `clears folded
8400`, 8 live textures / 34 MB, GPU busy 0.12 ms - the guest submits **one clear plus one draw per
frame**, i.e. an empty scene; `brightness -1.00` means the host read no brightness, so it cannot say
dark-or-not either way. The `shot` request was accepted (`DM_CTL: screenshot of the next frame → …`, 698.787 s)
but produced **no file** (nothing in `gamespec/01004BE012954000/shots/`, no `.ppm` anywhere, and
`dm_gfx_shot_at` has no implementation in `host/*.c`), so "every pixel is 0" is still unproven - the draw
and pass counts are the proof that the frame is empty.

Proposed next measurement - **no code change, no fix touched, two launches by the player**:

1. **Baseline first.** Launch once with the pack exactly as it is (no env change) and grep the run for
   `audio|aoc:|fs mount save|bcat:` - is the 10:56 sequence (all three within ~3 s of frame 1)
   reproducible at all? If it comes back, the two runs of 11:12/11:14 are a transient and the bcat fix gets
   its verification on the next run. If it does not, the stall is the case and step 2 names it.
2. **Name the step the boot never reaches**, in the same launch if possible: add two rows to the pack's
   `env.txt` (`DM_IMPORTS=1` - it makes the host print `force <name> (<why>)` for every takeover entry the
   game actually binds, and `forced takeover entry with no reference at all: …` for the rest, which settles
   on the device whether the bcat entry binds; and
   `DM_HLECOUNT=/data/user/0/com.nx.android/files/hlecount-01004BE012954000.txt`), then while the game runs
   append `hlecount /data/user/0/com.nx.android/files/hlecount-01004BE012954000.txt` to
   `/data/user/0/com.nx.android/files/ctl-01004BE012954000.txt` twice, 10 s apart. The diff is what one
   action calls, so the calls that are in the second list but not the first are the boot step the game is
   repeating, and the ones the 10:56 runs made but this one never makes are the step it is stuck before.
3. Keep the game in the front the whole time - the ctl channel only answers a foregrounded game (this run
   did answer, which is itself the proof that the 11:14 process was alive and foregrounded).

Evidence (all measured this round): `log.txt` 1-8700-frame stats, `log.txt` thread table at 698.787 s,
`log.prev.txt` `CRASH sig=11` line, the two `swforce` section sizes, `main.patched.bin`'s bcat string,
`force: 560/369` in both logs, ctl file `hle_hid.c:141-154` (appended lines only), `survey.md` engine rows.

### 2026-11-26 11:12 Fix phase: the host answers the bcat enumerator with an empty directory (status: open - the change is built into the installed runtime and verified there; a diagnosis is not a fix until a device run shows the boot getting past the save mount, so this is not marked "fixed")

Symptom (the one this answers): the game boots, opens audio, reports ten add-on contents, mounts the
save, and 123 ms later aborts itself with `Break#1 reason=0 Result=0` inside nnSdk - no message, no
host refusal, nothing on screen.

What changed - one `HLE_FORCE` in the bcat block of `nxnative/dm/host/hle_offline.c`, right after the
`UnmountDeliveryCacheStorage` stub (after old line 103), with three comment lines saying why:

```c
// Enumerating the delivery cache is the second entry point into the same service (Shadowverse: Champion's Battle calls it at main+0x32283dc, right after the save mounts). Left to the SDK it reads
// the storage the two stubs above never create, and the SDK's ShimLibraryGlobal answers that null with a message-less svcBreak(Panic, 0) at sdk+0x187c90. The host has no bcat service, so there is
// never anything delivered: an empty directory, count 0, no names - the game reads the count and skips its per-entry loop
HLE_FORCE("_ZN2nn4bcat31EnumerateDeliveryCacheDirectoryEPiPNS0_13DirectoryNameEi", "delivery cache directory: the host has no bcat service, nothing was ever delivered (empty directory)", Result, h_bcat_Enum,
          int *count, void *names, int max) { (void)names; (void)max; if (count) *count = 0; LOG("bcat: delivery cache empty (no entries)"); return RES_OK; }
```

The symbol was **read, not guessed**: parsed from main's own mod0 relocations in
`work/01004BE012954000_build/android/patched_v1/main.patched.bin` (`DT_JMPREL` 0x49574c0, 998 jump
slots, `DT_SYMTAB` 0x4960f20, `DT_STRTAB` 0x496a610), the `R_AARCH64_JUMP_SLOT` with `r_offset`
`0x60bea70` is **slot 538, sym idx 580**, symbol
`_ZN2nn4bcat31EnumerateDeliveryCacheDirectoryEPiPNS0_13DirectoryNameEi` - byte for byte the name the
sdk module exports (checked in `sdk.patched.bin`), so the takeover binds. Parameter shape follows the
call site: `x0 = int* count` (x28), `x1 = DirectoryName[100]` (x24, 100 x 32 bytes), `w2 = 0x64`; the
handler touches only the count, so the array is `(void)`. File's own conventions kept (`HLE_FORCE`, a
"why" string, `LOG` like the neighbouring album/pdm handlers).

Build: `build.py --game 01004BE012954000 --ndk <toolchain/ndk> --out work/.../android/host --play
--release` (with `DM_GAMES_DIR`/`DM_GAMES_FIRST=1` pointing at the build's provisional profile, as the
porter does - the profile is not in `dm/games` for this experimental port): `compiled 204 sources, 0
failed`, linked and stripped 2259 KB. Installed to `runtimes/01004be012954000/libdmplay.so` by
`os.replace` (the previous 10:43 library kept as `work/.../android/host/libdmplay.so.installed-1043`,
md5 `2f866d34...`).

Verification that the handler really is in the new library (not assumed from a green build):

* The section `swforce` (the takeover table) is **929 entries of 24 bytes** in the new library against
  **928** in the one that was installed before - exactly one added takeover.
* In the new table there is a `R_AARCH64_RELATIVE` relocation whose addend is the address of the string
  `_ZN2nn4bcat31EnumerateDeliveryCacheDirectoryEPiPNS0_13DirectoryNameEi`, and that relocation sits
  inside `swforce` - i.e. one entry's `name` field is this symbol (the old library has no such string
  at all).
* `.swhle` is unchanged (17 entries) and `build.json` still reads
  `player_api_revision 8 / profile_h b8e0233c... / no_lsfg false`, the same marker as before, so the
  app loads the runtime it expects.

`env.txt`: the four probe rows are gone. The pack's `env.txt` is restored from `orig/env.txt` and is
byte-identical to it (`cmp` clean, md5 `9424327b99dacaeed9c645fa51757b93`, 591 bytes, 6 rows plus the
header comment). The armed file is kept for the record as `orig/env.txt.probe-armed` (md5
`672c75efc7b838102610ee78851765cb`). Nothing is lost by disarming: if the game aborts again, the
`Break#1 ... main+0x32283e0` line alone says it died at the same call.

Not touched: the pack's `aoc/` (all ten), `nx2a-data.json`, `settings.txt`, the provisional profile, the
`porter/datapack.py` fix (its file stays in `files/`).

Residual risk, stated plainly: `DeliveryCacheDirectory::C2/Open/Read` (main slots 540-544) are still
unhooked and would abort the same way if anything reached them; with a count of 0 the pump's loop is
skipped, so this boot does not reach them.

What tells pass from fail on the player's next launch (foreground, one launch): the host logs
`bcat: delivery cache empty (no entries)` right after `fs mount save:`, and instead of
`Break#1`/`bt:` the log goes on into the title screen's work (more draws and textures than the boot's
one draw a frame). A `Break#1` with `main+0x32283e0` in the `bt:` line means the enumerator was answered
and the game objects to something else - the next measurement would then be the count the game reads at
`main+0x3228468` and the following bcat calls, not this handler.

### 2026-11-26 11:08 The aborting call is `nn::bcat::EnumerateDeliveryCacheDirectory`, and the host has no handler for it (status: open - approved by the player ("确认修复") and applied in the fix phase of 11:12, see the newest entry above; the plan below is what was executed)

Symptom: the probe hit at `main+0x32283d0` prints once (`[dm] PROBE main+0x32283d0 #1 [564.4787s]`),
84 microseconds later `Break#1 reason=0 Result=0 svc at sdk+0xfc4d0` ends the process. So the pump ran
its first import call and died inside nnSdk - exactly what the last three rounds suspected, now with
the import named.

**Which call it is (proven).** The call is the `bl` at `main+0x32283dc`:

* `bl #0x3814520`; the stub at `main+0x3814520` is `adrp x16, #0x60be000; ldr x17, [x16, #0xa70];
  add x16, x16, #0xa70; br x17`, i.e. it loads **GOT slot `main+0x60bea70`**.
* Parsed from main's own mod0 in `patched_v1/main.patched.bin` (dynamic at image 0x60bd7d8;
  `DT_JMPREL` 0x49574c0, `DT_PLTRELSZ` 0x5d90 = 998 jump slots, `DT_SYMTAB` 0x4960f20, `DT_STRTAB`
  0x496a610): the `R_AARCH64_JUMP_SLOT` with `r_offset = 0x60bea70` is **slot 538**, symbol
  `_ZN2nn4bcat31EnumerateDeliveryCacheDirectoryEPiPNS0_13DirectoryNameEi` =
  **`nn::bcat::EnumerateDeliveryCacheDirectory(int\* count, nn::bcat::DirectoryName\* names, int max)`**.
* Arguments, set by the three instructions the probe fires in front of (`mov x0, x28; mov x1, x24;
  mov w2, #0x64`): x0 = x19+0x2660 = `int* count` out, x1 = x19+0x270 = the `DirectoryName` array,
  w2 = 100 = the maximum. Independent confirmation of the signature: the function computes the
  one-past-the-end pointer `x19+0xef0` at `0x32281f0`, and 0xef0 - 0x270 = 0xc80 = 100 x 0x20, i.e. a
  `DirectoryName` is 32 bytes and the array holds exactly the 100 entries the call asks for.
* **The `x0=0xf42400 x2=0x440` registers in the PROBE line are NOT this call's arguments** - the probe
  dumps the state *before* the instruction it sits on. Proof that it is the state-loop dispatch that
  just ran: x9=7 is `[x19+8]`, the pump's own state; w11=0x4b is the byte read from the jump table at
  main+0x4f028bf; and x10 = 0x32282a4 + 4 x 0x4b = **0x32283d0**, the address that was just branched
  to. x20=0xf42400 (1e6 ns) and x22=0x5f5e100 (1e8 ns) are the pump's own wait constants - x20 is
  passed to `nn::os::SleepThread` at `main+0x3228430` (stub 0x3812710 -> GOT 0x60bdb68).
* Called from the other side too, so the pump is really a bcat scan: stub -> import resolves to
  `nn::nifm::SubmitNetworkRequest` (0x3813000), `IsNetworkRequestOnHold`/`IsNetworkAvailable`
  (0x3812fd0/0x3812fc0), `nn::bcat::RequestSyncDeliveryCache` (0x38144c0),
  `DeliveryCacheProgress::GetStatus/GetResult` (0x38144e0/0x38144f0), `CancelNetworkRequest`
  (0x3813010), `MountDeliveryCacheStorage` (0x3814510, at `main+0x3228398`),
  `UnmountDeliveryCacheStorage` (0x3814530, at `main+0x32283e4`), and after a zero result the loop at
  `main+0x3228468` over `DeliveryCacheDirectory::C2/Open` (0x3814540/0x3814550) that reads the count
  from `[x28]` and is skipped when it is below 1.

**Why it aborts (proven, from the sdk image and its own symbol table).** The sdk module exports
`_ZN2nn4bcat31EnumerateDeliveryCacheDirectoryEPiPNS0_13DirectoryNameEi` at **sdk+0x184180** (size
0x13c) and `_ZN2nn4bcat6detail17ShimLibraryGlobal31EnumerateDeliveryCacheDirectoryEPiPNS0_13DirectoryNameEi`
at **sdk+0x187c00**; the backtrace's `sdk+0x18423c` and `sdk+0x187ca8` are return addresses inside
those two functions, so the guest's import was bound to the sdk's real code and the frames mean what
they look like. In `ShimLibraryGlobal::EnumerateDeliveryCacheDirectory` the code at sdk+0x187c28 does
`ldr x0, [x19, #0x10]; bl <import>; tbz w0, #0 -> sdk+0x187c90`, and sdk+0x187c90 reports through
`nn::diag` with the string at sdk+0x9afde9 - **an empty string, three times, w3=0** - then `udf #0`.
That is the message-less `svcBreak(Panic, 0)` the run dies of: the field at `ShimLibraryGlobal+0x10`
(the delivery-cache storage service) is not there.

**Why the field is empty (inferred, single path).** Only the sdk's own
`ShimLibraryGlobal::MountDeliveryCacheStorage` (sdk+0x187810) creates that storage, and the sdk's
`ShimLibraryGlobal::Initialize` (sdk+0x1876d0, entered from `nn::bcat::Initialize` sdk+0x183f20) is what
sets the global object up (it aborts itself at sdk+0x18771c when the shim-library holder cannot be
created). The host replaced both public entry points: `hle_offline.c:101`
`nn::bcat::Initialize` is an empty body, `hle_offline.c:102`
`nn::bcat::MountDeliveryCacheStorage` is `return RES_FAIL`. So the sdk's global is never initialized
and its storage handle stays null - while `EnumerateDeliveryCacheDirectory` was left to run for real.
Main imports 20 bcat symbols, of which exactly these three are hooked; slot 538 is the first one the
pump reaches.

**The save is not involved (checked).** `save:/System_65535` opened to fd 344 and the file is right
there: 2048 bytes in `/data/user/0/com.nx.android/files/save/01004BE012954000.work/System_65535`, 2048
in the committed `.../01004BE012954000/System_65535` beside `Game_0` (204800). `System_65535` is Unity's
own name for system (not a slot) save data, the open succeeded, and no fs call follows it before the
abort - the death is a bcat call, resolved from the GOT slot, so no save-data field is missing.

Proposed fix (file / function / line): `nxnative/dm/host/hle_offline.c`, in the bcat block, one new
`HLE_FORCE` after line 103, next to `h_bcat_Mount`:

```c
HLE_FORCE("_ZN2nn4bcat31EnumerateDeliveryCacheDirectoryEPiPNS0_13DirectoryNameEi",
          "delivery cache directory: nothing was ever delivered", Result, h_bcat_Enum,
          int *count, void *names, int max) {
    (void)names; (void)max; if (count) *count = 0;
    LOG("bcat: delivery cache empty (no entries)"); return RES_OK; }
```

Why this shape: `Mount` already answers "nothing delivered" (RES_FAIL), so an empty directory is the
same story told consistently, and the game cannot tell the difference from a real console that never
received bcat data. The game reads the count at `main+0x3228468` and skips its per-directory loop when
it is 0, so a zero count is a clean path. With the call answered here the sdk's aborting code is never
entered. This is core HLE (every game), which is where the fork keeps such rules - `games/` has no
mechanism for adding an HLE handler, so no game profile can carry it.
Residual risk, to state plainly: `DeliveryCacheDirectory::C2/Open/Read` (main slots 540-544) stay
unhooked and would abort the same way if anything reached them; with a count of 0 the pump's loop is
skipped and this run never reaches them.
Alternative considered and rejected as larger: implementing the bcat delivery-cache IPC (a sm session,
the storage service, the directory service) for data the host does not have.

Evidence, pass/fail discipline: the named call, its GOT slot and its arguments are **proven** from the
patched images and main's own relocation table; the aborted frame and the empty-message abort are
**proven** from the sdk image and sdk's dynsym; that the null storage comes from the two stubs is
**inferred** (the only writers of that field are the two functions the host replaced). Not measured:
whether `nn::bcat::Initialize` and `MountDeliveryCacheStorage` were actually called by the game in this
run (the hooks log nothing today) - the fix does not depend on it, but adding a `LOG` line to both
stubs in the same edit would settle it on the next run.

### 2026-11-26 11:20 The probe switches are written into the pack's env.txt - the measurement is armed and waits for one launch by the player (status: open - this is a measurement, not a fix; only the player can start the game, `am start` is refused for uid 10423; ANSWERED - the player launched, the probe fired once and the entry of 11:08 above names the call)

What was done (data pack only, no engine and no host code touched):

* Backup: the pack's `env.txt` as it was before this edit is kept byte-identical at
  `gamespec/01004BE012954000/orig/env.txt` (md5 `9424327b99dacaeed9c645fa51757b93`, 591 bytes, 7 lines).
* Appended to `../ports/01004BE012954000-data/env.txt` (mtime 11:04, 645 bytes, 11 lines), every existing
  line untouched and in the original order (checked: the first 7 lines are byte-identical to the backup):

```
DM_PROBE=main:32283d0
DM_PROBE_ALL=1
DM_FS=1
DM_DBG=1
```

* Not touched by me: `aoc/` (still all ten, 201-205 and 601-605), `nx2a-data.json` (md5
  `1c59cd15bbc2bf0ecd4ed46303d3d610`, unchanged), `settings.txt` (`rumble=1`, `docked=0`), the
  `DM_VK_DRIVER` row (still `/data/user/0/com.nx.android/files/drivers/Turnip_Gen8_V39/...`, which is the
  driver the two 10:56 runs really used - `log.txt:86` says so; the older note in this file that said
  `DD-Turnip_v0.8.0` was restored is stale).

Line format re-verified in the source before writing (this is the part that could waste a launch):

* `nxnative/dm/android/front_player.c` `env_file()`: a line is skipped if empty or if it starts with `#`,
  trailing `\n`/`\r`/spaces are trimmed, the line is split at the **first** `=`, and both halves go to
  `setenv` - so `KEY=VALUE`, one per line, no quotes, no spaces around `=`, no leading `export`.
  A simulated parse of the edited file yields exactly 10 `setenv` calls, the 6 original ones plus the 4 new
  ones (the `#` comment is skipped as before).
* `DM_PROBE`'s own value: `probe.c` `probe_install()` splits at `:`, looks the module up **by name** in the
  loaded-module list (`main` is the name the backtrace prints, and `probe_install()` runs after
  `load_modules()` in `main.c:104`), and reads the offset with `strtoull(c+1, 0, 16)` - **base 16, so
  `32283d0` is `0x32283d0`; a `0x` prefix is allowed but not needed**. A comma makes a second probe.
  Syntax errors do not silently no-op: they `die()` with `DM_PROBE format: module:offset` /
  `DM_PROBE: no such module`, and a failed code-page `mprotect` dies with `probe mprotect` - all three are
  single lines in `log.txt`, so a bad launch is recognisable instead of blank.
* The four names are real settings: `nxnative/dm/settings.tsv` has `DM_DBG` (23), `DM_FS` (39),
  `DM_PROBE` (192), `DM_PROBE_ALL` (193). All four are read by presence/value only
  (`getenv(...) != NULL` in `main.c:43-44`, `probe.c:126`), so `=1` is the right value.
* The probe mechanism is really inside the runtime the phone runs: the installed
  `runtimes/01004be012954000/libdmplay.so` (2312864 bytes, the same binary the log's
  `libdmplay.so+0x1ab1d8` frame belongs to) contains the strings `DM_PROBE format: module:offset`,
  `PROBE %s #%u`, `original instruction`; `dm/android/build.py:92` compiles the whole `host/*.c`
  (probe.c included) and `compat/include/mach/mach.h` supplies the Mach shims it needs.
* The probed instruction is safe: at `main+0x32283d0` the image has `mov x0, x28` (not PC-relative, and
  the trampoline's borrowed x16 is set by the PLT stub only two instructions later); the neighbours are
  still not probeable - `main+0x32283dc` is the `bl` and `main+0x32283e0` the `cbz`.

What the probe is expected to reveal, in the order the log is read after the launch:

1. `[dm] PROBE main+0x32283d0 #N [<t>.NNNNs] T=<thread>` blocks - one per pass of the status pump; the
   **last block before `Break#1`** carries x0 (the object, whose first word is a vtable the host prints as
   `main+<offset>`), x1 (the pointer/path handed on), `lr`, x8 and a backtrace, and with `DM_PROBE_ALL` also
   x9-x18. The strings the host prints beside x0/x1 name the class and the argument of the nnSdk call at
   `main+0x32283dc` - that is the fact this whole case is missing.
2. `fs open ...`, `fs ... not found: ...` lines (`DM_FS=1`, `hle_fs.c:398/714`) between `fs mount save` and
   the abort - a *missing* file would move the fix back into the pack.
3. `[guest] ...` lines (`DM_DBG=1`, `hle_svc.c:306`) - the SDK's own message, if this abort ever has one.

What is NOT expected and must not be mistaken for a cause: `[RED] setting DM_... is not in
nxnative/dm/settings.tsv` (env_file uses plain `setenv`, so this cannot appear for these four), and a
flood of `PROBE` blocks (the pump may run once, or a few times; a flood still only matters for its last
block). If the launch dies within a second with a `DM_PROBE`/`mprotect` line, the probe itself failed -
report that line and nothing else needs re-deciding.

The fix is still not written: it belongs where the name points (a host HLE handler that returns what the
SDK rejects, a pack file, or a profile switch for a service the host cannot emulate). This entry is the
measurement that names it.

### 2026-11-26 11:05 The abort is inside nnSdk, entered from one imported call the game makes right after the save mounts - the DLC count is refuted, the missing piece is that call's name (status: open - ANSWERED by the entry of 11:08 above, which names it `nn::bcat::EnumerateDeliveryCacheDirectory`; kept for the record. approved by the player ("确认修复") and armed: the four switches are in the pack's `env.txt` since 11:20, the launch is the player's. See the entry above)

Symptom: on the phone the game boots for about 46 s (black, no title screen), then quits by itself -
the host exits the process with `_exit(42)` because the guest asked for a fatal abort. Nothing is
shown to the player. Two runs of 10:56 do exactly this: `Break#1 reason=0 Result=0 svc at sdk+0xfc4d0`
at 45.995 s (`log.txt`) and at 226.759 s (`log.prev.txt`), same `bt:` line in both.

Cause (what the evidence now carries, and how sure it is):

* **Not the add-on content table.** Measured, both runs: `aoc: reporting 10 add-on contents
  {201,202,203,204,205,601,602,603,604,605}` at 45.808 s / 226.587 s - all ten, the count the manifest
  declares. The same panic follows. (High confidence.)
* **The aborting code is not the game's own: it is nnSdk's.** The frame above the panic,
  `main+0x32283e0`, is the *return address* of a call made at `main+0x32283dc`:
  `mov x0, x28 / mov x1, x24 / mov w2, #0x64 / bl main+0x3814520`. `main+0x3814520` is not game code
  but a linker-style PLT stub in main's own image
  (`adrp x16, #0x60be000; ldr x17, [x16, #0xa70]; add x16, x16, #0xa70; br x17`, i.e. GOT slot
  `0x60bea70`; the stub table starts at `main+0x3812360`, +0x10 per entry, GOT base `0x60bd998`, so
  this is import #~539 of main). The bt's next frame is `sdk+0x18423c`, i.e. **that import resolved into
  the sdk module**, so the game called an nnSdk entry point and nnSdk itself decided to abort.
  (High confidence: the same stub table explains the two known-good call sites the host prints for the
  audio service, `main+0x33521ac -> bl main+0x3813200` and `main+0x33526dc -> bl main+0x38143a0`.)
* **The SDK side is its silent fatal-abort path.** `sdk+0xfc4d0` is the `svcBreak` wrapper (it
  tail-branches into the rewriter's gate region), `sdk+0x187ca8` is the `udf #0` that the compiler puts
  after a *noreturn* import call (`bl sdk+0x520730` at 0x187ca4, with x0 = x1 = x2 = one and the same
  pointer into sdk's rodata and w3 = 0), and `sdk+0x54e10/0x54ed8/0x54f70` sit in the variadic
  message/abort formatting code. The one and only thing this abort passes is an **empty message**, which
  is why the log carries no text at all and why `Result=0`. So it is not an app assertion with a file
  and line; it is nnSdk giving up with no diagnostic. SDK: `nnSdk-9_3_1-Releas` (log 42.621 s).
  (High confidence on the shape, no symbols needed.)
* **What the game was doing there.** The containing function starts at `main+0x32281d0` (163
  instructions, `sub sp, sp, #0x120`), takes an object in x0 with fields at `+0xef0`, `+0x2668`,
  `+0x2688`, makes **no call except PLT imports** - two clusters, #~198-203 and #~534-541 - and
  decodes Horizon result codes into small state values stored in those fields: `desc == 0x7a`,
  `module == 3 && desc == 0` (0x600), `module in 0x1e..0x27`, `0x67a`, and it writes 1 / 9 / 0xd / 0xe /
  0xf as states. That is an app-level *status pump for one service* (poll, decode the result, set a
  state), not a boot or loader routine; the aborting call is `f(object, pointer, 100)`. Which service
  it pumps cannot be named without symbols - it is the one hole left. (Medium confidence: inferred
  from code shape, not from names.)
* **Timing, for the record:** audio out 45.639 s, add-on contents 45.808 s, save mount 45.872 s,
  abort 45.995 s. Nothing is logged between the mount and the abort, so the host was not asked for
  anything it refused (`stubs=0`, no `UNIMPL`, no `[RED]`); whatever the guest objected to is its own
  conclusion about what it got back.

**The earlier black screen is not a second failure - it is this same boot sampled while the app was in
the background.** That run (10:48) presented 4200 empty frames and its last lines are the host's own
`[hold]` / `graphics suspended`; it never reaches audio, AOC or the save mount, i.e. it sits *earlier*
in the same sequence than the panic of the two foreground runs, which walk through all three in 240 ms.
With the same pack and the same driver the foreground runs get past that stage every time, so a
thread genuinely parked there is not supported by the two fresh logs. What is left as a difference is
the pipeline cache (that run rebuilt `vk_pipeline_cache.bin` from scratch): it makes the boot slower, it
does not decide between audio, AOC and the save mount. Confidence: medium-high that it was one path,
not two; it does not change the next step, and the black-screen entry's thread-table launch is
superseded.

Next measurement - **one launch, one file, no code change**. Append these four lines to
`/data/user/0/com.nx.android/files/ports/01004BE012954000-data/env.txt`:

```
DM_PROBE=main:32283d0
DM_PROBE_ALL=1
DM_FS=1
DM_DBG=1
```

Why this and why it is safe (all checked in source, not assumed):

* `nxnative/dm/android/front_player.c:743-752` reads the pack's `env.txt` line by line and sets every
  `KEY=VALUE` with `setenv` - there is no scope filter, and an unknown `DM_` name logs
  `[RED] ... no row in settings.tsv`. `DM_PROBE` has a row (`settings.tsv:192`), so it is accepted.
* `probe.c:probe_install()` is called from `main.c:104` at start-up, the Android host compiles the file
  (`nxnative/dm/host/Makefile:19`, `SRC=... probe.c ...`) and the Darwin compatibility layer it needs
  is in the tree (`nxnative/dm/android/compat/darwin_compat.c`); module-relative addresses are handled
  (`DM_PROBE` takes `module:offset`), which matters because main's base moves from run to run.
* The address obeys the probe's two rules: `main+0x32283d0` is `mov x0, x28` - not PC-relative, and
  x16 is dead there (the PLT stub sets it two instructions later). The obvious neighbours may not be
  probed: `main+0x32283dc` is the `bl` itself and `main+0x32283e0` is a `cbz`, both PC-relative.
* `probe.c`'s filter suffixes are not needed; every hit prints as one block with the guest thread,
  x0-x8 and x19-x23, the *strings those registers point at*, the return address and a backtrace, and
  runs the original instruction from a trampoline.

What the player does: start the game, keep it in the foreground for a minute until it closes itself,
then hand the log back (`log.txt` in the pack folder; the previous one moves to `log.prev.txt`).

What that log is read for, in this order:

1. the **last** `probe main+32283d0` block before `Break#1`: the strings x0/x1 point at name the object
   and the path/name the game handed to the nnSdk call; with `DM_PROBE_ALL` the arguments behind it too.
   If x0 is an object, its first word is a vtable that the host prints as `main+<offset>` - that names
   the class, and through it the service.
2. the `DM_FS=1` lines between `fs mount save` and the abort: which save or romfs file the SDK opened
   when it gave up (a *missing* one would move the fix back into the pack, like the DLC folders were).
3. any `[guest]` line (`DM_DBG=1`): the SDK's own message, if this abort has one after all. If none
   appears, the abort really is message-less and step 1 is the answer.

Then, and only then, the fix: it belongs where the name points - a host HLE handler that returns
something the SDK rejects, a pack that lacks a file the save path needs, or (if the call is a
service the host cannot emulate at all, e.g. an online one) a profile switch of the kind
`online_sdk 1` / `DM_ONLINE_SDK=1` for the games whose online SDK the host refuses. Do **not** revert
the packer fix, and do not touch the provisional profile's memory keys: no `SetHeapSize` is called in
this run either (`[mem] alias region mapped 1.25 GB (application pool 3.21 GB)`, no `OOM`, no heap
line).

How the offsets were resolved (so the next case can do it in one step): `log.txt`'s `main+0x...` /
`sdk+0x...` are the module offsets, and they are the offsets of the images in
`work/01004BE012954000_build/android/patched_v1/main.patched.bin` and `sdk.patched.bin` (checked on
known call sites). With `capstone` (`pylibs/capstone`) one can disassemble at any offset and follow
`bl` targets; main's import PLT is at `0x3812360 + 0x10 * i` with GOT slots from `0x60bd998`.

### 2026-11-26 The game panics itself at the end of boot, right after it enumerates the DLC and mounts the save (status: not fixed - the AOC table was this entry's hypothesis; the packer fix is applied and kept, but the two runs of 10:56 show the same panic with all ten DLC served, so it is not this crash's cause)

**Fix phase, 2026-11-26 10:43 (player confirmed with "确认修复").**

What changed:
* `$NX2A_REPO/porter/datapack.py` - `link_tree()` now `mkdir`s the directories it walks (and its `dst`),
  not only the files' parents, so an add-on content package that is a folder with no files at all
  survives into the pack. Original kept at `orig/porter/datapack.py`, the fixed file at
  `files/porter/datapack.py`, the diff is those three lines.
* The pack was rebuilt with the fixed tool (the porter's own CLI, the app's options: `--app`,
  `-l zh-Hans`, `--experimental`, `NX2A_RUNTIMES` folder, the Turnip driver), 10:43:28-10:43:45, all
  stages reused from the caches: **47 files**, `aoc/` holds 10 directories, `nx2a-data.json`
  `dlc` = the same 10, `parts.aoc.key` unchanged (`3997ad43...`: it hashes files, so the three empty
  folders do not disturb a sibling install's seeding).
* Two rows the rebuild wrote differently were put back to the values the crashing runs had, so the
  next launch differs from them in the DLC list only: `env.txt`'s `DM_VK_DRIVER` (the app's own
  `/data/user/0/com.nx.android/files/drivers/DD-Turnip_v0.8.0/libvulkan_freedreno.so`, not the bare
  `libvulkan_freedreno.so` the CLI writes) and `settings.txt` (`rumble=1`, `docked=0`).
* Lost with the rebuild, because the packer rewrites the pack folder whole: the old `log.txt` and
  `log.prev.txt` (their crash lines are quoted in this file), and the runtime's
  `vk_pipeline_cache.bin` / `vk_pipelines.bin` (the next run rebuilds them, so its first seconds are
  slower than usual).

Step 1 of the plan (the `DM_AOC_OWNED=0` A/B) **could not be run by the agent**: it needs a game
launch, and only the app's UI can start one (see Current state). Instead of an untested guess, the
player's next launch is the *positive* test of the same variable - the pack now reports the ten DLC
its own manifest declares, which is the state the fix has to produce; a boot settles both questions
and a repeat panic refutes the AOC table just as `DM_AOC_OWNED=0` would have. The pure negative
control is prepared beside this file: copying `env.txt.aoc-off` over the pack's `env.txt` makes the
host report no add-on content at all, if that is wanted first or after a repeat panic.

Verification so far (no launch): `link_tree()` run on a test tree with an empty directory keeps it
(`empty_root_sub` present in the copy, files 2 / 6 bytes unchanged), which is the code path the pack
build took to produce `aoc/202-204`.

**Verdict 2026-11-26 11:05: refuted (measured, not argued).** With the fixed pack both runs log
`aoc: reporting 10 add-on contents {201,202,203,204,205,601,602,603,604,605}` - the table the game is
served now equals the ten its manifest declares - and the same `Break#1 reason=0` / same `bt:` line
follows, 123 ms after the save mount instead of 127 ms. The DLC count was the only guest-visible
inconsistency known at the time, and it was not what the guest objects to. See the entry of 11:05 for
what the abort actually is. The packer change (`link_tree()` keeping empty directories) stays: it is
a real defect of the porter, it is verified (10 of 10 served), and any title whose DLC package is a
marker only loses DLC the same way. The `env.txt.aoc-off` negative control is no longer needed.

What is still unproven: that the game objects to the add-on content table. The host serves the empty
mounts fine (`hle_fs.c:459-475`: `MountAddOnContent` mounts any existing directory, an empty one is a
RomFS with only its root entry), so a boot would not be an artifact of a refused mount.
Symptom: the game closes within ~4 s of launch, before the title menu. On the phone that reads as
"crash immediately on launch". It renders first: 66 frames are presented before it goes.

Cause: the crash is a *guest-side fatal panic, not a host fault*. The last two lines of both logs are

```
204.726s Break#1 reason=0 Result=0 svc at sdk+0xfc4d0
bt: sdk+0x54e10 sdk+0x54ed8 sdk+0x54f70 sdk+0x187ca8 sdk+0x18423c main+0x32283e0 sdk+0xcfb48 sdk+0xd4314 libdmplay.so+0x1ab1d8
```

Read with the crash-report format: this is `svcBreak`, not a signal. `reason=0` is
`BreakReason_Panic` (`hle_svc.c:296-302`: the host logs `regs[0]`, which is the reason, and reads
`Result` out of the pointer the guest passed; `Result=0` means the guest passed no result code). The
backtrace is innermost-first and its last frame is the host's own thread entry
(`libdmplay.so+0x1ab1d8`) - the full chain is host entry -> `sdk+0xd4314`/`sdk+0xcfb48` (the SDK's
thread runner) -> **`main+0x32283e0`, the game's own code** -> `sdk+0x18423c`/`sdk+0x187ca8` (the SDK
abort path) -> the three `sdk+0x54e**` frames (the panic itself). So a game-created thread running the
game's own code called the SDK's fatal abort deliberately. Nothing faulted; the game decided it could
not continue.

The host was not asked for anything it could not do. That rules out, with proof, the usual causes:

* **Not memory / the provisional profile.** This was the first suspect and it is wrong. The guessed
  `mem_alias 0x118000000` (4.375 GB) really does leave only a 128 MB heap region
  (`mem_layout.py`: heap `0x138000000`-`0x140000000`), which is the shape of upstream #303. But the
  game never uses that heap: `hle_svc.c:158` logs `SetHeapSize OOM: req ... > cap ...` on a refusal
  and `:170` logs `[mem] heap ... GB (heap region ...)` on any growth, and **neither line is in the
  log at all** - the game makes no `SetHeapSize` call. It runs entirely out of the 4.375 GB alias
  window, like Pokémon Legends: Z-A: `AllocateAddressRegion +0xc9400000` (3.14 GB) was granted, "region
  ends up to +4.14 GB of the alias region (4.38 GB)", and only `alias region mapped 1.25 GB
  (application pool 3.21 GB)` is used at the end. No refusal, nothing exhausted.
* **Not an unserved Horizon service.** `stubs=0`, no `UNIMPL` line, and no
  `[RED] sf: the game connects to service X itself` line - the marker that names a service the host
  does not serve. All three `nn::aoc` imports the game has (`CountAddOnContent`, `ListAddOnContent`,
  `GetAddOnContentListChangedEvent`) are hooked in `hle_misc.c`, and so are
  `fs::MountAddOnContent`/`QueryMountAddOnContentCacheSize` in `hle_fs.c`.
* **Not the shared font** (#287/#311): there is no `SIGSEGV` and no `x1=0x25a1`.
* **Not shaders or pipelines**: `prewarm: 291 of 291 pipelines`, no `FATAL NVN command memory`, no
  `vkAllocateMemory ... failed`.
* **Not disk**: 24 GB free, and the pack is read-only at run time.

The one defect that is provable from the artifacts, and that sits exactly at the stage where the game
dies, is the **add-on content table: the pack declares 10 DLC and serves 7.**

* `nx2a-data.json` (and `aoc.key`) say **10** DLC: 201-205 and 601-605.
* The pack's `aoc/` folder holds only **7**: 201, 205, 601, 602, 603, 604, 605.
* The run log agrees with the folder: `aoc: reporting 7 add-on contents {201,205,601,602,603,604,605}`.
* In the build's own extract (`work/01004BE012954000_build/aoc/`) all ten directories exist, but
  **202, 203 and 204 are completely empty** - those three DLC carry no files in this dump.

The packer is what loses them: `porter/datapack.py:134` builds the `dlc` list in `nx2a-data.json`
from the *source* tree (`aoc.iterdir()`, which sees 10), while the copy into the pack goes through
`link_tree()` (`datapack.py:43`), which walks `os.walk` and creates **only files** - it never creates
a directory, so the three empty DLC folders vanish from the pack. The two numbers can therefore never
agree, and the game is told at boot that it owns 7 add-on contents when its own data and the pack's
manifest both say 10.

This is the leading trigger and it is the one thing at that exact point in the boot sequence: the
panic comes 195 ms after the AOC enumeration and 127 ms after the save mount, with nothing else in
between. It is not yet *proven* that the DLC count is what the game objects to - the honest statement
is that the host served every call it was given, and the only guest-visible inconsistency at that
moment is the AOC table.

Evidence (files under the data pack unless a path is given):
* `log.txt:192-193` / `log.prev.txt:192-193` - the identical `Break#1` + `bt:` pair in both runs.
* `log.txt:190` - `aoc: reporting 7 add-on contents {201,205,601,602,603,604,605}`.
* `log.txt:191` - `fs mount save: -> .../01004BE012954000.work` (the last thing logged before the panic).
* `nx2a-data.json` - `"dlc": [201,202,203,204,205,601,602,603,604,605]`, vs the 7 directories in `aoc/`.
* `$NX2A_REPO/nxnative/dm/host/hle_misc.c:22-32` - `aoc_load()` builds the owned list from the numeric
  subdirectories of `DM_AOC_DIR`, capped at 64; whatever reaches `aoc/` *is* the owned list.
* `$NX2A_REPO/porter/datapack.py:43` (`link_tree`, files only) vs `:134` (`dlc` from the source tree).
* `$NX2A_REPO/nxnative/dm/host/hle_svc.c:296-302` - how to read `Break#`/`bt:`.

Proposed fix, in the order it should be done:

1. **Measure before changing anything (no code, one run).** The host already has the switch for this:
   `DM_AOC_OWNED=0` in the pack's `env.txt` makes `aoc_load()` report **no** add-on content at all.
   * If the game then boots past this point, the AOC table is confirmed as the cause and step 3 is the
     fix.
   * If it panics identically at the same `main+0x32283e0`, the DLC table is cleared and the next
     measurement is the abort itself: `DM_PROBE`/`DM_SVC=1` around `main+0x32283e0`, to catch which
     call the game examines in the instructions just before it calls `sdk+0x18423c`, and
     `DM_WATCH=4` for the guest thread list at the moment of the panic.
2. If step 1 confirms it, the smallest true fix is to make the game see the ten DLC it owns: the
   packer must carry empty directories, i.e. `link_tree()` in `$NX2A_REPO/porter/datapack.py` should
   `mkdir` the directories of `os.walk` (not only write files), so `aoc/202`, `aoc/203` and `aoc/204`
   exist in the pack and `aoc_load()` reports 10. That fixes the class, not just this game: any title
   whose DLC package is a marker file only is losing DLC the same way.
   A narrower alternative - repacking this game by hand with the three directories created - would
   test the same thing without touching the porter, and is worth doing first because it needs no
   rebuild of the tool.
3. Do **not** change the profile's memory keys for this crash. The 128 MB heap region is real but
   unused here (`no heap check` in the build is why it is a guess); it should be sized properly when
   `SetHeapSize` is actually reached, and #303/#468 are the reference, not the fix for this symptom.

### 2026-11-26 The screen is black: the game runs and presents, but it draws one quad and its boot stops before the audio out, the add-on content list and the save mount (status: open - superseded by the entry of 11:05; the thread-table launch it asks for would now be taken on a game that gets past that stage)

**This is the entry the player's black screen belongs to. It changes no code: it is one launch with the
host's own live probe, then the fix that the probe names.**

Symptom: on the phone, the game's picture stays black and nothing happens; the app is fine, the run is
not killed, there is no error on screen. The run longer than any earlier one (153 s in the log),
4200 frames at the 30 fps the game asks for, no drop.

What the black screen **is** (proven from the log, not guessed):

* The host is presenting, and it presents every frame: `presents shown 4199, no image 0, never drawn 0`
  (`log.txt:295`), `on-screen up to frame 4200: 300 frames, dropped 0` (`log.txt:299`).
* Nothing is being drawn *into* those frames. The guest submits exactly **one draw call per frame**
  (`replay up to present 4200: draws 4200 ... most draws in one pass 1`, `log.txt:295`; frame 1's NVN
  call table at `log.txt:143` has `CommandBufferDrawElementsBaseVertex=1`),
  only **2 Vulkan pipelines** exist after 4200 frames, `prewarm: 0 pipelines recorded` (`log.txt:137`),
  the GPU is busy 0.12 ms a frame, and the whole run registers **8 images / 34 MB of textures**
  (`log.txt:250`). A title screen, a logo or a loading ring would be tens of draws and hundreds of
  textures. So the picture really is empty, not "dark", and not a shader or pipeline miss: **0 draws
  were skipped for a missing program, target or pipeline**, and no `[RED]` line about shaders exists.
* Therefore the black is **guest-side**: the host renders faithfully what the game submits. This is not
  the swap-chain format line, not the driver, not the frame pacing, not the resolution.

What the run did **not** do, which is the real finding - compare with the crashing run (quoted higher up
this file), which reached all three of these within its first seconds and then panicked:

* no audio out opened - the only `audio` lines in the log are the host's own suspend/resume
  (`log.txt:262`, `:266`, `:308`).
* no add-on content query - there is **no** `aoc: reporting N add-on contents` line anywhere in the 309
  lines, so the game never called `ListAddOnContent` in this run at all.
* no `fs mount save` line.

So the 10-DLC fix has **not been proven to cure the panic**: the game no longer reaches the code that
panicked. It now stops earlier, in engine start-up, between the window being created (766.25 s) and the
engine's audio init. The renderer keeps presenting an empty frame while that stage never completes,
which is exactly a boot thread parked on something that never returns.

Cause: **not proven yet - and it cannot be proven from a log that carries no host error.** The host was
not asked for anything it refused: `stubs=0`, no `UNIMPL`, no `[RED] sf:` line, no refused
`SetHeapSize`, no `vkAllocateMemory` failure, no `[RED] audren`. That leaves two shapes, which one
measurement tells apart:

1. **a guest thread is parked on a wait that never fires** (an SDK/Horizon event the host acknowledges
   but never signals, or a thread/join the host never wakes) - the renderer thread keeps running,
   which is why the frames keep coming. This is the leading shape: the frames continue at a flat
   0.6-0.7 ms of work, i.e. one thread is looping over nothing while another never returns.
2. **the game is legitimately in an empty "loading" state and the load never progresses** (a RomFS
   read, a worker job). Weaker: the main-thread work never rises above 0.7 ms, so nothing is loading.

Both are decided by the guest thread table, which the host can print live without a restart.

Evidence (all in the pack's `log.txt`, 309 lines, the only run since the rebuild):
* `log.txt:295` - one draw, one pass, 0 skipped, `pipelines 2`, `presents shown 4199`.
* `log.txt:250` - `images: 8 live, 34 MB of textures`: no assets are loaded.
* `log.txt:299` - `brightness -1.00` (the host read no display brightness, so it cannot tell the player
  the picture is dark or black either way - the frame has to be captured).
* `log.txt:137` / `:139` / `:144` - the renderer's own setup works: the targets are made and the
  prewarm has nothing to record (`vk_pipeline_cache.bin` was rebuilt from 1008 to 402 KB in this run,
  so the cache being empty at the start is not a failure).
* `log.txt:149-151` - the swap chain and the one `[RED]` line of the run (the older "too light" entry).
* absence of `aoc:`, `fs mount save:` and any audio-open line - `grep -anE "aoc|fs mount save|audio"`.
* `log.txt:307-309` - the run ends with `[hold]` / `graphics suspended`, **not** with a `Break#`/`bt:`
  pair (both are absent: `grep -cE "Break#|bt:"` = 0). The panic is gone.
* `events.jsonl` - the last `process_exit` is ts 1795689611932 = **10:40:11**, i.e. *before* the pack was
  rebuilt (10:43) and before this run began (~10:45:33 by the log's own clock, ended 10:48:06). It is an
  earlier run's exit; this run has **no** exit event, so the process is still alive.
* The driver did not change under this run by accident: `env.txt` pins
  `/data/user/0/com.nx.android/files/drivers/DD-Turnip_v0.8.0/libvulkan_freedreno.so`, and the log says so
  (`[vk] Vulkan driver libvulkan_freedreno.so through adrenotools ... DD-Turnip_v0.8.0/`, `[vk] driver
  turnip ... Mesa 27.0.0-devel`). The pack's own shipped copy `drivers/libvulkan_freedreno.so` is the
  **same binary** (md5 `61226f2c...` both), so the app's driver selection and the pack's driver agree.
  A confound does remain and is written down here so it is not forgotten: the crashing runs' driver
  cannot be read any more (their `log.txt` went with the rebuild), and `Turnip_Gen8_V39` and
  `DD-Turnip_v0.8.0` are both installed - **so "the panic stopped" and "the driver changed" cannot yet
  be told apart either**; the DLC table is unproven as the cure, not refuted.

Proposed next step - **measurement only, no code change, one launch by the player**:

1. Launch the game as it is and **keep it in the foreground** on the black screen. The host polls
   `/data/user/0/com.nx.android/files/ctl-01004BE012954000.txt` (`log.txt:56`, `hle_hid.c:132-160`), and
   while the game is black I append three lines to it:
   `threads` (every guest thread: its wait and its backtrace - this is the one that names the cause),
   `passdump 1` (the single pass of the empty frame: its target, viewport, program and clear),
   `shot /data/user/0/com.nx.android/files/nx2a/gamespec/01004BE012954000/shots/frame_black.png`
   (the frame itself, which turns "the player says black" into "every pixel is 0" with `shot.py stats`).
   The probe was tried against the suspended run and could not work: a backgrounded game stops answering
   the file (nothing appeared in the log), so this needs the game in front.
2. Read the thread table:
   * A thread parked in an HLE wait names the subsystem - then the fix lives in that handler, e.g.
     `$NX2A_REPO/nxnative/dm/host/hle_audren.c` (the upstream's second-renderer / renderer-event cases
     `#486`, `#148`, `#436`), `hle_misc.c` (aoc), `hle_fs.c` (save/RomFS), `hle_oe.c` (focus).
   * A guest spin (no host frame in the backtrace) means the game's own limiter/loader - then the fix is
     a rewriter patch, not the host.
3. If the thread table is inconclusive, the same launch answers the next question with `hlecount <file>`
   twice, 10 s apart: what one action calls (`DM_HLECOUNT`), diffed, shows the HLE call the game stopped
   making. That is the boundary it is stuck at.
4. Only then, the A/B that the last fix phase prepared: copy `env.txt.aoc-off` over the pack's `env.txt`
   (`DM_AOC_OWNED=0`) and launch again. If the boot then gets *further* than the black screen, the ten
   add-on contents are the trigger of the stall as well; if it stalls identically, the DLC table is out
   of the picture for this symptom.

Do **not** "fix" this by touching the profile's memory keys, the driver, the resolution factor, or
`settings.txt` (`docked=0`, `rumble=1` are the handheld values the crashing runs had, and docked mode has
its own flip bug that does not apply here).

Why the older "too light" entry is not this: the swap-chain format line only chooses which 8-bit surface
format the host blits into (`gfx_vk_present.c:181-182`); the wanted format comes back as 0
(`VK_FORMAT_UNDEFINED`) only if the game frame's meta has no colour-space pick, so the host picks
`R8G8B8A8_UNORM` (37) itself and the blit copies the bytes as they are. A wrong format can lift or drop
the brightness, it cannot empty a frame - and this run's frames are empty by draw count, not by colour.
The two entries should be solved in this order: content first (here), colour afterwards.

### 2026-11-26 The picture is too light, and the window texture format was not matched (status: open)
Symptom: the one and only `[RED]` line in the run, at 201.938 s:
`[RED] [vk] the surface offers no format 0 for the window texture: its picture is lighter`.
Cause: still open. The game asked for swap chain format `0x25` (`WindowInitialize swap chain 3
textures, interval 2, first 1920x1080 format 0x25`) and the Android surface offered no format to match
it, so the host picked one itself. Evidence: the line above, plus
`swapchain 1080x2376 format 37, 4 images, pre-rotated` (the host created 4 images where the game asked
for 3, for the pre-rotation). This is a colour-space mismatch, not the crash - the game panics with
`reason=0` long after the swap chain is up and it renders 66 frames.
Proposed fix: none proposed yet; it belongs with the picture, after the game runs. Collect it with
`grep -aF "[RED]" log.txt` on the next run to see whether it is the only kind.

## Upstream search
- 2026-11-26 12:25 (fix phase) the knowledge base first: `kb_search.py "shaders missing at run time captured shaders port again"` -
  nothing in the distilled corpus for that phrasing, and `--local "captured shaders"` shows only this case's own black-screen entry.
  The rule this round follows is the one the references already state for this symptom (`shader-split.md` "Shaders are missing at
  run time", `device-findings.md` "capture them, then port again") and it matches what the tool does: `pipeline.shaders()` feeds
  `<build>/android/captured_shaders/*.bin` to `shader_vk.py --capture`, and `pull_captures()` (under `--install`) is what fills that
  folder from the device. No GitHub query: `tools/upstream_pr.py` is not present in this install, as recorded on 11:30.
  Nothing upstream needs this round - it is the second port the engine already documents, not a new rule.
- 2026-11-26 11:30 the knowledge base first (`kb_search.py --local "crash"`, `--docs "sigill"`, `--docs "mutex"`,
  `--docs "torn down|destroyed while|thread exit"`): no case on this phone, no PR row about a `pthread_mutex_unlock`
  SIGILL or an unlock-after-free ordering; the sections that matched are the crash-report format and the thread-state
  reading, which is what the diagnosis above uses. `tools/upstream_pr.py` is **not present in this install**
  (`$NX2A_HOME/tools` holds only `dmsh_xlate`), so no GitHub query could be made this round - the KB's 387-PR corpus
  is the substitute, and it has nothing for this signature.
- 2026-11-26 11:25 no search made this round, and none is needed: nothing was diagnosed and nothing was
  fixed, the round only arms two rows the host already documents (`settings.tsv:53-54`) and one ctl token
  (`hle_hid.c:156`). The applicable upstream material for "the frame loop runs but the boot step never
  arrives" was already read on 11:18 from the knowledge base (`kb_search.py --local "boot stalls before
  audio, empty frame"` and `"game boots to black screen one draw per frame never reaches title"`: nothing)
  and the reference rows `#486`/`#403` (a second audio renderer whose event is never signalled) do not apply:
  this run opens no audio at all, so there is no renderer to wait on.
- 2026-11-26 11:18 no new GitHub search: the question changed from "which call aborts" to "which boot step
  is never reached", and that is answered by a device measurement (`DM_IMPORTS`, `hlecount`), not by an
  upstream entry. The knowledge base was searched again first (`kb_search.py --local "boot stalls before
  audio, empty frame"` and `"game boots to black screen one draw per frame never reaches title"`): nothing,
  locally and in the distilled corpus. Noted for the next round: the 10:56 baseline is gone, so any future
  comparison must keep both logs of a pair (copy them into the case folder before the next launch).
- 2026-11-26 11:12 (fix phase) no new search: the diagnosis had already searched the knowledge base
  (`kb_search.py "delivery cache bcat"`, `--local "bcat delivery cache"`, `"svcBreak Break#"`,
  `--symptom crash` - nothing) and GitHub (`upstream_pr.py`, reachable, nothing). The fix is the fork's
  own offline-HLE rule (`hle_offline.c:99-110`), which the host already documents for `Mount`; this
  case only adds the missing member of the same service. No upstream PR applies.
- 2026-11-26 11:06 the knowledge base first: `kb_search.py "delivery cache bcat"` (nothing) and
  `--local "bcat delivery cache"` (no case of this phone's own). The bcat area is already documented
  in this fork: `hle_offline.c:99-100` says the host has no bcat service and that a failed mount is
  read by a game as "nothing delivered" - this case is the same rule with a missing member (the
  enumerator), not a new upstream problem. No GitHub search was needed for a call name the game's own
  images give; the address, the symbol and the sdk's own abort site all came out of local files.
- 2026-11-26 11:08 searched GitHub through `tools/upstream_pr.py --query "svcBreak panic abort boot
  nnSdk" --include-issues` (GitHub answered, the tool printed "searched GitHub for: svcBreak panic
  abort boot nnSdk": **nothing found**). Also the knowledge base's case index: `kb_search.py
  "svcBreak Break#"` and `"assert guest abort diag" --symptom crash` -> **no case at all**, so this
  shape (a guest that aborts through nnSdk's message-less fatal path) is not in the distilled corpus
  yet; nothing upstream is known to disturb this address. The phone's own local cases
  (`--local "panic"`, `"save mount"`) return only this game's own three entries.
- 2026-11-26 10:55 searched GitHub with `tools/upstream_pr.py --query "black screen game runs one draw
  per frame empty scene" --include-issues` (GitHub answered). Only unrelated hits (FINAL FANTASY
  RESONANCE single-frame dropouts `#136`, Mario Kart World `#153`, Wonder `#2`, and two Ocarina of Time
  issues). **Nothing for a game that presents one empty draw per frame with its boot stopped before its
  audio/AOC/save stage.** Knowledge base first: `kb_search.py --docs "black screen"` (21 sections) and
  `--symptom freeze --docs` were read; the closest rows are `#486`/`#403` (a second audio renderer whose
  event is never signalled - "the game keeps presenting frames but stops drawing the scene"), which is
  the exact shape here but that one has its own `[RED] audren: a second renderer` marker and this run
  has no audio line at all, so it is a reference for the fix, not the diagnosis. `--local` found no case
  of this phone's own with a black screen.
- 2026-11-26 (fix phase) no new search: the diagnosis had already searched the upstream and the
  knowledge base for this panic and found nothing, and the fix here is the porter's own packer, not
  an engine rule. A search for "empty DLC directory pack" would look for a `link_tree` upstream
  change; not made, the phone's network was not needed for a three-line local fix.
- 2026-11-26 searched GitHub through `tools/upstream_pr.py` (reachable; it answered). Queries:
  `shadowverse`, `Shadowverse Champion's Battle`, `svcBreak panic abort launch`,
  `GetAddOnContentListChangedEvent TryWait abort`, `crash right after save mount play statistics`,
  `add-on content count`. **No PR and no issue for this game, and nothing matching this panic.**
- 2026-11-26 searched the knowledge base (`kb_search.py`) first: `--local` had no case files on this
  phone; the case index had nothing for "svcBreak abort assert", for the surface-format line, or for
  a panic-shaped crash. `device-findings.md` has no entry for `Break`/`panic`/`aoc`/Unity at all, so
  this is a shape the knowledge base does not have yet.
- Two merged PRs are adjacent but are **not** this cause, and are recorded here so they are not
  re-chased: shirai91 **#303** (Cardfight!! Vanguard Dear Days 2, "the provisional profile's 4.375 GB
  alias region left a 128 MB heap region", abort `0xd401` at `SetHeapSize`) and shirai91 **#468**
  ("preserve heap in provisional Unreal profiles", a guessed layout that left no usable heap). Both
  are about a refused `SetHeapSize`; this game makes no `SetHeapSize` call at all, so neither applies.
  They remain the reference for sizing this game's heap keys later.

## Timeline
- 2026-11-26 12:25 repack done and verified: 39,440 of 39,440 shaders (was 39,360), all 80 capture keys present in the bundle,
  80 of 80 in the report's expected list, `failed 0`; env.txt back to the pristine 591 B file (0 diagnostic rows); DLC, profile,
  mods and the host binary all unchanged; the player's `settings.txt` restored; one launch is what is left.
- 2026-11-26 12:22 fix phase started (player confirmed): the 80 captures copied from the pack into the build folder's
  `android/captured_shaders/` (that folder is the translator's input, so no flag is needed); evidence preserved first - both
giant logs digested into `logs-2026-11-26-repack/` and deleted (24 G free now); repack running.
- 2026-11-26 12:20 quality pass (read-only): 33 min run, no crash, 30 fps until 2,264 s then 24.2 fps, 80 shaders missing
  from the bundle with their draws skipped, 595 pool drops of 25-113 ms, audio and memory clean; one re-port proposed.
- 2026-11-26 11:47 measurement armed (no code, no runtime, no profile): `DM_CRASH_TOMBSTONE=1` and `DM_THR=1` appended to
  the pack's `env.txt` (696 -> 726 B, 11 lines, md5 `547cac16...`). Before writing, both names were re-read out of
  `settings.tsv` (lines 21 and 250, tabs), both readers out of the source (`crash.c:239` `atoi`, `main.c:43` `!!`), the
  hand-off block at `crash.c:236-244` line by line, and the two strings out of the **installed** `libdmplay.so` - so the
  switches are live in the binary that will run, not only in the tree. Also found that the 11:30 plan's claim about the
  pack file is out of date: `env.txt` was not the pristine 591 B file but the 11:25 round's 696 B one; the pristine copy
  is `orig/env.txt` (md5 9424327b...) and this round's arming file is `orig/env.txt.tombstone-armed` (md5 547cac16...)
  beside it. Checked after the edit: 10 `setenv` calls by a simulated `env_file()`, no duplicates or empty values, the
  591 B / 696 B prefixes byte-identical (`cmp`), `aoc/` and `nx2a-data.json` md5 unchanged. Also verified the honest
  limit of the evidence: `/data/tombstones` is not readable by this uid and `ro.build.type` is `user`, so the durable
  reading is the `[dm] CRASH: the signal goes on to the system's handler` line in `log.txt` plus the crash buffer of
  logcat (readable from here). Waiting on one **new** launch by the player, foreground, kept in front until it closes.
- 2026-11-26 11:30 diagnosis round 6 (no code changed): the new `log.txt` is 219 KB against 195 KB for the run before
  it, and the extra is a full run - it passes all four old gates (nnMain 800.662 s, audio 805.30, aoc 10 contents
  805.613, save mount 805.682, bcat empty 805.824) and renders a live scene for 27 s (819+ frames, 19 draws/frame,
  1.75 GB, Wwise audio clean) before a SIGILL at `libc.so+0xbb7d8`. Read the crash dump against `crash.c` /
  `hle_thread.c` (which block is the guest main thread's suspension dump and which is the fault) and resolved
  `main+0x2abd070` / `main+0x297c948` in `main.patched.bin` with capstone: the guest main thread was decoding text,
  i.e. drawing, not aborting. The faulting thread's lr/fp/x19-x22 are all lifted from the float quads printed below
  sp - a smashed frame, hence a branch to a non-entry point, i.e. host code. Next: one `DM_CRASH_TOMBSTONE=1`
  (+`DM_THR=1`) launch, which needs the player and changes no code.
- 2026-11-26 11:25 measurement armed (no code, no engine change): `DM_IMPORTS=1` and
  `DM_HLECOUNT=<pack>/hlecount-exit.tsv` appended to the pack's `env.txt` (backup
  `orig/env.txt.before-hlecount`, md5 equal to the pre-edit file, first 591 bytes `cmp` identical, 8 `setenv`
  calls by a simulated `env_file()`), both names and the `hlecount <file>` ctl token read out of
  `settings.tsv` / `hle_count.c` / `hle_hid.c` first. While arming, the still-running 11:14 process answered
  the ctl file again (`threads`, 1112.916 s, 20400 frames): main thread on its own frame loop's condvar, all
  workers idle - so `hlecount`'s two dumps give the loop's call fingerprint, not a blocked call. Also found:
  `shot` is an empty stub on Android (`android/gfx_common.c:41`), which is why the 698.787 s screenshot wrote
  no file. Waiting on one player launch, which must be a **new** launch (the armed rows are read at start).
- 2026-11-26 11:18 diagnosis round 5 (no code changed): the 11:14 run was read line by line against
  `log.prev.txt` and found to stop **before** the audio out / AOC / save mount; the installed library was
  proven to be the 11:11 build from its `swforce` section size (929 entries vs the backup's 928, and
  `force: 560 hit + 369 unreferenced` in the log); `log.prev.txt` turned out to be the 11:12:48-11:13:00
  run, which did not stop in bcat either but **faulted** (`CRASH sig=11 addr=0x68 pc=main+0x1779d74`); the
  live guest thread table was taken through the ctl file at 698.787 s and shows the main thread inside its
  own frame loop (`main+0x25b30b8`) with every worker idle; the `shot` request was accepted but wrote no
  file. New measurement written (status: pending approval). Both logs of this pair are copied into
  `gamespec/01004BE012954000/logs-2026-11-26-1118/` so a later round can still diff them (the 10:56 pair
  was lost that way).
- 2026-11-26 11:12 fix phase (player confirmed): one `HLE_FORCE` added for
  `_ZN2nn4bcat31EnumerateDeliveryCacheDirectoryEPiPNS0_13DirectoryNameEi` (symbol and slot 538 read from
  main's own mod0 relocations), runtime rebuilt with the NDK and installed to
  `runtimes/01004be012954000/libdmplay.so` (929 `swforce` entries vs 928, the new symbol's string and its
  relocation both inside `swforce`, marker unchanged), pack's `env.txt` restored byte-identical to
  `orig/env.txt`. Original source in `orig/nxnative/dm/host/hle_offline.c`, changed file in
  `files/...`, path in `fix.md`. Status: open until the player's run.
- 2026-11-26 11:08 (this is the phone clock - the earlier entries' times run a few minutes
  ahead of it) the probe run read: the call is `nn::bcat::EnumerateDeliveryCacheDirectory` (main's
  PLT stub 0x3814520 -> GOT 0x60bea70 -> jump slot 538), it is not hooked, and the sdk's own
  implementation aborts at sdk+0x187c90 with three empty strings because the storage the host's bcat
  stubs never create is missing. Save and `System_65535` checked and cleared. Plan written
  (status: pending approval). No code and no file changed in this round; `env.txt` still carries the
  four probe rows.
- 2026-11-26 11:20 probe armed, no code changed: the pack's `env.txt` got the four diagnostic
  rows (backup `orig/env.txt`, md5 checked, old 7 rows byte-identical, `aoc/` and `nx2a-data.json`
  untouched), and the line format / settings rows / probe code were re-verified in source before writing
  (`strtoull(...,16)` offsets, `main` is a loaded module name, the installed `libdmplay.so` carries the
  probe strings). Now waiting for the player's one launch; the log's last `[dm] PROBE main+0x32283d0`
  block before `Break#1` is the answer.
- 2026-11-26 case opened. Read `events.jsonl` (16 `process_exit`, abnormal exit 1) and the build
  history; the port itself is clean (exit 0).
- 2026-11-26 `log_triage.py` said "no crash signature" - checked by hand and found the crash report is
  the `Break#1`/`bt:` pair, which the tool does not match. Both logs end identically, so the crash is
  deterministic and not a poisoned save.
- 2026-11-26 Read the boot to the end: the game reaches 66 frames, opens audio, enumerates 7 add-on
  contents, mounts the save, then panics from its own code at `main+0x32283e0`.
- 2026-11-26 First hypothesis (the 128 MB heap region from the provisional profile, upstream #303) was
  tested against the host source and **ruled out**: no `SetHeapSize` call and no refusal in the log.
- 2026-11-26 Found the provable defect: the pack declares 10 DLC but serves 7, because
  `datapack.py`'s `link_tree()` never creates the empty `aoc/202`, `aoc/203`, `aoc/204` directories.
  Plan written; waiting on the `DM_AOC_OWNED=0` A/B before any code changes.
- 2026-11-26 10:38 fix phase opened (player confirmed). Backed up `porter/datapack.py` into
  `orig/porter/datapack.py`, and the pack's `env.txt`, `settings.txt`, `nx2a-data.json`.
- 2026-11-26 10:41 `link_tree()` fixed to `mkdir` the directories it walks; tested on a tree with an
  empty directory (kept, 2 files, 6 bytes).
- 2026-11-26 10:42 a launch from the agent's shell is impossible: `/system/bin/am` answers
  `cmd: inaccessible or not found` for the app's uid, so the A/B run and the verification run are the
  player's. Noted, not guessed around.
- 2026-11-26 10:43 the port re-run with the fixed tool (all stages reused from cache, 17 s): 47 files,
  `aoc/` has all 10, manifest `dlc` 10, `parts.aoc.key` unchanged. `DM_VK_DRIVER` and `settings.txt`
  put back to the app's own values. `env.txt.aoc-off` written beside this file for the negative control.
- 2026-11-26 10:44 `fix.md` and `files/porter/datapack.py` written; waiting on the player's launch.
- 2026-11-26 10:48 the player's launch: **no panic** (no `Break#`/`bt:`, log ends in a `[hold]`), but a
  black screen. Read the run to the end: 4200 frames presented, one draw call each, no audio out, no
  add-on content query, no save mount - the boot now stops *earlier* than it used to crash.
- 2026-11-26 10:50 the last `process_exit` event (10:40:11) is an earlier run's; this run has none, so
  the process is alive. The driver is the same binary the pack ships (md5 checked); the crashing runs'
  driver is unreadable now, and that is recorded as a confound.
- 2026-11-26 10:52 tried the live probe on the suspended run (`threads`, `passdump`, `shot` through the
  ctl file): a backgrounded game does not answer it. It needs one foreground launch.
- 2026-11-26 10:55 entry written (status: pending approval): the black screen is an empty guest frame
  and a boot parked before the audio out; the next measurement is the guest thread table.
- 2026-11-26 11:00 fresh evidence, two runs of 10:56: **all ten add-on contents served** and the same
  `Break#1`/`bt:` pair at 45.995 s and 226.759 s. The AOC hypothesis is refuted by measurement; the
  packer fix is kept as a real defect fix, not as the cure.
- 2026-11-26 11:03 resolved `main+0x32283e0` and the four sdk frames against the patched images in
  `work/.../android/patched_v1/`: the caller is a PLT-import call, the callee is in the sdk, and the
  sdk side is its silent `svcBreak(Panic, no message)` path in nnSdk 9.3.1. The containing function is
  an app "service status pump" that decodes Horizon result codes.
- 2026-11-26 11:05 the earlier black-screen run is the same boot sampled in the background (`[hold]`),
  not a second failure - the foreground runs pass that stage every time. Its entry is superseded.
- 2026-11-26 11:10 next measurement written (status: pending approval): one probe launch,
  `DM_PROBE=main:32283d0` + `DM_PROBE_ALL=1` + `DM_FS=1` + `DM_DBG=1` in the pack's `env.txt`. The
  probe mechanism, the env.txt path and the address's probe-safety were all checked in source.

## Case index row
```json
{"number": "case-01004BE012954000-captured-shaders", "title": "fix(porter): compile the run-time captured shaders into the pack's Vulkan bundle", "symptom": "shader",
 "game": "闇影詩章‧霸者之戰 (Shadowverse: Champion's Battle)", "ids": "01004BE012954000", "files": [],
 "summary": "The game builds 80 shaders at run time that no game file holds, so their draws were skipped (581,006 of 13,339,114, 4.4%); the app had saved them to the pack's captured_shaders/, and a plain re-port - the build folder's android/captured_shaders/ is the translator's input key, so no flag is needed - translated 39,440 of 39,440 shaders (was 39,360) with all 80 keys in the bundle and 0 failed, at the price of one launch to show the skips gone."}
```
{"number": "case-01004BE012954000-bcat-enumerate", "title": "fix(hle): answer nn::bcat::EnumerateDeliveryCacheDirectory with an empty directory", "symptom": "crash",
 "game": "闇影詩章‧霸者之戰 (Shadowverse: Champion's Battle)", "ids": "01004BE012954000", "files": ["nxnative/dm/host/hle_offline.c"],
 "summary": "The game aborted itself with a message-less svcBreak right after the save mount; the probe named the call as main's import slot 538, nn::bcat::EnumerateDeliveryCacheDirectory, which the host does not hook, so the sdk's real code ran and aborted on the delivery-cache storage that the host's no-op Initialize and failing Mount never create; the fix answers the enumerator with an empty directory from hle_offline.c."}
```
{"number": "case-01004BE012954000-aoc-empty-dlc", "title": "fix(porter): carry empty DLC directories into the data pack", "symptom": "missing",
 "game": "闇影詩章‧霸者之戰 (Shadowverse: Champion's Battle)", "ids": "01004BE012954000", "files": ["porter/datapack.py"],
 "summary": "The pack declared 10 add-on contents but link_tree() dropped the empty aoc/202-204 directories so the game was told it owns 7; link_tree() now creates the directories it walks (verified: 10 of 10 served). This repaired a real pack defect but did not cure this game's boot abort, which is a separate case below."}
{"number": "case-01004BE012954000-sdk-silent-abort", "title": "fix(sdk-hle): name the nnSdk entry point a game calls right after the save mount and aborts in", "symptom": "crash",
 "game": "闇影詩章‧霸者之戰 (Shadowverse: Champion's Battle)", "ids": "01004BE012954000", "files": [],
 "summary": "The game aborts itself 123 ms after the save mounts (svcBreak reason=0, no message, nnSdk 9.3.1); resolving main+0x32283e0 shows a PLT-import call whose target lives in the sdk module, so the guest called an nnSdk entry point that gave up silently - the next measurement is DM_PROBE=main:32283d0 in the pack's env.txt."}
```

## Red lines
- Never delete or overwrite the player's data packs or game profiles.
- Game files and keys never go into the case file.
- No code changes without the player's confirmation: the diagnosis phase only writes the plan.
- If a case run for this game is already going, do not start another (say so to the main session).
