# Bayonetta 3 (01004A4010FEA000) case file

## Current state

2026-11-24 08:30 (**runtime track, the 08:00 GPU-driver switch read against the 07:59 baseline — PurpleVK T28 is not "5-10x slower"; it is 3.0-4.8x slower on the four passes with real fragment work and 1.6-3.8x faster on every fixed-cost pass, which is why the fight, the port's only bottleneck, got three times longer**):
both runs are synchronised by the same scene transition (15 `[nvn] viewport 1360x768` lines inside one millisecond, old 127.212 s, new 77.036 s) and on the
first fight frame the draw counts match within 2-3% (222/215/2/92 against 217/210/3/66), so the passes compare one for one: G-buffer 1360x768 **10.08 → 47.93 ms
(4.76x)**, depth 1360x768 **8.74 → 33.66 (3.85x)**, 480x270 **5.95 → 17.77 (2.99x)**, 1600x1600 **4.45 → 15.14 (3.40x)**, whole frame GPU **35.82 → 118.34
(3.30x)** — and at the same time the 1-draw 1360x768 resolve **1.63 → 1.00 ms (0.61x)** and the 154-draw 1600x900 UI pass **1.11 → 0.29 (0.26x)**. The walk
reverses too: the old driver pinned at 30 fps sits at GPU p50 11.9-12.2 ms, PurpleVK at 60 fps sits at 8.3-8.4 ms with the same 1440x816 G-buffer pass at
0.18 ms / 288 draws against 1.97 ms / 331. **So the new driver's weakness is fill/fragment throughput and its strength is everything else** — and the fight is
the only place this port misses frames. Three settings moved with the driver and made it feel worse without changing any pass's cost: `pin 30` → `pin 0` with a
60 fps pin arriving at 41.054 s, `DM_DYN_SCALE=high` **absent for the whole run** (the 07:59 baseline had it on from 67.824 s), and `DM_GPU_TURBO=1` at 40.044 s
— the last one cuts the other way: at its highest GPU clock the new driver was still 3-4.8x slower on the same geometry, so clocks and thermal are excluded.
Odd but excluded: the quirk set is **identical** on both drivers (`lrz_touch on, gs_split on`) and `gfx_vk_quirks.c`/`.h` are byte-identical to upstream, so
quirks cannot be the difference; and `upstream_diff.py` (upstream fetched 08:26) puts this fork 20 files ahead of upstream on the Android layer, behind in
nothing that touches this path. The plan is below and needs no rebuild: switch the driver back (one tap), optionally try `Turnip_Gen8_V39` first, restore the
30 fps pin, keep `DM_DYN_SCALE=high`. P2 from the 07:45 entry is untouched and still pending.

2026-11-24 07:45 (**runtime track, step ② measured live — the steering is real, its settled state holds 30 fps, and its ramp is too slow to catch the fight that is already running**):
`env DM_DYN_SCALE=high` was applied through the ctl file at 67.824 s while the game ran (log `:433`), the steering reported on at 68.352 s (`:434`), and k
walked 1.00 → 4.00 over the run. **Verdict: keep it, permanently.** Once k had settled at 4.00 (144.4 s) this title has not had one fight frame above
**29.83 ms** (fight at 229.3-236.5 s: 67 frames, 25.03-29.83 ms, mean 27.01; GPU p90 24.9, frame time 33.3 ms = 30 fps, 0 late frames), while the fight that
started at 127.2 s — with k still at **1.00** — ran **132 frames, 90 of them ≥ 90 ms, mean 92.4, peak 111.4 ms (≈10 fps)** at 1360x768, exactly step ①'s
number. So step ② bought its 3.7x on the peak, but **not for the first fight of the session**: the controller had let k fall back to 1.00 at 114.3 s (the walk
was cheap, GPU p90 8.3 ms), the fight arrived at 127.2 s, k climbs only 15% per 30 presents (3.2 s per step at 100 ms frames), so k reached 2.01 at 139.2 s —
after the fight's expensive phase had already ended at 139.8 s. Two corrections to step ①'s projection: the **36.5 ms "fixed-size floor" does not exist** (the
same passes cost 1.35-2.23 ms and 0.93 ms at the same sizes later in the same run), and step ①'s 50-55 ms floor estimate was too pessimistic in the right
direction — the settled state is 25-30 ms. Nothing was changed; the plan below is (a) the two-line `env.txt` edit for the player, (b) one engine-side proposal
that needs approval, (c) the `medium` A/B called off on this run's own evidence. Numbers, the two stall frames and the rollback lines are in the Runtime
problems entry.

2026-11-24 07:20 (**runtime track, step ① measured — the ladder is the trigger, and the encounter adds a per-pixel price on top of it**):
builds, boots, plays; the symptom is unchanged, as a measurement-only run should be. With `DM_VK_PASS_TIMES=1` + `DM_NVN_VIEWPORT_CALLER=1360x768`
in `env.txt` the per-pass timings answer the branch question: **it is branch (a), the engine's own dynamic resolution, and not (b), an effect chain that
only appears there** — the engine is caught setting 1360x768 itself (13 `[nvn] viewport 1360x768 from libdmplay.so+0x11e664 < main+…` lines at 90.382 s),
the costliest passes sit at that size (G-buffer `39.66 ms` + depth `29.73 ms`), no new full-screen pass appears, and `new pipelines 0` / `texture uploads 0`
on every burst frame. **But area alone does not carry the cost**: at the nailed 1360x768 the frame runs 33.82 → 57.56 → 84.84 → 102-109 → 42.35 ms
(3.2x) while the draws move 224 → 231 (1.03x), and the same G-buffer pass costs 1.88 ns/px in the walk (49.178 s, 1440x816, 326 draws) against
37.97 ns/px in the fight (94.252 s, 1360x768, 231 draws). So step ② (`DM_DYN_SCALE`) is worth running — it can buy the two scene passes, 69.4 of the
107.2 ms — but the four passes whose own size never moves (22.24 + 12.21 + 1.61 + 0.43 = 36.5 ms) stay, so the projected floor is ~50-55 ms (~20 fps), not
60. Nothing was changed; the next move is the player's live A/B (`env DM_DYN_SCALE=high` through the ctl file, then `medium`), written up below.

2026-11-24 07:00 (**runtime track opened — the build is done, the game plays, and it now has a diagnosis**): the port
builds (7b2f8dec, 101 s), boots, reaches play and renders correctly. The symptom is a frame-rate cliff: at an enemy
spawn the frame rate collapses to ~10-15 fps for a second or two and then climbs back on its own. Measured: long frames
are pure GPU (94 ms GPU against 3-4 ms submit+present), with **0 new pipelines and 0 texture uploads** — compile and
upload are excluded by the log itself. The cause is the game's own dynamic resolution being spent, not enemy work; the
plan (measure the passes, then cap the ladder) is in Runtime problems and waits for the player.

2026-11-24 04:35 (**build track, fix applied and verified offline — the refusal is gone, the shaders decode**): gate 0
passed (the game's own streaming decoder is found in this 1.2.0 build and decodes byte-exact), steps 1-3 are in, and the
real shader split over the whole extracted RomFS now runs to completion: 6,424 shaders in 30 s, zero RED lines, the
split's tables byte-identical to the profile's own. The build dies no more at `extract v131072`; the stage after the split
(Vulkan shaders / host / data pack) is untested and is the player's next run.

Before the fix the first build (9622f953, started 03:30, died after 45 s) stopped at stage `extract v131072` on an
explicit RED guard, not on a tool error:

`[RED] Bayonetta 3 needs a step that boots the game in the Mac host (52 PlatinumGames PKZ archive(s) with Oodle
Kraken entries (Bayonetta 3), Oodle-compressed: …), which the Android port cannot run yet`

## Build problems

### 2026-11-24 PKZ/Oodle gate refuses the port before the shader split: the porter treats "Oodle-compressed" as GFPAK/Trinity only, so PlatinumGames PKZ is sent to the Mac host (status: fixed)

Symptom: every build dies 45 s in, at stage `extract v131072` (the pipeline's stage label at that point), after the
extraction wrote 552 files, with the RED line quoted above and `退出 1`. No product, no APK. Nothing was tried
twice: this is run 1 of 1 (`builds.py`: `2026-11-24 03:30 failed extract v131072 (45s) 9622f953`).

Cause: a hard guard with a one-line misclassification, in three places:

1. `nxnative/dm/games/profile_guess.py:226-233` — the detection **works and is right**: every RomFS file ending
   `.pkz` whose header is `pkzl` is read (u32 count at 0x10, entry table at 0x20 × count, then the name table) and
   counted when `b'OodleKraken\0'` appears in it → `oodle_pkz = 52` for this title. `profile_guess.py:205-206`
   raises `oodle_packs` with the description `'52 PlatinumGames PKZ archive(s) with Oodle Kraken entries
   (Bayonetta 3)'`.
2. `porter/pipeline.py:742` — **the filter**:
   `self.oodle_why = src['oodle_packs'][1] if src['oodle_packs'][0] and ('GFPAK' in src['oodle_packs'][1] or 'Trinity' in src['oodle_packs'][1]) else ''`
   The description names `PlatinumGames PKZ`, neither `GFPAK` nor `Trinity`, so `oodle_why` stays empty even
   though the source says the game needs an Oodle decode. The comment above it says so out loud:
   "PKZ packs still need the Mac host".
3. `porter/pipeline.py:787-788` — **the guard**:
   `for k in ('ue_legacy',) + (() if self.ue_why else ('ue_decode',)) + (() if self.oodle_why else ('oodle_packs',)):`
   `    if src[k][0]: raise BuildError(f'{self.app_name} needs a step that boots the game in the Mac host ({src[k][1]}), which the Android port cannot run yet')`
   Because `oodle_why` is empty, `'oodle_packs'` goes into the tuple, `src['oodle_packs'][0]` is true, and the port
   stops. This is a hard guard, not a capability probe: it is raised before any decoder is looked for.

The guard's premise is wrong for this phone. The game's own decoder path exists and is platform-complete here:

- `nxnative/dm/host/hle_oodle.c:77-115` (`lzd_find`) was written **for this exact title and build**: Bayonetta 3
  1.2.0's `main` has no `OodleLZ_Decompress` name, so the decoder is found as Oodle's streaming quartet
  (`OodleLZDecoder_MemorySizeNeeded`, `_Create`, `_Destroy`, `_DecodeSome`) by the two functions that reference
  `oodlelzcompressors.cpp` and the one that references the legacy-compressor message; `lzd_run` drives
  `DecodeSome` (fuzz-safe, no CRC, unthreaded) and checks its output length against the entry's stored raw length.
- The same file has two modes: `DM_OODLE_SERVE` (`hle_oodle.c:189-213`, request = u64 compressed length, u64 raw
  length, the bytes; answer = u64 decoded length then the bytes, one request at a time on stdin/stdout, exits when
  stdin ends) and `DM_OODLE_JOB` (`hle_oodle.c:148-186`, one batch file). Both call the same `dec_run`.
  `nxnative/dm/host/main.c:18` calls the serve entry point before the SDK starts (tool mode), i.e. the host needs
  only the rewritten modules mapped — not a booted game.
- `nxnative/dm/gfx/tools/shader_split.py:1140-1157` (`oodle()`) already speaks exactly that protocol: one host
  process per split worker, spawned from `DM_OODLE_HOST` with `DM_OODLE_MODULES`, `DM_OODLE_SERVE=1` in its env.
  `pkz_shaders` (`shader_split.py:601-611`) calls it per entry: `elif comp == 'OodleKraken': d = oodle(c, usz)`
  and then asserts `len(d) == usz` against the entry's own stored length.
- `porter/pipeline.py:958-968` (`oodle_host()`) **builds that same host as an executable** with `build.py --exe`,
  and `porter/pipeline.py:1009-1030` (`local_oodle_job`) **runs it on this phone** (Android/arm64, the game's own
  ARM64 decoder, `LD_LIBRARY_PATH` popped because bionic must not see the guest's glibc) — that is how the
  GFPAK (Pokémon Legends: Arceus) and Trinity (Pokémon Legends: Z-A) titles decode here, in batch mode.
- `nxnative/scripts/build_ipa_from_nsp.py:1423-1424` is where the split takes such a dict
  (`env = dict(env, **oodle())`), and `:1895` is the **Mac** path, which already routes
  `src['oodle_packs'][0]` with **no** GFPAK/Trinity filter. The Android porter added the filter; upstream's own
  NSP script has always treated PKZ as a decoder job.

So what is missing is not a decoder. It is (a) the filter at `pipeline.py:742` and (b) a transport for a
*streamed* decode: the porter only knows the batch job (`device_oodle` → `oodle_job()`, which walks `*.gfpak` and
`*.trpfs` and returns `DM_GFPAK_DECODED`), and its batch job writes every decoded byte to disk (a 14 GB PKZ set
would be a ~14 GB job file plus a ~14 GB decoded copy). The split wants an entry-at-a-time answer instead, which
is `DM_OODLE_SERVE`, which nobody ever ran from the Android side.

Proposed fix (plan only — needs the player's confirmation before any code change). Four steps, gate 0 first:

**Gate 0 (no code change, decides the whole plan).** Prove the decoder is findable and byte-exact on this build
before touching the porter:
1. Extract the game once (the app's own extract stage, or a port run up to the refusal) so a `.pkz` exists on
   disk; all of Bayonetta 3's shader objects are in `root_000.pkz` (`shader_split.py:589`), 14 GB in the RomFS.
2. Build the host as a tool: `build.py --game 01004A4010FEA000 --ndk <NDK> --out <dir> --exe --release` (the same
   call `oodle_host()` makes), `chmod 755`.
3. Run it as `DM_OODLE_SERVE=1 <dir>/dmhost <rewritten modules>` (argv = the modules folder, as
   `shader_split.oodle()` spawns it) and feed **one** PKZ entry: the bytes are sliced with the tree's own reader,
   `shader_split.pkz_entries(path)` (never by hand), preferring a `shader*.dat` / `autoshadereff.dat` entry.
4. Pass = the host prints `DM_OODLE_SERVE: OodleLZDecoder_DecodeSome at main+0x...`, answers exactly the entry's
   stored raw length, and the answer starts `DAT\0` (then, one level down, `VSO\0`/`PSO\0`/`CSO\0` and NVN magics
   inside the DAT). Record that answer's SHA-256 in this file as the regression hash.
   Fail = `lzd_find` dies with its own message ("no streaming decoder to find", "not two functions between them",
   "main has no MOD0"). Then this plan is dead and the fallback is the upstream `DM_OOZ` route (see "Upstream
   search"): a vendored Kraken decoder instead of the guest's.

**Step 1 (the filter).** `porter/pipeline.py:742`: drop the `('GFPAK' … or 'Trinity' …)` test so any
`oodle_packs` source sets `oodle_why` — `oodle_packs` is only ever GFPAK, Trinity or PKZ, and all three are the
game's own decoder's job. This makes the guard at `:787` unreachable for this title, which is the point: the guard
stays as the real fallback for a platform where no decoder can run.

**Step 2 (the transport).** `porter/pipeline.py`, `check_graphics`: when the Oodle source is PKZ (the description
names `PKZ`; keep a flag such as `self.oodle_serve_why`), do **not** take `device_oodle` (its job builder would
find zero GFPAK/Trinity records). Instead add a `oodle_serve()` method next to `oodle_host()` that builds the host
once (reusing `self.oodle_host_path`), `chmod 755`, and returns
`{'DM_OODLE_HOST': str(dmhost), 'DM_OODLE_MODULES': str(self.patched)}`; assign it to `self.oodle_run` so
`shaders()` (`pipeline.py:1159`) hands it to `split_shaders` → `env = dict(env, **oodle())`
(`build_ipa_from_nsp.py:1424`) → `shader_split.oodle()` spawns one host per worker. Nothing else in the pipeline
moves; the batch path for GFPAK/Trinity is untouched. (On the phone `oodle_where()` returns `'local'`, so no adb
is involved; a desktop porter driving adb still needs a pipe over adb, which `device_oodle`'s own docstring says
resets when both directions are busy — out of scope here, and it must then say so instead of half-working.)

**Step 3 (two small robustness changes in the split).**
- `shader_split.py:1147-1150`: pop `LD_LIBRARY_PATH` from the spawned host's env (`dict(os.environ,
  DM_OODLE_SERVE='1')` minus it). `local_oodle_job` already learned this for the phone; a host spawned from the
  split inherits the guest's glibc path and is a bionic binary.
- `shader_split.py:601-611` `pkz_shaders`: when no `DM_OODLE_HOST` is set, **skip** the range with one RED line
  and a count, the way `gfpak_members` does (`shader_split.py:776`), instead of letting `oodle()` `red()`-exit
  (`red` = `sys.exit`, `shader_split.py:62`). This is what makes the cheap intermediate step below possible.

**Cheapest intermediate step (independent, ~10 minutes of the player's time, and step 3 alone enables it):** run
the port with the Oodle entries *skipped* — no host build, no decode. The build then passes extract and rewrite and
compiles an APK, so the profile, the rewriter, the SDK patches and the guest memory layout get their shakedown
before any decoder work. It is not a playable port: 0 of ~8,024 shader objects (`profile_guess.py` note for this
engine, `pkz_shader`'s count is in the archives) reach the translator, so the game will draw nothing or die at
boot. Do it only as a diagnostic.

**Effort, honestly:**
- Gate 0 + steps 1-3: 3 files (`porter/pipeline.py`, `nxnative/dm/gfx/tools/shader_split.py`, plus nothing in the
  host — `hle_oodle.c` needs no change), roughly 50-80 lines net, and one real port run. Half a day to a day,
  most of it the two long steps: the host build (`--exe`, minutes) and the split (all of the PKZ entries that
  `pkz_jobs` ranges over are stored, then decoded one at a time through a pipe; see the risk list).
- Upstream `DM_OOZ` route (a vendored Kraken decoder instead of the guest's): 2-4 days. `DM_OOZ` is
  seedds/nxnative #2614 (open): an external decoder from `github.com/powzix/ooz`, GPL-3.0, deliberately kept out
  of the repository, and this fork has **no** `DM_OOZ` anywhere (grep: nothing). It would need the sources
  vendored under `nxnative/dm/third_party/` (which already holds `zstd`, `bcdec`, `libvpx` — a vendored C
  decompressor is normal here), an NDK build rule, the `pkz_shaders` call site and a GPL notice. Its advantage:
  no guest code, no `lzd_find` heuristics, and it would cover Astral Chain (PKZ v1, upstream #319, already in this
  fork's `pkz_entries`) and every other Kraken container.
- Full pure-Python Kraken decoder: **1-2 weeks**, ~2,000+ lines ported from ooz plus a corpus. Kraken is not in
  `zlib`, `lzma`, `lz4` or `zstd`, nothing like it is in this tree (grep for `oodle` outside the porter finds only
  `hle_oodle.c` and the tool comments), and a Python decoder would be the slowest thing in the port at 14 GB.
  This is the one option not worth taking while the guest decoder is available.

Verification (no device needed for gate 0; the phone is the device for the rest, as always):
- `python3 -m py_compile` on the touched files, and `porter doctor` once (the port must still reach the same
  stages in the same order for a GFPAK/Trinity title — 0100F43008C44000 or 01001F5010DFA000 — since step 1 touches
  the branch they share).
- Gate 0 above: one entry, stored raw length matched, `DAT\0` magic, SHA-256 recorded.
- A synthetic unit check for step 3 (this checkout keeps no `tests/` folder, so it is a standalone script run as
  plain `python3`): a hand-built 2-entry `pkzl` archive in a temp dir (one `None`, one `OodleKraken`) through
  `pkz_shaders` — with no `DM_OODLE_HOST` it must skip and count, not exit; with a stub `oodle` it must reach
  `pg_shader`/`scan_blob`; a wrong `usz` must still be caught by the existing length assert.
- The real run: a full port. Pass = the split's line reports a non-zero shader count, `shader_split.log` has no
  `nothing decodes them`, and the build walks on to the rewrite and `data pack`. The shader count should be
  recorded here next to the 8,024-object note in `pg_shader`'s docstring for cross-checking.

Risk:
- **`lzd_find` heuristics** (`hle_oodle.c:97-115`) are address-shape rules for one build of `main`: exactly two
  functions referencing `oodlelzcompressors.cpp`, the legacy message in the first, exactly two between them. If
  the update's `main` differs, it dies loudly — gate 0 is exactly that check, and it is cheap. This is the single
  highest risk in the plan, and the reason the plan starts there.
- **Time**: `pkz_jobs` (`shader_split.py:588-599`) ranges over **every entry of every PKZ**, movies and audio
  included — 14 GB decoded through a pipe. On a phone that is likely tens of minutes, and it is the step most
  likely to force a follow-up. The cheap mitigation, if the first run is too slow: a name filter in `pkz_jobs`
  (`.dat` entries only — `pg_shader` only ever comes from DAT members, `pgdat_members` `:646-657`),
  falling back to all entries when that yields nothing.
- **Memory**: one host process per split worker, each with the game's `main` mapped and ~16 MB of decoder scratch
  (`hle_oodle.c:159,194`). Fine at the split's worker count, but a bound to watch.
- **The profile is provisional** (`dm/games/01004A4010FEA000`, "Android: experimental"), so the split's tables are
  taken as they come (`own=True` in `split_shaders`) and the run will not fail on a table mismatch. The profile
  was generated by the porter and has not been hand-checked — after the shaders land, the runtime side of this
  title (GPU code range, `hle_nvn.c`, per the engine note in `nxnative/AGENTS.md`) is the next case.
- **Storage**: extraction plus a 14 GB decode is disk-hungry on the same volume as the game folder; the batch job
  path is avoided for exactly this reason, and the serve path writes nothing but the package.

Evidence:
- Build 9622f953: log.txt (2.3 KB) ends on the RED guard at 03:31:12 after 552 extracted files; `record.json`
  `phase FAILED, stage "extract v131072", seconds 45`.
- `builds.py`: 1 run of this title, failed; the previous title to port on this phone (0100C5601A2E2000) is `ok`,
  so the porter itself works and this is game-specific.
- `card.py` on the source file: "5 file(s), 0 title(s)", i.e. a ticketless dump — only tickets were readable
  without keys; the porter's own extraction (which has the keys) read the title as Bayonetta 3 1.2.0, base +
  update v131072.
- The four code sites above (`profile_guess.py:226-233`, `pipeline.py:742`, `pipeline.py:787-788`,
  `shader_split.py:601-611` and `:1140-1157`) quote the whole path from detection to refusal, and
  `pipeline.py:1009-1030` plus `hle_oodle.c:148-213` show the decoder and its host already run on this phone in
  the batch mode.

Player headline: 贝优尼塔3 在"提取"这一步就被工具主动拒绝，不是文件坏了，也不是手机跑不了

Player cause: 这游戏把 8,000 多个着色器压在 52 个 PKZ 压缩包里（Oodle Kraken 压缩）。移植工具里判断"这游戏要解码 Oodle"的那一行代码只认两种包（GFPAK、Trinity 的 trpfs），不认 PKZ，于是把 PKZ 当成"只能回 Mac 电脑上解码"，直接报错退出——其实游戏自带的解码器就在这个工具里，而且已经能在这台手机上跑（阿尔宙斯、宝可梦Z-A 就是这么解的），缺的只是"边扫描边逐条目解码"这条通道。

Player fix: 建议先做一个不花钱的验证（不改代码）：把工具里的宿主程序编译出来，用它解 root_000.pkz 里的一个条目，看看能不能找到这游戏自己的流式解码器、解出来的长度对不对、开头是不是 DAT。通过了就改三处：把 pipeline.py:742 那个"只认 GFPAK/Trinity"的判断去掉；给 PKZ 走"逐条目喂解码器"的通道（新加 oodle_serve()，把 DM_OODLE_HOST/MODULES 交给着色器扫描）；扫描端在没有解码器时改为跳过并计数、而不是直接退出（同时顺手修掉 bionic 下 LD_LIBRARY_PATH 的问题）。工作量和风险都写在上面的计划里；另一种方案是上游还没合并的 DM_OOZ（引一份开源 Kraken 解码器，2-4 天）。等你确认后我再动代码。

## Runtime problems

Run logs read: `ports/Bayonetta3-data/log.txt` (latest, 606 lines) and `log.prev.txt` (the run before, 3,472 lines).
`env.txt`: Adreno 710 on turnip `710_720_722_v4.6-sw`, `DM_VK_MT_REPLAY=1`, no profile overrides — every `DM_*` switch
the core reads is at its default, and `profile/01004A4010FEA000/android.tsv` carries only status/package/orientation.

### 2026-11-24 Frame collapse is the game's own dynamic resolution running up to native, not enemy work (status: open — plan executed: steps ① and ② ran, read the 07:45 entry)

Symptom: in play, at an enemy spawn, the frame rate falls to ~10-15 fps for a second or two and then recovers on its
own. Not a constant low frame rate, no crash, no black screen, no content that fails to appear. The port's own adaptive
frame rate follows it down and holds there: 60 fps at 94.116 s → 40 fps at 105.510 s (`p90 56.3 ms, late 7/64`) → 30 fps
at 109.547 s (`p90 104.2 ms, late 64/64`) — so after the burst the player is also left on a lower step, which is why the
recovery reads as gradual.

Cause: **the engine's own dynamic resolution controller is what moves the cost, and the host reports it the real GPU
time.** This title has no render-scale stub, so `hle_nvn.c:2068` takes the `engine_dyn_tick()` branch (`:2039`) instead
of the stub path. The engine measures its GPU time through `nvnDeviceGetTimestampInNanoseconds` (`hle_nvn.c:2564`) and
the host answers with `gclk_map()` (`:2029`, `:2566`); with `DM_DYN_SCALE` unset, `engine_dyn_tick()` returns at its
`if (!lo) return;` and the factor k stays 1, so the engine reads true times. At the resolution the game holds while
walking (7.1-7.5 ms frame work, GPU busy 7.28 ms, 251 draws, 60 fps) the engine sees enormous headroom and walks its
resolution ladder up; each rung changes the render size only, which is why the log shows 0 new pipelines and 0 texture
uploads while the GPU time steps 18 → 60 → 103 ms in single frames. The spawn lands when the ladder is at its top; the
engine then finds it cannot hold that size and walks back down, which is the "recovers by itself".

That the rungs are resolution and not content is what the numbers say: the frame cost is proportional to the render area
and to nothing else. Discrete plateaus in `log.prev.txt` sit at 17.8-18.1 ms (frames 50229-50238), 59.1-61.8
(50408-50423), 101.6-105.3 (50424-50438) and 37.2-39.4 (50891-50906), each rock-stable within ±1 ms and each entered in
one or two frames, `new pipelines 0` throughout — a fixed quantity switching between levels, not varying work. Taking
the lowest plateau as the coarsest rung the run uses, the plateaus' square-rooted ratios are 1.45x, 1.82x and 2.39x in
linear size, which lands on the ladder the same run reuses at one pool offset (`log.txt:362-369`: 640x360, 720x404,
800x448, 960x540, 1120x628 over the same memory at +131342336; `:601`: 1024x576 sampled over 1360x768 at +211968000) —
960x540, 1120x628 and 1360x768 against a 640x360 base are 1.50x, 1.75x and 2.13x — inside 13%. Cost per pixel then comes
out at 78 to 105 ns/px at every rung: one fixed cost per pixel, and the only thing that moves is the area. The rung
identification is inference from the sizes the run itself aliases; step 1 below measures it. Draw count does not explain
it: draws go 251 → 784 (3.1x) while a single frame goes 7.4 → 94 ms (12.7x), and across 114 `[perf]` windows in
`log.prev.txt` corr(GPU, draws/frame) is +0.52.

Excluded by the log, not by argument: shader/pipeline compile (`new pipelines 0 + shader libraries 0, 0.0 ms in all`) and
texture upload (`0 first + 0 re-uploads, 0.0 MB / 0.0 ms`) on every burst frame — `log.txt:582-587`, frames 5448-5453:
`whole frame ~96 ms, submit+present 3-4 ms, GPU 94 ms`. The CPU replay side is cheap throughout (replay 1.2-3.5 ms,
descriptor sets 0.3-1.2 ms, pipeline keys ≤0.3 ms), so descriptor churn and replay cost are out as well.

Measured on 2026-11-24 07:13 (this entry's step ①): the two-candidate picture above held up, with two amendments. The climb is not caught rung by rung
— the size arrives already at 1360x768 in the engine's own `nvnCommandBufferSetViewports` call at 90.382 s, the first frame of the burst (calm frames
before it are at 400x224, area ratio 11.7x, not the 5.7x estimated here from 103/18 ms). And the cost is not area alone: 3.2x of the burst comes from a
per-pixel price the encounter raises (1.88 → 37.97 ns/px on the same G-buffer pass). See the 07:20 entry below for the numbers and the corrected
projection for step ②.

**Step ① ran on 2026-11-24 07:13 — result: outcome (a), with a correction.** The numbers and what they leave standing are in the entry below
("the ladder takes the top rung, and the encounter raises the per-pixel price on top of it"). Short form: the sizes move 11.7x (400x224 → 1360x768) and the
engine is caught calling `nvnCommandBufferSetViewports(1360x768)`, so the ladder is the trigger and step ② applies; but the frame ramps 3.2x at a constant
1360x768, so capping the ladder cannot bring the encounter back to 60 fps by itself — steps ②/③ are kept, with the expected size of the win corrected.

Proposed fix (**no code changes** — two env lines and one ctl line; step 1 measures, step 2 acts):

1. Measure, one run, no behaviour change. Append to `ports/Bayonetta3-data/env.txt` as the last two lines:
   `DM_VK_PASS_TIMES=1` and `DM_NVN_VIEWPORT_CALLER=1360x768`. Relaunch, play into the enemy encounter.
   `DM_VK_PASS_TIMES` (`settings.tsv:312`, debug, start) puts a GPU timestamp around every pass and the per-frame line
   then lists the costliest passes with their size; `DM_NVN_VIEWPORT_CALLER` (`settings.tsv:169`, debug, live) prints
   the call chain of `nvnCommandBufferSetViewports` at 1360x768 and so proves the engine itself is the one resizing.
   Two outcomes decide it: (a) the expensive passes all sit at one large size and their number barely moves → it is the
   ladder, step 2 applies; (b) the pass sizes barely move and the extra cost is a few newly appearing full-screen passes
   → the effect chain is the cost, step 2 will not help and that becomes the next case. Rollback: delete both lines
   (unset = off for both). A debug-scope key is refused by the profile checker (`settings_registry.py check` says
   `a debug setting; profile may not set it`), but `env.txt` reaches the process through `getenv` at launch, which is how
   the previous local cases ran their debug switches.
2. Act on the ladder: add `DM_DYN_SCALE=high` to the same `env.txt` (`settings.tsv:27`, profile, live). The steering
   reports the GPU clock up to 4x as fast (`hle_nvn.c:2039-2056`, `kmax = 1 / lowest^2`), so the engine's controller
   believes the GPU is slower and stops taking the top rungs; it never holds a coarser size than the engine itself would
   pick, and the engine's own floor still applies. `high` is the level for a 5.7x overshoot (budget 80% of the frame
   time, factor to 4.0); `DM_DYN_SCALE=medium` is the same switch at 2.0 if 0.5x looks too soft. No profile in the fork
   ships this row, so it is unset here — and unset is exactly the k=1 collapse in the log.
   Rollback: delete the line (unset = off; `hle_nvn.c:2043` puts k back to 1 at the next 30th present).
3. Optional, no relaunch: `DM_DYN_SCALE` is live, and `hle_hid.c:167` turns an `env KEY=VALUE` line of the ctl file into
   `setenv` and logs `DM_CTL: env KEY=VALUE`. An `env DM_DYN_SCALE=high` line in
   `/data/user/0/com.nx.android/files/ctl-01004A4010FEA000.txt` gives an A/B on the same encounter seconds apart;
   `env DM_DYN_SCALE=` turns it off again. Rollback: the same empty line.

Weighed and rejected as the lever: the LRZ touches and the per-pass `ALL_COMMANDS` barrier
(`gfx_vk_exec_passes.inc:644-650`, `DM_VK_LRZ_TOUCH` defaulting to `LRZ_ALL` through the Adreno quirk at
`gfx_vk_quirks.c:19`) scale with pass count, and pass count does not track the cost here; `DM_VK_CB_DRAWS` (128) and
`DM_VK_UBWC` (3) are likewise unchanged across the collapse. Benign and not to chase: `[RED] surface offers no format 0
for the window texture` (`log.txt:143`), `[RED] cube view refused …` (`:359`), and `[alias] stale read`
(`gfx_vk_tex.c:383`) — the alias lines are the ladder's own footprint.

Open, for the next case if outcome (b) or a residual cost survives step 2: at 640x360 a frame already costs 78 ns/px,
which is ~100 fill-passes' worth on this GPU class — the frame is dozens of overlapping full-screen touches and the
per-pixel pipeline itself is heavy. Capping the area buys the 5.7x; cutting the touches is a separate job.

Player headline: 掉帧不是敌人太多，是游戏自己的动态分辨率一路拉到了满屏原生
Player cause: 这游戏的引擎自己读 GPU 时间调分辨率。低分辨率时每帧只要 7 毫秒，引擎以为余量大得很，就一级一级往上加（640x360 → 960x540 → 1120x628 → 1360x768）。每升一级只改分辨率、不加新着色器，所以日志里是“新管线 0、纹理上传 0”，但 GPU 时间照面积涨：18 → 60 → 103 毫秒，而且是瞬间跳一级。敌人刷出来那一下正好是它把攒的余量花到底的时候，看起来就像“一刷敌人就卡”；之后它自己发现撑不住、一级一级降回来，就是“过一会儿自己好”。不是崩溃，也不是着色器编译，是跑得太顺导致的过冲。
Player fix: 三步，都不改代码。① 先只测不调：在 ports/Bayonetta3-data/env.txt 末尾加两行 DM_VK_PASS_TIMES=1 和 DM_NVN_VIEWPORT_CALLER=1360x768，重开游戏打到那场敌人。日志会列出最贵的 pass 和它们的尺寸——贵的 pass 全挤在 1360x768 这种大尺寸上、数量没变，就是分辨率问题，走第②步；如果尺寸几乎没变、贵的是几个新冒出来的满屏 pass，那是效果链自己的开销，第②步救不了，我按那条线另写方案。② 加一行 DM_DYN_SCALE=high（太糊就换 medium）：它不降别人的画面，只是让引擎“以为”GPU 慢 4 倍，从而不敢拉满；引擎自己的下限仍然管用。③ 不想重开游戏就热改：把 env DM_DYN_SCALE=high 写进 /data/user/0/com.nx.android/files/ctl-01004A4010FEA000.txt，日志会回一行 DM_CTL: env DM_DYN_SCALE=high，同一场敌人前后对比即可。回滚：删掉这几行（DM_DYN_SCALE 不设就是关，DM_VK_PASS_TIMES 不设就是关），不用重新打包。

### 2026-11-24 07:20 Step ① read: the ladder takes the top rung, and the encounter raises the per-pixel price on top of it (status: open — its step ② ran, superseded by the 07:45 entry; its 36.5 ms floor is corrected there)

Symptom: the same one — ~10-15 fps for a second or two at an enemy spawn, then a recovery that leaves the player on a lower step. This run was
measurement-only (`DM_VK_PASS_TIMES=1`, `DM_NVN_VIEWPORT_CALLER=1360x768` in `ports/Bayonetta3-data/env.txt`, backup `env.txt.before-2026-11-24e`), held at
108.076 s in the background; 134 `GPU spike` frames (818-3508) and 6 `passes by GPU time` windows are enough to decide the branch.

Cause — **branch (a): the engine's own dynamic resolution, not branch (b)'s effect chain.** Four measurements, in order of strength:

1. **The engine is caught doing it.** 13 lines `[nvn] viewport 1360x768 from libdmplay.so+0x11e664 < main+0xd09f24 < main+0xcf0bd8 …` at 90.382-90.383 s,
   then at 92.385, 93.274 and 106.633 s (`log.txt:519-533`, `:579`, `:596`, `:723`). `nvnCommandBufferSetViewports` is called from the game's own code, not
   from the host, and the 90.382 s call is the first frame of the burst — frame 3377 at 90.482 s is already 33.82 ms.
2. **The sizes change by 11.7x in area, and that is where the money is.** Calm frame at 77.784 s: 59 passes, `10.39 ms in passes`, GPU busy 10.56 ms, the
   costliest passes at **400x224** (1.72 / 1.45 / 0.70 ms, 1 draw each). Burst frames: the same slots at **1360x768**. 400x224 = 89,600 px, 1360x768 = 1,044,480 px.
   The two biggest passes at the peak are exactly the two full-screen scene passes at that size: `#34 39.66 ms (1360x768 fmt 122, 231 draws)` and
   `#11 29.73 ms (1360x768 fmt 0, 224 draws)` = 69.4 of the frame's 107.2 ms.
3. **No new pass appears, so (b) is out.** Every burst frame is the same six signatures as the calm frames: G-buffer `1360x768 fmt 122 ~224-249 draws`, depth
   `1360x768 fmt 0 ~218-250 draws`, `480x270 fmt 37 2 draws`, `1600x1600 fmt 0 74-106 draws`, `1360x768 fmt 122 1 draw`, `1600x900 fmt 37 151 draws`. Pass count
   goes 59 → 63-69, i.e. the same class of passes, no added full-screen chain. Two of the six are rock-flat through all 132 burst frames (`1 draw`
   resolve 1.59-1.63 ms, `1600x900 fmt 37 151 draws` 0.42-0.45 ms), which also rules out a global GPU clock drop as the multiplier. And the counters that
   would show new work are zero on every burst frame: `new pipelines 0 + shader libraries 0, 0.0 ms in all; texture uploads 0 first + 0 re-uploads`.
4. **Correction to the plan's arithmetic: the area is not the whole story.** At a nailed 1360x768 (no rung change anywhere in 90.4-102.8 s) the frame walks
   33.82 → 57.56 (56 ms plateau, 14 frames) → 84.84 → 102-109 (60 frames) → 90 → 85 → 69 → 58 → 42.35 ms. In the same stretch the G-buffer's draw count
   moves 224 → 231 (1.03x) while its cost moves 10.76 → 39.66 ms (3.7x). Every pass that touches the scene scales together by ~3.6x (depth 8.15 → 30.69,
   `480x270` 5.52 → 22.24, `1600x1600` 3.56 → 12.21) and the two that do not touch it stay flat. Against the walk the same G-buffer pass is 20x the price
   per pixel at a *smaller* size: 1.88 ns/px at 1440x816/326 draws (49.178 s) against 37.97 ns/px at 1360x768/231 draws (94.252 s). The encounter raises the
   per-pixel price; the ladder multiplies it by 11.7x of area.

What the four numbers leave standing for step ②: the ladder is the switch that decides whether that price is paid over 89,600 px or 1,044,480 px, so capping it
is the right lever — but two of the four expensive passes are nailed to their own size and to the encounter's price: `480x270 fmt 37 2 draws` at **22.24 ms**
(171.6 ns/px, the heaviest shader in the frame by an order of magnitude) and `1600x1600 fmt 0` at **12.21 ms**, plus 1.61 + 0.43 ms of fixed small passes, total
**36.5 ms**. With `DM_DYN_SCALE=high` (kmax 4.0, i.e. a 4x area cut at most) the two scene passes project to 69.4/4 = 17.3 ms, so the encounter lands at
**~54 ms (~18-20 fps) instead of 107 ms (~9 fps)** — a real 2x, not a cure. `medium` (kmax 2.04) would be weaker: ~35 + 36.5 ≈ 71 ms. The residual 36.5 ms is the
next case, and the prime suspect there is the quarter-res 2-draw pass at 171.6 ns/px.

Proposed fix — **no code change, no rebuild; the player's own two lines:**

- **A/B first, live, on the same encounter (the plan's step ③).** Create/edit `/data/user/0/com.nx.android/files/ctl-01004A4010FEA000.txt` (it does not exist
  yet; `front_player.c:844` names it, `hle_hid.c:167` turns an `env KEY=VALUE` line into `setenv` and logs `DM_CTL: env KEY=VALUE`) and put in it:
  `env DM_DYN_SCALE=high`, then play into the same fight. Keep `DM_VK_PASS_TIMES=1` and `DM_NVN_VIEWPORT_CALLER=1360x768` in `env.txt` for this A/B — the
  sizes are the point. Then change the line to `env DM_DYN_SCALE=medium` and play the same encounter again.
  Pass in the log, three lines, in this order:
  1. `[nvn] engine dynamic resolution steering on (DM_DYN_SCALE=high: GPU clock factor up to 4.00, budget 80% of the frame time)` — the row was read
     (`hle_nvn.c:2039-2056`; it re-reads `getenv` every 30 presents, which is what makes it live).
  2. `[nvn] engine dynamic resolution: GPU clock factor 1.00 → 1.15 …` — the engine is actually being steered (the host is scaling the clock the game reads
     through `nvnDeviceGetTimestampInNanoseconds`, `hle_nvn.c:2564`).
  3. The render sizes in the `[alias]` lines and the frame GPU time: 1360x768 → 1024x576 / 960x540 and the burst ~107 → ~50 ms is the fix working.
  **If 2 and 3 do not move** (k moves but 1360x768 stays), this title's ladder does not read the NVN timestamps — it is not the Trinity pattern the steering
  was built for (`hle_nvn.c:1995-2010` says so out loud), `DM_DYN_SCALE` is the wrong lever here, and the next case is the per-pixel price (the 480x270 2-draw
  pass and the `fmt 122` G-buffer shader). Say so in the log and stop rather than escalate the level.
- **Make it permanent only if the A/B helped (the plan's step ②):** add `DM_DYN_SCALE=high` (or `medium` if `high` looks too soft on the same encounter) as
  the last line of `ports/Bayonetta3-data/env.txt`, and drop `DM_VK_PASS_TIMES=1` and `DM_NVN_VIEWPORT_CALLER=1360x768` in the same edit — they are
  measurement-only, and `settings.tsv:312` warns `DM_VK_PASS_TIMES` "disturbs Adreno's binning: compare runs only".
- **Rollback:** delete the `env DM_DYN_SCALE=…` line from the ctl file, or replace it with `env DM_DYN_SCALE=` (unset = off; the host logs the steering off at
  the next 30th present and puts the clock factor back to 1). In `env.txt` delete the row; all three switches are off when unset. Nothing here needs a rebuild,
  a reinstall or a new data pack.

Evidence:
- `ports/Bayonetta3-data/log.txt` (729 lines, this run): viewport caller `:519-533`, `:579`, `:596`, `:723`; burst frames `:534-612` (3377-3426),
  `:613-703` (3427-3508); calm per-pass windows `:361` (26.125 s), `:401` (39.178 s), `:424` (49.178 s), `:460` (61.821 s), `:499` (77.784 s), `:709` (105.740 s);
  frame counters `:386` and every burst frame (`new pipelines 0 … texture uploads 0`).
- `log.prev.txt` is the baseline and carries **no** per-pass data (0 `passes by GPU time`, 0 `GPU spike` lines — `DM_VK_PASS_TIMES` was off), so the branch
  decision rests on this run's internal contrast: calm frames vs burst frames in the same session, same driver, same scene. What the baseline does confirm is the
  magnitude and the shape: `GPU 52.3-54.3 ms` plateau (frames 5432-5447) then `GPU 92.7-95.8 ms` (5448-5459) — 07:13's 56 ms and 107 ms plateaus are the same
  two steps, a little higher because `DM_VK_PASS_TIMES` disturbs the binning.
- Also from this run: 0 new pipelines and 0 uploads on every burst frame, replay 3.45 ms (descriptor sets 1.10), queue submit 0.10 ms, `0.15-0.29 ms outside`
  the passes at the peak — the CPU side is not the cliff, exactly as at 07:00.
- Post-burst, the ladder is at `1024x576 / 1280x720` (`[alias] stale read`, `:704-706`, `:720`) with `GPU busy 28.82 ms` (`:708`), i.e. the recovery is the engine
  walking back down plus the encounter's price going away, not the host doing anything.
- Mechanism named, not proven, for the residual 36.5 ms: the quarter-res pass is `480x270 fmt 37, 2 draws` — a full-screen quad pair at 171.6 ns/px, 90x the
  1.88 ns/px the G-buffer pays when it is cheap, and it was 0.72 ms in the calm frame at 61.821 s (`:460`) with the same 2 draws and the same size. Whatever its
  shader gathers, the encounter turns it on. That is the measurement the next case starts from.

Player headline: 第一步测完了：确实是游戏自己的动态分辨率把画面放大到 1360x768，但“放大”只解释了一部分——打斗时每一像素本身也贵了大约 20 倍

Player cause: 日志里抓到了游戏自己调用设置视口 1360x768（来自 libdmplay.so 的代码，13 条），同一时刻最贵的两个 pass 就是 1360x768 的场景 pass（39.66 ms）和深度 pass（29.73 ms），而且全程“新管线 0、纹理上传 0”，也没有多出新的满屏 pass——所以是分辨率，不是新效果链。但要说清楚：在 1360x768 这个尺寸完全不变的情况下，一帧从 33.82 涨到 107 ms（3.2 倍），真正干活的那个 pass 每像素从步行时的 1.88 ns 涨到 37.97 ns（约 20 倍，而此时面积反而更小）。另外有四个 pass 尺寸是钉死的、不跟着分辨率缩：480x270 那个 2 次绘制的满屏 pass 要 22.24 ms（每像素 172 ns，全场最贵）、1600x1600 阴影 12.21 ms，加上两个小的共 36.5 ms。所以降分辨率能把 107 ms 压到 50 ms 左右（约 20 fps），回不到 60。

Player fix: 第二步先热改做对比，不用重装也不用重新构建：新建/编辑 /data/user/0/com.nx.android/files/ctl-01004A4010FEA000.txt，写一行 `env DM_DYN_SCALE=high`，打到同一场敌人；再把这一行改成 `env DM_DYN_SCALE=medium` 打第二遍。env.txt 里那两行测量开关先留着（这次要看尺寸）。看日志三行：①`engine dynamic resolution steering on (…GPU clock factor up to 4.00…)` 说明设置生效；②`engine dynamic resolution: GPU clock factor 1.00 → 1.15 …` 说明引擎真的被带动；③尺寸从 1360x768 掉到 1024x576/960x540、那一下从 ~107 ms 降到 ~50 ms 就是有效。如果②后面的尺寸完全不降，说明这游戏的动态分辨率不读 NVN 时钟，DM_DYN_SCALE 对它无效——那就别再加码，我另开一个 case 查那 36.5 ms 的固定尺寸 pass。确认有用之后再把它写进 ports/Bayonetta3-data/env.txt 长期生效，并同时删掉 DM_VK_PASS_TIMES=1 和 DM_NVN_VIEWPORT_CALLER 这两行。回滚：ctl 里写 `env DM_DYN_SCALE=`（或删掉那行），env.txt 里删掉对应的行，三个开关不设就是关。

### 2026-11-24 07:45 Step ② read: `DM_DYN_SCALE=high` is real and its settled state holds 30 fps, but the loop is slower than the fight (status: pending approval)

Symptom: the same one — the frame rate collapses at an enemy spawn and recovers by itself. This run had `env DM_DYN_SCALE=high` applied **live** at 67.824 s
(`DM_CTL: env DM_DYN_SCALE=high` from the ctl file) with `DM_VK_PASS_TIMES=1` and `DM_NVN_VIEWPORT_CALLER=1360x768` still in `env.txt`, and the player played
into the same enemy encounter. Log read: `ports/Bayonetta3-data/log.txt`, this run only (the file kept growing past the fight the player stopped at — frame 20,700
at 2,400+ lines — so the late windows are traffic, not the encounter). Numbers below carry a frame number or a log line so they stay citable.

**Verdict on step ②: it works, it is visible in the log end to end, and it does not fix the fight that starts while k is low.**

1. **The row is read and the engine is steered.** `engine dynamic resolution steering on (DM_DYN_SCALE=high: GPU clock factor up to 4.00, budget 80% of the frame
   time)` at 68.352 s (`:434`), then **29** `engine dynamic resolution: GPU clock factor …` lines (`:470-1190`): 1.00→1.15→1.32 (99.3-100.3 s), back to 1.00
   (114.3 s), 1.00→1.15→4.00 over 127.378-144.431 s, 4.00↔3.48 (197.6/198.6 s), and a decay 4.00→1.00 over 256.6-272.6 s. The three expected lines are there.
2. **Settled, it holds the frame.** Every `[nvn] timing` window from 154.5 s to 224.6 s reads frame time p50 **33.3 ms** (30 fps) with GPU p50 13.8-15.8 and p95
   15.9-21.5; the fight at **229.3-236.5 s** (67 `GPU spike` frames, the most-draws scene pass at 1024x576-1360x768 with 229-338 draws, 9.3-13.7 ms) peaks at
   **29.83 ms**, GPU p90 24.9, and the window at 234.6 s reports frame time p50 33.32 ms, `late on screen 0 of 64`. Nothing in the 300 s after the ramp goes above
   30 ms except the two stall frames below.
3. **Not settled, it changes nothing** — and the log says why, frame by frame. The burst starts at frame **3625 (127.212 s)**; the k line that turns the fight's
   pressure into a response is `GPU clock factor 1.00 → 1.15 at present 3629` (127.378 s), i.e. **the first four burst frames ran at k = 1.00**. From there the
   steps are 3.2 s apart (129.993 → 1.32, 133.281 → 1.52, 136.407 → 1.75, 139.244 → 2.01, 140.427 → 2.31) because the ramp is **+15% per 30 presents** and 30
   presents at 100 ms are 3.2 s. The expensive phase was frames 3625-3756, 127.2-139.8 s: 132 frames, **90 of them ≥ 90 ms, mean 92.37, max 111.41 ms**, the
   G-buffer 1360x768 pass 222-258 draws at 17.5-40.7 ms. The rung never moved during it — the most-draws scene pass is 1360x768 from 127.3 s to 156.1 s.
4. **Why the burst ended is not k.** At a fixed 1360x768 the price per pixel of the same pass fell 7.95 → 3.60 ns/px between 139.2 and 139.8 s (frames 3745-3756,
   70.6 → 42.4 ms) while k was 2.01. k cannot change the real cost of a pass — it only changes what the engine reads — so the burst ended because the encounter's
   expensive phase ended, not because the steering landed. That is the honest reading, and it is why step ② gets no credit for the first fight.
5. **Correction to step ①: the 36.5 ms fixed-size floor does not exist.** The four passes that made it are 10x cheaper later in the same run at the same sizes:
   the `480x270 fmt 37` quads 22.24 ms → 1.35 / 1.58 / 1.92 / 2.23 ms (234.638 s, four of them, 7.1 ms in total) and the `1600x1600 fmt 0` shadow 12.21 ms →
   0.93 ms at 116 draws (156.1 s) and 0.71-1.40 ms at 72-78 draws (231.2 s) — *more* draws for 13x less time. So their cost was part of the encounter's price,
   not a fixed budget, and step ①'s "~54 ms, not a cure" was pessimistic in the right direction: the settled state is 25-30 ms. What the encounter turns on is
   still the quarter-res quad passes and the `fmt 122` G-buffer, but as a *phase* cost, not a size cost.

Cause of what is left — three separate things; the first is this case's, the other two are not:

- **The ramp lag, sized.** 1.00 → 4.00 is 10 steps of 15%: ~10 s when frames are 33 ms and ~32 s when frames are 100 ms, because the step counts *presents*.
  The `high` level's gate is a 30-present p90 window, so a 12.6 s fight gets 3-4 decisions. Symmetrically the controller **decays** k to 1.00 whenever the scene
  is cheap (GPU p90 8.3 ms at 114.3 s; 9.2 ms at 263-272.6 s), so k sits at its lowest exactly when a fight starts. And both loops are slow: the engine itself
  held 1360x768 for **132 frames at ≥ 90 ms** here and for 60 frames at 102-109 ms in step ①'s run — it needs more than 6.5 s of terrible frames before its
  ladder moves. Neither end can catch a 12.6 s fight.
- **The budget is 60 fps wide while the frames are held at 30.** `hle_nvn.c:2054` — `int fps = dm_pacing_ceiling() == 30 ? 30 : nvn_game_fps();` — reads
  `DM_FPS_CEILING` (unset here: `pacing: … ceiling 0`, `:57`), not the pin that actually holds the frames (`pacing: … pin 30`, frame time p50 33.3 ms all run;
  even ADPF is told `target 16.67 ms`, `:124`), so `nvn_game_fps()` returns 60 and the budget is 0.80 × 1000/60 = **13.3 ms**, 40% of the real frame. That is why
  the ladder is pushed down in scenes with ~20 ms of headroom (254.631 s: 1024x576, GPU busy 13.34 ms of a 33.3 ms frame) — and it is also the only reason the
  steering engaged at all in the walk (GPU p90 15.6 ms > 13.3 at 127.4 s). **Do not "fix" this on its own**: at a 26.7 ms budget the walk (GPU 12-15 ms) would
  leave k at 1.00, the fight would open at 1360x768, and the steering would never engage at all. It only makes sense together with the fast path below.
- **Two stall frames, a different mechanism, not the ladder.** 156.12 s frame 4244: **169.69 ms** GPU of which **12.94 ms in the passes and 156.76 outside them**,
  whole frame 187.7 ms, **submit+present 163.2 ms**; 166.61 s frame 4557: 43.56 ms GPU, 8.59 in the passes, 34.97 outside, submit+present 42.3 ms. The GPU is
  idle between passes while the CPU sits in the present path; burst frames show 0.15-0.3 ms outside the passes, so this is neither the encounter nor the
  resolution. They are 2 of only 4 such frames in the whole run (the other two are warm-up: 31.2 s and 35.9 s). Hint, not a cause: both fall 0.7 s and 1.7 s
  after a `pipeline built in the background` line (155.382 s, 164.937 s) and the pipeline cache is 16,236,341 bytes at start (`:90`) — but the three builds at
  222.0 s produced no stall. A probe for a later case, not a fix now.

Proposed fix — **P1 is a two-line edit for the player, P2 needs approval and a rebuild**:

- **P1 (keep it, permanent).** Add `DM_DYN_SCALE=high` as the last line of `ports/Bayonetta3-data/env.txt` and delete `DM_VK_PASS_TIMES=1` and
  `DM_NVN_VIEWPORT_CALLER=1360x768` in the same edit — both are measurement-only, and `settings.tsv:312` warns that `DM_VK_PASS_TIMES` "disturbs Adreno's
  binning: compare runs only". Remove the `env DM_DYN_SCALE=high` line from `/data/user/0/com.nx.android/files/ctl-01004A4010FEA000.txt`; it currently holds that
  line **twice** (harmless — the same value twice — but once `env.txt` carries the row, the ctl line only hides whether the row is read at launch). Keep
  `env DM_DYN_SCALE=` in the ctl file instead, as the live off-switch.
  **Picture cost, which is the player's call, not a number**: the steering is a *pressure*, not a cap. Calm scenes are untouched — 1440x816 at
  46.4/66.4/86.4/106.4/126.4 s before the ramp, 1600x896 at 26.3 s, and 1440x816 again from 274.6 s on once k decayed. While k is high a **heavy fight renders
  at 1024x576-1280x720 instead of 1360x768** (0.71-0.89x linear, 0.51-0.79x area), and a **moderate scene can sit at 1024x576 where it would have been
  1440x816** (254.6 s). The engine keeps its own floor and still takes 1360x768 for a light-moderate scene even at k = 4.00 (214.6 s, 156 draws), so it is never
  a hard downscale. The task's "top rung now 1024x576/1440x816 instead of 1360x768" holds for heavy scenes only.
- **P2 (code, needs the player's approval — nothing changed).** One function, `nxnative/dm/gfx/nvn/hle_nvn.c` `engine_dyn_tick()` (`:2044-2060`), two parts:
  (a) **budget from the rate the frames are actually held at** — take `dm_pacing_pin()` (and the frame step's `g_fs_k` when `fstep_on()`, as `dyn_scale_tick()`
  already guards at `:2016`) before falling back to `nvn_game_fps()`, so `high`'s 80% means 26.7 ms here instead of 13.3 ms; (b) **a spike fast path** — keep the
  last window's p90 and, when a frame's GPU time is over 2x that p90 *and* over the budget on 2 of the last 3 frames, set k straight to kmax (one `gclk_set`,
  one log line) instead of waiting for 10 steps. Together: no more needless downscale in scenes with headroom (the 254.6 s case), and the fight's opening is
  answered in 1-2 presents instead of 13 s. Expected against this run: the burst shortens from ~13 s to the engine's own ~6.5 s, i.e. frames ≥ 90 ms go from 90
  to roughly 30-40 — it does **not** remove the burst, because the cost arrives before any feedback loop can see it. Risk to bound: a one-off hitch (scene change,
  load) would fire the fast path and drop the ladder for ~10 s — hence 2 of 3 frames, not one. Effort: ~10-15 lines in one function, one rebuild, one run of about
  ten minutes (the walk, then the same fight). Verification: the first burst frame is followed within 2 presents by a `GPU clock factor x → 4.00` line; frames
  ≥ 90 ms in the burst fall from 90 to ≤ 40; a calm stretch reads 1440x816 while k is at 1.00 (no more 1024x576 at GPU 13 ms).
- **P3 (called off, on this run's own evidence): the `medium` A/B is not worth the player's time any more.** This run already measured the operating point medium
  would sit at — `medium` caps k at 2.04 (budget 85%), and at k = **2.01** the ladder was still 1360x768 with frames of **70.6-70.9 ms**
  (139.244-139.4 s). Medium gives back most of the fps for a picture closer to the old one; it only answers a taste question (is `high`'s 1024x576 fight too
  soft?), and it will not touch the burst.
- **Rollback.** `env.txt`: delete the `DM_DYN_SCALE=high` line — unset is off, and `hle_nvn.c:2043` puts k back to 1.00 at the next 30th present; re-add
  `DM_VK_PASS_TIMES=1` / `DM_NVN_VIEWPORT_CALLER=1360x768` if a per-pass run is wanted again. Live: `env DM_DYN_SCALE=` in the ctl file turns it off without a
  relaunch; `env DM_DYN_SCALE=medium` (or a number, `settings.tsv:27`) changes level live. P2, if approved, is one function in one file and reverts by restoring
  the two lines it replaces (`:2054` and the `nk` computation at `:2056-2058`).

What is still open, in the order I would take it: (1) the **per-pixel price** the encounter raises (1.88 → 37.97 ns/px on the same G-buffer pass in step ①; the
same fight class here pays 9.65-23.6 ns/px) — it decides whether a fight costs 25 or 107 ms, and it is the only lever that removes the burst rather than
softening it; (2) the two **stall frames** (a 163 ms present-path stall with the GPU idle); (3) P2, if the player wants the burst shortened while (1) is open.

Evidence:
- `ports/Bayonetta3-data/log.txt` (this run): ctl apply `:433`, steering on `:434`, k lines `:470-1190`, burst frames 3625-3756 (`:532-756`), the 1360x768 caller
  lines at 127.212-127.213 s (`:525-531`), `156.144`/`156.367` (frame 4244), `166.619`/`166.835` (frame 4557), per-pass windows `:363` (26.348 s, 1600x896),
  `:424` (66.352 s, 1440x816), `:762` (154.463 s), `:904` (174.634 s), `:981` (214.632 s), `:1095` (234.638 s, the four 480x270 quads), `:1159` (254.631 s,
  1024x576 at GPU 13.34), `:1194` (274.631 s, back to 1440x816); `:57` (`pacing: … ceiling 0 … pin 30`), `:90` (pipeline cache bytes), `:123` (`adaptive frame
  rate pinned`); display resyncs 5 → 134 between 126.387 s and 154.514 s (129 of them in the burst window, only 2 in the next 300 s).
- Window table (`[nvn] timing`, GPU p50/p95/max, frame time p50 in brackets): 126.4 s 10.74/11.27/12.18 (34.62) → 144.5 s **19.03/107.60/111.41** (35.26) →
  154.5 s 15.76/19.99/26.53 (33.32) → 164.6 s 15.17/33.79/169.69 (33.47) → 174.6 s 14.35/17.88/43.56 (33.36) → 184.6-224.6 s p95 ≤ 21.42 → 234.6 s
  18.59/28.34/29.83 (33.32) → p90 ≤ 26.44 after 244.6 s; GPU p50 8.5-10.5 in the traffic at the end.
- Code read (read-only, nothing changed): `hle_nvn.c:1977-2085` (`dyn_scale_level` :26/27, the `fstep_on()` guard at :2016, `engine_dyn_tick` :2044-2060, the
  budget basis at :2054), `dm_pacing.c:22` (`dm_pacing_ceiling` reads `DM_FPS_CEILING`, default `DM_GAME_FPS_CEILING`), `dm_pacing.c:42` (`dm_pacing_pin`),
  `perf_android.c:271` (the adaptive frame rate obeys the pin).
- Knowledge base: `kb_search.py --local "dynamic resolution"` returns only this game's own two open entries; `kb_search.py "dynamic resolution ramp spike"`
  finds nothing in the 387-PR distillation. No other case on this phone to start from.

Player headline: 第二步有效：缩放压力一旦生效，打斗就稳在 30 fps；但它是慢慢爬上去的，第一场架它来不及救

Player cause: 这次热改确实生效了（日志里 29 条 GPU clock factor，从 1.00 一路爬到 4.00，引擎真的被带着走）。生效之后的效果是实的：k 稳在 4.00 以后，229-236 秒那场架 67 帧全在 25.03-29.83 ms 之间、平均 27.01 ms，帧时间 33.3 ms = 30 fps，一秒掉帧都没有；154 秒到 224 秒每一段也都是 30 fps、GPU 95 分位 16-21 ms。但 127-140 秒那场架是在 k 还等于 1.00 的时候开打的：控制器在 114 秒把 k 退回 1.00（走路时 GPU 只有 8.3 ms，它以为不需要压），而 k 每 30 帧才涨 15%，一帧 100 ms 的时候 30 帧就是 3.2 秒，所以 1.00 → 2.01 花了 13 秒，比那场架的贵阶段（127.2-139.8 秒）还长。结果那 132 帧里 90 帧 ≥ 90 ms、平均 92.4、最差 111.4 ms（约 10 fps），和第一步测到的 107 ms 一模一样。而且那场架是自己结束的：尺寸一直卡在 1360x768 没动，是每像素价格掉了（7.95 → 3.60 ns/px），不是 k 救了它。另外两点修正：第一步说“有 36.5 ms 固定尺寸的底”是错的——同样那几个 pass 后来只要 1.35-2.23 ms 和 0.93 ms，所以它们也是那场架的价格，不是地板；落地值 25-30 ms 也比原来估的 54 ms 好。

Player fix: 结论：把 DM_DYN_SCALE=high 长期留在 env.txt（同时删掉 DM_VK_PASS_TIMES=1 和 DM_NVN_VIEWPORT_CALLER=1360x768 两行测量开关），ctl 里那行改成 `env DM_DYN_SCALE=` 当关断用。画质上要说清楚：它是“压力”不是硬上限——平时（k 退回 1.00 时）还是 1440x816，和以前一样；k 高的时候重打的架会在 1024x576-1280x720 而不是 1360x768（线性 0.71-0.89 倍），中等场景也可能停在 1024x576（本来能 1440x816）。这一步能不能接受，玩家看画面决定。medium 那个 A/B 不用再跑了：这次日志里 k=2.01 那个点已经给出答案——还是 1360x768、70.6 ms（约 14 fps），等于把 fps 还回去大半。真正剩下的是“第一场架”和“每像素价格”：我另外提了一个改代码的方案（还在等确认，一个函数里两处改动：预算按实际 30 fps 算，另加一个“尖峰快通道”——单帧 GPU 时间超过窗口 p90 两倍就把 k 直接拉到 4.00），能把那 13 秒缩到引擎自己的约 6.5 秒（≥90 ms 的帧从 90 帧降到大约 30-40 帧），但**不能消除**它；要根治得走第三步——查那场架为什么每像素贵 10-20 倍。回滚：env.txt 删掉 DM_DYN_SCALE 那行（不设就是关，30 帧内 k 自动回 1.00），ctl 里写 `env DM_DYN_SCALE=` 也能热关。

### 2026-11-24 08:00 GPU driver switched to Turnip PurpleVK T28: at the same scene and the same geometry it is 3.0-4.8x slower on the four scene passes and 1.6-3.8x faster on the fixed-cost ones (status: pending approval)

Symptom: at 08:00 the player switched the GPU driver from `710_720_722_v4.6-sw` (vauzi, `libvulkan_freedreno.so`, Mesa 27.0.0 / Vulkan 1.4.367, driver
version `0x6863063`) to `Turnip_Adreno_Driver_T28-toasted_Mr_Purple_666_` (`vulkan.purple.so`, Mesa 26.2.0-T28-toasted / Vulkan 1.4.348, driver `0x6801063`),
both from `drivers/<name>/meta.json`. The 08:11-08:13 run was, in the player's words, far worse. Logs: `log.txt` (718 lines, Turnip) against `log.prev.txt`
(2,892 lines, old driver with `DM_DYN_SCALE=high` applied live at 67.824 s).

First, what the new driver is *not* doing wrong. It boots and every feature the port needs answers yes (timeline semaphores, BC, ASTC, geometry shaders,
nullDescriptor, custom border colours, depth clip control, transform feedback); subgroups 128 on both drivers; the old driver's pipeline cache is correctly
rejected (`ignored incompatible or corrupt pipeline cache`, `:89`) and rebuilt by asset prewarm — 1231 recorded pipelines on 3 threads in 15 s (`:120-353`);
during the fight there are **0 new pipelines, 0 background compiles, 0 texture uploads** (`:583-591`); the two `[RED]` lines are the same two the old driver
prints (`:135`, `:382`); no device loss, no crash, no validation errors. So this is pure throughput, and the question is only where the throughput goes.

**The comparison is made at one scene and one geometry.** Both runs hit the same scene transition: 15 `[nvn] viewport 1360x768 from libdmplay.so+0x11e664`
calls within one millisecond (old `log.prev.txt:525-531` at 127.212 s, new `log.txt:498-500` at 77.036 s), and the fight's first spike lands 0.25 s later in
both. On that first frame the pass list is the same, index for index, and the draw counts agree within 2-3%:

| pass | old driver (frame 3625, `log.prev.txt:532`) | PurpleVK (frame 3530, `log.txt:514`) | ratio | draws old/new |
|---|---|---|---|---|
| G-buffer `1360x768 fmt 122` | 10.08 ms | 47.93 ms | **4.76x** | 222 / 217 |
| depth `1360x768 fmt 0` | 8.74 ms | 33.66 ms | **3.85x** | 215 / 210 |
| `480x270 fmt 37` | 5.95 ms | 17.77 ms | **2.99x** | 2 / 3 |
| `1600x1600 fmt 0` | 4.45 ms | 15.14 ms | **3.40x** | 92 / 66 |
| resolve `1360x768 fmt 122`, 1 draw | 1.63 ms | 1.00 ms | **0.61x** | 1 / 1 |
| UI `1600x900 fmt 37` | 1.11 ms | 0.29 ms | **0.26x** | 154 / 154 |
| whole frame GPU | 35.82 ms | 118.34 ms | **3.30x** | — |

Every pass with real fragment work is 3.0-4.8x slower; the two passes whose cost is fixed — a one-draw fullscreen resolve and the 154-draw UI composite,
both at identical size and identical draw count — are 1.6x and 3.8x *faster*. The seconds opinion matches: at the two fights' peaks (`log.prev.txt:627` frame
3682 → 103.46 ms, `log.txt:571` frame 3561 → 221.37 ms = 2.14x) the same four passes go 39.30 → 86.66, 28.40 → 67.57, 20.70 → 35.09, 10.24 → 29.03, but that
pair is taken at different fight moments and carries 232/225/3/78 draws on the old side against 185/178/3/66 on the new, so it is the less clean of the two
and is quoted only as a check. The walk reverses in the new driver's favour: old pinned 30 fps, GPU p50 11.9-12.2 ms, 11.9-13.6 ms in passes (`:421`, `:479`,
`:424`); new at 60 fps, GPU p50 8.3-8.4 ms, 6.74 ms in passes at 68.118 s with the same 1440x816 G-buffer pass at 0.18 ms / 288 draws against 1.97 ms / 331
at 66.352 s.

**Three settings also moved, and they carry no part of the per-pass numbers.** (1) `pacing: … pin 0` at launch (`:57`) and `[perf] adaptive frame rate
pinned` at 41.054 s (`:424`) with `60 fps … step-downs held back 392` afterwards (`:445`, `:466`, `:488`) — i.e. `DM_FPS_PIN=60` from 41 s, where every earlier
run had `pin 30` from launch (`log.prev.txt:57`, `:123`). At 60 fps a 220 ms burst drops about 13 frames, at 30 fps about 6, so this doubles the felt damage
without touching a pass. (2) `DM_DYN_SCALE` is **absent from the whole run** — no `DM_CTL` line, no `engine dynamic resolution steering on` line — so the
steering that the 07:45 entry recommends permanently was off, and the fight's resolution stayed at the caller-nailed 1360x768 for all 132 frames whereas the
baseline had `high` from 67.824 s. (3) `[perf] DM_GPU_TURBO=1: the GPU at its highest clock` at 40.044 s (`:421`), against `GPU turbo off` in the baseline's
pacing line — which is what excludes clocks and thermal as an explanation of the 3-4.8x. The per-pass comparison survives all three: `DM_FPS_PIN` changes how
many frames are presented per second and how many are dropped, not what a pass costs (frame 3530 spends 0.11 ms and frame 3625 0.40 ms outside the passes, so
submit+present is not where the time is), and `DM_DYN_SCALE` steers the engine's own scale, with the render-target sizes identical in both runs.

**The four candidate answers, decided on the evidence:** (i) *the driver is genuinely slower* — **yes, but in a specific shape**: 3.0-4.8x on the four
fragment-bound scene passes at matched geometry, 1.6-3.8x *faster* on the fixed-cost passes and cheaper through the whole walk. "5-10x slower" is wrong; "3-5x
slower exactly where this port already loses its frames" is right. (ii) *a known quirk the host mis-handles* — **no**: the quirk set is byte-identical on both
drivers (`lrz_touch on, gs_split on`, `log.prev.txt:86` and `log.txt:85`) and `gfx_vk_quirks.c` / `.h` are byte-identical to upstream, so no quirk changed and
none differs from upstream; there is also no new RED, validation or device-loss line. (iii) *something the fork lacks that upstream has* — **no**: see Upstream
search below. (iv) *the numbers are not comparable* — **true for the frame-rate figures, false for the per-pass ones**, for the reasons in the previous
paragraph.

**Proposed fix — none of it needs a rebuild, and every item is reversible in one step:**

1. **Switch the driver back to `710_720_722_v4.6-sw`** (one tap in the App's driver list). It is 3.0-4.8x faster in exactly the four passes this title's
   fight spends its time in, and the fight is the only place the port misses frames. Rollback: switch to PurpleVK the same way — the driver choice is a
   setting, no env row, no data pack and no code follow it.
2. **If one more data point is wanted before deciding**, `Turnip_Gen8_V39` is already installed (`libvulkan_freedreno.so`, Mesa 26.99.99 / Vulkan 1.4.367,
   StevenMXZ) — the same Mesa generation as the winner, and the driver that a field report on this exact GPU credits with a heavy scene going from 20-21 to
   ~30 fps (shirai91/nx2android #305, comment of 2026-11-23). One tap, same rollback.
3. **Restore the 30 fps pin the baseline ran with**: one row `DM_FPS_PIN=30` in `ports/Bayonetta3-data/env.txt` (`settings.tsv:37`, scope `profile`, `live`).
   It does not change per-pass cost; it halves how many frames a burst drops. Live form through the ctl file: `env DM_FPS_PIN=30` — `game_mode_sync` re-reads it
   every 30 frames (`perf_android.c:265-274`). Rollback: delete the row, or live `env DM_FPS_PIN=0` (`dm_pacing_pin` answers 0 → "free again"). Note that the
   60 fps pin at 41.054 s in this run came from **neither** `env.txt` nor the ctl file — both are clean of `DM_FPS_PIN` — so it came from the App's per-game
   frame-rate setting (its `lib.configs` has `"fps60":false` for this title today); check the game page before trusting the next run's pacing line.
4. **Keep `DM_DYN_SCALE=high` in `env.txt`** as the 07:45 entry decided — it was missing for the whole 08:11 run, which is why the fight had no steering at all.
5. **For a clean run, drop the two measurement rows**: `DM_VK_PASS_TIMES=1` (the `GPU spike` / `longframe` lines) and `DM_NVN_VIEWPORT_CALLER=1360x768` (it
   nails the render at 1360x768, so the engine's ladder cannot fall back on its own).
6. **P2 from the 07:45 entry stays separate and still pending.** It is worth more now: with the old driver back the burst is 100 ms over ~13 s, and P2 is what
   shortens the steering's ramp. Nothing in this entry touches it.

What is *not* answered: **why** a fragment-bound pass costs 3-4.8x more on PurpleVK at identical geometry. Candidates a log cannot separate: UBWC / bandwidth
compression on the G-buffer formats, LRZ behaviour on the depth pass, and the shader/ISA quality of the older Mesa (26.2 against 27.0). The cheap probe that
decides between the depth path and the colour path is the tiling pair on PurpleVK — `DM_VK_X_DEPTH=1` and `DM_VK_X_COLOR=1` (`settings.tsv:366`, `:369`; both are
`debug` scope, so they are an agent run, not a profile row): if `DM_VK_X_DEPTH=1` alone takes most of the 33.66 ms depth pass away, the cost is the depth
path, and if it does not, it is the colour path. A GPU-side profiler would be needed to go further, and this phone's runs do not carry one.

Evidence:
- `ports/Bayonetta3-data/log.txt` (08:11 run, Turnip): `:57` `pin 0`, `:82-90` driver block (PurpleVK, quirks `lrz_touch on, gs_split on`, subgroups 128
  (64-128), `pipeline cache 0 bytes`), `:89` the old cache rejected, `:120-353` prewarm 1231 pipelines, `:421` `DM_GPU_TURBO=1`, `:424` `pinned`, `:498-500`
  the 77.036 s viewport marker, `:514` frame 3530, `:571` frame 3561, `:583-591` the six `longframe` lines (341-358 ms whole frame, 216-225 ms GPU,
  `new pipelines 0`), `:625` / `:707` on-screen windows (87 and 164 dropped of 300, p99 358.36 / 333.37 ms), `:697` `adaptive frame rate: 60 fps, frame work
  p50 23.6 / p90 189.6 / p95 209.2 ms; late on screen 33 of 64`.
- `ports/Bayonetta3-data/log.prev.txt` (07:59 run, old driver): `:57` `pin 30`, `:86` driver block (Mesa 27.0.0, same quirks, subgroups 128 (32-128),
  `quad all stages yes`, 16,236,341 cache bytes), `:123` `pinned`, `:433-434` `DM_CTL: env DM_DYN_SCALE=high` and steering on, `:525-531` the 127.212 s
  viewport marker, `:532` frame 3625, `:627` frame 3682, `:421` / `:479` / `:505` `adaptive frame rate: 30 fps`, GPU p50 11.0-12.2, late 0 of 64, `:106.354`-
  `:174.634` on-screen windows (297-300 dropped of 300, p99 41.67 ms — so the dropped counter is not comparable across pins either).
- `drivers/710_720_722_v4.6-sw/meta.json` (Mesa 27.0.0, Vulkan 1.4.367, "Turnip driver for Adreno 710/720/722"),
  `drivers/Turnip_Adreno_Driver_T28-toasted_Mr_Purple_666_/meta.json` (Mesa 26.2.0-T28-toasted, Vulkan 1.4.348, "mesa drivers repo, and Whitebelyash 8xx
  stuff"), `drivers/Turnip_Gen8_V39/meta.json` (Vulkan 1.4.367, "Turnip A8xx Android/Bionic") — the driver the player moved to is an **older Mesa** than
  the one they moved from.
- Code read (read-only, nothing changed): `host/dm_pacing.c:42` (`dm_pacing_pin` reads `DM_FPS_PIN`, accepts 60/40/30), `perf_android.c:265-274`
  (`game_mode_sync`, the pin re-read every 30 frames and `fps_pin()` at `:383` forcing `g_step`), `settings.tsv:37` / `:51` / `:366` / `:369`.
- Upstream: `tools/upstream_diff.py` (upstream main fetched 08:26, 79.8 MB) — `nxnative/dm/android`: 20 files only on the phone (framegen, lsfg, vka_shim,
  front_player), 1 only upstream, 14 different; `gfx_vk_quirks.c` / `.h` byte-identical (`cmp`); `perf_android.c` 448 against 439 lines with the
  `DM_FPS_PIN` decision at `:271-273` line-for-line the same. `porter/`: 3 files only on the phone, 0 only upstream, 11 different.
- Knowledge base: `kb_search.py --local "driver"` on this phone returns only Star Ocean The Second Story R (GPU device lost) — no driver-switch case here;
  `kb_search.py "turnip driver"`, `"geometry shader split"`, `"LRZ depth"` found no perf row for this shape.

Player headline: 换成 PurpleVK 确实更糟，但不是"慢 5-10 倍"：它在打斗最贵的那 4 个 pass 上慢 3.0-4.8 倍，在其余 pass 上反而快 1.6-3.8 倍

Player cause: 两次运行都被同一个换场景的点卡住了（127.212 秒和 77.036 秒，都是同一毫秒里连续 15 行 `viewport 1360x768`），而第一个打斗帧的绘制数几乎一样（222/215/2/92 对 217/210/3/66），所以可以一个一个 pass 对着比：G-buffer 1360x768 从 10.08 涨到 47.93 ms（4.76 倍）、深度 8.74→33.66（3.85 倍）、480x270 那三个 quad 5.95→17.77、1600x1600 阴影 4.45→15.14，整个帧 GPU 时间 35.82→118.34（3.30 倍）。反过来，成本固定的 pass 是新驱动快得多：只有一个绘制的 1360x768 resolve 1.63→1.00 ms（快 1.63 倍）、154 个绘制的 1600x900 UI 1.11→0.29（快 3.8 倍）。走路那一段也一样，老驱动锁 30 帧时 GPU 中位 11.9-12.2 ms，新驱动跑到 60 帧反而只有 8.3-8.4 ms。所以它弱在"片元/填充吞吐"，而这场架花的正好就是这个——这也是为什么感觉差了那么多：这个移植唯一的瓶颈就是打斗。另外有三件设置跟着一起变了，它们不影响每个 pass 的耗时，但放大了难受程度：帧率锁从 30 变成 0、41 秒被设成 60 帧；`DM_DYN_SCALE` 整场都没开（上次是 67.8 秒热开了 high）；GPU turbo 在 40 秒被打开——最后这条反过来证明不是降频或过热，因为显卡已经在最高频率上，还是慢 3-4.8 倍。顺带排除两件事：两个驱动的 quirk 完全一样（`lrz_touch on, gs_split on`），quirk 文件也和上游逐字节相同，所以不是 quirk 的锅；上游那边也没有这个分支缺的东西。

Player fix: 建议直接把驱动换回 `710_720_722_v4.6-sw`（在 App 的驱动列表里点一下，不用重新构建也不用改环境）——它在打斗最贵的那 4 个 pass 上快 3.0-4.8 倍，而打斗就是这个移植唯一掉帧的地方；回滚就是再点回 PurpleVK，什么配置都不跟着变。想在决定前再要一个数据点的话，手机上已经装着 `Turnip_Gen8_V39`（Mesa 26.99.99，和赢的那个同一代 Mesa），上游 #305 里一条同款 Adreno 725 的留言说它把重场景从 20-21 fps 提到约 30 fps，也是一键切换、一键回滚。另外顺手补两行：`env.txt` 里加 `DM_FPS_PIN=30`（恢复 07:59 那次的 30 帧锁——它不改变每个 pass 的耗时，但一场 220 ms 的爆发在 60 帧下要掉约 13 帧、30 帧下只掉约 6 帧；删掉那行就回滚，ctl 里写 `env DM_FPS_PIN=0` 可以热关）；`DM_DYN_SCALE=high` 要留在 `env.txt`（这次它整场缺着，所以打斗时引擎自己的缩放压力一点没起）。还有一点要注意：41 秒那个 60 帧锁不是来自 `env.txt` 也不是 ctl（两个文件里都没有），多半是 App 游戏页里的帧率开关，下一跑之前先看一眼。改代码的那个方案（P2）照旧单独等着你确认，这次不动它。

## Upstream search

- 2026-11-24 07:40 searched GitHub through `tools/upstream_pr.py` for the new hypothesis (keywords: `engine dynamic resolution clock
  factor`, with `--game Bayonetta`, issues included): **GitHub answered and there is nothing to import.** The nearest hits are
  seedds/nxnative **#2290** (open, "internal resolution for every NVN game: render targets drawn at 1.5x or 2x on the host") and **#2277**
  (open, an unrelated Mac title whose GPU time triples after a scene change and stays up) — neither touches the engine-clock steering's
  ramp, its budget basis or its decay. The steering itself is fork code (`hle_nvn.c:1977-2085`), so P2 is a first-party change, not a port of
  anything upstream. The knowledge base is empty for `dynamic resolution ramp spike` as well.

- 2026-11-24 searched GitHub through `tools/upstream_pr.py` (shirai91/nx2android + seedds/nxnative) for
  `Oodle`, `PKZ`, `Bayonetta`, `Kraken`, `DM_OOZ`; GitHub answered (the phone's network reached it).
  - **`DM_OOZ`, seedds/nxnative #2614 (open)** — the closest match to the gap: "packing/split: FromSoftware's
    shaderbnd archives, Kraken shader bundles (DM_OOZ) and NVN2 shaders embedded in a code module". Kraken goes
    "through an external decoder named by `DM_OOZ` (github.com/powzix/ooz, GPL-3.0, kept out of the repository)";
    without it the reader reports what it needs and skips the file. It is the open PR's own answer to "Kraken with
    no host", and it is **not in this fork** (no `DM_OOZ` anywhere in the tree). Relevant as *plan B*, not as this
    fix: it is another decoder to vendor and build, while this fork already carries the game's own decoder and a
    host that runs on the phone.
  - **PKZ v1, shirai91/nx2android #319 (merged)** — Astral Chain's version `0x10000`; already in this fork
    (`shader_split.py:583` accepts 0x10000 and 0x20000), so nothing to port.
  - **#208 (merged)** — "stream and validate decoder results": the streaming read of a large decoder answer, in
    the fork. **#480, #473, #429** — Unreal/IoStore decode gates; not this path.
  - **seedds/nxnative #522 (closed)** — "Decode the Oodle entries of GFPAK archives (Pokémon Legends: Arceus)":
    the origin of the current device/batch decoder path (`device_oodle`, `DM_GFPAK_DECODED`); it shows the shape
    the PKZ case needs next to it, not a fix for PKZ.
  - **seedds/nxnative #2556 (open)** — "Bayonetta 3: render scale up to 4.0, texture filtering, shadows, …": a
    launcher-settings PR that assumes a *running* port; nothing about the PKZ decode gate.
  - **seedds/nxnative #2372/#2373, shirai91 #326** — Bayonetta-family shader/NVN work (uniform folding, special
    register 0x84, GPU code range); runtime-stage material for the case after this one.
- 2026-11-24 07:05 searched GitHub through `tools/upstream_pr.py` for the runtime symptom (keywords: `dynamic
  resolution frame rate drop`, `DM_DYN_SCALE engine dynamic resolution`, `Bayonetta`); GitHub answered.
  - **No PR matches this symptom.** The `DM_DYN_SCALE` steering (stub path and the engine-clock path this title takes)
    is **already in this fork** at `gfx/nvn/hle_nvn.c:1985-2056`, so this is not a missing fix — the switch is simply
    unset for this game. `#451` (Pokémon Violet, merged) is the PR that shaped the engine-clock path and is the nearest
    prior art; its profile ships `low`, and no profile in this fork carries the row at all.
  - **seedds/nxnative #2556 (open)** — "Bayonetta 3: render scale up to 4.0, texture filtering, shadows, …" — still the
    only Bayonetta 3 PR, still a launcher-settings PR for a running port; it does not touch the dynamic-resolution path.
  - `shirai91/nx2android #390` (SGSR output upscale, open) and `seedds/nxnative #1931` (`dm_gfx_scale` stub, open) act on
    the presented image or on a render-scale stub: this title has no stub, so neither reaches the engine's own ladder.
- 2026-11-24 07:20 no new network search: the 07:00 search already established that the lever this case uses
  (`DM_DYN_SCALE`'s engine-clock steering, `gfx/nvn/hle_nvn.c:1977-2075`) is in this fork, and the residual 36.5 ms
  is not a known upstream fix — the knowledge base (`kb_search.py --local "frame rate drop dynamic resolution"`, and
  the skill's index for `dynamic resolution`, per-pass GPU cost) has no case for it either. Nothing to import;
  a first-party follow-up case.
- Nothing upstream removes the Android porter's PKZ refusal: the fork's own `porter/pipeline.py:742` filter and
  `:787` guard are fork-local, and upstream's NSP script never had the filter (`build_ipa_from_nsp.py:1895`).
- 2026-11-24 08:26 searched shirai91/nx2android with `tools/upstream_pr.py --include-issues` (keywords: "turnip driver", "geometry shader split", "LRZ
  depth", "Adreno 725", "fill rate bandwidth render target", "PurpleVK") and read the bodies of the matches with `fetch.py`: **no PR or issue reports a
  per-driver fill/fragment regression, an Adreno 725 perf regression, a Turnip-vs-Turnip gap, or anything about `DM_FPS_PIN` / dynamic-resolution handles /
  NVN GPU clock timestamps on a driver switch**. What came back, and why none of it matches: #305 (open, help wanted) is the closest thing — **Adreno 725,
  heavy-scene performance gap**, but on the Qualcomm system driver, and its own answer (its 2026-11-23 comment) is "Mesa's Turnip Gen8 v39 took it from 20-21
  to ~30 fps, **not known why Turnip is that much faster**", which is a data point for `Turnip_Gen8_V39` in the plan and not a fix; #559 (feature, packaging
  the proprietary Adreno driver, one `.so` at a time); #136 (FF Resonance, 3D drops frames in battle, Adreno 740 — a game profile note, different GPU); #534
  (Xenoblade DE, Snapdragon 7 Gen 4, Turnip Gen8 V39 — same driver family, no perf root cause); #39 (TOTK load deadlock across 5 drivers); #490 (Pokémon Sword
  black screen); #425 (multi-game porting notes, Turnip mentioned in passing); #153 (Mario Kart World, indirect draws/dispatches — a correctness fix for
  another title); #2 (closed, Wonder on Adreno 730, correctness fixes). `"fill rate bandwidth render target"` found **nothing**. `upstream_diff.py` (upstream
  fetched 08:26) rules out the fork-lacks-it branch: on `nxnative/dm/android` the phone has 20 files upstream does not and 1 upstream file it replaced
  (`front_android.c` → `front_player.c`), `gfx_vk_quirks.c`/`.h` are byte-identical, and `perf_android.c`'s `DM_FPS_PIN` decision (`:271-273`) is line-for-line
  the same on both sides. **Verdict: no upstream fix to import; the driver choice is the fix, and it is the player's.**

## Timeline

- 2026-11-24 03:40 case opened; build log 9622f953 read (45 s, `extract v131072`, PKZ/Oodle RED guard), house
  shape copied from 0100C5601A2E2000, prior art checked (`kb_search.py --local Oodle` → OCTOPATH TRAVELER II,
  [fixed]; `port-failures` KB: only #319 for PKZ, no Oodle/PKZ gate row).
- 2026-11-24 03:43 root cause pinned to `porter/pipeline.py:742` + `:787-788`, and the real question named: the
  decoder is not missing, the *transport* is (batch job only; the split wants `DM_OODLE_SERVE` per entry).
  Upstream searched (DM_OOZ #2614 open = plan B). Writing the plan; no code touched.
- 2026-11-24 04:05 player confirmed the plan; fix phase. Gate 0 built the host and decoded one `shader.dat` entry
  byte-exact (44,184,304 B, `DAT\0`, SHA-256 written down) — the decoder path holds for this build, plan B not needed.
- 2026-11-24 04:20 steps 1-3 in (`pipeline.py`, `shader_split.py`, one `settings.tsv` row), `LD_LIBRARY_PATH` popped in
  the spawn. Verification: py_compile, registry scope/value, the synthetic skip test, and the real split — 6,424 shaders
  in 30 s, 0 RED lines, tables identical to the profile's. Refusal gone; no APK built (that is the player's run).
- 2026-11-24 07:00 runtime track opened on the player's report (frame collapse at an enemy spawn). Both run logs read:
  long frames are GPU-only (94 ms GPU, 3-4 ms submit+present) with 0 new pipelines and 0 uploads; cost per pixel is
  constant at 78-105 ns/px across a 1.45/1.82/2.39x size ladder, so the mechanism is the engine's own dynamic
  resolution and not enemy work. `hle_nvn.c:2039` / `:2068` / `:2564` named as the path, `DM_DYN_SCALE` found unset.
- 2026-11-24 07:05 upstream searched (network answered): no PR for this symptom, and the steering this case proposes to
  use is already in the fork. Plan written into Runtime problems — measure with `DM_VK_PASS_TIMES`, then cap the ladder
  with `DM_DYN_SCALE` — waiting for the player. No code touched.
- 2026-11-24 07:18 step ①'s run read (729 lines, held at 108.076 s): 134 `GPU spike` frames + 6 `passes by GPU time` windows.
  Verdict **branch (a)** — the engine's own `nvnCommandBufferSetViewports(1360x768)` (13 lines from `libdmplay.so`) is the
  trigger, the two scene passes at 1360x768 are 69.4 of 107.2 ms, no new pass class, 0 new pipelines / 0 uploads. Correction
  recorded: 3.2x of the burst is a per-pixel price the encounter raises (1.88 → 37.97 ns/px), and 36.5 ms of fixed-size passes
  do not shrink with the ladder. `kb_search.py --local` and the skill's index: nothing on this phone, nothing in the distilled
  cases for `dynamic resolution` / per-pass cost — no prior case to start from.
- 2026-11-24 07:20 wrote the result into Runtime problems and into Current state. No code, no engine file, no `env.txt` touch
  (the main session owns that file this round). Next: the player's live A/B `env DM_DYN_SCALE=high` / `medium` through the ctl
  file, then the row in `env.txt` plus the two measurement lines removed.
- 2026-11-24 07:45 step ②'s run read (`ports/Bayonetta3-data/log.txt`, live `env DM_DYN_SCALE=high` at 67.824 s). Steering engaged
  (`:434`) and walked k 1.00 → 4.00; settled, no fight frame above 29.83 ms (229.3-236.5 s, 67 frames, mean 27.01, 30 fps, 0 late). The fight
  at 127.2 s opened at k = 1.00 (the controller had decayed k at 114.3 s) and ran 132 frames, 90 ≥ 90 ms, mean 92.37, peak 111.41 — the ramp
  (+15% per 30 presents, 3.2 s per step at 100 ms) is longer than the fight, and the engine's own ladder held 1360x768 for all of it. The
  156.12 s 169.69 ms frame and the 166.61 s 43.56 ms one are present-path stalls (156.76 / 34.97 ms outside the passes), not the ladder. Step
  ①'s 36.5 ms "fixed-size floor" is corrected (same passes 1.35-2.23 ms and 0.93 ms later in the run). Recommendation: keep `high` in
  `env.txt`, `medium` A/B called off, one code proposal (P2) waiting for the player's approval. No code, no engine file, no `env.txt` touch.
- 2026-11-24 08:00 the player switched the GPU driver (PurpleVK T28) and reported the run far worse.
- 2026-11-24 08:20 case worker opened the driver-switch question (`log.txt` 718 lines against `log.prev.txt` 2,892). Found the two runs share the same scene
  marker (15 `viewport 1360x768` lines, 127.212 s vs 77.036 s), matched the first fight frame's draw counts within 2-3%, and compared the passes one for one:
  3.0-4.8x slower on the four fragment-bound passes, 1.6-3.8x faster on the 1-draw resolve and the 154-draw UI pass, cheaper through the walk. Quirks are
  identical on both drivers and byte-identical to upstream, so (ii) is out; three settings moved alongside the driver (`pin 30`→0 then 60 at 41.054 s,
  `DM_DYN_SCALE` absent, `DM_GPU_TURBO=1` at 40.044 s) which explain the felt damage but not the per-pass numbers.
- 2026-11-24 08:26 upstream searched (network answered): no PR or issue matches — the closest is #305 (Adreno 725 heavy-scene gap, system driver, cause
  unknown, its comment favours Turnip Gen8 V39). `upstream_diff.py`: the fork is 20 files ahead on the Android layer and behind in nothing on this path.
- 2026-11-24 08:30 wrote the plan into Runtime problems and Current state: switch the driver back (one tap), optionally try `Turnip_Gen8_V39`, restore
  `DM_FPS_PIN=30`, keep `DM_DYN_SCALE=high`, drop the two measurement rows. No code, no engine file, no `env.txt`, no ctl touch (the player owns those this round).

## Fix 2026-11-24 (build track)

Confirms the plan's entry above. The player confirmed it; nothing about the diagnosis changed while fixing it.

**Gate 0 — passed** (no code change, one PKZ entry, the exact commands):

```
# the host as the pipeline's own oodle_host() builds it
python3 nxnative/dm/android/build.py --game 01004A4010FEA000 --ndk <NDK> --out work/…/android/host --exe --release \
        --jobs 7                       → log work/…/logs/gate0_host_build.log: "compiled 204 sources, 0 failed",
                                         exit 0, linked 2,702,848-byte dmhost
# one entry of root_000.pkz (shader.dat, 5,294,135 B stored → 44,184,304 B raw), sliced with shader_split.pkz_entries
# request file: <QQ = csz, usz then the stored bytes → req.bin 5,294,151 B
DM_OODLE_SERVE=1 ./android/host/dmhost android/patched_v131072 < req.bin > ans.bin
```

- stderr: `DM_OODLE_SERVE: OodleLZDecoder_DecodeSome at main+0x12ff2f0` and `DM_OODLE_SERVE: 1 requests, 0 failed`, exit 0.
- `ans.bin` 44,184,312 B = 8-byte answer length 44,184,304 = exactly the entry's stored raw length; first bytes `DAT\0`.
- The answer's DAT table parses: 5,588 members, stage magics `PSO 561 / VSO 32 / CSO 7` in the first 600, 5,588 stage
  magics in all — genuine shader objects, so `lzd_find`'s address rule holds for this build.
- **Regression hash (SHA-256 of the decoded bytes): `439b04b2ad68980ff28b02a2b79ffc565caf7550af7af6912d735216bca82266`.**
- The `LD_LIBRARY_PATH` both the host build and the split's spawn need is
  `<rootfs>/usr/lib/aarch64-linux-gnu:<repo>/toolchain/lib` for the build side (`glslc` needs `libshaderc.so.1`, the guest
  `libm.so.6` must stay reachable for the tree's own python); the spawned bionic host gets it **popped**.
- Helper kept: `gate0/rewrite_and_serve.py` (rewrite + one entry through the host), `gate0/pkz_skip_test.py` (step 3's
  synthetic check), `gate0/split_with_serve.py` (the real split through `check_graphics` + `oodle_serve`, no keys needed).

**The change** (3 files, 58 changed lines; originals in `orig/`, changed files in `files/`, lists in `fix.md`):

- `porter/pipeline.py:731-781` — the filter at `:742` no longer tests for `GFPAK`/`Trinity`: any Oodle source sets
  `oodle_why`, and a PKZ source additionally sets `oodle_serve_why` (the description names `PKZ`). With a PKZ source and
  no local device the guard stays, with its own text (`the split decodes them one entry at a time through the game's own
  decoder, so port it with the phone app`), because a desktop porter drives adb and cannot carry this pipe; with
  `DM_SPLIT_OODLE=0` the guard and the adb demand are both skipped (nothing decodes, nothing needs a device). `oodle_run`
  then picks `oodle_serve` for a PKZ source, `device_oodle` (batch job) for GFPAK/Trinity as before, `None` for neither.
- `porter/pipeline.py:978-996` — new `env_setting(key)` and `oodle_serve()`: builds the host once through `oodle_host()`,
  `chmod 0o755`, returns `{'DM_OODLE_HOST': <dmhost>, 'DM_OODLE_MODULES': <patched>}`; `self.oodle_local = True`.
  `env_setting` reads the interpreter's env first and the profile's `android.tsv` second, so the one-row switch
  `DM_SPLIT_OODLE=0` works from both sides.
- `nxnative/dm/settings.tsv:232` — the row `DM_SPLIT_OODLE  bool  1  profile` (0 = count and skip the PKZ entries).
- `nxnative/dm/gfx/tools/shader_split.py:1142-1157` — `oodle()` pops `LD_LIBRARY_PATH` from the spawned host's env (the
  host is bionic, the inherited path is the guest's glibc) and its docstring names the PKZ source.
- `nxnative/dm/gfx/tools/shader_split.py:601-614` — `pkz_shaders` skips and counts an `OodleKraken` entry when no
  `DM_OODLE_HOST` is set, with one RED line and the count at the end, in `gfpak_members`' wording, instead of
  `red()`-exiting; the length check against `usz` stays. The file header's PKZ line no longer says "in the Mac host".

Nothing else moved: the GFPAK/Trinity batch path (`device_oodle`, `oodle_job`, `DM_GFPAK_DECODED`), `hle_oodle.c`, the
rewriter and the provisional profile are untouched.

**Verification** (all offline except the split, which runs on this phone because the porter is the device here):

- `python3 -m py_compile porter/pipeline.py nxnative/dm/gfx/tools/shader_split.py` → ok.
- `settings_registry.check_env(['DM_SPLIT_OODLE=0'], ('profile','porter'))` → `[]`; `=x` → `want 0 or 1 (bool)`; scope
  `('debug',)` → `a profile setting; debug may not set it`. The App's `datapack.build` gate accepts the row.
- `gate0/pkz_skip_test.py` (hand-built 2-entry `pkzl`, run as plain python3): without `DM_OODLE_HOST` the Oodle entry is
  skipped and counted and the stored one still scanned; with a stub `oodle` both are scanned; a decoded length the entry
  does not declare still stops the split (`15 bytes decoded, the entry says 16`). No `tests/` folder exists in this
  checkout, so it stays a standalone script.
- `gate0/split_with_serve.py` — the real run: `check_graphics()` passes, `oodle_why` = the 52 PKZ archives,
  `oodle_run = oodle_serve`, `oodle_where = here`; the host is built through the pipeline's own path (log:
  `compiled 204 sources, 0 failed`); the split ends `✓ shader split (0:30): 6,424 shaders`, `shader_split.log` has **0**
  `[RED]` lines, the package is 8 blobs / 45 MB, and the table comparison against the profile's own tables passed with no
  `BuildError` (the split's `shader_map.tsv` carries 6,424 `.bin` rows, the profile's also 6,424) — the decode
  reproduces the shaders the profile was built from, entry for entry.
- The switch, three ways: on this phone the default gives `oodle_run: oodle_serve` / `where: here`; `DM_SPLIT_OODLE=0`
  gives `oodle_run: None` while `oodle_serve_why` stays set (the diagnostic run, one env row); and with `on_android()`
  forced false (a desktop with no adb) the default refuses while `DM_SPLIT_OODLE=0` passes — the guard cannot fire on a
  run that decodes nothing.
- No stray decoder process is left behind: the hosts are spawned per worker and exit on stdin EOF (`/proc` checked after
  the run). 6,424 shaders in 30 s also settles the plan's time risk — the split is not the long step.

**Rollback:** restore `orig/porter/pipeline.py`, `orig/nxnative/dm/gfx/tools/shader_split.py` and
`orig/nxnative/dm/settings.tsv` over the tree (no other file took part). The work folder keeps its `shader/pkg`,
`patched_131072` and host build; the shader package is keyed on the tools, so a split after a rollback reruns by itself.
`DM_SPLIT_OODLE=0` is the runtime kill switch while the fix is in.

**Remaining risk:** (1) `lzd_find` is heuristic and holds for this 1.2.0 build only — the recorded SHA-256 is the
regression probe, and a decoder that is not found dies loudly with its own message; (2) the second risk is downstream,
not here: this only delivers the shaders, and the title's runtime side (GPU code range, `hle_nvn.c`, the provisional
profile its own note calls for) is a case of its own; (3) 8,024 shader objects are mentioned in `pg_shader`'s docstring
while 6,424 come out — the rest are plausibly stage variants the reader folds, but nobody has compared them against the
archives by hand; (4) memory: one host per split worker with `main` mapped, fine at 7 workers, and the serve path writes
no decoded copy at all.

Player headline: 已修好一半：工具不再拒绝这个游戏，8 个 PKZ 包里的 6,424 个着色器已经能解出来了

Player cause: 之前那行"只认 GFPAK/Trinity"的判断已经去掉，PKZ 现在走游戏自带解码器的逐条目通道；扫描端没有解码器时也不再直接退出，而是跳过并计数。游戏自带的流式解码器在这个 1.2.0 版本里能找到，解出来的长度和开头都正确。

Player fix: 不用你做额外的事，直接在构建页再跑一次就行（第二阶段"提取"之后的"着色器拆分"）。这次要看的是：日志里不再出现 `needs a step that boots the game`；着色器拆分那行是 `6,424 shaders` 而不是 0；`shader_split.log` 里没有 `[RED]` 开头的行。拆分本身约 30 秒，后面会继续跑到 Vulkan 着色器、宿主和数据包——那才是这次真正要看的下一段。如果它又在别处停下，把日志留着，下一个 case 就在那里。想先只跑一遍"跳过解码"的诊断，也可以在 android.tsv 或环境里加 `DM_SPLIT_OODLE=0`。

## Red lines

- Never delete or overwrite the player's data packs or game profiles.
- Game files and keys never go into the case file.
- No code changes without the player's confirmation: the diagnosis phase only writes the plan.
- If a case run for this game is already going, do not start another (say so to the main session).
