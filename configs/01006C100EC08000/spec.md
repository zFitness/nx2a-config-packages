# Minecraft Dungeons (01006C100EC08000) case file

## Current state

2026-11-26 20:1x (17th session, current): **the rendering track is CLOSED - verified fixed** on the player's 20:01-20:03 run (the uncompressed
class has a content path, exact magenta 0 px at two gameplay frames, no new `[RED]`, player's own verdict), and **the audio track is armed**:
the muddy program mix (the intro narration at 45-70 s, played by renderer #1, the 32 kHz 64-voice mixer, and the music on the settings screen)
is measured by log-only probes in `f7043c82033f321b7cbd85942a700c3d` (2,323,248 B, 204 sources 0 failed) - `DM_CODEC_LOG` (the guest's
requested decode rate and the rate the decoder actually produces) and `DM_AUDREN_MIX` (the renderer's own mix buffers 0..3, int32, plus the
guest's parameter geometry) beside the existing sink dumps. **No behaviour changed and no fix is chosen**: one player launch with two windows
(the narration, then 40 s on the settings screen) decides whether the band limit is the decode, a submix/effect on the program path, or the
game's own data. Rollback: `evidence/r17/libdmplay.so.good` (`7759cc72…`). Detail: the 17th-round entry and its two addenda at the end of the
Runtime section.

2026-11-26 19:5x (16th session, the uncompressed-texture fix EXECUTED): **both levers of the 15th-round plan are in the build and
the runtime is rebuilt; the game has not been launched on it yet.** `nxnative/dm/android/gfx_vk_tex.c:586` no longer splits the
profile-gated content group by format (`DM_GAME_TEX_CPU_UNCACHED ? 0 : (COMPRESSIBLE|SPARSE)`; the comment at 582-585 names the class),
and the second lever is an environment switch the profile carries: `env DM_NVN_CPU_TEX2D_FIRST_USE=1` in
`profile/01006C100EC08000/android.tsv` (durable; read by `getenv` at `gfx_vk_tex.c:593`) with the live copy at `env.txt:10`.
`rebuild-runtime --allow-profile-drift` exit 0, `compiled 204 sources, 0 failed`; new `libdmplay.so` md5
`7759cc72d191730c4e6533fa9bbd7f57`, 2,317,368 B (was `d68c1a24…`, 2,317,400 B, saved first to `evidence/r16/libdmplay.so.good`).
The known `[RED] … ue_malloc.tsv or fps_locks.tsv` line is pre-existing. What the next launch must show: `[vk] upload: serial`
lines for **uncompressed** serials (the cast's 1x1 `0x9a` BGRA8 constants, the 1536x864 `0x3d` RGB10A2) - the set is flags-0x20
only today - and, in the picture, models, HP fill, potion icon, barrier, platform, particles and arrows; `frame_magenta13.py`
must stay at 0 exact magenta px. Nothing was launched, ported or reset in this round.

2026-11-26 19:2x (14th session, the magenta fix EXECUTED): **the SPARSE texture class now has a content path and the runtime is
rebuilt with it compiled in - the game has not been launched on that build yet.** Two edits, nothing else: `cpu_content_tex()`
(`gfx_vk_tex.c`) gates `NVN_TEXTURE_FLAGS_SPARSE` with the `DM_GAME_TEX_CPU_UNCACHED` group instead of excluding it outright, and the
profile gains `tex_cpu_uncached on` (carried in all three copies the porter can find, because `find_profile()` compiles the first
candidate whose fingerprint matches the pack's). `rebuild-runtime` exit 0, 204 sources 0 failed, new `libdmplay.so` md5
`d68c1a24…` 2,317,400 B at 19:24 (was `c5aced82…` 2,317,352 B at 18:04); `profile_h` `12285299…`; the header it compiled says
`DM_GAME_TEX_CPU_UNCACHED 1`. `env.txt` was not reset and already holds the rows the verification run needs (`DM_VK_LOG_UPLOADS=1`,
`DM_VK_SHOT`, `DM_VK_TEXBIND=all`, `DM_VK_LOG_SPARSE=1`), with the magenta probe and the audio raw dumps left off. What the next
launch must show: `[vk] upload: serial 142 …`, many more than 3 upload lines, and a magenta share near 0 in frame 1300/1600.
Below this line: the state before that rebuild (13th round, still the measurement the fix is built on).

2026-11-26 18:5x (13th session, the 13th round's run read from the raw files): **every probe armed and both halves of the round
produced their numbers; nothing in them contradicts the recorded magenta plan, and the host audio path is now ruled out by a
measured A/B instead of a computed filter response.** The run is 724,496 B of log, six 1920×1080 frames and four PCM dumps.
Graphics: the in-level frames carry a lit-magenta family of 0.598 % (present 1300, 53.36 s) and 1.025 % (present 1600,
63.46 s) in a handful of silhouette-shaped components (largest 12,830 px in a 158×160 box, fill 0.51), and **zero** exact
(255,0,255) pixels — the probe's flat colour reaches the screen lit, through the cast pipeline's 5-target MRT; present 700
(26.85 s) is 99.568 % exact (255,0,255), i.e. the loading screen is still a flat magenta field. Geometry is fine: this run's
`DM_VK_VATTR_LOG` printed the same six valid attribute formats on four real buffers as the 12th round. Textures: **126 distinct
serials are bound and only 3 are ever uploaded** (88, 89 in virtual pools and 101452 at 216.445 s); serial 142 (512×512, ASTC,
flags 0x20, resident pool) is bound 11 times and never uploaded — the SPARSE flag is what excludes it (`nvn.h:755`, and
`sparse_tex()` at `gfx_vk_tex.c:305` tests the pool only) — so the class the 15:48 entry named is confirmed by counters, not
inferred. Audio: the movie path's dump and its output are **byte-identical** over 3,958,784 B, and the game mixer's 32→48 kHz
path differs from its own input by ≤0.32 dB from 0 to 8 kHz with a constant 0.250 ms delay — so no host audio defect is provable
on either path, and "who muddies the voice" closes as "not the clamp/resample". What the files cannot settle: which of the two
paths the player's narration came through (one answer from the player settles it). Run health: 5,999 presents, 4,821,175 draws,
262,747 passes, 588 "no pipeline" skips on a warm cache, longest frame 1447.6 ms, 5 `[RED]` lines, no crash, no device loss, no
stall dump, no touch input. No code, no profile row and no port this round.

2026-11-26 18:05 (13th session, audio track, voice quality): **the host audio path is ruled out with numbers and the measurement
that splits the last two candidates is now in the build.** The player reports dialogue muddy while attack/pickup SFX are clean. Read
against the run's `log.txt`: the game's DeviceSink is **stereo** (inputs 2 at `log.txt:630`), so the host's 6->2 downmix and its
centre weighting never run; the 32 -> 48 kHz `up_3_2` tap set is flat to 10 kHz (-0.25 dB at 11, -0.9 at 12, -2.2 at 13 kHz), so it
cannot darken a voice; the block rate is exactly 200/s (12000 blocks from 3.249 s to 63.396 s), so no block repeats; the output is
48 kHz stereo (`dm_pcmout_open(2)`) and gained only after a SetAudioOutVolume that the log does not contain. One additive, gated
switch was written and ported: **`DM_AUDREN_RAW=<file>`** - the sink's input blocks before the downmix, the int16 clamp and the
resample (renderer #1 -> `<file>.1`, 32 kHz, 2 ch, 160 samples; cap `DM_AUDREN_RAW_MAX` bytes, **default 32 MiB = 256 s**, refused above
64 MiB, then the file closes itself - the first cut's hardcoded 4 MiB was only 32.8 s and is corrected) - so `ab32.pcm.1` (guest's own
mix) can be A/B'd against `ab48.pcm.1` (host's finished block) at the same second. Port: exit 0, 204 sources 0 failed,
`libdmplay.so` md5 `c5aced82513c57556a1fb1ac7beba6c2` (2,317,352 B). **No run happened this round** (`am`/`cmd activity` are refused from uid
10320), and the pack rebuild removed the old `audren.pcm` pair, the six `frame_*.ppm` shots and `vk_pipeline_cache.bin` - every
number they produced is kept in this file and in `evidence/entry12.md`. The next step is the player's: one launch, ~30 s of
dialogue, then the two files.

2026-11-26 17:25 (12th session, configuration only): **the case stands at: the probes for the two unpinned symptoms are configured
and await one launch by the player; no run happened this round.** `env.txt` now carries `DM_VK_VATTR_LOG=c0783a368c9e0aad` (the
cast's six-attribute vertex inputs), `DM_VK_SHOT=700,1000,1300,1600,1900,2200` (six window frames: loading screen / menu / gameplay,
the first probe that turns the player's visual reports into a picture I can measure) and `DM_VK_TRACE_PASS=-2` with
`DM_VK_LIST_AT=1300#2` (the pass map that names the HUD's pass without guessing), all volume-bounded; `DM_AUDREN_DUMP` was removed so
that `audren.pcm` / `audren.pcm.1` survive (both are byte-identical to 16:52/16:53). The launch could not be made from the shell
(`SecurityException: package=com.android.shell does not belong to uid=10320`), so `log.txt` / `log.prev.txt` are still the 16:53 pair.
Two corrections to the 11th round are in the entry at the end of `## Runtime problems`: `DM_WATCH_STALL=1` is withdrawn (with =1 the
non-fatal 1-5 s thread dump has an empty window and any 1 s gap kills the app), and both cast shaders bind serials 88/89 while only
`c0783a368c9e0aad` builds `attrs 6 binds 4` - the 1-attribute `5d47d7b6dc39c2ed` has nothing to collapse.
2026-11-26 16:53 (11th session, recording only): **the case stands at: the game reaches gameplay and runs 71.8 s / 1,800 presents
without a freeze, and four in-game symptoms are recorded from the player** - the cast is not drawn, the status bar is pure black, the
loading screen is stripes + a dot-matrix mosaic + vertical ghosting, and the voice is bad while the SFX are fine. This round read the
probe run's own output and wrote the record (the entry "2026-11-26 16:53 the probe run ... read against its own output" in
`## Runtime problems`); **nothing was fixed, no code, no profile row, no port**. The two logs and both PCM dumps are on disk and named
there: `log.txt` (360,874 B, 16:53, the probed run), `log.prev.txt` (397,115 B, 16:52, the cold-cache run before it), `audren.pcm`
(3,988,880 B, renderer #0 the movie path) and `audren.pcm.1` (13,101,056 B, renderer #1 the game's mixer) - the last two are the
audio evidence and must not be deleted. State of the four: the cast's material is the texture class whose storage is 50-80 % never
mapped (serials 88/89, the only two textures the build ever uploads) and one `DM_VK_VATTR_LOG` run decides the last open branch; the
black bar and the loading-screen pattern have no probe that can see them yet (`DM_VK_TEXBIND=all` skips UI draws by design);
the voice is ruled out on the host side (0 clipped samples, 0 zero-filled blocks, 0 underruns, 0.09 ms of a 5 ms budget) and is the
guest's own quiet, dark mix. The build behind all of it is the runtime with `libdmplay.so` md5 `300f74e2a0f6fe803824748b1b12fa1e`
(the 16:25 audio table, fixed and working). **The paragraph below is the 16:3x state and is kept as history; it is superseded on one
point only - it says no log of the 16:17 run exists, which was true of that run, while the 16:48 and 16:53 runs' logs do exist.**
2026-11-26 16:3x (10th session, diagnosis only): **the game reaches gameplay, and the picture arrives without its cast.** The player's
report (kept in the entry at the end of `## Runtime problems` as the player's own observation, not as a measurement): the character and
the monsters are not drawn, the status bar is pure black, the loading screen is evenly arranged coloured stripes / a dot-matrix mosaic /
vertical ghosting, and the voice is bad while the SFX are fine. **No log of that run exists any more** - not because the game failed to
write one, but because `porter/datapack.py:150` deletes the whole data pack folder at every port, and the 16:25 re-port therefore threw
away the 16:17 run's `log.txt` **and** `log.prev.txt` (both port logs end at the same 42-file pack; the pack's mtimes are 16:25 and the
hard-linked `shaders.dmsv` keeps 13:54). A log lands only when a launch happens *after* the last port. The one surviving probe file,
`evidence/audren-table-run-1617.log`, is 2.341 s - 163.280 s of audio lines from a run with the audio fix in the host (both renderers
open, #1 = 32 kHz / 64 voices / 3 effects on its own thread, 24000 frames rendered, 23508 not silent, 66 catch-ups, 0 underruns after
22.6 s), so it is consistent with - and cannot be older than - the described run. Four causes are now named with the code that carries
them and with the switch that decides each: vanished models (`gfx_vk_exec_draws.inc:244`'s **silent** zero-attribute fallback for an
unknown vertex format or an unbacked stream, versus the counted `skip_prog/skip_rt/skip_pipe` classes, versus the culling rule and the
render conditions, versus the SPARSE zero-content class drawing masked materials away); black bar (zero-content texture drawn opaque, or
the UI pass skipped / never composited, versus a masked clear); loading screen (sparse tiles never mapped / wrong stride-layout in the
deswizzle / never uploaded); voice (the host adds exactly an int16 clamp and a 16-tap Blackman sinc 32->48 kHz resampler, so the dump
decides whether the defect is already in the guest mix). `env.txt` now keeps the player's four rows plus `DM_VK_LOG_SPARSE=1`,
`DM_VK_TEXBIND=all`, `DM_VK_PIPE_LOG=1` and `DM_AUDREN_DUMP`, each capped. No code, no profile row and no pack was changed; the next step
is one launch with those probes and the log kept (no port after it).

2026-11-26 15:4x (9th session, diagnosis only): **the magenta class is named and the freeze's missing evidence is explained.** The two
probe runs mined this session (log.prev.txt 15:40, log.txt 15:48, `DM_VK_TEXBIND=all` + `DM_VK_LOG_UPLOADS=1`) show the magenta surfaces
are Unreal's **streamed material textures, flagged `SPARSE` (0x20), stored in the resident application pool** - a class the host has no
content path for (`cpu_content_tex` refuses SPARSE, `packaged_tex` wants a layout or a virtual pool, `nvn_ft_written` wants the profile
row `tex_dirty_upload`), and it was measured: only **two** textures were ever uploaded in 70 s, both from the virtual pool. ASTC zeros
decode as the error colour, i.e. exactly the flat (255,0,254) the pictures measure. The freeze is unchanged in shape (**the presents
stop**; the host does not stall, nothing crashes, no `[RED]` at the stop), and the reason no run has ever produced a thread dump is now
known: `crash.c`'s non-exiting dump is guarded by `!g_watch_pregame` and nothing in this tree calls `crash_watch_pregame_done()`, so only
the kill branch dumps - and the player left the app 1.3 s / 3.2 s after the picture stopped, against a 10 s threshold. `env.txt` now
carries `DM_WATCH_STALL=5`, no texbind, and `DM_TOUCH_LOG=1`, and the procedure is "operate the game until it freezes, then leave the
frozen picture alone for 12+ s". The player report "it only freezes after a few operations" is recorded as the freeze's premise; the
host-side input code cannot block (`hle_hid.c` atomics, `hle_touch.c` fixed tables), the one blocking primitive in that path is
`hle_oe.c`'s AppletMessage cond, and the dump decides. No code, no profile row, no pack was changed; the magenta fix (one row +
one condition in `cpu_content_tex`) waits for approval. See the entry at the end of `## Runtime problems`.

2026-11-26 14:0x (6th session): **the launch on the new build happened and the fix is disproven.** The player started the game at 14:00
on the build ported at 13:54 (14,903 shaders / 15,027 of 15,027 SPIR-V / 204 sources 0 failed / 42 files): the new host DID run - the boot
line reads `guest AS 0x4a30000000 +0x16a8000000` with heap `0x6058000000`, i.e. a **2.00 GiB guest heap**, the three
`[RED] MapVirtual: non-contiguous mapping` lines are **gone** and the sparse page-table path is in use. And all three symptoms are
unchanged: **still magenta, still freezes, still no in-game BGM.** So neither the 0-byte heap nor the refused sparse pools caused them.
The log also shows the guest never calls SetHeapSize at all, so the 2 GiB heap was never exercised; the pool-drop churn is gone and the
guest still stops; the audio refusal is word for word the same. The freeze is at frame 1272 (46.25 s) this time against frame 3122
(107.24 s) before, with the last host activity being app-pool mapping around 1.00 GB. Nothing crashed, so the cause of the stop is
**not pinned**: the next step is one launch with `DM_WATCH_STALL=30` in `env.txt` and the frozen picture left alone for 45+ s, which makes
the host dump every guest thread's wait and backtrace. See the new entry at the end of `## Runtime problems` (status: open) - it carries
STEP 0, what is ruled out, the remaining evidence per symptom and the three proposed launches. The audio multi-renderer fix is still
not approved and still separate.

2026-11-26 13:54 (5th session, the profile fix executed): **the profile part of the plan is in and the port is green again.** The
provisional profile now carries a real guest heap (`mem_reserve 0x10a8000000`, which the porter's 24 GB alias headroom turns into
`0x16a8000000` = 2.00 GiB of heap) and the row `small_vpool_sparse on`. The port re-ran all 8 stages and exited 0 (14,903 shaders
split, 15,027 of 15,027 translated, host 204 sources 0 failed, data pack 42 files), and the generated header of the compiled host now
says `DM_GAME_MEM_RESERVE 0x16a8000000`, `DM_GAME_MEM_RESERVE`/`MEM_ALIAS 0x1608000000` and `DM_GAME_SMALL_VPOOL_SPARSE 1`, so the two
rows are inside `libdmplay.so`, not only on paper. **Nothing has been launched on this profile yet**: the freeze and the magenta are
unverified until the player starts the game from its page - that is the whole remaining step for both (see the entry at the end of
`## Runtime problems`, status: fixed for the code, open for the runtime symptoms). The audio fix stays untouched and unapproved.

2026-11-26 13:36 (runtime track, first evidence): **the port launches and the game does run, then it freezes.**
Two launches exist (13:27 and 13:29), both on the provisional profile. In both the game boots, draws and presents real
pictures - `presents shown 2999, no image 0, never drawn 0` - plays its loading movie for ~100 s, and then the guest
goes **completely silent**: the last frame is 3122 at 107.24 s, and from 107.457 s to 145.780 s there is not one host
line; at 145.780 s the app records `[hold] the game is held: the app is in the background` (the player gave up and left
the app, which answers normally). The earlier run has the same shape at 102.8 s -> 168.8 s (66 s of silence). No crash,
no signal, no `[RED]` at the freeze, no `device lost`, no `drain waits`.
So the symptom is a **hard in-game freeze with the app alive**, not a black screen and not a crash. The plan is in
`## Runtime problems` below (the plan was approved and its profile steps executed 2026-11-26 13:52 - the entry at the end of that
section; a launch is the last step). The current state of the diagnosis: the freeze is not yet tied
to one instruction (nothing crashed, so there is no backtrace), but the profile this run used is measurably broken in
two ways (a 0-byte guest heap, and the UE4 sparse virtual pools refused); both are profile rows, not code.

2026-11-26 13:20: **the card is ported** - the port ran the whole pipeline and exited 0. All eight stages passed, for
the first time for this card:

```
[1/8] build nx_extract ✓   [2/8] extract v0 ✓ (reused)   [3/8] extract DLC ✓ (7 DLC)
46 Unreal pak(s) by footer version: 8 x46; version 8 and 4 keep their shaders in the pak, which the shader split reads
[4/8] rewrite ✓ (2:01)  [5/8] shader split ✓ (0:04): 14,903 shaders
[6/8] Vulkan shaders ✓ (1:54): 15,027 of 15,027 shaders, 78 MB
[7/8] host ✓ : compiled 204 sources, 0 failed; libdmplay.so 2258 KB
[8/8] data pack ✓ (0:01): 42 files, 0.2 GB
done: /data/user/0/com.nx.android/files/ports/MinecraftDungeons-data   (exit 0)
```

What came out:
- data pack `$NX2A_HOME/../ports/MinecraftDungeons-data` - `nx2a-data.json`: `files 42, bytes 249,139,436, version v0,
  display 1.17.0, package org.nx2a.t01006c100ec08000, status experimental`, `made 2026-11-26 13:20:21`; the pack holds
  `shaders.dmsv` 82,239,795 bytes (15,027 translated), the rewritten `mods/*.patched.bin`, the 7 DLC containers in `aoc/`,
  the icon, `env.txt` (DM_ROMFS, DM_VK_MT_REPLAY=1, DM_SHARED_FONT*) and `profile/01006C100EC08000/` with the shader
  tables and the 2 `dm_split_conflict` rows.
- run time directory `$NX2A_HOME/../runtimes/01006c100ec08000/`: `libdmplay.so` 2,312,864 B + the 4 loader hooks +
  `build.json` (profile_h `14e3e8ff...`, player_api_revision 8).

What is NOT proven yet: the game has never been launched on the device (no runtime track evidence at all - no
`log.txt` in a port folder yet), and the profile in use is still the survey's provisional one (values guessed, e.g.
`mem_reserve 0x1028000000`, `graphics` empty in `nx2a-data.json`), flagged `experimental` and `[RED] values guessed`.
The next session's first evidence is the game's own log after the player presses play.

Note on how this run was made: the porter CLI writes no `builds/<uuid>` record (that is the app's own bookkeeping), so
this verification has no build id in `builds/index.json` - the evidence is the stage logs under
`work/01006C100EC08000_build/logs/` and the two runs' stdout (the second one,
`agent/workspace/tmp/port_rerun_1321.log`, ends with `EXIT_CODE=0`). A port started from the app now finishes in about
25 s (every stage is reused from these runs) and writes the official build record.

A trap for the next session: do not put a run's stdout log inside `work/<title>_build/tmp/` - the pipeline deletes
that folder when it finishes, and the first run's log (13:11-13:16) was lost that way.

Files that matter here:
- card: `/storage/emulated/0/switch/[01006C100EC08000] [v1769472] (1G+1U+7D).xci` (base game + update + 7 DLC in
  one file, display version 1.17.0.0)
- build logs: `$NX2A_HOME/builds/753c60f0-c982-401d-b68f-2973a1c20c3c/log.txt` (latest),
  `$NX2A_HOME/builds/3a12ff01-45a9-4019-a918-961fc42a68f0/log.txt` (earlier)
- split log of the failing stage: `work/01006C100EC08000_build/logs/shader_split.log`
- the extraction the split reads: `work/01006C100EC08000_build/extract/v0/{RomFS,ExeFS}` (113 RomFS files, 6.54 GB,
  46 `.pak` + 64 `.mp4` under `Dungeons/Content/`)

The engine: Unreal Engine 4 (main imports NVN + Unreal 4 markers; RomFS is `Dungeons/Content/Paks/pakchunk*.pak`).
SDK 7.7.0. The game profile in use is the provisional one the survey wrote
(`work/01006C100EC08000_build/profile/01006C100EC08000`), because this title has no profile in the tool tree yet.

## Build problems

### 2026-11-26 shader split: the "add a reader" verdict is wrong - the shaders ARE readable (status: fixed)

(The plan written here was approved by the player the same day and executed; the port now runs end to end - see the
last entry in this section for the verification.)

(Plan approved by the player 2026-11-26 and executed in code the same day - see the next entry for what was written,
what was verified and what was not. The text below is the diagnosis it rests on and stays as measured.)

Symptom: stage 4/8 "shader split" ends with
`the shader split found no shaders in main or the RomFS: the game keeps them in a form shader_split.py does not
read; locate them (docs/agents) and add a reader`, exit 1, no product. The split's own log says
`shaders: 0 (); sources ; compute shader answers 0 rows; variation pairs 0`, preceded by two
`note: no process pool (FileNotFoundError ...): the work runs in forked children` lines and **no error line at all**.
Twice, 5 days apart, same message.

Cause (what is confirmed by measurement):
1. **The survey's "version 11 paks" line is wrong.** All 46 paks of this card report Unreal pak footer **version 8**
   (`uepak.pak_version` on every `pakchunk*-Switch.pak` of the extraction returns 8, footer magic 0x2c from the end,
   index not encrypted). The survey line (`46 Unreal pak(s): version 11 paks keep the shaders Oodle-compressed in
   shader code archives`) is printed whenever paks are found and is therefore text that does not match the files.
   Version 8 is `uepak.LEGACY` (4, 8): a version-8 pak holds **version 1 shader code libraries**, stored in the pak,
   which `shader_split.py`'s legacy path already reads (`ue_legacy_jobs` -> `ue_legacy_shaders` -> `ue_shaders(...,
   version=1)` -> `uepak.archive_v1_shaders`). So no UE decode stage, no Oodle, no adb is needed for this game.
2. **The shaders are there and they read.** Only `Dungeons/Content/Paks/pakchunk0-Switch.pak` carries shader archives:
   `Dungeons/Content/ShaderArchive-Dungeons-GLSL_SWITCH.ushaderbytecode` (40,224,031 bytes) and
   `Dungeons/Content/ShaderArchive-Global-GLSL_SWITCH.ushaderbytecode` (5,433,848 bytes), both **stored** in the pak
   (`method ''`, no compression, not encrypted). Read out of the pak and parsed: **14,287** and **1,309** version-1
   shader records - 15,596 in all.
3. **The split's own version-8 path works on this game.** Running the split's functions against the same extraction:
   `ue_legacy_jobs(files)` -> 2 jobs over the 46 paks, and `scan_file(job0)` returns **13,599 unique shader keys**
   (vs/ps/cs) in 0.8 s. A standalone run of `shader_split.py` with the same arguments the porter uses
   (RomFS, ExeFS/main, pkg, the three tables) reaches **14,235** shader records.
   So "the game keeps them in a form shader_split.py does not read" is false for this card: the reader exists and
   fires. The pipeline's message is only a match on the split's `shaders: 0` line, not a diagnosis.

What is **not** yet confirmed (hypothesis, and which is the leading one): why *this build's* split returned 0 while
the same split on the same extraction returns 13,599.
- H1 (leading): the file list the split was handed was empty, i.e. `romfs_sources(romfs)` came back with nothing, so
  neither the paks nor the mp4s were ever opened - which explains the complete absence of any error line, the absence
  of any "skipped ... modern pak" line, and the 22 s of split wall clock (tables written at 19:11:31, stage start
  19:11:09) against 6.5 GB of RomFS. `os.walk` on a path that is missing or unreadable yields nothing and says
  nothing, and the same emptiness also silences the split's own red line for non-legacy paks
  (`if not names and uepak.unreal_paks(romfs, legacy=False)` -> that check returns [] as well).
- H2: the forked-children path (`forkpool.fork_map`, the Android substitute for the process pool) delivered empty
  results. It printed its note twice in the failing run - it is the one place in this pipeline that differs from a
  desktop run - but a child that stopped or died would have left its message in the log, and none is there.
H1 and H2 are told apart by the same cheap measurement, and it is already done: the split standalone gets 13,599
shaders, so the reader is not the problem; the question is only what the pipeline gave it.

One more confirmed defect that the port will hit as soon as the split sees the files (measured in the standalone run,
so this is not a hypothesis): the split stops with
`[RED] key 913b855c4d7219d1 is the same but the control section or code area differs
(.../ShaderArchive-Dungeons-GLSL_SWITCH.ushaderbytecode#UE14235)`.
Two records of the game's own archive carry the same content key but different payloads; the split treats that as
fatal (`same_shader`). This game's profile already carries a `shader_map.tsv.conflicts.tsv` in its folder, so the
fork has a channel for recorded conflicts - the split does not use it here.

Proposed fix (three parts, in this order; nothing has been changed yet):
1. **No code change first - make the failure speak.** Add to `shader_split.py`'s final line (or a line just after
   `files = ...`) the counts it bases its verdict on: number of files scanned, number of Unreal paks and their footer
   versions, number of legacy UE jobs, number of records found per source. Then re-run the port. With that line the
   empty run becomes visible instead of being blamed on a missing reader, and H1/H2 is settled from the log.
   Cheapest version of the same measurement without a rebuild: run the split standalone on the phone with the
   pipeline's arguments (already done in this case - it works), which proves the invocation is at fault.
2. **Fix the split's invocation or its input, whichever part 1 shows.** If the file list is empty, the porter must
   refuse to read a RomFS it cannot enumerate (`os.walk` with `onerror` that raises) instead of "finding no shaders";
   that turns a silent zero into the real error (missing/emptied extraction, a version dir swapped out under the
   split). If the forked path is empty instead, `fork_map` must report a child that delivers no results as an error
   rather than as an empty share.
3. **The duplicate-key conflict must not be fatal.** For a version-1 Unreal library, the same SHA-1 key can appear
   more than once with different bytes (the engine's own duplication). Take the first occurrence and write the
   conflict into `<work>/shader/pkg/tables/../shader_map.tsv.conflicts.tsv` (the channel the profile folder already
   has) instead of `red()`, so the split can finish. Then the split yields ~13,599 shaders and the port goes on to
   the Vulkan shader stage.
4. Optional, cosmetic, but it sent this diagnosis the wrong way once: print the real pak footer version in the
   survey's "N Unreal pak(s)" line instead of a fixed version-11 sentence.

Evidence:
- `builds/753c60f0-.../log.txt`: `▶ 阶段 4/8：shader split`, `the shader split found no shaders ...`, exit 1.
- `work/01006C100EC08000_build/logs/shader_split.log`: 3 lines - two `no process pool` notes,
  `shaders: 0 (); sources ; compute shader answers 0 rows; variation pairs 0`. No [RED], no traceback.
- `uepak.pak_version` on all 46 paks: 8. `uepak.LEGACY == (4, 8)`.
- `uepak.Pak(pakchunk0).files`: exactly 2 `.ushaderbytecode` entries, stored; `uepak.archive_v1_shaders` yields
  14,287 + 1,309 records.
- `shader_split.ue_legacy_jobs(romfs_sources(RomFS))`: 2 jobs, 46 paks taken; `scan_file(job0)` = 13,599 keys.
- standalone `shader_split.py` (same 6 arguments, J=8): 14,235 records, then
  `[RED] key 913b855c4d7219d1 is the same but the control section or code area differs`.
- The earlier build `3a12ff01-...` (2026-11-18) shows the identical sequence, so this is not a flake.
- Ruled out: storage (221 G free of 939 G), memory (the split's `check_room` passed; no OOM line, no killed child),
  the environment (Pokémon Shield ports fine), a missing shader container format (the version-8 reader exists and
  fires), an Oodle/UE-decode dependency (the paks' archives are stored, not compressed; the profile's `ue_decode` is
  false because there are no version-11 paks, so no decoder is needed at all).

### 2026-11-26 the plan's code changes: written, verified at the split, port run still undone (status: fixed)

Symptom: as above - stage 4/8 "shader split" with `shaders: 0`, and (once the reader runs) `[RED] key
913b855c4d7219d1 is the same but the control section or code area differs ...#UE14235`.

What was changed (all four files are generic tool-tree changes, no one-game hack; the originals before the change are
in this case folder's `orig/<path>`):

1. `nxnative/dm/gfx/tools/shader_split.py` - **the split now prints what its verdict rests on** (plan step 1):
   - before the work, one line `scan: <n> file(s) under <romfs>[, ...; <n> Unreal pak(s) by footer version: 8 x46, ... not
     readable as an Unreal pak]` - the real `uepak.pak_version` of every `.pak` in the file list;
   - after the jobs are built, one line `jobs: <n> container job(s) (<n> legacy Unreal over <n> pak(s), <n> KPKA, <n>
     Trinity, <n> CPK, <n> Smash, <n> BDT, <n> PKZ, <n> ARD, <n> LSPK, <n> EA) + <n> file(s) scanned directly`;
   - after the merge, one line `records: <n> from <n> source file(s) with shaders (<n> with none, <n> read): <rel> <n>, ...`
     (counted per source file, summed over the jobs of one pak);
   - the existing last line (`shaders: ... sources ...`) is unchanged.
2. `nxnative/dm/gfx/tools/shader_split.py` - **an unenumerable RomFS is an error, not "no shaders"** (plan step 2, the
   first half only): `romfs_sources()` refuses a root that is not a folder and passes an `onerror` to `os.walk` that
   calls `red()` (a path that disappears or becomes unreadable mid-run now says so); `main()` refuses an existing but
   empty tree (`... : the RomFS holds no files ...`) instead of printing `shaders: 0`.
3. `nxnative/dm/gfx/tools/shader_split.py` - **a duplicate content key is recorded, not fatal** (plan step 3): new
   `conflict(key, kept, dropped)` and module globals `CONFLICTS` / `CONFLICTS_HEAD`; `uniq_keys()` (in the forked
   children) and `main()`'s merge loop call it instead of `red(...)`; the first occurrence is kept. Rows are appended
   with one `O_APPEND` write per conflict (so the children's lines cannot interleave), and at the end `main()` rewrites
   the file sorted and de-duplicated, under a fixed 2-line header, so the same input gives the same file. The file is
   `mapout + '.conflicts.tsv'`, i.e. `shader_map.tsv.conflicts.tsv` next to the three tables - the channel the profile
   already carries. Every row starts with `dm_split_conflict` on purpose: `dmsh_build.py` skips rows starting with
   `dm_` (they are its own metadata rows), so the split's rows are inert evidence and the file's existing
   `dm_ctl_sha16` rulings are read exactly as before. `DM_SHADER_CONFLICTS=0` keeps them off the disk.
4. `nxnative/dm/gfx/tools/uepak.py` - new `pak_versions(romfs)` -> `({footer version: count}, [paths not an Unreal pak])`
   (plan step 4's reading half).
5. `porter/pipeline.py` - `check_graphics()` now prints, once the extraction is on disk,
   `<n> Unreal pak(s) by footer version: 8 x46; version 8 and 4 keep their shaders in the pak, which the shader split
   reads` (plan step 4: the real footer version in the build log, where the survey cannot see footers).
6. `nxnative/scripts/build_ipa_from_nsp.py` - three changes:
   - the survey's misleading line (plan step 4) no longer asserts a version: it now reads `<n> Unreal pak(s), footer
     version not read yet (this stage has a manifest only): a version 11 pak keeps its shaders Oodle-compressed ..., a
     legacy pak (version 4, DRAGON QUEST XI S, or 8, Minecraft Dungeons) keeps them in the pak itself ...`, because the
     survey stage only has a manifest and passed the pak *count* to `profile_guess.shader_sources` as if it were the
     version-11 count - which is exactly what produced `46 Unreal pak(s): version 11 paks keep the shaders ...`;
   - the porter's zero-shader verdict now carries the split's own counts: `the shader split found no shaders ...
     (scan: ...; jobs: ...; records: ...): either the input it was handed was empty or the game keeps them in a form
     shader_split.py does not read; the counts above tell which`;
   - `split_shaders()` copies the split's `shader_map.tsv.conflicts.tsv` into the profile **only for a provisional
     profile** (this card's), and only when it has `dm_split_conflict` rows. A profile the tool ships is left untouched
     on purpose: appending to it would change the shader chain's input digest and re-translate every shader.

What was verified (this session):
- The four files compile (`python3 -m py_compile`).
- Standalone split over the same extraction with the porter's six arguments and `J=8`
  (`work/01006C100EC08000_build/tmp/repro`, tables in its `tables/`, package in its `pkg/`), stdout:
  ```
  scan: 113 file(s) under .../extract/v0/RomFS; 46 Unreal pak(s) by footer version: 8 x46
  jobs: 2 container job(s) (2 legacy Unreal over 46 pak(s), 0 KPKA, 0 Trinity, ...) + 67 file(s) scanned directly
  single-stage programs: 2,757 vertex shaders are paired with a cover of 1 pixel shader(s) (1186eff9eee8fc5a)
  records: 14,906 from 1 source file(s) with shaders (68 with none, 69 read): Dungeons/Content/Paks/pakchunk0-Switch.pak 14,906
  conflicts: 2 duplicate content key(s) kept once, recorded in tables/shader_map.tsv.conflicts.tsv
  shaders: 14903 (compute 451, geometry 31, pixel 11664, vertex 2757); sources game 13599, global 1304; compute shader answers 451 rows; variation pairs 2757
  ```
  exit 0 (before the change: exit 1, `[RED] key 913b855c4d7219d1 ...`). The 13,599 keys of the Dungeons archive the
  diagnosis predicted are there (`sources game 13599`); the 2 conflicts are `913b855c4d7219d1` (#UE873 vs #UE14235) and
  `cbf61c8806d75c86` (#UE874 vs #UE14236) - the second one the earlier standalone run never reached.
- The old failure reproduces on demand without the changes: the same command against the original
  `shader_split.py` (`orig/`) exits 1 on the key conflict, so the fix is what changed the outcome.

What was NOT done / turned out different:
- **The port itself was not re-run** in this session (the handoff came before it). The stage transition, the Vulkan
  shader stage, the host compile and the data pack are unverified.
- **Plan step 2's second half was deliberately not implemented**: `forkpool.fork_map` must NOT treat "a child delivered
  no results" as an error. Its items are files and a chunk of files legitimately holds no shaders (67 of the 69 sources
  read here yield none), so an empty share would fail every port. The H1 half (an unenumerable/empty RomFS) is covered
  by change 2 above.
- **The old H1 reading needs correction**: H1 was "the file list was empty". The split's log cannot be read that way once
  measured: `pool_map`'s `note: no process pool (...)` is printed whenever `pool_map` is called, because
  `ProcessPoolExecutor(...)` raises in its *constructor* before any item is submitted - so the two notes in the failing
  log (which the earlier diagnosis counted as 2 jobs' worth of evidence) say nothing about the item lists either way.
  The measured position is this: on the same 6.54 GB extraction, with the tool tree in use (every tool file dated
  2026-11-25 19:27, `uepak.LEGACY == (4, 8)`, `ue_legacy_jobs`' own docstring names "version 8 ... Unreal 4.22,
  Minecraft Dungeons"), the split *does* find and read the paks; the two failing builds are from 2026-11-18 and
  2026-11-23, i.e. before that tool tree was unpacked. Their log matches "the version-8 legacy path was not in the
  tree yet" exactly: no records from the paks, no `skipped ... modern pak` line, no red line (all 46 paks simply fell
  through `pak_priority()`'s exception guard into the generic scanner, which finds no shader in them). That is an
  inference from file dates and behaviour, not a diff - no copy of the older tree exists on the phone. Practical
  consequence: the reader is present, so the remaining real defect was the fatal key conflict, which is fixed.
- Leftover artifacts a next run can reuse or delete: `work/01006C100EC08000_build/tmp/repro` (the verification's
  `pkg/`, `tables/`, `out.txt`, `err.txt`). The extraction `work/01006C100EC08000_build/extract/v0` is the real one and
  is untouched. No port run is in progress.

How to run the verification (the app's own invocation):
`python3 -m porter port '/storage/emulated/0/switch/[01006C100EC08000] [v1769472] (1G+1U+7D).xci' --experimental
--mt-replay --alias-headroom 24` (the previous failing build's `builds/753c60f0-.../record.json` config was
`exp: true, mt: true, alias: 24, touch: false, fps60: false`). Then: `builds/<new>/log.txt` must show `▶ 阶段 4/8`
ending with `14,903 shaders` (or `14903 shaders`) instead of the zero-shader red, and reaching `▶ 阶段 5/8`.

Evidence: the two blocks above, plus `builds/753c60f0-.../log.txt`, `work/01006C100EC08000_build/logs/shader_split.log`
(3 lines, no red), and the split's own output in `work/01006C100EC08000_build/tmp/repro/out.txt`.

### 2026-11-26 the port re-run with the plan's changes: all 8 stages, exit 0, data pack written (status: fixed)

Symptom (before this entry): the shader split stage ended with `shaders: 0` and `the shader split found no shaders
... add a reader`, exit 1, no product - twice (2026-11-18, 2026-11-23). The old builds numbered it `阶段 4/8`; this run
numbers it `[5/8]` because a card that carries its DLC in one file gets DLC extraction as a stage of its own - same
stage, different index.

Cause: as measured in the two entries above - the split's version-8 legacy path reads this card's shaders already
(pakchunk0's two stored `ShaderArchive-*-GLSL_SWITCH.ushaderbytecode`), the empty verdict came from an older tool tree,
and the only real defect left was the fatal duplicate content key (`[RED] key 913b855c4d7219d1`), which the plan's
change 3 turned into a recorded conflict.

What the re-run shows (the plan's own prediction, line by line):
```
13:11:40  46 Unreal pak(s) by footer version: 8 x46; version 8 and 4 keep their shaders in the pak, which the
          shader split reads                                    <- pipeline.py check_graphics(), change 5
13:13:43  [5/8] shader split · splitting …
13:13:47  ✓ [5/8] shader split (0:04): 14,903 shaders
work/.../logs/shader_split.log:
  scan: 120 file(s) under .../extract/v0/RomFS; 46 Unreal pak(s) by footer version: 8 x46
  jobs: 2 container job(s) (2 legacy Unreal over 46 pak(s), 0 KPKA, 0 Trinity, ...) + 74 file(s) scanned directly
  records: 14,906 from 1 source file(s) with shaders (75 with none, 76 read): Dungeons/Content/Paks/pakchunk0-Switch.pak 14,906
  conflicts: 2 duplicate content key(s) kept once, recorded in .../shader/pkg.partial/tables/shader_map.tsv.conflicts.tsv
  shaders: 14903 (compute 451, geometry 31, pixel 11664, vertex 2757); sources game 13599, global 1304; compute
           shader answers 451 rows; variation pairs 2757
13:13:49  [6/8] Vulkan shaders · translating 15,027 shaders …
13:15:41  ✓ [6/8] Vulkan shaders (1:54): 15,027 of 15,027 shaders, 78 MB
13:16:0x  ✓ [7/8] host: compiled 204 sources, 0 failed; linked + stripped libdmplay.so (2258 KB)
13:16:05  data pack made: 42 files, 249,139,436 bytes
13:20:21  second run (everything reused): ✓ [8/8] data pack (0:01): 42 files, 0.2 GB; done; EXIT_CODE=0
```

So what the counts prove: the split read the extraction it was handed (`scan:` names the real RomFS and all 46 paks
with their real footer version 8), built the 2 legacy Unreal jobs the diagnosis predicted, took the 14,906 records of
`pakchunk0-Switch.pak` and only from it (the other 75 sources legitimately hold no shader), kept the first copy of the
2 duplicate keys and recorded them, and produced the 13,599 + 1,304 sources = the 14,903 shaders the standalone run
predicted. Nothing in the run was empty, and no `[RED]` line appears in any stage log. (The scan counts 120 files
under the RomFS where the earlier standalone run counted 113 - the difference is the DLC extraction's own entries;
the 46 paks and `pakchunk0`'s `records:` line are unchanged, so it changes nothing here.)

The `dm_split_conflict` rows reached the pack: `ports/MinecraftDungeons-data/profile/01006C100EC08000/`
`shader_map.tsv.conflicts.tsv` carries both (913b855c4d7219d1 UE873/UE14235 and cbf61c8806d75c86 UE874/UE14236), so
change 6's provisional-profile hand-off works; the profile the tool ships would have been left alone.

Nothing was changed for this entry - the four files of the plan are in place (`md5sum`: the live tree under `$NX2A_REPO`
is byte-identical to `files/<path>`, and differs from `orig/<path>`; `py_compile` clean), and this entry is only the
verification the earlier handoff said was missing.

Evidence: stage logs `work/01006C100EC08000_build/logs/{shader_split,android_shaders,android_host,make_ext_font}.log`,
`work/01006C100EC08000_build/logs/android_shaders.log` (`15027 of 15027 shaders ... failed: {}`),
`ports/MinecraftDungeons-data/nx2a-data.json`, `runtimes/01006c100ec08000/build.json`, and
`agent/workspace/tmp/port_rerun_1321.log` (exit 0).

## Runtime problems

### 2026-11-26 the game freezes ~0.5 s after the loading movie stops; the guest goes silent and never comes back (status: open)

**The fix proposed here was executed 13:52 and the 14:00 launch did NOT change this symptom - see the entry at the end of this section; the
0-byte-heap part of the cause below is disproved (the guest never calls SetHeapSize, and 2.00 GiB of heap changed nothing), and the
pool-drop-churn part is disproved (the churn is gone and the guest still stops). What remains true: the guest goes silent with no crash and
the cause is not pinned.**

(The plan below was approved by the player 2026-11-26 and its two profile steps were executed the same day - see the entry at the end
of this section for what was changed, the port result and what the next launch has to show. The text below stays as the diagnosis it
rests on. The status is open, not fixed: nothing has been launched on the new profile yet.)

Symptom: the game boots, plays its loading movie for ~100 s at 40 fps, presents ~3,100 real frames, and then stops
responding: the picture stops, and the app is still alive (the player can leave it, and the host records
`[hold] the game is held: the app is in the background` 38 s later). No crash, no black screen, no device lost, no error
at the moment of the stop. In the log the guest simply stops calling the host: the last line the frame loop writes is
`frame 3122 (107.24 s)` at 107.457 s, then nothing until 145.780 s. The previous run repeats it at 102.8 s.

Cause (what is measured; three defects, in the order they bite):

1. **The guest heap is 0 bytes.** The host prints its own layout at boot, `log.txt` line 64:
   `guest AS 0x4ab0000000 +0x1628000000  heap 0x60d8000000 alias 0x4ac0000000 stack 0x60c8000000`, and
   `0x4ab0000000 + 0x1628000000 == 0x60d8000000`: the heap starts exactly where the reserved block ends, so
   `g_heap_cap = RESERVE - (g_heap - g_as) = 0` (`nxnative/dm/host/hle_svc.c`, `mem_init()`).
   `tools/mem_layout.py` on this profile says the same: `heap 0x1628000000 (95,160,369,152) -> 0x1628000000`.
   The arithmetic: `mem_reserve 0x1628000000` = node area `0x10000000` + `mem_alias 0x1608000000` + `mem_stack
   0x10000000`, nothing left over.
   It is 0 by construction, twice over:
   - `nxnative/dm/games/profile_guess.py:171-176` grows an Unreal title's alias region to `0x1008000000` and grows the
     reserve by the same delta with the comment *"Keep the provisional heap when growing the alias region. With no heap,
     the SDK's initial 6 MiB SetHeapSize failed (issue #425)."* That guard only **preserves** whatever heap the earlier
     guess produced - and `mem[0]`/`mem[1]` already satisfied `reserve == node + alias + stack`, so it preserved a zero.
   - `porter/pipeline.py`, `alias_headroom()`, does exactly the same thing by design (*"so the heap ... stays as it is"*):
     it added the 24 GB `--alias-headroom 24` to `mem_alias` **and** `mem_reserve`, so the 0-byte heap survived the grow.
   The code's own comment names the consequence: with no heap the SDK's initial 6 MiB `SetHeapSize` fails. That is a
   game that cannot get its own memory and stops - the shape of this freeze.
2. **The UE4 per-texture virtual pools are refused: `small_vpool_sparse` is not set.** Three `[RED]`s at 23.688/23.693 s:
   `MapVirtual: non-contiguous mapping (true sparse) not implemented: virtual pool 0x4cc053ea28 already maps to
   0x54850c0000, this request wants 0x5485270000` (and two more). Each of those pools was created and first mapped at
   7.760 s (`virtual pool 0x4cc053ea28 (0x50000 bytes) points at physical pool ... + 0xc0000`), and 16 s later the game
   maps **other** pages of the same pool. The sizes are 0x50000, 0xb0000, 0x320000 - the 0x20000..0x560000
   per-texture virtual pools that `hle_nvn.c:2266-2268` documents for **OCTOPATH TRAVELER (Unreal Engine 4)**, word for
   word: *"aliased, the texture had no storage (created before any mapping) and the later mappings were refused
   (`[RED] MapVirtual: non-contiguous mapping`)"*.
   Why Minecraft Dungeons takes the same path: `hle_nvn.c:2282`
   `if (o->size <= DM_GAME_APP_POOL && !DM_GAME_SMALL_VPOOL_SPARSE) return NULL;` - every one of these pools is far below
   the 3.21 GiB `app_pool`, so it keeps the alias path unless the profile turns the switch on. The switch is the profile
   row `small_vpool_sparse` (`nxnative/dm/games/game.py:167`, value `on`/`off`, default **off**), and the provisional
   `game.tsv` has no such row. So the mechanism this fork already has for exactly this engine is switched off for this
   game.
3. **The memory subsystem is under visible distress for the 5 s before the stop** (this is the measurable runway into
   the freeze, not a separate fault): the Vulkan pool report goes from `~10-38 ms` of dropping per second during the
   movie (3.0-26.0 s) to **495-503 ms per second** at 102.3-106.4 s - 60-61 pools made and 60-61 dropped every second,
   135 MB/s of churn, `0 in slab slots`, all `from kept buffers`. The last frame before silence is frame 3122 with
   `GPU 35.9 ms` and a 39.4 ms whole frame. A frame loop that spends half of every second inside the pool drop path is
   one step away from not finishing a frame at all - and at 107.4 s it never finished another one.

**What is ruled out, with the evidence:**
- *A black screen*: `presents shown 2999, no image 0, never drawn 0` (line 1385) - every presented frame had an image
  drawn into it, and the player saw the loading movie. This is a freeze of a drawn picture, not a black screen.
- *A GPU hang / device lost*: no `device lost`, no `[RED] drain waits over 1 s`, no `timeout`, no `vk` error anywhere in
  either log. The GPU reported 35.9 ms of work on the last frame and then the CPU stopped submitting.
- *The alias window running out*: 22 `AllocateAddressRegion` vs 4 `FreeAddressRegion` in the whole run, 1889 regions live
  at the end and the high-water mark walking to `+42.50 GB` of an 88.12 GB window - it had 46 GB of room left. And the
  two runs stop at **different** marks (41.25 GB / 42.50 GB), so a fixed bound is not what they hit. The region growth is
  real (all 4 frees happen before 3.4 s) but it is not this freeze.
- *An app-level freeze*: the app answers (it backgrounded cleanly and drained the GPU), and the phone is fine - the
  stall is inside the guest.
- *A cheat*: no cheat is in play.

Proposed fix (profile-only, no code; three steps, then one launch to verify):
1. **Give the guest a real heap.** In the profile the porter reuses,
   `work/01006C100EC08000_build/profile/01006C100EC08000/game.tsv`, change
   `mem_reserve 0x1628000000` -> `0x16a8000000` (+1 GiB). `mem_alias` and `mem_stack` stay as they are, so the heap
   becomes 1.00 GiB and `tools/mem_layout.py` will show `heap ... -> 0x16a8000000 (1.00 GB)` instead of a 0-byte heap.
   It must be done **on the provisional profile, not on a derived one**: `alias_headroom()` grows `mem_alias` and
   `mem_reserve` by the same amount on every re-port (8 GB automatically, or the `--alias-headroom` given), which
   preserves whatever heap the profile already has - so a heap set here survives the next re-port, and a heap added
   afterwards would be cancelled.
   *Where the fix should end up shipping:* once this profile is verified on the device it belongs in the tool tree as
   `nxnative/dm/games/01006C100EC08000/game.tsv` (this title has no profile there - the folder holds only `game.py` and
   `profile_guess.py`), which is what makes the port stop being `experimental`. That move changes the profile digest and
   re-translates all 15,027 shaders, so it is the **second** step (after the in-place edit is proven), not the first.
2. **Turn the Unreal sparse pools on.** Add the row `small_vpool_sparse\ton` to the same `game.tsv`. This is the row
   `game.py:167` reads into `DM_GAME_SMALL_VPOOL_SPARSE`, and the switch `hle_nvn.c:2282` tests: each per-texture virtual
   pool then gets its own reserved range and 4 KB page table, the first mapping decides its base, and later mappings
   `vm_remap` over their own part of it - the path upstream `shirai91/nx2android#76` (merged, Octopath Traveler) added
   and this fork already carries. The three `non-contiguous mapping` refusals should disappear.
3. **Re-port, then launch, then read the log.** A profile row is not a label: `game.py` turns it into `DM_GAME_*` and
   compiles it into the host, and `porter/host.py:149` refuses a device host built from another profile - so this needs
   a re-port (`libdmplay.so` + the hooks), not a hand-edited `libdmplay.so` on the phone. Expect the shader chain to be
   rebuilt if the profile lands in the tool tree (its digest changes); editing the provisional profile in place keeps
   `shader_map.tsv` and reuses the 14,903 shaders.

**Acceptance (what the next log has to show):**
- no `[RED] MapVirtual: non-contiguous mapping` line at all;
- `guest AS ... heap 0x...` where `heap != guest AS + mem_reserve` (`0x60d8000000` was the 0-byte value);
- the guest keeps presenting **past the movie stop**: a frame counter well beyond 3122 (and beyond 2718 on the older
  log), and no multi-second hole between the `[movie] Stop` and the next `[longframe]`, with the per-second `[vk]`
  memory-pool report still running afterwards.
- the pool-drop cost back to tens of ms per second instead of ~500.

**If it still freezes after 1-3, the next measurement (this is what names the thread):** nothing crashed, so there is no
backtrace; freeze it again and take a thread dump of the process while it is stuck (`debuggerd -b <pid>`, or the host's
probe: `DM_PROBE_POLL`/`DM_PROBE_WATCH` are wired for Android in this fork - see `porting-method.md` section 4). The
dump says whether the guest is in the pool drop path, in a GPU-timeline wait, or in its own code waiting for a texture
that never arrived - and that decides whether the next fix is vk (`#168`, take the buffer outside the pool lock; small
pools take a slab slot) or the host.

**Cross-reference for the other agent on this card:** the magenta surfaces and the missing BGM are being diagnosed
separately. If the magenta survives fix step 2, the two are probably the same cause - a texture whose storage was never
mapped is exactly a texture that draws as magenta - so step 2 should be tried before the magenta case spends a session
on the shader side.

Evidence:
- `log.txt` (13:29, 165 KB, 1416 lines) and `log.prev.txt` (13:27, 146 KB, 1325 lines) in the pack folder;
  `tools/log_triage.py --port ../ports/MinecraftDungeons-data`: **no crash signature in either log**, 7 `[RED]` lines
  each, none at the freeze.
- line 64: `guest AS 0x4ab0000000 +0x1628000000  heap 0x60d8000000 alias 0x4ac0000000 stack 0x60c8000000` (heap = 0 B).
- `tools/mem_layout.py --profile profile/01006C100EC08000/game.tsv`: node 256 MB + alias `0x1608000000` + stack 256 MB
  = the whole `0x1628000000` block; `heap 0x1628000000 -> 0x1628000000`.
- `profile/01006C100EC08000/game.tsv`: `mem_reserve 0x1628000000`, `mem_alias 0x1608000000`, `mem_stack 0x10000000`,
  `app_pool 0xCD500000`, `sys_resource 0x5000000`; **no `small_vpool_sparse` row**; header says
  *"Provisional game profile ... not checked by hand"*.
- `nxnative/dm/games/game.py:167-168` (row `small_vpool_sparse`, default `off`), `:201` (`DM_GAME_SMALL_VPOOL_SPARSE`).
- `nxnative/dm/gfx/nvn/hle_nvn.c:2282` (the alias-vs-sparse decision), `:2396` (the exact `[RED]` text), `:2266-2268`
  (the Octopath UE4 precedent).
- `nxnative/dm/host/hle_svc.c`, `mem_init()`: `g_heap = g_stack + g_stack_cap; g_heap_cap = RESERVE - (g_heap - g_as)`.
- `porter/pipeline.py`, `alias_headroom()`: adds the same `add` to `mem_alias` and `mem_reserve`.
- `nxnative/dm/games/profile_guess.py:171-176`: the Unreal branch's "keep the provisional heap" comment and issue #425.
- `log.txt` 1145/1146/1148 (the 3 refusals) against 472/473/474 (those pools' first mapping at 7.760 s);
  `log.prev.txt` 1111-1113 the same three at 25.258 s.
- `log.txt` 1395-1405: the pool drop cost 495-503 ms/s at 102.3-106.4 s, against 6.8-37.6 ms/s at 3.0-26.0 s.
- `log.txt` 1412 -> 1413: last line 107.457 s, next 145.780 s (`[hold]`); `log.prev.txt` 1321 -> 1322: 102.819 s to
  168.777 s.
- `log.txt` 1385: `present ... presents shown 2999, no image 0, never drawn 0`.

### 2026-11-26 the profile fix, executed: a 2.00 GiB guest heap and `small_vpool_sparse on`, ported and compiled into the host (status: fixed)

This is the execution of the freeze plan's steps 1-2 and of the magenta plan's single fix - they are the same two profile rows, so one
re-port settles both. The code/profile entry is fixed and verified as far as a port can verify it; the two runtime symptoms are
unverified until the player launches the game (their entries above and below are set to open for that reason).

Symptom (what was wrong before this entry): the guest heap was 0 bytes - `log.txt:64` `guest AS 0x4ab0000000 +0x1628000000 heap
0x60d8000000 alias 0x4ac0000000 stack 0x60c8000000`, i.e. the heap starts exactly where the block ends - and the UE4 per-texture
virtual pools were refused: 3 x `[RED] MapVirtual: non-contiguous mapping (true sparse) not implemented` at 23.688-23.693 s.

**What was changed, and why in that place**

1. `work/01006C100EC08000_build/profile/01006C100EC08000/game.tsv` (the provisional profile this port reuses; original kept as
   `orig/_profile/01006C100EC08000.game.tsv`, the changed copy as `files/_profile/01006C100EC08000/game.tsv`):
   - `mem_reserve 0x1028000000` -> `0x10a8000000` (+2 GiB over the guessed block, `mem_alias` and `mem_stack` unchanged);
   - new row `small_vpool_sparse<TAB>on`, with the reason written as comments above it.
   Why this is the durable place (measured in the porter, not assumed): `nxnative/scripts/build_ipa_from_nsp.py write_profile` keeps an
   existing `game.tsv` on purpose - its docstring says *"An existing game.tsv is kept, so it can be edited by hand; delete it to
   regenerate"* - and `porter/pipeline.py experimental_profile` reuses it (`reusing the provisional profile from the last run`),
   so the edit survives every re-port of this build folder. The copy that would be wiped is `profile-mem/`
   (`extract()` runs `nsp.rmtree(self.work / 'profile-mem')` before it copies the profile again), and it is regenerated from this file
   plus `alias_headroom()`, which adds the same amount to `mem_alias` **and** `mem_reserve` - so a heap set here survives the headroom
   as well. That is why +2 GiB went into the source and not the final value: with the 24 GB headroom the port passes (the app's own
   config for this card is `exp: true, mt: true, alias: 24`), `0x10a8000000` becomes exactly the approved `0x16a8000000`.
   Rejected for this run: moving the profile into the tool tree (`nxnative/dm/games/01006C100EC08000/game.tsv`). It makes the port
   non-provisional (the guess warning and the provisional/derived build checks change meaning) and changes the profile digest, i.e. one
   more re-translation of the 15,027 shaders - the plan orders that move after a launch proves the values ("the second step, not the
   first"). Also rejected: writing the file into `$NX2A_HOME/profiles/` (the player's imported-profile layer) - same classification
   change, and the porter replaces the whole work profile folder from it, shader tables included.
2. `nxnative/dm/games/profile_guess.py` (tool tree; `orig/nxnative/dm/games/profile_guess.py` + `files/nxnative/dm/games/profile_guess.py`,
   listed in `fix.md`): the Unreal branch comment claimed to keep a heap (`With no heap, the SDK's initial 6 MiB SetHeapSize failed,
   issue #425`) but only *preserved* whatever heap the earlier layout produced - a heap of zero stayed a heap of zero. The branch now has
   a floor: if the computed block leaves the heap at `mem_reserve == node area + alias + stack` or below 2 GiB, the block is grown to
   `node area + alias + stack + UNREAL_HEAP` (2 GiB) and the written reason says so. This is a guard for the next survey (this card's
   stored profile came from an older guess and is now edited by hand, so `guess()` does not run for it): run against a synthetic version
   of this card's facts the rule now yields `mem_reserve 0x10a8000000` / `mem_alias 0x1008000000` - the same block the profile carries,
   with `heap = 0x80000000 (2.0 GiB)`. It has no effect on this port (nothing calls `guess()` when a profile exists) and does not touch
   any shipped profile.
3. Nothing else was touched. In particular `dm/host/hle_audren.c` and the multi-renderer table were **not** changed: that is a separate
   fix, the player has not approved it, and mixing it in would make the next log ambiguous.

**Port result, per stage** (`python3 -m porter port '/storage/emulated/0/switch/[01006C100EC08000] [v1769472] (1G+1U+7D).xci'
--experimental --mt-replay --alias-headroom 24 -k <prod.keys>`, stdout `agent/workspace/tmp/port_heap_sparse_1352.log`, exit 0):
```
13:52:14 no game profile for 01006C100EC08000: reusing the provisional profile from the last run (…/profile/01006C100EC08000)
13:52:14 alias region: mem_alias 0x1008000000 → 0x1608000000 (+24 GB, --alias-headroom): …/profile-mem/01006C100EC08000
13:52:14 ✓ [1/8] build nx_extract (0:00)
13:52:14 ✓ [2/8] extract v0 (0:00): reused
13:52:14 ✓ [3/8] extract DLC (0:00): 7 DLC, reused (inputs unchanged)
13:52:15 46 Unreal pak(s) by footer version: 8 x46; version 8 and 4 keep their shaders in the pak, which the shader split reads
13:52:15 ✓ [4/8] rewrite (0:00): main, subsdk0, sdk, reused (inputs unchanged)
13:52:21 ✓ [5/8] shader split (0:05): 14,903 shaders
13:54:13 ✓ [6/8] Vulkan shaders (1:51): 15,027 of 15,027 shaders, 78 MB
13:54:24 ✓ [7/8] host (0:10): 2.2 MB
13:54:25 ✓ [8/8] data pack (0:00): 42 files, 0.2 GB
13:54:25 done: /data/user/0/com.nx.android/files/ports/MinecraftDungeons-data            EXIT=0
```
No regression: the stage outputs are the previous run's (14,903 / 15,027 of 15,027 / 42 files), `logs/android_host.log` ends with
`compiled 204 sources, 0 failed` and `stripped … 2258 KB`. Two stages differ from the previous run for the expected reason, not a
fault: `[6/8]` was **not** reused (1:51) because the profile digest changed - it translated all 15,027 again and wrote 78 MB - and
`[7/8]` rebuilt the host from the new profile in 10 s.

**The heap arithmetic, before and after** (`tools/mem_layout.py` on the profile that was compiled, i.e. `profile-mem/`):
```
before:  block 0x1628000000 (95,160,369,152) = node 0x10000000 + alias 0x1608000000 + stack 0x10000000
         heap 0x1628000000 (95,160,369,152) → 0x1628000000 (95,160,369,152)      0 bytes
after:   block 0x16a8000000 (97,307,852,800) = node + alias + stack 0x1628000000 (95,160,369,152) + heap
         heap 0x1628000000 (95,160,369,152) → 0x16a8000000 (97,307,852,800)      2,147,483,648 = 2.00 GiB
```
The heap grows by `0x16a8000000 - 0x1628000000 = 0x0080000000` = **2.00 GiB**, not the 1 GiB the plan's text named (that arithmetic
was off by a factor of two); the block value itself is exactly the approved `0x16a8000000`, so nothing beyond the approved change was
made. The pack's own profile agrees: `ports/MinecraftDungeons-data/profile/01006C100EC08000/game.tsv` now carries
`mem_reserve 0x16a8000000`, `mem_alias 0x1608000000`, `mem_stack 0x10000000`, `small_vpool_sparse on` (the pack grew from 249,139,436 to
249,140,536 bytes: the profile rows and their comments).

**The two rows are inside the host, not only in a file** (this is what makes the next launch a real test):
```
work/…/android/host/gen/01006C100EC08000/game_profile.h
  #define DM_GAME_MEM_RESERVE 0x16a8000000ull
  #define DM_GAME_MEM_ALIAS 0x1608000000ull
  #define DM_GAME_MEM_STACK 0x10000000ull
  #define DM_GAME_SMALL_VPOOL_SPARSE 1
runtimes/01006c100ec08000/build.json   profile_h 14e3e8ff… → 0de0ae142a152b010dd68e3638118020a72d477f61e1801d83d5f3361ae1d0ac
md5 d8c7f2564c177aa3dd5820d870ab3dc5  work/…/android/host/libdmplay.so
md5 d8c7f2564c177aa3dd5820d870ab3dc5  runtimes/01006c100ec08000/libdmplay.so   (2,312,864 B, both)
```
`game.py:167` is the row's reader and `hle_nvn.c vpool_reserve()` its user (`if (o->size <= DM_GAME_APP_POOL &&
!DM_GAME_SMALL_VPOOL_SPARSE) return NULL;`), so with `DM_GAME_SMALL_VPOOL_SPARSE 1` those pools now take the reserved-range path.

**What this proves, and what it cannot**
- Proved: the profile the host is built from has a non-zero heap (2.00 GiB) and `small_vpool_sparse on`; the port is green end to end
  with the same counts as before; the pack and the runtime on the phone are the products of that build.
- Not proved: that the game now boots past the movie without freezing, and that the magenta is gone. Both need one launch.

**The next launch has to show (acceptance, from the plans)**
- the boot line `guest AS … heap …` with `heap != guest AS + mem_reserve` (`0x60d8000000` was the 0-byte value); the block is
  0x16a8000000, so expect `heap` = `guest AS + 0x1628000000`;
- `[nvn] virtual pool … : sparse, own address range` lines (hle_nvn.c:2307) and **no** `[RED] MapVirtual: non-contiguous mapping`;
- the guest keeps presenting past the movie stop: a frame counter well beyond 3122, and no multi-second hole after `[movie] Stop`;
- the per-second `[vk]` pool-drop cost back to tens of ms instead of ~500 ms;
- no magenta on the menu/gameplay picture.
If it still freezes: the plan's own next measurement (a thread dump of the stuck guest, `debuggerd -b <pid>`, or `DM_PROBE_POLL` /
`DM_PROBE_WATCH`) is what names the thread - nothing crashed, so there is no backtrace to read.

**Next step for the player**: launch Minecraft Dungeons from its page (the pack and the runtime are already rebuilt; nothing else to do),
let the loading movie finish (~100 s) and look at the menu - magenta or not, freeze or not. Then send the new `log.txt`. The audio fix
(the second renderer) is still **not** done and stays a separate decision.

**Durability note for the next session** (the one weak point of this change): the two rows live in the build folder's profile
(`$NX2A_WORK/01006C100EC08000_build/profile/01006C100EC08000/game.tsv`), not in the tool tree, because the plan orders the move into
`nxnative/dm/games/01006C100EC08000/` after the launch verifies the values. The porter reuses that file on every re-port, so nothing is
lost as long as the build folder exists; if it is ever deleted, the rows to re-add are `mem_reserve 0x10a8000000` and
`small_vpool_sparse on` (the exact file is kept as `files/_profile/01006C100EC08000/game.tsv` in this case folder).

Evidence: the stdout log above, `work/…/logs/{android_host,shader_split}.log`, `work/…/android/host/gen/01006C100EC08000/game_profile.h`,
`runtimes/01006c100ec08000/{build.json,libdmplay.so}`, `ports/MinecraftDungeons-data/{nx2a-data.json,profile/01006C100EC08000/game.tsv}`,
`tools/mem_layout.py` on `profile-mem/` and on the pack's profile, and the two copies of the profile in this case folder
(`orig/_profile/` = before, `files/_profile/` = after).

**Outcome (2026-11-26 14:00): the two rows are in effect and did not fix anything.** The next entry proves both by log: heap 2.00 GiB and
the sparse page-table path in use, with the freeze, the magenta and the missing BGM exactly as before. The rows are left in place (they are
harmless and the correct direction for a UE4 profile) and are still not moved into `nxnative/dm/games/` until a launch shows they help.

### 2026-11-26 14:00 the launch on the new build: STEP 0 passed, the heap and sparse-pool fix is in effect and DISPROVEN as the cause - three symptoms, three new measurements needed (status: pending approval - it changes no code and no profile row: it is three env-only launches, and the cause is not pinned)

Everything here is from `ports/MinecraftDungeons-data/log.txt` (127,931 B, 1173 lines, written 14:00:57 - newer than the pack and the
runtime, both 13:54) and from the code in `$NX2A_REPO`. No code or profile was changed this session.

#### STEP 0 - did the new host run? Yes, unambiguously.

- `log.txt:64`: `guest AS 0x4a30000000 +0x16a8000000  heap 0x6058000000 alias 0x4a4000000 stack 0x6048000000`. The reserved block is the
  new `0x16a8000000` (the old build printed `0x1628000000`), and `0x4a30000000 + 0x1628000000 = 0x6058000000` = the printed heap base, so
  `g_heap_cap = 0x16a8000000 - 0x1628000000 = 0x80000000` = **2.00 GiB**. This is exactly the value the 13:54 entry predicted.
- The three `[RED] MapVirtual: non-contiguous mapping (true sparse) not implemented` lines are **gone**: the log holds 4 `[RED]` lines in
  total (`log_triage.py`: line 93 ssl service 1.709 s, 148 window format 2.103 s, 259 audio silent sink 2.376 s, 360 second audio renderer
  3.241 s) and none of them is MapVirtual. The 31 `MapVirtual: the storage of virtual pool ... points at physical pool` alias lines (7 of
  them with a negative base) are gone as well.
- `log.txt:344` (2.823 s): `[nvn] virtual pool 0x4c40028368: the host cannot alias physical pages here: mappings are kept in the page table
  only (textures read it, the GPU cannot address the pool)` - the sparse page-table path (`hle_nvn.c:2368`) is in use. It is printed once
  per process on purpose (a static counter), so one line covers every such pool.
- Identity of the build: `runtimes/01006c100ec08000/build.json` `profile_h 0de0ae142a152b010dd68e3638118020a72d477f61e1801d83d5f3361ae1d0ac`
  = the pack's `nx2a-data.json profile_h`; the runtime `libdmplay.so` md5 `d8c7f256...` is the one the 13:54 port wrote.

So: the app launched the freshly built runtime and the freshly written pack. **Nothing is stale; there is nothing to reinstall.**

One acceptance point of the 13:54 entry was wrong on my side, not on the host's: it expected `[nvn] virtual pool ...: sparse, own address
range`. That line lives at `hle_nvn.c:2307` and is printed only for `o->vmode == 2`, i.e. pools **larger than the application pool**. A
small pool switched on by `small_vpool_sparse` takes the reserved-range path silently and prints nothing, so its absence is expected.

#### What this run rules out (the fix ran, and none of the three symptoms moved)

1. **The 0-byte guest heap is not the cause of the freeze - and the heap was never even used.** The guest never calls SetHeapSize in this
   run: `hle_svc.c:170` would print `[mem] heap %.2f GB (heap region %.2f GB)` on the first successful call and `hle_svc.c:158` would print
   `SetHeapSize OOM: req ... > cap ...` on a failure; the log has neither (the case file never recorded one on the old build either). The
   premise `the SDK's first 6 MiB SetHeapSize failed` came from the comment of `profile_guess.py`'s Unreal branch, never from a log line.
   `QueryMemoryInfo`'s `I_HeapSize` now answers 2 GiB instead of 0 (`hle_svc.c:315`) and that also changed nothing. The row is therefore a
   **no-op for this title** - harmless, and still the better default for a UE4 profile, but not a fix.
2. **The three `[RED] MapVirtual` refusals are not the cause of the magenta.** They cannot happen any more, the pools are on the page-table
   path, and the magenta is unchanged. A second, independent reason says the same: the sparse read path (`pkg_upload` -> `nvn_sparse_copy`,
   `gfx_vk_tex.c:314`/`:319`, its log at `:333`) only runs for packaged uploads, and `texture uploads 0 first + 0 re-uploads` is on every `[longframe]` line, so this
   game's texture content never travels through it - it goes through GPU copies into the Vulkan image (`copy_b2t`,
   `gfx_vk_exec_copies.inc:25`), which the mapping mode does not affect. "No storage, zeros, magenta" does not describe this magenta.
3. **The pool-drop churn is not the runway into the freeze.** The end of this run reads (`log.txt:1159`, 45.251 s)
   `[vk] memory pools in the last 14.8 s: 8 made (24.5 MB, 18.6 ms; 0 in slab slots, 1 from kept buffers), 1 dropped (2.0 MB, 3.2 ms)` -
   tens of milliseconds over 14.8 s, against the 495-503 ms/s of the old run - and the guest still stops. The half-a-second-per-second
   memory distress of the old build is simply not there any more.
4. **The audio refusal is unchanged and its diagnosis still stands.** `log.txt:355-360` (3.241 s): `audren: OpenAudioRenderer rate 32000
   samples per frame 160 mix buffers 4 submixes 1 voices 64 sinks 1 effects 3` then `[RED] audren: a second renderer (the host drives only
   one)`; `audio #0 Close` at 23.151 s closes the host's own 48000 Hz/4-voice movie path when the movie ends. The fix is still the renderer
   table (`hle_audren.c:192`) and still not approved - it is not in this session's scope.

#### The remaining evidence, symptom by symptom

**Freeze.** The guest stops at frame 1272 (46.25 s, `log.txt:1168`), the last host call is 47.331 s (`:1169`), then 11.8 s of silence
until the player backgrounds the app at 59.096 s (`[hold]`, then `graphics suspended: in-flight GPU work drained` - the host was healthy
and could still drain, so this is not a host deadlock and not a GPU hang). No crash line, no `[RED]` at the stop, no `device lost`, no
`drain waits`.
Three things that change the reading and must not be misread:
- *The shape moved.* This run stops at frame 1272/46.25 s where the 13:29 run stopped at frame 3122/107.24 s. Both sit at ~28 fps, so it is
  not the same frame count: either the game reached the same visual point sooner (this run does `save commit #1` at 30.486 s and then runs a
  heavy menu scene - `502 draws` a frame against `3 draws` a frame during the movie, `log.txt:1149` vs `:1048`), or the sparse page-table
  path moved the stop. Which one is open; A/B below decides it.
- *The last host activity before the silence is mapping, not drawing.* Five `[mem] alias region mapped 1.00 GB (application pool 3.21 GB)`
  lines at 45.335, 45.336, 46.327, 46.336, 46.361 and 47.331 s (`hle_svc.c:292`, printed when the mapped total crosses a 256 MB boundary,
  either way) - the mapped total oscillates around 1.00 GB of a 3.21 GB pool, so the pool is not full, and `DM_GAME_MEM_MAP_LIMIT` is off,
  so no map is being refused.
- *Which thread stopped cannot be read from this log at all.* Both self-dumping watchdogs of this fork are opt-in and were off
  (`crash.c:273-280`; `DM_YIELD_WATCH` defaults to 12000 but needs 30 s of continuous yields, and the 11.8 s wait was too short).
So: **the cause of this freeze is not pinned**, and that is the honest state after this launch. The 2 GiB heap and the sparse switch are both
out as causes; what the dump says next decides the layer.

**Magenta.** Unchanged per the player. What the log adds: `texture uploads 0` on every `[longframe]` line (normal for this title, but it
also means the sparse read path is never exercised), only 4 `[RED]` lines (no format/descriptor/deswizzle refusal), the 31 aliased pools
and their 7 negative bases gone, `write-protection faults 32` (nothing pathological), and the picture is now a 502-draws-a-frame scene, so
the magenta is on a fully drawn menu scene. The surfaces have not been identified yet: nothing in the log says which texture is magenta.

**BGM.** Unchanged and explained (see above, point 4).

#### Proposed next steps - one launch per symptom, all env-only, no code, no profile row (status: pending approval)

**A. Freeze - name the stuck thread (this is the whole first priority).** Add two rows to the launch environment `env.txt` (the app
reads it at launch; it already carries DM_* rows), then launch, let the loading movie finish, and **leave the frozen picture alone for 45+
seconds before pressing home** - the two previous runs gave it only 38 s and 11.8 s, which is shorter than what the dumpers need:

```
DM_WATCH_STALL=30
DM_YIELD_WATCH=12000
```

`DM_WATCH_STALL=30` (`crash.c:273-280`, `watchdog_main` at `:45`) prints `[dm] state dump (progress stalled for over 1 second)` with every
guest thread's wait and backtrace and the graphics-side wait points as soon as progress stops for 1 s, and at 30 s prints
`[RED] watchdog: no progress since second N, stuck at tick T / stage S` and exits (128+SIGALRM, a clean way to end a frozen run).
`DM_YIELD_WATCH=12000` is already the default (`hle_thread.c:613-619`, `yield_watch`) but its dump needs three 10 s windows of yielding,
i.e. ~30 s of sitting still. Read the dump's timestamps: the pause menu and the loading screen also stop ticks, so a dump can land on one
of them (`crash.c:55-57` allows at most 3 per process, 10 s apart) - the dump that matters is the one at the frozen picture.
Verification signal: a dump naming the thread and its wait - a guest spin (`pc=main+offset`, no wait), a host futex, or a GPU-timeline
wait. Each points at a different layer (`nvn`/`vk`/host) and is the evidence the next fix needs. Without it, any fix would be a guess.

**B. Magenta - identify the surfaces before any more theory.** In the same launch (or a second one), from the pack's env:

```
DM_VK_SHOTS=4
DM_NVN_TEXINFO=<W>x<H>          # the pixel size of ONE magenta surface
DM_VK_LOG_UPLOADS=1
DM_VK_LOG_SPARSE=1
```

- `DM_VK_SHOTS=4` writes presented frames as PPM; `python3 $NX2A_REPO/tools/shot.py stats|png frame_XXXX.ppm` then says how much of the
  picture is magenta and where (or `tools/shot.py arm --count 4` asks the running game for frames through `ctl-01006C100EC08000.txt`).
  The player's answer to "**is it the world's textured surfaces only (walls, ground, props - so the menu icons and text are fine), or also
  icons and UI?**" is worth as much as the probes.
- `DM_NVN_TEXINFO=WxH` (`hle_nvn.c:504`) logs every texture of that size as it is initialized: `TEXINFO init ser=... mem=... pool=...
  (mem ...) off=... format=...` - which says whether the magenta class is block-compressed and whether it lives in a virtual pool.
- `DM_VK_LOG_UPLOADS=1` / `DM_VK_LOG_SPARSE=1`: a *silence* is itself an answer - if nothing is ever uploaded for those textures, the
  question becomes "what was supposed to write them".
Verification signal: for one magenta surface, its NVN format and pool; and whether any upload or copy ever writes it. If it is an ASTC/BC
image that is never written, the fix is a missing content path for that class of texture; if it *is* written and still magenta, it is the
colour/format family (`DM_VK_TEXBIND`, port-failures `runtime-symptoms.md` "The wrong colours: red and blue swapped, cyan, magenta",
`#87`/`#89`) - two very different fixes, which is why this measurement comes before a plan.

**C. Optional A/B of the sparse switch (one re-port, only if the player wants it).** `small_vpool_sparse off` with the 2 GiB heap kept, to
answer whether the sparse page-table path is what moved the stop from frame 3122/107 s to frame 1272/46 s. Verification signal: the frame
number the guest stops at. It is not proposed as a fix - the switch helps nothing and (from the magenta) hurts nothing.

**What the player does next**, in one sentence: launch once more with `DM_WATCH_STALL=30` (plus the magenta probes if they can name a
surface size) and, when the picture stops, leave it for a minute and send `log.txt` - the dump in it is what names the freeze.

Evidence: `ports/MinecraftDungeons-data/log.txt` 14:00:57, 1173 lines (`:64` boot layout, `:344` sparse page-table line, `:355-360` the
second audio renderer, `:1048`/`:1149` the draw counts, `:1159` the pool churn, `:1168` frame 1272, `:1169-1173` the hold),
`tools/log_triage.py --port ...` (no crash signature, 4 `[RED]`), `runtimes/01006c100ec08000/build.json`, the pack's `nx2a-data.json`,
`nxnative/dm/host/{hle_svc.c:64,158,170,292,315; crash.c:45-70,273-288}`,
`nxnative/dm/host/hle_thread.c:613-619`, `nxnative/dm/gfx/nvn/hle_nvn.c:504-506,2307,2336-2400`,
`nxnative/dm/android/{gfx_vk_tex.c:307-334, gfx_vk_exec_copies.inc:25}`, `nxnative/dm/host/hle_audren.c:192`,
`ports/MinecraftDungeons-data/env.txt` (read by the app at launch).



### 2026-11-26 gameplay is reached and the picture is missing its cast: the character and the monsters are gone, the status bar is pure black, the loading screen is stripes and a dot-matrix mosaic, and the voice is bad (status: open)

Diagnosis only: nothing in `nxnative/` and nothing in the profile was touched this round, no re-port was run, and the only file written is
the pack's `env.txt` (the next launch's probe set, item 8 below). Each cause below is named together with the switch or the log line that
decides between it and its rivals - **none of them is confirmed**, because the log of the run the player is describing no longer exists
(item 3). This round's evidence is the code, the one surviving probe log, and the porter's own logs of the two 16:17 / 16:25 ports.

#### 1. The player's own report (the player's observation, not a measurement of ours)

In the player's terms, translated; nothing here was read out of a log this round, and the case file keeps it separate from the
measurements in items 4-6:

- the game now **reaches gameplay** for the first time (earlier rounds stopped in the loading movie / the menu);
- "the character and the monsters have disappeared - the level is there, but nothing that moves is drawn";
- "the status bar that used to be there is now pure black";
- "the loading screen is full of evenly arranged coloured stripes, a dot-matrix mosaic, and vertical ghosting";
- "the voice quality is very bad, while the attack and the pickup sounds are fine".

#### 2. Is the described run the 16:17 run?

`evidence/audren-table-run-1617.log` (63 lines, greps of `audren`/`audio` lines only) **cannot name its own wall-clock time**: its only
time stamps are run time, 2.341 s to 163.280 s. What it does fix:

- it is a run **with the audio fix already in the host**: renderer #0 opens at 2.341 s (`rate 48000 samples per frame 240 ... voices 4`,
  the movie path), renderer #1 opens at 3.185 s (`rate 32000 samples per frame 160 mix buffers 4 submixes 1 voices 64 sinks 1 effects 3`,
  the game's own mixer) and logs `second renderer driven by a host thread and its own audio output (renderer #1)` - the line the fix
  introduced (before it, the 32 kHz/64-voice mixer was refused and the game had no in-game sound at all);
- renderer #0 closes at 23.232 s and from then on renderer #1 alone carries the game; it reports `rendered 24000 frames, 23508 of them
  not silent` at 143.280 s, `0 underruns` at every 2000-callback line after 22.6 s, mean render time 0.15-0.52 ms of a 5 ms budget, and
  `catch-up renders so far 66`;
- so it is a **two-and-a-half minute run that played its own mixer continuously** - the shape a run in gameplay has, and the shape the
  player's report implies.

Conclusion, in two parts. **It is consistent with the described run and nothing in it contradicts it**, but the file holds audio lines
only, so it cannot prove the picture symptoms. And **the described run cannot be older than the audio fix**: the player hears voice and
SFX at all, which needs renderer #1 driven, which only happens on the fixed host - so the described run is 16:17 or later, and this is
the only surviving trace of any such run. That is also why the voice finding is new and narrower than last round's "no BGM": the audio
now exists, and only its quality is wrong.

#### 3. Why no log exists now, and what makes a log land

- `front_player.c:758-759` (host start, before the game runs): `snprintf(p, "%s/log.txt", g_root)`, `snprintf(prev, "%s/log.prev.txt",
  g_root)`, `rename(p, prev)`, then `freopen(p, "w", stderr)`, a failure printed as `cannot write <path>`. So every launch moves the
  previous launch's log to `log.prev.txt` and opens a fresh `log.txt` (created empty if nothing is ever printed), and the two together
  are the last two runs.
- `porter/datapack.py:150`: every port **deletes the whole existing data pack folder** (`shutil.rmtree(dst, ignore_errors=True)` - "the
  pack of the last port ... the files it holds are the build's own (hard links)") and rebuilds it. Both port logs end at the same line
  (`✓ [8/8] data pack (0:00): 42 files, 0.2 GB`): `audren_table_port.log` 16:17:23 and `audren_table_port2.log` 16:25:35.
- Therefore **the 16:25 re-port is what deleted the 16:17 run's `log.txt` and `log.prev.txt`**, and every log before them. The pack
  folder's mtimes say the same thing: every rebuilt entry is 16:25, `shaders.dmsv` is 13:54 (a hard link keeps the build's own mtime),
  `env.txt` 16:39 (this round). Nothing about the game is being read from this absence - it is the port's footprint, not the game's.
- **What makes a log land**: one launch *after* the last port. Then `<pack>/log.txt` is that run and `<pack>/log.prev.txt` the run before
  it. A port after a run throws that run away.
- **Killed vs held** (the question the player's report raises): if a launch after the last port leaves no `log.txt` at all, the host start
  never reached line 758 - the app died or was killed during loading, in the profile/save setup, or at `dm_saves_start` (whose own line is
  `the request asked the app to end: the game is not started`). It cannot mean "the game ran but printed nothing": `freopen` creates the
  file at that instant, before any game code runs. An **empty** `log.txt` is therefore its own finding (host start reached, no line
  written at all), and a non-empty `log.txt` without a freeze line means the run ended without the watchdog firing.

#### 4. The character and the monsters are gone

What the host does today (code, read this round):

- `gfx_vk_exec_draws.inc:244`: for each vertex location the vertex shader reads, if the NVN format is unknown to `vertex_format()`
  (`gfx_vk_exec_formats.inc`: 0x19-0x24 `rgb[]`, 0x5D-0x62 `rgb_scaled[]`, everything else through `vk_fmt()`), **or** that stream has no
  buffer address, the host substitutes a constant attribute `(0,0,0,1)` and binds a 16-byte zero buffer (`:249`). **There is no log line
  and no counter for it**: every vertex of that draw collapses onto one point, the draw is still issued, and the model simply is not
  there while the world around it draws. This is the first candidate because it is the only mechanism in this tree that makes geometry
  vanish *silently* and completely.
- the skip classes do have counters, and they all print in the present statistics line (`gfx_vk_present.c` ~1230: `draws, skip_prog,
  skip_rt, skip_pipe, passes`): `skip_prog` (the shader is not in the bundle, `[RED]` once), `skip_rt` (`begin_pass`/`pass_commit`
  failed), `skip_pipe` (the pipeline handle is NULL, `gfx_vk_exec_draws.inc:315`). Pipelines are never dropped; they are built on an
  asynchronous queue (`APQ`), so a draw can arrive before its pipeline exists - `DM_VK_ASYNC_PIPE=0` builds them all synchronously.
- the front-face rule and the render conditions are the other two candidates: `DM_VK_FRONT=2`/`DM_VK_NOCULL=1` for the winding (the KB's
  "the ground is culled" row, #275), and `gfx_vk_exec_render_cond.inc` for `SetRenderEnableConditional` - the backend fakes the
  `SAMPLES_PASSED` report, so a game that takes the difference of two reports hides what is far away (this fork's own
  `case-01007820196A6000-occlusion`). **That file has no switch**: `grep getenv gfx_vk_exec_render_cond.inc` is empty, so this candidate
  cannot be A/B'd in this fork as it stands.
- the upstream's own shapes with the same symptom, and whether this fork can use them: `#365` (the pool lookup returned the outer pool,
  a character collapses to a point) needs `DM_VK_POOL_INNERMOST` - **absent here**; `#451` (a vertex stream across a chunk's end) needs
  `DM_VK_ZEROCOPY_CHUNK_MB` - **absent here**; `#103` (a constant buffer cut at a chunk's end) and `#231`/`#237` (geometry storage
  addresses not reflected) are core code this fork has.
- the unified reading with the magenta: this game's material textures are `SPARSE` (0x20) in the resident pool and the host has no
  content path for them (last round's finding), so a **masked** material draws nothing at all (zero alpha discarded) while an opaque one
  draws magenta or black. "The cast is invisible" and "the magenta" can be one cause, and the texbind histogram decides whether the
  character's shaders bind that class.

Deciding evidence: the present line's `skip_prog/skip_rt/skip_pipe` counts (0 for all three means draws were issued, so the geometry
collapsed rather than being refused) + `DM_VK_TEXBIND=all` read per material (are the character's textures the 0x20 class?) +
`DM_VK_PIPE_LOG` (attribute and binding counts per pipeline, and the shader keys `DM_VK_VATTR_LOG=<key>` needs next) + a pass dump with
its depth (`DM_VK_PASSDUMP=1`, `DM_VK_PASSDUMP_DEPTH=1`: depth present and colour absent = the fragment side; nothing in the depth =
the geometry side).

#### 5. The status bar is pure black

What the host does today: images are created as **zeros** (`gfx_vk_tex.c`), and an image that never receives content is only cleared to
black on its first use when it carries `TRANSFER_DST` **and** is not block-compressed (`gfx_vk_tex.c` ~294-295, ~960-961) - a
block-compressed zero block decodes opaque black (RGB 0, alpha 1), an uncompressed one is transparent black. So a zero-content texture
drawn opaque is a **black rectangle** with nothing magenta about it, and the bar is exactly that shape.

Candidates, in order: (a) the bar's own texture is the zero-content class (same root as item 4); (b) the UI/overlay pass that draws the
bar never runs or is skipped (`skip_rt`, or a draw with no usable render target); (c) the pass wrote into a target the present never
composites; (d) a masked clear wrote the wrong channels (`#179`, `ClearTexture` mask 0x8).

Deciding evidence: `DM_VK_TRACE_PASS=<n>` logs every draw of the pass that covers the bar (targets, depth, textures, pipeline state), and
`DM_VK_TEXBIND=<key>` on that pass's UI shader then names its texture. `DM_VK_SHOTS=N` (live, `gfx_vk_present.c:1089`: each of the next
N presents written as `frame_<n>.ppm` into the pack folder, through the app's live ctl line) catches the exact frame. **`DM_VK_TEXBIND=all`
will not show this one**: `all` skips a draw that samples nothing or only single-level targets (`gfx_vk_exec_draws.inc:115-124`), which
is exactly what a UI draw is. `DM_VK_PIXEL_HISTORY` is the third alternative but `settings.tsv:313` limits it to a single-sample
B10G11R11 target 0, so it does not apply to a BGRA8 UI target.

#### 6. The loading screen: evenly arranged stripes, a dot-matrix mosaic, vertical ghosting

Three mechanisms, three different looks, and this is where the shape of the defect does the work:

- **a sparse texture whose tiles were never mapped**: unread tiles return zeros and mapped ones return the picture, and the boundary is
  tile-shaped - a **mosaic of squares** at tile granularity, in bands. Decided by `DM_VK_LOG_SPARSE=1` ("which sparse textures are read,
  and how much of them was not mapped yet", `settings.tsv:280`) and by the `[RED] virtual pool remap` lines. This is the same class as
  the magenta, one step further along (last round mapped 3 lines away; the magenta never moved).
- **uploaded, but read through the wrong layout or pitch**: `gfx/tex/nvn_deswizzle.c` reads the guest's Tegra X1 block-linear storage
  with the descriptor's own `format`, `flags` and `stride`; a wrong block dimension gives 8x8-shaped blocks (the **dot-matrix**), and a
  wrong pitch shifts every row by a constant, which accumulates into **diagonal bands and vertical ghosting**. The deswizzle never
  second-guesses the descriptor, and nothing in the tree logs a disagreement between the descriptor and the bytes.
- **never uploaded at all** (leftover memory): structureless noise, or the previous frame's content.

Deciding evidence: `DM_VK_LOG_UPLOADS=1` (already in `env.txt`) says whether the loading screen's texture is uploaded or refused with a
reason - if it appears in no upload line at all, the third mechanism is the one and the fix belongs in the content path, not in the
deswizzle. `DM_VK_TEXBIND=all` prints per slot `size, nvn format, levels, flags, stride, pool+offset`, so the descriptor of the loading
screen's own texture is in the log. `DM_VK_TEXBIND_DUMP=<group>` then writes that texture's storage as the GPU has it, for an offline
deswizzle - and the descriptor printed beside it lets the same bytes be deswizzled two ways and compared with the artwork. (The older
`DM_VK_TEXDUMP=<pool>+<off>` cannot be aimed at a texture seen in an earlier run: the pool pointer changes every launch.)

#### 7. The voice is bad while the SFX are fine

What the host does today (read this round, `hle_audren.c`): the guest SDK mixes renderer #1 itself - its 64 voices, its 3 effects, its
4 mix buffers, its 2 sink inputs - and hands the host finished 160-sample blocks at 32 kHz. The host's contribution is exactly three
things: (a) it **clamps** the guest's int32 mix buffers (16-bit range) to int16; (b) it **resamples 32 kHz -> the device rate** with
`up_3_2` (`resamp_t`): a windowed **sinc, Blackman window, 16 taps, cutoff 0.9 of the input Nyquist, 3 phases, evaluated 8 input samples
late so every tap is known, the last 15 samples carried across block boundaries** - a real filter, not nearest or linear, so "cheap
resampler" is not this code; (c) it plays 240-sample blocks and keeps a catch-up queue. Renderer #0 (48 kHz) never touches any of it.

Candidates, and what tells them apart:

- **the resampler itself** (imaging and the 0.9 cutoff: a dull, slightly rough top end) - audible on sustained voice and music, mostly
  masked on short percussive SFX, which is the reported shape. There is **no switch** for it in `settings.tsv`, so proving it means
  reading the PCM;
- **clipping at the int16 clamp** (sustained voice and music sit loud, SFX are peaks) - the dump shows samples pinned at +-32767;
- **upstream of the host**, in the guest's own 64-voice mix with 3 effects - the host cannot see it without the dump;
- **not** the catch-up duplication the KB records for Animal Crossing / Three Houses (a buzz or stutter in music and voices): this run's
  evidence file shows `catch-up renders so far 62` unchanged from 33 s to 93 s (66 by 103 s) and `0 underruns` after 22.6 s, so steady
  state was not repeating blocks;
- **not** a wrong source rate or channel count, which are the usual "wrong pitch" causes: both would move SFX exactly as much as voice,
  because it is the same renderer and the same sink.

Deciding evidence: `DM_AUDREN_DUMP=<file>` (new row in `env.txt`): every block renderer #1 hands to its output, in play order, stereo
int16 at 48 kHz, to `<file>.1` (renderer #0 writes `<file>`), with `audren dump (renderer #N): <n> blocks, <n> rendered nothing,
<n> from the catch-up queue` lines in the log. If the dump is clean (no flat tops, no repeated blocks, no jumps at 160-sample edges),
what the player hears is added after it - the resample or the device - and the fix belongs there; if it is not clean, the cause is
upstream of the resampler. Note `devtools/pcm_glitches.py`, which `settings.tsv:16` and `hle_audren.c:191` name, **is not in this
tool tree** (`find` returns nothing), so the analysis is a short script here or the file comes back to the session whole.

#### 8. The next launch's probes (written into `ports/MinecraftDungeons-data/env.txt`)

The player's four probe rows are kept unchanged - each is bounded and each answers a question this run has to answer anyway - and
`DM_VK_DRIVER` (`Turnip_Gen8_V39`) is kept. Four rows are added, all of them capped:

| row | why this run needs it | volume |
|---|---|---|
| `DM_WATCH_STALL=5` (kept) | a run that stops must still dump its threads: 12 s with no presented frame -> `crash.c` writes every thread's wait and backtrace and exits | one dump |
| `DM_YIELD_WATCH=12000` (kept) | the busy-wait limiter watch; silent when idle | 0 lines so far |
| `DM_VK_LOG_UPLOADS=1` (kept) | the content-path counter the whole zero-content thesis hangs on: does the loading screen / HUD / character texture appear as an upload, or not at all | one line per upload |
| `DM_TOUCH_LOG=1` (kept) | does input reach the host before a stop | at most a few hundred lines |
| `DM_VK_LOG_SPARSE=1` (new) | which sparse textures are read and how much of them is unmapped - the mosaic/stripes reading, and the same class as the magenta | one line per sparse texture |
| `DM_VK_TEXBIND=all` (new) | per-material texture class and descriptor (size, NVN format, levels, flags, stride, pool+offset), comparable line for line with last round's histogram | at most 48 groups |
| `DM_VK_PIPE_LOG=1` (new) | the only launch-time evidence that separates "the draw was skipped" from "the draw ran and the vertices collapsed": attribute and binding counts per pipeline, the polygon state, and the shader keys a later `DM_VK_VATTR_LOG`/`DM_VK_TRACE_PASS` needs | first 600 pipelines + at most 16 polygon lines |
| `DM_AUDREN_DUMP=.../audren.pcm` (new) | the voice finding's only decisive measurement (item 7) | 192 KB/s - delete after one dialogue scene |

Deliberately **not** added: `DM_VK_PASSDUMP=1` (it adds barriers and depth reads and can hide the very bug it looks for, and a launch-time
value only dumps the first frames, which are the logos), `DM_VK_PIXEL_HISTORY` (B10G11R11 target 0 only), `DM_VK_SHOTS` at launch (its
N counts presents from the start, i.e. logo frames - it belongs to the live ctl line, see below), `DM_VK_VATTR_LOG` (wants a shader key,
which this run's `DM_VK_PIPE_LOG` supplies for the next one), and `DM_VK_ASYNC_PIPE=0` (it changes what is being measured).

#### 9. What the player has to do

1. Launch once on the current pack (no re-port after the run - a port deletes the log) and play until the symptoms are on the screen.
2. **At the loading screen and at the black bar**: if the app's live ctl line is available, send `env DM_VK_SHOTS=6` (or the shots the app
   offers) so the exact frame is written as `frame_<n>.ppm` into the pack folder; a phone photo of the screen is the fallback, and its
   shape (squares? bands? diagonal?) is what item 6 reads.
3. Let one dialogue scene play with `DM_AUDREN_DUMP` on, then **delete `audren.pcm.1`** (and `audren.pcm`) after copying what matters: 192 KB/s.
4. Exit the game normally (Back, then leave the app) and send `log.txt` + `log.prev.txt` from the pack folder.
5. If it freezes again, leave the frozen picture alone for 12+ s so the watchdog writes the thread dump.

#### 10. What is still undetermined

- which of the four symptoms share the zero-content root and which do not - the texbind histogram and the upload list decide;
- whether the vanished models are skipped draws, collapsed vertices, culled geometry, or masked materials;
- whether the voice defect is inside the guest mix or added by the host's clamp/resample;
- whether the loading screen's stripes are unmapped sparse tiles, a wrong stride, or a texture that was never uploaded;
- the freeze: this report does not mention it, and nothing in the surviving run says whether it still happens;
- and the fork gaps that would matter if `#365`/`#451` shapes turn out to be the models' cause: `DM_VK_POOL_INNERMOST` and
  `DM_VK_ZEROCOPY_CHUNK_MB` are **upstream only**, so that fix would have to be ported, not switched on.

### 2026-11-26 16:53 the probe run (16:53) read against its own output: the cast's material is the texture class that never gets mapped, the bar and the loading screen are not pinned, the audio is ruled the guest's own mix, and the freeze did not recur (status: open - recording only, the player asked for no fix this round)

**This entry is the record of the 11th session. Nothing was changed: no code, no profile row, no port, no fix.**
The player's instruction for the round was: read `log.txt` and `log.prev.txt`, answer the four in-game symptoms from the probes'
own output, then write it down and stop ("I am about to start a new session").

**What is on disk (the evidence this entry rests on)**

- Data pack `/data/user/0/com.nx.android/files/ports/MinecraftDungeons-data`:
  `log.txt` 360,874 B @16:53 (this round's run: guest 0.62 s -> 71.78 s, 1,800 presents at 60 Hz, 2,389,686 draws, 57,811
  passes, 213 pipelines); `log.prev.txt` 397,115 B @16:52 (the run before it: 204.8 s, 40,000 device callbacks); `env.txt`
  @16:39; `audren.pcm` 3,988,880 B (renderer #0, the movie path, 48 kHz stereo int16, 20.8 s) and `audren.pcm.1` 13,101,056 B
  (renderer #1, the game's own mixer, dumped as 48 kHz int16 after the host's resample: 3,275,264 stereo frames = 68.23 s =
  13,646 blocks of 240 frames); `vk_pipeline_cache.bin` (2,734,421 B) and `vk_pipelines.bin`, both written by the previous run;
  `shaders.dmsv` 82,239,795 B.
- **Neither PCM file was touched or deleted. They are the evidence for the audio ruling below; the next session should keep them.**
- The build that produced both logs is the runtime with `libdmplay.so` md5 `300f74e2a0f6fe803824748b1b12fa1e` - the 16:25 audio
  renderer table build. Both runs are post-port, so the log survived (the 16:3x paragraph in `## Current state` said no log of the
  16:17 run exists; that was true of the *16:17* run and is no longer the state of the case - logs from 16:48 and 16:53 do exist).
- Probe rows in force in `env.txt` (unchanged by this round): `DM_WATCH_STALL=5`, `DM_YIELD_WATCH=12000`,
  `DM_VK_LOG_UPLOADS=1`, `DM_TOUCH_LOG=1`, `DM_VK_LOG_SPARSE=1`, `DM_VK_TEXBIND=all`, `DM_VK_PIPE_LOG=1`, `DM_AUDREN_DUMP`.
- **One property of this run that must be stated before any negative result is read**: the pipeline cache was *warm*
  (`prewarm: 211 recorded pipelines on 3 threads`, 211 pipelines reported at 22.367 s), because the previous run had written
  `vk_pipeline_cache.bin`. The previous run was cold (`prewarm: 0 pipelines recorded` at 2.573 s, 6 pipelines at 23.3 s) and it
  counted `skipped (no program 0, no target 0, no pipeline 138)` at present 1200 and **617 at present 1800, where the number stayed
  for the remaining 100 s**. So the "no pipeline" skip class does fire on this title - but only on a cold cache, at the moment the
  level first draws. A run that starts from a wiped cache is a different experiment from this one; do not read this run's zeros as
  "the skip class never fires here".

**Symptom 1 - the cast is missing ("the character and the monsters have disappeared - the level is there, but nothing that moves
is drawn", the player's words). Status: cause narrowed, one probe short of named.**

- *Was it skipped?* No, not in this run: every stats line says `skipped (no program 0, no target 0, no pipeline 0)` -
  `log.txt:1043`-ish at 22.367 s/present 600, 49.515 s/present 1200, 69.474 s/present 1800. With the cold-cache caveat above, that
  branch is contradicted for the probed run and merely *not exercised* in the unprobed one.
- *What `DM_VK_PIPE_LOG` prints for the cast's pipelines*: 213 lines. The shape that carries a skinned, textured character is the
  six-attribute / four-binding / five-colour-target one, e.g.
  `pipeline 70: shaders c0783a368c9e0aad 4f03c6808b9daf2f 0000000000000000 topo 3 cull 0 front 1 mode 2 depth test 1 write 0 func 7
  stencil 1 | colour targets 5 (formats 122 64 44 50) depth format 129 | samples 1 a2c 0 blend 0 logic 0/3 | attrs 6 binds 4` and
  `pipeline 72: shaders c0783a368c9e0aad b790e82056a0fa05 ... cull 2 ... identical tail` (`log.txt:216`, `:218`). Attribute histogram
  over the 213 pipelines: attrs 1 -> 111, 2 -> 37, 3 -> 4, 4 -> 9, 5 -> 14, 6 -> 37; binds 1 -> 157, 2 -> 18, 4 -> 37. Formats are
  printed in decimal (122 = `0x7a`, 64 = `0x40`, 44 = `0x2c`, 50 = `0x32`, depth 129 = `0x81`). So the pipelines exist, they are
  built, and their state (cull 0/2, depth write off, 5 colour targets) is ordinary - the pipeline log finds nothing wrong with the
  cast's pipeline.
- *What the same draw binds*: `log.txt:1446/1447` - the group `texbind 5d47d7b6dc39c2ed/03536850174b0b18 stage 1 slot 128 id 370:
  512x512 nvn format 0x7d target 1 levels 10 flags 0x20 stride 0 serial 88 pool 0x5cc00de368+0 size 0x50000` and slot 129 =
  `256x256 format 0x4b levels 9 flags 0x20 serial 89 pool 0x5cc00de488`. **These two textures are the cast's albedo and normal map,
  and they are the only two textures in the game that any upload line ever names** (see symptom 4).
- *And their content is mostly missing*: both live in a virtual pool, and `log.txt:566` (2.878 s) says the host keeps the mappings
  in the page table only because it cannot alias physical pages there - unmapped pages therefore read as `0`
  (`hle_nvn.c:2663`). The sparse upload lines put a number on it: serial 88 has `0x40000` of `0x50000` bytes never mapped (80 %),
  serial 89 `0x10000` of `0x20000` (50 %). Both are re-read at 29.577 s with the *same* amounts logged `(again)`, so the guest does
  not map them later.
- Ruling: of the two named mechanisms, **"drawn but with zero content" is the one the evidence carries** (the draw is not skipped,
  the pipeline is fine, the material's storage is 50-80 % zeros, and zeros in a block-compressed format decode to a flat colour -
  the same class the magenta belongs to). "Vertices collapsed by the zero-attribute fallback" is still open and cannot be closed
  from this log: `DM_VK_PIPE_LOG` prints only counts (`attrs 6 binds 4`), never per-location format/stream/buffer, so the fallback at
  `gfx_vk_exec_draws.inc:244/:249` (unknown NVN vertex format or `!S.vbuf[a.stream].address` -> the silent `(0,0,0,1)` 16-byte
  substitute, which collapses a mesh to a point) can be neither seen nor excluded.
- **The one probe that decides it**: `DM_VK_VATTR_LOG=c0783a368c9e0aad` (and `=5d47d7b6dc39c2ed`) - it prints each vertex location's
  format, stream, offset, stride, divisor and buffer address once per named vertex shader. A `VK_FORMAT_UNDEFINED` or a null address
  on one of the six attributes proves the collapse; six valid formats with real addresses leaves the zero-content material.

**Symptom 2 - the status bar is pure black ("the status bar that used to be there is now pure black"). Status: not enough evidence.**

- `DM_VK_TEXBIND=all` cannot answer this by design: the "all" mode deliberately skips any draw that samples nothing or only
  single-level targets, because that is post-process or UI (`gfx_vk_exec_draws.inc:115-124`, the `mipped` test). The log's 592
  texbind lines / 321 parsed / 48 groups are all *material* groups; a HUD atlas (single-level, no mips) is invisible to this probe.
- The upload counter does say something: `log.txt` holds **8 upload lines total = 2 textures x 2 reads** (the two serials above), and
  `DM_VK_LOG_UPLOADS`' cap is 60 lines (`gfx_vk_tex.c:333`), so the total of 2 is the truth and not truncation. No HUD-sized texture
  is ever uploaded in 71 s. That makes "the bar's texture has no content path, so it draws as the zeros the image was created with
  (= opaque black)" the leading candidate - but the log never names the bar's texture, so this is a candidate, not a finding.
- **The probes that would name it**: `DM_VK_TRACE_PASS=<the UI pass>` (every draw of a named pass with its targets, textures and
  pipeline state), which needs the pass index first - or the cheap route, a live `DM_VK_SHOTS` frame armed through the control file
  `ctl-01006C100EC08000.txt` during gameplay (`shot.py arm --ctl /data/user/0/com.nx.android/files/ctl-01006C100EC08000.txt`), plus
  `DM_VK_TEXBIND=<the bar's pixel shader>` once the shader key is known.

**Symptom 3 - the loading screen is stripes, a dot-matrix mosaic and vertical ghosting. Status: not pinned; two mechanisms now have
numbers, one of them is contradicted in shape.**

- `DM_VK_LOG_SPARSE` output, complete: four lines, two textures, each reported twice with `(again)` - `log.txt:1438/1440`
  (23.553/23.555 s) and `log.txt:1970/1972` (29.577 s):
  `sparse upload: serial 89 256x256x1 format 0x4b levels 9 flags 0x20 size 0x20000 mem 0x72136f7000 pool 0x5cc00de488 tileH 3:
  0x10000 bytes not mapped (again)` and the serial 88 / 512x512 / `0x7d` / levels 10 / `0x50000` / `0x40000 bytes not mapped`
  counterpart. In `log.prev.txt` the same four lines appear at 24.368 s and 32.595 s with the two serials swapped.
- So the *unmapped sparse tile* mechanism is real and measured - but on **exactly two textures, and those two are the cast's
  material** (symptom 1), not a texture the log ties to the loading screen. Also, the shape is wrong for "dot-matrix": an unmapped
  run of `0x40000` bytes in a 512x512 ASTC 6x6 texture is a large contiguous band (tile rows), i.e. broad stripes/blocks, while
  "a dot-matrix mosaic with vertical ghosting" is the signature of a *fine* pitch/block disagreement in the deswizzle
  (`nvn_deswizzle.c`: block-linear GOB order, `tileH`/`tileD` from `nvn_tex.c`), which is only exercised by the textures that are
  actually deswizzled on upload - and again those are the same two.
- "Never uploaded" also remains open in a specific form: every other scene texture in this game reaches the GPU by some path the
  upload counter never sees (0 uploads besides the two). The texbind histogram (48 groups) shows the class: `(0x9a,0x8)` x118,
  `(0x35,0x8)` x40 (depth), `(0x9c,0x20)` x30, `(0x8b,0x20)` x28 (ASTC 6x6 sRGB, 512x512 level 10, e.g. serial 142, pool
  `0x5d00080d40`), `(0x3d,0x8)` x27, `(0x3f,0x8)` x17, ... - i.e. SPARSE-flagged, mipped, block-compressed scene textures in a
  *resident* pool. For those the host has no content path of its own, so this class draws whatever the guest's GPU copies put
  there; that is the still-pending plan below.
- **The probes that would pin it**: `DM_VK_TRACE_PASS` for the loading-screen pass + `DM_VK_TEXBIND=<its pixel shader>` +
  `DM_VK_TEXBIND_DUMP=<group>` (dumps that group's first mipped texture's storage block-linear, as the GPU has it, for offline
  deswizzle) - plus one screenshot of the same frame, since the player's three shapes (stripes / mosaic / ghosting) are what tells
  pitch from tile-granularity from zero content.

**Symptom 4 - magenta is now rare; the upload counter's new total. Status: recorded, no change from before.**

- 8 upload lines in `log.txt`, 8 in `log.prev.txt`, both naming the same two serials: **2 textures in 71 s, the same 2-in-70 s the
  15:2x round measured** (that round's serials were 85/86; this build's are 88/89 - the serial is a per-run counter, so the numbers
  are not comparable across runs, only the count is). Nothing about the upload path changed between the two rounds; magenta being
  rare (rather than the earlier flat-magenta loading screen) is consistent with a picture whose missing content is now mostly
  black/zero rather than flat magenta, but the log cannot prove that - the picture does.

**Audio - "the voice quality is very bad, while the attack and the pickup sounds are fine" (the player's words). Status: the host
side is ruled out; the defect is inside the guest's own 64-voice mix. This is a narrower finding than the 16:25 fix, which is in
this build and working.**

- Renderer #1 opens at 3.255 s as `rate 32000 samples per frame 160 mix buffers 4 submixes 1 voices 64 sinks 1 ... effects 3`;
  renderer #0 (the movie path, the host's own) at 2.291 s as 48000/240/4 voices. Both are driven (the table fix).
- The host's own counters, renderer #1, from `log.txt`:
  - `render time mean 0.06/0.08/0.12/0.08/0.08/0.09 ms / max 0.78/0.30/0.46/0.28/0.26/0.27 ms` against a **5 ms budget per frame**
    (`log.txt:888, 1297, 1998, 2089, 2120, 2245`) - the render thread is idle 98 %.
  - `audio #1 device callbacks ... 240-240 frames each, 4.0 blocks queued on average at callback; in these 2000, 0 underruns,
    0.0 ms zero-padded` at every window from 23.297 s onward (`log.txt:1298, 1999, 2090, 2121, 2247`); the only underruns in the
    run are at 13.257 s - `3 underruns, 15.0 ms zero-padded (all before the game's first sound: silence, not a gap)`.
  - `renderer #1 rendered 12000 frames, 5245 of them not silent` (63.441 s) and `audren dump (renderer #1): 12000 blocks,
    0 rendered nothing (zero-filled), 2 from the catch-up queue` (`log.txt:2244, 2246`), catch-up total 75 -> 77.
- The dump, measured (my own run of the numbers over `audren.pcm.1`, blocks of 240 stereo frames as the host writes them):
  peak 6352 of 32767, **0 clipped samples**, RMS 137.2 = -47.6 dBFS, 61.9 % of samples exactly zero, 58.7-58.8 % of the 13,646
  blocks fully zero, longest zero run 20.3 s (then 13.47 s and 6.26 s), L RMS 134.7 vs R 139.7 (no channel lost); non-zero-only
  RMS 222.4 = -43.4 dBFS. Renderer #0's file: peak 4653, no clipping, RMS 744.7 = -32.9 dBFS. Spectrum of renderer #1: second 25
  carries 85.5 % of its energy below 2 kHz (3.8 % 2-4 kHz, 7.1 % 4-8, 3.1 % 8-12, 0.5 % 12-16, nothing above); second 48 carries
  83.3 % below 2 kHz.
- **Where those zero runs are in time** (this is the part that settles "scene silence versus blocks the host never got"): the dump
  starts when renderer #1 opens, so dump 0.00 s = run 3.25 s. The three long zero runs land at run 3.25-23.55 s, 30.3-43.8 s and
  65.2-71.4 s. The **first one ends at 23.55 s - the same instant as the two sparse-upload lines and 0.26 s after renderer #0 (the
  movie) closes at 23.293 s**: during the movie the game's own mixer has nothing to play, which is correct behaviour, and it is
  20 of the 58.8 %. The content windows are run 23.55-30.3 s (peak 6352, zeros 59.3 %, the loading/menu sounds) and run 43.8-65.2 s
  (peak 2536/2747, zeros 7.3 %/2.9 %, RMS -42.7/-43.9 dBFS - gameplay). At 63.441 s the host itself counted 5245 of 12000 frames
  "not silent" (43.7 %), which matches the dump's 41.2 % of blocks that are not fully zero - so the host and the file agree, block for
  block, and 0 blocks were zero-filled by the host.
- In this tree's terms: the dump is taken in `capture()` *after* the 6->2 downmix, *after* `up_3_2` (3 phases, 16-tap Blackman sinc,
  cutoff 0.9 of the 32 kHz Nyquist = 14.4 kHz) and *after* the `v > 32767 ? 32767 : v < -32768 ? -32768 : v` clamp; the guest's mix
  buffers hold int16-range values in int32, so the clamp is a guard and not a gain. Therefore the level, the spectrum and the
  silence in the dump are the **guest's own**, and the host adds neither gain error nor clipping.
- Ruling: clipping is excluded (0 clipped samples, peaks 6352/4653), starvation is excluded (0 zero-filled blocks, 0 underruns after
  the first sound, 2 catch-up renders in 12,000, 0.09 ms of a 5 ms budget, 4 blocks always queued), and the resampler's passband is
  excluded (nothing above 16 kHz means the stopband works; a 16-tap fc 0.9 filter leaves 2-4 kHz untouched). What is left is the
  guest's mix itself: very quiet (gameplay RMS -43 dBFS, peaks -22 dBFS), dark (85 % of the energy below 2 kHz), and silent in
  scene-consistent stretches. "Bad voice, fine SFX" is the shape of a voice path that is mixed at a wrong level through the wrong
  submix/effect (three effects are open on this renderer), not of anything the host does.
- **The one measurement that settles "bad quality" if the log cannot**: dump the guest's own 32 kHz 160-frame frames *before* the
  downmix/clamp/resample (a raw counterpart of `DM_AUDREN_DUMP`) and A/B the same second against `audren.pcm.1`. Identical below
  4 kHz means the defect is already in the guest's mix; differences that appear only above 4 kHz would mean the resampler. Nothing
  shorter can separate the two, because the host's only processing is exactly those two steps.

**The freeze - did it recur? No. Status: recorded.**

- `log.txt` has no `DM_WATCH_STALL` stall line and no `hold`/`focus` stall line: the run reaches 71.78 s with 1,800 presents,
  `never drawn 0`, `no image 0`, guest time continuous, and no `[RED]` beyond the three known ones (2.230 s `[vk] the surface offers
  no format 0 for the window texture: its picture is lighter`; 1.798 s the game's own ssl; 2.499 s `audio #0` 201 ms without a
  callback, the silent sink standing in).
- `DM_TOUCH_LOG=1` printed nothing at all (the only "touch" in the log is the driver's `lrz_touch` line), so either no touch event
  reached the host this run or the player used the controller overlay - that probe's silence is not evidence of a freeze either way.
- The threshold is the problem, not the run: `DM_WATCH_STALL=5` only reports a stall longer than 5 s, and the 15:48 round measured
  this title's stalls at **1.3 s and 3.2 s** (focus/opmode round trips in `log.prev.txt`). A menu freeze of the kind the player saw
  is under the threshold, so "no stall line" cannot be read as "no stall". If the freeze is chased again, the probe must be
  `DM_WATCH_STALL=1`.

**Standing plan, still (status: pending approval) - the SPARSE scene class (from the 15:48 and 16:53 rounds; NOT executed, and not
to be executed without the player's word)**

Symptom: the scene's own textures (the cast's material first of all) draw without their picture; the same class the magenta belongs
to. Cause: `NVN_TEXTURE_FLAGS_SPARSE` on a *block-compressed* texture in a resident pool says nothing about who wrote the storage,
yet `cpu_content_tex`'s exclusion list refuses exactly that combination, so the host never takes the CPU-write path for those
textures; the upload counter stays at 2 for 71 s. Proposed fix (one row + one code line, the shape the 15:48 entry argued):
move `NVN_TEXTURE_FLAGS_SPARSE` into the `DM_GAME_TEX_CPU_UNCACHED && f->compressed` group of that list
(`nxnative/dm/android/gfx_vk_tex.c:578`), set `tex_cpu_uncached on` in `game.tsv`, re-port, and verify with the upload lines (up to 8
`texture ...: the CPU filled it before its first use: uploaded from its storage` lines) and the picture. Risk to state: if this
title's texel data arrives by a buffer->texture copy instead, the row changes nothing (uploads stay at 2) and the next probe is a
counter on `copy_b2t` (`gfx_vk_exec_copies.inc:25`), which no run has ever counted.

**Where the next session starts**

| symptom | status after this round | the one thing it needs |
|---|---|---|
| the cast is missing | cause narrowed to "the material's storage is 50-80 % never mapped"; the vertex-collapse branch still open | `DM_VK_VATTR_LOG=c0783a368c9e0aad,5d47d7b6dc39c2ed` on one run |
| the status bar is pure black | not enough evidence (TEXBIND's "all" mode skips UI draws by design) | `DM_VK_TRACE_PASS` on the UI pass, or a live `DM_VK_SHOTS` frame |
| stripes / dot-matrix / ghosting on the loading screen | not pinned; the unmapped-tile class is measured but on the cast's material, and its shape is stripes not dots | `DM_VK_TRACE_PASS` + `DM_VK_TEXBIND_DUMP=<group>` + one screenshot |
| the voice is bad, the SFX are fine | the host is ruled out; the guest's mix is quiet, dark and gappy | the raw pre-resample dump (32 kHz) A/B against `audren.pcm.1` |
| the freeze | did not recur in this run; the probe's 5 s threshold is above this title's 1.3-3.2 s stalls | `DM_WATCH_STALL=1` if it is chased again |

The build that produced `log.txt`, `log.prev.txt`, `audren.pcm` and `audren.pcm.1` is the runtime with `libdmplay.so` md5
`300f74e2a0f6fe803824748b1b12fa1e`; the pipeline cache left behind (`vk_pipeline_cache.bin`, 2,734,421 B) makes the next run's
first frames behave differently from a cold start - mention it when comparing runs.

### 2026-11-26 17:25 the 12th round: the probe configuration for the cast's vertex inputs, the window frame and the pass map is written into `env.txt`; the run itself could NOT be started from a shell (Android refuses it), so there is no new log - and preparing it produced two code-level corrections to the 11th round (status: open - recording only: no code, no profile row, no port; one launch is left for the player)

**No run happened this round.** The configuration is on disk and the probes are verified against the engine tree, but `log.txt`
and `log.prev.txt` are still the 16:53 pair (360,874 B / 397,115 B) and nothing in them was produced by the probes below. Every
answer to "(a) ... (e)" is therefore **not in this run**.

#### The launch could not be made from the shell (the exact refusal)

The idea that a case worker can start the title itself is wrong on this phone: the shell runs with the app's own uid, not the
shell's, and every entry point checks that.

- `/system/bin/am start --user 0 ...` -> `am[11]: cmd: inaccessible or not found` (`am` is a wrapper that execs `cmd`, which this
  uid may not).
- `/system/bin/cmd activity start-activity --user 0 -a android.intent.action.MAIN -c android.intent.category.LAUNCHER -p
  org.nx2a.t01006c100ec08000` -> `java.lang.SecurityException: Permission Denial: package=com.android.shell does not belong to
  uid=10320` (`ActivityTaskManagerService.assertPackageMatchesCallingUid`).
- `/system/bin/cmd package resolve-activity --brief org.nx2a.t01006c100ec08000` and `pm list packages` -> the same class of denial
  (`runListPackages ... asks to run as user 999 but is calling from uid u0a320`, needs `INTERACT_ACROSS_USERS`).

So the launch is the player's step, as it was in every earlier round. Nothing was faked: no log file was touched.

#### What is configured now (`ports/MinecraftDungeons-data/env.txt`, the launch rows only)

Kept as they were (each bounded, each answers a question the next read needs): `DM_VK_LOG_UPLOADS=1` (60-line cap),
`DM_VK_LOG_SPARSE=1` (one line per sparse texture read), `DM_VK_TEXBIND=all` (48 groups), `DM_VK_PIPE_LOG=1` (600 pipeline lines,
16 polygon-state lines), `DM_TOUCH_LOG=1`, `DM_YIELD_WATCH=12000`, `DM_WATCH_STALL=5` (see the correction below), and the paths.

Three rows added:

- `DM_VK_VATTR_LOG=c0783a368c9e0aad` - the probe the 11th round named for symptom 1. `gfx_vk_exec_draws.inc:233-245`: once, for a
  draw whose *vertex* shader is that key, it prints `vattr: VS <key> reads locations <mask>` and one line per location
  (`loc N fmt %#x stream %d offset %u | stream stride %u divisor %u | buffer %p`). `fmt 0` or a null buffer there is the
  zero-attribute fallback (`:244/:249`) that collapses a mesh to a point; six valid formats with real addresses put the fault back
  into the textures' content. It fires by itself on the first matching draw, so it needs no timing.
- `DM_VK_SHOT=700,1000,1300,1600,1900,2200` - headless frame shots of the window texture (`gfx_vk_present.c:1089-1105`; `DM_VK_SHOT`
  is a present list, read once, each hit one GPU wait). The presents are taken from this title's own last two runs (present 600 at
  22.367 s = end of the movie, 1200 at 49.515 s, 1800 at 69.474 s in gameplay): 700/1000 fall in the loading screen and the menu,
  1300/1600/1900/2200 in gameplay. This is the only probe in the toolbox that turns the player's four visual reports into a
  measurement I can read (six 1280x720 PPMs, ~2.8 MB each, in the pack folder).
- `DM_VK_TRACE_PASS=-2` with `DM_VK_LIST_AT=1300#2` - the UI pass, named without guessing. `gfx_vk_exec_passes.inc:133-150` prints,
  per pass of the listed submissions: `--- pass N: WxH, colour formats a b, depth format d; c0=<pool off>:<load op>(WxH) ...`,
  `before it, dispatches` reads, and `shaders at draw N: vs fs` whenever the pair changes. Volume: the log counts 57,811 passes
  for 1,800 presents = ~32 passes a present, so 2 submissions is ~64 pass lines plus the shader changes - bounded. It is the map
  the next round aims `DM_VK_TRACE_PASS=<n>` or `DM_VK_TRACE_SIZE=WxH[:fmt]` with; `DM_VK_TEXBIND=all` can never show a HUD atlas
  (it skips draws with no mipped texture by design, `gfx_vk_exec_draws.inc:115-124`).

Removed: `DM_AUDREN_DUMP`. The dump opens its file with truncation, so keeping the row would have overwritten `audren.pcm` /
`audren.pcm.1`, the 11th round's audio evidence that the player has not decided about. **Both files are untouched** (3,988,880 B
@16:52 and 13,101,056 B @16:53, unchanged). The audio is secondary this round anyway: the host side is ruled out by measured
numbers, and the open measurement (a raw pre-resample 32 kHz dump) needs code, not a row.

The previous `env.txt` is kept in this case folder as `evidence/env.before-12th-round.txt`.

#### Correction 1 - `DM_WATCH_STALL=1` (the 11th round's recommendation) is withdrawn; the row stays at 5

The 11th round assumed the threshold only gates the kill. Read in `dm/host/crash.c:45-73`, `watchdog_main` has two branches:

- `now - last >= 1 s` **and** `now - last < DM_WATCH_STALL s` -> `crash_dump_now("progress stalled for over 1 second")`: a
  non-fatal dump of every thread's wait and backtrace, at most 3 per process, at least 10 s apart, only once `g_watch_tick > 0`
  and pregame is over (`:55-57`);
- `now - last >= DM_WATCH_STALL s` -> `[RED] watchdog: no progress since second N, stuck at tick ...` + dump + `_exit(128+SIGALRM)`
  (`:58-70`).

With `DM_WATCH_STALL=1` the first branch's window `[1 s, 1 s)` is **empty**: the thread dump - the only thing that says *where* the
freeze sits without killing the run - disappears, and every gap of >= 1 s becomes an app exit. This title has measured legitimate
present gaps of 1.3 s and 3.2 s (15:48 round), so `=1` would kill the very run that is supposed to show the cast and the HUD.
5 keeps dumps for 1-5 s stalls and kills only a real hang; and the 16:53 run's silence on that branch is now a fact rather than a
blind spot: the branch was armed (`DM_YIELD_WATCH=12000: yield watchdog rate` at 1.799 s) and printed nothing, so no stall in
[1 s, 5 s) occurred in that run.

#### Correction 2 - "the cast's pipeline is c0783a368c9e0aad" is half right, and "the cast's material is serial 88/89" is not established

- Both cast shaders bind the two uploaded textures. `log.txt:1446/1447` (23.555 s, shaders `5d47d7b6dc39c2ed/03536850174b0b18`)
  and `log.txt:1711/1712` (28.902 s, shaders `c0783a368c9e0aad/b790e82056a0fa05`) both bind `serial 88` (512x512, format `0x7d`,
  levels 10, flags `0x20`, pool `0x5cc00de368`) and `serial 89` (256x256, `0x4b`, levels 9, pool `0x5cc00de488`). A third pair,
  `84867626757f35c2/5a8ccfb4280f7200` (`log.txt:1460`), binds `serial 89` alone.
- Their attribute shapes are **not** the same: `5d47d7b6dc39c2ed` builds `attrs 1 binds 1` pipelines (e.g. `pipeline 35`), while
  `c0783a368c9e0aad` builds `attrs 6 binds 4` ones (`pipelines 70, 72, 116, 120, 133, 144, 152, 154`). A 1-attribute, 1-stream
  draw has nothing to collapse, which is the second reason `DM_VK_VATTR_LOG` is aimed at `c0783a368c9e0aad`: that is where the
  fallback could hide, and both shaders touch the same two textures anyway.
- Both uploads land at 23.553/23.555 s - 0.26 s after renderer #0 (the movie) closes at 23.293 s and at the first non-silent block
  of the game's own mixer (23.55 s), i.e. **at the first frame of the loaded level**, when the loading screen appears. So the two
  textures are the first level textures of that load, not proven to be a character's albedo and normal map. The 11th round's phrase
  "the cast's material" is a candidate label, and this round marks it as one.

#### Answers to the five questions, as the round stands

| question | answer |
|---|---|
| (a) does the cast pipeline's draw happen, attributes/vertices non-zero | **not in this run** - `DM_VK_VATTR_LOG` was set, but no run used it |
| (b) does the status bar / HUD draw exist, on which pass, what does it sample | **not in this run** - `DM_VK_LIST_AT`/`DM_VK_SHOT` were set, no run |
| (c) the loading screen's stripes/mosaic: mapped vs unmapped tiles, upload/copy path | **not in this run**; what the old logs hold is unchanged: 4 sparse lines, 2 textures, `0x40000/0x50000` and `0x10000/0x20000` never mapped, re-read `(again)` at 29.577 s |
| (d) magenta now vs the 11th round | **not in this run**; the counter is unchanged at 8 upload lines naming the same 2 serials (`log.txt` and `log.prev.txt` alike) |
| (e) did the freeze recur, did the watchdog dump | **not in this run**: `log.txt` has 3 `[RED]` lines, none of them the watchdog (1.798 s the game's own ssl, 2.230 s the surface-format note, 2.499 s `audio #0` 201 ms). The dump branch was armed and silent (see correction 1) |

#### What the player has to do (this is the whole remaining step of the round)

1. Open Minecraft Dungeons' page in the app and start the game (the pack's `env.txt` is already the new one; nothing to re-port,
   nothing to rebuild - the runtime is still `libdmplay.so` md5 `300f74e2a0f6fe803824748b1b12fa1e`).
2. Let the movie finish and the level load exactly as in the 16:53 run, get into the level, **stand still in the level for about a
   minute** (the shots are tied to present numbers 1300-2200, so the run has to get that far), look once at the status bar and at
   the loading screen, then quit the game normally.
3. Leave the app alone for a few seconds after quitting so the log is flushed; `audren.pcm`/`audren.pcm.1` must **not** be
   deleted or moved - this round's rows do not write them.

#### The next single measurement

If the run above happens, the first line to look for is `vattr: VS c0783a368c9e0aad reads locations ...` followed by its location
lines: `fmt 0`/`buffer 0x0` on any of them = the vertex collapse and a host bug; six valid formats with real pool addresses = the
fault is the textures' content (the standing `NVN_TEXTURE_FLAGS_SPARSE` plan, unchanged, still awaiting the player's word).
Second: `frame_001300.ppm` (and 700/1000 for the loading screen) - the status bar and the loading screen as the GPU really has
them, the measurement the four visual reports have never had.


### 2026-11-26 18:20 the 12th round's run: the cast's vertices are not collapsed (six valid formats, real buffers), the two material textures are again the only uploads and still 50 %/80 % unmapped, the UI draws in pass 33, and the six frames turn the four visual reports into numbers (status: open - recording only: no code, no profile row, no port)

**The run.** `log.txt` 570,604 B, 172.3 s, ends with the player's own quit at 172.275 s (`[hold] the game is held: the app is in
the background`, `audio suspended`, `graphics suspended: in-flight GPU work drained`). `replay up to present 4800` at 168.620 s
(`log.txt:4786`): draws 3,267,744, passes 201,561, clears folded 91,325, dispatches 21,740, pipelines 212, **skipped (no program 0,
no target 0, no pipeline 0)**, presents shown 4,799, no image 0, never drawn 0 - about 28.5 presents/s. Six frames written by
`DM_VK_SHOT` at 25.825, 40.160, 51.759, 61.818, 71.895 and 82.005 s (`log.txt:1621,2196,2248,4575,4679,4695`). **Correction to the
12th round's own note: the shots are 1920x1080, not 1280x720** (6,220,817 B = 1920x1080x3 + a 17-byte header each), so there are no
pillarbox bars to exclude - the window texture is the whole picture.

#### (1) The vertex-attribute fork is answered - (b) collapsed vertices is out

`log.txt:1729-1735`, 29.433 s, the first draw of shader `c0783a368c9e0aad`:

```
vattr: VS c0783a368c9e0aad reads locations 0x3f
vattr: loc 0 fmt 0x22 stream 0 offset 0 | stream stride 12 divisor 0 | buffer 0x6483f2f000   (RGB32F, float3 position)
vattr: loc 1 fmt 0x26 stream 1 offset 0 | stream stride 8 divisor 0 | buffer 0x6483f2ff00    (RGBA8SN)
vattr: loc 2 fmt 0x26 stream 1 offset 4 | stream stride 8 divisor 0 | buffer 0x6483f2ff00
vattr: loc 3 fmt 0x27 stream 4 offset 0 | stream stride 8 divisor 0 | buffer 0x6483f30e00    (RGBA8UI)
vattr: loc 4 fmt 0x25 stream 4 offset 4 | stream stride 8 divisor 0 | buffer 0x6483f30e00    (RGBA8)
vattr: loc 5 fmt 0x11 stream 2 offset 0 | stream stride 4 divisor 0 | buffer 0x6483f30900    (RG16F)
```

Six locations, six **valid** formats, four distinct non-null buffers, strides 12/8/4, `divisor 0` on all. **No `fmt 0`, no
`buffer 0x0`**: the zero-attribute fallback (`gfx_vk_exec_draws.inc:244/249`) is not what happens to this mesh. The layout is a
plausible skinned vertex (float3 position + packed RGBA8 normal/tangent pair + a RGBA8UI block index + an RG16F weight pair) - the
geometry the guest hands over is fine. The fault stays in the textures' content, which is the fork's other branch.

#### (2) The pass map: the UI/HUD is pass 33, drawn last into the 1920x1080 window

`DM_VK_TRACE_PASS=-2` with `DM_VK_LIST_AT=1300#2` printed the submission maps at 51.765-51.789 s and 51.812 s (`log.txt:2253-4457`)
plus the following presents. Four submissions, ~34 passes each. The tail of every one is the same two passes onto the window:

- `pass 30: 32x32, colour formats 64 64; c0=a0e00:L(32x32)`; `pass 31: 1536x864, colour formats 44 64`; `pass 32: 1920x1080,
  colour formats 37 64, c0=0:L(1920x1080)` - 1 draw, `vs 5a28af21bdaaa546` = the composite blit;
- `pass 33: 1920x1080, colour formats 37 64, c0=0:L(1920x1080)` - **5 draws, `vs 1c053fe64386ad27` with two fragment shaders
  (`4ba38b18204f8bac`, `c3674e458d983c56`), blend 1, attrs 4 binds 1, depth test 0 (`log.txt:146/147/286`), and it reads three pool
  offsets: `90000 120000 1d0000`**. Colour format 37 = 0x25 = the window texture's own format (`log.txt:1394`), and the same
  pipeline family draws into a 1280x720 format-37 target at 2.376 s - a UI shader family. **Pass 33 is the HUD/status-bar pass**,
  last in the submission, onto the window, and it is invisible to `DM_VK_TEXBIND` exactly as the 11th round said.

Only one of its three textures can be named from this run: offset `+0x90000` is `id 4971: 64x64 nvn format 0x9c target 1 levels 1
flags 0x20 stride 0 serial 5507 pool 0x5d004fe4a0` (`log.txt:1743`) - a **SPARSE-flagged (flags 0x20), non-mipped 64x64, format 0x9c
atlas**, i.e. the same class as the cast's materials. `+0x120000` and `+0x1d0000` appear in **no** `texbind` line this run (grep: no
match), so their ids/serials are not in the log; and `DM_VK_LOG_SPARSE` names only serials 87/88, so pass 33's atlas is neither
uploaded nor reported. Whether that atlas is the never-written storage behind the black bar is **not decidable from this run** -
the bar's own draw is not named.

#### (3) Uploads and sparse: two serials, the same two classes as the 11th round, nothing new

- serial **87** 256x256x1 nvn format **0x4b (RGTC2_UNORM)** levels 9 flags 0x20 size 0x20000 (`log.txt:1448-1449`, 23.561 s,
  `sparse upload`): **0x10000 bytes not mapped (again)** = 50 %;
- serial **88** 512x512x1 nvn format **0x7d (ASTC_6x6)** levels 10 flags 0x20 size 0x50000 (`log.txt:1450-1451`, 23.564 s):
  **0x40000 bytes not mapped (again)** = 80 %;
- both re-read at 30.119/30.120 s with the full `upload: ... (again)` / `sparse upload: ... (again)` pair (`log.txt:2060-2063`) -
  the guest asked for them a second time and they were still never mapped;
- both are bound by `c0783a368c9e0aad/b790e82056a0fa05` stage 1 slots 128/129, `id 389`/`id 368` (`log.txt:1843-1844`, 29.454 s) and
  earlier by `5d47d7b6dc39c2ed/03536850174b0b18` (`log.txt:1457-1458`, 23.564 s). So the **cast pipeline itself samples the two
  never-mapped textures** - the material claim of the 11th round is confirmed at the pipeline level, not just by co-occurrence.

Two uploaded serials in 172.3 s, the same sizes/formats as the 11th round's 88/89 (serials one lower), 0 new uploads; the
`packaged textures: first uploads 0, re-uploads 0; write-protection faults 32` line repeats at 68.4 and 78.6 s unchanged.

#### (4) The loading screen, measured: one flat magenta field - no stripes, no dot matrix, no tile boundary

`frame_000700.ppm` (present 700, 25.825 s, the loading page after the movie's `Stop` at 23.247 s): **99.57 % of the frame is one
exact value, rgb(255,0,255)** = 2,064,759 px; 246 distinct colours in the whole frame (the remaining 0.43 % is the same colour at
the edges: 2,414 px with R>=200, G<=60, B>=200, HSV 300/1.00/1.00); the row mean and the column mean are uniformly 255; the
autocorrelation of the column and row profiles has **no local maximum beating its neighbours at any lag 2..40**. Zero stripe
boundaries, zero periodic cell. So the loading page as the GPU has it is a single unwritten flat surface, not a mosaic.
`frame_001000.ppm` (present 1000, 40.160 s) is 90.52 % pure black with 9.48 % content in bands (row bands >=80 % black: y0-906,
y909-950, y1007-1079), 16,369 colours, and its only autocorrelation bump is lag 18 (0.429 column / 0.739 row against neighbouring
lags - the decay of smooth content, not a grid).

`hle_nvn.c:398` documents this exact mechanism for this port: *"They stayed GPU-only textures with content 0, which ASTC decodes
as the error colour, and the cave came out magenta."* So magenta = **ASTC content 0**. The stripes-and-dot-matrix report is
**not touched by this run's evidence**: no captured frame shows a periodic structure, and no log line names a tile boundary. It
stays a visual report whose source lies outside these six presents.

#### (5) The freeze did not recur (4th run in a row)

No `stall`, no `DM_WATCH_STALL` dump, no `[RED]`, no device loss anywhere in 172.3 s; the run ends on the player's `[hold]` at
172.275 s, not on a stall. `DM_WATCH_STALL=5` was never reached (the timing block at 78.563 s: frame time p50 33.08, p95 38.11,
**max 141.97 ms** in 300 frames - slow, alive). Long frames are this title's normal: 142.0 ms at 71.91 s, 115.3 ms at 82.02 s.

#### (6) The six frames, measured (PIL, no eyeballing)

| present | time | pure black | what it is |
|---|---|---|---|
| 700 | 25.825 s | 0.0000 | flat rgb(255,0,255), 99.57 % - the loading page |
| 1000 | 40.160 s | 0.9052 | 9.48 % content in horizontal bands, 16,369 colours |
| 1300 | 51.759 s | **0.0000** | full-colour picture, no black pixel anywhere, bottom 12 % mean rgb 46.8/40.4/38.5 |
| 1600 | 61.818 s | **0.0000** | full-colour picture, mean rgb 66.3/57.7/50.4, column means 56..105 |
| 1900 | 71.895 s | 0.9997 | whole window black; 589 non-black px in one 52x25 island at x1748-1799, y990-1014 (greyscale, centre mean 135) |
| 2200 | 82.005 s | 0.0433 | pure-black bbox **(437,994)-(1482,1080) = 1045x86 px**, on the bottom edge |

The last row is the first measured picture of **the status bar as the GPU has it**: a flat-black rectangle 1045 px wide, 86 px tall,
sitting on the bottom edge from x437 to x1481 - not the whole bottom band, a bar. And it is **intermittent**: at presents 1300 and
1600 (10 s and 20 s earlier) not one pixel of the frame is black, so the bar was drawn with content there; at 1900 the whole window
is black; at 2200 the bar is flat black again. A static wrong texture would look the same at every present - these three states are
one minute apart inside one session, so the black is a *per-frame outcome*, not a fixed texture.

Magenta: **0 magenta pixels in the three in-game frames** (1300, 1600, 2200 - the largest single colour there is ordinary content),
2,064,759 in the loading frame. The player's observation is thus confirmed numerically from the frames themselves.

#### (7) Touch and pipeline cache

`DM_TOUCH_LOG=1` printed **nothing** (the only line matching `touch` in the whole log is the driver line at `log.txt:106`), so the
run has no touch event to correlate the black bar with. The pipeline cache was **warm**: `pipeline cache 2744813 bytes`
(`log.txt:111`), `prewarm: 212 recorded pipelines on 3 threads` (`:135`), `prewarm: 212 of 212` (`:472`). Consequence for reading
the counters: with a warm cache a "no pipeline" skip cannot fire for an already-recorded pipeline, so the `0` in
`skipped (no pipeline 0)` is weaker evidence than it is on a cold run (the 16:48 run, cold, skipped 617 at present 1800).

#### The player's observation, weighed: (a) skipped, (b) collapsed, (c) zero content, or (d) outside the frame?

- **(a) skipped - no.** Skips are 0/0/0 at every stats line through present 4800, and the pass map shows the cast pipeline drawing:
  `pass 2: 1536x864 ... shaders at draw 0: vs c0783a368c9e0aad fs e346ee8869b861bd` (`log.txt:2960-2962`) - **the first draw of the
  G-buffer pass**, and again at draw 307 (`vs c0783a368c9e0aad fs 1795c208a103757d`) in the same pass. Caveat: warm cache (7).
- **(b) collapsed vertices - no.** (1): six valid formats, four non-null buffers.
- **(c) zero / never-mapped content - this is what the storage says.** The cast's two material textures are the only uploads of the
  run and 50 %/80 % of them is never mapped, asked for twice, `(again)` both times.
- **(d) drawn outside the captured frames - no.** The frames are the window texture itself (`gfx_vk_present.c`), the whole picture,
  and the cast draws in pass 2, which composites into that window.

So the draw is issued, comes from a valid vertex buffer, and samples 50 %/80 % unmapped storage. About the player's distinction, the
honest reading is that one cause has two visible outcomes and this run shows only the second. **Magenta = ASTC content 0 that is
really read** (the loading page, 99.57 % one value; the menu's few objects). **Absent = the same class of storage bound to a draw
whose fragments do not reach the picture**: RGTC2 zero content (serial 87) does not decode to magenta at all (it is a normal map,
RG = 0 is a legal value), and an ASTC mip chain that is 80 % unmapped can be sampled at a level whose page decodes to the error
colour *only if the host's decoder reads it*. The frames say the sampled result in gameplay is neither magenta nor a black
silhouette, i.e. the draw contributes nothing visible. Which of "zero alpha", "discarded by an alpha test", "the level actually
sampled is the mapped one" it is, this run cannot say: `DM_VK_TEXBIND` skips UI draws by design and the sparse lines carry no draw
index.

#### The next single measurement (one row in `env.txt`, one launch)

`DM_VK_X_FLAT_VS=c0783a368c9e0aad:7` (`gfx_vk_exec_state.inc:94`, `gfx_vk_exec_pipelines.inc:248`, `shaders/flatdbg.frag`: mode
bits 1 solid magenta + 2 no depth test + 4 no blending = 7). It replaces the fragment shader of every draw of the cast's vertex
shader with solid magenta for the pipelines made after it is set. In the level:

- **magenta silhouettes appear where the characters should be** -> the draw is issued *and reaches the picture*; the only fault
  left is the textures' content, and the `NVN_TEXTURE_FLAGS_SPARSE` upload plan of the 11th round is the fix to confirm.
- **still nothing appears** -> the draw covers no pixel (a degenerate vertex count or a zero/NaN transform), which no probe so far
  has measured - the fault moves from "content" to "the geometry the guest hands over", and the fix is a different one.

That one row splits the two remaining causes and needs no other probe. Keep the rest of `env.txt` as it is (`DM_VK_SHOT=700,2200` is
enough to re-measure the loading page and the bar), and `DM_AUDREN_DUMP` stays out so the two dumps survive.

## Upstream search
- 2026-11-26 18:5x no new upstream search this round, and none was needed: this round produced no new root cause. It confirmed
  the class the 15:48 entry already recorded (SPARSE-flagged block-compressed textures excluded from every content path) with counters
  - 126 serials bound, 3 uploaded - and the earlier 16:3x search (`tools/upstream_pr.py`: GitHub reachable, no matching PR) stands.
  The phone's own cases were searched again for both halves of this round (`kb_search.py --local "magenta"`, `--local
  "sparse texture never uploaded"`, `--docs --symptom garble "sparse texture never uploaded"`): nothing but this title; the two
  document sections that came back are the zero-copy and texture-alias rows, neither of which is this case's mechanism.
- 2026-11-26 17:2x no new upstream search this round: the round produced no new root cause, only the probe configuration and two
  code-level corrections, so the 16:3x result (`tools/upstream_pr.py`: GitHub reachable, no matching PR; the two mechanisms of this
  case - SPARSE-flagged block-compressed content and the vertex-attribute fallback - are already in this fork's tree) stands
  unchanged. The phone's own cases were searched again for this round's two blind spots (`kb_search.py --local "status bar HUD"`,
  `"black"`): nothing but this title.
- 2026-11-26 16:3x searched GitHub through `tools/upstream_pr.py` (queries: `missing models vertex attribute fallback`,
  `sparse texture unmapped mosaic loading screen`, `audio resample 32000 renderer voice quality`): GitHub was reachable. The first
  and the third returned `(nothing found)`; the second returned only `seedds/nxnative#1444` (closed, The Legend of Zelda: Ocarina of
  Time, Switch 2 - profile and host/renderer fixes for another game, none of this case's mechanisms). So this round has **no upstream PR
  to borrow**: the useful map is the port-failures knowledge base, and the rows that apply are already carried in the new entry - `#365`
  and `#451` (both **upstream only**, the switches are absent in this fork), `#103`, `#231`, `#237` (present), `#275` (winding),
  `#179` (masked clear), `#524` (the Mali zero-copy clean) and this fork's own `case-01007820196A6000-occlusion` (the faked
  `SAMPLES_PASSED` report).
- 2026-11-26 14:0x searched GitHub through `tools/upstream_pr.py --query "Minecraft Dungeons freeze Unreal virtual pool page table"`:
  the tool reached GitHub and returned `(nothing found)`. No PR or issue matches a guest thread going silent in Minecraft Dungeons on this
  host; the freeze therefore has no upstream fix to borrow until the `DM_WATCH_STALL` dump names the thread and its wait. (The magenta and
  audio searches of the earlier sessions stand - `#844` is the sequel's note only, `#76` is already in this fork.)
- 2026-11-26 searched the port-failures knowledge base (offline, `kb_search.py`): `--game "Minecraft Dungeons"`
  (nothing), `--docs "found no shaders Unreal pak version 11"`, `--docs --section "Where are this game's shaders?"`,
  `"same shader key control section differs conflict"` (nothing), `--symptom build --layer shader`. The nearest
  entries are `shirai91 #202` (sign-extend backward ADRP: raw shader discovery inside `main` - not this case) and
  `nx2androidX 587afe3c2138` / fork `zFitness/nx2androidX#103` (a **version-11** pak with the shaders inline in the
  cooked packages, read as `case/0100A3501946E000-ue-v11`) - also not this case: this card's paks are version 8 and
  its shaders are in the version-1 archive of `pakchunk0`, which the fork already reads.
  No case in the knowledge base covers "the split reported 0 shaders while the archives are readable".
- 2026-11-26 (2nd session) no upstream search was made: the diagnosis now rests on the split's own output, which is a
  tool-tree defect (a fatal duplicate key, an unenumerated RomFS reported as "no shaders"); the knowledge base has no
  case for it and the fork's own code is where the fix had to go. If the port re-run fails after the changes, search
  GitHub with `tools/upstream_pr.py` (keywords: `shader_sources empty`, `duplicate shader key`, `pak version 8`).
- 2026-11-26 (3rd session, the port re-run) no upstream search was needed: the port now runs end to end (build id: none -
  a CLI run writes no `builds/<uuid>` record; stages 1-8, exit 0), so there is nothing to look up. The two remaining
  unknowns (the game's first launch, the guessed provisional profile) are runtime-track ground with no fix proposal yet.
- 2026-11-26 13:3x (4th session, the freeze) searched this phone's own cases first -
  `kb_search.py --local "freeze hang"` and `--local "sparse virtual pool MapVirtual"`: **nothing local**, this is the
  first case on this phone with a frozen guest.
- 2026-11-26 13:3x searched the port-failures knowledge base (offline): `--docs "freeze hang no frame"` and
  `--docs "MapVirtual sparse virtual pool"` -> read `runtime-symptoms.md ## Frozen` and `device-findings.md ## Frozen and
  stalled`. The KB has no row for "the guest goes silent after the movie stops", but it **does** have the exact engine
  case: `#76` *"`[RED] virtual pool remap ... failed` | Unreal's sparse pools | a private memory alias is not possible on
  Android | host | keep the sparse pool's mappings in the page table"*. This fork already carries that mechanism as the
  profile row `small_vpool_sparse` - so per the KB's own rule ("a case whose fix is here means the problem is elsewhere")
  the fix is not missing, it is switched **off** for this game. Nearest other rows: `#425`/`#168`/`#486`, all listed in
  the entry above.
- 2026-11-26 13:35 searched GitHub with `tools/upstream_pr.py` - **it answered** (the network was reachable this time):
  - `shirai91/nx2android` **#425 (open)** *"Multiple Games Porting notes: Minecraft Dungeons I/II, Link's Awakening,
    Fire Emblem Engage, Dark Souls Remastered, Unicorn Overlord, 13 Sentinels, Disgaea 4/5 (Windows + Android, Turnip)"* -
    field notes from about ten ports, **Minecraft Dungeons among them**. This is the very issue `profile_guess.py:172`
    cites for *"With no heap, the SDK's initial 6 MiB SetHeapSize failed (issue #425)"*, so it is the player's first
    reading (queries: `MapVirtual non-contiguous sparse virtual pool`, `--game "Minecraft Dungeons"`).
  - `seedds/nxnative` **#1071 (open)** *"Game request: Minecraft Dungeons (01006C100EC08000), Unreal 4 paks are
    version 8"* - the port request for this exact card (UE4, NVN, SDK 7.7.0); its 8-stage survey matches what this case
    measured.
  - `seedds/nxnative` **#2278 (open)** *"Provisional Unreal profiles reserve a 64 GB guest block, which an iPhone
    refuses: FATAL reserve guest AS at launch"* - same family (a provisional Unreal profile's guessed sizes), different
    symptom (a launch death, not a freeze).
  - `shirai91/nx2android` **#76 (merged, `feat(profile): OCTOPATH TRAVELER boots on Android (#70)`)** - the fix for
    the Unreal sparse virtual pools, found with query `small_vpool_sparse Unreal virtual pool own range`. Merged, and
    this fork has it: the action is the profile row, not the code.
  Query `"Minecraft Dungeons heap SetHeapSize freeze address region"` found nothing - no upstream report of this exact
  freeze, which is consistent with nobody having launched this card before.

- 2026-11-26 16:5x this round did not run a new GitHub search (the 16:3x one above already covered the same three mechanisms and
  returned nothing that fits); it checked the knowledge base instead - `kb_search.py --local "sparse texture unmapped mosaic"` found
  **no case on this phone** whose symptom is the sparse-pool zero-content class, and
  `kb_search.py "sparse virtual pool texture never mapped"` returned `(nothing found)` in the distilled corpus. So there is no prior
  case to inherit from and no upstream fix to point the player at for these four symptoms.

- 2026-11-26 18:2x no new upstream search this round: the run produced no new root cause (the geometry branch of the fork is
  now *excluded*, the content branch is confirmed at the pipeline level), so the 16:3x result stands. The phone's own cases were
  searched again (`kb_search.py --local "status bar HUD black"`) and returned **no case** - nothing on this phone has solved a
  black-UI/never-written-atlas symptom yet.


## Upstream search (17th round, 2026-11-26 20:1x)
- 2026-11-26 20:0x searched the phone's own cases (`kb_search.py --local "audio muddy music"`): nothing - this is the only audio case on the phone, and the KB's distilled corpus has no row for "audren program mix band-limited" (`kb_search.py "audren submix effect muddy audio band"` -> nothing found), so there is no earlier case to start from.
- 2026-11-26 20:1x searched GitHub through `tools/upstream_pr.py` (reachable this time) with `--query "audren audio sample rate" --include-issues`: **no PR or issue matches this shape.** The four hits are unrelated (Wonder's Adreno correctness notes #2, two Ocarina of Time sound reports #1501/#2824 - "no sound in parts of the opening", i.e. missing audio, not band-limited audio - and Pikmin 4's null-deref crash #3166). The one adjacent item, seedds/nxnative **#2981 (closed) "audren: Animal Crossing New Horizons villager speech crackles"**, is the *other* audren class the fork already documents (block-repeat crackle, measured and ruled out here in the 14th round: corr(block, block-1) = -0.02, the block rate exactly 200/s).
- Follow-up queries `"hwopus opus decoder sample rate"`, `"audren mix buffer submix effect"`, `"audio muffled low pass"` each came back **nothing found**. Conclusion: there is no upstream fix to take - this round's armed measurement is the only way to localise the band limit, and any fix will be this case's own.
## Timeline
- 2026-11-26 20:1x (17th round, audio) rendering verified fixed and closed (the uncompressed class now has a content path, magenta 0 px, no new `[RED]`); the parked 19:06 audio entry merged into this file; the two probes it specified are in the build and armed (`hle_codec.c` decode rate - requested and produced, `hle_audren.c` mix buffers 0..3 + the guest parameter geometry) with `DM_CODEC_LOG`, `DM_AUDREN_MIX`, `DM_AUDREN_RAW`, `DM_AUDREN_DUMP`; rebuilt 204 sources 0 failed -> `f7043c82033f321b7cbd85942a700c3d`, 2,323,248 B (rollback `evidence/r17/libdmplay.so.good`); the player's new information folded in (narration at 45-70 s through renderer #1, music judged on the settings screen, the 8 kHz arithmetic) and one run designed with two windows: the narration and the settings-screen music. No behaviour change, no fix chosen - status: open, measurement armed.
- 2026-11-26 16:3x 10th session (diagnosis only): the player's report recorded as the player's report (gameplay reached; cast missing, bar
  black, loading screen striped/mosaic/ghosted, voice bad). No log survives, and the reason is now pinned to `porter/datapack.py:150`
  (every port deletes the pack folder; the 16:25 port took the 16:17 run's log.txt + log.prev.txt with it) - a log lands only when a
  launch follows the last port. The surviving audren file is a 163 s run with both renderers on the fixed host, consistent with the
  described run. Four causes written with their deciding switches; `env.txt` keeps the player's four rows and adds `DM_VK_LOG_SPARSE=1`,
  `DM_VK_TEXBIND=all`, `DM_VK_PIPE_LOG=1`, `DM_AUDREN_DUMP` (all capped). Entry at the end of `## Runtime problems` (status: open).
- 2026-11-26 15:4x mined the two probe runs (no launch cost). Magenta: the 52 material-texture bindings carry `flags 0x20` = SPARSE and
  live in the resident pool, and only two textures (both virtual-pool) were ever uploaded in 70 s - so that class has no content path
  (`cpu_content_tex` refuses SPARSE; `packaged_tex` wants a layout/virtual pool; `nvn_ft_written` wants `tex_dirty_upload`), and ASTC
  zeros are magenta. Freeze: presents stop (last frame 36.35 s / 62.29 s), the player leaves 1.3 s / 3.2 s later, and `crash.c`'s
  non-exiting dump can never fire because nothing calls `crash_watch_pregame_done()` - only the kill branch at `DM_WATCH_STALL` dumps.
  `env.txt`: `DM_WATCH_STALL` 10 -> 5, texbind removed, `DM_TOUCH_LOG=1` added. Entry written at the end of `## Runtime problems`
  (status: pending approval).
- 2026-11-26 14:0x STEP 0 read out of the 14:00 log: the new host ran (heap 2.00 GiB, the three `MapVirtual` reds gone, the sparse
  page-table line present) and all three symptoms are unchanged - so the heap and the sparse switch are out as causes. Freeze now at
  frame 1272/46.25 s, no thread state in the log, cause not pinned. The new entry (status: open) carries what is ruled out, what each
  symptom still shows, and three env-only launches; no code, no profile row touched.
- 2026-11-26 12:47 case opened (first case for this card); read both failing build logs and the split log
- 2026-11-26 12:49 the survey says "version 11 paks", the files say version 8 - measured the footer of all 46 paks
- 2026-11-26 12:51 found the only two shader archives (pakchunk0, stored, 15,596 version-1 records) and proved
  `shader_split.py`'s version-8 legacy path reads them (13,599 keys)
- 2026-11-26 12:53 ran the split standalone with the porter's arguments: 14,235 records, then a duplicate-key red -
  so the log's "add a reader" verdict is wrong; the plan is written (status: pending approval then; approved and executed the same day)
- 2026-11-26 13:0x the player confirmed the plan; copied the four originals to this case folder's `orig/`
- 2026-11-26 13:0x reproduced the old failure on demand (same command, original `shader_split.py`: exit 1 on key
  913b855c4d7219d1) - and found that the split's `note: no process pool` lines prove nothing about empty item lists
  (`ProcessPoolExecutor(...)` raises in its constructor), so H1/H2 needed the new diagnostics, not a re-read of the old log
- 2026-11-26 13:1x wrote the changes: split diagnostics + RomFS refusal + non-fatal conflicts (`shader_split.py`),
  `uepak.pak_versions`, the build log's real footer-version line (`pipeline.py`), the survey wording, the zero-shader
  message and the provisional-profile conflicts hand-off (`build_ipa_from_nsp.py`)
- 2026-11-26 13:1x verified at the split: exit 0, `shaders: 14903 (...); sources game 13599, global 1304`, `conflicts: 2`,
  package written (7 `.bin`); the four files `py_compile` clean
- 2026-11-26 13:2x handoff before the port re-run: the stage transition (4/8 -> 5/8), Vulkan shaders, host compile and the
  data pack are NOT verified; the case stays open with the exact command to run in the entry above
- 2026-11-26 13:12 checked the handoff: the four changed files in `$NX2A_REPO` are byte-identical to this case's `files/`
  and differ from `orig/` (`md5sum`), `py_compile` clean - nothing re-edited
- 2026-11-26 13:12 the app's own invocation needs `-k`: no `prod.keys` is configured on this phone (`config.json` absent),
  so the run used `/storage/emulated/0/STORM SWITCH/keys/prod.keys` (checked with `porter inspect` first)
- 2026-11-26 13:13 first full run: split green (14,903 shaders, `scan:`/`jobs:`/`records:`/`conflicts:` lines as
  predicted), `[6/8]` translated 15,027 of 15,027, `[7/8]` host compiled 204 sources / 0 failed (libdmplay.so 2258 KB),
  `[8/8]` wrote the data pack (42 files, 0.2 GB) and the runtime folder at 13:16
- 2026-11-26 13:20 second run (everything reused): `✓ [8/8] data pack (0:01): 42 files, 0.2 GB`, `done: ...`, exit 0 -
  the port is repeatable, not a one-off
- 2026-11-26 13:22 verified the products: `ports/MinecraftDungeons-data` (nx2a-data.json 42 files / 249,139,436 B,
  shaders.dmsv 82.2 MB, the 2 `dm_split_conflict` rows in the pack's profile), `runtimes/01006c100ec08000/libdmplay.so`
  + 4 hooks + build.json
- 2026-11-26 13:2x the case's code entry is set to fixed; the game has still never been launched, so the runtime track
  (first launch, black screen, crash) is where the next session starts
- 2026-11-26 13:31 case reopened on the runtime track (4th session): the concierge reports the game **hangs** while the
  app stays responsive. Two launches exist after all - `log.txt` 13:29 (169 KB) and `log.prev.txt` 13:27 (150 KB)
- 2026-11-26 13:32 `log_triage.py`: **no crash signature in either log**, 7 `[RED]` lines each, none of them at the stop.
  Located the stop by timestamp gap: 107.457 s -> 145.780 s (38.3 s) in `log.txt`, 102.819 s -> 168.777 s (66 s) in
  `log.prev.txt`; both end with `[hold] the game is held: the app is in the background`
- 2026-11-26 13:33 the freeze is a drawn picture, not a black screen: `presents shown 2999, no image 0, never drawn 0`,
  last frame 3122 with `GPU 35.9 ms`. Ruled out: black screen, GPU hang/device lost, alias-window exhaustion (46 GB of
  the 88.12 GB window still free, and the two runs stop at different marks 41.25 / 42.50 GB), an app-level freeze, a cheat
- 2026-11-26 13:34 the heap is **0 bytes**: the host's own boot line (log.txt:64) `heap 0x60d8000000` equals
  `guest AS + mem_reserve`; `mem_layout.py` agrees (`heap 0x1628000000 -> 0x1628000000`). Found why: `profile_guess.py`'s
  Unreal branch and the porter's `alias_headroom()` both grow `mem_alias` **and** `mem_reserve` by the same amount "so the
  heap stays as it is" - which preserved a heap that was already zero, twice (the survey's guess and the 24 GB headroom)
- 2026-11-26 13:35 the 3 `[RED] MapVirtual: non-contiguous mapping` lines are UE4 per-texture virtual pools (0x50000 /
  0xb0000 / 0x320000), first mapped at 7.760 s and re-mapped at 23.688 s - the OCTOPATH TRAVELER shape that `hle_nvn.c`
  documents by name. The switch that fixes it (`small_vpool_sparse`) exists in this fork and is **off**, because the
  provisional profile has no such row; upstream `#76` is the merged fix behind it
- 2026-11-26 13:35 measured the runway into the stop: the Vulkan pool drop cost jumps from ~10-38 ms/s (3-26 s) to
  495-503 ms/s (102-106 s), 60 pools/s churn, `0 in slab slots` - the frame loop then never finishes another frame
- 2026-11-26 13:36 closed the last lead: `graphics: ""` is **not** the cause - the game presented 3,000 drawn frames, so
  the app launched it on the right backend; the field is empty because the pack's `android.tsv` carries no `graphics` row
  (legal: `android_profile.py` treats empty as "not known"). Tidy-up only. Plan written into `## Runtime problems`,
  status pending approval - no code and no profile changed
- 2026-11-26 13:51 (5th session, the fix phase; the player confirmed the plan with "start") copied the originals to this case folder
  (`orig/nxnative/dm/games/profile_guess.py`, `orig/_profile/01006C100EC08000.game.tsv`) before touching anything
- 2026-11-26 13:51 found how a hand-made profile stays: `write_profile` keeps an existing `game.tsv` by design and
  `experimental_profile` reuses it, while `profile-mem/` is deleted and rebuilt from it on every run - so the edit belongs in the
  reused `work/.../profile/01006C100EC08000/game.tsv`, and `alias_headroom()` (24 GB in, 24 GB out on both rows) keeps the heap I set
- 2026-11-26 13:51 edited the profile: `mem_reserve 0x1028000000 -> 0x10a8000000`, new row `small_vpool_sparse on` with its reasons;
  edited `profile_guess.py`: the Unreal branch grows the block to a 2 GiB heap floor instead of preserving a 0-byte one
- 2026-11-26 13:51 checked the arithmetic before porting: `mem_layout.py` on the edited profile prints heap 0x1028000000 ->
  0x10a8000000 (2.00 GiB), and `alias_headroom(..., 24)` on a copy returns mem_alias 0x1008000000 -> 0x1608000000 - i.e. the port would
  compile exactly the approved block 0x16a8000000
- 2026-11-26 13:52 re-ported: all 8 stages, exit 0 (14,903 / 15,027 of 15,027 / 204 sources 0 failed / 42 files, 0.2 GB); stdout kept
  outside the work folder as `agent/workspace/tmp/port_heap_sparse_1352.log`
- 2026-11-26 13:54 verified end to end: compiled profile and pack profile both `mem_reserve 0x16a8000000` (heap 2.00 GiB), the generated
  `game_profile.h` carries `DM_GAME_MEM_RESERVE 0x16a8000000` + `DM_GAME_SMALL_VPOOL_SPARSE 1`, `build.json` `profile_h` changed, and the
  runtime's `libdmplay.so` is the freshly built one (md5 d8c7f256…)
- 2026-11-26 13:5x wrote the entry, set it to fixed (code/profile), left the freeze and the magenta open - a launch is the only thing that
  can close them; the audio fix untouched
- 2026-11-26 15:2x magenta round, diagnosis only: checked the four PPMs (`shot.py stats`) - all 100 % black, and `log.txt:144`
  shows they are presents 1 to 4, i.e. boot/movie frames, so the frames on disk do not contain the symptom; found the whole log
  holds only two uploaded textures (serial 85 BC5 `0x4b`, serial 86 ASTC 6x6 `0x7d`, uploaded twice, `log.txt:1063/1064`,
  `1159/1160`); found the log's one texture-shaped anomaly (packaged `write-protection faults` 0 -> 32 between 22.407 s and
  32.937 s with `re-uploads on pool content change 0`); found the ASTC table maps NVN `0x7d` to the sRGB 6x6 format
  (`gfx_vk_tex.c:104`); checked that `shot.py arm` needs `--ctl /data/user/0/com.nx.android/files/ctl-01006C100EC08000.txt`
  (its default path has no ctl file here) and that `env` lines in that file work at run time; wrote the entry at the end of
  `## Runtime: magenta and audio` (plan B: classes, one-row probe, cost per class) and left it
  open.

- 2026-11-26 16:53 11th session, recording only (the player asked for no fix): read the probed run against the probes' own
  output and wrote the entry in `## Runtime problems`. The cast's two material textures (serials 88/89 in pool
  `0x5cc00de368/4488`) are the only textures this build ever uploads and 80 %/50 % of their storage is never mapped, while the
  run's skip counters are 0/0/0 and 213 pipelines are built - so "zero-content material" is the cause the evidence carries and
  "vertices collapsed by the zero-attribute fallback" is left to `DM_VK_VATTR_LOG`; the black bar and the loading-screen mosaic
  have no probe that can see them (`DM_VK_TEXBIND=all` skips UI/post-process draws at `gfx_vk_exec_draws.inc:115-124`); the voice is
  ruled out on the host side by the dump (peak 6352, 0 clipped, 58.8 % of blocks the guest's own silence - the first 20.3 s run ends
  at 23.55 s, when the movie renderer #0 closes - 0 zero-filled blocks, 0 underruns, 0.09 ms of a 5 ms budget) and is left to a raw
  32 kHz dump; the freeze did not recur (71.8 s, 1,800 presents, no stall line, and `DM_WATCH_STALL=5` is above this title's 1.3-3.2 s
  stalls). Note for whoever compares runs: this one had a warm `vk_pipeline_cache.bin` (211 prewarmed pipelines), the 16:48 run was
  cold (0 prewarmed, 617 `no pipeline` skips at present 1800).

- 2026-11-26 17:25 12th session, configuration only: `env.txt` now carries `DM_VK_VATTR_LOG=c0783a368c9e0aad`,
  `DM_VK_SHOT=700,1000,1300,1600,1900,2200` and `DM_VK_TRACE_PASS=-2` + `DM_VK_LIST_AT=1300#2`, and `DM_AUDREN_DUMP` was removed so
  the two audren dumps survive. **No run**: `am`/`cmd activity start-activity` are refused from this uid
  (`SecurityException: package=com.android.shell does not belong to uid=10320`), so the launch is the player's step. Two corrections:
  `DM_WATCH_STALL=1` is withdrawn (with =1 the non-fatal 1-5 s thread dump at `crash.c:55-57` has an empty window and every 1 s gap
  kills the app), and both cast shaders (`5d47d7b6dc39c2ed`, attrs 1 binds 1; `c0783a368c9e0aad`, attrs 6 binds 4) bind serials
  88/89, whose only upload lands at 23.553 s - the first frame of the loaded level, not a proven character material.

- 2026-11-26 18:20 12th session, recording only: the run is on disk (172.3 s, 4,800 presents, skips 0/0/0) and every probe
  answered. `vattr` at 29.433 s gives six valid formats (0x22 RGB32F stride 12, 0x26, 0x26, 0x27, 0x25, 0x11 RG16F) on four
  non-null buffers - the vertex collapse is ruled out; the cast pipeline `c0783a368c9e0aad` draws at draw 0 and 307 of the G-buffer
  pass (51.778 s) and binds serials 87/88 (`c0783a368c9e0aad/b790e82056a0fa05`, 29.454 s), whose 0x10000/0x20000 and
  0x40000/0x50000 bytes are still never mapped, asked for twice; the UI/status-bar pass is **pass 33** (1920x1080, format 37 =
  the window, 5 draws, vs 1c053fe64386ad27, reads 90000/120000/1d0000; 0x90000 = a 64x64 format-0x9c SPARSE atlas serial 5507);
  the six frames are 1920x1080 (not 1280x720): 700 = 99.57 % flat rgb(255,0,255) with no periodicity at any lag 2..40, 1300 and
  1600 = zero pure-black pixels, 1900 = 99.97 % black, 2200 = a pure-black bar 1045x86 at (437,994)-(1482,1080). The freeze did
  not recur; `DM_TOUCH_LOG` printed nothing; cache warm (212 pipelines). Next single measurement: `DM_VK_X_FLAT_VS=c0783a368c9e0aad:7`.

- 2026-11-26 18:05 13th session, audio track: the host audio path was read end to end against the run the player launched and
  **no defect is provable**: the game's sink is stereo (`log.txt:630` DeviceSink inputs 2, 0 1, 32 kHz, 160) so the 6->2 downmix
  and its centre weighting are never executed; the 32->48 kHz tap set (`up_3_2`) measures flat to 10 kHz (-0.9 dB at 12 kHz) so
  it cannot darken the voice; the block rate is exactly 200/s (12000 blocks between 3.249 s and 63.396 s) so no block is
  repeated; `dm_pcmout_open(2)` plays 48 kHz and `pull()` gains only after a SetAudioOutVolume the log does not show. One
  bounded switch was added and ported: `DM_AUDREN_RAW` (pre-downmix, pre-clamp, pre-resample sink blocks, 4 MiB cap per
  renderer), `libdmplay.so` md5 `8a6045fcc70cdc3ad477c1ae20c59cb5`, port exit 0, 204 sources 0 failed. `env.txt` restored with
  all 12 probe rows plus `DM_VK_X_FLAT_VS=c0783a368c9e0aad:7`, `DM_AUDREN_RAW=.../ab32.pcm`, `DM_AUDREN_DUMP=.../ab48.pcm`.
  The port wiped the old `audren.pcm` pair, the six `frame_*.ppm` shots and the pipeline cache (numbers preserved in this file
  and `evidence/entry12.md`). Next: one 30 s dialogue scene, then the A/B of `ab32.pcm.1` against `ab48.pcm.1`.

- 2026-11-26 18:0x 13th session, audio track, cap correction before the player's launch: the 4 MiB cap was 32.8 s of sink blocks
  (128 KB/s) and renderer #1 opens at 3.3 s with its first ~20 s silent, so the dump would have held ~12 s of mix and closed
  before the dialogue scene - `RAW_MAX` became `DM_AUDREN_RAW_MAX` (default 32 MiB = 256 s, refused above 64 MiB), the first line
  now names the effective cap. One re-port, exit 0 (204 sources 0 failed), `libdmplay.so` md5 `c5aced82…` 2,317,352 B; `env.txt`
  written back from `evidence/env.txt.pre-rawmax-1803` with 22 `DM_*` rows incl. the new `DM_AUDREN_RAW_MAX=33554432`.
- 2026-11-26 19:2x 14th session, the magenta fix executed: `gfx_vk_tex.c:579-582` (SPARSE into the profile-gated group, 3-line
  comment naming this game) and `tex_cpu_uncached\ton` in all three `game.tsv` copies; `rebuild-runtime … --allow-profile-drift` exit 0,
  204 sources 0 failed, new `libdmplay.so` md5 `d68c1a244df719d33cbf997e057f648a` 2,317,400 B at 19:24:13 (old `c5aced82…` 2,317,352 B
  at 18:04), `build.json` `profile_h` `12285299…`; header from the pack's profile shows `DM_GAME_TEX_CPU_UNCACHED 1`; `env.txt`
  untouched (9,299 B, 18:45) and already armed with the diagnostic rows, the flat-colour probe and the audio raw dumps left off. No
  launch: the player's. Backups in `evidence/r14/`, before-copies in `orig/`, the changed files in `files/`.
- 2026-11-26 19:3x the run ON the round-14 build is on disk (PACK/log.txt, 660,023 B, 19:33; the old build is
  PACK/log.prev.txt, 18:21) and it verifies the magenta fix: 60 upload lines / 50 serials against 7 / 3, the three
  flags-0x20 classes now upload, `the CPU filled it before its first use` goes 0 -> 8+ lines, and the level frames
  measure 0 exact magenta px at 1000/1300/1600/2200 (family 0 / 0 / 2 px / 48 px). No new `[RED]`, no crash, no
  device loss. The player's eye agrees: "the magenta rendering problem is gone".
- 2026-11-26 19:5x 15th round, diagnosis of what is still missing (cast, HP fill, potion icon, barrier, platform,
  particles, black arrows): 125 of the 135 sampled bound serials are still never uploaded, and the classes that are
  sampled as real images are all **uncompressed** (`BGRA8`, `BGRA8_SRGB`, `RGB10A2`, `RGBA16F`, flags 0x8/0x20). All
  three content paths are closed for that class (gfx_vk_tex.c:582 still excludes COMPRESSIBLE when the format is not
  block-compressed, :590 needs the `nvn_cpu_tex2d_first_use` row, hle_nvn.c:362 excludes COMPRESSIBLE from the
  dirty-page list). The cast's own pixel shader samples three 1x1 `BGRA8` flags-0x8 constants (serials 55/57/59) and
  two 1536x864 screen buffers of the same class. Plan written, nothing changed, no launch, no port. Audio: the player
  reports the voice **still muddy** on the fixed build; the audio track is untouched (see `evidence/audio14.md`,
  parked) and no dump rows were armed for this run.
- 2026-11-26 19:5x 16th round, the plan EXECUTED on the player's confirmation: `gfx_vk_tex.c:586` loses the
  `&& f->compressed` split, lines 582-585 gain the comment that names this game's uncompressed class, the profile's
  `android.tsv` gains `env DM_NVN_CPU_TEX2D_FIRST_USE=1` (the durable copy the porter reads first) and `env.txt:10` the
  live one; `rebuild-runtime --allow-profile-drift` exit 0, `compiled 204 sources, 0 failed`, new `libdmplay.so` md5
  `7759cc72d191730c4e6533fa9bbd7f57` 2,317,368 B (was `d68c1a24…` 2,317,400 B); the previous runtime was saved to
  `evidence/r16/libdmplay.so.good` before the rebuild; `env.txt`'s probe rows re-checked and kept, the flat-VS row and
  the three `DM_AUDREN_*` rows still off. No launch. Next: the player's run, whose upload set must show uncompressed
  serials for the first time.

## Case index row
```json
{"number": "case-01006C100EC08000-dungeons-freeze", "title": "fix(profile): the guest freezes after the movie because its heap is 0 bytes and the UE4 sparse pools are off", "symptom": "freeze", "game": "Minecraft Dungeons", "ids": "01006C100EC08000", "files": ["nxnative/dm/games/profile_guess.py"], "summary": "The ported UE4 game presents ~3,100 drawn frames, stops ~0.5 s after its loading movie and the guest goes silent with no crash; the provisional profile gave it a 0-byte guest heap (mem_reserve == node + alias + stack, preserved by profile_guess's Unreal branch and by the porter's alias_headroom, which grow mem_alias and mem_reserve together) and left small_vpool_sparse off, so its per-texture virtual pools were refused as non-contiguous (the Octopath Traveler shape, upstream #76); the applied fix (2026-11-26, ported green and compiled into the host as DM_GAME_MEM_RESERVE 0x16a8000000 + DM_GAME_SMALL_VPOOL_SPARSE 1) is mem_reserve 0x1028000000 -> 0x10a8000000, a 2.00 GiB heap after the 24 GB headroom, plus the row small_vpool_sparse on in the reused provisional profile that write_profile keeps by design, plus a 2 GiB heap floor in profile_guess.py so a re-survey cannot produce a 0-byte heap again; the same two rows are the magenta fix and await one launch."}
```

(this card's earlier row, the shader-split case:)
```json
{"number": "case-01006C100EC08000-dungeons-split-zero", "title": "fix(shader): the split reports 0 shaders for a version-8 Unreal pak it can read", "symptom": "build", "game": "Minecraft Dungeons", "ids": "01006C100EC08000", "files": ["nxnative/dm/gfx/tools/shader_split.py", "nxnative/dm/gfx/tools/uepak.py", "nxnative/scripts/build_ipa_from_nsp.py", "porter/pipeline.py"], "summary": "The port stopped at the shader split with 'found no shaders ... add a reader' (and, once the reader fired, on a duplicate content key); this UE4.22 card keeps 14,906 shaders in the stored version-1 archive of pakchunk0-Switch.pak (pak footer version 8), which the split's legacy path already reads - the split now prints the file/pak-footer/job/record counts its verdict rests on, refuses a RomFS it cannot enumerate, and records a duplicate content key (keeping the first) as a dm_split_conflict row in shader_map.tsv.conflicts.tsv instead of stopping; the port then ran all 8 stages, exit 0, with 14,903 shaders split and 15,027 translated, and wrote the data pack (42 files, 0.2 GB) and the runtime (libdmplay.so)."}
```

(this round, the audio track:)
```json
{"number": "case-01006C100EC08000-dungeons-voice-raw", "title": "fix(audio): dump the sink's blocks before the host's clamp and 32->48 kHz resample to tell the guest's muddy voice from the host's", "symptom": "audio", "game": "Minecraft Dungeons", "ids": "01006C100EC08000", "files": ["nxnative/dm/host/hle_audren.c"], "summary": "Dialogue sounds muddy while attack/pickup SFX are clean; the host audio path was ruled out with numbers (the DeviceSink is stereo so the 6->2 downmix with the centre weighting never runs, the 16-tap Blackman 3/2 resampler measures flat to 10 kHz and -0.9 dB at 12 kHz, the block rate is exactly 200/s so no block repeats, the output is 48 kHz stereo with volume 1.0), so the round adds DM_AUDREN_RAW - the sink's input blocks before downmix, int16 clamp and resample, cap now tunable via DM_AUDREN_RAW_MAX (default 32 MiB = 256 s, refused above 64 MiB; the first cut's hardcoded 4 MiB was 32.8 s and closed before the dialogue scene), renderer #1 to <file>.1 at 32 kHz - ported green (libdmplay.so c5aced82..., 204 sources 0 failed) and awaiting one 30 s dialogue scene whose ab32.pcm.1 is A/B'd against ab48.pcm.1."}
```

(17th round, the build that carries the audio probes:)
```json
{"number": "case-01006C100EC08000-dungeons-mixwide", "title": "fix(audio): the mixer's own program mix is band-limited at ~3.5 kHz - measure the submix/effect stage and the decoder's produced rate before choosing a fix", "symptom": "audio", "game": "Minecraft Dungeons", "ids": "01006C100EC08000", "files": ["nxnative/dm/host/hle_audren.c", "nxnative/dm/host/hle_codec.c", "nxnative/dm/settings.tsv"], "summary": "The intro narration (45-70 s after Run, played by renderer #1, the 32 kHz 64-voice mixer: renderer #0, the 48 kHz movie path, closes at 23.543 s) and the music heard on the settings screen both sound muddy, while in-level SFX are clean; the sink's input blocks are empty from 3.5 to 11.75 kHz in the narration window, and a 32 kHz mixer's 16 kHz Nyquist cannot produce that wall, so the band limit sits upstream of the sink - the decoded stream, a submix, or an effect - which no earlier dump could see; the 17th round therefore adds log-only, env-gated probes (DM_CODEC_LOG: per decoder open the guest's requested rate plus the produced rate measured over wall time at the 100th decode and at Finalize; DM_AUDREN_MIX: the renderer's own mix buffers 0..3 as int32 at the same sink block, with a geometry line printing the guest's parameter - rate, samples/frame, submixes, effects - and the blocks/s) and one run whose two windows are the narration and the settings-screen music; a mix produced at 8 kHz and declared 32 kHz would give exactly this edge, and the produced-rate line plus the mix-buffer spectra separate the decode, the submix/effect chain and the game's own data."}
```
## Red lines
- Never delete or overwrite the player's data packs or game profiles.
- Game files and keys never go into the case file.
- No code changes without the player's confirmation: the diagnosis phase only writes the plan.
- If a case run for this game is already going, do not start another (say so to the main session).

## Runtime symptoms, recorded by the concierge 2026-11-26 (not yet diagnosed)
The game launches and runs on the device. Player-reported symptoms, in their own words:
- many surfaces render **magenta** (品红) - the usual "unbound/missing resource" colour
- **no BGM / background music**
- the game **hangs** (freezes) while the app itself stays responsive
Two diagnosis runs on these were interrupted before writing anything (first: magenta; second: magenta + audio), so
no finding is inherited from them. At the time of writing two agents work this case: one on the hang, one on
magenta + audio. Evidence from the first launches: `/data/user/0/com.nx.android/files/ports/MinecraftDungeons-data/log.txt`
(13:29) and `log.prev.txt` (13:27) - both runs of 2026-11-26.
**The hang is diagnosed 2026-11-26 13:36** - see the plan in `## Runtime problems` above, **executed 2026-11-26 13:52** (profile rows
compiled into the host, port green; the launch is the player's next step). The magenta's single fix is the same profile row and is in
the same build; both stay open until a launch shows them gone. The missing BGM is still with the other agent and not approved.

## Handoff 2026-11-26 - the player closes this session and continues in a new one
Read this block first; everything above it is history that still holds.

- **Build case: fixed and verified.** Four generic tool-tree changes are in place (originals in `orig/`, copies in
  `files/`, list in `fix.md`); the port ran all 8 stages, exit 0, 14,903 shaders split, 15,027 translated, host
  204 sources 0 failed; data pack `/data/user/0/com.nx.android/files/ports/MinecraftDungeons-data` and runtime
  `$NX2A_HOME/runtimes/01006c100ec08000/` exist. The app's `library.json` lists the game as ported (2 of 2).
- **Runtime: the game runs** (3,100 drawn frames, movie at 40 fps) and then the guest goes silent with no crash.
  The hang's plan is written under `## Runtime problems` and is **pending the player's approval** - three cheap
  steps: `mem_reserve 0x1628000000 -> 0x16a8000000` and `small_vpool_sparse on` in the provisional profile
  `work/01006C100EC08000_build/profile/01006C100EC08000/game.tsv`, then re-port and relaunch. Nothing has been
  changed for it yet.
- **Magenta + no BGM: diagnosed, both plans pending the player's approval** (details in `## Runtime: magenta and
  audio`). Magenta = the ~32 small NVN virtual pools aliasing one physical pool with `small_vpool_sparse` absent,
  so storage outside the mapped run stays zeros and zeros in a block-compressed format decode to magenta; fix is
  the same profile row as the hang's step 2, so one re-port verifies both. No BGM = the game opens two audio
  renderers and the host drives one (`hle_audren.c:192`, the real 32 kHz/64-voice mixer refused at 3.344 s while
  the movie path renderer #0 at 48 kHz works); fix is a renderer table instead of `g_open`/`g_handle[0..1]`/
  `g_render_tt` - host code, and the known-good approach is written in `references/device-findings.md`, which is
  NOT in this checkout. Two earlier agents on these symptoms were interrupted with no finding. Ground already covered and safe to skip: case file, `env.txt`, `nx2a-data.json`, log greps for
  texture/format/sampler/binding and for audio (`aud|audren|AudioOut|mixer|music|BGM`), `port-failures` skill
  (`kb_search.py --docs "magenta"`, `"missing texture"`, `references/runtime-symptoms.md` lines ~1-260), and these
  source regions: `nxnative/dm/gfx/nvn/hle_nvn.c` ~380-430, `.../nvn/nvn_tex.c` ~40-110,
  `nxnative/dm/android/gfx_vk_tex.c` ~700-1000, `nxnative/dm/host/hle_audren.c` ~100-300.
- **Try the hang's step 2 first**: `small_vpool_sparse on` is a plausible cause of the magenta too (unmapped
  texture storage draws magenta), so it may settle two symptoms at once.
- Evidence for both tracks: `/data/user/0/com.nx.android/files/ports/MinecraftDungeons-data/log.txt` (13:29) and
  `log.prev.txt` (13:27), both runs of 2026-11-26. Note the pipeline deletes `work/<title>_build/tmp/` when a port
  finishes, so capture run output outside the work folder.
- Upstream: `shirai91/nxandroid#425` (open) field notes, Minecraft Dungeons among them; `#76` (merged) is the
  sparse-pool fix this fork already has; `seedds/nxnative#1071` is this card's port request.

_Restored 2026-11-26 16:4x from `01006C100EC08000-gamespec.zip` (exported 13:58): an editing mishap in this session's
case write dropped these four sections, and this is their 13:58 text._

## Runtime: magenta and audio

Scope: diagnosis of the two reported runtime symptoms only - many surfaces magenta, no background music. The
hang is another agent's case (`## Runtime problems`) and is deliberately not diagnosed here. No code was changed
in this session.

### 2026-11-26 Many surfaces render magenta (status: open - the prescribed fix ran and did not remove it)

**Disproved 2026-11-26 14:00:** the single proposed fix (`small_vpool_sparse on`) was executed and compiled into the host, the three
`[RED] MapVirtual: non-contiguous mapping` lines and the 31 aliased `points at physical pool` lines are gone from the log, and the magenta
is unchanged. The mechanism below ("refused mapping leaves the texels at zeros") therefore does not describe this title's magenta - and a
second reason says the same thing independently: `texture uploads 0` means the sparse *page-table read* path (`pkg_upload`) never runs
for this game's textures, so their content comes from GPU copies into the Vulkan image, a path the mapping mode does not touch at all.
The surfaces have to be identified before the next theory - see the 2026-11-26 15:2x entry at the end of this section
(plan B), which replaces that pointer.**


Symptom: after the intro movie, on the menu/gameplay picture, many surfaces come out magenta (the
unbound/undecodable-resource colour) while the rest of the scene draws.

Cause (primary, structurally pinned; the last step - that the magenta surfaces ARE these textures - needs one
probe): the game streams its textures through ~32 small NVN virtual pools that all alias one physical pool, and
the profile in use does not turn on `small_vpool_sparse`, so the host emulates each of those pools with a single
aliased base and refuses any second, non-contiguous mapping. Textures whose storage sits outside the mapped run
then read memory that never received their texels (for 7 of the pools the computed base is *negative*, i.e. before
the physical pool), stay images of zeros, and zeros in a block-compressed format decode to the decoder's error
colour - magenta.

Evidence:
- 31 lines `virtual pool 0x... (0x20000 .. 0x2b0000 bytes) points at physical pool 0x4d00050a60 + <poff-voff>`
  (log.txt 2.905 s onward). 7 of them compute a negative base, e.g. `+0xffffffffffff0000`,
  `+0xffffffffffdd0000`, `+0xfffffffffffc0000` - the pool's storage address lands before the physical pool.
- log.txt:1145, 1146, 1148 (23.688-23.693 s, i.e. right after the movie stops at 23.166 s and the window is
  re-initialised at 1920x1080 at 23.447 s):
  `[RED] MapVirtual: non-contiguous mapping (true sparse) not implemented: virtual pool 0x4cc053ea28 already maps
  to 0x54850c0000, this request wants 0x5485270000` (and `0x4cc053e368 -> wants 0x54852b0000`,
  `0x4cc04e7248 (0x320000 bytes) already maps 0x5484dd0000 -> wants 0x5514400000`). The same three are in
  log.prev.txt at 1111-1113, so it is deterministic.
- The profile is a provisional guess (`profile/01006C100EC08000/game.tsv`, survey + `profile_guess.py`, "not
  checked by hand") and carries no `small_vpool_sparse` row; the host default is off
  (`games/game.py:167` validates it, `:201` emits `DM_GAME_SMALL_VPOOL_SPARSE`; `hle_nvn.c:2282`
  `if (o->size <= DM_GAME_APP_POOL && !DM_GAME_SMALL_VPOOL_SPARSE) return NULL;`).
- The backend excludes such textures from the CPU first-use upload on purpose - `gfx_vk_tex.c`
  `cpu_content_tex` returns 0 for `NVN_MEMORY_POOL_FLAGS_VIRTUAL` pools and for `NVN_TEXTURE_FLAGS_SPARSE` - so
  they stay zeros. The host's own comments name the magenta: `hle_nvn.c:398` "They stayed GPU-only textures with
  content 0, which ASTC decodes as the error colour, and the cave came out magenta"; `nvn_tex.c:69` "decodes as
  its error colour (magenta clothes)".
- The Android path for exactly this case exists and is unreachable while the switch is off: `gfx_vk_tex.c:301-305`
  (a texture of a sparse pool is read through the pool's page table, `nvn_sparse_copy`, and re-uploaded when a
  mapping in its range changes), `gfx_vk.h:88-91`.

Ruled out (so the next session does not repeat it):
- A missing texture format or a refused binding: only 7 `[RED]` lines exist in the whole log (ssl service, window
  format, silent sink, second renderer, the three MapVirtual refusals). No `texture format %#x has no Vulkan
  counterpart`, no `deswizzle refused`, no `packaged texture format ... has no block size`, no
  `view format ... of a format-listed image`. Render targets do map ("format-listed": 0x25, 44, 37, 97), so
  `vk_fmt` is not failing.
- log.txt:154 `[RED] [vk] the surface offers no format 0 for the window texture: its picture is lighter` is
  brightness, not magenta.
- "The textures were never uploaded": the zero is expected and is not the fault. `texture uploads 0 first + 0
  re-uploads` appears on all 200 `[longframe]` lines and at 22.408 s because this game fills textures with GPU
  copies (`CommandBufferCopyBufferToTexture` 48 calls in init, 9 a frame at frame 3) and the packaged path is
  only the fallback; the counter counts packaged uploads alone. (Earlier agents' note, corrected here.)
- An unbound descriptor slot: the fork's dummies read zeros, not magenta (`gfx_vk_tex.c:943`, "dummies: what an
  unbound slot reads (zeros)").

Proposed fix (plan; nothing changed yet): add `small_vpool_sparse on` to the provisional profile's `game.tsv` and
re-port. The same step is already step 2 of the hang's plan, so one re-port settles both. **Executed 2026-11-26 13:52**: the row is now in the
profile and in the compiled host (`DM_GAME_SMALL_VPOOL_SPARSE 1`); the launch is the last step and the player's. Log confirmation:
`[nvn] virtual pool 0x...: sparse, own address range` lines, no `MapVirtual ... true sparse` `[RED]`, and with
`DM_VK_LOG_SPARSE=1` the `sparse upload: ... %#llx bytes not mapped` lines saying how much of each texture was
still unmapped. If the magenta is gone, the cause was this.

What still decides it (in order, if the fix does not clear it):
1. `DM_VK_LOG_UPLOADS=1` plus `DM_NVN_TEXINFO=<w>x<h>` for the magenta surface's size: the NVN format and the
   pool/offset of every texture that size (`hle_nvn.c:504-510` logs `TEXINFO init ser=... mem=.. pool=..(mem ..)
   off=.. format=..`). Two answers at once: are the magenta surfaces' textures in the aliased pools, and are they
   block-compressed (the zeros-then-magenta story needs BC/ASTC).
2. If they are uncompressed textures that the CPU filled: `DM_NVN_CPU_TEX2D_FIRST_USE=1` as a profile `env` row,
   with `DM_VK_LOG_UPLOADS=1` - the first-use upload list must then name them (known shape: device-findings.md,
   "The main menu is laid out but no label carries its text").
3. Only if 1-2 leave it magenta: the channel-order family (port-failures `runtime-symptoms.md` row "The wrong
   colours: red and blue swapped, cyan, magenta", `#87` RGB565 packed order, `#89` view swizzle) - probes
   `DM_VK_TEXBIND` per slot and `DM_VK_PIPE_LOG=1`.

### 2026-11-26 15:2x the magenta round, scoped: what the frames and the upload lines really show, and the one probe that names the class (status: open)

Scope, as the player sharpened it: the magenta sits on the **start-menu scene's** textures (the 3D scene behind the
menu); the menu icons and the text render correctly; and the game **freezes at that menu right after the loading movie**,
so no gameplay frame has ever been drawn on this port. That fixes the question the last entry left open: the class is
not the UI atlas (it works) and it is not the whole pipeline (a red/blue swap or a globally wrong format would take the
UI with it) - it is a class of *scene material* textures.

**(a) What the evidence on disk shows**

- **The four PPMs are boot frames, not the menu.** `log.txt:144` `[vk] frame shots: presents 1 to 4` (2.039 s) and
  `shot.py stats` on all four: mean 0.0/0.0/0.0, 100 % black, 0 % white - they are the logo/movie frames. They cannot
  say which surfaces are magenta. **And nothing in `env.txt` has to change to catch the menu:** `DM_VK_SHOTS` is
  consumed once - `shot_wanted()` (`gfx_vk_present.c:1089`) arms `until = present + N` and then sets it to `"0"` - so
  the `DM_VK_SHOTS=4` row spends itself at boot and a later capture is armed through the control file.
- **The whole 1590-line log has exactly two uploaded textures, each uploaded twice:** `log.txt:1063/1064`
  (23.582/23.584 s) and `1159/1160` (30.579 s, the same serials and pools, logged `(again)`):
  `serial 85 256x256 nvn format 0x4b (vk 141) levels 9 size 131072 mem 0x72290a5000` (BC5) and
  `serial 86 512x512 nvn format 0x7d (vk 165) levels 10 size 327680 mem 0x71781f6000` (ASTC 6x6), both
  `flags 0x20`, `tileH*100+pkg_block_h 300`. Nothing else is uploaded during 70 s of drawing. The menu scene draws
  hard (918 378 draws and 74 596 passes by present 2400, `log.txt:1551`), so **every other scene texture reaches the
  GPU by another path** (GPU copies from guest memory), and `texture uploads 0 first + 0 re-uploads` on all
  `[longframe]` lines says the same from the other side.
- **The one texture-shaped anomaly in the log:** the `[nvn] packaged textures:` counter goes from
  `write-protection faults 0` at 22.407 s (`log.txt:1034`) to **32** at 32.937 s (`log.txt:1177`) - i.e. between the
  movie and the menu scene the game wrote into 32 pages that were protected after the host had uploaded / mapped
  their content - while `re-uploads on pool content change` stays 0 and `pages unprotected before host writes` stays
  0. Writes landed and no re-upload followed.
- Only 4 `[RED]` lines in the run (ssl service, window format, silent sink, second audio renderer): no texture-format
  or binding refusal anywhere.
- ~~A second, independent defect...: NVN `0x7d` maps to `VK_FORMAT_ASTC_6x6_SRGB_BLOCK`~~ - **CORRECTED by the concierge
  2026-11-26, the mapping is right and this class is withdrawn.** NVN `0x7d` is `NVN_FORMAT_RGBA_ASTC_6x6` (`nvn.h:523`)
  and the table maps it to **6x6 UNORM**, which is correct. Read the mapping again: `k = (f - 0x79) % 14` indexes the
  *shape* (0 = 4x4, 1 = 5x4, 2 = 5x5, 3 = 6x5, 4 = 6x6, 5 = 8x5, 6 = 8x6, 7 = 8x8, 8 = 10x5, ...), and the sRGB half is
  selected by the separate `f >= 0x87` term (the second 14-entry block), never by k - so k >= 3 is not "the sRGB half".
  For f = 0x7d: k = 4 -> offset 8 -> ASTC_6x6 UNORM (the old EXT enumeration's 165 = `VK_FORMAT_ASTC_6x6_UNORM_BLOCK_EXT`,
  which is what a bare integer 165 means; the core 1.1+ value for 4x4_UNORM is 1000066000, so the printed 165 is the
  legacy numbering, not the sRGB variant). The two independent readings agree: NVN 0x7d = RGBA_ASTC_6x6 and the table
  yields 6x6 UNORM. So no sRGB/BLOCK ambiguity exists for this texture, and "these texels are zero" is not muddied by it.

**(b) The cause classes still standing** (each with what tells it apart)

1. **The texels never reach the image** (leading): the scene's material textures are filled by GPU copies, and the
   magenta ones keep zeros; ASTC zeros decode as the error colour. This is the host's own documented story -
   `hle_nvn.c:397-398` "They stayed GPU-only textures with content 0, which ASTC decodes as the error colour, and the
   cave came out magenta" (TotK) - and the profile's own note under `small_vpool_sparse on` says the same.
   *Told apart by:* the bound textures' pool/offset/format/serial (probe 1 below) and whether those serials appear in
   any copy or upload line.
2. **Written but stale:** the 32 write faults above - the guest's texels land in a page the host had protected and no
   re-upload follows, so the image keeps the pre-write bytes (zeros). *Told apart by:* the fault counter plus the
   absence of any `pages written (first use)` line.
3. ~~**Wrong format for the block data** (the ASTC sRGB/tile-shape mapping above)~~ - **withdrawn**: the concierge
   checked `gfx_vk_tex.c:104` against `nvn.h:523` on 2026-11-26 and the table yields ASTC_6x6 UNORM for NVN `0x7d`,
   which is right (see the correction above). Block data is not misread by that table.
4. **The magenta is not texel data:** the guest or the engine paints its own error colour where a resource is in
   error. *Told apart by:* the texture dumps as sane colours while the screen shows magenta.
5. **Packaged-layout / tile-shape misread** of the two packaged textures: would garble, not flat magenta; kept only
   because both uploads carry the marker `300` and we have never compared it against the real layout.

**(c) The smallest next measurement - one env row and one control-file arm, no relaunch beyond the next launch**

1. **`DM_VK_TEXBIND=all` - the single new row for the next launch.** It is a start-up switch (read at the first draw,
   `gfx_vk_exec_draws.inc:99-108`; a later `env` line cannot arm it), gives up to 48 groups - one per pixel shader,
   with the UI/post-process draws skipped on purpose - and one line per bound texture
   (`gfx_vk_exec_draws.inc:131-133`):
   `texbind <vs>/<fs> stage <s> slot <n> id <i>: <W>x<H> nvn format 0x.. target <t> levels <u> flags 0x.. stride <u> serial <n> pool <p>+0x<off> size 0x<s>`.
   That one list answers class 1 and class 3 for every material of the menu scene at once: which NVN formats the scene
   samples (BC `0x4b`, ASTC `0x79..0x94`, or uncompressed), which serials, whether the pool is a virtual/sparse one,
   and whether those serials are the two uploaded ones.
2. **At the menu, while the picture is still live** (this run presented until 86.6 s, so there is time):
   `python3 $NX2A_REPO/tools/shot.py arm --count 4 --ctl /data/user/0/com.nx.android/files/ctl-01006C100EC08000.txt`,
   then `shot.py stats` and `shot.py png` on the new `frame_0000NN.ppm`. The `--ctl` is not optional: the tool defaults
   to `Path($HOME).parent`, which here is `nx2a/`, where no `ctl-*.txt` exists, so without it the request lands in a
   file the game never reads. The path above is the one the log names (`log.txt:60`).
3. **Only if 1 leaves two candidates** - in the same session, no relaunch: `env DM_VK_PASSDUMP=1`, then
   `env DM_VK_TEXDUMP=0x<pool>+0x<off>` with a pool/offset copied out of a `texbind` line (`DM_VK_TEXDUMP_LEVEL=n` for
   a mip). The pass dump arms on the next present and `texdump_flush` writes `pass_NN.ppm` with that image's current
   GPU content (`gfx_vk_exec_passes.inc:209-240`, `:262-266`). The `texraw` / `texdump` / `passdump` control commands are
   no-op stubs on this Android build (`gfx_common.c:40-44`), so the env route is the only one that works.

The freeze round is a separate measurement and needs none of this: it needs the frozen picture left alone for more than
`DM_WATCH_STALL=10` s so the watchdog dumps the threads.

**(d) What each class would cost as a fix** (nothing changed; none of these is approved)

1. Class 1: the sparse page-table read (`gfx_vk_tex.c:301-305`, `nvn_sparse_copy`) or the GPU-copy path into blocked
   images - core change; verify with `DM_VK_LOG_SPARSE=1` (`sparse upload: ... bytes not mapped`) plus the menu shot.
2. Class 2: the profile row `tex_dirty_upload on` (`DM_GAME_TEX_DIRTY_UPLOAD`, the TotK precedent, `hle_nvn.c:397-410`);
   the log then carries `pages written (first use)`. A profile row and one re-port.
3. Class 3: the ASTC block-shape / sRGB table in `gfx_vk_tex.c:104`. Core change.
4. Class 4: not a texture fix - it needs the offending draw's shader key and `DM_VK_PIPE_LOG=1` first.
5. Class 5: the packaged deswizzle for that tile shape; needs the dumped bytes first (`DM_VK_TEXBIND_DUMP=all`).

**(e) Status: stays open** - the last prescribed fix already ran and did not remove the magenta, and this round added
facts but no cause: the frames on disk do not contain the symptom, so the identifying measurement has not run yet.
Nothing was changed in the tree, the profile or `env.txt`, and no launch was made. The previous entry's "what still
decides it" list is superseded by (c): `DM_VK_TEXBIND=all` comes first now, because it answers the format and pool
question for every bound texture instead of one size at a time.

### 2026-11-26 No background music: the second audio renderer is refused (status: pending approval)

Symptom: the game runs and the intro movie is fine, but there is no background music in the game proper.

Cause: the game opens **two** audio renderers. The host supports one (`nxnative/dm/host/hle_audren.c:192`:
`if (atomic_load(&g_open)) { LOG("[RED] audren: a second renderer (the host drives only one)"); return r; }`).
The SDK call itself succeeds (the host passes it CPU/manual parameters at `:189`), so the game believes its
mixer is open, but `render_main` - the thread that actually executes a renderer's commands - is started only for
the first one (`:198`). Everything routed to the second renderer is therefore never mixed.

Evidence:
- Renderer #0, log.txt:183 (2.180 s): `rate 48000 samples per frame 240 mix buffers 2 submixes 0 voices 4 sinks 1
  effects 0`, host-backed work buffer 0x9000 (`:184`), the host opens the output itself (`:190` `audio #0
  OpenAudioOut AudioRenderer channels 2 ... (call site host)`, `:191` `audio #0 Start`), render thread started
  (`:194`), its device stalls once (`:258` 2.474 s `[RED] audio #0: the device has not called back for 204 ms
  while playing: the silent sink stands in`) and recovers (`:383` `audio #0: AudioUnit restarted`); it keeps
  rendering (`:1310` 85.655 s `render time mean 0.20 ms ... catch-up renders so far 3478`).
- The game's own mixer, log.txt:374 (3.344 s): `rate 32000 samples per frame 160 mix buffers 4 **submixes 1**
  voices 64 sinks 1 **effects 3** splitters 0`, host-backed work buffer 0x36000 (`:375`), and one millisecond
  later `:376 [RED] audren: a second renderer (the host drives only one)`.
- Which stream is missing: renderer #0 is a 4-voice, no-effect 48 kHz sink path (the boot/movie path the host
  opened), renderer #1 is the 64-voice mixer with a submix and three effects - the game's music/effects mixer. So
  the missing stream is renderer #1's output; whatever is heard comes from #0. If the player also finds sound
  effects missing, that is the same cause, not a second one.
- This line has already met the identical mechanism and written its fix: port-failures
  `references/device-findings.md` ("This line's own findings", the row "Black after the intro movie ... the game
  opens a second audio renderer for its movies; the host drives one ... the second renderer gets its own host
  thread and its own output. Verified on the phone: the log reads `audren: second renderer driven by a host
  thread`"). **That fix is not in this checkout**: `grep -rn "second renderer driven" nxnative/` finds nothing and
  `hle_audren.c` still holds the refusal.

Proposed fix: drive more than one renderer. Replace the single `g_open` / `g_handle[0..1]` / `g_render_tt` with a
small table of renderers (SDK handle pair, owned work buffer, render thread, its own `audio #N` output and event);
`ar_open` (`hle_audren.c:168`) appends an entry instead of refusing, `h_ar_Close` (`:205-214`) stops the matching
entry's thread only, and the command-list/cue path selects the renderer by the handle the game passes (the
0x148-byte DeviceSink command and render_once already take the object). Verification: the log shows `audren:
OpenAudioRenderer rate 32000 ...` with no `[RED] a second renderer` after it, a second `render time mean ...`
line naming renderer #1, and music in the menu; `DM_AUDREN_TRACE=1` / `DM_AUDIO_DUMP=<dir>/aud.pcm`
(port-failures device-findings row 40, `devtools/pcm_glitches.py`) prove which renderer produced samples.

Confirmed unchanged 2026-11-26 14:00: log.txt:355-360 (3.241 s) is the same 32000 Hz / 160 / 64 voices / 1 submix / 3 effects
renderer followed by `[RED] audren: a second renderer (the host drives only one)`, and `audio #0 Close` at 23.151 s shows renderer #0
(the host's own 48000 Hz / 4-voice movie path) being closed when the movie ends. The diagnosis stands; the fix is still a renderer
table and still **not approved**.

Timeline (this section): - 2026-11-26 13:42 magenta pinned to the unsparsed virtual-pool streaming path
(documented, one probe short); audio pinned to `hle_audren.c:192`; both plans written, no code touched.

### 2026-11-26 16:25 the audio renderer table, executed: the second renderer gets its own thread, work buffer, output and event (status: fixed)

**Status: fixed** - implemented in `hle_audren.c` only, compiles (204 sources, 0 failed), ported into the pack and the runtime
(`libdmplay.so` md5 `d8c7f256…` → `300f74e2a0f6fe803824748b1b12fa1e`), and the mechanism is verified by a launch that ran the
change on the phone (16:17, lines quoted below). What is left is the player's ear: music in the menu.

Symptom: the game runs and the intro movie has sound, but the game proper (menu, gameplay) has no background music.

Cause (unchanged, and re-confirmed on the 16:17 log's first lines): the game opens **two** audio renderers. The host drove one and
answered the second with success while starting no render thread for it, so the game's own 64-voice mixer (32000 Hz, 1 submix, 3
effects) was never mixed and never played; only renderer #0, the 48000 Hz / 4-voice movie path the host itself opens, had output.

Executed (what changed, and its shape): one file, `nxnative/dm/host/hle_audren.c` (489 → 570 lines; original kept at
`orig/nxnative/dm/host/hle_audren.c`, md5 `dade66768bd2e1d2ff38098a824f339c`).
- The single-renderer state (`g_open`, `g_handle[2]`, `g_render_tt`, `g_frame`, the static output blocks, the catch-up queue and its
  mutexes, the resampler history, the dump counters) became a table `rend_t g_r[4]` (`RMAX`), one entry per open renderer, holding that
  renderer's handle pair, own output (`dm_pcmout` → its own `audio #N`), own render thread, own 4-slot catch-up queue, own counters,
  own substitute event and own resampler history. A closed entry is reused, so the `renderer #N` in a log does not move.
- `ar_open` appends an entry (only a fifth renderer is refused, with a `[RED]` line naming the table) and starts that renderer's thread;
  `h_ar_Close` stops and joins only the matching entry's thread and closes its output.
- `render_main` is now per renderer: it opens its own output, allocates its own output blocks (they were `static`, shared), paces on
  its own output and renders into its own frame buffer.
- `capture`, `ev_check`, `up_3_2` (the 32 kHz → 48 kHz resampler) and the output dump (`DM_AUDREN_DUMP` writes `<file>.1` for
  renderer #1) take the entry instead of the file's statics.
- Attribution: the render thread names itself (`t_rend`, thread-local) to the exec takeovers, and an SDK object is matched to its entry
  by the handle or by the handle ±0x60 (AudioRendererImpl vs its AudioRenderSystem) before the single-renderer fallback. Without this,
  while two renderers are open the fallback cannot answer and a line says `renderer #-1` (visible in the 16:17 run below).

Port result (`python3 -m porter port '<card>' --experimental --mt-replay --alias-headroom 24 -k <prod.keys>`, stdout
`agent/workspace/tmp/audren_table_port2.log`, exit 0): `[5/8] shader split 14,903`, `[6/8] Vulkan shaders 15,027 of 15,027, reused`,
`[7/8] host (0:01) 2.2 MB`, `[8/8] data pack 42 files, 0.2 GB`, `logs/android_host.log`: `compiled 204 sources, 0 failed`, stripped
**2261 KB** (was 2258). Runtime identity: `runtimes/01006c100ec08000/libdmplay.so` md5 `300f74e2a0f6fe803824748b1b12fa1e`,
2,315,912 B (before: `d8c7f2564c177aa3dd5820d870ab3dc5`, 2,312,864 B); `nx2a-data.json` `profile_h` unchanged
(`0de0ae142a152b010dd68e3638118020a72d477f61e1801d83d5f3361ae1d0ac`), `no_lsfg false`, `player_api_revision 8` - the profile was not
touched. A CLI port run writes no `builds/<id>` record; the pack and the runtime lib are updated anyway.

Evidence, the 16:17 launch on the phone (it loaded the first revision of the change, md5 `fe726912…`; the audren and audio lines are
kept in this case folder as `evidence/audren-table-run-1617.log`, because the next port reset the pack's `log.txt`):
- 2.342 s `audren: renderer #0 opened in the host's table (1 open): its own work buffer, render thread, audio output and event`,
  3.185 s `audren: renderer #1 opened in the host's table (2 open): …` and `audren: second renderer driven by a host thread and its own
  audio output (renderer #1)` - the line the port-failures skill's device-findings row predicts.
- 3.186 s `audio #1 OpenAudioOut AudioRenderer channels 2 real output … (call site host)` and `audio #1 Start`; 3.200 s
  `renderer #1 render thread started (its own output, 4 buffers in flight, paced by the output)`.
- 3.685 s `renderer #-1 rendered 200 frames, 96 of them not silent` (the second renderer's 32 kHz mixer
  `DeviceSink inputs 2 … rate 32000 samples per frame 160 … (32 kHz: resampled to 48 kHz on the host)`): it produces real samples, not
  silence. `#-1` is the attribution flaw quoted above; at 23.233 s, once renderer #0 closed, the same lines come out as
  `renderer #1: first-frame commands …`.
- 23.232 s `audio #0 Close (call site host)` and 23.240 s `audren: renderer #0 closed: its render thread stopped, its output closed`:
  closing one renderer leaves the other running (the old code kept one global handle pair).
- 83.280 s `renderer #1 rendered 12000 frames, 11673 of them not silent` - 97% of the game mixer's frames carry sound, for over a
  minute, with no `[RED] audren` line anywhere (the run's only red lines are the ssl service and the window format). Its output is
  healthy: `audio #1 device callbacks 22000 … 0 underruns, 0.0 ms zero-padded` (113.271 s) and `renderer #1 render time mean 0.29 ms /
  max 2.16 ms … catch-up renders so far 66` (113.280 s; the old log had 3478 catch-ups from renderer #0 alone).

What the next launch must show (the criterion of this case): after the `audren: OpenAudioRenderer rate 32000 samples per frame 160 …`
line, **no** `[RED] audren: a second renderer`; `audren: renderer #1 opened in the host's table (2 open)` and `audren: second renderer
driven by a host thread and its own audio output (renderer #1)`; `audio #1 OpenAudioOut` / `audio #1 Start`; a `renderer #1 render time
mean …` line every 10 s of play; and `renderer #1` (not `#-1`) on the first-frame command / DeviceSink lines while both renderers are
open - that last one is what the final library's thread-local attribution fixes. Then the music in the menu, which only the player's ear
confirms.

Not done here: no env row was written - `ports/MinecraftDungeons-data/env.txt` belongs to the magenta/freeze agent this round. If a
proof of *which* renderer produced samples is wanted, these two rows are the ones to add:
`DM_AUDREN_TRACE=1` (per-renderer update and catch-up pacing lines) and `DM_AUDIO_DUMP=<pack>/aud.pcm` (renderer #0 writes `aud.pcm`,
renderer #1 writes `aud.pcm.1`; `devtools/pcm_glitches.py` reads them offline).

Concurrency note: the port re-run rebuilds the pack, which rewrote `ports/MinecraftDungeons-data/env.txt` to the porter's own six rows
(506 B) and removed the pack's `log.txt` / `log.prev.txt`. The other agent's probe rows are gone from that file and have to be re-added
before their next launch; the 16:17 launch itself ran with the reset file (no `audren update #` lines in its log, i.e. no
`DM_AUDREN_TRACE`).

### Upstream search (magenta and audio), 2026-11-26
- 2026-11-26 15:5x searched `tools/upstream_pr.py --query "NVN_TEXTURE_FLAGS_SPARSE texture upload zeros" --include-issues` (GitHub **was**
  reachable this time): the matching item is **seedds/nxnative #2350** (OPEN, created 2026-11-11, "A GPU copy into a texture of a sparse
  pool is not mirrored into its storage, so uploads from there keep re-reading zeros" - "An iPad shows the 3D scene magenta for the whole
  session; a few surfaces are right and the lighting looks too dark", "The cause is in the host, not in the game"). It matches this case's
  **shape** exactly (magenta scene, a few surfaces correct, every launch, host-side, sparse pool) and it corroborates that the magenta is
  a texture whose uploaded content is zeros - but it is **not a fix we can take**: it is still open, it concerns a texture *of a sparse
  pool* whose GPU copy is not mirrored into storage, and this game's magenta class sits in a **resident** pool where the host's image is
  the only copy, so a GPU copy would have filled it (it did not). What it does give is the distinguishing probe: is the class filled by a
  `nvnTextureCopyBufferToTexture` (`copy_b2t`, `gfx_vk_exec_copies.inc:25`) rather than by a CPU write? No run has ever counted those.
  Two weaker hits were checked and ruled out as the same fault: shirai91/nx2android #424 and #491 (Monster Hunter Rise on Adreno 740,
  sparse-pool *buffers* / terrain MDI - different game, different mechanism).

GitHub was reachable from the phone (`tools/upstream_pr.py`, `tools/fetch.py`).

- `shirai91/nxandroid#634` (**closed, not merged**) "fix(nvn): packaged depth and width nibbles, and the standard
  sparse tile shapes" - one commit "a sparse texture's tiles keep their standard shape below one tile", another
  "a packaged layout's width alignment pads its levels", the latter found by "Bayonetta Origins: a magenta
  rectangle": "tutorial-card background read ten GOB columns of zero padding, which ASTC decodes as a magenta
  rectangle". Same symptom family as ours (zero/nibble-wrong texture storage decoding to magenta), but a
  different trigger (packaged layout padding), and it is closed-and-unmerged: usable as a branch, not as code
  the fork has. Check anyway: the shape of its code IS in this checkout (`nvn_tex.c:103 nvn_tex_layout`,
  `:154 nvn_tex_level_gobs`, `hle_nvn.c:320 pkg_block_h`), so the layout chain is not the first suspect here -
  the profile switch is.
- `shirai91/nxandroid#598` (**closed, not merged**), the parent of #634: seven nxnative texture layout fixes
  (LINEAR_RENDER_TARGET, packaged block depth, sparse tile shape, MINIMAL_LAYOUT, sparse 3D tile, packaged width
  alignment, deswizzle speed-up). Same status and same verdict.
- `seedds/nxnative#844` (open) "Minecraft Dungeons II (0100A7C01B792000): profile, note, and the host fixes it
  needed" - the sequel, played on the Mac; its general host changes are Metal-side (`vi::ListFrameHistory`,
  `ssl::Context::Create` offline, buffer-texture view cache, Metal 4 bases). Nothing there mentions magenta; it is
  worth reading for the note only.
- Audio: `upstream_pr.py --query "audio renderer second"` returns `seedds/nxnative#3062` (spatial audio, Ocarina
  of Time) and `#1240` (output limiter), neither of which is this; the matching fix is this line's own
  device-findings entry, which carries no PR number.
- Already in this fork and therefore not the cause: `shirai91/nxandroid#472`/`#473` (merged) are this game's
  UE 4.22/4.23 version-8 pak shader readers (the build used them), and `#76` (merged) is the sparse-pool fix the
  fork already has.

### Session end 2026-11-26 (updated 13:54)
All three runtime symptoms have a written diagnosis. The profile part of two of them (the freeze's steps 1-2 and the magenta's fix) is
**applied and ported**: a 2.00 GiB guest heap and `small_vpool_sparse on`, compiled into `libdmplay.so` (`DM_GAME_MEM_RESERVE
0x16a8000000`, `DM_GAME_SMALL_VPOOL_SPARSE 1`), pack and runtime rebuilt, exit 0 - see the entry at the end of `## Runtime problems`.
What is left is one launch and the log it writes. The audio multi-renderer host change is **not** done and stays the player's separate
decision. Order still matters: read the log of this launch before touching audio, because a sparse-pool mapping and the audio refusal
are independent faults.

### Session end 2026-11-26 14:0x (the launch on the ported build)
The player launched at 14:00 on the 13:54 build and the log (`ports/MinecraftDungeons-data/log.txt`, 1173 lines, 14:00:57) shows the new
host ran: `guest AS 0x4a30000000 +0x16a8000000` / heap `0x6058000000` = **2.00 GiB**, no `MapVirtual: non-contiguous mapping` reds left,
the sparse page-table line present at 2.823 s. All three symptoms are unchanged, so **the heap row and the sparse switch are disproven as
their causes** - the guest never calls SetHeapSize at all, the pool-drop churn is gone, and the audio refusal is identical. The freeze
stopped at frame 1272/46.25 s (before: frame 3122/107.24 s), last host activity is app-pool mapping around 1.00 GB, and no thread state is
in the log, so the stop's cause is **not pinned**. Next: the three env-only launches in the new entry at the end of `## Runtime problems`
(A `DM_WATCH_STALL=30` + sit for a minute = the thread dump; B the magenta probes; C the optional sparse A/B). No code and no profile row
was changed this session; the audio renderer table is still not approved.

## Session close 2026-11-26 (8th session) - RECORDING ONLY, the player asked for no fix

The player closed the session after the 7th launch, and asked that the state be written down instead of acted on. Nothing was changed in
`nxnative/`, in the profile or in the pack this session; `env.txt` is the one surface that carries new rows (see below).

### What the player reported (their words, translated)
- The flow is: loading video -> start menu. The port has **never got past the start menu**; the freeze lands there. No gameplay frame has
  ever been drawn on this card.
- The magenta is on the **start-menu scene's textures**; the menu icons and text render correctly. "部分贴图为品红色，菜单和文字正常."
- They put the frozen picture into the app's private folder and then, when that was not readable, into shared storage:
  `/storage/emulated/0/Pictures/Screenshot_2026-11-26-23-40-31-186_com.nx.android.jpg` and the same file under
  `/storage/emulated/0/Download/` (1,009,579 B, 2400x1080 JPEG).

### What the picture measures (programmatic, not visual)
The assistant's model has no vision (the image tool answers "model does not support images"), so the screenshot was measured with PIL
instead of looked at. Numbers of the frozen frame, for the next session to interpret:

- 2400x1080; **73.4 % of the pixels are near-black** (bucket 0,0,0), 11.9 % dark blue (0,0,64), 7.2 % light grey (192,192,192 - the UI
  text/icons), the rest small shares.
- A violet/magenta mask (`r>90, b>90, g < 0.55*max(r,b)`) finds **17,149 px = 0.66 %**, in **117 separate small fragments** (largest ~70x70
  px, most of them thin slivers - see the 64x28 hue map in the transcript: a bright grey band across the upper third, blue below it,
  violet flecks along the top and through the middle, and the lower third empty).
- The fragments' own colours are **violet, not pure magenta**: samples (113,44,221), (120,64,225), (61,8,160), (30,2,105) - blue-violet.
  `255,0,255` appears nowhere, so if the decoder's error colour is expected at full saturation, this is either a different error colour,
  a lit/tinted instance of it, or the fragments are edges of surfaces whose interiors are dark.
- They sit in y 0..700 only (0 below y = 700: 165 px in y<100, 2,720 in 100..300, 14,264 in 300..700), i.e. the upper two thirds; nothing
  in the bottom third.
- Caveat for the next session: magenta pixels exist at y = 2 (the top rows), where the app's own UI may contribute; before this picture is
  used as texture evidence, exclude the app's chrome (status bar / overlay) - crop y >= ~120 and re-measure.

### State left behind (what the next session starts from)
- `ports/MinecraftDungeons-data/env.txt` carries four diagnostic rows and is the armed state:
  `DM_WATCH_STALL=10`, `DM_YIELD_WATCH=12000`, `DM_VK_LOG_UPLOADS=1`, `DM_VK_TEXBIND=all` (`DM_VK_SHOTS` was removed: it fires from
  present 1, so it wrote four 100 % black boot frames - a sunk cost, not a probe of the menu).
- The launch that would use them **has not happened** (or its log is not in this case): the last log is the 15:16 one, whose stall dump
  never landed because the player left the app 22 s after the stop and `DM_WATCH_STALL` was 30 then. With 10 s a frozen picture can
  actually be dumped.
- `small_vpool_sparse on` + the 2 GiB heap are in the host and proven not to change any of the three symptoms.
- The audio multi-renderer fix is written but **not approved and not applied**; `hle_audren.c:192` still refuses the second renderer, and
  the 15:16 log repeats the refusal word for word.

### Verified corrections to the magenta entry (by the concierge, so the next session does not chase them)
- The claimed defect "NVN `0x7d` maps to ASTC_6x6 **sRGB**" is **wrong and withdrawn**: `k = (f - 0x79) % 14` indexes the block *shape*
  (0=4x4, 1=5x4, 2=5x5, 3=6x5, 4=6x6 ...) and the sRGB half is selected by the separate `f >= 0x87` term, never by k, so `0x7d` yields
  **ASTC_6x6 UNORM**, which is what `nvn.h:523` says it is. The bare `165` in the log line is the legacy EXT enumeration
  (`VK_FORMAT_ASTC_6x6_UNORM_BLOCK_EXT`), not the sRGB variant. Class 3 of that entry is therefore void.

### Second screenshot (the player's own follow-up, 23:48): the menu-LOADING screen is flat magenta, 88% of the 16:9 frame

The player supplied a second picture to protect against a wrong reading of the first: `Screenshot_2026-11-26-23-48-43-503_com.nx.android.jpg`
(shared storage: `/storage/emulated/0/Pictures/` and `/Download/`, 86,173 B, 2400x1080), "what it looks like when the intro video ends and the
main menu's loading screen comes up". Measured with PIL again - the assistant still cannot see pictures, so these are pixel statistics:

- The game's picture occupies **x 240..2157, y 0..1079 = 1918x1080, aspect 1.777 (16:9)**, pillarboxed in the 20:9 screen (the black bars are
  exactly 240 px each side; the columns right of x 2157 are the app's own overlay, not the game).
- Inside that 16:9 area: **88.46 % magenta, and the magenta is ONE flat value: (255, 0, 254) / (255, 0, 255)** - exact, see the
  correction below (the first pass bucketed colours in steps of 32 and printed the bucket 224,0,224, which was a measurement artefact, not
  the frame's colour). The remainder inside the area is black (62,004 of 66,338 sampled non-magenta px), plus one horizontal strip near y ~594-648 made of
  dark grey (23,24,28) and light grey (217,218,222) - i.e. **the loading screen's own text/bar, drawn correctly, on top of a magenta frame**.
- So on this screen **the whole game frame is magenta**, not a class of textures, and the UI/glyph path still renders properly. That is a
  different shape from the first screenshot (23:40, the frozen menu: 73.4 % black, 0.66 % violet fragments, 117 small components) - the
  magenta follows the scene's state, not one material.
- The value is **pure 255,0,255 at saturation 1.0 and value ~1.0** - i.e. the canonical magenta / clear-and-error colour, not a dimmed or
  colour-managed variant. So "flat magenta everywhere with the UI text drawn correctly on top" points at the frame's background/composition
  path (or a full-screen quad's texture) rather than at one material class. `hle_nvn.c:397-398`'s documented shape ("content 0, which ASTC
  decodes as the error colour") is in the same family.

### Correction to the two measurements above (same session, later pass) + the player's own reading
Re-measured both pictures in HSV instead of 32-step buckets:
- The loading screen is **hue exactly 300 deg, saturation 1.00, value mean 0.99**; the dominant exact pixel value is (255,0,254) with the
  blue channel rounded down by JPEG. **It is pure magenta.** The earlier "224,0,224" was my bucket artefact and is corrected here.
- The frozen-menu (23:40) fragments measure **hue 262 median (p10 246, p90 278), saturation 0.62, value 0.61**, but **62 sampled pixels
  (0.6 %) sit at hue 290-310 with value > 0.6**, i.e. a small core of the same pure hue surrounded by fragments blended into the dark.
- Neutral bright pixels measure the **same median grey level 222 in both pictures**, so neither frame is globally dimmed by the capture path.
- The player's reading, recorded as their hypothesis: **both pictures are one fault**; the 23:40 frame shows a much smaller magenta area
  because the start menu is a **night scene** whose rendering darkens what is drawn, so the same magenta appears as dimmer, bluer fragments.
  The numbers are consistent with that (same hue family, lower saturation/value, fragments sitting in the dark scene), but they do not prove
  it: a pure darkening would keep hue 300, and the fragments' median hue is 262. The test that settles it is the armed menu capture
  (`shot.py arm --ctl ...`) taken while sitting at the menu, read in the same HSV terms.

No code, profile or pack change was made for this: the player asked for the record only.

### 2026-11-26 15:48 the two probe runs mined: the magenta class is named (block-compressed, `SPARSE` flag, resident pool, no content path) and the freeze is a present stall the watchdog was never given time to see (status: open - the magenta half of this plan was EXECUTED in the 14th round (2026-11-26 19:24): `SPARSE` joins the profile-gated content group and the profile carries `tex_cpu_uncached on`; the runtime is rebuilt and the switch is in the header, but no run has shown it yet. The freeze half of this plan was not part of that change and is still unexecuted)

Symptom - two of the three open symptoms, read out of the two newest probe runs (log.prev.txt 15:40, log.txt 15:48, both from the
13:54 build, `DM_VK_TEXBIND=all` + `DM_VK_LOG_UPLOADS=1` set):
1. **magenta**: large areas of the loading screen and the start menu render (255, 0, 254) - the pure error colour - while the UI text on
   top draws correctly (measured last session: 88.46 % of the 16:9 frame on the loading screen, hue 300 / sat 1.00 / value 0.99).
2. **freeze**: the picture stops and never resumes; the player reports it happens **only after a few operations** (button presses at the
   menu), never if the game is left alone.
The new player evidence ("it does not freeze unless you operate it") is the premise of the freeze reading below.

#### (a) The magenta, named: one texture class has no content path in the host

The texbind probe logged 267 bindings over the two runs, 50 distinct textures, and they split by NVN flag, not by material:
- **52 bindings carry `flags 0x20`** - `NVN_TEXTURE_FLAGS_SPARSE` (`nvnative/dm/gfx/nvn/include/nvn.h:755`). These are the sampled
  material textures: ASTC 6x6 sRGB 512x512 ×27 (serial 142, pool `0x5d00080d40+0x2f0000`, 10 levels, size `0x50000`), ASTC 4x4 sRGB
  512x256 (serial 837, ×5), ASTC 6x6 512x512 (serials 86/88), BC5 256x256 (serials 85/89), BGRA8 sRGB `0x9c` at 8x8..1536x864,
  RGBA16F `0x29` 128x128 8 levels, R16F `0x5` 1024x512 10 levels, R8 `0x1` 64x64.
- **75 bindings carry `flags 0x8`** - `COMPRESSIBLE` - and they are the full-screen render targets: `0x35` D24S8 1536x864, `0x3d`
  A2B10G10R10 1536x864, `0x9a`/`0x9c` 1536x864.
- the four 1x1 `0x9a` textures (serials 55-59, 102 bindings) are the engine's white/dummy slots.

So the surfaces that come out magenta are **Unreal's streamed material textures, flagged SPARSE, stored in the resident application pool
(`0x5d0...`)**, not in a virtual pool.

The host has no path that fills that class. `gfx_vk_tex.c:439` uploads at first use only if one of four conditions holds, and all four are
false here:
- `packaged_tex(t)` (gfx_vk_tex.c:596) - true only for a packaged layout, a linear texture, a texture of a **virtual** pool
  (`sparse_tex`), or a serial already marked CPU-written: false (these already carry data in a mapped pool, no layout).
- `im->packaged && !im->gpu_w` - false, `im->packaged` is 0 (never uploaded).
- `first && nvn_ft_written(t)` (gfx_vk_tex.c:436, hle_nvn.c:400) - returns 0 unless the profile row `tex_dirty_upload` is on
  (`nxnative/dm/games/game.py:157`); `game.tsv` sets no `tex_*` row at all.
- `first && cpu_content_tex(t, f)` (gfx_vk_tex.c:572) - **returns 0 on `NVN_TEXTURE_FLAGS_SPARSE`** (the exclusion list at
  gfx_vk_tex.c:578) and on a virtual pool, before it ever asks whether the storage holds data.
So control reaches `gfx_vk_tex.c:455` (`else if (first) vk_tex_prepare(...)`), which for a block-compressed image returns at once
(gfx_vk_tex.c:288-290: "Block-compressed images can't be cleared; they are always uploaded") - the image stays at Vulkan's undefined
contents, i.e. zeros. **ASTC zeros decode as the specification's error colour, magenta** - the fork's own documented outcome for exactly
this class (`hle_nvn.c:397-398`, Tears of the Kingdom: "They stayed GPU-only textures with content 0, which ASTC decodes as the error
colour, and the cave came out magenta").

Measured, not inferred: with `DM_VK_LOG_UPLOADS=1` the two runs logged **exactly two first uploads in ~70 s of play** - serial 85
BC5 256x256 and serial 86 ASTC 6x6 512x512, both from the **virtual** pool (`0x5cc0028368` / `0x5cc0028488`), i.e. the one class
`packaged_tex()` accepts. Not one of the other 48 sampled textures - including serial 142, which 27 slots bind - was ever uploaded. And
`[nvn] packaged textures: first uploads 0` - the sparse/packaged counter never moved either.

Why the UI text still draws: the UI's atlas is one of the two textures that do get content (a 512x512 10-level ASTC image in a virtual
pool), so the text path works while the scene-material class is zeros. That is why the picture reads as "flat magenta + correct text"
and not as a colour-space fault: a wrong sRGB/BGRA swizzle would give a *recognisable* image in wrong colours, not one flat exact
(255,0,254) over 88 % of the frame.

#### (b) The freeze: the presents stop, the host does not stall, and the watchdog was never given 10 s

Read the two tails:
- `log.txt` (15:48): last presented frame `log.txt:1398` = `frame 1005 (36.35 s)`; then `log.txt:1400` `36.727s [thread] waits ended
  within the spin: 131072, parked after it: 24010`; `log.txt:1401` `37.653s oe focus state -> 2`; `1402` `[hold] the game is held: the
  app is in the background`. **1.3 s** between the last frame and the player leaving the app.
- `log.prev.txt` (15:40): `1413` `57.786s oe focus state -> 2` (left, no hold - the app stayed alive), `1415` `59.056s oe focus
  state -> 1` (came back, and a frame presented at 59.12 s), frames `1784 (62.16 s)` and `1788 (62.29 s)` at `1418`/`1419`, then
  `1430` `65.471s oe focus state -> 2` + `[hold]`. **3.2 s** between the last frame and leaving.
- Neither log holds a `[RED]` watchdog line and neither holds a `state dump` line; the `[RED]` set is unchanged (ssl service, surface
  format 0, audio callback 200 ms, audren second renderer) and none of them is near a stop.

Where the dump went. `crash.c:56-57`'s non-exiting dump ("progress stalled for over 1 second", 3 dumps 10 s apart) is guarded by
`!g_watch_pregame`, and **`crash_watch_pregame_done()` has no caller anywhere in this tree** (grep over `$NX2A_REPO`: only
`hle_os.c:59` calls `crash_watch_frame()`, which records progress only while `pregame` is set, and nothing calls
`crash_watch_progress()`). That the 37 s run was not killed by the 10 s threshold proves progress *was* being recorded the whole run,
i.e. `pregame` stayed 1 - so the dump branch can never fire in this build, and only the **kill** branch (`crash.c:58`: logs
`[RED] watchdog: no progress since second N, stuck at tick N / stage ...`, then `g_dump_hook` + `g_wait_dump`, then `_exit`) produces
the evidence. It needs the present stall to outlast `DM_WATCH_STALL` seconds. The player left the app 1.3 s and 3.2 s after the picture
stopped, so **10 s could never fire** - that is why 3 runs have no dump, not because there was nothing to dump.

The input path was checked for anything that can stop the guest without a crash (the player's new evidence points there):
`hle_hid.c` keeps its state in atomics (`g_btn`, `g_axes`, `g_pad_*`) with no queue, no allocation and no blocking wait; `hle_touch.c`
has one mutex over fixed 16-slot tables and returns; `hle_haptics.c` early-outs and sends the actual vibrate through
`android/haptics_android.c` on a thread of its own; the only blocking primitive in this path is **`hle_oe.c`'s AppletMessage queue**
(`MQ 32`, mutex + cond, `PopNotificationMessage` blocks), which the guest polls every frame - a real candidate, not a finding. The logs
hold no input line near either stop: the input lines are all at the boot (`log.txt:2,3,6,7,8,11,13` - controllers table, device 0 plays
player 1, haptics/gyro/shake wiring, window size), `log.txt:171-211` is the movie decoder's `SendInputBufferForDecode`, and nothing
between `log.txt:1400` and the hold is an input event. **So the input-driven shape is not proved by these two logs**; it is the player's
report plus the fact that the host-side input code cannot block. The dump is what decides it.

#### Proposed fix / next measurement (no code, no profile row until approved)

1. **env.txt, already done in this session (launch config only, no code)**:
   `DM_WATCH_STALL=10 -> 5` (the stall has to outlast it *with no presented frame*; 5 s fires when the frozen picture is left alone for
   12+ s, and stays above the longest legitimate present gap in these runs, 3.2 s), `DM_VK_TEXBIND=all` removed (mined: 267 bindings,
   50 textures, nothing new in a repeat), `DM_VK_LOG_UPLOADS=1` kept (it is the magenta counter: at most 60 lines), and
   `DM_TOUCH_LOG=1` added (16-slot touch tables, at most 500 lines) so the next run shows whether input reaches the host right before
   the stop.
2. **the procedure changes** - the old instruction ("let the movie finish, then wait") cannot reproduce it: **operate the game** (a few
   menu presses, exactly as the player does) until the picture freezes, and only then put the phone down and leave the frozen picture
   alone for **at least 12 s**. The watchdog then writes every guest thread's wait + backtrace and exits the app by itself; that dump is
   the deliverable.
3. **magenta fix, after approval (one profile row + one condition, gated so no other game changes)**: the SPARSE exclusion belongs in the
   same optional bucket the COMPRESSIBLE exception already uses. Concretely: move `NVN_TEXTURE_FLAGS_SPARSE` into the
   `DM_GAME_TEX_CPU_UNCACHED && f->compressed` group of `cpu_content_tex's exclusion list (gfx_vk_tex.c:578) - a SPARSE flag on a
   block-compressed texture in a resident pool says nothing about who wrote its storage, exactly the argument the row's own comment
   makes for COMPRESSIBLE - and set `tex_cpu_uncached on` in `game.tsv`. Then re-port and verify: `[vk] upload: serial ...` lines for
   the ASTC/BC class plus up to 8 `texture ...: the CPU filled it before its first use: uploaded from its storage` lines, and the
   magenta gone from the loading screen. Risk to state: if this game's texel data actually arrives by a buffer->texture copy instead of
   a CPU write, the row changes nothing (the upload lines stay at 2) and the next probe is a counter on `copy_b2t`
   (`gfx_vk_exec_copies.inc:25`), which no run has ever counted.
4. **if the dump names a guest thread waiting inside the host**, that wait becomes the freeze's leading hypothesis; `hle_oe.c`'s
   AppletMessage cond is the first place to look, since a menu action is what changes focus/opmode notifications.

Evidence, in one line each:
- `log.txt:1398` frame 1005 (36.35 s) -> `log.txt:1401/1402` focus 2 + hold at 37.653 s: 1.3 s of stall, threshold 10 s.
- `log.prev.txt:1418/1419` frames 1784 (62.16 s) / 1788 (62.29 s) -> `log.prev.txt:1430` focus 2 at 65.471 s: 3.2 s.
- `log.prev.txt:1413/1415` focus 2 at 57.786 s then focus 1 at 59.056 s, frames resume at 59.12 s: the guest is alive across a
  background round trip, so "held" is not "dead".
- texbind histogram (both runs): 0x8b 512x512 ×27, 0x87 512x256 ×5, 0x9c many, 0x35/0x3d 1536x864 ×22/×15, 0x9a 1x1 ×102.
- two `[vk] upload:` lines only, serials 85 (BC5) and 86 (ASTC 6x6), both virtual-pool.
- `gfx_vk_tex.c:439`, `:455`, `:572-578`, `:596`; `hle_nvn.c:400`; `crash.c:56-58`; `nvn.h:750-762`.
- no `[RED]` and no `state dump` in either log.

### 2026-11-26 18:05 the 13th round, audio track: no host defect is provable - the sink is stereo, the resampler is transparent in the voice band and the block rate is exact - so the round adds ONE bounded pre-resample dump (`DM_AUDREN_RAW`) for the A/B the case has been waiting for (status: pending approval - the plan is the A/B itself; no gain, level or filter row was changed, because nothing was proven)

Symptom (the player's words, this case's own file): the **voice / dialogue sounds muddy** while the attack and pickup sound
effects are fine. The 16:25 renderer-table fix is in the build producing `log.txt` and is working (two renderers, two render
threads), so this is the narrower "quality" symptom, not the missing-mixer one.

What I read this round, and what it rules out. Every claim is a file:line of the tree that is now built
(`files/nxnative/dm/host/hle_audren.c`, which is what the port compiled) plus a line of the run the player launched:

- **The sink is stereo, so the channel/centre-channel hypothesis is dead.** `log.txt:630` `audren: renderer #1: DeviceSink
  inputs 2 (0 1 …) rate 32000 samples per frame 160 mix buffer 0x72090f2000` - the game's own mixer hands the host two mix
  buffers. The 6 -> 2 downmix with the centre / LFE / back coefficients (`:419-426`) is therefore **never executed** for this
  title: dialogue cannot be dropped or mis-weighted by it, and the "dialogue on the centre channel" branch (the Luigi's Mansion
  3 shape, `hle_audio.c:141-155`) does not apply. The two-input path is a straight copy (`:425` `else { l = ch[0][s]; r = k > 1 ?
  ch[1][s] : l; }`) with no gain of its own.
- **The 32 -> 48 kHz resampler does not muffle the voice band.** I evaluated the tap set the code actually builds
  (`up_3_2`, `:348-371`, 16 taps, Blackman, cutoff 0.9, three phases) as a filter response per phase: **flat to 10 kHz
  (±0.04 dB), -0.25 dB at 11 kHz, -0.89 dB at 12 kHz, -2.2 dB at 13 kHz, -4.4 dB at 14 kHz**. Speech intelligibility lives
  below 8 kHz, so the host's resampler neither darkens nor combs the voice; the phase sequence (0, 2, 1 in thirds) and the
  per-phase normalisation are correct, and the sample-time alignment works out to the documented constant 8-input-sample
  (0.25 ms) delay, identical in every phase - a constant delay, not a smear across the block boundary.
- **The block rate is exact, so no block is duplicated or dropped** (the Animal Crossing / DQ11S buzz class): renderer #1's
  thread starts at 3.249 s (`log.txt:628`) and the host counts `12000 frames` at 63.396 s (`log.txt:4594`) = **200 blocks/s =
  5 ms blocks, exactly the 48 kHz output's rate**; and on the 11th round's dump the correlation of a block with the block 240
  frames earlier is **-0.02** (1.0 would mean every block repeats the previous one).
- **Nothing in the output stage adds gain, clipping or a format change.** `hle_audio.c:478` `dm_pcmout_open(2)` opens a
  **2-channel 48 kHz** output, `hle_audio.c:311` dies on any rate but 48000, and `pull()` applies a gain **only when the game
  called SetAudioOutVolume** (`hle_audio.c:116`, `vb != 0x3f800000u` - the log has no such call before the voice), so the
  host's finished samples are the guest's mix with an int16 clamp (peak 6352 of 32767, 0 clipped in the dump).

What is left, and the one measurement that separates it: the muddiness is either **already in the guest's 32 kHz mix** or
**created between the mix buffer and the finished block** - and the only such steps are the clamp and the resampler above,
which the response rules out as a muffler but which the dump still cannot exclude for other artefacts (imaging, a level
difference). `DM_AUDREN_DUMP` writes **after** both, so the existing switch cannot answer it; there is no pre-resample switch
in the tree (`grep` for `DM_AUDREN_*`: DUMP, TRACE, CATCHUP_FRAMES only).

Executed this round (code, one file, additive, gated): `DM_AUDREN_RAW=<file>` - the DeviceSink's **input blocks as the guest's
mixer produced them**, before the downmix, before the int16 clamp and before the resample, int16 interleaved at the renderer's
own rate (renderer #1 writes `<file>.1` at 32000 Hz, 2 channels, 160 samples per block; renderer #0 `<file>` at 48000 Hz).
`nxnative/dm/host/hle_audren.c`, three additive places: fields in `rend_t` (`:109`), the writer `raw_out` (`:143-165`, hard cap
`RAW_MAX` = 4 MiB per renderer, then the file closes itself, one rate-limited line every 1000 blocks), the call in `capture`'s
sink branch (`:417`) and the reset in `ar_open` (`:280`). **Nothing else changed**: the 4-entry renderer table, the resampler,
the downmix and every gain are untouched (`git`-less tree, so: the file grew 570 -> 601 lines and the diff is `raw_out` plus
four lines; the pre-change state is `orig/nxnative/dm/host/hle_audren.c`, md5 `5977340a20fe20a237f2a2c4ed838568`; the version
before the renderer table is kept in `evidence/hle_audren.c.before-renderer-table`). When the variable is unset the cost is one
cached int per sink block.

Port (one run, exit 0): `python3 -m porter port '/storage/emulated/0/switch/[01006C100EC08000] [v1769472] (1G+1U+7D).xci'
--experimental --mt-replay --alias-headroom 24 -k <prod.keys>` -> `[5/8] shader split 14,903`, `[6/8] Vulkan shaders 15,027 of
15,027, reused`, `[7/8] host 2.2 MB`, `[8/8] data pack 42 files, 0.2 GB`; `logs/android_host.log`: **compiled 204 sources, 0
failed**. Runtime `libdmplay.so` **md5 `8a6045fcc70cdc3ad477c1ae20c59cb5`, 2,317,272 B** (was `300f74e2a0f6fe803824748b1b12fa1e`,
2,315,912 B); the string `DM_AUDREN_RAW` and `audren raw dump` are in the shipped library (2 and 3 occurrences); `nx2a-data.json`
`profile_h` unchanged, so no profile row was touched.

Cost of the port this round, stated plainly: the pack is rebuilt and it **removed the old `audren.pcm` / `audren.pcm.1`**
(3,988,880 / 13,101,056 B), the six `frame_*.ppm` shots and `vk_pipeline_cache.bin`, and it reset `env.txt` - the same behaviour
entry "the port re-run rebuilds the pack" recorded at 16:25. Every number those files gave is in this case file (peaks, RMS,
zero runs, spectra, the frame measurements in `evidence/entry12.md`); the bytes themselves are gone and cannot be regenerated
without a launch. The 13th round's rows were written back afterwards and the audio rows point at **new file names**, so the
next launch cannot overwrite anything that still exists:
`DM_WATCH_STALL=5`, `DM_YIELD_WATCH=12000`, `DM_VK_LOG_UPLOADS=1`, `DM_TOUCH_LOG=1`, `DM_VK_LOG_SPARSE=1`, `DM_VK_TEXBIND=all`,
`DM_VK_PIPE_LOG=1`, `DM_VK_VATTR_LOG=c0783a368c9e0aad`, `DM_VK_TRACE_PASS=-2`, `DM_VK_LIST_AT=1300#2`, `DM_VK_SHOT=700,1000,
1300,1600,1900,2200` (all kept from 17:20), `DM_VK_X_FLAT_VS=c0783a368c9e0aad:7` (added, the 12th round's prescription),
`DM_AUDREN_RAW=.../ab32.pcm`, `DM_AUDREN_DUMP=.../ab48.pcm` (added, this round). The 17:20 file is kept as
`evidence/env.txt.17-20`, the rewritten one is 78 lines.

What the next launch must show, and what the player has to do (the verification criterion of this entry):

1. The player launches the pack once and lets **one dialogue scene play ~30 s** (a level's opening conversation, or the
   narrator over a loading screen), then exits the game normally.
2. The log must carry `audren raw dump (renderer #1): …/ab32.pcm.1 gets the sink's input blocks before the downmix, the clamp
   and the resample: 2 channel(s) int16 interleaved, 160 samples per block at 32000 Hz (cap 4194304 bytes)`, then
   `audren raw dump (renderer #1): 1000 blocks, 640000 bytes (5.0 s at 32000 Hz, 2 channel(s))` every 5 s, and
   and (only if the run renders for 60 s or more) `audren dump (renderer #1): 12000 blocks, …` from the existing switch - i.e. **no
   `[RED] DM_AUDREN_RAW cannot open`** and no
   `audren raw dump ... reached the cap` before the scene ends.
3. The A/B I run afterwards: take the same wall-clock second from `ab32.pcm.1` (32 kHz, the guest's own block) and from
   `ab48.pcm.1` (48 kHz, the host's finished block), resample the second up by 3/2 with a reference filter and compare spectrum
   and level band by band. **Identical below 4 kHz and a level match means the muddiness is already in the guest's 64-voice
   mix with its three effects** (the case's standing hypothesis: a voice path mixed through the wrong submix/effect), and the
   fix belongs in the profile (an effect/submix row) or nowhere; **a difference that appears at 2-8 kHz or in the peak level
   means the host's clamp/resample is the cause** and the fix is a real resampler (more taps, a lower cutoff, or a 48 kHz mix
   buffer) - that would be the first provable host audio defect in this case. Either answer closes the "who muddies the voice"
   question, which no log line has been able to.
4. Files to send back: `log.txt`, `ab32.pcm.1` and `ab48.pcm.1` (or `log.txt` alone plus the two files' first ~2 MB if the
   upload is heavy), from `ports/MinecraftDungeons-data/`.

Not done, deliberately: no gain row, no `SetAudioOutVolume`, no resampler tap change and no `DM_AUDREN_CATCHUP_FRAMES` row -
each would change what is being measured before the A/B has answered, and none is supported by this round's evidence.

Timeline (this entry): - 18:05 read `hle_audren.c` + `hle_audio.c` against `log.txt`; sink stereo, resampler response
computed (flat to 10 kHz), block rate exact -> no provable host defect; - 18:0x wrote `DM_AUDREN_RAW` (4 MiB cap), syntax-checked
(`clang -fsyntax-only`, clean, 0 warnings), ported (exit 0, 204/0), `libdmplay.so` `8a6045fc…`; - 18:0x restored `env.txt`
(all 12 probe rows + 2 audio rows) and wrote the old 17:20 file into `evidence/`.

Cap correction, same round (2026-11-26 18:0x, executed and ported): **the hardcoded `RAW_MAX = 4u << 20` made the dump unusable and
is now tunable.** 32 kHz x 2 ch x 2 B is 128 KB/s, so 4 MiB is 32.8 s of sink blocks; renderer #1 opens ~3.3 s into the run
(`log.txt:628`), so the file closed around 36 s - and the first ~20 s of renderer #1's output is silence, which leaves ~12 s of
actual mix, while the dialogue scene the A/B needs sits later in the level. `DM_AUDREN_RAW_MAX` (bytes, read next to `DM_AUDREN_RAW`
in `raw_out`, default `RAW_MAX_DEF = 32u << 20` = 256 s, refused above `RAW_MAX_CAP = 64u << 20` so no run can fill the disk,
`<= 0` or unparsable = default; effective value kept per renderer in `rend_t.rmax`) - the "reached the cap" line and the per-1000-block
progress line are unchanged, and the first line now prints the effective cap (`cap %llu bytes`). Nothing else touched: unset, the
switch still costs one cached int per sink block. Re-port (one run, exit 0): `[5/8] shader split 14,903`, `[6/8] Vulkan shaders
15,027 of 15,027 reused`, `[7/8] host 2.2 MB` (`android_host.log`: compiled 204 sources, 0 failed), `[8/8] data pack 42 files,
0.2 GB`; runtime `libdmplay.so` **md5 `c5aced82513c57556a1fb1ac7beba6c2`, 2,317,352 B** (was `8a6045fc…`, 2,317,272 B), and the
shipped library carries both `DM_AUDREN_RAW_MAX` and the `(cap %llu bytes)` first line. `env.txt` was rewritten after the port
(the port resets it) from the pre-port copy `evidence/env.txt.pre-rawmax-1803`, now 83 lines / 22 `DM_*` rows: the 20 rows the
13th round left (6 porter base rows incl. `DM_VK_MT_REPLAY`, `DM_VK_DRIVER`, then `DM_WATCH_STALL=5`, `DM_YIELD_WATCH=12000`,
`DM_VK_LOG_UPLOADS=1`, `DM_TOUCH_LOG=1`, `DM_VK_LOG_SPARSE=1`, `DM_VK_TEXBIND=all`, `DM_VK_PIPE_LOG=1`,
`DM_VK_VATTR_LOG=c0783a368c9e0aad`, `DM_VK_SHOT=700,1000,1300,1600,1900,2200`, `DM_VK_TRACE_PASS=-2`, `DM_VK_LIST_AT=1300#2`,
`DM_VK_X_FLAT_VS=c0783a368c9e0aad:7`, `DM_AUDREN_RAW=…/ab32.pcm`, `DM_AUDREN_DUMP=…/ab48.pcm`) plus the new
`DM_AUDREN_RAW_MAX=33554432`. No file of the player's was deleted by this pass; the pre-change source is
`evidence/hle_audren.c.before-rawmax` (md5 `7913a0b3…`), the ported one is `files/nxnative/dm/host/hle_audren.c` (md5 `5c204920…`).
The next run proves the arm with one line: `audren raw dump (renderer #1): …/ab32.pcm.1 gets the sink's input blocks before the
downmix, the clamp and the resample: 2 channel(s) int16 interleaved, 160 samples per block at 32000 Hz (cap 33554432 bytes)`.

### 2026-11-26 18:3x the 13th round is ARMED and has not run yet - what the launch has to produce, and how to read it (status: pending approval - the run is the player's, the reading below is what this case will do with it)

Written by the concierge before the player's run, so the next session starts from a verified state instead of guessing.

Verified on disk at write time:
- `../ports/MinecraftDungeons-data/env.txt` (8,358 B, 83 lines) carries every probe row: `DM_WATCH_STALL=5` (19),
  `DM_YIELD_WATCH=12000` (22), `DM_VK_LOG_UPLOADS=1` (25), `DM_TOUCH_LOG=1` (27), `DM_VK_LOG_SPARSE=1` (31),
  `DM_VK_TEXBIND=all` (37), `DM_VK_PIPE_LOG=1` (41), `DM_VK_VATTR_LOG=c0783a368c9e0aad` (49),
  `DM_VK_SHOT=700,1000,1300,1600,1900,2200` (55), `DM_VK_TRACE_PASS=-2` (61), `DM_VK_LIST_AT=1300#2` (62),
  `DM_VK_X_FLAT_VS=c0783a368c9e0aad:7` (69), `DM_AUDREN_RAW=.../ab32.pcm` (74), `DM_AUDREN_RAW_MAX=33554432` (79),
  `DM_AUDREN_DUMP=.../ab48.pcm` (83).
- `../runtimes/01006c100ec08000/libdmplay.so` = md5 `c5aced82513c57556a1fb1ac7beba6c2`, 2,317,352 B, 18:04.
- the pack holds **no `log.txt`** - the 13th run has not started; this is a COLD start (18:04 port deleted
  `audren.pcm`, `audren.pcm.1`, the six `frame_*.ppm`, `vk_pipeline_cache.bin`), so "no pipeline N" skips are expected.

The launch protocol handed to the player: listen to the intro narration in full (the only voiced audio - renderer #0 / movie path),
then enter the level promptly; a start-menu sit answers the audio half only, not the magenta half. Moving and attacking are
allowed - standing still is not required. Constraints: stay inside the level window (do not open backpack/map/settings; a frame
that lands on UI is wasted) and keep the character, ideally a monster, on screen. Three minutes is enough and slightly over: the
last armed frame is present 2200, which at the 12th round's 4,800 presents / 172.3 s falls ~75-90 s in, so past ~2 min only grows
the log - the risk is quitting BEFORE present 2200. The raw cap 32 MiB at 128 KB/s is ~262 s, so 3 min cannot overflow it.

What the next session reads, in this order:
1. the arm proof line `audren raw dump (renderer #1): .../ab32.pcm.1 ... 2 channel(s) int16 interleaved, 160 samples per block
   at 32000 Hz (cap 33554432 bytes)` - if it is absent the audio half did not arm and the run only carries the graphics half;
2. the A/B: `ab32.pcm.1` (pre-downmix, pre-clamp, pre-resample) against `ab48.pcm.1` in the SAME second - identical below ~4 kHz
   means the guest's own mix is muddy (not a host fix), a 2-8 kHz or level difference means the host's clamp/resample adds it and
   that is the first provable host audio fix. Measure with `wave` (PCM) / PIL (frames), never by ear, and say plainly that no listening judgement
   was made;
3. the six frames 1920x1080, measured exact pixel values + HSV (never 32-step buckets), for the magenta decision: cast silhouettes
   in solid `c0783a368c9e0aad:7` magenta = geometry and draws fine, fault is texture content -> the recorded magenta plan
   (fold `NVN_TEXTURE_FLAGS_SPARSE` into `cpu_content_tex`'s uncached+compressed group at `gfx_vk_tex.c:578` + `tex_cpu_uncached on`
   in the profile + re-port) is the right move; nothing appearing = geometry/transform, and that plan must NOT be run.

Backup of this file before the entry: `agent/workspace/spec.before-13th-armed.md`.

### 2026-11-26 18:5x the 13th round's run read from the raw files: magenta is present in the level as a lit (1,0,1) family (0.60 % / 1.03 %), the "seen through terrain" report is the probe's own depth-test override, 126 textures are bound and 3 uploaded, the movie path is byte-exact and the game mixer's resample costs ≤0.32 dB - so the recorded magenta plan stands and the audio question closes as "not the host" (status: open - recording only: this round changed no code, no profile row and ran no port; the plan to execute is the one already pending at the 15:48 entry)

Read by a fresh worker from the files themselves. Nothing below is copied from an earlier entry: every number was produced this
round by a script in `evidence/` or `evidence/r13/` and is reproducible from the pack's files. The one number that could not be
re-measured is flagged as such.

#### What armed, and what did not

- `DM_AUDREN_RAW` and `DM_AUDREN_RAW_MAX` are NOT in `nxnative/dm/settings.tsv`, so both draw a `[RED]` line (`log.txt:1`, `:2`)
  - and both still took effect, because `DM_AUDREN_DUMP` reads them: `log.txt:234` (2.217 s, renderer #0: 2 ch int16, 240
  samples/block at 48000 Hz, cap 33554432) and `log.txt:410` (3.009 s, renderer #1: 2 ch int16, 160 samples/block at 32000 Hz,
  cap 33554432). Four dump files exist with the expected sizes.
- `DM_VK_X_FLAT_VS=c0783a368c9e0aad:7` armed: 12 `debugging: vertex shader c0783a368c9e0aad with fragment ...: mode 7 (1 magenta,
  2 no depth test, 4 no blending)` lines, the first at `log.txt:1509` (30.574 s).
- `DM_VK_VATTR_LOG=c0783a368c9e0aad` armed and printed once, at 30.573 s: the VS reads locations 0x3f, six locations with valid
  formats on four distinct non-null buffers - the 12th round's finding re-measured, not inherited.
- `DM_TOUCH_LOG=1` armed (`hle_touch.c:78-84` logs every read that carries a non-zero touch point, capped at 500 lines) and
  printed **0** lines: the guest saw no touch point this run. Not determinable from this evidence whether the player used the
  screen at all; the log says only that no touch reached the guest.
- `DM_WATCH_STALL=5` armed: `crash.c:273-280` starts the watchdog thread when `DM_WATCH` or `DM_WATCH_STALL` is set, and the log
  carries no watchdog or stall-dump line - no thread stalled above 5 s. No crash report, no device-loss line.
- `DM_VK_PIPE_LOG`, `DM_VK_LOG_SPARSE`, `DM_VK_LOG_UPLOADS` and `DM_VK_TEXBIND=all` all produced their lines (pipeline builds,
  `sparse upload`, `upload: serial`, `texbind`), so the environment of the run is the one `env.txt` describes.

#### 1. The magenta verdict (the decision tree, with its caveat)

Probe semantics, read from this fork's source, because the shapes in the frames depend on them:
`gfx_vk_exec_state.inc:94-95` defines 8 flat modes, bit 1 = the flat magenta pixel shader, bit 2 = no depth test, bit 4 = no
blending, `7` = all three. `gfx_vk_exec_pipelines.inc:244-245` swaps the fragment stage for `shaders/flatdbg.frag`, which writes
`vec4(1.0, 0.0, 1.0, 1.0)` to all eight colour targets; `:269` sets `depthTestEnable = depthWriteEnable = stencilTestEnable = 0`;
`:275` sets `blendEnable = 0` with a 0xf write mask. **The `mode 7 ... depth test 1 write 0 func 7` line prints the pipeline key's
own depth state, not the state the override left**: `:248` logs `k->dt/k->dw/k->df`, and the bit-2 override at `:269` is applied
afterwards. So the line is not a contradiction, and mode 7 is a *no depth test, no blending* magenta pass.

Frame numbers (exact RGB triples, 1920×1080 = 2,073,600 px, 4-connected components; script `evidence/frame_magenta13b.py`,
`symptom = family` means R≥120, B≥120, G≤80, `lit` means min(R,B)≥60, G<0.8·min(R,B), (max−min)≥0.35·max):

| present | wall | exact (255,0,255) | family | lit | largest family component |
|---|---|---|---|---|---|
| 700 | 26.848 s | 2,064,759 (99.568 %) | - | - | 246 distinct colours: flat magenta screen (loading) |
| 1000 | 41.72 s | 24,336 (1.174 %) | 24,705 | 26,477 | 24,336 px, bbox x57..212 y882..1037, 156×156, fill 1.00 - a filled square, not a silhouette |
| 1300 | 53.36 s | 0 | 7,328 (0.353 %) | 12,405 (0.598 %) | 5,640 px, bbox x61..166 y164..266, 106×103, fill 0.52 |
| 1600 | 63.46 s | 0 | 13,805 (0.666 %) | 21,256 (1.025 %) | 12,830 px, bbox x1664..1821 y53..212, 158×160, fill 0.51 |
| 1900 | 73.52 s | 0 | - | - | 2,073,011 px pure black (99.969 %), 143 colours: a black/transition frame |
| 2200 | 83.60 s | 0 | 1,165 (0.056 %) | 8,871 (0.428 %) | 523 px, bbox x1881..1919 y924..963, 39×40, fill 0.34 |

Which frames are in-level: 700 and 1900 are not (a flat magenta field and a 99.97 % black field); 1000 is a mostly black frame
with one filled magenta square; 1300, 1600 and 2200 carry the family above. So the tree's condition - magenta present where the
cast is drawn - is met, in three of the six frames, in silhouette-shaped blobs (fill ≈0.5 of the bounding box, not 1.00).

Colour of those blobs: frame 1300 mean rgb 162,64,167, top triples (166,64,170) 636 px, (166,63,170) 477, (165,62,169) 447,
|R−B|≤4 in 77.1 % of the family; frame 1600 mean 166,60,169, |R−B|≤4 in 91.1 %, G/((R+B)/2) = 0.36. That is **one constant
(1,0,1)-like albedo under the game's lighting**, and it is not the probe's raw (255,0,255): zero exact triples appear in the level,
because the cast pipeline is a 5-colour-target MRT (formats 122/64/44/50, depth 129 = D24S8, `gfx_vk_exec_pipelines.inc:241-266`)
and the flat colour goes through at least one more pass before the window.

Caveat, stated plainly: `flatdbg.frag` forces the albedo, so a magenta blob proves that the cast draws execute and land as
model-shaped screen area - it does **not** prove that the game's own shading shows magenta, and it cannot be used to read the
game's occlusion (see 2). The evidence that does not depend on the probe is the upload accounting in 3, and it points at the same
class.

Verdict: magenta present => geometry, vertex attributes and draw calls are fine, and the fault class is texture content. **The
recorded plan may run.** Its exact change, re-read from the tree this round:

- `nxnative/dm/android/gfx_vk_tex.c:579` (the recorded plan says ~578; the exclusion line is 579). Today:
  `if (t->d.flags & ((DM_GAME_TEX_CPU_UNCACHED && f->compressed ? 0 : NVN_TEXTURE_FLAGS_COMPRESSIBLE) | NVN_TEXTURE_FLAGS_LINEAR | NVN_TEXTURE_FLAGS_LINEAR_RENDER_TARGET | NVN_TEXTURE_FLAGS_SPARSE)) return 0;`
  - the SPARSE bit is excluded unconditionally. Fold it into the same profile-gated group as COMPRESSIBLE:
  `if (t->d.flags & ((DM_GAME_TEX_CPU_UNCACHED && f->compressed ? 0 : (NVN_TEXTURE_FLAGS_COMPRESSIBLE | NVN_TEXTURE_FLAGS_SPARSE)) | NVN_TEXTURE_FLAGS_LINEAR | NVN_TEXTURE_FLAGS_LINEAR_RENDER_TARGET)) return 0;`
- the profile row `tex_cpu_uncached: on` for this game (`game.py:159` defaults it to `off`; the generated define is
  `host/gen/01006C100EC08000/game_profile.h:36` = `#define DM_GAME_TEX_CPU_UNCACHED 0`), then re-port.
- Risk that must be measured after it: `cpu_content_tex` still needs `mem_any(t->mem, t->L.size)` (`gfx_vk_tex.c:591`) - non-zero
  storage - and this run's sparse telemetry shows whole blocks of these textures' storage not mapped (`0x10000` / `0x40000` bytes
  `not mapped`, e.g. `log.txt:1264`). If the resident pool reads back as zeros the upload is skipped and the plan shows nothing.
  Verification is one line that does not exist today: `[vk] upload: serial 142 ...`, plus a frame whose magenta share falls to ~0.

#### 2. The "seen through terrain" report is the probe, not the game

The player corrected their own wording: some enemies are normally buried and rise out of the ground, and they were seen as solid
magenta **through** terrain. That is what mode 7 guarantees by construction: bit 2 zeroes `depthTestEnable` (`:269`) and bit 4
zeroes `blendEnable` (`:275`), so the cast pass paints over everything already drawn whatever the depth. The frames agree: the
in-level magenta is a handful of silhouette-shaped components, and their screen area (0.6-1.0 %) is an upper bound on the cast's
coverage, not the game's. The report is CONFIRMED as a probe artifact and can say nothing about the game's occlusion; a run with
`DM_VK_X_FLAT_VS=...:1` (magenta only, depth test kept) is the measurement that would settle occlusion.

#### 3. Textures: bound vs uploaded, this run

`[vk] texbind` names **126 distinct serials**; `[vk] upload:` names **3**: serial 88 (256×256, flags 0x20, virtual pool) and
serial 89 (512×512, flags 0x20, virtual pool) at 23.695 s, and serial 101452 (128×128, nvn 0x9c, flags 0x20, pool
0x5cc0651368) at 216.445 s. **124 bound serials are never uploaded.** Serial 142 - 512×512 nvn format 0x8b, target 1, levels 10,
flags 0x20, pool `0x5d00080d40+0x2f0000` - is bound 11 times from 23.450 s (`log.txt:1144` first) and never uploaded.
`packaged textures: first uploads 0` in every cumulative line, and `the CPU filled it before its first use` appears 0 times.

Why, from the code: `NVN_TEXTURE_FLAGS_SPARSE = 0x20` (`gfx/nvn/include/nvn.h:755`), i.e. every one of those `flags 0x20` lines is
a sparse-flagged texture. But `sparse_tex()` (`gfx_vk_tex.c:305`) tests the **pool** (`nvn_sparse_pool`), not the flag: a
sparse-flagged texture in a resident pool is not "sparse" for `packaged_tex()` (`:596-600`, which returns 0 for it), and
`cpu_content_tex()` excludes the flag outright at `:579`. Net result: no content path at all for that class, and the image is only
prepared (`:455`, `vk_tex_prepare`) - exactly the hole the 15:48 entry named, now with the counter that proves it (124 vs 3).

#### 4. Audio: the A/B the case was waiting for, and what it shows

Renderer #0 (movie): `ab32.pcm` (3,958,784 B) vs `ab48.pcm` (3,960,000 B) - the **whole 3,958,784-byte common prefix is
byte-identical** (md5 equal, 0 differing int16 values); the extra 1,216 B of `ab48.pcm` are the resampler's tail. So on the movie
path the host adds nothing: no gain, no clamp effect, no resampling - the player's ear is hearing the guest's own mix.

Renderer #1 (the game): `ab32.pcm.1` = 42,697 blocks (213.49 s at 32 kHz), `ab48.pcm.1` = 42,702 blocks (213.51 s at 48 kHz) -
5 extra output blocks = the tail, no drift. Cross-correlation of the two over 12,000 input samples finds one constant lag,
**+12 output samples = 0.250 ms**, at t = 27.0 s (0.9940), 60.0 s (0.9609) and 60.5 s (0.9792), unchanged over a ±200-sample
search - i.e. the resampler is a constant delay, not a drifting one.

Band A/B over the only long loud passage (36 windows of 0.512 s from 42.0 s to 60.5 s, both signals decimated to 16 kHz by a box
filter, channel 0), 48 kHz minus 32 kHz: 0-250 Hz −0.00, 250-500 −0.00, 500-1k −0.00, 1-2k −0.02, 2-3k −0.10, 3-4k −0.20,
4-6k −0.26, 6-8k −0.32 dB. Over 121 windows spanning 0-62 s the answer is the same sign and ≤0.33 dB. **The host's clamp and
resample are transparent in the voice band**: a listener cannot call this muddy, and the standing hypothesis of a host audio
defect has no measurable support on either path.

Where the audio actually is (per-second channel-0 RMS >1, of 213 s): `ab48.pcm.1` has 30 non-silent seconds - 21-29 faint
(3.0-19.6, with one burst of 411.1 / 247.8 at 27-28 s), silence 30-41, then **one sustained passage 42-60 s (136.4-321.1)** and
61-62 s dying (15.0, 1.6). `ab48.pcm` (renderer #0) has 13, seconds 0-12 (1169.5, 1262.1, 1151.6, 1368.4, 1271.6, 909.9, 941.4,
685.9, 254.4, 525.6, 723.0, 788.0, 288.7), then silence.

The movie sessions say where those 13 s sit: four `[movie]` sessions, each `Configure (AAC): 2 channels 48000 Hz` -
2.079-10.892 (8.813 s), 10.914-15.325 (4.411 s), 15.339-19.892 (4.553 s), 19.904-23.092 (3.188 s) - plus one video-only session
183.180-188.146 (588×854, no AAC Configure). Renderer #0's dump is audible only in its seconds 0-12 (wall ≈2.2-15.2 s), i.e. in
the first two sessions; the last two dumped pure silence. With the run's block accounting (200 blocks/s) those are the only two
audio passages the run contains.

So, on the six player reports:

- (a) magenta silhouettes in the level: **CONFIRMED in kind** (0.598 % / 1.025 % lit-magenta in silhouette-shaped components at
  presents 1300/1600), but forced by the probe's bit 1, so it proves the casts execute, not that the game shades magenta.
- (b) buried enemies seen through terrain: **CONFIRMED as a probe artifact** (bit 2 and bit 4 above). The player's correction is
  consistent with it.
- (c) their description is coarser than the probes: **agrees with the numbers** - the frames hold a lit 162,64,167-ish family, not
  flat (255,0,255); the description is a good summary of a subtler picture.
- (d) only the voice channel on, so the PCM is not comparable to the 11th/12th dumps: **CONFIRMED** - this renderer is silent for
  183 of 213 s, and its levels (136-321) are 4-10× below renderer #0's (1169-1368); any absolute level comparison across rounds
  is invalid.
- (e) the logo video's BGM sounded normal: **CONFIRMED as a path fact** - that path is byte-exact end to end, so the host cannot
  be responsible for anything heard on it.
- (f) the muddy thing is the voice, the only voiced audio: **NOT DETERMINABLE from these files.** The run holds two candidate
  passages - the movie's 13 s (wall ≈2.2-15.2 s, the two AAC sessions) and the game mixer's sustained 42-60 s (wall ≈45-63 s,
  after the level loaded). One answer from the player settles it: did the narration play while the logos were on screen, or after
  the level appeared? Either answer leaves the same conclusion, because both paths are clean (4).

#### 5. Run health (compact)

5,999 presents shown; 4,821,175 draws; 262,747 passes; 391 pipelines; 28,380 dispatches; 118,577 clears folded; skips: no program
0, no target 0, **no pipeline 588** - and `vk_pipeline_cache.bin` is present, so this is a warm cache and 588 is not the cold
16:48 figure of 617. Longest frame 1447.6 ms at frame 853 (33.85 s); 846 `[longframe]` lines, the next 1051.5 ms (frame 628,
24.43 s) and 911.3 ms (frame 1015, 43.34 s). Driver: turnip Mesa 27.0.0-devel. `[RED]` lines: 5 (the two settings-table typos,
ssl service, vk surface format 0, audio #0's 200 ms silent sink). No crash report, no device loss, no stall dump. The run ends
with a 588×854 video-only session at 183.180-188.146 s and the last texture upload at 216.445 s - the app was still drawing when
the log stopped.

#### Timeline (this entry)

- 18:3x read the pack's files: log 724,496 B, six frames, four PCM dumps; confirmed from `log.txt` which probes armed.
- 18:3x confirmed the flat-mode semantics in `gfx_vk_exec_state.inc:94-95`, `gfx_vk_exec_pipelines.inc:244-275` and
  `shaders/flatdbg.frag` - and that the `mode 7` log line prints the key's depth state, which settles the 12th round's open
  question about that line.
- 18:4x wrote and ran `evidence/frame_magenta13b.py` (pure python, no PIL): exact triples, family/lit masks, 4-connected
  components with bounding boxes and fill factors, per frame.
- 18:4x wrote and ran `evidence/aud_ab13.py` (pure python FFT, Hann, band energies) and the box-decimated averaged comparison;
  cross-correlation at three points to pin the resampler's delay.
- 18:5x byte-compared `ab32.pcm` against `ab48.pcm` (identical over 3,958,784 B) and counted bound vs uploaded serials (126 / 3).
- 18:5x re-read the plan's edit point in the tree: the exclusion is `gfx_vk_tex.c:579`, `NVN_TEXTURE_FLAGS_SPARSE = 0x20` is
  `nvn.h:755`, `sparse_tex()` is `:305`, `packaged_tex()` is `:596-600`, and this game's `DM_GAME_TEX_CPU_UNCACHED` is 0 in
  `host/gen/01006C100EC08000/game_profile.h:36`.
- 18:5x numbers kept in `evidence/r13/entry13-numbers.txt`; scripts in `evidence/`; no code, no profile row, no port.

Not done, deliberately: no edit at `gfx_vk_tex.c:579`, no `tex_cpu_uncached` row, no re-port (the plan is the player's to confirm),
no resampler tap change, no gain row, no `SetAudioOutVolume`, and no listening judgement anywhere - every claim above is a number
from a file.


### 2026-11-26 19:06 the 14th round, audio track (parked as `evidence/audio14.md`, MERGED here verbatim): diagnosis only - the in-game voice's 3.5 kHz wall, the candidates that survive it, and the two probes (P1 `DM_CODEC_LOG`, P2 `DM_AUDREN_MIX`) that localise it between the decode, the guest's submix/effects and the sink

Merge note (2026-11-26 20:1x, 17th round): this entry was written at 19:06 and held back in `evidence/audio14.md` only because
another agent was writing this file at that moment; its content is reproduced below **unchanged**, heading levels included (it was
written as a standalone file, so its own `# 14th round …` title line stands as the first line of this section). It sits here in
chronological order: written 19:06, before the magenta entry that starts at 19:24. Round 17 executed its P1 and P2 (see the entry at
the end of this section); its P3 rows are armed again for the same run and its 48 kHz lever (section 5) is still unexecuted, on purpose.

# 14th round — the in-game voice sounds muddy (renderer #1)

**Status: diagnosis only. No code, no profile, no env.txt, no port, no launch was changed or made in
this round. Nothing was appended to `spec.md`** (another agent is writing the magenta entry there);
this file is the entry to merge.

Why this file and not `spec.md`: a concurrent append would interleave two records. Everything below
is what would have gone into `spec.md` under "## Runtime problems", plus the probe plan.

Sources this round used, and their provenance:

| what | where |
|---|---|
| 13th-run log (the source for everything cited as `log:`) | `evidence/r13/log.txt` (copy taken before the re-port; same bytes as the pack copy at copy time) |
| renderer #0 sink-input dump, 48 kHz stereo int16 | `evidence/r13/ab32.pcm` (3,958,784 B = 989,696 frames = 20.62 s) |
| renderer #1 sink-input dump, 32 kHz stereo int16 | `evidence/r13/ab32.pcm.1` (27,326,464 B = 6,831,616 frames = 213.49 s) |
| renderer #0 host output, 48 kHz stereo int16 | `evidence/r13/ab48.pcm` (3,960,000 B) |
| renderer #1 host output, 48 kHz stereo int16 | `evidence/r13/ab48.pcm.1` (40,994,816 B) |
| host sources | `$NX2A_REPO/nxnative/dm/host/hle_audren.c` (605 lines), `hle_codec.c` (107), `hle_audio.c` (524) |
| game binaries (static scan) | `$NX2A_HOME/../work/01006C100EC08000_build/extract/v0/ExeFS/{main,sdk,subsdk0}` |

The live pack (`ports/MinecraftDungeons-data/`) was **not** read this round: the re-port deletes
`log.txt`, the PCM files and the frames and resets `env.txt`.

New analysis scripts (pure Python, no numpy/PIL), both re-runnable:

* `evidence/aud14_bw.py <file> <rate> <start s> <dur s> [label] [band]` — Hann/radix-2 FFT band table,
  RMS, peak, crest, DC, L/R correlation, band shares.
* `evidence/aud14_perSec.py <file> <rate> <t0> <t1> [tag]` — per-second RMS and 10-band shares.
* `evidence/aud14_f0.py <file> <rate> <sec>...` — 250 Hz band table of one second plus an
  autocorrelation F0 estimate, and (with no arguments) a self-test of the FFT chain.

The analysis chain was **verified against a synthetic signal** before its numbers were trusted: a pure
1500 Hz tone at 32 kHz puts 83.33 % in the 1250–1500 Hz band and 16.67 % in 1500–1750 Hz (the tone sits
on the band edge) and >325 dB everywhere else; a 1500 Hz + 13500 Hz pair puts 41.67 % in each of those
two bands and >320 dB elsewhere. So the notches reported below are in the signal, not in the analysis.

---

## 1. The question this round had to answer

The muddy passage is in the level, i.e. **audren renderer #1** (the game's mixer: `log:399`
`rate 32000 samples per frame 160 mix buffers 4 submixes 1 voices 64 sinks 1 effects 3`), not renderer
#0 (the movie path: `log:224` `rate 48000 … mix buffers 2 … voices 4 … effects 0`, which the player
says sounds normal). Two questions follow:

* **Q1 — who supplies the voice PCM?** If the host decodes it (`hle_codec.c` substitutes the SDK
  software Opus decoder for `nn::codec::HardwareOpusDecoder`), the host controls the gain, the format
  and the rate of what the game mixes, and a defect there is a host fix.
* **Q2 — where is the mud in the chain?** Downstream of the sink input, upstream of it (inside the
  guest's own DSP/mixer), or in the voice data before it is mixed.

## 2. Candidates and their ruling

### C1 — the host decodes the in-game voice, and the swap colours it — **NOT DETERMINABLE**

What the host does, exactly (`hle_audren.c`/`hle_codec.c`):

* `hle_codec.c:7` forces `_ZN2nn5codec19HardwareOpusDecoderC1Ei`; `:29` forces
  `InitializeHardwareOpusDecoder`; `:48` forces `DecodeOpusInterleavedWithHardware`; `:58`, `:74`, `:99`
  the multistream versions. All of them route to the SDK's *software* `OpusDecoder`.
* The substitution keeps the semantics: the work-buffer size question is answered for the software
  decoder (`hle_codec.c:21`, `:25`, `:62`, `:70`), so the game allocates enough; the decode call passes
  every argument through unchanged (`hle_codec.c:50`: `size_t *, int *, int16_t *, size_t, const void *,
  size_t`); the only argument dropped is the hwopus `option` word (`hle_codec.c:31` `(void)option;`),
  which is the "must be 0" field in the hwopus contract and is treated as default by both decoders.
* The software decoder state is a host block per game object (`hle_codec.c:32` `calloc(1,
  SOFT_OPUS_STATE)` + `objmap_put`), found again by `opus_soft` (`hle_codec.c:20`). So a decoder the
  game opens and then decodes on finds the same state: the object is 0x30 bytes against the game's
  0x40-byte allocation (`hle_codec.c` comment block, lines 16–19), i.e. nothing overflows.

So *if* hwopus is on the in-level path, the swap is faithful by construction and adds no gain, no
rate change and no format change. **Whether it is on the path is not measured.** The static scan does
**not** settle it and must not be quoted as if it did:

* `grep -ac '_ZN2nn5codec'` = 0 in `main` (61,736,282 B), `sdk` (5,307,349 B) and `subsdk0`
  (3,557,379 B); `HardwareOpusDecoder` = 0 in all three; `Opus` occurs 8 / 7 / 6 times (e.g. `main
  @0x2dc1dc2 'OpusBehavior'`, `sdk @0x3e1f53 'GOpusn3DWith4'`, `subsdk0 @0x2f86e1 'OpusSeekPreRoll*1'`),
  and `libopus` once in `main` and once in `sdk`.
* **That scan is worthless as a negative test**: `grep -ac '_ZN2nn5audio'` is *also* 0 in all three
  files, and `nn::audio` is certainly on the path — the game opens renderer #1 through it (`log:399`
  is the host's hook of `_ZN2nn5audio17OpenAudioRenderer…`, `hle_audren.c:251`). NSO relocations carry
  no names, so "0 name strings" says nothing about which SDK classes are called.
* The only hints left are soft: `main` carries Unreal Engine build paths (`D:\BuildAgent\work\…`) next
  to `OpusBehavior`, `AudioMixer`, `ESubmixEffect`, `Reverb` and `libopus`, i.e. an in-engine Opus
  decoder configured by the engine. That suggests the engine decodes its own voice and hwopus is off
  the path — but "suggests" is all it is.

Deciding probe: **P1** (§4).

### C2 — the host's sink stage colours the 2-channel mix — **RULED OUT**

Renderer #1's DeviceSink names two inputs: `log:409` `DeviceSink inputs 2 (0 1 …) rate 32000`. With
`nin = 2`, the host's processing in `hle_audren.c` is:

* `:411` reads `nin` from the sink body (`+0x130`); `:420` `ch[j] = mix + (size_t)in[j] * samples` — the
  two guest mix buffers, read directly.
* `:426–428` the 6→2 downmix (front/centre/LFE/back Q15, coefficients at `:423`) needs `k >= 6`; **with `k = 2` it never runs**.
  `:429` is the whole of the host's channel work: `else { l = ch[0][s]; r = k > 1 ? ch[1][s] : l; }`
  — a plain copy, no gain, no coefficient.
* `:435` clamps to int16. Measured peak in the passage is 2602 (§3), so the clamp never bites.
* `:432` `nout = rate == 48000 ? samples : up_3_2(...)`; the 3:2 resampler is the only spectral work the
  host does, and round 13 measured it: +12 samples (0.250 ms) of lag, correlation 0.994/0.961/0.979
  between `ab32.pcm` and `ab48.pcm`, band deltas 0.00 / −0.10 / −0.20 / −0.26 / −0.32 dB from 1 to
  8 kHz (`evidence/r13/entry13-numbers.txt`). Also, for the movie path `ab32.pcm` and `ab48.pcm` are
  bit-identical (3,958,784 B, same md5, 0 differing int16), which independently proves the sink-stage
  path introduces nothing.

So nothing between the guest's mix buffers and the phone speaker adds a gain, a filter or a channel
change for renderer #1. **The mud is in the guest's mix already** (`ab32.pcm.1` = `raw_out`, taken at
`hle_audren.c:421`, before anything the host does).

### C3 — an offset, a format or a stereo/delay defect — **RULED OUT (measured)**

On `r13/ab32.pcm.1`, 42.000–60.000 s (576,000 frames):

* DC offset L −0.18, R −0.17 LSB → no int16/float or misaligned-sample error.
* L/R correlation +0.999 over the window; in 45–49 s the best integer lag of R against L is **0 samples**
  (0.000 ms, r = 0.998634, the same as r at lag 0), 7.04 % of the 576,000 sample pairs are identical,
  max `|L−R|` = 110 against peak 2602. So the voice is centred and there is no inter-channel delay —
  a mono sum on a phone speaker cannot produce a comb notch here.
* Waveform is normal quantised audio, not sample-and-hold: second 45 has 4.3 % of adjacent samples
  equal (runs of max 6), 308 of 32,000 samples zero; second 49 has 2.8 % and 318 zeros.
* Level is sane: RMS 233.33 (−42.9 dBFS), peak 2602 (−22.0 dBFS), crest 11.15 — quiet, but quiet is
  what the mute-SFX settings and the previously measured renderer-#1 levels (136–321 vs the movie
  path's 1169–1368) already say (`log:434` `renderer #1 rendered 200 frames, 0 of them not silent`,
  `log:4528` `12000 frames, 5124 of them not silent`).

### C4 — the guest's mix is fine and the phone/sink loses the top end — **RULED OUT for the sink**

The dump is the sink's *input*, and the sink's input is what is played after the (measured transparent)
host path. Whatever is dull in `ab32.pcm.1` is already dull before the host sees it. Also the file is
not band-limited overall: content runs to 15.75 kHz (§3), so the capture is not truncated or filtered.

### C5 — the mix is dull but the *voice* is not (or the reverse) — **NOT DETERMINABLE from these files**

The passage measured (500 Hz bands, 42–60 s, `aud14_bw.py`): peak band 500–1000 Hz (20.66 % of the
energy), 1000–1500 Hz 14.43 %, 1500–2000 Hz 18.62 %, **2000–2500 Hz −25.88 dB / 0.05 %**, 2500–3000 Hz
8.52 %, 3000–3500 Hz 6.15 %, **3500–4500 Hz −32 to −35 dB**, 4500–5500 Hz ≈ 0.00 %, 5500–6000 Hz
4.00 %, 6000–6500 Hz 8.60 %, 6500–7000 Hz 9.39 %, 7000–10000 Hz 0.00–0.10 %, 10000–11500 Hz −56 to
−64 dB, 11500–12000 Hz 0.12 %, 12000–12500 Hz 2.24 %, 12500–13000 Hz 2.35 %, 13000–13500 Hz 1.18 %,
then falling; 95 % of the energy below 13 kHz, 99 % below 14.5 kHz; the first band 40 dB below the peak
is at 10 kHz.

Per single seconds the picture is sharper, and this is the part that matches what the player hears.
`aud14_f0.py` 250 Hz table, second 45 (the most voice-like second of the passage — 89.5 % of its energy
in 0.5–2 kHz, and the only second whose F0 estimate is not pure noise):

```
1250-1500 Hz   0.00 dB   58.18 %      1000-1250 Hz  -23.17 dB   0.28 %
500-750         -4.80 dB  19.27 %      750-1000      -13.27 dB   2.74 %
1500-1750       -6.97 dB  11.68 %      1750-2000     -27.93 dB   0.09 %
2000-2250      -39.42      0.01 %      2250-2500     -45.17      0.00 %
2750-3250      -14.4..-14.7  4.09 %   3250-3500     -34.59      0.02 %
3500-3750      -46.88      0.00 %      3500-11500    -40 .. -75  ≈ 0.00 %
12000-15750    -24 .. -30  0.1-0.2 % each band
```

and second 53 peaks at 500–750 Hz (66.09 %) with the same dead 3.5–11.5 kHz and live 12–15.75 kHz.
The 500 Hz cross-check of the same second (`aud14_bw.py … 45.0 1.0`) agrees: 500–1000 40.39 %,
1000–1500 36.45 %, 1500–2000 12.66 %, 2000–2500 0.01 %, 2500–3500 6.05 %, 3500–4000 −40.9 dB,
4000–5500 −46 to −51 dB, 5500–7000 −19 to −23 dB, 7000–10000 −34 to −40 dB.

Read as a whole: seconds that carry the voice have a **block of energy at 0.5–1.75 kHz, a second block at
2.75–3.5 kHz and then a hard cutoff — nothing from 3.5 kHz to 11.75 kHz** — which is what a voice with
no sibilance and no air sounds like, i.e. "muddy". The 12–15.75 kHz band that *is* alive is
**broadband and flat** (−24 to −30 dB, 6 dB spread) and does not track the 0.5–4 kHz content's 45 dB
dynamic range at the mirrored frequencies, so it is not an upsampling image of the voice and not the
voice's own top end: it behaves like a separate broadband element (percussion/ambience), and its share
per second swings from 0.6 % (second 53) to 31.8 % (second 47), which is content, not a constant hiss.

What cannot be separated: `nin = 2` means the sink input is the **whole program mix** (music + voice +
ambience) after 3 effects and 1 submix (`log:399`). The dump therefore cannot say which part of that
cutoff belongs to the voice. Marking it: **the voice's own spectrum — not determinable from
`ab32.pcm.1`.**

The pitch check also does not decide a rate error: F0 estimates are 372 Hz (r = 0.667) in second 45,
381 Hz (r = 0.498) in 49 and 128 Hz (r = 0.359) in 53. The last two are below the periodicity threshold
and the first is a mixed signal, so a "source played 1.5× slow (48k→32k)" defect is neither shown nor
excluded by pitch. Note that such a defect would be audible as a *deeper, slower* voice, which is not
what the player described.

### C6 — the renderer's 32 kHz rate forces the guest's per-voice resampling — **SURVIVES, and is the only host lever**

`log:399` renderer #1 runs at 32 kHz with 160 samples/frame; the movie path runs at 48 kHz
(`log:224`). Voice assets in this kind of game are typically 48 kHz. At a 32 kHz mixer output, every
voice the SDK mixes from a 48 kHz source has to be rate-converted *inside the guest's DSP*, and at
48 kHz it would not be converted at all. If the voice is dull exactly because that conversion is
happening, then it is dull in a way that only the renderer rate can change — and the rate is chosen by
the host: `hle_audren.c:32` `cpu_manual()` copies the game's parameter and rewrites only device and
mode, so the host is one line away from also rewriting `rate` (+0) and `samples per frame` (+4).

This is a *hypothesis with a cheap test*, not a finding: nothing measured this round shows the guest's
per-voice converter to blame, and the host never sees that conversion. What makes it worth testing is
that it is the only change a host fix could make that affects the voice's timbre at all.

### C7 — an effect or submix colours the voice — **UNMEASURED, probe P2**

Renderer #1 has 1 submix and 3 effects (`log:399`), and its first frame carries 11 commands of 7
distinct IDs (`log:408` `4×4 7×2 11×1 13×1 16×1 19×1 21×1`, 13 = the DeviceSink). The voice may be
rendered into the submix buffer (one of renderer #1's 4 mix buffers, of which the sink reads only 0 and
1 — `log:409`) and passed through a biquad/delay before it reaches the sink. A delay/flanger or a
steep biquad there would produce exactly a "hollow/muddy" voice. Nothing in the dump can see the
per-buffer split; P2 can.

---

## 3. Numbers, with the command that reproduces each

```
python3 evidence/aud14_bw.py R13/ab32.pcm.1 32000 42 18 "in-level mix, 42-60 s" 500
python3 evidence/aud14_bw.py R13/ab32.pcm  48000  2 10 "movie path, 2-12 s" 1000
python3 evidence/aud14_perSec.py R13/ab32.pcm.1 32000 20 63
python3 evidence/aud14_f0.py R13/ab32.pcm.1 32000 45 49 53
```
(`R13` = `evidence/r13`; the self-test runs with `python3 -` and the FFT part of `aud14_f0.py`.)

* Renderer #1, 42–60 s: RMS 233.33, peak 2602, crest 11.15, DC L −0.18 / R −0.17, L/R +0.999.
* Renderer #0, 2–12 s (player: sounds normal): RMS 921.12, peak 4653, crest 5.05, L/R +1.000,
  0–1000 Hz 92.63 % of the energy, −14.15 dB at 1–2 kHz, −19.54 at 2–3 kHz, −27.75 at 4–5 kHz,
  −33.42 at 7–8 kHz, −34 to −35 at 8–10 kHz, −37 at 10–12 kHz, −41.43 at 12–13 kHz, falling to
  −61.57 dB at 23–24 kHz; first band 40 dB below the peak at 12 kHz.
  The movie path is *more* bass-heavy than the voice passage in absolute terms; the comparison that
  matters is that the movie path is **continuous** up to 12 kHz while the voice seconds are **empty**
  from 3.5 to 11.75 kHz.
* Per-second (`aud14_perSec.py`, 20–63 s): 21 → 4.4 RMS, 25 → 4.0 (20.9 % at 11–16 kHz),
  **27 → 459.5** (0–250 Hz 23.5 %, 6–8 kHz 32.0 %), **28 → 260.8** (0–250 Hz 85.0 %),
  29 → 31.8 (0–250 Hz 91.6 %), 30–40 → 0.0. The level comes up in stages; the whole passage is
  covered by `log:434`, `log:4528`.

---

## 4. Probes — exact placement, exact rows (nothing armed this round)

`env.txt` will be reset by the re-port, so these rows must be written back before the next launch.
The pack is `ports/MinecraftDungeons-data/`; replace `PACK` below with
`/data/user/0/com.nx.android/files/ports/MinecraftDungeons-data`.

### P1 — `DM_CODEC_LOG` (decides C1: is the voice host-decoded, at what rate and channel count)

Placement: `hle_codec.c`, one `getenv` looked up once, one `LOG` in `h_codec_HwOpusInit` (after line 31,
printing `rate`, `ch`, `option`) and one in `h_codec_HwOpusDecode` (after line 50, printing the
requested `out_size`, the returned `out_rate`, `out_ch`, the encoded `size` and the first 8 bytes of the
packet in hex), plus the same two in the multistream pair if they fire. Bounded: 20 lines, then quiet.
Cost: nothing at run time, one log line per decoder open.

```
DM_CODEC_LOG=1
```

What it decides: any line at all in the 42–63 s window means hwopus *is* the in-level voice decoder, and
then the printed `rate`/`ch`/`out_rate` compared with `log:399` (32 kHz mixer) says whether the guest
has to convert (C6). No line at all in that window, while the engine is running, kills C1 for the
in-level path and lands the whole chain in guest code.

### P2 — `DM_AUDREN_MIX` (decides C5 and C7: which mix buffer holds the voice, and its own spectrum)

Placement: `hle_audren.c`, in `capture()`, right beside the existing `raw_out` call at `:421` — the
place already has `mix` (`:383`, the command list's mix-buffer base at `cl + 8`), `samples` (`:382`),
`rate`, the renderer index `ri` and the per-renderer state in `rend_t` (`:110` is where `raw_on`/`rf`
live; add `mixon`, `mixf[4]`, `mixnb` there). For `i = 0..3`, write `samples` int32 values of
`mix + i * samples` per frame to `PACK/mix<i>.pcm.<ri>`, int32 (keep the guest's own 32-bit values —
one of the questions is whether the buffer holds values above int16 range), capped like
`DM_AUDREN_RAW` (a new `DM_AUDREN_MIX_MAX`, default 33,554,432 B per file, then close). Renderer #1
names 4 mix buffers in its parameter (`log:399`); if a later game names fewer, skip the empty ones.

```
DM_AUDREN_MIX=PACK/mix
DM_AUDREN_MIX_MAX=33554432
```

What it decides: `mix0.*`/`mix1.*` must reproduce `ab32.pcm.1` bit-for-bit (sanity check that the
probe reads what the sink reads). If one of `mix2`/`mix3` carries the voice alone, its band table says
whether the *voice* is the narrowband element or the music is. Then, with P1, the chain is localised:
voice data → (guest mixer/submix/effects) → sink.

### P3 — the level that would be kept for a normal diagnosis run (13th round, unchanged)

```
DM_AUDREN_RAW=PACK/ab32.pcm
DM_AUDREN_RAW_MAX=33554432
DM_AUDREN_DUMP=PACK/ab48.pcm
```

Note: `DM_AUDREN_DUMP` truncates its file at open, so it overwrites the previous run's PCM — that is
why round 13 archived the four files into `evidence/r13/` first. Keep doing that. `DM_AUDREN_RAW` and
`DM_AUDREN_RAW_MAX` are still absent from `nxnative/dm/settings.tsv` (the two `[RED]` lines at
`log:1`/`log:2`), and they still took effect — the dump code reads them from the environment directly.
Not a cause, and not worth changing this round.

**Nothing is armed now.** None of the above was written to `env.txt` this round.

---

## 5. Proposed fix — pending approval

### (status: pending approval) — renderer rate: let the game's mixer run at 48 kHz so no voice is rate-converted

**Symptom.** In-level voice (renderer #1) sounds muddy: measured as a hard cutoff above ~3.5 kHz with a
block of energy at 0.5–1.75 kHz and a second at 2.75–3.5 kHz in the voice-carrying seconds, while the
movie path (renderer #0, 48 kHz) is continuous to 12 kHz.

**Cause (as far as it is established, and what is not).** The host adds nothing to this path: the
sink takes 2 channels, so the 6→2 downmix never runs and `hle_audren.c:429` copies the guest's mix
unchanged; the int16 clamp never fires (peak 2602); the only host filter is the 3:2 resampler, measured
flat within 0.32 dB to 8 kHz in round 13. So the mud is in the guest's own mix. Two things that could
put it there are still open: the guest's per-voice 48 kHz → 32 kHz conversion at a 32 kHz mixer (C6,
unmeasured) and an effect/submix on the voice path (C7, unmeasured). The host does not decode the voice
until P1 says so.

**Proposed change (one line's worth, `hle_audren.c:32`).** In `cpu_manual()`, after the existing
device/mode rewrite, when a `DM_AUDREN_RATE` row is set, also rewrite the rate and the samples per frame
of the host's copy of the parameter: `rate 48000`, `samples per frame 240` (5 ms, the same block length
the game already asks for: 160 at 32 kHz). Everything downstream already handles 48000
(`hle_audren.c:416` `FRAME_MAX`, `:432` no resample at 48 kHz, `:417` accepts 32000/48000), and the
work-buffer question is asked of the SDK with the *host's* parameter (`hle_audren.c:251`
`cpu_manual(p, param)`, then `:256`–`:257` `size(p)` / `ar_service_work_size(p)`), so the size follows.
Nothing else changes.

Row for that run:

```
DM_AUDREN_RATE=48000
```

(plus P3's dump rows; keep the existing `DM_AUDREN_RAW` so both runs are comparable).

**Why it is worth a launch.** It is the only host-side change that can alter the voice's timbre at all,
it costs one env row and no code churn once the hook exists, and its outcome is unambiguous either way:
the same level, same passage, and `ab32.pcm.1` band table compared with this round's.

**Risk, stated plainly.** The guest's DSP then runs 1.5× the samples per second: `log:709` shows
renderer #1's render time at 0.07–0.12 ms mean / 0.31 ms max against a 5 ms budget with 64 voices and
3 effects, so 1.5× leaves a wide margin; but if a voice pool or an effect is configured for 32 kHz in a
way the SDK does not rescale, the level's audio could break (a wrong biquad/delay would be audible as a
different artefact). If it breaks, the row goes away and nothing else has changed.

**What counts as fixed.** The player listens to the same passage, and this round's table is repeated on
the new `ab32.pcm.1`: cutoff moves from ~3.5 kHz to ≥8 kHz, the 0.5–1.75 kHz block no longer carries
~90 % of the energy, and the player's ear agrees. **What counts as not fixed:** the table unchanged —
then the rate is not the cause, the voice is dull by content or by an effect, and P2 decides the next
step.

**What I would not do before that launch:** no change to the sink, no change to `hle_codec.c`, no
volume or mixer change. The measurements above exclude them.

---

## 6. What the player has to do, and what remains open

1. Nothing was changed this round. The entry above is a plan, and it needs the player's confirmation.
2. Order that costs the fewest launches: **P1 + P2 in one run** (they need code, no behaviour change),
   then **the 48 kHz experiment** in the next run. P1 and P2 together decide C1, C5 and C7 in a single
   pass; only if they come back "voice is host-decoded and its own buffer is already narrowband" does
   the fix move to `hle_codec.c`.
3. Still open, in order of what would be needed: whether hwopus is on the in-level path (P1), which
   buffer holds the voice and whether *that* is narrowband (P2), whether the 32 kHz mixer's per-voice
   conversion is the cause (the 48 kHz experiment).
4. Not determinable from the 13th run's dumps, and not to be claimed: the voice's own spectrum, and the
   pitch/rate of the voice source.

---

### 2026-11-26 19:24 the 14th round, the magenta FIX EXECUTED: `SPARSE` joins the profile-gated content group and `tex_cpu_uncached on` is in the profile; the runtime is rebuilt and compiled with the switch in - the run that has to show the cast is the player's (status: open - the fix is IN the build, NOT yet verified at runtime)

Symptom: the character and the monsters draw as the ASTC error colour - a lit (1,0,1) family, 0.598 % of the level frame at present
1300 (53.36 s) and 1.025 % at 1600 (63.46 s) - with everything else correct. 126 texture serials are bound in a run and 3 are
uploaded; serial 142 (512x512, nvn 0x8b, 10 levels, flags 0x20 = `NVN_TEXTURE_FLAGS_SPARSE`, resident pool `0x5d00080d40+0x2f0000`)
is bound 11 times from 23.450 s and never uploaded.

Cause (settled in the 13th round; not re-derived here): `cpu_content_tex()` excluded `NVN_TEXTURE_FLAGS_SPARSE` unconditionally, in
the same test but outside the `DM_GAME_TEX_CPU_UNCACHED` group, so a block-compressed sparse-flagged texture in a resident pool that
already holds its data had no content path at all; `packaged_tex()` (:599) rejects the same class for a different reason
(`sparse_tex()` tests the pool, not the flag), `nvn_ft_written()` needed a profile row this game lacks, and the profile had no
`tex_cpu_uncached` row.

What changed - two edits, nothing else:

1. `nxnative/dm/android/gfx_vk_tex.c`, `cpu_content_tex()`.
   Before (:579, one line, no comment of its own):

       if (t->d.flags & ((DM_GAME_TEX_CPU_UNCACHED && f->compressed ? 0 : NVN_TEXTURE_FLAGS_COMPRESSIBLE) | NVN_TEXTURE_FLAGS_LINEAR | NVN_TEXTURE_FLAGS_LINEAR_RENDER_TARGET | NVN_TEXTURE_FLAGS_SPARSE)) return 0;

   After (:582, with a 3-line comment at :579-581 that names this game and its counters):

       if (t->d.flags & ((DM_GAME_TEX_CPU_UNCACHED && f->compressed ? 0 : (NVN_TEXTURE_FLAGS_COMPRESSIBLE | NVN_TEXTURE_FLAGS_SPARSE)) | NVN_TEXTURE_FLAGS_LINEAR | NVN_TEXTURE_FLAGS_LINEAR_RENDER_TARGET)) return 0;

   `NVN_TEXTURE_FLAGS_SPARSE` = 0x20 (`gfx/nvn/include/nvn.h:755`). The existing COMPRESSIBLE comment above it was kept as it was;
   the new comment says why the flag is gated the same way (it says the storage may be mapped in parts, not that the GPU wrote it)
   and what it cost this game (124 of 126 bound serials never uploaded, the cast drawn as the ASTC error colour). The whole file is
   in `files/nxnative/dm/android/gfx_vk_tex.c` (md5 `1c3a3252cf613b45787ce320f39483f1`); before-copy
   `evidence/r14/gfx_vk_tex.c.before` (md5 `300e29983d8ff7dfa32d5c5858e19664`).
2. The profile: row `tex_cpu_uncached<TAB>on` after `small_vpool_sparse<TAB>on`, with a 3-line comment above it, in the three copies
   the porter can reach:
   - `ports/MinecraftDungeons-data/profile/01006C100EC08000/game.tsv` lines 44-47 - this is the candidate `find_profile()` returns
     **first**, and the one this rebuild compiled from;
   - `work/01006C100EC08000_build/profile-mem/01006C100EC08000/game.tsv` lines 44-47;
   - `work/01006C100EC08000_build/profile/01006C100EC08000/game.tsv` lines 43-46 (the one the plan named first).
   All three had to carry it: `find_profile()` (`porter/runtime_update.py:121-139`) takes the first candidate whose fingerprint
   matches the pack's `profile_h`, so a single edit would have let the compile fall through to an unedited copy and the switch would
   have stayed 0. `game.py:159-160` validates the value (on/off only) and `game.py:219` compiles it to
   `DM_GAME_TEX_CPU_UNCACHED`. Before-copies: `evidence/r14/game.tsv.before-packcopy` (`a88783b2…`, 2,738 B),
   `evidence/r14/game.tsv.before-profile-mem` (`a88783b2…`), `evidence/r14/game.tsv.before` (`b43e2d01…`, 2,608 B - the older mem
   tail); after-copy in `files/_profile/01006C100EC08000/game.tsv` (`b9475250…`, 3,258 B), before-copy in
   `orig/_profile/01006C100EC08000/game.tsv`.

Rebuild (the game's files are gone, so no full re-port - this is a host + profile change):

    cd $NX2A_REPO && python3 -m porter rebuild-runtime /data/user/0/com.nx.android/files/ports/MinecraftDungeons-data --allow-profile-drift --progress lines

`evidence/r14/rebuild.log`, 9 lines, **exit 0**:
- `[RED] The profile has no ue_malloc.tsv or fps_locks.tsv anywhere (pack copy, build workspace, imported profiles): a rebuilt UE
  runtime would run without its allocator and crash at boot.` - **pre-existing, not caused by this change**: this profile has never
  carried those tables (the 18:04 rebuild had the same profile, and the 18:21 run on that build reached gameplay with 5,999 presents
  and 4,821,175 draws). Recorded, not acted on.
- `Profile staged: android.tsv, bf_want.tsv, game.tsv, pso_manifest.tsv, shader_facts.tsv, shader_map.tsv, shader_map.tsv.conflicts.tsv, shader_pairs.tsv`
- `The game profile changed since this pack was built. Rebuilding the runtime with the current profile.`
- `compiled 204 sources, 0 failed` / `linked …/host/libdmplay.so` / `stripped …: 2263 KB` / `Runtime updated: …`.

Verified after the rebuild:
- **The switch is compiled in.** `game_profile.h` generated from the very profile the rebuild compiled
  (`evidence/r14/game_profile.h.after`): line 36 `#define DM_GAME_TEX_CPU_UNCACHED 1`, line 19 `#define DM_GAME_SMALL_VPOOL_SPARSE 1`,
  line 9 `#define DM_GAME_MEM_RESERVE 0x16a8000000ull` (the 2.00 GiB-heap row is still there). `build.json`'s `profile_h` went from
  `0de0ae142a152b010dd68e3638118020a72d477f61e1801d83d5f3361ae1d0ac` to `12285299acdf9a215b3036bcf22c9971e1faa011a3bfd0bf0f66dafd5be93568`,
  and the pack's own `profile/game.tsv` is now the staged copy this rebuild wrote back (verified byte-identical to the edited file:
  `b9475250…`). Note for whoever greps next: the two `host/gen/01006C100EC08000/game_profile.h` files still on disk (in
  `nxnative/dm/host/gen/` and `work/01006C100EC08000_build/android/host/gen/`, both 17:58) still say `0` - they are the 18:04 port's
  artifacts; `rebuild-runtime` compiles in a scratch folder and does not rewrite them. They are not evidence of this build.
- **The runtime library is new**: `runtimes/01006c100ec08000/libdmplay.so` md5 `d68c1a244df719d33cbf997e057f648a`, 2,317,400 B,
  19:24:13 - it differs from the old `c5aced82513c57556a1fb1ac7beba6c2`, 2,317,352 B, 18:04 (+48 B: the code change is one constant
  folded into a mask; the 3 comment lines compile to nothing). `build.json` `player_api_revision` 8, `no_lsfg` false.

Probes, re-armed for the verification run: **`env.txt` was not reset by this rebuild** - it is 9,299 B, mtime 18:45, i.e. the state the
13th round's disarm left, and the rebuild does not write it. It already carries every row this verification needs and none that hides
the game:
- kept/armed: `DM_VK_LOG_UPLOADS=1` (the `[vk] upload: serial 142 …` line and the bound-vs-uploaded count), `DM_VK_SHOT=700,1000,1300,1600,1900,2200`
  (the frames the magenta share is measured on), `DM_VK_TEXBIND=all`, `DM_VK_LOG_SPARSE=1` (the `not mapped` counters), `DM_VK_PIPE_LOG=1`,
  `DM_VK_VATTR_LOG=c0783a368c9e0aad`, `DM_VK_TRACE_PASS=-2`, `DM_VK_LIST_AT=1300#2`, `DM_WATCH_STALL=5`, `DM_YIELD_WATCH=12000`,
  `DM_TOUCH_LOG=1`, `DM_VK_MT_REPLAY=1`, `DM_LANG=zh-Hans`.
- left OFF (absent from the file, checked by key): `DM_VK_X_FLAT_VS` (the flat-colour probe - this run has to show the game as it really
  is, not magenta by construction), `DM_AUDREN_RAW`, `DM_AUDREN_RAW_MAX`, `DM_AUDREN_DUMP` (they truncate their file at every launch,
  and audio is not what this run measures).
Nothing was added, so nothing can grow the log unexpectedly.

Risk carried forward, unchanged and to be measured first: after this edit the upload still has to pass `mem_any(t->mem, t->L.size)`
(`gfx_vk_tex.c:594`) - non-zero storage. The 13th run shows the resident sparse pools partially unmapped (`log.txt:1264`:
`0x10000 bytes not mapped (again)` beside serial 88's sparse upload). If the resident pool holding serial 142 reads back as zeros,
`cpu_content_tex` returns 0, nothing uploads, and the frame share stays where it is - in that case the next probe is a `copy_b2t`
counter (buffer -> texture copy), not a wider edit.

What the next launch must show (the only verification this case accepts):
1. `[vk] upload: serial 142` - a 512x512 flags-0x20 resident-pool texture - and far more than 3 upload lines in total (the target is the
   124 bound serials that had none); `the CPU filled it before its first use` must stop being 0 lines.
2. `DM_VK_SHOT` frame 1300 / 1600 magenta share near 0 (today 0.598 % / 1.025 % lit-magenta; present 700 was 99.568 % exact (255,0,255)
   on the loading screen - it must be gone or explained).
3. No new `[RED]` line, no crash report, no device loss.

Not done, deliberately: no launch (the player's), no APK reinstall, `prod.keys` not read, no resampler/gain/volume change, no second edit
beyond the two above.

Revert: put `evidence/r14/gfx_vk_tex.c.before` back over the tree and remove the `tex_cpu_uncached` row from the three `game.tsv`
copies, then run the same `rebuild-runtime` command again. The previous `.so` is not kept by the porter (it was replaced in place), so a
revert is a rebuild, not a copy-back.

---

### 2026-11-26 19:33 the run ON the round-14 build, read from its own log and frames: the `SPARSE` content path is FIXED, and the class that is still missing is a different one (status: fixed)

Verification entry for the round-14 change (`gfx_vk_tex.c:582` + `tex_cpu_uncached on`). Numbers and line numbers:
`evidence/r15-numbers.md` A.1-A.3. Run: `PACK/log.txt` 660,023 B 19:33 (fixed build); before: `PACK/log.prev.txt` 724,496 B
18:21 (13th round, old build); frames `PACK/frame_00{0700,1000,1300,1600,1900,2200}.ppm` 19:30/19:31.

1. **Uploads - pass.** `[vk] upload: serial` lines: 60 in this run, 7 before; distinct uploaded serials 50, before 3
   (88, 89, 101452). Every one of the 60 is a flags-0x20 class texture (0x8b x27, 0x48 x23, 0x45 x3, 0x4b x2, 0x7d x2,
   0x44 x2, 0x87 x1) - exactly the `SPARSE` block-compressed class the flag gate used to exclude. The
   `the CPU filled it before its first use` path fires: 8 lines (`log.txt:1468...1750`; the log prints only the first 8,
   `gfx_vk_tex.c:595`), 0 lines in the 13th round. The literal `serial 142` is **not** in log.txt (0 lines) and that is
   not a failure: serials are per-launch ids assigned at registration (`gfx_vk_tex.c:427-428`), so cross-run serial
   lookup is meaningless; the class counters above are the run-independent evidence.
2. **Magenta - pass.** `evidence/frame_magenta13.py`: exact (255,0,255) 0 px at frames 1000, 1300, 1600, 2200; magenta
   family 0 / 0 / 2 px (0.0001 %) / 48 px (0.0023 %) - against 24,604 px (1.1865 %) at 1000, 7,328 px (0.3534 %) at 1300
   and 13,805 px (0.6658 %) at 1600 in the 13th round. The lit-magenta mask still finds 2,004 px (0.0966 %) at 1300 and
   3,494 px (0.1685 %) at 1600, but no longer as one shape: 726 and 1,984 separate components, the largest 294 px with
   mean rgb 83,56,73 - dim purple inside normal shading, not the lit (1,0,1) surface the 13th round measured.
   `frame_measure.py`: frame 1300/1600 non-black 0.9999, pure black 241 px, magenta-ish 0 px.
3. **No new `[RED]`, no crash, no device loss.** The 3 `[RED]` lines (`log.txt:93,167,574`) are the same three the 13th
   round had (`prev.txt:95,157,306`); the two "setting DM_AUDREN_RAW is not in settings.tsv" lines are gone with the
   disarmed rows. The run reached present 5400 with 4,606,826 draws (`log.txt:5237`), `skipped (no program 0, no target 0,
   no pipeline 3)`.

The player's own report ("the magenta rendering problem is gone this time") and the measurements agree. **The
`SPARSE`/`COMPRESSIBLE` content path through `cpu_content_tex()` is FIXED**; the carried risk (the resident pool reading
back as zeros, so `mem_any(t->mem, …)`) did not materialise for this class - it uploads. The sparse pools are still
mapped in parts (`log.txt:1573,1575,2194,2196`), so part of an uploaded sparse texture still reads zeros; that is
recorded, not acted on.

---

### 2026-11-26 19:5x the 15th round, diagnosis: what is still missing is the class no content path reaches at all - **uncompressed** textures, not the block-compressed one; the cast's own pixel shader samples three of them (status: open - EXECUTED in the 16th round, see the entry below and `evidence/r16/`; it awaits only the player's run, nothing here is left to confirm)

Symptom (the player's words, translated): the cast has no models and only the black semi-transparent circle under the
feet draws; the status bar appears but the HP fill is empty and the potion has no icon; the barrier that breaks by itself
when progress advances is invisible yet still blocks movement; the ranged monsters' platform is invisible yet still
blocks movement; the fire/smoke effects are absent; the arrows the ranged monsters shoot are black.

#### The cause that the evidence proves

The round-14 fix opened the flag gate for **block-compressed** textures only (`gfx_vk_tex.c:582`: `f->compressed ? 0 :
(COMPRESSIBLE|SPARSE)`). What is still un-uploaded in this run is the **uncompressed** class, and for that class all three
of the host's content paths are closed:

- `gfx_vk_tex.c:582` (`cpu_content_tex`) still puts `COMPRESSIBLE` (0x8) and `SPARSE` (0x20) into the exclusion mask when
  `f->compressed` is 0, and it is 0 for every uncompressed format (`:117`, `o->compressed = o->bw > 1 || o->bh > 1`).
- `gfx_vk_tex.c:590`: an uncompressed non-3D texture is refused unless the **profile** row `DM_NVN_CPU_TEX2D_FIRST_USE=1`
  is set (`:589`, `nxnative/dm/settings.tsv:103`); this game has no such row.
- `hle_nvn.c:358-362` (`ft_add`, the write-protection/dirty-page path, upstream `seedds/nxnative#167`) does not register a
  texture with `COMPRESSIBLE` at all, so `nvn_ft_written()` (checked first in the chain at `gfx_vk_tex.c:439`) can never
  fire for it either. `packaged_tex()` (`:599`) takes only the linear and sparse classes.

Measured in log.txt: 135 distinct serials appear in the `texbind` groups (`DM_VK_TEXBIND=all` prints one group per pixel
shader, so this is a sample), 10 of them uploaded, **125 never uploaded**. Excluding the buffer textures
(`NVN_TEXTURE_TARGET_BUFFER` = 0xa, the `target 10` lines - `gfx_vk_tex.c:411` returns NULL and they read the pool
directly, so they need no upload), the un-uploaded classes that are sampled as real images are all uncompressed:
`BGRA8` 0x9a flags 0x8 x123 lines / flags 0 x76, `BGRA8_SRGB` 0x9c flags 0x20 x33 / 0x8 x16, `RGB10A2` 0x3d flags 0x8 x30,
`RGBA16F` 0x29 x26, 1x1 `RGBA8UI` 0x27 target 3D x13. `evidence/r15-numbers.md` B.1-B.2 has the table.

**And the cast's own pipeline samples that class.** The first draw of the cast's pixel shader
`c0783a368c9e0aad/b790e82056a0fa05` (`log.txt:1919-1935`, the pipeline built at 30.247 s, `log.txt:1918`) binds, besides
the two material textures that do upload (512x512 0x7d serial 89, 256x256 0x4b serial 88), **three 1x1 `BGRA8` flags-0x8
textures (serials 55, 57, 59), a 1x1 3D `RGBA8UI` (serial 24), a 1536x864 `RGB10A2` flags-0x8 buffer (serial 5166) and a
1536x864 `DEPTH24_STENCIL8` (serial 5140) - none of them uploaded**. Its vertex-stage texture slots are buffer textures
(`target 10`) and are fine, and its vertex inputs are not collapsed (`log.txt:1887-1893` vattr: six attributes, formats
0x22/0x26/0x27/0x25/0x11, real strides and buffers). So the geometry is there, the pipeline is there, the draw is issued -
and every constant/screen-space texture the material multiplies by is an image of zeros. A 1x1 constant read as 0 gives
alpha 0 (the model disappears) or rgb 0 (a black arrow), which is exactly the pair of symptoms reported.

That also explains the black arrow versus the magenta cast: block-compressed zeros decode to the decoder's error colour
(magenta - the 13th round), **plain zeros in an uncompressed format read as black/transparent**. The player's lead is
right, and it names the class.

#### One line per player statement

- "the magenta rendering problem is gone" - **confirm**: 0 exact magenta px in all four level frames, family 0/0/2/48 px.
- "the character and the monsters have no models, only the black semi-transparent circle under their feet" - **confirm as
  an observation** (frames show a fully drawn level, no black blobs where a cast would be, so it is absence, not
  blackening), **cause consistent but not proven**: the cast's material samples three 1x1 flags-0x8 constants and two
  1536x864 buffers that are images of zeros. What is not proven: that those constants are non-zero in guest memory (see
  "what this run cannot settle").
- "the status bar appears, the HP fill is empty, the potion has no icon" - **confirm, same class**: the UI's own textures
  are uncompressed and small (the 0x9a/0x27 lines above); a fill bar and an icon are exactly 1x1-constant and small-BGRA8
  shaped. Cannot be pinned to a serial: the UI's pixel shader group is not among the sampled `texbind` groups.
- "the barrier is invisible but still blocks movement" - **cannot settle from this evidence** whether its draw is issued:
  there is no per-object draw log, and the run has 4,606,826 draws with only 3 skipped (`log.txt:5237`). The collision
  being alive only proves the guest-side object exists. What is consistent: an invisible-but-present prop is the
  transparent/zero-alpha form of the same cause. (Player correction folded in: the barrier breaks by itself when progress
  advances, it is not destroyed by the player's attack - so it must not be modelled as a target of an attack animation.)
- "the platform under the ranged monsters is missing but still blocks movement" - **cannot settle**, same reason; same
  consistent cause.
- "the fire/smoke effects are missing" - **cannot settle** directly; particles need a texture's alpha, so zeros make them
  invisible, which is consistent (the host's own precedent is Xenoblade Chronicles 3's particles in the comment at
  `gfx_vk_tex.c:548-552`).
- "the arrows are black" - **confirm as an observation and as the lead**: black is the uncompressed-zeros form of the same
  defect. Which texture the arrow's pipeline binds cannot be read from this run (only one `texbind` group per pixel
  shader is printed, and the arrow's group is not among them).
- "the voice is still muddy" (player, on the fixed build) - recorded only. The audio track is untouched: the round-14
  diagnosis (a hard ~3.5 kHz cutoff inside the guest's own 32 kHz mixer) stands, its plan is parked in
  `evidence/audio14.md`, and no `DM_AUDREN_*` dump row was armed for this run.

#### What this run cannot settle

1. Whether serials 55/57/59/24 (the 1x1 constants) hold **non-zero** bytes in guest memory. The log prints a texture's
   storage address and size, not its content, and no dump probe covers a 1x1 texture (`DM_VK_TEXBIND_DUMP` takes the
   group's first **mipmapped** texture). If they are zeros in memory, no upload can help and the cause is elsewhere.
2. Whether the 1536x864 buffers (serials 5140/5166) are filled by the guest's GPU side. `CommandBufferCopyBufferToTexture`
   is called 48 times by 2.314 s and 9 times in frame 3 (`log.txt:155,457`) and the host **does** implement that path
   (`gfx_vk_exec_copies.inc:25` `copy_b2t`), so H5's "the copy is not performed" is false at the code level - but whether
   those copies land on those two serials cannot be read from this log.
3. Whether a draw for the barrier/platform exists (no per-object draw log).

#### H1-H5, judged independently

- **H1 (same no-content class, different flag/format) - SUPPORTED, and it is the main cause.** The class is
  uncompressed (`f->compressed` 0) with `COMPRESSIBLE`/`SPARSE` flags; the three gates at `:582`, `:590`, `hle_nvn.c:362`
  are all closed for it. The black-versus-magenta split is the format split (uncompressed zeros vs block-compressed zeros).
- **H2 (draws never issued) - NOT SUPPORTED for the cast.** The cast's pipeline is built and `c0783a368c9e0aad` appears in
  102 lines; 4.6M draws with 3 skipped; nothing is skipped for a missing program/target. Cannot be judged for the
  barrier/platform/particles (no per-object log).
- **H3 (zero attributes or zero geometry) - NOT SUPPORTED for the cast.** The vattr lines show six attributes with real
  strides and buffers and sane formats; the vertex-stage texture slots are buffer textures read from guest memory
  directly. (A buffer texture reads zeros only if the guest's own table is zeros - not measurable here.)
- **H4 (blend/depth/render-target state) - NOT INDICATED.** The cast's pipeline is `depth test 1 write 0 func 7`, five
  colour targets (formats 122/64/44/50), depth format 129, blending 0 - a deferred material written into a G-buffer, and
  the G-buffer is what makes the rest of the scene light correctly. Changing that state would not produce an invisible
  model while the shadow decal under it draws.
- **H5 (buffer->texture copies not performed) - DISPROVEN at the code level** (`copy_b2t` exists), and the guest does write
  uploaded textures' pages (160 write-protection faults at `log.txt:5137`). What is not measured is whether a copy lands
  on the two 1536x864 serials.

#### Proposed fix plan (nothing below is applied; no launch, no port in this round)

Two levers, in this order, both of them small. The first alone is worth one run; the second is what the code says is
still needed.

**Stage 1 - a profile row, no code: open the uncompressed first-use path.**

- Row: `DM_NVN_CPU_TEX2D_FIRST_USE=1` - `nxnative/dm/settings.tsv:103`, bool, scope **profile**, default 0, read at
  `gfx_vk_tex.c:589`. `porter/datapack.py:128` validates env.txt rows with the scopes `('profile', 'porter')`, so a
  profile-scope row is legal there; the pack's own `profile/01006C100EC08000/android.tsv` is where a profile's `env` rows
  come from (`datapack.py:120` `rows += profile.env + list(env)`).
- Effect in code: the `:590` gate (`if (!f->compressed && t->d.target != 2 && !tex2d) return 0;`) is skipped, so an
  uncompressed 2D texture reaches `:591` (depth/stencil, `CPU_NO_ACCESS`, `DISPLAY`/`VIDEO_DECODE`,
  `cpu_storage_gpu_written` alias walk) and then `mem_any`.
- What it cannot fix by itself: anything with the `COMPRESSIBLE` flag, because `:582` runs **before** `:590`. That is the
  majority class here (BGRA8 flags 0x8: serials 55/57/59 and the 1536x864 buffers), which is why Stage 2 exists.
- Risk: the alias walk (`cpu_storage_gpu_written`, `:557-570`) walks every image for every first-use uncompressed
  texture; the host's own comment (`:588`) says this and the "wrong upload over render-target content" hazard are the
  reason the row is off by default. It is bounded (first use only, once per image).

**Stage 2 - the code edit that the class actually needs: let the profile's `tex_cpu_uncached` lift the flag gate for
uncompressed textures too, and let the existing later gates do the protecting.**

- File `nxnative/dm/android/gfx_vk_tex.c`, line **582**, one line:

      // before (round 14, current tree)
      if (t->d.flags & ((DM_GAME_TEX_CPU_UNCACHED && f->compressed ? 0 : (NVN_TEXTURE_FLAGS_COMPRESSIBLE | NVN_TEXTURE_FLAGS_SPARSE)) | NVN_TEXTURE_FLAGS_LINEAR | NVN_TEXTURE_FLAGS_LINEAR_RENDER_TARGET)) return 0;
      // after
      if (t->d.flags & ((DM_GAME_TEX_CPU_UNCACHED ? 0 : (NVN_TEXTURE_FLAGS_COMPRESSIBLE | NVN_TEXTURE_FLAGS_SPARSE)) | NVN_TEXTURE_FLAGS_LINEAR | NVN_TEXTURE_FLAGS_LINEAR_RENDER_TARGET)) return 0;

  i.e. drop the `&& f->compressed` split: with the profile's `tex_cpu_uncached on` the flags say nothing about who wrote
  the storage for either class, and for uncompressed textures the protection that matters is already in place below:
  `:584` (`IMAGE`), `:590` (the `tex2d` row, Stage 1), `:591` (depth/stencil, `CPU_NO_ACCESS` pool, `DISPLAY`,
  `VIDEO_DECODE`, `cpu_storage_gpu_written` - the alias walk that refuses a texture overlapping an image the GPU wrote),
  `:594` (`mem_any`, zeros are never uploaded). A three-line comment above it must name this game and these counters, in
  the same style as the round-14 comment at `:579-581`.
- Optional, only if the two levers above leave the 1536x864 buffers wrong: the same gate at `hle_nvn.c:362` (remove
  `NVN_TEXTURE_FLAGS_COMPRESSIBLE` from `ft_add`'s early return, behind the same profile row) so the dirty-page path can
  also cover them. Do not do this in the same run as Stage 2: one lever per run, or the result cannot be read.
- The 1536x864 `DEPTH24_STENCIL8` (serial 5140) is excluded on purpose (`:591`, a depth format) and must stay excluded; a
  depth buffer's content is the GPU's by definition.

**The verification the next run must show** (same rows already in `env.txt`, nothing reset):

1. `[vk] upload: serial` lines whose serials are flags-0x8 uncompressed ones - in particular 1x1 `0x9a` textures like
   serials 55/57/59 of this run, and 1536x864 `0x3d`/`0x35` class ones; the upload serial set must grow past 50 and stop
   being flags-0x20 only.
2. `the CPU filled it before its first use` past its first 8 lines (`gfx_vk_tex.c:595` caps the print, so read the
   upload set, not the count).
3. The picture: models, HP fill, potion icon, barrier, platform, particles, arrows - the player's eye for those; for the
   numbers, `DM_VK_SHOT=700,1000,1300,1600,1900,2200` and `evidence/frame_magenta13.py` must stay at 0 exact magenta px
   (no regression of the round-14 fix) and `frame_measure.py`'s non-black share must rise in the cast's region.
4. No new `[RED]`, no crash, no device loss.

**If Stage 1+2 leave the cast invisible**, the next measurement is not a wider edit: arm
`DM_VK_TEXBIND=c0783a368c9e0aad` (one group, verbose) plus `DM_VK_SHOT`, and check whether serials 55/57/59's upload
lines appear at all and whether their size is 0x200 (they are 1x1 `BGRA8`: 4 bytes, rounded up). If they upload and the
cast is still invisible, the constants are not the cause and the next probe is the arrow's and the barrier's own pixel
shader groups.

Revert: put `evidence/r14/gfx_vk_tex.c.before` over the tree, remove the `tex_cpu_uncached` row from the three
`game.tsv` copies and the `DM_NVN_CPU_TEX2D_FIRST_USE` row, then `python3 -m porter rebuild-runtime
<the pack> --allow-profile-drift`. The porter keeps no previous `.so`, so a revert is a rebuild.

Not done, deliberately: no code change, no profile change, no port, no launch, `env.txt` not reset or rewritten,
`prod.keys` not read, no audio work, `evidence/audio14.md` untouched.

---

### 2026-11-26 19:5x the 16th round, the uncompressed-texture FIX EXECUTED on the player's confirmation: the format test leaves the profile-gated content group, the 2D first-use row is a profile switch, and the runtime is rebuilt (status: open - the change is in the build, not yet verified at runtime)

The plan of the entry above (15th round, `status: pending approval`) ran as written, both stages, and nothing else. Raw
numbers: `evidence/r16/r16-numbers.md`; rebuild log `evidence/r16/rebuild.log`; final `env.txt` in `evidence/r16/`.

1. **Code, `nxnative/dm/android/gfx_vk_tex.c`.** The gate the round-14 fix edited is now line **586** (it was 582):
   `(DM_GAME_TEX_CPU_UNCACHED ? 0 : (NVN_TEXTURE_FLAGS_COMPRESSIBLE | NVN_TEXTURE_FLAGS_SPARSE))` - the
   `&& f->compressed` split is gone, exactly as the plan wrote it. Lines **582-585** are the four new comment lines
   naming this game and the counters (125 of the 135 bound serials uncompressed; cast, HUD fill, props and particles
   drawn as black or alpha 0), and they say which gates protect instead. Every later gate is unchanged; the plan's
   numbers shifted by 4 lines because of that comment: `:588` IMAGE (was 584), `:593` the `getenv` of the 2D row (589),
   `:594` the 2D first-use gate (590), `:595-597` depth/stencil, `CPU_NO_ACCESS`, `DISPLAY`/`VIDEO_DECODE` and the alias
   walk (591-593), `:598` `mem_any` (594). The 1536x864 `DEPTH24_STENCIL8` stays excluded, as the plan required.
   The tree, `files/` and the built runtime agree: `files/nxnative/dm/android/gfx_vk_tex.c` md5
   `c2f15a0ff368d81330f5990b61b76759`, and the new runtime still contains `cpu_content_tex`'s log string (1 hit).
2. **Stage 1, the profile switch - what the mechanism really is.** `DM_NVN_CPU_TEX2D_FIRST_USE` has no `DM_GAME_*`
   define and no place in `game_profile.h`: `gfx_vk_tex.c:593` reads it with `getenv`, so it has to arrive as an
   environment variable. This tree's way for that, for a `scope profile` row (`nxnative/dm/settings.tsv:103`), is the
   profile's own `env` rows: `android_profile` reads the `env` lines of a profile's `android.tsv`, `porter/datapack.py:127`
   (`rows += profile.env`) writes them into a pack's `env.txt`, and `front_player.c`'s `env_file` (`:743-751`) does one
   `setenv` per row at `:749` before the host starts. So the durable copy is the row in the pack's own profile -
   `profile/01006C100EC08000/android.tsv`, `env<TAB>DM_NVN_CPU_TEX2D_FIRST_USE=1` (with four comment lines above it) -
   which is also the folder `rebuild-runtime` picks first (`runtime_update.profile_candidates` yields
   `pack/profile/<title ID>` first; the log's `Profile staged: android.tsv, bf_want.tsv, game.tsv, ...` shows it was the
   one staged). The live copy is `env.txt:10` `DM_NVN_CPU_TEX2D_FIRST_USE=1`, because `rebuild-runtime` builds the
   `.so` only and does not rewrite `env.txt` (compared before/after: identical). `settings_registry.check_env` on the
   final `env.txt` with the porter's scopes reports nothing about this row.
3. **Rebuild.** `python3 -m porter rebuild-runtime <PACK> --allow-profile-drift`, exit **0**, `compiled 204 sources, 0
   failed`, `stripped ... 2263 KB`. The known `[RED] The profile has no ue_malloc.tsv or fps_locks.tsv anywhere` line is
   there and pre-existing. The `android.tsv` row does not move the profile fingerprint: the `game_profile.h` generated
   from the pack's profile is byte-identical before and after the row (sha256
   `83b8dcbb1a78e9aa772e5d43ff886ffedfbf163541caf6690856301b08eb7551`, `DM_GAME_TEX_CPU_UNCACHED 1` at line 36,
   `DM_NVN_CPU_TEX2D_FIRST_USE` 0 times), so `--allow-profile-drift` was not needed for this change - it was used as the
   plan said. New runtime: `runtimes/01006c100ec08000/libdmplay.so`, **2,317,368 B**, md5
   **`7759cc72d191730c4e6533fa9bbd7f57`**; its `build.json` and the pack's `nx2a-data.json` both record
   `profile_h fa0af432c93266613d657aa8d65f94a1be464d516d66716d9f171d73aeac69e1`, so the app will load this runtime
   instead of rebuilding it. (That hash differs from the one above only because `game.py` writes the profile's absolute
   path into the header's first comment line.) The two `gen` headers are stale artifacts of an earlier build and were
   **not** used as evidence - the rebuild compiles in a scratch folder.
4. **Rollback.** Before the rebuild the runtime the 19:33 run proved was copied out, the porter keeps no backup:
   `evidence/r16/libdmplay.so.good`, md5 `d68c1a244df719d33cbf997e057f648a`, 2,317,400 B (plus
   `evidence/r16/libdmplay.so.good.md5`). A revert is `evidence/r14/gfx_vk_tex.c.before` over the tree, the two profile
   rows out (`tex_cpu_uncached` in the `game.tsv` copies, `env DM_NVN_CPU_TEX2D_FIRST_USE` in the pack's `android.tsv`),
   `env.txt`'s row out, and the same rebuild command - or the `.good` file back over the runtime.
5. **`env.txt` after the rebuild (a verification run's rows, all present):** `DM_VK_LOG_UPLOADS=1` (`:23`),
   `DM_VK_TEXBIND=all` (`:35`), `DM_VK_LOG_SPARSE=1` (`:29`), `DM_VK_PIPE_LOG=1` (`:39`),
   `DM_VK_VATTR_LOG=c0783a368c9e0aad` (`:47`), `DM_VK_SHOT=700,1000,1300,1600,1900,2200` (`:53`),
   `DM_VK_TRACE_PASS=-2` (`:59`), `DM_VK_LIST_AT=1300#2` (`:60`), `DM_WATCH_STALL=5` (`:17`),
   `DM_YIELD_WATCH=12000` (`:20`), `DM_TOUCH_LOG=1` (`:25`), `DM_LANG=zh-Hans` (`:91`; the plan's `LANG` row is
   `DM_LANG` in this tree), and the new `DM_NVN_CPU_TEX2D_FIRST_USE=1` (`:10`). Still **out**: `DM_VK_X_FLAT_VS`
   (`:70`, commented) so the run shows the game as it renders, and the three `DM_AUDREN_*` rows (`:78`, `:84`, `:90`,
   commented - they truncate their files and the audio PCMs are backed up in `evidence/r13/`).

**What the player's next launch has to show** (this is the acceptance test, unchanged from the plan):
- `[vk] upload: serial` lines beyond the 50 flags-0x20 serials of the 19:33 run, now including **uncompressed** ones:
  1x1 `0x9a` BGRA8 constants of the cast pipeline `c0783a368c9e0aad` (the 13th-round serials 55/57/59 were this class),
  `0x9c` BGRA8_SRGB, the 1536x864 `0x3d` RGB10A2; the set stops being flags-0x20 only.
- In the picture: models, HP-bar fill, potion icon, the barrier and the ranged monsters' platform, fire/smoke
  particles, the arrows - the player's eye for those; for the numbers, `frame_magenta13.py` must stay at 0 exact
  magenta px (no regression of the round-14 fix) and `frame_measure.py`'s non-black share must rise in the cast's
  region.
- No new `[RED]`, no crash, no device loss.
- If the class uploads and the cast is still invisible, the plan's next measurement stands: the constants are not the
  cause, and the arrow's and barrier's own shader groups are next.

Not done: no launch, no gameplay, no port, no audio work, `prod.keys` and the game files unread, `env.txt`'s audio rows
untouched, the `hle_nvn.c:362` `ft_add` path left alone (the plan's optional third lever, deliberately not in this run).

---

### 2026-11-26 20:1x the 16th round's change, read off the player's own 20:01-20:03 run: the uncompressed class has a content path, the picture has no magenta and nothing new went red (status: fixed)

The player launched the round-16 build once (frames `frame_000700.ppm` .. `frame_002200.ppm` at 20:01-20:02, `log.txt` 482,927 B
at 20:03, both in `ports/MinecraftDungeons-data/`; `env.txt` unchanged since 19:57), played into the level and then said, in their
words, that this time all the rendering bugs were fixed. Read against that run's own files, not against their sentence:

1. **The run is on the fixed build.** The pack's `nx2a-data.json` `profile_h` and the runtime's `build.json` `profile_h` were the
   same value (`fa0af432…`) when the run started, and the log's first line names this pack: the app loaded `7759cc72…` instead of
   rebuilding, so the 16th round's `gfx_vk_tex.c:586` gate and the profile's `DM_NVN_CPU_TEX2D_FIRST_USE=1` were both in force.
2. **The content path now reaches uncompressed formats - this is the growth the acceptance asked for.** The
   `the CPU filled it before its first use` set is eight lines again (the code's own cap: `if (n++ < 8)` in `cpu_content_tex`), but its
   *class* changed. The 19:33 run (`log.prev.txt`) had 8 block-compressed lines only: `0x8b`×6 (BC7 sRGB), `0x87`×1, and their sizes
   512x512 / 256x256 / 1024x512. The 20:03 run has `0x9c`×4 (128x128, 128x128, 128x128, 32x32 - **BGRA8_SRGB, uncompressed**), `0x1`
   (64x64), and `0x8b`×2 / `0x29`×1: four of the eight are now uncompressed 2D tables, which the round-16 gate is what lets through
   (`!f->compressed && target != 2` needs `DM_NVN_CPU_TEX2D_FIRST_USE`, which is armed, and the later gates - depth/stencil,
   CPU_NO_ACCESS, DISPLAY/VIDEO_DECODE, the alias walk, `mem_any` - did not stop them). The count cannot grow past 8 by design.
3. **The `[vk] upload: serial` list is still flags-0x20 only - the acceptance's letter is not met, and that is not a regression.**
   60 lines / 56 distinct serials, all `flags 0x20`, the same as the 19:33 run's 60. The uncompressed serials the accept test named are
   bound in this run and are **not** in that list: the cast's 1x1 `0x9a` constants (serials 55, 56, 57, 59) and the 1536x864 block
   (`0x3d` serial 5170, `0x9a`/`0x9c` 5171/5172/5173, `0x35` 5140/5141) - 26 flags-0x8 serials are bound. Two different reasons, neither
   a missing content path: (a) `upload: serial` is the packaged/sparse upload path, while `cpu_content_tex` uploads through
   `mtl_tex_cpu_written` and logs only its first eight textures (consumed at 23.6-23.7 s, before the level binds anything), so a
   first-use upload after that point leaves no line at all - the absence is the log's cap, not the gate's; (b) the 1536x864 flags-0x8
   set is the level's G-buffer/MRT block (five formats over one 0x540000-byte pool, `[vk] texbind … slot 135..139`), which the plan's
   `cpu_storage_gpu_written` gate **excludes by design** - the GPU wrote that storage, so its CPU bytes are not content.
4. **The magenta did not come back.** `evidence/frame_magenta13.py` on this run's frames: exact `(255,0,255)` = **0 px** at both
   1300 and 1600 (1920x1080); the magenta *family* is 30 px (0.0014 %) / 114 px (0.0055 %) in small 1-17 px components that touch no
   frame edge (UI pips and lamp glints), and the lit-magenta mask 0.44 % / 2.64 % is ordinary scene colour (its largest component is a
   193x119 fire/lamp region with mean rgb 123,76,89 - not a (1,0,1) albedo). The round-14 measurement was 0.60 % / 1.03 % before the
   14th fix; both are now nothing but scattered warm pixels. Both frames are lit (99.27 % of sampled pixels non-black), so the level is
   drawn, not blacked out.
5. **No new `[RED]`, no crash, no device loss.** Three `[RED]` lines, and all three are the pre-existing classes the 19:33 run and the
   13th run also had - `sf: the game connects to service ssl itself` (2.05 s), `[vk] the surface offers no format 0` (2.42 s), and
   `audio #0: the device has not called back for 203 ms … the silent sink stands in` (2.81 s, at start-up, before the device warms up).
   No crash, no `VK_ERROR_DEVICE_LOST`, no panic. The run's end is a suspend, not a failure: 143.334 s `[hold] the game is held: the app
   is in the background`, `audio suspended`, `graphics suspended: in-flight GPU work drained` - the player left the app. 3,600 frames
   drawn at p50 33.7 ms, `[perf] adaptive frame rate: 60 fps`, 0 underruns on audio #1 across 26,000 callbacks.

So the 16th round is **fixed**: the class that had no content path now has one (uncompressed CPU-filled tables upload), the class the
plan deliberately protects stays protected, the level draws with no magenta, and the player's own verdict agrees. What this run did not
prove, and does not need to: that the cast's 1x1 constants upload *through the logged path* (the log cannot show it after its 8-line cap),
and the HUD-fill region's own numbers (`frame_measure.py` was not run - the frames are lit and the player's eye is the authority there).

## Upstream search (15th round, 2026-11-26 19:5x)

- `tools/upstream_pr.py --query "tex_dirty_upload"` reached GitHub: `shirai91/nx2android #476` (merged, the Great Ace
  Attorney Chronicles profile, which is where the dirty-page rows were first used) and `#303` (merged, Cardfight!!
  Vanguard Dear Days 2 - the compressed-uncached class the round-14 comment already cites). Neither is missing here: the
  mechanism is in this fork, the game just has no profile row for it.
- `tools/upstream_pr.py --query "texture zeros first use upload character invisible"` reached GitHub:
  **`seedds/nxnative #167` (closed), "Textures: upload CPU-written linear and unflushed sampled textures"** - the code
  behind `ft_add`/`nvn_ft_written` (`hle_nvn.c:358-409`), i.e. the path that exists in this fork and is closed for this
  game's class by the `COMPRESSIBLE` early return.
- Knowledge base (`kb_search.py --docs`): `runtime-symptoms.md` "Black screen" carries the neighbouring cases -
  `#314` ("the title background and the in-game backgrounds are black: BC7 textures in uncached pools - the first-use
  upload skipped compressed textures", the shape of the round-14 fix), `#531` ("one chapter title card is black:
  `f->compressed` is 0 for a CPU-decoded texture"), and `#167`'s own family. No case in the knowledge base matches
  "uncompressed `COMPRESSIBLE` textures sampled by a material, invisible cast / black prop"; that is why this entry is
  being written up for the corpus.
- 2026-11-26 19:5x (16th round): no new upstream search. What executed here is the 15th round's own plan; the mechanism
  (`cpu_content_tex`, `ft_add`) is in this fork already, and what this game lacked was the profile switch plus the format
  test inside the gate. `seedds/nxnative #167` and `shirai91/nxandroid #476`/`#303` remain the nearest upstream work; none
  of them needs taking.

### 2026-11-26 20:1x the 17th round, audio track: the two probes the parked entry specified are now IN the build and armed - a per-decoder-open log line (the decode rate the guest asks for) and int32 dumps of the renderer's own mix buffers 0..3 at the same sink block - plus one rebuild; no behaviour changed (status: open - measurement armed, no behaviour change)

The player's go-ahead for this track is their sentence on the confirmed build ("人声依旧很糊，开始修复人声" - the voice is still muddy,
start fixing it). This round therefore changes code, and only probes: **nothing that alters what the game plays is in this build**, so
the next run measures the game as it is and no measurement is confounded by the change that would be measuring it.

**The arithmetic this round had to confront, stated plainly.** Renderer #1 runs at 32 kHz, so its own Nyquist is 16 kHz: the mixer's
rate **cannot** produce the measured 3.5 kHz wall (nothing from 3.5 to 11.75 kHz, -40..-75 dB, in the sink's input blocks at 42-60 s of
`evidence/r13/ab32.pcm.1`, while renderer #0's movie path is continuous to 12 kHz). Something *upstream of the sink input* is band-limiting
the voice: the decoded source, one of the 3 effects, or the submix - all of them inside the guest, none of them visible to any host-side
number the case already has. Consequence for the plan: the lever on file ("run renderer #1 at 48 kHz", rewrite `rate=48000` and
samples-per-frame `240` in `cpu_manual`, `hle_audren.c:32`) is **not** assumed to be the cure. The guest's own 48k->32k conversion
would band-limit at 16 kHz, not 3.5 kHz, so that lever can only matter under P1's outcome, not before it - it stays unexecuted.

Already ruled out with numbers, not re-derived here (the parked entry above, sections 2 and 3): stereo/alignment (+0.999 correlation,
0-sample lag), DC, quantisation/sample-and-hold, the int16 clamp (peak 2602 of 32767), the host's channel work (the sink is 2-channel, so
the 6->2 downmix never runs), the host's 32->48 kHz resampler (flat to 10 kHz, -0.25 dB at 11 kHz), the block rate (exact 200/s), host gain.

**What was implemented (log-only, env-gated, additive, and inert when the row is absent).**

1. **P1, `nxnative/dm/host/hle_codec.c`** - the decode rate the *guest* asks for. `codec_log_on()` at `:12`, the counter and macro at
   `:13-14` (cap **20 lines a run**), the constructor line for `HardwareOpusDecoder` at `:21`, the `Initialize` line at `:44-49` (the
   guest's `rate`, `ch`, `option`, work-buffer size, the swap's return code, and the rate the software decoder reports afterwards - that
   last number is what the guest will be told when it queries the decoder), and the same pair for `HardwareOpusMultiStreamDecoder` at
   `:79` and `:99-104` (with `streams`/`stereo`). Two lines per decoder open, as the plan asked. Deliberately **not** implemented: the
   parked entry's planned line inside `DecodeOpusInterleavedWithHardware` - that call runs per packet (~50 a second per stream) and its
   `out_size`/`out_rate` add nothing to what `Initialize` already prints. The swap itself is unchanged: the host still forwards the
   guest's rate to the SDK's software decoder (`:29-34`), which is exactly why the log has to say what that rate is.
2. **P2, `nxnative/dm/host/hle_audren.c`** - the renderer's OWN mix buffers, before the sink reads them. `mix_out()` at `:168-215`,
   called beside the existing `raw_out` in `capture()` at **`:465`** (the sink's own path: the place that already has `mix`, `samples`,
   `rate`, `nin`, `in[]`), with the command list's declared buffer count read at `:425` (`cl + 0x10`, the header field this file's own
   comment at `:13` names). One file per buffer: `<prefix>.<renderer>.b0 .. b3`, **int32** (the mixer's int32 holding 16-bit range is
   kept as is - whether a buffer holds values above int16 range is one of the open questions), `samples` per block, capped by
   `DM_AUDREN_MIX_MAX` bytes **a buffer** (default 8 MiB, refused above 64 MiB) with a line when a file closes at its cap. Buffers are
   addressed the way the DeviceSink's input indices address them (`mix + index * samples`), so buffer *b* here is the same samples of the
   same block number as the same second of `DM_AUDREN_RAW`: the A/B is block-for-block. The **first** log line prints the effective
   geometry - rate, block frames, how many mix buffers the command list declares, an implausible count (`<1` or `>64`: buffer 0 only) and
   the sink's own input indices `[..]` - so the read is provable and a voice that lives in a buffer above 3 says so in that line instead
   of being silently missed. File names differ from the parked entry's sketch (`mix<i>.pcm.<ri>` there, `<prefix>.<ri>.b<i>` here) only
   in spelling; the content, the int32 and the one-file-per-buffer rule are as specified.
3. **`nxnative/dm/settings.tsv`** - five rows so the front end's env validation knows them: `DM_AUDREN_RAW` (`:19`), `DM_AUDREN_RAW_MAX`
   (`:20`), `DM_AUDREN_MIX` (`:17`), `DM_AUDREN_MIX_MAX` (`:18`), `DM_CODEC_LOG` (`:23`), all `debug start`. Two of them are the rows the
   13th run went red on (`[RED] setting DM_AUDREN_RAW is not in nxnative/dm/settings.tsv: no code reads it (a typo?)` and the same for
   `DM_AUDREN_RAW_MAX`) - a registry gap, not a defect in the dumps: this run should not print those two lines any more. The porter's own
   check (`nxnative/dm/android/tools/settings_registry.py check_env`) on the final `env.txt` reports only the pre-existing
   `DM_WATCH_STALL=5: want 0 or 1 (bool)` entry, nothing about the new rows.
4. **Rebuild.** Rollback first: the runtime the player's 20:03 run used is `evidence/r17/libdmplay.so.good`, md5
   **`7759cc72d191730c4e6533fa9bbd7f57`**, 2,317,368 B. Then `python3 -m porter rebuild-runtime <pack> --allow-profile-drift`: exit 0,
   `compiled 204 sources, 0 failed`, `stripped … 2266 KB`, the known `[RED] The profile has no ue_malloc.tsv or fps_locks.tsv anywhere`
   line present and pre-existing. This entry's two rebuilds: the first (`eab9939351201c69a97ca7513b899722`, 2,321,216 B) is **superseded** by
   the second, after the addendum below added the decode-rate lines and the parameter geometry line: **new runtime
   `runtimes/01006c100ec08000/libdmplay.so`, md5 `f7043c82033f321b7cbd85942a700c3d`, 2,323,248 B**, `stripped … 2268 KB`, 204 sources 0 failed.
   The pack's `nx2a-data.json` and the runtime's `build.json` both record `profile_h 95fd664e253b9a76ad557b2c629819196da4e95655f63b65e8ca57729ced1bfb`,
   so the app will load this runtime instead of rebuilding it (the hash is per rebuild - each of this round's two rebuilds produced a
   different one, and both files carry the same value each time, which is what the app compares). The probes are in the binary: 3 hits
   for `audren mix dump`, 1 for the implausible-geometry guard, 2 for `the guest asks for`, and (addendum) `decode rate`, `whole life` and
   `the parameter the guest opened it with` one each. A revert is the `.good` file back over the runtime, or the three source files from `orig/`
   and the same rebuild. (Each rebuild produces its own `profile_h`; both files carry the same value each time, which is what the app compares.)
5. **`env.txt` armed for the next launch** (final copy: `evidence/r17/env.txt`; `rebuild-runtime` builds the .so only and did not touch
   it - compared before/after, identical): `DM_AUDREN_RAW=<pack>/ab32.pcm`, `DM_AUDREN_RAW_MAX=33554432`, `DM_AUDREN_DUMP=<pack>/ab48.pcm`
   (`:70`, `:72`, `:75`), `DM_CODEC_LOG=1` (`:80`), `DM_AUDREN_MIX=<pack>/abmix.pcm`, `DM_AUDREN_MIX_MAX=33554432` (`:85`, `:87`);
   unchanged and kept: `DM_VK_LOG_UPLOADS=1` (`:27`), `DM_VK_SHOT=700,1000,1300,1600,1900,2200` (`:57`), `DM_VK_TEXBIND=all` (`:39`),
   `DM_VK_PIPE_LOG=1` (`:43`), `DM_WATCH_STALL=5` (`:21`), `DM_YIELD_WATCH=12000` (`:24`), `DM_TOUCH_LOG=1` (`:29`), `DM_LANG=zh-Hans`
   (`:88`); `DM_VK_X_FLAT_VS` stays **commented** (`:68`). The old `ab32.pcm`/`ab32.pcm.1`/`ab48.pcm`/`ab48.pcm.1` in the pack are
   obsolete and will be truncated by this run - the 13th round's copies live in `evidence/r13/`.

**What the next run must show, and what each outcome would justify.** One launch, no other change; archive the pack's `log.txt`,
`ab32.pcm.1`, `ab48.pcm.1`, `abmix.pcm.1.b0..b3` into `evidence/r17/` **before** any further rebuild (the dumps truncate themselves).

- **P1, the decode rate.** `codec: HardwareOpusDecoder Initialize …: the guest asks for 32000 Hz …` is what the mixer rate implies and what
  this game should ask for; a decoder opened for the in-level voice at **8000 or 16000 Hz** is a source band-limited at 4 or 8 kHz - the
  measured 3.5 kHz wall is exactly that shape. Which decoder belongs to which sound is not in the line, so the test is the *set* of opened
  rates and their timing against entering the level: one of the level-load decoders at a narrowband rate, whose stream is a voice, is the
  cause; then the fix belongs in `hle_codec.c` (ask the SDK decoder for the stream's own rate - `opus` decoders can output at 48 kHz
  regardless of the declared rate - and let the guest's own resampler do the 48->32 kHz, which band-limits at 16 kHz, not 3.5 kHz).
  A run of `…32000 Hz…` lines only means the decode is NOT the cause and the chain is downstream (the guest's mixer, submix or effects) -
  which P2 then answers.
- **P2, the mix buffers.** First the sanity check the parked entry named: `abmix.pcm.1.b0` (and `b1`) must reproduce `ab32.pcm.1`
  sample for sample in the seconds the sink is carrying the voice (int32 vs the int16 the sink sees: `b0`'s values must equal the raw
  dump's int16 values, and where they do not, the difference is the clamp and nothing else). If they match, the probe reads what the sink
  reads. Then `evidence/aud14_bw.py` on `b0..b3` at the same seconds (42-60 s of the *voice*, once the new run's timeline is read):
  - a buffer above 0/1 carrying the voice with its **own** energy at 3.5-12 kHz while the sink input has none -> the band limit sits
    between that buffer and the sink, i.e. in the submix/effect stage; the next measurement is one buffer deeper (the effect return
    buffer, named by the geometry line's `[..]` list) and the fix, if any, is a profile/env-side question about the effect, not a resampler.
  - **every** buffer already empty above 3.5 kHz in the voice seconds -> the band limit is at or before the guest's own mixing: the
    decoded source (P1's rate, or the game's asset) - and if P1 says 32000 Hz, then the source itself is narrowband and the mud is the
    game's data, not the host.
  - the voice spread over two buffers with different spectra (music wide, voice narrow) -> the narrow one is the voice's own chain and
    P1's rate is the first thing to read again.
- **Nothing else changes.** Magenta is expected to stay at 0 px and the level to draw as it did in the verified run above; a new `[RED]`,
  a crash or a device loss ends the round and is read from `log.txt` directly (`log_triage.py`) rather than guessed at.
  The 48 kHz lever (`cpu_manual`, `rate=48000`, `samples-per-frame 240`) is **not** part of this run and would be a separate, single-change
  run afterwards - and only if P1/P2 point at the guest's per-voice conversion.

**What the player has to do:** launch the game once on this build, wait out the loading movie, enter a level, and stay in a passage with
in-game dialogue/voice for roughly half a minute (the muddy passage is what is being measured), then quit normally; no setting has to be
changed. Then say so, and this case reads the files itself - no listening comparison is needed from the player beyond the one they
already made.

Not done: no launch (the run is the player's), no listening claim, no rate rewrite, no effect or submix change, no `prod.keys` and no game
file read, and the parked entry's 48 kHz proposal (its section 5) left at "pending approval" - it is now a conditional second step, not a
plan to execute as written.

#### Addendum, same round (2026-11-26 20:1x): new player information folded in - the muddy passage is the INTRO NARRATION, the MUSIC is muddy too, and one run must now answer the mix-wide question plus the 8 kHz arithmetic

The player's new statements, in their words: the muddy passage is **45 s to 70 s after tapping Run**, and it is the **intro narration**,
not an in-level cue ("人声依旧很糊" was about the narration they had just heard); and after enabling all the sound effects they heard
that the **background music is muddy as well** - they suspect voice and music share one channel. Nothing above was launched from here; the
two statements were checked against the runs' own logs before anything was aimed.

**(1) Which renderer was alive at 45-70 s - confirmed, not assumed.** From this build's own run (`ports/MinecraftDungeons-data/log.txt`,
the 20:01-20:03 verified run):

| `log.txt` | renderer | rate | geometry |
|---|---|---|---|
| `:374` 2.692 s | **#0 opens** | 48000 Hz, 240 samples/frame | 2 mix buffers, 0 submixes, 4 voices, 0 effects |
| `:741` 3.601 s | **#1 opens** | 32000 Hz, 160 samples/frame | 4 mix buffers, **1 submix**, 64 voices, **3 effects** |
| `:773` 4.608 s | #1 | - | `rendered 200 frames, 0 of them not silent` (its first 20.3 s are silent) |
| `:1444` **23.543 s** | **#0 closes** | - | `its render thread stopped, its output closed` |
| `:4646` 63.785 s | #1 | - | `rendered 12000 frames, 5131 of them not silent` |
| `:4748` 123.882 s | #1 | - | `rendered 24000 frames, 12937 of them not silent` |
| `:4773` 133.882 s | #1 | - | last render-time line; the run suspends at 143.334 s (`[hold]`) |

So from **23.543 s to the end of the run the only renderer producing audio is #1**, and the narration the player pins at 45-70 s is played
**through the game's own 64-voice mixer at 32 kHz**, through its 1 submix and its 3 effects - exactly the renderer and the window the 14th
round measured and found cut at ~3.5 kHz. The player's attribution and the log agree; renderer #0 (the movie path, 48 kHz, bit-exact to the
host's output) is dead by 23.5 s and cannot be what they hear at 45-70 s. A detail that fits: this run's #1 became non-silent at 23.9 s
(3.601 + 20.3), right as #0 closed - the narration starts where the movie's audio path ends.

**(2) The music being muddy changes the question: mix-wide, not voice-specific.** If the voice and the music are cut the same way, then the
band limit is not on one voice: it sits on the **program path** - the submix, an effect on it, or a rate conversion applied to everything
that goes into it. Sound effects (uncompressed/ADPCM assets loaded into voices, mixed straight into the main buffers) sound clean, and that
is the asymmetry the player reports. So this round's aim is the mix-wide comparison, not the per-voice one: **the same measurement is taken
in two windows of one run - the narration window and a music-only window later in the level** - and the cutoff is looked for identically in
both. If music and narration are cut at the same frequency, the per-voice hypothesis is dead and the submix/effect stage, or the streamed
source, is the only remaining place.

What the 13th run's own dump already says about the music: **it cannot say anything** - `evidence/r13/ab32.pcm.1` is silent from 64.0 s to its
end (213.5 s; per-second RMS 0.0, `aud14_perSec.py` run again here over 60-130 s), so in that run no music was playing at all. That is why
the music window has to come from a new run with the player's audio settings as they are now (music and all effects on), and why the run's
length matters: the dumps are 262 s long at this cap, so the music window has to fall inside that.

**(3) The 8 kHz arithmetic, and what in the logs can see it.** A program mixed at 8 kHz and declared/upsampled as 32 kHz would die at
~3.5-4 kHz (Nyquist 4 kHz, the anti-image filter's skirt inside it) - exactly the measured wall - while a genuine 32 kHz mixer cannot produce
it (Nyquist 16 kHz). The two forms of that defect are separable: **sample-repeat (zero-order hold)** upsampling would leave the baseband's
images at 8, 16, 24 kHz (loud, unmistakable, and *absent* from `evidence/r13/ab32.pcm.1`: nothing above 3.5 kHz at all, -40 to -75 dB),
while **properly filtered** 8 kHz production would show a clean brickwall just under 4 kHz - which is what the dump shows. So the question
is not "is the file sampled at 32 kHz" (the blocks are 160 samples at a 200/s block rate, `:741`) but **what rate the samples were
produced at before they entered the mix**. Three things in the new run answer it, none of them a behaviour change:
  - **the mixer's own geometry** - `log.txt:741`: the guest asked for 32000 Hz/160 samples and the host declared exactly that; the new
    geometry line reprints it beside the command list's fields and the submix/effect counts, so a disagreement between what the guest asked
    its DSP for and what the command list declares would be visible instead of inferred;
  - **the rate the decoder actually produces** (new, see the code below): samples delivered per second of wall time, per decoder, for both
    the single-stream and the multistream class. A streamed narration or music track decoded at 8 kHz shows `~8000 Hz produced` even if the
    guest asked for 32000 - and if hwopus is not on this path at all, no line appears in the window, which is equally decisive;
  - **the mix buffers themselves** (P2): a submix buffer that is already a brickwall under 4 kHz while the main buffers carry the clean SFX
    band is the submix/effect answer, and it needs no rate hypothesis at all.

**Code added for this addendum** (same env gate, log-only, no behaviour change; `hle_codec.c` first line, `hle_audren.c` second):
- `nxnative/dm/host/hle_codec.c:16-43` - `dec_slot()`/`dec_final()`, a per-decoder record `{hw, calls, samples, bytes, ns0, ns}`: at the
  **100th decode** and again at **Finalize** the host prints calls, samples, bytes-in, elapsed seconds and **`%0.f Hz produced`**
  (= samples/elapsed: a stream decoder runs in real time, so that IS its production rate). Called from both decode hooks - the single-stream
  at `:99` and the multistream at `:163` (`DecodeOpusMultiStreamInterleavedWithHardware`: streamed music in this game is the multistream
  class, so it must not be missed). Cap raised from 20 to 40 lines a run (`:14`) to fit two lines an open plus two lines a decoder.
- `nxnative/dm/host/hle_audren.c:111` - `rend_t` now keeps the parameter the guest opened with (`p_rate, p_spf, p_mix, p_sub, p_voices,
  p_effects, p_sinks`), filled at `:331-333` from `param` (the same fields `:297` has always logged); the mix dump's geometry line gained
  `(%u blocks/s)` (`:204`) and a second line (`:206-208`) printing that parameter - so the run's log states, in the mix dump's own block,
  what the guest asked its DSP for and that the program path runs through **1 submix and 3 effects**.

**One run, and what each file/window answers.** (Launch it once; nothing else changes; `evidence/r17/env.txt` is the pack's `env.txt`.)

| file (pack folder) | window | question it answers |
|---|---|---|
| `log.txt` `codec:` lines | whole run | does hwopus decode the narration/music at all, at what requested rate, and at what **produced** rate (`-> %0.f Hz produced`) |
| `log.txt` mix-dump geometry lines | first sink block | the guest's parameter (rate, samples/frame, mix buffers, submixes, effects) vs the command list's fields and block rate |
| `abmix.pcm.1.b0..b3` (renderer #1, int32) | narration 41-66 s, music 71-126 s of the file** | which buffer carries voice/music and whether its spectrum is already cut at 3.5 kHz **inside the guest's mixer** (submix/effect vs source) |
| `abmix.pcm.0.b0..b1` (renderer #0) | its 20 s | the movie path's buffers, for the same comparison (a class that is known clean) |
| `ab32.pcm.1` (sink input, int16, pre-downmix) | same two windows | the program as the sink receives it: both windows cut identically = mix-wide, not per-voice |
| `ab32.pcm` / `ab48.pcm` + `.1` | same | the host's post-resample output, to keep proving the host stage adds nothing |
| `frame_000700..002200.ppm`, `[vk]` lines | - | the picture stays as verified (magenta 0 px) - a crash would end the round before audio |

**File time base, stated so the windows can be found:** the dumps start at the renderer's first sink block, i.e. **dump t = 0 is `log t ≈
3.6 s`** for renderer #1 (open at `:741` 3.601 s). The player's narration window (log 45-70 s) is therefore **dump 41.4-66.4 s** - which is
also why the 14th round's "42-60 s" window lands on it. The music window is whatever the player's stay in the level produces after that;
the run must keep going long enough (≈60 s more) and the player should stay in the level with music playing.

**What each outcome would justify** (no fix is chosen until these read):
- **decoder produces ~8000 Hz for narration and music** -> the cause is the streamed decode (host side, `hle_codec.c`: the guest's requested
  rate is being honoured where it should be overridden, or the substituted decoder is fed a work buffer sized for another rate); fix is one
  line there, tested in a separate run.
- **decoder produces 32000/48000 Hz, and the submix buffer (`abmix` b2 or b3) is cut while the main buffers are not** -> an effect/submix on
  the program path; the fix belongs to the effect's parameters (profiles/env side; possibly `DM_GAME_*` row), not to a resampler.
- **every mix buffer is cut at 3.5 kHz in *both* windows while the decoder produces a full-rate output** -> the band limit is inside the
  guest's own stream/asset path (the game's data), and no host fix exists: the case becomes "upstream, not ours", with the numbers to prove it.
- **the buffers are clean and only the sink input is cut** -> the host's own mix stage (`hle_audren.c`), which nothing so far predicts; then
  the probe deepens one level (the sink's input buffer as the guest wrote it vs what the host passes on).

**Not done:** no launch, no fix, no rate rewrite, no effect or submix change, no listening claim. The 48 kHz lever stays unexecuted, and it
now has *two* conditions rather than one: it can only matter if the decoder is full-rate and the buffers are clean.

#### Addendum 2, same round (2026-11-26 20:1x): the music judgement comes from the SETTINGS screen, so the menu is the second window - the run's design, second by second

Provenance: the player's own words. The **in-level** background music cannot be judged by them - in play it is masked by other sounds ("干扰"),
so what they call muddy music is the **music heard on the settings/menu screen**, which they open precisely because it is clear there. This
does not change the attribution and it does not weaken the mix-wide question; it changes **where the second window is taken**: not "stay in the
level and listen to the BGM", but "open Settings and sit there". No plan below asks the player to isolate in-level music.

**(a) The old prohibition is lifted for this run.** The 12th-13th rounds told the player not to open the backpack, map or settings while the
frames were being read, because every extra screen was another render path in a magenta measurement. The rendering track is now closed
(the entry above: magenta 0 px, player's verdict, no new `[RED]`), so for this run **opening Settings and staying there is exactly what is
wanted** - it is a legitimate measurement window for the audio track, and it costs the rendering read nothing.

**(b) Attribution, confirmed from the log and unchanged.** Renderer #0 closes at `log.txt:1444` 23.543 s and the run ends at 143.334 s; between
them the only renderer with an output is **#1** (32 kHz, 64 voices, 1 submix, 3 effects, `:741`). Both windows the player names - the
narration at 45-70 s and the settings music - are therefore the **same program mix** of the same renderer. If the menu music shows the same
~3.5 kHz edge as the narration, the defect is **mix-wide** (master effect, submix, or a rate conversion applied to the whole program), not
per-voice; if the menu music is wide and the narration is not, the narration's own source/voice path is the place, and the submix is innocent.
That comparison is the point of the second window, and it needs no listening from the player.

**(c) The run's timeline, as the player should play it** (one launch; nothing changed, nothing to configure; music and effects left ON as they
are now, because that is the state that reproduces the mud):

1. Tap **Run**. Do not skip or interrupt the loading/attract movie (renderer #0 plays it; its audio is the clean reference and is recorded for
   exactly that reason).
2. Let the **intro narration** play from beginning to end - that is the passage the player pins at 45-70 s after tapping Run, and the level
   starts around it. Do not touch anything until it is over.
3. **Then open Settings** (within a few seconds of the narration ending, ideally right after it) and **stay on that screen for 40 seconds**,
   without changing anything. This is the menu-music window. If the screen's music loops, one full loop plus a little is enough; 40 s is the
   target, more is harmless.
4. Quit normally (back to the app), no need to play further.

**(d) Which file and which seconds are which window.** The dumps start at a renderer's first sink block, so **dump t = 0 is `log t ≈ 3.6 s`**
for renderer #1 (`:741` 3.601 s; round 13's own dumps confirm it: #1's first non-silent block was dump 20.3 s = log 23.9 s, while `:1444`
closes #0 at 23.543 s).

| window | `log.txt` time | dump second (`ab32.pcm.1`, `abmix.pcm.1.b0..b3`, `ab48.pcm.1`) | what plays |
|---|---|---|---|
| movie / loading | 0-23.5 s | - (renderer #0's own files: `ab32.pcm`, `ab48.pcm`) | AAC movie audio, the clean reference |
| **narration** | ≈24-68 s (player: 45-70 s) | **≈20-65 s** | the narration through the 64-voice mixer - the window the 14th round measured |
| **settings/menu music** | from the tap that opens Settings | **from that tap's log time minus 3.6 s, for 40 s** | the menu music alone, no gameplay noise |

**The menu window is located, not guessed**: `DM_TOUCH_LOG=1` is armed, so the tap that opens the Settings screen is a timestamped line in
`log.txt`; minus the 3.6 s offset it gives the exact dump second where the menu music starts, and the two extra frame shots
(`DM_VK_SHOT=…,2500,2800`) show the settings screen itself in the picture, which cross-checks the same second from the rendering side. That is
how the two windows are separated without the player having to report anything but "I opened Settings when you said".

**(e) Caps and coverage (checked, not assumed).** At 32 kHz stereo the sink dump runs 128,000 B/s, so `DM_AUDREN_RAW_MAX=33554432` covers
**262 s** (the run above reaches dump ≈110 s); the mix dump is int32 at 640 B a block and 200 blocks/s, so `DM_AUDREN_MIX_MAX=33554432` also
covers **262 s a buffer** - both windows fit with room for a slow player. `DM_AUDREN_DUMP` (the 48 kHz post-resample file) has no cap of its
own and is written until the renderer closes. Free space on the phone: 196 GB; this run's maximum footprint is ~190 MB (renderer #1's four
mix files plus renderer #0's two, plus the two sink files and the two 48 kHz files).


---

### 2026-11-26 (18th run, evidence/r18) audio: the "3.5 kHz wall" does not survive a per-band re-read - the submix/effect layer is excluded, the host is proven transparent, and the decoder rate is still unmeasured (status: open)

Symptom under test: voice, music and (new) ambient all sound muddy on the in-level program path (renderer #1, 32 kHz). Round 14 read a hard spectral cutoff at ~3.5 kHz on `evidence/r13/ab32.pcm.1` 42-60 s. This round armed the decoder-rate probe (`hle_codec.c`) and the mix-buffer probe (`hle_audren.c`) and measured the run of 20:27-20:29 (runtime `runtimes/01006c100ec08000/libdmplay.so` md5 f7043c82033f321b7cbd85942a700c3d, 2,323,248 B). All analysis below is on the copies in `evidence/r18/`; nothing was re-run, rebuilt or changed.

**What the run's own log says first (verified, and it corrects two earlier assumptions).**

- Renderer #1 (the program mixer): `log.txt:749` "mix buffers 0..3 of 10 declared, int32 160 samples a block at 32000 Hz, the DeviceSink reads 2 input(s) [0,1]"; `log.txt:750` the parameter the guest opened with: **32000 Hz, 160 samples a frame, 4 mix buffers, 1 submix, 64 voices, 0 effects, 3 sinks**. The "3 effects" the 14th-round entry carries is wrong: `p_effects = 0`. A renderer that declares **no effect instance** cannot colour its program through an effect; the single submix is a routing bus. This is the guest's own declaration, so it is authoritative.
- Renderer #0 (movie path): `log.txt:266,267` - 48000 Hz, 240 samples a block, 2 mix buffers of 8, **0 submixes, 0 effects**, 4 voices; closed at 23.323 s (`log.txt:1487`).
- `DM_TOUCH_LOG=1` produced **zero** lines in this log (no `touch read`, no `gesture #`; the only "touch" string is the Vulkan quirk at `log.txt:106`). The tap that opened Settings is therefore **not** timestamped, and the menu window had to be located another way (below). Side finding for the app, not this case: the tap probe does not see this title's input.
- The run reached 3000 presents (111.910 s) and was put to background at 116.351 s; the dumps cover 113.0 s of renderer #1.

**1. Layer verdict: (2) excluded, (1) unmeasured, the host proven transparent - so the cause is inside the guest's program, but which layer cannot be told from this run.**

**2. Per-buffer evidence.**

The mix dump writes **mono int32 per buffer**, 160 samples a block, 200 blocks/s, 640 B a block (`hle_audren.c:196-211`), and the sink's inputs are `mix + input * samples` (`hle_audren.c:474`). Measured on the four renderer #1 buffers (112.99 s each):

- **b2 and b3 are all-zero for the whole run** (per-second RMS 0.0 in all 112 s). Only b0 (left) and b1 (right) carry signal. There is **no separate submix/aux bus in the dump**: the whole program - voice, music and ambient together - is in the same two buffers. That settles the *structural* half of the player's (c): whatever colours one element colours all of them, because there is only one program.
- Absolute band energy (dBFS, Hann/2048 FFT, window **dump 51-60 s = log 54.3-63.3 s**, the loudest sustained programme section of the run):

| band (Hz) | sink L (= b0 clamped) | sink R (= b1 clamped) | mix b0 | mix b1 | movie b0 (`abmix.pcm.0.b0`, dump 2-12 s) |
|---|---|---|---|---|---|
| 20-500 | -40.80 | -46.06 | -40.80 | -46.06 | -31.58 |
| 500-1750 | -43.41 | -43.53 | -43.41 | -43.53 | -39.89 |
| 1750-2750 | -54.29 | -58.35 | -54.29 | -58.35 | -49.47 |
| 2750-3500 | -48.72 | -49.01 | -48.72 | -49.01 | -54.89 |
| 3500-6000 | -49.42 | -51.06 | -49.42 | -51.06 | -55.10 |
| 6000-12000 | -49.65 | -50.77 | -49.65 | -50.77 | -57.72 |
| 12000-16000 | -61.24 | -61.20 | -61.24 | -61.20 | -67.35 |
| total | -37.7 | -40.0 | -37.7 | -40.0 | -30.9 |

L/R correlation in that window is **+0.787** (not the 0.999 of the 14th round), so L and R are the same program but not the same signal - the per-buffer tables are not identical columns by construction, and b0/b1 differ by up to 5 dB below 500 Hz.

- Relative shape (500 Hz bands, mono sum, the exact method of round 14 - implemented here and **validated by reproducing r13's published numbers to the second decimal**: `r13/ab32.pcm.1` 42-60 s gives 500-1000 20.66%, 1000-1500 14.43%, 1500-2000 18.62%, 2000-2500 -25.88 dB, 3500-4000 -32.35, 5500-7000 -3.4..-7.1, 12000-15000 -9..-19).

**The wall is not a wall, in either run.** On r18 the voice window (dump 51-60) reads, relative to its peak band (0-500):

| band | rel dB | share |
|---|---|---|
| 2000-2500 | -16.3 | 0.86 % |
| 2750-3500 | -7.1 / -9.7 | 7.24 / 3.94 % |
| 3500-5500 | -18.8 .. -19.9 | 0.37 / 0.49 / 0.40 / 0.42 % |
| **5500-7000** | **-8.0 / -9.1 / -12.4** | **5.90 / 4.50 / 2.14 %** |
| 7000-12000 | -22.4 .. -35.3 | <= 0.21 % |
| 12000-16000 | -21.6 .. -33.3 | 0.26 .. 0.02 % |

i.e. there is a **hole at ~7-11.5 kHz** and a **rebound at 5.5-7 kHz**; the 3.5-5.5 kHz region is 19-20 dB down but not empty, and 12-16 kHz is alive again. The same structure, deeper, is in the 14th round's own window: r13 42-60 s has 5500-7000 at -3.4..-7.1 dB = **22 % of that window's energy**, which the round-14 sentence "nothing from 3.5 to 11.75 kHz" left out. **A decode at 8 kHz would brickwall at 4 kHz and could not produce the 5.5-7 kHz and 12-16 kHz energy**, so the specific "8 kHz decode" story is not what the data shows; what the data shows is a notched, dull programme. This correction belongs in the case file before any rate experiment is chosen.

- Other windows, same method (relative to their own peak band):
  - **in-level, no voice: dump 70-90 s** (= log 73.3-93.3 s; RMS 19.3 = -64.7 dBFS): 2000-2500 -25.7, 3500-5500 -30.6..-36.9, 5500-7000 -13.0..-14.6, 7000-8500 -35, 12000-16000 -18.4..-22.9. **The same notch positions as the voice window** - the shape follows the path, not the element. But at -64.7 dBFS this window is 25 dB below the narration and cannot adjudicate "ambient sounds muddy" on its own.
  - **Settings/menu: dump 92-112 s** (= log 95.3-115.3 s): 90.71 % of the energy below 500 Hz, 1500-2000 -11.7 (6.17 %), 2000-2500 -37.0, 3500-5500 -38.5..-43.5, 5500-7000 -33.8..-38.4, 12000-16000 -45.1..-48.6. Dull, but dull because it is a bass-dominated menu cue with almost nothing above 3 kHz - **not** the voice's notch shape. Located, not guessed: the loudest single sample of the run (peak 8594 = -11.9 dBFS, b0 RMS 960.0) is at **dump 92 s**, i.e. log 95.2 s, 0.3 s before the 2500th present whose frame shot exists (log 95.49 s) - a UI hit, which is the only timestamp this run offers.
  - **movie control** (`abmix.pcm.0.b0` 2-12 s, 48 kHz): a monotone rolloff, no rebound anywhere - 3500-4000 -28.8, 5500-6000 -33.1, 6500-7000 -35.5, 8000-9000 -38.1, 12000-12500 -43.1, first band 40 dB down at 10 kHz. No notch structure and no hole at 7-11 kHz.

**3. Does the sink input equal a mix buffer sample for sample? Yes, exactly.**

- `abmix.pcm.1.b0` (int32, 3,615,744 samples) clamped to 16 bits equals `ab32.pcm.1` channel 0 for **all 3,615,744 samples, 0 mismatches, max deviation 0**; b1 equals channel 1 the same way (`ab32.pcm.1` holds one extra block: 3,616,256 samples).
- The host's post stage adds nothing either: `ab32.pcm.1` vs `ab48.pcm.1` in dump 51-60 s differs by -0.17 dB (0.5-1 kHz), -1.75 (1-2 kHz), -0.06 (2-3 kHz), -0.22 (3-3.5 kHz), +0.20 (3.5-4 kHz), -0.08 (4-5.5 kHz), +0.44 (5.5-7 kHz), -0.14 (7-8 kHz), -0.25 (8-12 kHz), -2.60 (12-16 kHz).
- Consequence: **nothing the player hears is added by the host's sink path on this build.** The notch/dullness is in the guest's own 32 kHz program buffer, already at `abmix.pcm.1.b0`.

**4. The decoder lines: what is printed, what is missing, and why.**

Printed: exactly **8 lines**, all constructors - `log.txt:1864,1865` (28.334 s), `2226` (29.784), `2281` (34.989), `2343,2344` (40.677), `2345` (40.682), `2370` (43.202). All eight are "HardwareOpusDecoder constructed (single stream, option 0)".

Missing: **zero** `Initialize %p` lines and **zero** `Hz produced` lines - neither the requested rate nor the produced rate of any decoder exists in this log.

Why (not the cap): the cap is 40 lines a run (`hle_codec.c:14`) and only 8 were used. The structural reason is the substitution the host itself makes: the constructor hook (`hle_codec.c:49-57`) builds the **SDK's software `OpusDecoder` object in the game's own memory**, so the guest's virtual `Initialize` (slot 5 of `IOpusDecoder`) and `DecodeInterleaved` (slot 10) go straight into that object's code and never enter a host function. The two probe lines both live on the **C interface** (`hle_codec.c:66-78` for Initialize, `dec_slot()` calls at `:99` and `:163` for the decode rate), which this title never calls - and `HLE_FORCE` only rewrites load-time GOT/PLT references (`hle.h:33-40`), not guest-internal virtual dispatch. So the missing lines are explained by the code path, **not** by the cap and **not** by "the guest never initialised a decoder" (the 8 decoders were opened at 28.3-43.2 s and audio plays). **No decoder's produced rate is known, and none can be shown to be below 32 kHz.**

**5. The player's four statements, adjudicated.**

- **(a) "the muddy passage is the intro narration, 45-70 s from Run" - consistent, not independently confirmed.** The run's loudest sustained programme section is dump 51-60 s = log 54.3-63.3 s, which lies inside the claimed window (dump 42-67 s = log 45-70 s); the eight decoders open at log 28.3-43.2 s, i.e. just before it. What is missing is the tap: the touch probe logged nothing, so "45-70 s after tapping Run" is the player's statement, not a measurement.
- **(b) "music is muddy too, judged in Settings" - cannot settle.** The Settings window can be placed at dump 92-112 s (UI hit at dump 92 = log 95.2 s), and its programme is genuinely dull (all bands above 3.5 kHz are -33 to -55 dB below its peak band) - but it is a bass-dominated cue at 90.7 % under 500 Hz, so "dull" here is its own timbre, not the narration's notch shape.
- **(c) "ambient is muddy too and may share one path" - the sharing is confirmed structurally, the muddiness is not measurable at its own level.** Only two buffers exist in the program (b2/b3 all-zero), so voice, music and ambient are by construction one path; the 70-90 s window shows the same notch positions as the voice window. But that window is at -64.7 dBFS, 25 dB below the narration, so the dump cannot say whether the ambient element itself is band-limited.
- **(d) "a run with all other SFX muted, ambient only" - yes, it would add information, and it is the cheapest lever that does.** With music and SFX muted the ambient element rises by the level of the removed elements and the same band table becomes decisive: measure the band table at the second where the player says ambient is audible (one full second of ambient is enough) and compare it with the narration's dump 51-60 s table above. If 3500-5500 stays ~19 dB down while 5500-7000 rebounds - the path is colouring everything; if ambient runs continuous to 12-16 kHz - the voice's own source is the narrow but not the path. That run needs no code.

**Proposed fix: none yet - and specifically not the 48 kHz renderer experiment, whose premise ("a wall at 3.5 kHz from an 8 kHz decode") this run contradicts.** Two things are excluded by measurement (the host's sink path: byte-exact; the submix/effect stage: 0 effects declared), and the one layer still open (the decode / per-voice rate conversion) is unmeasured.

**The next single probe that would settle layer (1)** - no behaviour change, one file, ~40 lines in `nxnative/dm/host/hle_codec.c`: in the constructor hook (`:49-57`), after `soft_ctor(self)`, copy the substituted object's vtable (`*(void ***)self`, 10 slots) into host memory, replace slot 5 (Initialize) and slot 10 (DecodeInterleaved) with trampolines that log `rate, ch` once and accumulate `samples/elapsed` exactly as `dec_slot()` already does, then tail-call the original slot; point `*(void ***)self` at the host copy. This catches the virtual calls the C-interface hooks cannot, and it is the only thing that turns "the decoder might produce 8 kHz" into a number. Its output would be read as: `~8000 Hz produced` for the narration decoders = the source layer, a host-side question in `hle_codec.c`; `32000 Hz produced` = the source is full-rate and the notch comes from the guest's own voice DSP/data, i.e. no host fix (layer 3).

Evidence files: `evidence/r18/{log.txt,env.txt,ab32.pcm,ab32.pcm.1,ab48.pcm,ab48.pcm.1,abmix.pcm.0.b0..b3,abmix.pcm.1.b0..b3}`; analysis scripts `$TMPDIR/{ana.py,tab.py,ppm2png.py}`. No code was changed, nothing was rebuilt, nothing was launched.

## Timeline (18th round)
- 2026-11-26 20:36 read the run's log: renderer #1 declares 32000 Hz / 160 spf / 4 mix buffers / 1 submix / 64 voices / **0 effects** / 3 sinks (log.txt:750) - the "3 effects" of the 14th-round entry is corrected; DM_TOUCH_LOG printed nothing, so no tap timestamp exists.
- 2026-11-26 20:40 proved byte-exactness: abmix.pcm.1.b0/b1 clamped equal ab32.pcm.1 L/R for all 3,615,744 samples (0 mismatches) -> the host's sink path adds nothing; b2/b3 are all-zero for 112.99 s -> one program, no separate submix bus.
- 2026-11-26 20:45 re-ran the 14th round's band method (validated: it reproduces r13's published table exactly): the "3.5 kHz wall" is a hole at 7-11.5 kHz with a rebound at 5.5-7 kHz (22 % of r13's window energy) - an 8 kHz decode cannot produce that, so the rate story is not what the data says.
- 2026-11-26 20:50 located the Settings window by the run's loudest sample (dump 92 s, peak 8594) instead of a tap: menu cue is 90.7 % below 500 Hz, dull in its own right; ambient window 70-90 s is at -64.7 dBFS, 25 dB below the narration.
- 2026-11-26 20:52 decoder probes: 8 constructor lines used of a 40-line cap; no Initialize and no produced-rate line, because the guest drives the substituted software object through its vtable and the probes sit on the C interface - layer (1) stays unmeasured. Plan written: vtable wrapper in hle_codec.c, plus the player's ambient-only run as the zero-code lever. (status: open)

(status: open)

---

### 2026-11-26 (19th round, evidence/r19) audio: the DECODER VTABLE WRAP is armed - the produced decode rate becomes observable for the first time (status: open - probe armed, waiting for the player's run)

Symptom under test: the same one layer the 18th round left unmeasured - **what rate the Opus decoder actually hands renderer #1's 32 kHz mixer**. Nothing was launched, no profile row was
touched (`env.txt` byte-identical to `evidence/r19/env.before-r19.txt`, 25 `DM_` rows), `hle_audren.c` untouched, no pack re-built.

**Why a wrap and not another C-interface line (the 18th round's structural finding, unchanged).** The 20:27-20:29 run printed 8 `HardwareOpusDecoder constructed` lines and **zero**
`Initialize` / `Hz produced` lines with only 8 of the 40-line cap used. The constructor hook substitutes the SDK's software `OpusDecoder` *in guest memory* (`hle_codec.c:49-57`), so the
guest drives that object through its **vtable**; the C-interface probes and `HLE_FORCE` (GOT/PLT only, `hle.h:33-40`) never see those calls. The wrap is the only place inside the
substitution path that does.

**What was added (one file, `nxnative/dm/host/hle_codec.c`, new block at lines 45-181 + `#include <mach/mach.h>` at line 6; no other file changed).** After `soft_ctor(self)` in the
`_ZN2nn5codec19HardwareOpusDecoderC1Ei` hook (now line 174-182) the object's `vptr` is read, the table it points at is **copied into host memory** (`static void *g_vt[2+24]`, alive for the
process lifetime, `[0]` offset-to-top and `[1]` typeinfo copied verbatim so Itanium `type_info` paths keep working, the vptr points at `&g_vt[2]`), and three slots are replaced:
`Initialize`, `Finalize`, `DecodeInterleaved`. Every other slot keeps its original function pointer. Each wrapper logs and then calls **the slot's own original pointer with the caller's
own arguments** (`opslot8`, an 8-integer-argument shape that carries any of these signatures unchanged on AAPCS64 - the callee ignores arguments it does not take; return value is x0 either
way). The `DecodeInterleaved` wrapper feeds the existing `dec_slot()` accounting (samples over wall time), so the 100th decode prints the produced rate and the `Finalize` wrapper calls
`dec_final()` for the whole-life line - the same two strings the 18th round's C-interface probe intended, now on the path the guest really uses. **Everything is behind `DM_CODEC_LOG`**:
with the switch off `codec_vt_wrap()` returns before reading anything - no table is copied, no `vptr` is written, no wrapper is installed (behaviour identical to `probe18`).

**HOW THE SLOTS WERE IDENTIFIED (no index was trusted).**
1. *Headers: not available here.* There is no `nn/codec` header in the tree (`grep DecodeInterleaved` over all `*.h` in `$NX2A_REPO` finds nothing but `hle_codec.c` itself), so a static
   verification of the layout is impossible on this phone - which is exactly why the probe resolves the slots at run time instead of hardcoding 5 / 10.
2. *By name, at run time, from the guest's own symbol table.* `vt_name_slots()` (`hle_codec.c:69-86`) does one pass over the module's `DT_SYMTAB` (`module_t.symtab/.strtab/.nsym`,
   `dm.h:66-70`) and, for every slot address, collects the mangled name(s) of the defined symbols at exactly that address - the reverse of `guest_sym()` (`loader.c:139`), the same
   table `crash_addr_str()` prints from. The slot is then picked by **mangled-name token**, never by index (`hle_codec.c:107-112`): `InitializeE`, `FinalizeE`, `DecodeInterleavedE`.
   The tokens carry the mangled name's terminating `E` **on purpose**: `IsInitialized` (= `Initializ`+`ed`) contains the substring `Initialize`, so the naive test would have picked the
   wrong slot and logged a `bool` return as an init rate - checked with the four candidate strings before the build.
3. *Bounded by the class's own table symbol.* The dump also scans for the symbol whose address is `slots[0]-16` and takes its `st_size`; the slot count is `size/8-2`, and the table is
   additionally cut after the `DecodeInterleaved` slot (the class's last virtual). The wrap line states whether the object's `vptr` **IS** the SDK's `_ZTVN2nn5codec11OpusDecoderE+0x10`
   (or that this SDK does not export it), so the class of the substituted object is named in the log too.
4. *No fault on a wrong guess.* All guest reads go through `vm_read_overwrite` (`vt_read`, `hle_codec.c:64-68`, the call `hle_fpslock.c:34` / `hle_movie.c:122` already use): it fails
   instead of taking a SIGSEGV, so an unexpected layout produces a `[RED]` line, not a crash. If no slot resolves to `DecodeInterleaved` nothing is wrapped at all and the guest keeps its
   own table (log: `[RED] codec: no slot among the N resolved to a DecodeInterleaved symbol`). A guest that rewrites the object's `vptr` is logged (`codec: the object at %p no longer
   points at the host table ...`) instead of being followed blindly.

**What is deliberately NOT assumed:** the *signature* of the decode slot. The samples pointer is read from the argument the C interface's own order puts it in (`a2`, i.e.
`(size_t *consumed, int *samples, int16_t *out, size_t out_size, ...)`), with a safe read and a plausibility test (1..16384); when that does not hold the log says
`the samples argument is not readable/plausible ... so the produced rate is not measurable from this call` instead of printing a number. The `Initialize` line prints the **eight raw
arguments** and, beside them, which one looks like a rate and which like a channel count (`rate-like N Hz at arg i, channels-like C at arg i`); the slot's mangled name in the dump gives
the parameter list, so the reading can be checked rather than believed. The multi-stream class (`HardwareOpusMultiStreamDecoder`, 12 slots) is **not** wrapped: this title's log has 8
single-stream decoders and nothing else.

**Build.** `python3 -m porter rebuild-runtime ../ports/MinecraftDungeons-data --allow-profile-drift`, exit 0, `compiled 204 sources, 0 failed` (log `evidence/r19/rebuild.log`, 839 B; the
`[RED] ... ue_malloc.tsv or fps_locks.tsv` line is the known pre-existing one). New runtime `runtimes/01006c100ec08000/libdmplay.so`, md5 **`60a4a2b5444d5eb5accfea068209343b`**,
**2,329,056 B**, mtime **2026-11-26 20:55:41** (was `f7043c82033f321b7cbd85942a700c3d`, 2,323,248 B): all six new format strings are in the binary (`vtable wrapped`,
`vtable slot %d`, `virtual Initialize (vtable slot`, `InitializeE`, `FinalizeE`, `DecodeInterleavedE`). `env.txt` verified afterwards: **identical**, 25 `DM_` rows, `DM_CODEC_LOG=1` still
armed. Rollbacks: the pre-probe runtime `evidence/r19/libdmplay.so.probe18` (`f7043c82…`) and the arm's `evidence/r19/env.before-r19.txt`; this round's binary is also kept as
`evidence/r19/libdmplay.so` and the changed source as `evidence/r19/hle_codec.c.r19`.

**What the next run's log must contain** (grep `log.txt`): `vtable wrapped (`, then one `vtable slot ` line per slot with its guest address and mangled name, a `virtual Initialize (vtable slot`
line per decoder with its raw arguments, and at least one `Hz produced` line. Reading it: `vtable wrapped (...): Initialize slot 4, Finalize slot 5, DecodeInterleaved slot 9` would
confirm the engine's documented order (`IsInitialized` 3); a produced rate near **32000 Hz** means the decoder is full-rate and the notch at 7-11.5 kHz is the guest's own voice DSP/data
(layer 3, no host fix); a produced rate near **8000/16000 Hz** would put the band limit in the decoder and make it a host-side question in `hle_codec.c`. A `[RED] codec: no slot among`
line means the names were not exported by this SDK - then the `vtable slot` dump still names every slot by address and the wrap is a plain copy (no behaviour change).

Evidence: `evidence/r19/{rebuild.log, libdmplay.so, libdmplay.so.probe18, hle_codec.c.r19, env.before-r19.txt}`. No launch was made and none was attempted.

## Timeline (19th round)
- 2026-11-26 20:48 read the 18th round's evidence again and confirmed the structural reason: 8 ctor lines, 0 `Initialize`, 0 produced-rate lines, cap not reached (`r18/log.txt:1864,1865,2226,2281,2343,2344,2345,2370`), and `r19` already holds the rollback pair (`libdmplay.so.probe18`, `env.before-r19.txt`).
- 2026-11-26 20:50 searched the tree for a static proof of the vtable layout: no `nn/codec` header exists (`grep DecodeInterleaved` over `*.h` finds only `hle_codec.c`), so the slots had to be resolved at run time from the module's own symbol table - `module_t.symtab/.strtab/.nsym` are public in `dm.h`, and `ngc_vtable()` (`hle_misc.c:113-135`) is the precedent for a host table with the two Itanium header words copied.
- 2026-11-26 20:52 wrote the wrap into `hle_codec.c` (lines 45-181): host copy of the table, three slots replaced (`Initialize`, `Finalize`, `DecodeInterleaved`), wrappers log then call the original pointer, all guest reads safe through `vm_read_overwrite`, whole block behind `DM_CODEC_LOG`.
- 2026-11-26 20:53 caught the one mistake that mattered: `IsInitialized` contains the substring `Initialize`, so the naive name test would have wrapped slot 3 and logged a `bool` as an init rate; the tokens now carry the mangled terminating `E` (`InitializeE`, `FinalizeE`, `DecodeInterleavedE`), checked against the four candidate mangled strings before compiling.
- 2026-11-26 20:55 rebuild 1 (exit 0, 204 sources 0 failed, md5 `d5e6cf48…`) then, after the token fix, rebuild 2: exit 0, `compiled 204 sources, 0 failed`, `runtimes/01006c100ec08000/libdmplay.so` md5 `60a4a2b5444d5eb5accfea068209343b`, 2,329,056 B, 20:55:41; `env.txt` verified byte-identical to `env.before-r19.txt` (25 `DM_` rows). No launch.

(status: open - probe armed, waiting for the player's run)

### 2026-11-27 (20th round, evidence/r20) audio: the notch is CONTENT, not the mix path - and the player's sustained-vs-one-shot split is the streamed-vs-preloaded split (status: open - read-only analysis, verdict "content", no host-side fix, one probe named)

Read-only: runtime md5 `60a4a2b5444d5eb5accfea068209343b` (porter's probe build; only change vs r19 is the guest-side
decode probe in `hle_codec.c`). No code changed, no rebuild, no launch.

**1. Decoder verdict - 48 kHz stereo for all 8, confirmed; "Hz produced" is not a rate.**
All 8 `virtual Initialize` lines carry the same three named arguments: 48000 / 2 / a 49076-byte work buffer
(`log.txt:1775,1777,2229,2288,2338,2340,2342,2367`). No decoder asks for anything other than 48000/2, so the
"8 kHz narrowband decode" hypothesis is dead. All 8 decode-rate lines read `100 calls, 96000 samples, 3072000 B`,
i.e. exactly 960 samples a call = one 20 ms Opus frame at 48 kHz. The player's arithmetic holds on the narration
stream 0x5ba05139c0: opened 44.855 s (`log.txt:2366`), closed 69.763 s (`log.txt:4874`), 1241 calls /
1,191,360 samples over 24.43 s -> 960 samples a call and 1,191,360 / 24.43 s = **48,766 Hz = real time**. So rate
and timing are clean and its whole life is the player's 45-70 s narration window, which makes the remaining
streamed-decode failure mode content-level (PLC/FEC, framing, channel mapping) - invisible in the mix. The
25443-60127 Hz range is samples divided by wall time on burst-fed decoders (0x5ba0828ac0: 1621 calls /
1,556,160 samples / 31.98 s = 48,657 Hz, `log.txt:4887`): idle-then-flush decoders read low, never a decode rate.

**2. The 40-line cap did NOT truncate - so "no decoder after 44.855 s" is a true negative.**
CODEC_LOG lines used: 8 ctor + 8 Initialize + 8 decode-rate + 6 closed = **30 of 40**; VT_LOG used 11 of 12
(1 `vtable wrapped`, 10 `vtable slot`). Two decoders are still open at the end of the run: 0x5ba06772c0
(opened 36.910) and 0x5ba0563bc0 (opened 42.282) - the only ones with no `closed:` line. Therefore the
looping bed at 79-104 s and everything to 130 s is played by streams opened before 45 s: the sustained bed is a
continuously decoded stream, **the same delivery class as the narration**, and no decoder is hiding behind the cap.

**3. Path-vs-content: CONTENT.** Three classes, `ab32.pcm.1`, absolute dBFS per band and % of 20-16000 energy
(bands 20-500 / 500-1750 / 1750-2750 / 2750-3500 / 3500-6000 / 6000-12000 / 12000-16000):

| class | window | RMS | abs dBFS | % energy |
|---|---|---|---|---|
| (c) one-shot | 47.280-47.344 s (64 ms) | -42.9 | -59.5 -38.4 -58.6 -45.2 -37.1 -35.9 **-34.9** | 0.1 15.3 0.2 3.2 20.5 27.2 **34.3** |
| (c) one-shot | 44.720-44.784 s | -41.0 | -57.1 -45.3 -63.3 -44.0 -33.3 -33.0 -39.6 | 0.2 2.6 0.0 3.5 41.8 44.0 9.7 |
| (a) bed | 85.000-86.000 s | -70.1 | -81.1 -59.1 -83.6 -67.7 -74.8 -72.6 -75.4 | 0.5 80.6 0.3 11.1 2.2 3.6 1.9 |
| (a) bed | 95.000-96.000 s | -69.2 | -74.7 -58.5 -78.6 -68.3 -74.1 -70.2 -67.6 | 1.8 74.3 0.7 7.8 2.1 5.0 9.2 |
| (b) narration | 68.000-69.000 s | -43.1 | -33.2 -35.8 -45.9 -51.0 -52.4 -56.6 -67.0 | monotone roll-off, top 31 dB under the mid |

The one-shot at 47.28 s has 12-16 kHz as its **strongest** band; at 44.72 s 6-12 kHz holds 44 % of the energy.
Within the same sink buffer, the -82 dBFS floor at 20.5-21.5 s is **flat** (250 Hz-16 kHz within +1.0..+5.7 dB of
the 500-1750 density), so no fixed filter exists in the mix/sink stage. And the valley is not fixed either: the
contrast "7-11.5 kHz density minus 5.5-6.5 kHz density", per second over 110 s, runs from **+3.7 dB (sec 23) to
-33.5 dB (sec 50)**; at 68 s the top sits 13 dB *below* the valley. A transfer function cannot vary by 37 dB;
content can. The 48 kHz movie control (`ab32.pcm 4-5 s`) decays monotonically -14.8 -> -42.4 dB with no plateau
and no valley, so the shape is not the dump format either.

**4. The player's four statements.** (a) voice still muddy - **cannot settle** from the mix (sec 68 is a plain
monotone roll-off); confirmed only that it is a clean real-time 48 kHz stream. (b) two ambient layers -
**confirmed at provenance level**: the one-shot class is short broadband bursts (47.28 s, 44.72 s), the looping
bed class is continuously decoded streams that never close (section 2). (c) bird calls inside the looping bed -
**cannot settle** (no way to separate a bird call from the bed in a summed buffer). (d) "voice and the looping bed
share something the one-shots do not" - **confirmed and measurable**: both are continuously decoded Opus streams,
and no decoder opened after 44.855 s; the one-shots are not streams. The player's sustained-vs-one-shot rule is
exactly the streamed-vs-preloaded split, and it is the only split the data supports.

**5. Player's question on the 48->32 conversion: no aliasing/imaging signature is measurable.** An unfiltered
3:2 decimation folds 16-24 kHz into 8-16 kHz at full level and steps at the fold edge; a linear 3:2 interpolator
instead gives a monotone tilt (sinc^2: -3.3 dB at 16 kHz). Neither yields a valley at 7-11.5 kHz with a plateau at
5.5-6.5 kHz, and the stream windows end smoothly (-39.7..-45.2 dB at 14.25-16 kHz, sec 68). On the 2x question:
the dip *centres* do double (4.7 kHz and 9.1 kHz, ratio 1.94) but the edges do not (4.25-5.25 kHz would map to
8.5-10.5, not 7-11.5), so there is no single comb period - **the edges do not line up**. And the one-shots do not
take the same conversion route: 12-16 kHz is their strongest band.

**Verdict: no host-side fix for the band shape.** What is split is how the samples got there: the game streams
voice and ambience as continuously decoded Opus, and only those layers carry the rolled-off top; the preloaded
SFX arrive full-band. No host lever restores HF that the streamed layers do not carry while the same buffer proves
the host passes HF untouched.

**Next single probe if this does not settle it:** dump the 960-sample output of one `DecodeInterleaved` call
(vtable slot 9) on 0x5ba05139c0 to a file and measure its 250 Hz spectrum against the same second of
`ab32.pcm.1`. Full-band decode + rolled-off mix -> the loss is in audren's 48->32 voice path
(`hle_audren.c:348-371`) and that is the one host lever; already-rolled-off decode -> asset/codec, stop.
Second knob: re-run with music muted from t=0 and only one ambient stream alive, so a single stream's spectrum is
readable without the bed.

Evidence: `evidence/r20/{log.txt, env.txt, ab32.pcm, ab32.pcm.1, abmix.pcm.0.b0..b3, abmix.pcm.1.b0..b3}`;
scripts and raw tables in `evidence/r20/work/` (`wscan.tsv`, `contrast.py`, `f250.py`, `abs.py`, `notch.py`,
`selftest.py` - FFT verified against synthetic white noise, 1/6/15 kHz tones before any of the above was read).

(status: open - verdict content, no host-side fix; one probe above)

### 2026-11-26 (21st round, evidence/r21) audio: INSTRUMENTATION ONLY - the decode-output dump lands in the build, nothing is measured yet (status: open - the decode-dump probe is in the build, not yet run)

No launch, no behaviour change, no measurement re-opened. The 20th round's verdict (content, no host-side fix) stands; this round builds the one probe
it named: the SAMPLES one `DecodeInterleaved` call produces, so the narration stream's own spectrum can be put beside the same second of `ab32.pcm.1`.

**What was added (`hle_codec.c`, 300 -> 395 lines).**
- `#include <errno.h>` (line 7), so a dump that cannot be opened names its reason.
- `DM_CODEC_DUMP` / `DM_CODEC_DUMP_MAX` switch, `codec_probe_on()` (lines 151-183): `cd_on` resolved once from getenv (line 165), `codec_probe_on()` =
  `DM_CODEC_LOG || DM_CODEC_DUMP` (line 180) - the dump cannot exist without the wrapped slot 9, so either switch arms the wrap and **both unset still
  returns before any vtable read, table copy or vptr write** (`codec_vt_wrap`, line 132; the file's DM_CODEC_LOG discipline, unchanged for the log-only case).
  `DM_CODEC_DUMP_MAX` default 8 MiB (`CD_MAX_DEF`), hard cap 64 MiB (`CD_MAX_HARD`): above it the dump is REFUSED and the reason printed, not clamped.
- Per-object table `g_cd[24]` + `cd_note_init` (line 185): in `h_vt_Init` the same rate-like / channels-like scan the log already prints is now recorded per
  object (`h_vt_Init`, line 240; the log text itself is byte-identical), and `cd_write` writes NOTHING unless that recorded pair is exactly 48000/2 (the only
  source used - no new argument is invented for the rate or the channels).
- `cd_write` (lines 198-229), called AFTER the tail call in `h_vt_Decode` (line 264): count from the wrapper's `a2` as an `int` (the r20 measurement of 960 a
  call is that read), samples from `a3`, both through `vt_read` = `vm_read_overwrite` - never a guest dereference; file `<DM_CODEC_DUMP>.<object %p>`, whole
  frames only, per-object cap, one log line at open and one at the cap.
- `cd_close` (line 191) in `h_vt_Fini` (line 253): file closed with the object's life, bytes written reported.
- Argument numbering, stated because the round task's numbering shifted by one: the wrapper's `a0` is `this`, so the C interface's order
  (`consumed, samples, out, out_size, in, in_size`) lands in `a1..a6`; the count pointer is `a2` (proven: 960 per call, r20) and the produced samples are `a3`.
- `settings.tsv`: `DM_CODEC_DUMP` (line 24) and `DM_CODEC_DUMP_MAX` (line 25) added after `DM_CODEC_LOG`, both `str`/`int`, scope `debug`, `start`, read in
  `hle_codec.c` - no `[RED] not in settings.tsv` on the next run (404 -> 406 rows).

**Build.** `python3 -m porter rebuild-runtime ../ports/MinecraftDungeons-data --allow-profile-drift`, **exit 0**, `compiled 204 sources, 0 failed`, linked and
stripped (`evidence/r21/rebuild.log`; the `[RED] ... ue_malloc.tsv or fps_locks.tsv` line is the known pre-existing one). New runtime
`runtimes/01006c100ec08000/libdmplay.so`: md5 **`e7ad96658685af46f8baf09b67f377c1`**, **2,331,952 B**, mtime **2026-11-26 21:34:14** (was
`60a4a2b5444d5eb5accfea068209343b`, 2,329,056 B). All new format strings are in the binary: `DM_CODEC_DUMP` (6 hits), `codec: dump %s, object %p`,
`codec: dump %s closed`, `codec: dump %s reached`, `hard cap of %lu B per object`, `was initialized for %d Hz` (1 each).

**`env.txt` after the rebuild.** Verified byte-identical to `evidence/r19/env.before-r19.txt` BEFORE arming: 9501 B, 25 `DM_` rows (a rebuild-runtime does
not reset the pack). Then the two rows were ADDED and are ARMED: `DM_CODEC_DUMP=/data/user/0/com.nx.android/files/ports/MinecraftDungeons-data/abdec.pcm`
(line 90) and `DM_CODEC_DUMP_MAX=8388608` (line 91); `DM_CODEC_LOG=1` is still armed (line 86). `env.txt` now **10027 B, 27 `DM_` rows**, kept as
`evidence/r21/env.after-r21.txt`; the pre-arm state is `evidence/r19/env.before-r19.txt`, which it matched byte for byte.

**What the next run's log must contain** (grep `log.txt`):
- `codec: dump <path>, object 0x..., 48000/2 (DM_CODEC_DUMP_MAX 8388608 B)` - one per dumped object; the narration object is the one whose constructor
  `codec: HardwareOpusDecoder constructed at %p` time is ~44.9 s and whose `codec: ... closed:` line is ~69.8 s (r20's was `0x5ba05139c0`; the address changes
  every run, so it is read out of the log, never assumed). Files: `abdec.pcm.0x<addr>`, int16 interleaved 48000/2, 3840 B a 20 ms frame.
- `codec: dump <path> closed: <N> B (... s at 48000/2), object 0x...` at the object's Finalize.
- `[RED] codec: dump: the object 0x... was initialized for <r>/<c>, not 48000/2; nothing is written for it` - an object the filter refused (would mean the
  Initialize argument scan named the wrong two arguments for that decoder).
- `[RED] codec: DM_CODEC_DUMP cannot open <path> (...)` or `... reached DM_CODEC_DUMP_MAX ...` or `the ... produced sample bytes at ... are not readable`.
- The r19/r20 lines must still be there unchanged (`vtable wrapped (`, `vtable slot `, `virtual Initialize (`, `Hz produced`).
Reading it: decode file full-band to 16 kHz while the same second of `ab32.pcm.1` is rolled off -> the loss is in audren's 48->32 voice path
(`hle_audren.c:348-371`) and that is the one host lever; decode file already rolled off -> asset/codec, stop.

Evidence: `evidence/r21/{hle_codec.c.before-r21, hle_codec.c.r21, settings.tsv.before-r21, settings.tsv.r21, libdmplay.so.probe20, libdmplay.so,
rebuild.log, env.after-r21.txt}`. Rollback: `evidence/r21/libdmplay.so.probe20` (md5 `60a4a2b5...`, the 19th/20th-round probe build).

**Cap raised before the run (concierge, 21:47).** `DM_CODEC_DUMP_MAX` is now `16777216` (16 MiB = 87 s at 48000/2 per object), not the 8 MiB armed
above: the ambient bed is a stream opened before 45 s and alive to ~104 s, i.e. ~59 s of decode, so 8 MiB (43 s) would have truncated it before the
79-104 s listening window and the ambient half of the comparison would have been unreadable. Worst case 6 objects x 16 MiB = 96 MiB in the pack folder
(181 GB free on the phone). `env.txt` is now 10028 B; that one value is the only change.

(status: open - the decode-dump probe is in the build, not yet run)

### 2026-11-26 22nd round: the decode output already carries the roll-off - the 48->32 kHz programme path is not where the bandwidth goes (status: not-fixed - the measurement closes the question: the loss is upstream of the programme path, so there is no host-side fix to implement and nothing to approve)

Player's report this round: voice and long ambient sounds still muddy, while the one-shot effects are clear.

#### What was measured, and from what
Evidence copied first into `gamespec/01006C100EC08000/evidence/r22/` and every number below is
measured from those copies (pack untouched):

| file | bytes | content |
| --- | --- | --- |
| `log.txt` | 633,563 | this run, wall 0.000-124.567 s (last line: audio suspended, app in background) |
| `abdec.pcm.0x5ba060b100` | 9,371,648 | decode interleaved, 48,000 Hz, 2 ch, 48.81 s of samples, opened at wall 45.175 s |
| `abdec.pcm.0x5ba04cd880` | 12,845,056 | 66.90 s, opened wall 56.815 s |
| `abdec.pcm.0x5ba047ab40` | 5,998,080 | 31.24 s, opened wall 56.850 s |
| `abdec.pcm.0x5ba04cec40` | 5,475,840 | 28.52 s, opened wall 58.213 s |
| `abdec.pcm.0x5ba0474100` | 4,765,440 | 24.82 s, opened wall 59.272 s |
| `abdec.pcm.0x5ba01782c0` | 2,883,840 | 15.02 s, opened wall 35.213 s |
| `abdec.pcm.0x5ba02af080` | 1,052,160 | 5.48 s, opened wall 28.170 s |
| `abdec.pcm.0x5ba02b1500` | 1,052,160 | 5.48 s, opened wall 28.141 s |
| `ab32.pcm.1` | 15,158,272 | renderer #1 sink input, 32,000 Hz, 2 ch, 160 samples a block, before downmix/clamp/resample |
| `ab48.pcm.1` | 22,734,848 | the same sink after the host resample, 48,000 Hz |

The pack holds **8** decode dumps, not nine (the 21st-round note said 9; `grep 'codec: dump' log.txt`
shows the 8 open lines at 28.141, 28.170, 35.213, 45.175, 56.815, 56.850, 58.213, 59.272 s and no
close line; the codec log is 55 lines, well under its cap). Recorded honestly; it changes nothing.

Grid and function, identical for both sides: 250 Hz bands on `(lo, lo+250)`, band density in dB
relative to the 500-1750 Hz density of the same window, `N=8192` at 48 kHz (`df` 5.86 Hz) and
`N=4096` at 32 kHz (`df` 7.81 Hz), Hann, mono `(L+R)/2`, 2 s windows unless stated. `selftest22.py`
re-run once at both rates before any number was taken: white noise flat within 0.6 dB, a 1 kHz sine
in the 1 kHz band, 3 kHz + 7.5 kHz tones in their own bands, a 15 kHz sine in the 15 kHz band.
The decode columns were then recomputed with r20's untouched `f250.py` and agree within 0.3 dB, so
the numbers are not an artefact of this round's code.

#### Band tables - decode side (int16 / 48000 / 2)
| stream | open | window | 3.5-5.5k | 5.5-6.5k (A) | 7-11.25k (B) | valley min | 12-16k (C) | B-A | C-LOW |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `0x5ba060b100` voice | 45.175 | 44.40 s | -40.5 | -25.8 | -63.0 | -86.6 | -51.1 | -37.1 | -51.1 |
| same stream | | 10.00 s | -39.3 | -26.4 | -56.0 | -64.3 | -33.4 | -29.6 | -33.4 |
| same stream | | 30.00 s | -32.1 | -24.4 | -49.0 | -59.5 | -28.3 | -24.6 | -28.3 |
| `0x5ba04cd880` bed | 56.815 | 25.20 s | -19.0 | -4.3 | -33.0 | -54.3 | -14.6 | -28.6 | -14.6 |
| same stream | | 50.00 s | -30.7 | -10.2 | -22.3 | -50.5 | -9.5 | -12.0 | -9.5 |
| `0x5ba0474100` | 59.272 | 14.55 s | -28.1 | -4.0 | -33.4 | -72.8 | -21.4 | -29.4 | -21.4 |
| `0x5ba047ab40` | 56.850 | 6.15 s | -51.2 | -30.3 | -59.6 | -79.8 | -46.7 | -29.3 | -46.7 |
| same stream | | 20.00 s | -46.8 | -22.7 | -57.5 | -73.8 | -53.9 | -34.8 | -53.9 |
| `0x5ba04cec40` | 58.213 | 13.80 s | -33.2 | -11.0 | -36.7 | -64.4 | -12.9 | -25.7 | -12.9 |
| `0x5ba01782c0` | 35.213 | 5.35 s | -66.2 | -56.1 | -74.5 | -75.0 | -67.3 | -18.3 | -67.3 |
| `0x5ba02af080` | 28.170 | 4.40 s | -44.6 | -40.1 | -64.4 | -66.3 | -46.0 | -24.3 | -46.0 |
| `0x5ba02b1500` | 28.141 | 3.10 s | -44.4 | -21.7 | -49.0 | -53.6 | -30.5 | -27.3 | -30.5 |

#### Band tables - mix side (`ab32.pcm.1`, int16 / 32000 / 2)
| window | 3.5-5.5k | 5.5-6.5k (A) | 7-11.25k (B) | valley min | 12-16k (C) | B-A | C-LOW |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 50.50 s | -30.9 | -8.6 | -30.8 | -37.4 | -13.9 | -22.2 | -13.9 |
| 60.00 s | -20.0 | +3.9 | -28.2 | -59.4 | -18.4 | -32.1 | -18.4 |
| 68.00 s (narration window, r20's) | -18.8 | -10.0 | -25.2 | -35.0 | -27.7 | -15.2 | -27.7 |
| 84.50 s (steady bed, 2 s) | -32.6 | -9.0 | -36.6 | -45.0 | -18.0 | -27.6 | -18.0 |
| 95.00 s | -15.0 | -16.3 | -26.7 | -35.3 | -34.7 | -10.5 | -34.7 |
| 100.50 s (steady bed, 2 s) | -12.0 | -14.4 | -21.4 | -29.4 | -29.7 | -7.0 | -29.7 |

The mix is silent 0-20 s and 33-49 s in this run (`ab32.pcm.1` all-zero, checked per second), so the
r20 landmarks (one-shot at 47.28 s, movie at 4 s) are inside silence here and are not used.

#### The decisive comparison
1. **No window of any decode stream is full-band.** Every one of the 8 streams has the same shape:
   a shelf at 5.5-6.5 kHz, a droop into a valley that bottoms 7.5-11.5 kHz (min -53.6 to -86.6 dB
   relative to the mid band), a return at 11.5-12.5 kHz, a shelf across 12-15 kHz, a second step at
   15.75-16 kHz, content up to 19.5 kHz and a cliff at 20 kHz (the Opus full-band limit - i.e. the
   decoder is producing a 20 kHz band, not a truncated one). Highest C on the decode side is -9.5 dB
   (bed at 50.00 s); lowest is -67.3 dB.
2. **The mix has the same shape, at the same depth range.** Mix B-A runs -7.0 to -32.1 dB, decode
   B-A -12.0 to -37.1 dB: the mix is not the deeper of the two. Mix C runs -13.9 to -34.7 dB, which
   sits *inside* the population of its own streams' C (-9.5 to -67.3 dB). A notch or a low-pass in
   the 48->32 kHz programme path would put the mix 10-30 dB below *all* of the streams it sums; it
   does not. Same-second pairs where the material is quiet enough to be dominated by one stream:
   bed decode 25.20 s (A -4.3, B -33.0, C -14.6) vs steady mix 84.50 s (A -9.0, B -36.6, C -18.0):
   within 2-4 dB. Narration decode 44.40 s (B -63.0, C -51.1) vs mix 68.00 s (B -25.2, C -27.7):
   the mix is *higher*, because the ambient bed adds top there. Neither direction shows a loss.
3. **The valley is content, not a fixed host filter.** Its depth moves by 25 dB between windows of
   the same stream (-37.1 / -29.6 / -24.6 on `0x5ba060b100`; -28.6 / -12.0 on `0x5ba04cd880`)
   while its band positions do not move at all. A filter in the host would be constant; this is
   the spectrum of the material as the decoder produces it. Depth per window of the mix swings the
   same way (-7.0 to -32.1).

Verdict: **outcome (B)**. The decode output is already rolled off and notched in the same shape as
the mix, so the bandwidth is gone before the programme path and no host-side fix exists in
`hle_audren.c:348-371`. The parked `DM_AUDREN_RATE` lever (rewriting `cpu_manual()` to 48000/240 so
renderer #1 runs at 48 kHz instead of 32 kHz) cannot recover what is already missing at the decoder
sink, and it is not the next thing to build.

#### The alignment - it cannot be pinned, and why (stated plainly)
Decode dumps carry no timestamps, so alignment was tried on the short-time energy envelope (20 ms
blocks, masked Pearson over blocks where both sides are above -62 dBFS, >= 120 blocks), 48 kHz
decode against 32 kHz mix, never in bins across the two rates.
- Best peaks in the whole scan: `0x5ba060b100` r=0.907 at "mix index = decode index + 18.9 s",
  `0x5ba04cd880` r=0.667 at +11.4 s, `0x5ba04cec40` r=0.64-0.78 near 0 s. Reading the decode as 32 kHz
  instead is worse (r=0.797 at +41.6 s), so 48 kHz is the correct reading.
- Those lags are **causally impossible** in this run: mix 20-30 s is wall 23.3-33.3 s
  (`log.txt` line 862: wall 8.142 s = 1000 blocks = 5.0 s of audio => mix = wall - 3.14 s up to
  mix 25 s; the run loses 2.7 s of wall between wall 28.2 and 36.0, after which mix = wall - 6.1 s,
  lines 2269 and 5453), and the voice decoder `0x5ba060b100` only exists from wall 45.175 s
  (line 2334/2336). A positive read-ahead of 18.9 s would mean the mix played decoded samples 13 s
  before the decoder was created. So the peak is a repeated-content match, not the passage.
- Restricted to the causally admissible window (+25 to +50 s, i.e. decode position 0 at mix 39-45 s)
  no stream shows a peak: best r=0.278 (`0x5ba060b100`, +27.2 s), 0.312 (`0x5ba04cd880`, +29.9 s),
  0.100 (`0x5ba0474100`, +26.4 s), with a flat curve across the whole range - i.e. no alignment.
  The reason is on the record too: the bed `0x5ba04cd880` is a steady loop with under 3 dB envelope
  variation over 67 s, and a steady loop has no feature to correlate.

This does not weaken the verdict, because the verdict does not rest on one second: the defect
template is present in all 12 decode windows and all 6 mix windows, and the two populations overlap
in both contrast and top-octave level. The comparison was therefore made population against
population rather than passage against passage, and that is what the numbers above show.

Two side checks that keep the tables honest:
- **Layout**: the decode dumps are correctly interleaved (samples at a 960-frame period match only
  0.2-4.6% of the time, and no two consecutive 20 ms blocks are bit-identical) - so the notch is not
  a planar-buffer misread by the probe.
- **Fine profile** (`fine.py`, 50 Hz steps) of `0x5ba0474100` 14.55-15.55 s: flat to 6.5 kHz, then
  -0 to -27 dB to 7.5 kHz, -33 dB at 9.5 kHz, the notch floor -59 to -71 dB over 9.6-10.5 kHz,
  -39 dB at 11.5 kHz, -10 dB at 12.25-13.5 kHz, -16 to -25 dB over 14-15 kHz, a step -24 -> -45 dB
  across 15.75-16 kHz, then -46 to -55 dB up to 19.5 kHz and nothing above 20 kHz.

#### Observation for a later round (not this verdict, no probe proposed)
Each open line announces its decode rate on the first call; over the stream's whole life the average
consumption is `0x5ba04cd880` 0.99x real time, `0x5ba060b100` 0.62x, `0x5ba047ab40` 0.46x,
`0x5ba04cec40` 0.43x, `0x5ba0474100` 0.38x, `0x5ba01782c0` 0.17x, `0x5ba02af080`/`0x5ba02b1500`
0.06x (samples produced / wall time since the open line, to wall 124.567 s). That is what on-demand
decode looks like when the voice stops consuming (the 0.06x pair stopped after its 5 s), not
necessarily a rate fault; it is written down only so nobody has to re-derive it.

#### The player's idea, judged against these measurements
"Force all sound effects through the same correct pipeline" cannot be done at host level, because
there is no per-sound pipeline at host level to re-route: mixing happens in the guest. Renderer #1
owns 64 voices writing into its own mix buffers (2 buffers at 32 kHz, 1 submix, 3 effects, log
lines 733/1811 region), and what reaches the host is one finished programme mix at the sink - the
`ab32.pcm.1` dump is exactly that single buffer pair. The host sees one stereo programme stream and
cannot pull an individual sound out of it. What the idea asks for can only be achieved on the
source side: identical decoder output for every asset and identical rates everywhere. The rate half
of that *is* the parked `DM_AUDREN_RATE` lever (renderer #1 32 -> 48 kHz so the guest stops
converting 48 kHz sources down); the decoder half is not a lever at all. And this round's numbers
put the deficit on the decoder/source side, not on the mixing or rate-conversion side, so the lever
would not move it.

### 2026-11-26 23rd round: the 48 kHz renderer switch is IN the runtime - arm it and measure, and the round is closed either way (status: open - the 48 kHz renderer switch is IN the build, not yet verified at runtime)

This round implements the ONE lever the 22nd round left parked, as a switch that is OFF by default: `DM_AUDREN_RATE=1` runs renderer #1 at 48000 Hz /
240 samples a frame instead of the 32000 Hz / 160 the guest asks for, so the guest's own mixer stops rate-converting its 48 kHz sources down to 32000
before it mixes them. It is not sold as a cure. The 22nd round's verdict (`spec.md:4079-4221`, outcome B: the band valley is already in the decode
output) predicts the band table will NOT move. That is a good outcome: it closes "the programme path / the rate conversion" for good, by data instead of
by argument.

**The change (2 files, both reversible, both inert with the row unset).**

`nxnative/dm/host/hle_audren.c`
- `:30-32` - two named accessors were added to the existing offset enum, from the offsets this file already reads and prints (never invented):
  `P_RATE = 0` and `P_SPF = 4` - the same words `ar_open`'s geometry line prints as "rate %d samples per frame %d" (`*(int32_t *)param`,
  `*(int32_t *)(param + 4)`) and the ones `capture()` takes from the command list header (`+0x18` rate, `+0x14` samples per frame).
- `:34-38` - `rate_override()`: `getenv("DM_AUDREN_RATE")`, read once into a static (`-1` = not looked at yet), "set and not `0`" = on. The same style as
  `DM_AUDREN_RAW` / `DM_AUDREN_MIX` in this file.
- `:39-43` - `cpu_manual()` keeps its two existing rewrites (`P_DEVICE = 1`, `P_MODE = 1`) and, only with the switch on AND the source parameter asking
  for a rate above 0 and below 48000, writes `dst+P_RATE = 48000` and `dst+P_SPF = 240`. Everything else is byte-for-byte the old `memcpy` + two fields.
- `:357-365` - the proof line, one per renderer, inside `ar_open` where the table index is known (`cpu_manual()` itself cannot tell renderers apart, so the
  guard is on the parameter - see below - and the line is printed at the call site):

  `[dm] audren: DM_AUDREN_RATE override - renderer #1 parameter rate 32000 -> 48000 Hz, samples/frame 160 -> 240 (the guest asked 32000 Hz / 160 samples a frame; the SDK is opened with the host's block)`

  and, for a renderer the switch does not rewrite (renderer #0, the 48 kHz movie path):
  `[dm] audren: DM_AUDREN_RATE override - renderer #0 keeps its own parameter (rate 48000 Hz, samples/frame 240): only a parameter below 48000 Hz is rewritten`

  **The string the next run is grepped for is `DM_AUDREN_RATE override`** (two lines expected, both inside `[dm]` framing; the guest's own numbers are in
  the same line, and the un-rewritten numbers are also in the existing "audren: OpenAudioRenderer rate 32000 samples per frame 160 …" line just above it).
- Renderer #0 is left alone by a test on the parameter itself, not on the index: this title's movie path asks 48000 already, so its rate fails the
  `< 48000` test. Comment at `:34-37` says so. `cpu_manual()` is called from both `ar_open` (`:312`) and `h_ar_WorkSize` (`:91`), so a single test there
  covers both the block the SDK is opened with and the block the local CPU size is asked for.

`nxnative/dm/settings.tsv`
- `:19` - `DM_AUDREN_RATE  bool  (default: code)  debug  start  hle_audren.c  …`. **This row was not in the round's plan** and it is not cosmetic: the
  android side (`nxnative/dm/android/dm_settings.c:16-18, 43-50`, name table generated at build time from this file by
  `nxnative/dm/android/build.py:67-72`) logs `[dm] [RED] setting DM_AUDREN_RATE is not in nxnative/dm/settings.tsv: no code reads it (a typo?)` for any
  `DM_*` row it does not know, on every launch, if the switch is armed without a row. That RED line would sit in the log of the very run that has to be
  read. Precedent: the 21st round added `DM_CODEC_DUMP` / `DM_CODEC_DUMP_MAX` for the same reason (`spec.md:4045`).

**Downstream arithmetic - verified, nothing else changed.**
- (a) **Rate acceptance already handles 48000**: `:490` `if (rate != 48000 && rate != 32000) { … no sound }` - 48000 is one of the two accepted rates,
  so no change is needed. (The plan said "around :417"; it is `:490` in the changed file.) The samples bound one line up, `:489`
  (`samples > (rate == 48000 ? FRAME_MAX : …)`, `FRAME_MAX = 1024`), also accepts 240 with room to spare.
- (b) **The host's 32 -> 48 kHz resampler is skipped** once the renderer runs 48 kHz: `:506` `uint32_t nout = rate == 48000 ? samples : up_3_2(pup, st, samples, st);`
  - the `rate` there comes from the generated command list header (`+0x18`, `:479`), which the SDK fills from the parameter the renderer was opened with,
  i.e. the host's rewritten block. So renderer #1's sink blocks pass through un-resampled, and the `upsample buffer` line (`:487`) loses its
  "(32 kHz: resampled to 48 kHz on the host)" suffix. (The plan said "around :432"; it is `:506`.)
- (c) **The work-buffer size is asked of the SDK with the HOST's block** - confirmed: `h_ar_WorkSize` builds `p` via `cpu_manual(p, param)` at `:91` and
  asks `orig(p)` at `:91`; `ar_open` does the same at `:321` (`size_t need = size(p);`) and hands `owned` storage to the SDK when `need > sz`
  (`:325-329`). So the SDK backend is sized for 48 kHz / 240, never for 32000 / 160. The plan's worry ("the SDK may allocate for 32 kHz and then run at
  48 kHz") does **not** materialise.
- **One side effect the plan did not name, left as it is (reported, not fixed):** `h_ar_WorkSize:92` computes the *service* budget with the same rewritten
  block, `ar_service_work_size(p)`, and that formula does use the samples-per-frame word (`n[1] * 4`, `:57`). With `DM_AUDREN_RATE=1`, the guest's own
  allocation request for renderer #1 therefore grows: by this file's formula, for this title's parameter (mix 4, submix 1, voices 64, sinks 1, effects 3)
  the page-aligned total moves from a value ending `…0x30000` to `…0x31000`, i.e. **+0x1000 = 4096 bytes** (checked for performance-frame counts 0, 1, 4,
  10, 16 - all +4096; the raw first term grows by exactly 3200 and the 4 KiB alignment carries it one page). Nothing shrinks, so this is an allocation that
  grows slightly, not a truncation. It is worth knowing because this port's own history has an allocation that pushed a memory pool out (the RTK14 note at
  `:85-87`), and because the once-printed "audren: work buffer guest …" line (`:93`) will show the new number for whichever renderer asks first.
- **CPU cost, not measured yet:** renderer #1's mixer now produces 240 samples per 5 ms frame instead of 160, i.e. 1.5x its per-frame work. The next run's
  `audren: renderer #1 render time mean … / max … ms (5 ms budget per frame)` line (every 2000 frames) is the number that has to be watched beside the
  band table - if the mixer's mean goes near or past 5 ms, the switch is not usable on this phone whatever the spectrum says.
- **The dumps change shape, not names:** with the override on, `DM_AUDREN_RAW` / `DM_AUDREN_MIX` blocks for renderer #1 are 240 samples at 48 kHz, but the
  files are still `ab32.pcm*` / `abmix.pcm.1.*` and the geometry line still prints the rate it measured. The round's analysis must therefore take the rate
  from the log line, not from the file name, and the band tables must be recomputed at 48 kHz (`ab32.pcm.1` at 32 kHz and the decode dumps at 48 kHz are
  no longer the same rate pair the 22nd round compared).

**Build.**
- Rollback copies (taken before any change): `evidence/r23/libdmplay.so.probe21` = the pre-round runtime, md5 `e7ad96658685af46f8baf09b67f377c1`,
  2,331,952 B, mtime 2026-11-26 21:34:14; `evidence/r23/hle_audren.c.before-r23` = the pre-change source, md5 `c79f9f7055f38e1855a21ce52c0b1e7d`;
  `evidence/r23/settings.tsv.before-r23`.
- `python3 -m porter rebuild-runtime ../ports/MinecraftDungeons-data --allow-profile-drift`, log `evidence/r23/rebuild.log`. Two builds: the first for the
  code change, the second after the `settings.tsv` row was added (the name table is generated at build time, so the row has to be in before the build that
  ships). Both: **exit 0, `compiled 204 sources, 0 failed`**, `stripped … libdmplay.so: 2278 KB`, `Runtime updated: …/ports/MinecraftDungeons-data`.
- New runtime: `runtimes/01006c100ec08000/libdmplay.so`, md5 **`7715e45f251d4c066f229b5b1a72955b`**, **2,333,032 B**, mtime **2026-11-26 22:09:41**.
  (The intermediate first build was `13210ac527496039c6ec3bfa5a7d2a80`, 2,333,024 B, mtime 22:07:57.)
- The switch is really in the built library: the stripped `.so` contains `DM_AUDREN_RATE override` twice (the two proof lines) and
  `only a parameter below 48000 Hz is rewritten` once. `strings` is not installed on this phone; the check was done in Python:
  `python3 -c "d=open('.../libdmplay.so','rb').read(); print(d.count(b'DM_AUDREN_RATE override'))"` -> 2. (Counting the bare name proves nothing: the linker
  merges identical string literals - `DM_AUDREN_RAW_MAX`, a name that is both a `getenv` argument and a registry row, appears exactly once in both the old
  and the new library. Whether `settings.tsv`'s row reached the generated name table is proven by `build.py:67-72` regenerating it from the source tree's
  `settings.tsv` on each runtime build, and will be visible on the next run as the *absence* of the `[RED] … not in nxnative/dm/settings.tsv` line.)
- `ports/MinecraftDungeons-data/env.txt` was NOT touched (mtime still 2026-11-26 21:35:46, no `DM_AUDREN_RATE` row in it): the player arms the row.

**What the next run has to show, and what closes the case.**
1. `DM_AUDREN_RATE=1` armed by the player in the pack's `env.txt`, nothing else changed.
2. `grep -n "DM_AUDREN_RATE override" log.txt` -> exactly two lines: renderer #1 rewritten (32000 -> 48000, 160 -> 240), renderer #0 kept. If renderer #1's
   line is missing, or the run shows `[RED] audren: renderer sample rate …` / `[RED] audren: SDK OpenAudioRenderer failed`, the switch did not survive the
   guest's own validation and the lever is dead for a code reason - a finding, not a failure.
3. Grep `audren: OpenAudioRenderer` and the mix-dump geometry line: the second renderer must now read 48000 / 240 (the host's block); the first stays
   48000 / 240 (unchanged). Grep the DeviceSink line: the "(32 kHz: resampled to 48 kHz on the host)" suffix must be gone.
4. Re-run the 22nd round's band tables on the same scene at 48 kHz for both sides (`ab32.pcm.1` now 240 samples a block) and put them beside the round's
   tables. Prediction from the 22nd round: no move in the 7.5-11.5 kHz valley and no move in the 12-20 kHz contrast. Either answer closes the lever:
   - no move -> the loss is upstream of the mixer's rate conversion, the parked lever is measured and gone for good, `status: not-fixed` closes it;
   - a move -> the lever is real and worth a profile row, and the next round is about making it a supported setting rather than a probe.
5. Watch renderer #1's `render time mean / max` (1.5x mixer work) and a listening check for pitch/tempo artefacts: a mixer that ignores the rewritten
   samples-per-frame would play everything 1.5x fast or drop frames, which is audible as a wrong pitch, not as a band move.
6. Rollback if anything regresses: `cp evidence/r23/libdmplay.so.probe21 runtimes/01006c100ec08000/libdmplay.so`, and the sources are
   `evidence/r23/hle_audren.c.before-r23` and `evidence/r23/settings.tsv.before-r23`.

**What the round's plan got wrong** (recorded so the next round does not inherit it): the three downstream line numbers were stale - the rate acceptance is
`:490` (not ~417), the resampler skip is `:506` (not ~432), and the work-buffer question is `:91-92` with `:321` (not 251-257); the `settings.tsv` row was
missing from the plan and would have made this run's log carry a false `[RED] setting … not in nxnative/dm/settings.tsv`; and the guest work-buffer request
grows by 0x1000 through `ar_service_work_size(p)` at `:92`, which the plan's check (c) did not anticipate.

### 2026-11-26 24th round: the 48 kHz renderer switch FIRED, was measured, changed nothing, and is ROLLED BACK (status: not-fixed - the lever is closed by data; the defect is upstream of the mixer's rate conversion)

This closes the one lever the 22nd round left parked, exactly as that round predicted it would close: the programme mixer was moved from the guest's
32000 Hz / 160 samples a frame to 48000 Hz / 240, and the band valley did NOT move. Rolled back the same night at the player's request.

**The build and the runtime proof.** Runtime built 22:09:41, md5 `7715e45f251d4c066f229b5b1a72955b`, 2,333,032 B, `compiled 204 sources, 0 failed`
(`evidence/r23/rebuild.log`). In the run's log the switch is proven from both sides it has to be:
- `log.txt:746` - `[dm] audren: DM_AUDREN_RATE override - renderer #1 parameter rate 32000 -> 48000 Hz, samples/frame 160 -> 240 (the guest asked
  32000 Hz / 160 samples a frame; the SDK is opened with the host's block)` at 2.980 s;
- `log.txt:276` - renderer #0 opened at `48000 / 240` and was left alone, because its source parameter already asked for 48000 (the switch rewrites a
  rate that is above 0 and below 48000; it is not an index test);
- `log.txt:753` - renderer #1 `DeviceSink inputs 2, rate 48000 samples 240`; `log.txt:754` - the raw dump's own geometry line, `240 samples per block at
  48000 Hz (cap 67108864 bytes)`.
The dump sizes confirm it: `ab32.pcm.1` 19,965,952 B = 192 KB/s at 48 kHz stereo, against 128 KB/s in the 22nd round.

**The host adds nothing at 48 kHz either.** `ab32.pcm.1` (sink input, pre-resample) and `ab48.pcm.1` (post-resample) are the same file - both md5
`03ab46bdecfd81c7d41046d3e47243f4`. At 48000 Hz the 3:2 resampler is skipped (`hle_audren.c:506`), the clamp never fires, and what the game's mixer
produced is what the sink receives - the untouched 32 kHz round's finding now holds at 48 kHz as well.

**The measurement.** 250 Hz bands, density relative to 500-1750 Hz of the same window, N=2048, df 23.4 Hz, 7 windows per second - the 22nd round's own
method and its own script (`evidence/r20/work/f250.py`; full table `evidence/r23/bands48k.txt`), four windows:

| window (48 kHz) | 5.5-6.5 kHz | 7-11.25 kHz | 12-16 kHz |
|---|---|---|---|
| 20.0-28.0 s | +5.5 dB | about -3 dB | about -12.7 dB |
| 40.0-48.0 s | -35 dB | -22 ... -62.9 dB (valley 7.75-10.5 kHz) | -14 ... -27 dB |
| 68.0-76.0 s | -20 dB | about -26 dB | about -28 dB |
| 85.0-93.0 s | -21.5 dB | about -31 dB | about -24 dB |

The decisive window is 40-48 s: it carries the SAME valley the 22nd round found in the decode dumps - 7.75-10.5 kHz at -54.6 to -62.9 dB (minimum
-62.9), B-minus-A about -31 dB, with the return at 11.5-12.5 kHz (-13.4 dB) - while the mixer ran at 48 kHz, i.e. with no 48->32 conversion anywhere in
the path. A defect that lives in the mixer's rate conversion cannot survive that change; this one did. (Scope of the claim: four windows, not a full
population; the shape is what matters here, and it is the same family as the 22nd round's tables.)

**The player's ear agrees.** The run was made and the answer was "依旧不行" - no change. The lever is measured and gone, not argued away.

**What this round does NOT change, and must not re-open.** The 22nd round's verdict (B) - the roll-off is already in the decode output - stands; this
round is a second, independent confirmation from the mixer's side. The audio track is closed at NOT-FIXED: no host-side fix exists for this defect and no
further exploratory probe belongs on it. The remaining options are the player's: hand the case upstream (`tools/gamespec_pack.py`), take the
cosmetic HF-tilt on the host output (an aid, not a fix, and only if the player asks for it explicitly), or drop it.

**Rollback (one file copy, no rebuild).** `evidence/r23/libdmplay.so.probe21` (md5 `e7ad96658685af46f8baf09b67f377c1`, 2,331,952 B - the 21st/22nd
round's probe build) was copied over `runtimes/01006c100ec08000/libdmplay.so` at 22:37 and the md5 matches again. The 48 kHz build is kept as
`evidence/r23/libdmplay.so.r23-48k`; the sources as `evidence/r23/hle_audren.c.before-r23` and `evidence/r23/settings.tsv.before-r23`; the pack's env as it
stood during the run at `evidence/r23/env.armed-r23.txt` and before the rollback at `evidence/r23/env.before-rollback.txt`; the env after the rollback at
`evidence/r23/env.after-rollback.txt`.

**Residue the next reader must know about, and why it is harmless.**
- `../ports/MinecraftDungeons-data/env.txt` keeps the 23rd round's arming: `DM_AUDREN_RATE` is commented out again by this round, `DM_AUDREN_RAW_MAX` stays
  at 67108864 (48 kHz needs 192 KB/s, so 32 MiB would have truncated a four-minute run), and `DM_CODEC_DUMP` / `DM_AUDREN_MIX` stay commented out. The dumps
  are still armed and still TRUNCATE on every launch - copy out anything that must survive before a run.
- `nxnative/dm/settings.tsv:19` still carries the `DM_AUDREN_RATE` row. The rolled-back `.so` predates that row, so the next launch will print
  `[dm] [RED] setting DM_AUDREN_RATE is not in nxnative/dm/settings.tsv` - a named refusal, harmless, and NOT a device or renderer fault. Do not read it as one.
- The 48 kHz code (`hle_audren.c`: `P_RATE`/`P_SPF` accessors, `rate_override()`, the `cpu_manual()` rewrite, the `ar_open` proof line) is still in the
  tree and inert with the env row unset. It costs nothing and it is the one measured lever if the case is ever picked up again.

### 2026-11-26 25th round: the COSMETIC high-frequency tilt is built, armed and proven in the binary - it is an AID, not a fix (status: open - the cosmetic HF tilt is in the build, not yet judged by the ear)

**What this round is, said plainly: a COSMETIC AID.** The player asked for it as an instruction, not a question ("将主机输出高频提亮" - brighten the high
frequencies of the host output). It changes no verdict and it fixes nothing. The measured defect is UNCHANGED and is still upstream of the host output: the
22nd round's verdict (B) - the roll-off is already in the DECODE OUTPUT, so nothing the host does downstream loses anything - stands, and the 24th round's
measurement stands with it (the valley 7.75-10.5 kHz, minimum -62.9 dB, does not move when the game's own mixer runs at 48 kHz / 240 instead of 32000 / 160).
A 2nd-order shelf cannot create energy inside a notch. What it does is lift the bands that are still alive above ~6 kHz, which is what the ear was missing.

**The code site and what the diff does** (`nxnative/dm/host/hle_audren.c`; pre-change copies in `orig/nxnative/dm/host/hle_audren.c` and
`orig/nxnative/dm/settings.tsv`, current copies in `files/`):
- `:560-577`, inside `capture()`, immediately AFTER `nout = rate == 48000 ? samples : up_3_2(...)` (`:560`) and BEFORE the int16 clamp loop (`:578-582`):
  one 2nd-order high shelf runs over the int32 stereo block `st` in place, per channel, direct-form-II-transposed, then the block is multiplied by
  `10^(-gain_db/20)`. Because it sits before the clamp, both the block handed to the output AND every block `DM_AUDREN_DUMP` writes carry the tilt - so it
  can be proven numerically after a run. Both paths at that point are 48 kHz (the 3:2 resample and the renderer that already asks 48000), so ONE coefficient
  set is computed for 48000 Hz.
- `:123`, in `rend_t`: `int hf_on, hf_logged; double hf_b[3], hf_a[3], hf_g, hf_z[2][2];` - the normalized coefficients, the peak-safe gain and the
  2 channels x 2 history samples, per renderer, so no allocation and no state shared between renderers.
- `:134-183`, the row: `hf_parse()` (inside `pthread_once`, one parse for the process), `hf_row()`, and `hf_setup()` (RBJ audio-EQ cookbook high shelf; A =
  10^(gain/40), w0 = 2*pi*f/48000, Q 0.707 by default; coefficients normalized by a0; `hf_g = 10^(-gain/20)`).
- `:405`, in `ar_open`: `hf_setup(e, ri)` next to `memset(&e->up, ...)` - the entry decides whether the row names it and its history is zeroed, so a reused
  table entry starts clean.
- Inert guard: the filter work happens only under `if (e && e->hf_on)`; with the env row unset `hf_on` stays 0 and there is no biquad arithmetic at all.
- One log line per renderer, the first time it is applied: `[dm] audren: HF tilt for renderer #1: high shelf 6000 Hz +9.0 dB, then -9.0 dB broadband
  (peak-safe), 48 kHz` (`:575-577`).
Nothing else changed: no other DSP, no `hle_codec.c`, no profile edit, the 48 kHz rate lever `DM_AUDREN_RATE` stays OFF, no other host behaviour.

**Peak safety, and why it is a tilt and not a boost.** The shelf's own peak magnitude is 10^(+gain_db/20), so multiplying the block by 10^(-gain_db/20) leaves
no frequency above where it came in: highs come up, lows go relatively down, clipping cannot grow. The formula needs a POSITIVE gain, so a row with gain <= 0
is refused (a negative shelf plus its reciprocal scale would boost the low end instead).

**The env row** (`../ports/MinecraftDungeons-data/env.txt:112-123`, comment block + one armed row, verbatim):
```
# ---- 25th round (audio track: the cosmetic HF tilt on the host output) -------------------------------
# COSMETIC AID, NOT A FIX: DM_AUDREN_HF=<shelf_hz>:<gain_db>[:<renderers>[:<q>]] puts ONE 2nd-order high shelf on a
# renderer's finished 48 kHz stereo block (hle_audren.c capture(): after the resample, before the int16 clamp) and then
# multiplies the block by 10^(-gain_db/20). Highs up, lows relatively down - a TILT: no frequency comes out above where
# it went in, so clipping cannot grow. It cannot fill the 7.75-10.5 kHz valley (a notch cannot be filled by boosting);
# it lifts the bands that survive above ~6 kHz, which is what the player asked for. The defect itself is unchanged.
# <renderers> is `all` or a comma list of renderer indices; DEFAULT (field absent) is 1 = the game's 32 kHz programme
# mixer, where the defect lives. Renderer #0 (the movie path) was measured bit-exact and is NOT named here.
# SWITCH OFF: delete this line (or put a '#' in front of it) and relaunch - the filter is then inert with no biquad
# work at all. Proof line in log.txt, once per renderer: '[dm] audren: HF tilt for renderer #1: high shelf 6000 Hz
# +9.0 dB, then -9.0 dB broadband (peak-safe), 48 kHz'. Start value 6000:9; a starting point for the ear, not a verdict.
DM_AUDREN_HF=6000:9
```
Format and rules: `<shelf_hz>:<gain_db>[:<renderers>[:<q>]]` - `<shelf_hz>` an integer 20..20000 (48000 Hz path), `<gain_db>` a number in (0, 24], the
third field `all` or a comma list of renderer table indices 0..3 with DEFAULT `1` when absent, the fourth (optional) field a Q in 0.1..4 with DEFAULT 0.707 -
that is where the row "names a Q"; the armed `6000:9` uses both defaults, i.e. renderer #1 only. Every invalid row is refused with ONE `[RED]` line naming the
bad field (`expected <shelf_hz>:<gain_db>...`, `gain "0" is not a number in (0, 24] dB ...`, `renderers "7" is not `all` or a comma list of indices 0..3 ...`)
and the code stays inert - a value is never guessed. SWITCH OFF (ear test, no rebuild): delete the `DM_AUDREN_HF` line or comment it and relaunch.
Registered in `nxnative/dm/settings.tsv:17` (right after `DM_AUDREN_DUMP`, `str / debug / start / hle_audren.c`), so the launch prints no
`[RED] setting DM_AUDREN_HF is not in nxnative/dm/settings.tsv`.

**The build, and the proof that it is in the binary.** Runtime rebuilt at 22:47:40 with
`python3 -m porter rebuild-runtime ../ports/MinecraftDungeons-data --allow-profile-drift`: exit 0, `compiled 204 sources, 0 failed`,
`linked .../host/libdmplay.so`, `stripped ...: 2281 KB`, `Runtime updated: .../ports/MinecraftDungeons-data` (full output in
`evidence/r25/rebuild.log`). The one `[RED]` in that log is the porter's `ue_malloc.tsv` / `fps_locks.tsv` warning, which it prints for UE titles - this title is not
UE, so that line does not apply to it and is unrelated to this round (it is a porter check, not a build failure).
- new runtime: `runtimes/01006c100ec08000/libdmplay.so`, md5 `f92b60d1a747f6800958659fe3ddfcd6`, **2,336,264 B**, mtime `2026-11-26 22:47:40`;
- rollback copy: `evidence/r25/libdmplay.so.before-r25`, md5 `e7ad96658685af46f8baf09b67f377c1`, 2,331,952 B (the rolled-back probe build).
- proof in the COMPILED file (a rebuild compiles in a scratch folder, so the tree proves nothing): the installed `.so` carries
  `HF tilt for renderer #%d: high shelf %d Hz %+.1f dB` x1, `DM_AUDREN_HF armed - high shelf` x1 and `DM_AUDREN_HF=%s: gain` x1 (the refusal path) - the
  feature and its refusals are in the artefact the phone will load.
- `env.txt` compared byte-wise after the rebuild against `evidence/r25/env.txt.before-r25` (md5 `e663d95d...`, now `2398dceceac1f01a0bc37919738082ed`):
  13 lines ADDED, 0 removed, 0 changed - every existing `DM_` row is intact (`DM_AUDREN_RAW`, `DM_AUDREN_RAW_MAX=67108864`, `DM_AUDREN_DUMP`,
  `DM_CODEC_LOG`, `DM_WATCH_STALL`, ... unchanged), and `DM_AUDREN_HF=6000:9` is the only new switch. Armed copy kept at
  `evidence/r25/env.armed-r25.txt`.

**The response of the armed row (6000:9), computed from the code's own coefficients** (b = 2.139962, -2.472070, 0.894915; a1 = -0.695566, a2 = 0.258373;
g = 0.354813):

| f (Hz) | shelf alone (dB) | shelf x tilt (dB) | relative to 1 kHz (dB) |
|---|---|---|---|
| 100 | +0.00 | -9.00 | -0.01 |
| 250 | +0.00 | -9.00 | -0.01 |
| 500 | +0.00 | -9.00 | -0.01 |
| 1000 | +0.01 | -8.99 | 0.00 |
| 2000 | +0.11 | -8.89 | +0.10 |
| 4000 | +1.48 | -7.52 | +1.47 |
| 6000 | +4.50 | -4.50 | +4.49 |
| 8000 | +6.97 | -2.03 | +6.96 |
| 10000 | +8.20 | -0.80 | +8.19 |
| 12000 | +8.70 | -0.30 | +8.69 |
| 14000 | +8.89 | -0.11 | +8.89 |
| 16000 | +8.97 | -0.03 | +8.96 |

Read it as: the reference band (500-1750 Hz) drops 9 dB, 6 kHz is up 4.5 dB, 8 kHz +7 dB, 11-16 kHz +8.7 dB - i.e. about +8 dB of brightness relative to
the voice band, and the shelf's own +4.5 dB at 6 kHz is the RBJ shelf's half-gain midpoint with Q 0.707 (the full +9 dB arrives at 16-20 kHz). The absolute
level falls, so the phone's media volume has to go up; the tilt is RELATIVE. The valley's depth against its neighbours barely moves (about +1.4 dB shallower
8 kHz -> 10.5 kHz, the shelf's own slope), which is the honest prediction: the ear should report "brighter", not "the notch is gone".

**Numeric check of the implementation shape** (python emulation of the exact `capture()` inner loop: DF2T, `lrint(y*g)`, int32 store, 240-sample blocks):
4.49 dB measured at 6 kHz against 4.49 analytic, 8.96 against 8.96 at 16 kHz - within 0.01 dB at all twelve frequencies above; and on a near-full-scale test
signal (900 Hz + 11 kHz tones + noise) the number of samples that would clamp went 10088 -> 0, so the tilt introduces no clipping at all (it removes it).

**Run protocol (under 4 minutes - the dumps truncate on launch and cap at 32/64 MiB).** Tap Run on this title's game page, listen the intro narration fully
(~45-70 s), then open Settings and let the music play alone (~40 s), then quit. Read after the run, in `log.txt`: exactly one
`[dm] audren: HF tilt for renderer #1: high shelf 6000 Hz +9.0 dB, then -9.0 dB broadband (peak-safe), 48 kHz`, no `[dm] audren: DM_AUDREN_HF` line instead
of it, and NO `[RED] setting DM_AUDREN_HF` at launch. `ab48.pcm.1` (renderer #1's finished blocks) must now carry the tilt: the same window measured with
`evidence/r20/work/f250.py` should show about +4.5 dB at 5.5-6.5 kHz, +7..+8.3 dB at 7-11.25 kHz and +8.7 dB at 12-16 kHz relative to 500-1750 Hz, while
`ab48.pcm.0`/`ab48.pcm` (renderer #0, not named by the row) keeps its r24 shape - that pair is the "only renderer #1 was touched" check. Then the ear verdict.

**Rollback.** Two independent ways, neither needs a rebuild: (1) for the code -
`cp gamespec/01006C100EC08000/evidence/r25/libdmplay.so.before-r25 runtimes/01006c100ec08000/libdmplay.so` (one file copy, restores md5
`e7ad96658685af46f8baf09b67f377c1`); (2) for the ears only - comment out `DM_AUDREN_HF` in `env.txt` and relaunch, with the built runtime in place.

**Residue.** `DM_AUDREN_RAW` / `DM_AUDREN_DUMP` / `DM_CODEC_LOG` / the other `DM_` rows stay exactly as the previous rounds left them (still armed, still
truncating on launch; the old bytes are safe under `evidence/`). The 24th round's note about the rolled-back `.so` being older than the `DM_AUDREN_RATE`
settings row no longer applies: this build is newer than that row, so no false `[RED] setting ... not in settings.tsv` line will appear this run.

(status: open - the cosmetic HF tilt is in the build, not yet judged by the ear)

## Case index row
```json
{"number": "case-01006C100EC08000-cosmetic-hf-tilt", "title": "feat(audio): cosmetic peak-safe high-shelf tilt on the host output (DM_AUDREN_HF)",
 "symptom": "audio", "game": "Minecraft Dungeons", "ids": "01006C100EC08000",
 "files": ["nxnative/dm/host/hle_audren.c", "nxnative/dm/settings.tsv"],
 "summary": "Host output sounded dull above ~6 kHz after the decode-side roll-off was proven upstream; a switchable RBJ high shelf (DM_AUDREN_HF=<hz>:<gain>[:<renderers>]) inserted between the 48 kHz resample and the int16 clamp, followed by a -gain broadband scale so it is a peak-safe tilt, not a boost, lifts the surviving bands ~+8 dB relative to the voice band without filling the notch."}
```

### 2026-11-26 25th round, ADDENDUM: the tilt build FAILED TO OPEN THE GAME and is ROLLED BACK

The 25th-round build (runtime md5 f92b60d1a747f6800958659fe3ddfcd6, 2,336,264 B) did NOT pass its first launch: the player's report is "不行，这次游戏直接打不开了" - the game does not open at all with it, before any judgement of the sound. So the build is withdrawn, not tuned.

ROLLED BACK, on the player's instruction: runtimes/01006c100ec08000/libdmplay.so is the copy from evidence/r25/libdmplay.so.before-r25, md5 e7ad96658685af46f8baf09b67f377c1, 2,331,952 B (a single file copy, no rebuild). env.txt:126 is `#DM_AUDREN_HF=6000:9` (commented; the armed copy is evidence/r25/env.armed-r25.txt, the pre-round copy env.txt.before-r25). The code stays in the tree and is inert with the row unset.

NOT ESTABLISHED: why it failed to open. Nothing in this entry is a cause - no log of that launch has been read. If the audio track is ever picked up again, the FIRST step is that read (the launch's log.txt/log.prev.txt are in ../ports/MinecraftDungeons-data), not a new build; the DM_AUDREN_HF code should be left unused until then. The measured defect is unchanged: the roll-off is upstream of the host output (22nd/24th rounds), so this was always an aid, never a fix.

(status: not-fixed - the cosmetic HF tilt build failed to open the game and is rolled back; the audio defect is unchanged and no host-side fix is known)

## 26th round - the upstream export (2026-11-26 23:07, record only, nothing changed)

The player is preparing to hand this case upstream and asked whether our audio code should be
deleted first. Nothing has been modified: the tree, this case folder and the phone's runtime
are still the 22:59 rollback state (runtime md5 e7ad96658685af46f8baf09b67f377c1).

The export ships THIS folder, not the tool tree (`gamespec_pack.py` reads `fix.md`, `files/`,
`orig/` and writes `patch` = diff orig -> files), so the thing to fix is `files/`, and as it
stands the patch would be exactly the 25th-round `DM_AUDREN_HF` tilt - the build that failed to
open the game. The complete plan, the measured sizes/dates of every file involved, the trap in
`orig/` (if orig == files the patch is empty and the renderer-table fix is lost), the
`hle_codec.c` inconsistency and the fallback copies are recorded in
`evidence/r26/upstream-export-plan.md`.

(status: not-fixed - the audio defect has no host-side fix; the 25th-round cosmetic tilt failed
to open the game and is withdrawn; the case is being submitted upstream)
