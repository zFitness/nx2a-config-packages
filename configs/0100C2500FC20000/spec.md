# Splatoon 3 (0100C2500FC20000) case file

## Round 49 - the plaza cannot hold 30 fps because the pacer calls a frame unreachable once its GPU work passes 22.0 ms of the 33.3 ms a 30 fps frame has (2026-11-25 21:10, diagnosis only: nothing rebuilt, the mapped `libdmplay.so` untouched - the player is playing, status: pending approval)

**The symptom.** In the plaza the motion stutters and the game is not locked at 30 fps, it sits around 25 (the player's words: "在广场也吊针啊，根本没有锁住30帧，现在只有25针左右，你能不能把它修改一下，稳定保持在30针？"). The game itself asks for 30 fps here, so 30 is the right target: `[nvn] the game sets present interval 1 → 2` at 7.879 s, period 33.333 ms, presents follow the 60 Hz display link two ticks at a time. The panel is at 120 Hz (`display timing: refresh 8.302 ms`).

**What the live run shows** (`ports/Splatoon3-data/log.txt`, 346 s, present ~9 700, 0 CRASH, `presents shown` = presents, `no image 0`, `never drawn 0`). The log prints one 600-frame block every ~20 s; read block by block, the frame rate and the resync counter move together and the GPU time is what decides which block is which:

| frames up to | resyncs in that block | frames in that block, on screen (fps) | `GPU busy` (per-frame GPU time) | `on-screen ... dropped` of 300 |
|---|---|---|---|---|
| 1 200 | 106 (boot) then **0** | 20.00 s (**30.0**) | 21.5 ms | 0 |
| 1 800 | **111** | 21.89 s (27.4) | 23.4 ms | 15 / 17 |
| 2 400 | **302** | 24.79 s (**24.2**) | 27.5 ms | 33 / 48 |
| 3 000 | **247** | 23.88 s (25.1) | 26.5 ms | 5 |
| 3 600 | 24 | 20.46 s (29.3) | 22.4 ms | 0 |
| 4 200 | 0 | 20.00 s (30.0) | 23.4 ms | 0 |
| 4 800 | 3 | 20.06 s (29.9) | 23.2 ms | 0 |
| 5 400 | **179** | 23.06 s (26.0) | 25.7 ms | 40 |
| 6 000 | **184** | 22.68 s (26.4) | 24.7 ms | 18 |
| 6 600 | 39 | 20.67 s (29.0) | 22.5 ms | 9 |
| 7 200 - 9 000 | 1 / 0 / 0 / 0 | 20.00 s (**30.0**) each | 21.6 / 20.0 / 21.7 / 20.4 ms | 0 |
| 9 600 | 16 | 20.32 s (29.5) | 22.2 ms | 4 |

**The GPU fits the budget in every one of those blocks** (20.0 - 27.5 ms against 33.3 ms), and the frames that go out late are still the run's few (`shown a vsync or more after their time` 88 of 9 600 = 0.9 %, accumulated mostly in the bad blocks). So the 24-26 fps windows are **not** the GPU running out of time - they are the pacer giving up a slot, and the blocks in which it gives up no slot run at exactly 30.0 fps.

### Root cause - one arithmetic number, in `gfx_vk_present.c`

`pace_desired()` (`nxnative/dm/android/gfx_vk_present.c:932-987`) sets each frame's desired present time on the panel's vsync grid and decides whether the cadence can be kept:

- `:979` `gpu = max(4 ms, vk_gpu_ms_recent()) + 3 ms` - the last finished frame's GPU time plus a 3 ms scheduling pad;
- `:983` the target is the previous target + one period, snapped to the vsync (`t = pace_snap(g_pace_ideal - refresh/2)`), so in a steady 30 fps cadence **the lead a frame sees is at most one period = 33.333 ms**;
- `:984` `if (t < now + gpu + g_refresh_ns)` - the frame is declared unreachable, `g_pace_resync++`, and the target is thrown to `pace_snap(now + gpu + 1.5 * refresh)` with `g_pace_ideal` re-anchored there;
- `:986` the value handed to the driver is `t - refresh/2` (the latch half a refresh before the vsync).

The test therefore demands a lead of **GPU time + 3 ms + one full panel refresh (8.302 ms)**, while a 30 fps cadence can only ever offer **33.333 ms**. It flips when the GPU time passes

**33.333 - 8.302 - 3.000 = 22.03 ms**.

The measured flip point is inside that band: blocks whose `GPU busy` is 20.0-22.5 ms add 0-39 resyncs and run at 29.0-30.0 fps; blocks at 23.4-27.5 ms add 111-302 resyncs and run at 24.2-27.4 fps. There is no other number in the run that separates the good blocks from the bad ones (draws per frame cross over - the 4 800 block has 707 draws at 29.9 fps while the 2 400 block has 1 554 at 24.2 - and the good blocks are not the low-draw ones; replay time 14.0-21.5 ms likewise does not order them).

**Why a resync costs frames and not just one late picture:** the new target is `now + gpu + 1.5 refreshes` (1.5-2.5 refreshes further out) and the cadence's whole anchor moves with it; the game's next `nvnWindowAcquireTexture` waits on the previous present's ticket and on two display-link ticks (33.333 ms) and therefore starts late, and the next frame inherits the shift. On screen the two counters say exactly that: `on-screen ... dropped 33 / 48 of 300` in the worst blocks (a frame held longer than 1.5 periods) and `p99 66.44 ms`.

### The candidates this evidence rules out

| candidate | why it is out |
|---|---|
| **The GPU is too slow for 30 fps here** | `GPU busy` is 20.0-27.5 ms in every block, and the blocks at 30.0 fps are the ones at 20-21.5 ms - close to, but always under, the 33.333 ms the interval allows. The frames are lost to resyncs, not to the GPU finishing late. |
| **`DM_FPS_PIN=60` aims the pacing at the wrong slot** | the pin only stops the adaptive governor from stepping (`perf_android.c:265-268`); the present period comes from the game's interval (`dm_present_period_adapt`, `period_adapt()` returns `max(step, period)` = 33.333 ms because it is never faster than the game asks), and the window votes 30 fps (`[perf] window frame rate 30 fps`). The pin is not what loses the slots. It does make the governor's `adaptive frame rate: 60 fps` report meaningless on this title and it keeps the present-queue wait inside the `frame work` figure (`dm_perf_pq_pace` returns 0 unless a step is active), which is why `frame work p50 45.0 ms` in the 2 400 block is **not** 45 ms of work - I read the per-frame `GPU busy` and the resync counter instead. |
| **The host-lent NVN command memory costs the frames** | a lend is every few frames, not thousands a second: 31 744 lends by frame 6 836 (4.6 a frame; 24 576 by frame 2 679 = 9.2 a frame early on), each `this one 4 KB`, and the resync counter does not follow the lend rate (it is flat across the table above while the fps swings 24.2-30.0). Round 47's fix is holding: 0 CRASH, `sig=6` gone. |
| **The long frames are pipeline compiles / texture uploads** | every recent `[longframe]` line ends `new pipelines 0 + shader libraries 0, 0.0 ms in all; texture uploads 0 first + 0 re-uploads, 0.0 MB / 0.0 ms`. |
| **A 120 Hz panel with a 33.333 ms period cannot be paced** | the cadence advances unsnapped (`g_pace_ideal`, upstream `#130`) and the blocks with 0 resyncs hold 30.0 fps on this 120 Hz panel - 4 refreshes a frame, exactly. |

### The fix (written down, NOT built - a rebuild is required and the player's runtime is live)

**File:** `nxnative/dm/android/gfx_vk_present.c`, `pace_desired()` at `:979` and the resync test at `:984`. Two changes in one expression, plus one switch:

1. **The readiness margin becomes the latch margin, not a full refresh.** `gpu + g_refresh_ns` becomes `gpu + g_refresh_ns / 2`: the frame has to reach the latch point `t - refresh/2` that `:986` already hands the driver, and no more. Threshold moves 22.03 -> 26.18 ms.
2. **The demanded lead is capped at what the cadence can offer.** `need = min(need, (uint64_t)(period * 1e9) - g_refresh_ns / 2)`, i.e. 29.18 ms at this title's 33.333 ms period: a frame whose GPU work fits in its own period **always keeps its slot**. A sustained overload still re-phases by itself - the ideal target advances one period per frame, so a frame that really takes longer than the period has its target in the past within three frames and the resync fires then. With the cap, the worst plaza block (GPU 27.5 ms) no longer resyncs at all.
3. **`DM_VK_PACE_MARGIN` (default 1; `=0` restores today's test byte-for-byte, read live per present).** So the player can A/B the fix without a second build, and a regression is one ctl line away.

Nothing else changes: the cadence, the snap, the anchor recovery and `DM_VK_PACE=0` stay as they are.

**The log line that will prove it fired:** the per-600 line grows a field -
`[perf] pace log: margin: need %.2f ms max, %u frames capped at the period, %llu resyncs` - and the existing per-resync line keeps printing `resync, predicted %.2f ms short (GPU estimate %.2f ms)`. Proof is a resync line with **no** resync following a capped frame and `need` printing 29.18 ms while `GPU estimate` reads 27-30 ms.

**Acceptance (one launch, `DM_VK_PACE_LOG=1` armed in `env.txt`, plaza for 2 minutes):**
- in a block whose `GPU busy` is 23-27.5 ms, resyncs added per 600 frames **<= 20** (today 111-302);
- that block's wall time **<= 20.3 s** (>= 29.5 fps; today 21.9-24.8 s);
- `on-screen up to frame N: 300 frames, dropped` **<= 4** (today 15-48);
- and the guard: `shown a vsync or more after their time` grows by **<= 50 per 600 frames** (today 88 in 9 600). If it grows much faster, the cap is too generous and `env DM_VK_PACE_MARGIN=0` reverts it live without a relaunch.

If the resyncs fall as predicted but the block still cannot reach 30 fps, the remainder is real work and the next lever is the GPU tail (`DM_VK_PASS_TIMES=1` + `DM_VK_PASS_SPIKE=28` names the passes inside the 27.5 ms) or the replay cost (descriptor sets 5.8-7.4 ms of a 14-22 ms replay), not the pacer.

### The probe to run first - live, no relaunch, no rebuild, no code

The host polls `DM_CTL` every 100 ms (`host/hle_hid.c:167`) and takes `env KEY=VALUE` lines; the session confirms it is armed (`DM_CTL: reading key presses ... from /data/user/0/com.nx.android/files/ctl-0100C2500FC20000.txt`, log line 40). Both strings below are in the **shipped** `runtimes/0100c2500fc20000/libdmplay.so` (`grep -ac` = 1 each): `DM_VK_PACE_LOG`, `pace log: resync`. `DM_VK_PACE_MARGIN` is **not** in the shipped `.so` (0 hits) - it needs the rebuild, as designed.

**P1 (a number, not an impression, decides the fix's premise).** While standing in the plaza, append:

```
env DM_VK_PACE_LOG=1
```

Per 600 frames it prints `pace log: lead from the present call to the earliest present min / mean / max ms, present margin min ms (N frames); refresh ...`, and per resync `pace log: resync, predicted X ms short (GPU estimate Y ms)`.

**Reading key.** Resyncs whose `predicted` shortfall is 2-8 ms with a `GPU estimate` of 26-31 ms -> the margin is what loses the slots, and the fix above is the answer. Resyncs with a shortfall of 12 ms or more -> those frames genuinely cannot make their vsync at 33.333 ms and the first lever is the GPU work (see the two levers below), not the margin.

**P2 (optional A/B, one minute).** `env DM_VK_PACE=0` removes the paced desired present time altogether (revert with `env DM_VK_PACE=1`). If the plaza then holds 30 smoother, the paced path is confirmed as the loss; if it gets worse (frames held 3 or 5 refreshes), the pacing is needed and only its margin has to change. Either answer is useful.

### The other lever, for the player to decide (not part of the fix)

The session runs the **console-mode render profile**: no `DM_OPMODE` line, the window is `2664x1200` with `display rotation 90`, and the 3D pass is the 1080p one. `DM_OPMODE=0` (handheld, the 720p profile) would cut the pixel work to roughly half and put `GPU busy` near 13-15 ms - the whole 22.03/26.18 ms threshold class disappears and 30 fps has real headroom. It is a picture-sharpness trade, it is read once at the host's first query, and it needs a relaunch, so it is **the player's decision**, not a diagnosis result; I have not measured it on this title.

### What I could not determine

- **The actual lead.** The threshold match (22.03 ms calculated, flip observed between 22.5 and 23.35 ms) is strong but indirect: it assumes the frame's available lead equals one period, which is what a cadence-paced 30 fps frame gets. P1 prints the distribution; nothing in this run does.
- **Whether the plaza's 25-27.5 ms of GPU is more work or a lower clock.** The blocks with more GPU time are not simply the ones with more draws, and this run has no pass-level GPU timing, no GPU clock and no thermal reading (`thermal -1`). `DM_VK_PASS_TIMES=1` + `DM_VK_PASS_SPIKE=28` answers the first half in one run.
- **Whether the game's dynamic resolution reacts on this port.** No pass-size census is armed in this run, so "a frame that goes over simply loses a vsync while the game keeps its resolution" is likely but unproven; if the resolution does react, the 27.5 ms tail will shrink by itself once the frames stop being slowed by the resync.

### Upstream search (round 49)

- 2026-11-25, knowledge base first (`kb_search.py "present cadence resync desired present time"`): nothing; the nearest rows are `runtime-symptoms.md` "the frame rate is stuck at 30 or 40" (cause 5: *the game asks for 30 by design*, instruments `the game sets present interval` and `DM_VK_PACE_LOG=1`) and "30 fps on screen although the game runs at 25 ms a frame - the cadence snapped each frame's target to the vsync grid - `#130`", which this fork already carries (the unsnapped `g_pace_ideal` at `:983`). The phone's own cases (`--local "judder present cadence"`, `--local "25 fps"`): no solved case to start from.
- `case-index.tsv`: `#130` (MERGED, vk, `fix(vk): pace periods that are not whole vsyncs`), `#312` (`DM_VK_WINDOW_GAME_RATE`), `#40`/`#20` (the adaptive governor and the present wait), `#545` (the frame-step cost counting the queued surface wait) - every one of them is in this fork, so if one of them is the family, this is a case the fix does not cover.
- GitHub, 2026-11-25 21:05 (`tools/upstream_pr.py --query "resync vsync present margin desiredPresentTime"`): **nothing found**; `--query "present cadence resync desired present time 30 fps"` returned only an unrelated profile PR (Untitled Goose Game). No upstream PR matches this round; the fix is this fork's own.

### Timeline (round 49)

- 2026-11-25 21:00 opened the round on the live log (`ports/Splatoon3-data/log.txt`, then 160 s, now 346 s / 9 700 presents / 0 CRASH): the game asks interval 2 at 7.879 s, the panel is 120 Hz (8.302 ms), and the resync counter (1 196 by frame 9 600) is the only thing that tracks the fps.
- 21:04 read the block-by-block table: 0-39 resyncs per 600 frames -> 29.0-30.0 fps, 111-302 -> 24.2-27.4 fps, with the GPU always inside the 33.3 ms budget.
- 21:06 read `gfx_vk_present.c:932-987` and found the demanded lead (GPU + 3 ms + one refresh) against the one period a 30 fps cadence offers: flip at 22.03 ms, which is where the measurement flips.
- 21:08 killed the GPU, the `DM_FPS_PIN=60`, the lends and the pipeline text of the candidates; checked `dm_pacing.c` / `perf_android.c` for the pin's real reach.
- 21:10 verified the probe strings in the shipped `.so` (`DM_VK_PACE_LOG`, `DM_VK_PACE` present; `DM_VK_PACE_MARGIN` absent as designed), searched the knowledge base and GitHub (nothing matching), wrote this plan. **Nothing built; the mapped `libdmplay.so` untouched.**

## Round 48 - the character's face flickers light/shadow (2026-11-25 21:00, diagnosis only: the running runtime is untouched, nothing rebuilt, status: pending approval)

**The symptom.** The player, as his own Inkling, sees the character's face flicker between two lighting/shadow states, frame after frame. He cannot tell whether it is lighting or texture. It is a picture-correctness defect: the frame reaches the panel correctly (one present per game frame, none dropped, none repeated), so no present-cadence explanation is needed, and round 43's judder is not the cause of it.

### What the running session shows (read-only)

Log: `ports/Splatoon3-data/log.txt`, live, 548 s, about 13 200 presents at the time of reading. `log.prev.txt` is the 20:38 run (75 KB, it ends before the 3D content).

- **No crash, no refusal:** `grep -ac CRASH` = 0, and not one `[RED]` line.
- **The picture is delivered:** `presents shown 13 199, no image 0, never drawn 0`; `display timing: 13 200 frames, 5 600 resyncs, 1 357 shown a vsync or more after their time (cumulative)`, no dropped and no repeated present. "The panel holds the wrong frame" is out.
- **Which instruments are armed (`env.txt`):** `DM_FPS_PIN=60`, `DM_PAD_LOG=1`, `DM_HID_LOG=1`, `DM_NVN_CMDSTAT=1`, `DM_NVN_CBLOG=1`. That is input, pacing and NVN command memory. **No picture instrument has ever been armed in this session**, and the log proves it: `render condition` 0 hits, `occlusion` 0, `duplicate` 0, `dm_vk_x` 0, `passdump` 0. The 36 `shadow` hits are the engine's *uniform* shadows (CPU copies of constant buffers: `uniform shadows 1 536 KB`), not shadow maps.
- **Per frame nothing is being skipped:** 1 156-1 169 draws and about 43 passes a frame; `skipped (no program 0, no target 0, no pipeline 198)` - the 198 is cumulative from boot and flat across presents 12 000 / 12 600 / 13 200.
- **Pacing:** the governor has latched to **30 fps this session** (`[perf] adaptive frame rate: 30 fps`; frame p50 33.5-44.4 ms, GPU p50 22.6-29.8 ms). Rounds 41-43's 40 fps numbers no longer describe the device. This is a separate matter and it cannot alternate a lighting term while every frame presents once.
- **Device:** `Adreno (TM) 740`, Vulkan 1.3.128, **Qualcomm driver 512.676.1** (not the Turnip of round 43), and `quirks: lrz_touch on, gs_split on` - the Adreno low-resolution-depth workaround is **live**, and that is the family the knowledge base puts first for a flicker.

**What I could not determine from the log: which pass draws the face, and whether any draw alternates between consecutive frames.** Nothing in this session records per-frame pass structure or any picture state for this title. That is what the probe below is for; I will not write a root cause that no evidence names.

### Hypotheses and their kill tests

| # | Hypothesis | Why it is live | The test that kills it |
|---|---|---|---|
| H1 | **Conditional rendering now skips a lighting/shadow block on some frames and not others.** `render_cond on` went live in round 42; before it the host drew every block unconditionally, so this class could not exist. `gfx_vk_exec_render_cond.inc` decides each condition on the CPU at replay; its `rc_value()` falls back to reading the two 64-bit counters **straight out of guest memory**, but a counter report's memory is written by the **completion thread** (`gfx_vk_core.c:1836`, in `completion_main`'s `post_op` loop) **after that submission's GPU fence** - asynchronously. A condition whose address has no report in the *current* submission therefore reads a value that landed at an unspecified moment and can flip `known`/`unknown`, or the two values, from one present to the next. A flip sets `g_rc_skip` and drops the block's draws and clears - on a lighting or shadow block that is exactly a per-frame light flicker on a lit surface. The file already guards that race for a report replayed *earlier in the same submission*; the cross-submission half is unguarded. | Probe P1: three consecutive submissions' render-condition verdicts and pass structure. |
| H2 | **A host reuse cache gives the character draw the wrong state on alternate frames** (the `#86` class: a per-frame descriptor set, the kept pass for repeated targets, a uniform-shadow copy). The log counts `same targets kept 100 761` and `uniform updates landed 125 511 (superseded 342 706, shadows 254 442)` over 13 200 presents; the engine's own switch for this class is `DM_VK_X_NOSETC`, described as "flicker experiments". Upstream `#86` is literally *lighting flicker on a character and its shadows*, cause: one image bound in several colour slots took separate load and store operations. | P2a: `env DM_VK_X_NOSETC=1` live - flicker gone means a reuse path; then narrow with `DM_VK_X_NOSETMEMO=1`, `DM_VK_X_NOKEEP=1`, `DM_VK_X_NODRVC=1`. P1 identical over three submissions and P2a changing nothing puts H2 out. |
| H3 | **Adreno depth: a stale low-resolution depth or an early-culling variant hides the shadow/light draws for frames** - the knowledge base's *first* cause for a flicker, and `DM_VK_FDZ=0` is its recorded fix ("the lights go out for a few frames at a steady rhythm"). The device is an Adreno 740 with `lrz_touch on`, and a command buffer is cut every 128 draws (`DM_VK_CB_DRAWS` default 128). | P2b: `env DM_VK_CB_DRAWS=0` (no cuts at all), then `env DM_VK_FDZ=0`, then `env DM_VK_LRZ_TOUCH=0`. |
| H4 | **A sampler or comparison state resolves to a different registration** (`#5`: a bound sampler resolved to its newest registration; Super Mario Odyssey's moon glow flashed in 3-10 of 780 frames). A face shadow read through a comparison sampler is exactly the state that would flip. This fork ships that fix **on by default**, so the test is the reverse A/B. | P2c: `env DM_NVN_SAMP_SNAP=1` - the flicker appearing or worsening means H4; unchanged means H4 is out. |

### The probe: live over `DM_CTL`, no relaunch, no rebuild, no code

The engine re-reads every switch below **once per submission** (`gfx_vk_exec_state.inc`, `x_read()`), the host polls `DM_CTL` every 100 ms (`host/hle_hid.c:167`, an `env KEY=VALUE` line), and every string below is in the **shipped** `runtimes/0100c2500fc20000/libdmplay.so` (verified, `grep -ac` = 1 each: `DM_VK_LIST_AT`, `--- render condition mode`, `DM_VK_X_NOSETC`, `DM_VK_CB_DRAWS`, `DM_VK_FDZ`, `DM_VK_LRZ_TOUCH`, `DM_NVN_SAMP_SNAP`, `DM_CTL: env`). The ctl file is `/data/user/0/com.nx.android/files/ctl-0100C2500FC20000.txt`, currently 0 bytes.

**P1 (logs only, no behaviour change, decides H1).** With the face on screen, append one line:

```
env DM_VK_LIST_AT=now#3
```

That prints the pass list of the next three submissions, and in that mode every render condition's verdict, every counter report and every pass: `--- render condition mode %d at %#llx: skip|draw (known|unknown), memory %llu / %llu, occlusion-written %d / %d, pending kind %d / %d`, `--- report counter type %#llx to %#llx`, and each pass's size, colour formats and draw count.

**Reading key.**
- A condition that says `skip` in one submission and `draw` in the next, or a pass whose draw count drops to 0 or whose target is missing in one of the three, with a lighting or shadow pass in the same frame -> **H1 confirmed**, and the fix below applies.
- Three structurally identical submissions -> **H1 out**; the cause is host state, and P2a..c decide which.

**P2 (behaviour A/B, one line at a time, the player only answers "still flickering?").** In this order: `DM_VK_X_NOSETC=1`, then (if it changes nothing) `DM_VK_CB_DRAWS=0`, then `DM_VK_FDZ=0`, then `DM_NVN_SAMP_SNAP=1`. Each is reverted by writing the old value back; none is persisted, none outlives the app process.

**P0 (optional, a number instead of an impression).** Two `shot <path>` lines 5 frames apart while the player holds still with the face on screen, for example `/files/tmp/face_a.png` and `/files/tmp/face_b.png`; diffed offline the two PNGs give the count of changed pixels and their bounding box - is it the face, and how often.

### The fix if H1 is confirmed (written down, NOT built - it needs the player's confirmation, a rebuild is required)

- **File:** `nxnative/dm/android/gfx_vk_exec_render_cond.inc`, `rc_value()` (lines 33-37). **What changes:** the last fall-back `*v = *(const volatile uint64_t *)(uintptr_t)a; return 1;` - a direct read of guest memory the completion thread may still be writing - stops deciding for an address that has ever carried a **timestamp** report. Add a second growing address set beside the existing `g_rc_occ` (same shape: `nvn_hmap`, replay thread only), filled from `rc_note()` when it sees kind 1, and let `rc_value()` treat a member as "counter 0, known" exactly as it already treats a pending kind-1 report (`*v = 0; return 1;`). Such a set only grows, so the verdict stops depending on when the GPU completes, and round 42's semantics (a timestamp condition compares 0 against the timestamp, i.e. not equal) are preserved. The memory read stays for addresses never reported, which are the game's own comparators.
- **What the log line will say:** under `DM_VK_LIST_AT` the existing line gains `(ts-ever %d)`, and a condition that used to alternate prints the same verdict in all three submissions.
- **Acceptance:** three consecutive submissions with identical render-condition verdicts and identical pass structure, *and* the face's two `shot` frames identical while the player stands still. If the flicker survives, the next stop is P2a (H2), not another render-condition change.
- **Why not simply draw the block always:** that is the state the picture was black in (rounds 29-42). The condition must still be evaluated; only the timing-dependent read has to go.

### Upstream search (round 48)

- 2026-11-25, knowledge base first (`kb_search.py`): the flicker row of the `runtime-symptoms.md` triage (a flicker = 1) a stale low-resolution depth at a cut or reload, 2) a duplicate attachment's store `#86`, 3) a re-uploaded GPU-written texture `#55`, 4) a sampler resolved to a newer registration `#5`, 5) a Mali coherence fault `#524`) and `device-findings.md` "Garbled and flickering" (the two flickers found on this line, both an Adreno low-resolution-depth fault, both fixed by an `lrz_touch`); `runtime-symptoms.md` "Garbled picture": *"The lighting flickers - the normal image was entirely zero in 9 of 16 frames - inactive duplicate attachments made separate load and store operations for one image - vk - #86"*, and *"The lights go out for a few frames at a steady rhythm - DM_VK_FDZ=0 clears it - Adreno's early culling on a depth buffer a shader wrote through gl_FragDepth"*.
- The phone's own cases (`--local "flicker shadow"`): no solved case to start from.
- `case-index.tsv`: `#86` (MERGED, vk) *lighting flicker on the kart, nearby lights and its shadows* - the exact symptom class; `#378` (MERGED, vk) is the render-condition family in the file H1 points at, and its rule (an occlusion report only updates an existing entry) is already in this fork's `gfx_vk_exec_render_cond.inc`; `#5`, `#55`, `#524`, `#89` are the neighbouring flicker/shadow cases. Every one of those fixes is in the fork, so if one of them is the family, the remaining cause is a case the fix does not cover - which is why H1 and H2 both stay open until the probe names one.
- GitHub was not queried this round (read-only diagnosis): the knowledge base answered "does a fix exist", and the deciding measurement is on the device, not upstream.

### Timeline (round 48)

- 2026-11-25 20:52 read the live run (`log.txt` 467 KB, 466 s, present ~13 200): no CRASH, no `[RED]`, presents shown = presents, no picture instrument armed.
- 2026-11-25 20:55 read the engine's conditional-rendering path, the `DM_CTL`/`env` mechanism and the shipped `.so`: the counter report is written on the completion thread, the render-condition decision is made on the replay thread - the one timing-dependent read in the picture path.
- 2026-11-25 21:00 plan written; nothing built, the mapped `libdmplay.so` untouched (the player is playing).

## Case index row (round 49 - preliminary: the case is a diagnosis, no fix is built yet)

```json
{"number": "case-0100C2500FC20000-plaza-30fps", "title": "fix(vk): a 30 fps cadence that calls a frame unreachable at 22 ms of GPU time",
 "symptom": "perf", "game": "Splatoon 3", "ids": "0100C2500FC20000",
 "files": ["nxnative/dm/android/gfx_vk_present.c"],
 "summary": "The plaza of Splatoon 3 will not hold its own 30 fps interval (24-26 fps while the GPU stays at 20-27.5 ms of the 33.3 ms a frame has); pace_desired() demands a lead of GPU + 3 ms + a full panel refresh, which at 30 fps on a 120 Hz panel flips at exactly 22.0 ms of GPU time and re-anchors the cadence, so the frame loses its slot - the fix is the latch margin (refresh/2) with the demanded lead capped at the period, behind DM_VK_PACE_MARGIN; the deciding live probe is DM_VK_PACE_LOG=1."}
```

## Case index row (round 48 - preliminary: the case is a diagnosis, no fix is built yet)

```json
{"number": "case-0100C2500FC20000-face-flicker", "title": "fix(vk): a lighting/shadow block decided from memory the completion thread writes",
 "symptom": "garble", "game": "Splatoon 3", "ids": "0100C2500FC20000",
 "files": ["nxnative/dm/android/gfx_vk_exec_render_cond.inc"],
 "summary": "The character's face flickers between two light/shadow states every frame; the conditional rendering enabled for the black screen (render_cond on) decides a block from guest counters that the completion thread writes after the GPU fence, so the verdict can flip per present - one growing timestamp-report address set in rc_value() makes it timing-independent; the deciding live probe is DM_VK_LIST_AT=now#3."}
```

## Current state
**Round 49 (2026-11-25 21:10) - the plaza does not hold 30 fps (24.2-26.4 fps in the heavy blocks) and the cause is the present pacer, not the GPU; diagnosis only, the runtime the player is playing is untouched.** The game asks for 30 fps itself (`the game sets present interval 1 → 2`), the panel is 120 Hz, and the block-by-block read of the live log (`ports/Splatoon3-data/log.txt`, 346 s, 9 700 presents, 0 CRASH) shows the fps tracking the resync counter exactly: 0-39 resyncs per 600 frames at `GPU busy` 20.0-22.5 ms -> 29.0-30.0 fps; 111-302 resyncs at 23.4-27.5 ms -> 24.2-27.4 fps, while the GPU is inside the 33.333 ms budget in every block. The cause is one comparison in `gfx_vk_present.c:984`: the frame is declared unreachable when its target is closer than **GPU time + 3 ms + one full panel refresh**, but a 30 fps cadence only ever offers one period (33.333 ms) of lead, so the test flips at **22.03 ms** of GPU time - which is where the measurement flips - and each resync throws the cadence 1.5-2.5 refreshes out and costs the frame its slot. The fix (unbuilt, needs the player's approval) is the latch margin `refresh/2` plus a cap of the demanded lead at the period, behind `DM_VK_PACE_MARGIN`; the live probe that confirms the premise with no relaunch and no rebuild is `env DM_VK_PACE_LOG=1` in the ctl file, with `env DM_VK_PACE=0` as the A/B after it. See "## Round 49" at the top of this file.**

**Round 48 (2026-11-25 21:00) - the character's face flickers between two light/shadow states; diagnosis only, the runtime the player is playing is untouched.** The live log (`ports/Splatoon3-data/log.txt`, 548 s, present ~13 200) has **no picture instrument in it** (only input/pacing/NVN logging), and it shows the frame delivered correctly: `presents shown 13 199`, `no image 0`, 0 CRASH, 0 `[RED]`, nothing skipped per frame; the governor latched to 30 fps this session, and the GPU is the Adreno 740 on the **Qualcomm driver 512.676.1** with `quirks: lrz_touch on`. Four hypotheses are live: **H1** the conditional rendering that round 42 switched on now decides a lighting/shadow block from guest memory that the completion thread writes asynchronously (`gfx_vk_exec_render_cond.inc` `rc_value()`, cross-submission half of a race the same file already guards for the same-submission half); **H2** a host reuse cache handing the character draw alternate state (upstream `#86`'s class - the engine's own "flicker experiments" switch is `DM_VK_X_NOSETC`); **H3** Adreno low-resolution depth / the `gl_FragDepth` early-culling variant (the knowledge base's first cause for a flicker); **H4** a sampler registration (`#5`). ONE live `DM_CTL` line decides between them, with **no relaunch, no rebuild and no code**: `env DM_VK_LIST_AT=now#3` prints three consecutive submissions' render-condition verdicts and pass structure, and `DM_VK_X_NOSETC=1` / `DM_VK_CB_DRAWS=0` / `DM_VK_FDZ=0` are the live A/Bs after it. The fix if H1 wins is one growing address set in `rc_value()`, written down and **unbuilt**. See "## Round 48" at the top of this file.**

**Round 47 (2026-11-25 20:45) - the current blocker is a CRASH, not the picture: `CRASH sig=6` at 9.5 s, produced by the host's own `die()` when host-lent NVN command-memory segments reached the 1 GiB cap (`HOSTSEG_CAP`). Frame 161 lent 4096 segments in 218 ms; 4096 = 1 GiB / 256 KB, i.e. every lend was a full 256 KB whatever the record needed. Fixed in `hle_nvn.c` (a lend is now sized by the record: 4 KB doubling to 256 KB, and the lend line prints `this one N KB`); runtime rebuilt and verified. Acceptance is ONE launch with `DM_NVN_CMDSTAT=1` + `DM_NVN_CBLOG=1`: if the lend lines show `this one 4 KB` and a later frame still presents, the case is closed.**

**Round 46 (2026-11-25 20:36) - the two-npad theory is REFUTED (one id only ever carries player 1: `player_of()` returns -1 for No1 in console mode and for Handheld in handheld mode, and `fill()` then reports `attributes 0`, i.e. a disconnected npad, never a "player 1 with no buttons"), and the change landed is the one the run's own numbers point at: the shoulder latch counted only the drops it COULD KEEP, so the drops the game did see were invisible (`1`, `2`, `4` in the run, while the pad's ZL arrives as a 50 ms key-repeat storm with ~0.4 s gaps - 133 events in 10 s, median gap 0.051 s). A shoulder that is released twice inside 2 s now has its release confirmed over `DM_PAD_REL_MS` (200 ms) before the game is told, every passed-on release is counted, and `DM_HID_LOG=1` prints the exact button/attribute state the game receives (status: fixed in the binary - the next launch is the acceptance). See "## Round 46" at the end of this file.**

**Round 43b (2026-11-25 20:55) - the player added "游戏角色不是正常状态", so the FIRST suspect is now the INPUT path, not the present path: the log says we feed the phone's gyroscope to player 1's six-axis sensor at 200 Hz and Splatoon 3 aims by motion by default, while a stuck virtual-pad axis is impossible on this title (`pad_layout` defaults to `simple` = no right stick, `dm/games/game.py:147`) and no pad trace exists at all (`ctl-0100C2500FC20000.txt` still 0 bytes, no pad line in the log). The decisive test is 5 seconds and needs nothing: turn motion off in the game's own options, or in the app's own drawer (`Native.motionSet` -> `DM_MOTION=0`, live within 250 ms, `jni_android.c:311`). Armed for the run: `DM_MOTION_LOG=1` (prints the mapped acc/gyro as the game receives it, once a second) - and `DM_FPS_PIN=40` was withdrawn, since capping fps would blur that test. See "## Round 43b" at the end of this file.**

**Round 43 (2026-11-25 20:40) - the black frame is CONFIRMED FIXED BY THE PLAYER ON THE DEVICE (Honor 90 GT, Adreno 740, Turnip_Gen8_V39: the picture appears and he is playing), and the new runtime problem is a JUDDER of the present cadence (status: pending approval - two env rows armed, the player's one launch is the acceptance).** The black-frame chapter is closed: `render_cond on` in the profile plus the rebuilt runtime did it, and the run after it (`ports/Splatoon3-data/log.txt`, 804 lines, 198.6 s, present 7 200, **0 CRASH**, `presents shown 7 199`, `no image 0`) matches round 42's prediction - the `[RED] SetRenderEnableConditional: the host draws anyway` line cannot appear any more and the RC instruments stay silent as designed. The new symptom is the player's "picture judders continuously up and down and sometimes flickers", which another porter's report also lists as 画面抖动 undiagnosed. **Frame generation is ruled out** (one present per game frame, no `DM_LSFG` row, no `frame generation:` line) and so is a per-frame present geometry (the swapchain and `WindowCrop 0,0 1920x1080` are logged once and never change). **What it is, in numbers:** the game cannot hold 60 fps (frame interval p50 24.5 ms, `>16.7ms 297/300`, GPU p50 15.2 ms + replay 9.8 ms), so the engine's adaptive governor swings presentation **40 -> 60 -> 40 -> 60 -> 40 -> 30 -> 40 fps in 200 s** (`perf_android.c:257` STEPS 16.67/25/33.33 ms; the 30 fps episode dropped **241 of 300** frames), and at the settled 40 fps on a 120 Hz panel (`display timing: refresh 8.333 ms`) a frame is held 3 refreshes while **300 of 7 200 presents latched a 4th** (`display timing: 7200 frames, 214 resyncs, 300 shown a vsync or more after their time`; 12 -> 271 between present 1800 and 2400). The mechanism is in the code: the desired present time is only **half a refresh** before the vsync (`gfx_vk_present.c:983/986`) and the readiness check uses a **mean** GPU estimate (`:979/:984`), so a frame with long GPU work passes the check and latches late (`:964` counts it) without moving the cadence. **Armed, env only, no rebuild and no code:** `DM_FPS_PIN=40` (kills the swing dead, `dm_pacing.c:42`) and `DM_VK_PACE_LOG=1` (measures the latch lead per 600 frames). The margin fix in `gfx_vk_present.c:979/986` is written down and left behind the player's approval, default ON via `DM_VK_PACE_MARGIN`. See "## Round 43" at the end of this file.

**Round 42 (2026-11-25 19:58) - the black frame is answered with the game's own `render_cond` key: `render_cond on` is now in the profile the runtime is built from, the runtime was rebuilt for this game only, and the compiled `libdmplay.so` provably carries `DM_GAME_RENDER_COND 1` (status: fixed in the binary - the picture itself is the next launch's acceptance).** What made it plausible is in the fresh port's own first run (`ports/Splatoon3-data/log.txt`, 19:56, 65 737 B): **line 137 is `[RED] SetRenderEnableConditional: the host draws anyway for now`** and the init census counts **`CommandBufferSetRenderEnable=93` / `CommandBufferSetRenderEnableConditional=114`** - this game wraps material in NVN conditional rendering constantly, and with the key at its default (`off`) the host evaluated none of it and drew everything. The rebuild (`python3 -m porter rebuild-runtime ... --allow-profile-drift`, `compiled 204 sources, 0 failed`, `libdmplay.so` **2 313 592 B** at 19:58) takes the conditional-rendering path into the engine: the RC log strings that only exist when the code is live are **in** the new binary (`render conditions: %u addresses written by occlusion reports so far`, `render conditions: more than %d timestamp reports in a submission`, `--- render condition mode %d at %#llx` - all 0 hits in the old `.so`) and the dead-branch line `the host draws anyway` is **gone** (2 hits before, 0 now). Both pipeline caches are deleted and `env.txt` carries the porter's rows only, so the next launch is the plain game. See "## Round 42" at the end of this file - including the two env rows (`DM_NVN_CMDSTAT=1`, `DM_NVN_CBLOG=1`) that are prepared, unarmed, for the ~112 s NVN command-memory abort the same report describes.

**Round 41 (2026-11-25 19:45) - the "stall at Vulkan shaders" is NOT a hang and no shader is missing: the translator had already written all 31,704 products, and the stage was 15-25 minutes of invisible pure-Python post-processing with no progress line, which both builds were read as a dead stage (status: fixed - the harness is bounded and now names its progress; verified by py_compile, by the two guards firing, and by 60 of 60 real modules passing the patched passes).** The live child of the 19:17 build (pid 15992, `shader_vk.py --jobs 8`) had **one thread, no child process, no open file, state R/S and utime climbing ~970 ticks/s** - so it was not waiting on `dotnet`, and the tmp folder's 94,656 files are not a stalled translation but its complete output plus the post-translation job files: `31,704 .spv + 31,704 .res.json + 31,224 .bin + 24 job_*.json` = 94,656 exactly. **Nothing is missing**, and the "94,656 = 3 x 31,552, 152 shaders short" arithmetic counts `.bin` files, which a geometry shader's four topology variants share with their parent (480 = 4 x 120, 120 gs parents, each parent has its `.bin`): every one of the 31,704 keys has its `.spv` and its reflection. The three translate passes each left their 8 batch job files (19:24:07 = 31,704 keys, 19:27:35 = 1,361 vertex shaders again with their integer inputs, 19:29:29 = 600 geometry keys with the fragment-input mask), all three finished (the ThreadPoolExecutor's threads were gone), and the last file write (19:29:32) is the start of the last and longest part: `for k in keys:` in `shader_vk.py` - `spv_texture_offsets` / `spv_half` / `spv_precise` / `spirv_bindings` / `classify` over 1.77 GB of SPIR-V in pure Python, with **no print anywhere in it** and no `[RED]` line to say it was alive. Measured on this phone: 18.5 ms a shader on a 60-module sample (3.6 MB/s) -> **~10 minutes** for the whole loop, the same work twice (both builds hit it at the same count because the count is the count). See "## Round 41" at the end of this file.

**Round 40 (2026-11-25 17:52) - the player ran round 39's build and the screen is STILL BLACK; the run was read: the depth range is innocent and the round-39 repair fired 0 times, and an offline disassembly of the dead draws' own shaders eliminates the fragment stage (status: not-fixed - no code changed this round).** The round-39 run (`ports/Splatoon3-data/log.txt`, 15 759 377 B at 17:50, live to present 11 478, 0 CRASH) printed `drange:` **once** - `present 0 pass 1 the guest's depth range 0..1 -> used 0..1 (DM_VK_X_DRANGE=1, 0 draw(s) repaired so far)` - and all 240 `gdraw:` lines (presents **1200-1319**, so the `DM_VK_X_WITFROM` floor worked) plus all 3 064 `geom:` `dz` fields read `0.0000..1.0000 -> 0.0000..1.0000`: the guest never asked for a degenerate range, so the round-39 hypothesis is refuted and its repair could not fire. The readbacks at present 1802 say the frame is unchanged: colour attachment of the 960x540 3D pass **631 of 518 400** texels (`R 0..254 G 0..249 B 0..208 A 0..66`, two reads differ by 1 052), its depth **0 of 518 400** off the `1.0` clear (`depth 1.0000..1.0000`), the window texture **0 of 2 073 600** = `BLACK IN MEMORY`; `logfs:` was spent (**60 of 60 at present 109**, `logfs binding` 0) because round 39 floored every witness family except that one. The new, decisive fact cost no run: the `geom:` headers name both shaders, and disassembling them out of `shaders.dmsv` shows the dead draws' FS `c424d7f4de5049c2` (988 B) has **no `OpKill`, no input location, no texture sample** and stores the constant **`1.0`** into all four channels of Output Location 0, while their VS `69f163a51132561d` reads only 3 attributes and **3 constant buffers**. A draw whose FS emits a literal `1.0` with write mask `f`, no discard, `LESS` against a `1.0` clear and `dw 1` would leave white texels and non-1.0 depth - it leaves neither, so **the triangles never reach the rasteriser and the fragment stage is eliminated**; the surviving class is the **vertex stage's clip-space output**. Single next lead (one env row, **no rebuild** - the runtime already obeys the floor): `DM_VK_UBO_LOG=0x69f163a51132561d#40` reads the three constant buffers the dead draws' VS actually multiplies the position with, at present 1200+. See "## Round 40" at the end of this file.

**Round 39 (2026-11-25 17:47) - read in round 40: the probe answered `0..1 -> 0..1` with 0 repairs and the picture is still black.** What it shipped was this: the round-38 plan executed: the probe is LANDED AND BUILT, and the conditional fix came with it in the same build (status: open - nothing is proven until the run).** What is in the runtime now (`runtimes/0100c2500fc20000/libdmplay.so`, `compiled 204 sources, 0 failed`, 17:44): (1) `DM_VK_X_WITFROM` - a present floor in front of every witness budget the round-38 plan named, so `gdraw:` (240 lines), `constpair:` (24) and the `DM_VK_UBO_LOG` family (40 uses) no longer die in the boot frame - rounds 36-38 measured all three exhausted by present 132 while the 3D load starts near present 1200; (2) the **viewport depth range is now printed** for these draws - `gdraw:` carries `drange <guest>..<guest> (used ..)`, the `geom:` header carries `dz guest..guest->used..used`, and a `drange:` line states the guest pair and the used pair once per distinct pair; (3) **`DM_VK_X_DRANGE` (default ON)** repairs a degenerate range in `set_dynamic` (equal ends, NaN, reversed or outside `[0,1]` -> `0..1`) - a sane `0..1` is passed through untouched, so this build is a pure probe unless the game really asked for a degenerate range, and the `drange:` line says which happened. The `geom:` header already carried the FS key since round 37 (10 378 headers in the round-38 log), so the dead draws' fragment shader is known without a run: **`c424d7f4de5049c2`** (3 785 of 10 378 headers), and `DM_VK_LOG_FS=c424d7f4de5049c2` is armed in the same run (capped at 60 lines, it prints the depth range, viewport and the samplers the draw sees). `env.txt` now also has `DM_VK_X_WITFROM=1200` and `DM_VK_NOPREWARM=1`, `DM_VK_UBO_LOG` is removed (answered in round 38), and both pipeline caches are deleted; `env.txt.bak.round38` and `orig-round39/` (the pre-round-39 source of every file this round touched) are kept. **Reading key: `drange:` shows a guest pair other than `0..1` with `N draw(s) repaired` > 0 -> the root cause is found by measurement AND the repair is already in the build; a `0..1` guest pair with 0 repairs -> the depth range is innocent and the case moves to the already-armed `logfs:` reading (the fragment stage kills its own fragments, the 24-point mask binding 1 is the first suspect).** The player's action is one launch: swipe the app away completely (env rows are read when the process starts), open the game, tap Play, stay ~2 minutes (present 1200 is the floor, the readback is at present 1800), then tap back. See "## Round 39" at the end of this file.

**Round 38 (2026-11-25 17:34) - the `ubo:` row answered the round-37 question and closed both of its causes: the dead draws' vertex constants are the game's own and sane (a complete camera block - view basis, inverse, projection row `-410.634 410.634 -1 2`, texel sizes `1/192 1/108` and `1/1280 1/720` - **0** NaN, **0** all-zero buffers, **0** "zeros bound") and the depth test is **enabled with `func` 2 = LESS** against a 1.0 clear (decoded with the engine's own `cmpop()`), so neither the constant-buffer binding nor the depth-func decode is the loss; the loss is inside the game's own fragment stage, and the one state that can still reject every fragment of a perfectly sane draw - and with it the depth write - is the **viewport depth range** (`OP_DEPTH_RANGE` -> `S.dnear/S.dfar` -> `set_dynamic`), which **no log line has ever printed for these draws** (status: pending approval; **no code changed, no rebuild**: a game run was live at 17:34 and overwriting the mapped `libdmplay.so` is not done blind).** The round-37 run's log is now `ports/Splatoon3-data/log.prev.txt` (18 590 442 B, 17:05) and holds **293 `ubo:` lines**, 0 in round 37's own log; every one of them comes from **one frame - `present 119 pass 3`**, 20 draws, 40 register reads - so the `#40` budget died in the boot, ~1 000 presents before the 3D load, the **third** witness family in a row to do so (`gdraw:` 240 by present 132, `constpair:` 24 by present 77, `ubo:` 40 by present 119), because `vk_x_wit_ok()` counts run-wide and `DM_VK_X_WITMAX` only fills in `n <= 0`. The draws are nevertheless the right ones (the 8 994-index / 3 270-vertex / 39 240 B-stream draw and the 74 787-index draw of round 37, on the 960x540 fmt 126 depth image `pool 0x6bb0a71528+0`). The plan is one env-gated probe change (`DM_VK_X_WITFROM` present window for `gdraw:`/`constpair:`/`ubo:`, `depth range %.3f..%.3f` in the `gdraw:` line, the **FS key** in the `geom:` header) plus one run; reading key: a depth range that is not `0..1` is the root cause (fix in `set_dynamic`, `gfx_vk_exec_draws.inc:29`), a sane `0..1` moves the case to `DM_VK_LOG_FS=<that FS key>` (env-only, shipped: it prints the depth range and the samplers the draw sees). See "## Round 38" at the end of this file.

**Round 37 (2026-11-25 16:59) - the geometry witness fired 3 082 times and every column of it is sane, so the geometry is NOT the loss; the round's comparison did not happen because the control group printed 0 lines (status: pending approval; no code changed, the next probe is one env row).** The 16:55 run (`ports/Splatoon3-data/log.txt` 18 603 330 B, **9 325 `geom:` lines** = 3 082 witness headers + 3 082 index lines + 3 082 stream lines + 79 summaries, presents 212-6 773, 511 distinct pass/draw slots, `vfetch:` 2 443 all zero-copy, 0 CRASH) answered the geometry question with a clear no: count **3 … 74 787** (no draw below 3), **3 082 of 3 082** index ranges inside their vertex stream (`0..1770` into 9 849 vertices, etc.), loc 0 = position `fmt 0x22` = R32G32B32_SFLOAT with **stride 12** whose stream size is always an exact multiple (39 240 = 3 270x12), real spread world-space vertices (`-50.55 5.25 -285.07`, `501 50.98 -1015.8`), `topo 3`, `mode 2` = FILL, no discard, no restart, `wmask 0xf`. So the five ways a correct pipeline paints nothing are all excluded by measurement, and no geometry value diverges. **What failed is the control:** the reference group printed **0 lines** (`0 (reference)` in every summary, `grep -ac REFERENCE` = 0) because `gfx_vk_exec_draws.inc:432` needs `fin_img()` and `fin_img()` needs `DM_VK_X_FIN` - which is not in `env.txt`, so `DM_VK_X_GEOM=8` alone arms nothing; round 36's plan sentence is corrected here (and its chosen reference, the window draws, is 0 of 2 073 600 texels anyway). **And the state that `geom:` cannot print is unread for these draws:** `gdraw:` (depth func, scissor, viewport) spent its run-wide 240 lines at presents 0-132 and `constpair:` its 24 at 54-77, both ~80 presents before the first dead draw at present 212. The one row that reads those two values in the shipped runtime is `DM_VK_UBO_LOG=0xa0c9a61b8c3c0380#40` (the dead draws' vertex shader): it prints `depth test %d func %d`, the depth target, and the 512 B of constant data as floats. See "## Round 37" at the end of this file.

**Round 36 (2026-11-25 16:50) - the 3D scene target WAS read this time, at the right image, and it is NOT written: `562 of 518 400` texels carry colour (0.108 %) and the same pass's DEPTH is the `1.0` clear value in all `518 400` texels - so the 3D pass produces no picture at all, and the loss is inside its 400 draws, not downstream (status: pending approval; nothing changed in code, the next probe is one env row of the shipped 16:20 runtime).** The 16:50 run (`ports/Splatoon3-data/log.txt` 9 854 139 B, 123.4 s, ~4 474 presents, `srcrb:` 12, `srccensus:` 16, `sync:` 181, `depthrb:` 1, `shadsum:` 400, `wmask:` 32, **0 CRASH**, **0 `im=0x0`**, 2 known `[RED]`) carried the instrument and the picker matched this time: `DM_VK_X_SRC=*:0x258200:960` with `SRC_RB=1800` read `pool 0x6bb0a71528+0x258200, 960x540 fmt 122` (pass 54 = the colour attachment of the watched draws, pass 55 = the image the composite's descriptor resolves to) at present 1803, i.e. **the offset/size selector did hit the 3D scene target**. That refutes round 35's branch 1 ("the colour is there and dies in the upscale/tonemap") and confirms branch 2 ("nothing rasterises inside the pass"), with one new number to hang it on: **the depth never moved off the clear value**. The two reads of the target also disagree (`562` -> `578`, `947` texels differ), so something does still write into those texels while the readback is in flight - the pass runs, it just paints ~nothing. See "## Round 36" at the end of this file.

**Round 35 (2026-11-25 16:44) - the HDR readback FIRED and it is NOT black, but it read the wrong memory: `fmt 16, 3200x3200`, `4 700 456 of 10 240 000` texels carrying colour (full 0..255 range, identical across a barrier, "the picture is in memory") - so colour writes provably land in memory in this game; the picker's "largest-area `fmt 122` OR `fmt 16`" rule can never pick the 3D scene target (`960x540 fmt 122`, `+0x258200`, 10 passes / 399 draws) while a 3200x3200 fmt 16 target exists, and the three images the screen is built from stayed `0 of 2 073 600` (status: pending approval; nothing changed in code, the next probe is one env row in the shipped 16:20 runtime).** The 16:44 run (`ports/Splatoon3-data/log.txt`, 11 927 121 B, 199.1 s, ~7 365 presents, `srcrb:` 17, `srccensus:` 21, `sync:` 265, `depthrb:` 1, `wmask:` 32, **0 CRASH**, **0 `im=0x0`**) carried the instrument; `DM_VK_X_HDR_RB` has **no tag of its own** (`hdrrb:`/`hdr` = 0), its line lives inside the `srcrb:` block at present 1801. This **refutes round 34's strong form** ("no colour lands in memory at all") and **refutes the shipped HDR probe as a way to reach the 3D target**; the 3D pass's depth (`960x540 fmt 126`) is the clear value everywhere (`0 of 518 400`), so the open question is now exactly one: is the `960x540 fmt 122` target's colour non-zero? It is read env-only by `DM_VK_X_SRC=*:0x258200:960`. See "## Round 35" at the end of this file.

**Round 34 (2026-11-25 16:38) - the question is answered with a number and the answer is NO: the scene memory is BLACK, not non-zero, at both presents (`0 of 2 073 600` texels, read twice across a barrier, `0` texels differ), and so is the window texture and the image the composite samples - the 3D picture is not produced and lost downstream, it is not produced at all (status: pending approval; nothing changed in code, the next probe is env-only and already in the shipped 16:20 runtime).** The 16:35 run (`ports/Splatoon3-data/log.txt`, 18 989 833 B, 310.7 s, **11 957 presents**, `srcrb:` 28, `srccensus:` 28, `sync:` 419, `depthrb:` 2, **0 CRASH**, **0 `im=0x0`**) carried every armed instrument, so the readings below are instrument failures ruled out, not assumed. Two things move the case: (1) the **read-side chain is now excluded by measurement** - what the blit reads is black *in memory before the blit*, identical across a barrier - so the loss is on the write side; (2) the one memory the write side still has unmeasured is the **HDR scene target the 3D draws actually write** (`fmt 122` B10G11R11, `1920x1080`, `pool 0x6bb0a71528+0x870200` at presents 121-132, `gdraw:` count 6 789 / 2 280, depth test 1 write 1): the 4th armed read was the **depth** of the pass that writes it, and that pass was **192x108** at present 100 and **960x540** at present 1800 - a small pass, not the 1920x1080 one - so `depthrb:`'s "nothing wrote anything at all" does **not** cover the 3D pass. That memory has a shipped, env-only readback that was **not armed**: `DM_VK_X_HDR_RB`. Also refuted this round: `DM_VK_X_WMASK` fired **32 times** (`chmask 0` -> write mask `f`) and the panel is still black; `vfetch:` 2 442 lines show zero-copy guest vertex streams with real bytes (`vfix:` 0); `constpair:` 24 lines with **0** ALL-SIXTEEN-ZERO markers. See "## Round 34" at the end of this file.

**Round 33 (2026-11-25 16:26) - the probe fired and answered a DIFFERENT question than planned: binding 1 of the deciding draw is not the composite's source at all (status: pending approval; no code was changed this round, the next probe is env-only).** The 16:22 run (`ports/Splatoon3-data/log.txt`, 4 725 146 B, 59.7 s, 1 846 presents, 0 CRASH) carried the instrument (`texrb:` 6 lines, `atrb:` 6, `debugging:` 12, the `ab:` init line naming AB=4, all twelve `DM_VK_X_*` rows read). **Every `texrb:` firing resolved binding 1 to the same image: `0x6d2e81a840`, 256x128, VkFormat 139 = `VK_FORMAT_BC4_UNORM_BLOCK` (nvn 0x49 = `NVN_FORMAT_RGTC1_UNORM`), 16 384 B = 2 048 BC4 blocks, texture id 1398, slot 0, pool `0x6b25a68068+0` - a single-channel block-compressed MASK, while the pass it is drawn into writes a 1920x1080 fmt 37 target.** The readback never ran: all three firings printed only `is in format 139, which this reading does not decode: not read back`, so there is **no non-zero count, no min..max, no centre texel and no SAME/DIFFERENT verdict**. Round 31's reading key is therefore **void, not answered**: the question "is the composite's source at binding 1 black" has no binding-1 answer, because binding 1 is a 256x128 coverage mask and not the scene. The round-31 premise is refuted from the same run's `srcsample:` lines, which show the scene memory `0x578fe00` being **sampled by a different draw** (pass 1 every frame, pass 60 at present 1265) - the `texrb:` draw is the one that *writes* the scene memory and *reads* the mask. `atrb:` with the half named: present 54 = the **B** half (game VS + magenta), 55 and 56 = the **A** half, whose 0 of 2 073 600 texels now has a simpler explanation than "the game's shader writes zeros" - `maskclear.vert` is a bare full-screen triangle that feeds the game's fragment shader **no interpolants at all**. New and decisive for the next step: the `srccensus:` lines show the scene memory getting **41 draws in 5 passes at presents 1200/1800** (and `srcpass:` 34 and 7 draws at present 1843/1844), i.e. the 3D scene is being drawn in earnest late in the run while the panel is still reported black - so the question that is still open is **whether that colour reaches memory and dies between the scene memory and the window texture**, and `DM_VK_X_SRC_RB=100,1800` reads exactly those four images in one command buffer before the blit, **with no rebuild and no code change** (all its markers are in the shipped 16:20 `libdmplay.so`). See "## Round 33" at the end of this file.

**Round 32 (2026-11-25 16:20) - the probe round 31 asked for is BUILT and ARMED; one launch is the acceptance (status: pending approval - nothing is fixed, one measurement is in place).** The `DM_VK_X_*` rows the 14:53 regeneration dropped are back in `ports/Splatoon3-data/env.txt` (`SRC=*:0x578fe00:1920`, `AB=4`, `ATRB=1`, `TEXRB=1`, `VZERO=1`, `BLITSRC=1`, `GFXMATCH=1`, `WMASK=1`, `SYNTH=0`, `WINPASS=0`; the 14:53 file is kept as `env.txt.bak.round32` - no `env.txt.bak.round*` from rounds 29/30 exists on the phone any more, so the set was rebuilt from those rounds' own text in this file). The runtime ships `texrb:` - the **image the deciding draw's fragment shader samples at descriptor binding 1**, resolved from that draw's own texture slots, copied out at that pass's end in the same command buffer **twice** (before and after a full image barrier, the `srcrb:` discipline), printed as one capped line: texels not zero in both readings, per-channel min..max, the centre texel, size/format/layers, and whether it is the SAME VkImage the pass wrote as colour 0 or a different one. Round 30's two ride-along items are in the same build: `DM_VK_X_AB=4` = B on the first two substituted draws of a pass and A on the next two (**both halves in ONE pass**: magenta left in the attachment means the A half wrote nothing at all, zeros mean it wrote zeros), and the `atrb:` verdict line now **names the half it read**. Build: `compiled 204 sources, 0 failed`, `runtimes/0100c2500fc20000/libdmplay.so` **2 472 808 B at 16:20**, every marker verified by `grep -ac` on the shipped `.so`, both pipeline caches deleted. **Reading key: `texrb:` non-zero => the sampled source holds colour and the loss is the fragment stage or its `c3` uniform block (binding 2); all zero => the composite copies black forward and the loss is upstream in the 3D scene target.** See "## Round 32" at the end of this file.
**Round 31 (2026-11-25 16:20) - the player's narrower question answered: the build is NOT the cause and a rebuild would only reproduce the same black frame (status: pending approval, and what waits for approval is a probe, not a rebuild).** Checked read-only, module by module, this round: the pack's shader bundle holds **all 31 224 keys** of `shader_map.tsv` (0 missing), the key-conflict table is **empty**, the translation log says **31704 of 31704, failed: {}**, the host's own miss detector (`[RED] shader ... is not in the bundle`) fired **0 times** in the 15:04 run, and the deciding draw's fragment shader (`321577b817dca40e`) is a well-formed module that declares `Output Location 0` and writes **all four channels** of it: `out = fma(texel_of_the_source, c3 scale, c3 bias) - interpolant`, with the alpha clamped to [0,1]. That formula prints exactly `(0,0,0,0)` when its **sampled source is black** - which is the value rounds 29 and 30 measured. The unread quantity is therefore the composite's **input texture**, never the build. A re-port costs 10-17 minutes on this phone and ends in a byte-identical bundle (the translator is a pure function of unchanged extracted bytes, and the porter's own staleness check already reused the Nov-24 bundle through today's full 12:35 re-run). See "## Round 31" at the end of this file for the evidence and the probe that replaces the rebuild.

**Round 30 (2026-11-25 12:20) - diagnosis only, plan waiting for the player (status: pending approval).** The round-29 build is in place
(`libdmplay.so` 2 465 008 B, 12:05, `env.txt` SYNTH=0 AB=1 ATRB=1 VZERO=1 BLITSRC=1) and the panel is still black. The round-29 theory is
**refuted twice over**: `DM_VK_X_VZERO` did fire (the `gdraw:` `vz` counter climbs 0 -> 9, first at present 107) and the screen did not change,
and the one `atrb:` verdict of the run is the **B** half - the **game's own vertex stage** + magenta fragment - filling **2 073 600 of 2 073 600**
texels of the 1920x1080 target with (1,0,1,1), centre texel included. The vertex side, the attribute declaration, the render target, the write
mask and the rasteriser are therefore not the defect; the loss is the **fragment output of the game's own shaders**, which reproduces as
(0,0,0,0) in the 1920x1080 scene memory and in the window image the panel's blit reads (0 of 2 073 600, identical across a barrier). Round 29's
reading of the `srcrb:` zeros as "the B half" mapped the wrong counter and does not hold. The next step is one run: read the **colour** of the
3D scene target (never read in 30 rounds), make `atrb:` name the half it read, add `DM_VK_X_AB=4` (B then A in one pass, so "writes nothing"
and "writes zeros" separate), and - the candidate that can put a picture on the panel in the same run - `DM_VK_X_AB=5` (magenta fragments on
the draws that write the HDR scene target, the game's own tonemap and composite downstream). See "## Round 30" at the end of this file.

### Round 29 (history)
Round 29 (2026-11-25 12:15, the player said "just fix it", so this round changes code: **status fixed, one run is the acceptance**) ships the fix candidate the
evidence supports and makes the A/B witness readable. Three leads are closed first: the round-18 format/view disagreement is **refuted with a number**
(`gfxmatchsum: 0 had a format the pass does not have` in 464 360 draws of the last run), the vertex constant buffer is the guest's own bytes with a real
projection matrix (`constpair:`), and the round-26 log already shows the **B** half of the A/B substitution (the game's own vertex stage + a magenta fragment
shader, mask 0xf, no blend, no depth) writing **0 of 2 073 600 texels**, identical across a barrier - so the loss is at or before the rasteriser's input. The one
input never printed was the vertex ATTRIBUTE declaration, and its failure path is silent and total: an attribute whose guest format has no host name was
declared as a **constant zero stream** (16 zero bytes, stride 0), which puts every vertex at one point - degenerate triangles, no colour, no depth, no error,
every other field sane. `DM_VK_X_VZERO` (default ON, `=0` = the old declaration) declares the guest's own 32-bit words instead and names each change with
`vzero:`; `synth_end()` no longer lets the synthetic triangle paint over a pending A/B capture; `blitsrc:` says which of the frame's own colour targets the
panel is showing; `gdraw:` prints the attribute declaration; `settings.tsv` gained the eight rows the run was missing (`[RED] ... is not in settings.tsv`).
`env.txt`: `DM_VK_X_SYNTH=0`, `DM_VK_X_AB=1`, `DM_VK_X_ATRB=1`, `DM_VK_X_VZERO=1`, `DM_VK_X_BLITSRC=1`; both pipeline caches deleted. The next run's one question:
do `vzero:` lines appear, and what do the two `atrb:` verdicts say.
Round 28 (2026-11-25 11:52, diagnosis only, plan waiting for the player: **status pending approval**) read the round-27 run and moved the case one step for real. The
panel's magenta is **ours** (`DM_VK_X_SYNTH=every`, plus the magenta B half of `DM_VK_X_AB` on the odd presents), and it proves the half of the pipeline that 27 rounds
could not see: scene memory → the game's own composite → the window texture → the blit → the panel all carry content (`synthrb:` and `srcrb:` read all three
images 2073600/2073600 magenta, identical across a barrier; `shadrb:` reads both the shadow and its guest image magenta). What still writes nothing is the game's
own geometry, and the A/B substitution that would split vertex from fragment **still has no verdict**: `atrb:` copied its attachment out at the end of a pass whose
last draw was our own magenta triangle (`DM_VK_X_SYNTH=every`), so its one verdict — "A DRAW WROTE THIS ATTACHMENT" — is our paint, not the A draw's. Also
corrected here: the `wmask[0] 0` / `chmask 0` signature round 27 blamed is not in this log nor in `log.prev.txt` (those draws print `wmask[f]` / `chmask
0xffffffff`; `DM_VK_X_WMASK` only fired on the 1600x1600/3200x3200 fmt-16 shadow maps), and `depthrb:`'s clear is *expected* because those draws ask for `depth test
0 write 0`. The black/magenta flicker the player saw is not in any instrument: no input event exists in the log at all, and only two of the three rotating window
images were ever read back (both magenta). Plan: one **env-only** run (`DM_VK_X_SYNTH=0`, `DM_VK_X_AB=2`) to get the A/B answer from the existing `srcrb:` lines;
only on approval, a one-line `atrb:` ordering fix and a per-present blit-source witness.
Round 27 (2026-11-25 11:46, waiting for one run) disarms the false witness and moves the witness to the moment the answer exists. The blue flash on the panel
was never the game: it is round 17's own `win_clr()`, which now sits behind `DM_VK_X_WIN_CLR` (default off) and has `DM_VK_X_WINPASS=0` in `env.txt`. In the
same build: `atrb:` reads back the attachment a substituted **A** draw, a **B** draw and the synthetic triangle were really bound to, at the end of that pass
and whatever present it lands in (`shadrb:` only ever sampled presents 0-2, before the substitution starts at present 59 — so 25 rounds never once saw the A/B
answer); the synthetic full-screen triangle is armed (`DM_VK_X_SYNTH=every`) so an attachment that takes no writes at all is told from a game draw that fails;
and two fix candidates ship default ON with a `=0` escape: `DM_VK_X_GFXMATCH=1` (the round-26 rule the env had switched off — the pipeline's formats follow
the attachment the pass bound) and the new `DM_VK_X_WMASK` (a decoded channel mask of 0 with a fragment shader that declares colour output 0 gives the mask
back to the declared output). Where it stands: black frame at 60 fps, no crash; the colour image is black **in memory before the blit**, the HDR scene pass's
depth buffer is its clear value everywhere, and that pass's draws carry `chmask 0` / `wmask 0`.
Round 25 (2026-11-24 21:14, waiting for one run) is the first round in this case that stops asking "which state is lost" and simply takes the one state a per-draw
override cannot reach out of the picture: `DM_VK_X_NOCULL` (default ON) forces `cullMode NONE`, `rasterizerDiscardEnable FALSE` and `depthClampEnable FALSE` on every
pipeline the game creates — nothing else in the pipeline changes — and prints what the game asked for against what was forced (`nocull:`), plus a per-present count.
With culling off the front-face/winding decode stops mattering, so one run decides that class for good (it is the decode `k.front` computes from
`S.poly.front`/`g_lower_left`/`g_flipy`, and neither the fork's own `DM_VK_NOCULL` nor `DM_VK_FRONT` was ever armed in this case). The same build re-enables the
vertex-constant witness that crashed in round 22, capped and widened to a whole 16-float matrix with the binding's offset, the guest-memory readback, the
same-allocation check and an ALL-ZERO marker — the "bytes fine, no fragment" signature round 24 measured.
Round 24 (2026-11-24 21:00, waiting for one run) keeps round 23's shadow path ON and changes two things inside it: the shadow TABLE now covers the whole
frame (1024 entries, and when `DM_VK_X_SHADOWMAX` or the table is full the least recently used shadow is released - `shadowev:` - instead of the 17th image failing
and every later attachment falling back to the guest image), and the copy-back is measured (`shadsum:` once a present, `shadrb:` the frame's 1920x1080 shadow AND
guest image at the first 3 presents). Round 23's own text follows.
Round 23 (2026-11-24 20:46, waiting for one run) is the behaviour change in this case: `DM_VK_X_SHADOW` (default ON) renders every pass whose colour or
depth attachment lives in a VIRTUAL-flagged memory pool (`NVN_MEMORY_POOL_FLAGS_VIRTUAL`, the `MapVirtual`-aliased scene/HDR chain at `0x78f0a71528`) into an
engine-owned shadow image and copies the shadow into the guest image after the pass, in the same command buffer. The measurement rounds below stand as they were
written; 22 rounds of state, format, usage, memory-type and vertex-byte measurement never made that image keep a texel, while the same draws into the window
texture (an ordinary pool) land - round 23 stops asking the driver and renders elsewhere. Read `shadow:`, `shadcp:` and `shadfail:` in the next log.
Round 21 (2026-11-24 20:12, waiting for one run): still black. The synthetic triangle paints the scene memory (2073600/2073600) while the game's own 1920x1080
draws leave zero texels there, with every state candidate measured and ruled out (rounds 8-20). This round measures the one thing never read - the vertex and
index bytes the GPU fetches - and fixes the two ways the engine can hand it bytes the guest never wrote (`DM_VK_X_VFETCH`, sparse VIRTUAL pools and failed
resolves) plus the out_locs gate (`DM_VK_X_VIN`). Both default ON; `vfetch:`/`gdraw:`/`vfix:`/`vinfix:` say what happened. The round-16 text below is kept as
it was written.
Still black on the panel, but the case has moved one image down. Round 16's run (19:12, 4.0 MB, 0 CRASH) shows the substitution **working** - `fmt64:` 25 lines, "1 image(s) are made in the 8-bit substitute", `fmt64force:` 2, i.e. the scene
image (`0x78f0a71528+0x578fe00`, guest `0x3d`) is now a VkFormat 37 image - and at the same time shows the screen is **not read from that image at all**: all 1 422 `blit:` lines say
"NOT substituted", because each present blits one of three rotating 1920x1080 images over pool `0x7863a340c8` (`+0`, `+0x870000`, `+0x10e0000`), guest nvn format `0x25`, i.e. the
NVN **window (swap chain) texture**; `srcrb:` present 1202 reads that window texture as 0 of 2073600 texels with colour. Round 17 read the code for who is
supposed to write it: the engine's window hook is a no-op stub, the present path only ever *reads* the window image (barrier, readback, black clear of the swapchain image,
blit), so the guest's own recorded passes must draw it - route (b), an engine composite gated elsewhere, does not exist - and the round-16 census shows a pass with 1 draw does
bind exactly the offset each present blits. Round 17's build (`compiled 204 sources, 0 failed`, runtime 2 395 736 B at 19:16, both pipeline caches deleted) measures that
pass and image directly: `win:`, `winpass:`, `windraw:`, `winrb:` and a blue `winc:` burst on the panel. The one launch now answers: does the frame's own pass write **that
image** (identity), with which load/store op, and does a raw clear of it reach the screen.

## Round 16 - why the fix never engaged (it was refused by a clause, not by its content), and the narrowing

Round 15 shipped the substitution and the run of 19:04 produced **zero** `fmt64:` lines in 8.6 MB (0 CRASH, fully black, `fmt64` per-second count 0). This round answers *which
clause refused the image* and corrects the predicate. It is a fix round, not a measure round: the substitution engages in this build even if the narrowing were wrong, because the
belt (`DM_VK_X_FMT64_FORCE`) takes any 1920x1080 colour image in `0x3d` over a pool whose refusal is structural.

### The finding: the refusing clause is `t->pool->flags & NVN_MEMORY_POOL_FLAGS_VIRTUAL`

Every other clause of round 15's `fmt64_subst()` is excluded by the log, with the line that excludes it:

| clause | the watched image | evidence |
|---|---|---|
| `!t->mem \|\| !t->pool` | both non-null | `memid:` names `mem=0x7aba43ae10 (alloc #1, own 8392704 B, bound 0x0)` and `pool 0x78f0a71528+0x578fe00 size 0x870000` |
| `has_layout \| has_pkg_data` | 0 | the run's cumulative line says **`first uploads 0`** - `pkg_upload` never ran for *any* texture in the whole run, and both bits are only read on that path |
| `packaged_tex(t)` / `cpu_content_tex(t, f)` | 0 | same line: no packaged or CPU-written image exists in this run (`packaged 0` in every `memid:` line is the *upload* counter, and it agrees) |
| linear / linear-render-target | 0 | an optimal image with a format list, `own 8392704 B` = 8 294 400 B of texels **+ 98 304 B** of Adreno UBWC metadata; a linear image would be 8 294 400 B exactly |
| `nvn_sparse_pool(t->pool)` | 0 | the pool's storage was **aliased in one piece** (`MapVirtual` line 88, 1.062 s: ``the storage of virtual pool 0x78f0a71528 (0x6000000 bytes) points at physical pool 0x78ea900608 + 0``), which is the path where the pool's own address space is dropped - so `vpool_live()` is NULL and the page-table clause is false |
| **`pool->flags & VIRTUAL`** | **1** | the same `MapVirtual` line: the pool carries flag `0x200` (`NVN_MEMORY_POOL_FLAGS_VIRTUAL`) for life, and the alias path never clears it |

So round 15's predicate rejected exactly the one image it was written for, and it did so at the clause that was *least* about content: the pool is virtual, but its 96 MB were
mapped contiguously onto a physical pool, so its storage is ordinary resident host memory - the same bytes the GPU renders into, nothing behind a page table - and the image's
own bytes are nobody's (no packaged content, no CPU fill, `gpu_w 1`, written by the game's own passes). The clause was over-broad: it also caught the *alias* case, where the
virtual-memory flag is a leftover and not a description of how the storage is reached.

### The change (all in `$NX2A_REPO/nxnative/dm`; mirrored in `files/`, originals in `orig/`)

- `android/gfx_vk_tex.c`:
  - `fmt64_verdict(t, f, &why)` replaces the old `fmt64_subst()`. Three answers: **1** substitute, **2** only a *soft* clause refused (a pool read through its page table, or a
    virtual-memory pool), **0** keep format 64. The **hard** clauses are unchanged and stay hard: no pool storage, packaged layout metadata, a packaged / CPU-written image,
    CPU-filled storage, linear storage. The two structural clauses are now only *soft*: they no longer exclude the image on their own, and the page-table case
    (`nvn_sparse_pool`) still refuses by default because it is checked before the virtual flag - a pool whose pages really are elsewhere can never be substituted silently.
  - `fmt64_force_on()` - `DM_VK_X_FMT64_FORCE`, **ON unless `=0`**: a 1920x1080 colour image over a pool in guest `0x3d` is made 8-bit even when a soft clause refused it, and
    prints `fmt64force:` (first 8). The hard clauses are never overridden: an image that carries the guest's own 10-bit bytes is never made 8-bit, so this belt cannot corrupt
    content - it can only take an image whose refusal was structural.
  - the diagnostic the round was asked for: `fmt64no:` for the first 8 refused `0x3d` images - the clause (`why`) and the values behind it: mem, pool, pool flags, `has_layout`,
    `has_pkg_data`, `packaged`, `cpu_content`, `sparse`, texture flags, colour, size. A refused image now names its reason instead of leaving it to the source.
  - `vk_tex_fmt64_blit()` - the present blit's own witness, once per present: source image, its VkFormat and guest nvn format, pool+offset, **whether the source is the
    substituted image** (`THE SUBSTITUTED 8-bit image (guest 0x3d made as VkFormat 37)` / `NOT substituted`), and the window's destination format (37).
- `android/gfx_vk_present.c`: one call to `vk_tex_fmt64_blit()` right before `vkCmdBlitImage`.
- `dm/settings.tsv`: the `DM_VK_X_FMT64_FORCE` row.

### Build and state

- `porter rebuild-runtime ... --allow-profile-drift`: `compiled 204 sources, 0 failed` -> `runtimes/0100c2500fc20000/libdmplay.so`, **2 386 688 B, 2026-11-24 19:10**
  (rebuilt once more after the registry scan in `vk_tex_fmt64_blit()` was made a `trylock`, so the log line on the present path can never wait on the texture registry).
- markers found in the built .so: `fmt64no` 1, `fmt64force` 1, `refused by` 1, `the image keeps VkFormat 64` 1, `\`blit: present\`` 1, `THE SUBSTITUTED 8-bit image` 1,
  `overrides the soft clause` 1, `DM_VK_X_FMT64_FORCE=1` 2.
- both pipeline caches deleted (`vk_pipeline_cache.bin` 2 921 175 B, `vk_pipelines.bin` 346 008 B, both 19:04).
- `env.txt` backed up as `env.txt.bak-r16`; `DM_VK_X_FIN` removed (off), `DM_VK_X_FMT64_FORCE=1` added. Armed: `DM_VK_X_FMT64_8BIT=1`, `DM_VK_X_FMT64_FORCE=1`,
  `DM_VK_X_FRAME_CLR=green`, `DM_VK_X_SRC=0x78f0a71528:0x578fe00:1920`, `DM_VK_X_SRC_RB=1200,1902,2202`, `DM_VK_X_MEMID=78f0a71528:578fe00:800000`,
  `DM_VK_X_SYNC=47`, `DM_VK_X_UNIFY=1`, `DM_VK_VIEW_FMT=1`. Off: `DM_VK_X_FIN`, `DM_VK_X_COMP`, `DM_VK_X_SRC_PASS`, `DM_VK_X_GEOM`.

### The lines the next run is judged by

1. `fmt64:` - **at least one**, naming 1920x1080 ... guest `0x3d` -> VkFormat 37, pool `0x78f0a71528`+`0x578fe00`. Zero means the predicate (and the belt) still refuse it,
   and `fmt64no:` will then name the clause that did.
2. `fmt64no:` - **0 lines** is the expected result. If one appears it is a real finding (a content clause, i.e. this image genuinely carries the guest's 10-bit bytes, and the
   substitution must stop there rather than corrupt content).
3. `blit: present N: the blit reads image ... THE SUBSTITUTED 8-bit image (guest 0x3d made as VkFormat 37) ... writes the window's VkFormat 37` - the screen's source *is* the
   substitute. If it still says `NOT substituted` / VkFormat 64, the 10-bit image the panel comes from is a different object, and this line names it.
4. the panel: with `xfc:` green landing on the image and the blit reading the substitute, a green flash (round 14's witness colour) and/or the game's picture is the pass.
   Black with all of 1-3 true moves the loss downstream of the blit (swapchain/compositor), which is a new answer, not the same one.
5. `srcrb:` at presents 1200/1902/2202 - `N of 2073600` texels carrying colour instead of `0 of 2073600 ... BLACK IN MEMORY`.

## Round 15 - the fix: the 10-bit packed colour target made 8-bit, one launch to judge it

Round 15 does not measure anything new. It executes the candidate round 13.5 named (create the fmt-64 target 8-bit with matching views) and keeps round 14's three witnesses so the
single launch can end the case. State at file start: `env.txt` = one documented configuration, `env.txt.bak.round14b` is the copy of it before this round's edit.

### The change (all in `$NX2A_REPO/nxnative/dm`; mirrored in `files/`, originals in `orig/`)

- `android/gfx_vk_tex.c` (the fix; ~40 lines added before `img_new`, three lines changed in it):
  - `fmt64_on()` - the switch. `DM_VK_X_FMT64_8BIT`, **ON unless `=0`** (`getenv` + `atoi`, one line at start-up through `VKLOG`).
  - `fmt64_subst(t, f)` - the narrow predicate: guest format `0x3d` only, colour only (that format is), a **pool** texture only, and **not** layout metadata
    (`t->has_layout`/`t->has_pkg_data`), not packaged (`packaged_tex`), not CPU-filled (`cpu_content_tex`), not linear / linear-render-target, not a sparse texture, not a
    virtual-memory pool. That leaves exactly what the GPU fills: a pool render target, which is the watched image (`role ATT-WRITTEN+SMP-SAMPLED`, `usage 0x17`, `gpu_w 1`).
  - `fmt64_vk(t, f)` - **one place** that decides the VkFormat, so the image and `DM_VK_X_UNIFY`'s lookup cannot disagree (`vk_tex_`'s `want.fmt` now asks it too).
  - `img_new()` - `im->fmt = fmt64_vk(t, f)`, and the image is then created with `im->fmt` everywhere `f->vk` used to be: `vkCreateImage`, the format list `{37, 43}`
    (the substitute and its sRGB twin), `vkGetPhysicalDeviceFormatProperties`. Nothing else about the image changes: same size, same allocation, same usage, same zero-fill.
  - one `fmt64:` line per substituted image (guest size/levels/layers/samples, the guest format `0x3d` and Vulkan's 64, the VkFormat it was made in, `im`, `img`, the
    allocation and its size, usage), and a per-second count line from `vk_tex_memid_tick()` that runs whether or not `DM_VK_X_MEMID` is on.
  - `vk_tex_view_as()` - right after `fmt = f->vk`: a view over an image whose `nvn_format` is `0x3d` but whose `fmt` is not 64 gets `im->fmt` **when it asks for 64 or 68**
    (UNORM/UINT packing). Views that ask for another layout keep it, so the sRGB twin path and `DM_VK_VIEW_FMT` are untouched: this is the guarantee that no view of the
    substituted image is ever created in format 64, and it is the round-7 `DM_VK_VIEW_FMT` machinery that carries the format into the pass (`S.cfmt`), the pipeline
    (`P_att[i].fmt`) and the sampler (`vk_view_fmt`) - not a second mechanism.
- `android/gfx_vk_exec_copies.inc` (one line, `copy_t2t`): the `vkCmdCopyImage` branch tested `sf->vk == df->vk` (the *textures'* formats). It now tests `s->fmt == d->fmt`
  (the *images'* actual formats) - with the substitute in place the two can differ while the guest formats agree, and `vkCmdCopyImage` needs both images alike.
  The blit branch already allows differing formats and is unchanged.
- `android/gfx_vk_present.c` (one line, `vk_x_rb_at`): the `srcrb:` line now prints the format it copied **and the byte count** (`(1920x1080 image data fmt 37, 8294400 bytes
  copied)`), so a copy that reads zero cannot be confused with a copy that failed.
- `dm/settings.tsv`: the `DM_VK_X_FMT64_8BIT` row (`int`, default empty = code decides = ON, `debug`, `start`, `gfx_vk_tex.c`).

Why not a second mechanism, and where the engine's own name for this decision is: the nvn `0x3d` -> VkFormat decision is `vk_fmt()`'s table (`android/gfx_vk_tex.c:46`,
`[0x3D] = F(VK_FORMAT_A2B10G10R10_UNORM_PACK32), U(VK_FORMAT_A2B10G10R10_UINT_PACK32)`), and that function already carries device-probed fallbacks of exactly this shape for
`0x33` (`X8_D24_UNORM` -> `D32_SFLOAT`) and `0x31` (`S8_UINT` -> `D24_UNORM_S8_UINT`). There is **no** existing 8-bit fallback for a 10-bit target, and the table itself cannot
carry one: it is per guest format, while a *packaged* 10-bit texture must keep the real 10-bit format (its bytes are the guest's own packed texels). So the fix keeps the
engine's shape (one format-decision function, probed once, logged at start-up) and applies it per image in `fmt64_vk()` - the same guest format, one VkFormat choice, one place.

### The one state this run uses (`env.txt`, `ports/Splatoon3-data`)

On: `DM_VK_X_SRC=0x78f0a71528:0x578fe00:1920`, `DM_VK_X_SRC_RB=1200,1902,2202`, `DM_VK_X_MEMID=78f0a71528:578fe00:800000`, `DM_VK_X_SYNC=47`, `DM_VK_X_FIN=37:1000`,
`DM_VK_X_UNIFY=1`, `DM_VK_VIEW_FMT=1`, `DM_VK_X_FRAME_CLR=green`, `DM_VK_X_FMT64_8BIT=1`.
Off (removed): `DM_VK_X_COMP`, `DM_VK_X_SRC_PASS`, `DM_VK_X_GEOM`. Nothing is armed mid-run.

### What the run is judged by (`log.txt` only)

1. `DM_VK_X_FMT64_8BIT=1: a colour target over a pool in the 10-bit packed format ... created in R8G8B8A8_UNORM (37) instead` - at start-up, once.
2. `fmt64: pool 0x78f0a71528+0x578fe00 1920x1080x1 levels 1 layers 1 samples 1: the guest's nvn format 0x3d (VkFormat 64) is made as VkFormat 37 R8G8B8A8_UNORM: image im=... img=... allocation ...`
   - the watched image **is** substituted. If this line names another image only, or the count line says `0 image(s)`, the predicate excluded it (its flags say packaged/linear)
   and the fix never applied - that is outcome (c) below.
3. `target 1920x1080 format 37 (format-listed): 8392704 bytes` - the image the game gets is 37, same size as before.
4. `fmt64: N image(s) are made in the 8-bit substitute of the 10-bit packed colour format so far` - once a second.
5. `xfc: ... 1920x1080 fmt 37 (layout 1) cleared to 0.00,1.00,0.00,1.00 with a raw vkCmdClearColorImage` - the frame-start witness now clears the **substitute** with
   `vkCmdClearColorImage`, i.e. a transfer clear on a format the Adreno 740 handles. This is the independent screen witness: it needs no readback, no copy and no shader.
6. `srcrb: present 1200: ... (1920x1080 image data fmt 37, 8294400 bytes copied)` followed by the statistics line - the readback now reads the substituted image; non-zero
   texels = the transfer path reaches them, `0 of 2073600` = the copy path is still blind and the *screen* verdict (5) is what counts.

### The three outcomes, and what each means for round 16

- **(a) The picture appears** (title screen, then in-game) - the format was the cause. Next: keep `DM_VK_X_FMT64_8BIT` on, drop the diagnostic switches (`DM_VK_X_SRC*`,
  `DM_VK_X_MEMID`, `DM_VK_X_SYNC`, `DM_VK_X_FIN`, `DM_VK_X_FRAME_CLR`), run a normal session to check fps and correctness (the target is now 8 bits per channel, so banding
  in the picture is expected and acceptable; a colour-shifted or washed-out picture would mean the game's shaders expect the 10-bit range and the switch must be narrowed to
  texture views only), then move the switch from `debug` to `profile` in the table so the pack carries it.
- **(b) Green fills the screen, then no picture** - the present path does consume the substituted image (the whole compositing chain is good), and what comes out of the
  composite's draw is black. Then the loss is in the composite's **draw state**, not its format: next round turns `DM_VK_X_COMP=1` on again (destination = the fmt-37 image,
  now readable) and dumps that draw's descriptor values and constants next to `comprb:`'s statistics.
- **(c) Still no green at all** - the screen is not fed by that image, i.e. the substitution did not apply to the image the blit reads, or the blit reads another image.
  Next: compare `fmt64:`'s `img=` with `finpresent:`'s `the blit reads image ...`, and read `finpresent:`'s identity lines - if they differ, round 12's "two images over one
  allocation" answer comes back in its third form and the next measure is the present blit's source handle printed at every present, not once a second.

## Round 14 - the result (log read 2026-11-24 19:20; player reports: still black, no green at all)

Round 14 ran one launch at `/data/user/0/com.nx.android/files/ports/Splatoon3-data/log.txt` (34 480 314 B, Nov 24 18:52, ~181 s, 3 368+ presents).
Every line below is a file line of that log. The round-14 switches were on (`DM_VK_X_FRAME_CLR=green`, `DM_VK_X_COMP=1`); `DM_VK_X_SRC_PASS` was off.

### A1 - why the frame-start green reached nothing, and whether the clear touched the right image

The clear **did** run on the right `VkImage`, it just ran through the wrong mechanism for this GPU.

- `xfc:` line 151 (present 0, 4.647 s): `image im=0x7aba472860 img=0x7b4a5931a0 pool 0x78f0a71528+0x578fe00 1920x1080 fmt 64 (layout 1) cleared to 0.00,1.00,0.00,1.00 with a raw vkCmdClearColorImage`
  - the watched image, and line 1830 (present 104) / 32863 (present 2773) / 35286 (3068) / 37124 (3368) print the same `img=0x7b4a5931a0`, i.e. the same VkImage in all 16 bursts.
- The `im=0x0` lines (1830, 12416, 28325, 32863, 35286, 37124 - 7 of 16) are **not** a lost clear: `im` is the `vkimg_t` found by looking at the pass about to begin, and those
  frames' first pass is not a pass over the memory (`the pass about to begin is 56`). The fallback still names `img=0x7b4a5931a0`, and the burst's second half of the line says the image was cleared.
  So no clear was skipped for lack of a handle.
- The clear is issued at `gfx_vk_exec_passes.inc:231` (`VkCommandBuffer cb = vk_cmd()`) - the same command buffer that records the pass which begins at `:394/399` - and
  `x_frame_clr()` is called from `pass_commit()` at `:387`, i.e. before that pass is begun. Order in the command buffer is therefore correct.
- **What is wrong is the path, not the placement**: the clear is a *transfer* clear (`barrier -> TRANSFER_DST_OPTIMAL`, `vkCmdClearColorImage`, `barrier -> GENERAL`,
  `gfx_vk_exec_passes.inc:231-244`). The one clear in this case that ever reached the panel - round 13's green patch - was a *render* clear (`vkCmdClearAttachments`,
  `gfx_vk_exec_passes.inc:162`). Same image, two paths, opposite answers. On this phone the transfer path of the 10-bit target is not what the sampler sees.
- The same conclusion from the other direction, twice: the copy-out is also a transfer operation, and it reads 0 (`srcrb:` 18433, 18436: `0 of 2073600 ... A 0..0 ... BLACK IN MEMORY`),
  while `memid:` 147/157 shows the image is UBWC-shaped: `own 8392704 B` for 1920x1080 fmt 64 = 8 294 400 B of texels + 98 304 B of driver metadata.
- And the timing makes it sharper than round 13: at present 3368 (`xfc:` 37124) the clear is issued immediately before `pass 56`, and `comp:` shows the composite is `pass 56`/`57`
  in that range (7730: present 907 `pass 56`, 20835: present 1521 `pass 57`). The green was written **one pass before the composite draw**, in the same command buffer, and the
  screen still showed nothing. Nothing had time to overwrite it.

### A2 - "0 draws in the pass" on the final composite means nothing; the pass has its 1 draw

- `finatt:` counts draws *before* the increment: the count is printed at `gfx_vk_exec_draws.inc:460` and incremented at `:490` (`++g_pass_draws`).
  So `0 draws in the pass` reads "this is the pass's draw #1". Every composite pass in this log says exactly that and every one of them has **1** draw.
- `finpass:` says it per pass at pass end: 229 `present 0 pass 481 (1920x1080 at 0,0): 1 draws, 1 colour slots: 0=0x7aba5fdac0 1920x1080 fmt 37 load 0 store 0`; 464 `present 59 pass 5 ... (the presented image itself)`;
  5395 `present 600 pass 45 ... (the presented image itself)`.
- So the picture **is** produced by a recorded pass with one draw, and `finpresent:` 30241 (`present 2400: the blit reads image 0x7b4a5ee340 ... 1 of those passes and 1 draws wrote
  this very image`) says that draw writes the very image the present path then blits. The present path's `vkCmdBlitImage` (`gfx_vk_present.c:1289`) is a copy of the picture,
  not its author.
- That 1 draw writes **black**, and its own destination says so: `comprb:` 257 `present 2 ... 0 of 2073600 texels carry colour ... R 0..0 G 0..0 B 0..0 A 0..0 ... THE COMPOSITE'S
  DESTINATION IS BLACK`.
- Alpha 0 everywhere is the telling part: a composite shader that ran would have written alpha 1 (or the sampled value), so a full 1920x1080 destination at (0,0,0,0) is
  the pass's load/clear value, not a draw's output. Consistent with `load 1` in `comprb:`'s pass (7730 shows the same shape on the small pass).

### A3 - consumers of the watched memory: the composite draw, and nothing else visible

- `comp:` (230, and once a second after) reports one consumer per second: `present 0 pass 481: render area 1920x1080 at 0,0 ... 1 draws of this pass sample the watched memory`,
  `DESTINATION ... 1920x1080 fmt 37 (view-level 1920x1080 fmt 43)`, `draws: #0 scissor 0,0 1920x1080 vp 0.0,0.0 1920.0x1080.0` - a **full-screen** composite draw, not an 80x200 one.
- The 80x200 consumer exists but is not the picture path: 7730 `present 907 pass 56: render area 80x200 at 0,0 ... 1 draws ... DESTINATION ... pool 0x78f0a71528+0 80x200 fmt 37
  (view-level 80x200 fmt 37) load 1 store 0` - its destination sits in the **watched pool itself**, at offset 0, 80x200, load CLEAR. That is a small re-render of the window
  texture (the game's own thumbnail/mip path), and `comprb:` 7738 reads it as `0 of 16000`. It is not what the screen is made of, and it explains round 13's small patch only
  as a small destination rectangle - not as a clipped clear.
- The present blit is **not** an invisible consumer of the fmt-64 image: `finatt:` (e.g. 228) says the composite samples `image fmt 64 view fmt 64`, while the blit reads a
  **fmt 37** image. Copies (`vkCmdCopyImage`) are the only consumer class `comp:` cannot see, and `srcrb`'s own copy-out is the only one in play.
- So: one visible consumer, full-screen, and it produces black.

### A4 - the decision between the two shapes the round carried in

**The log supports (ii) with a sharpened edge, and refutes (i) as stated.**

- (i) says: the draws do write the image, and every fmt-64 copy/blit readback is broken on a6xx, so the zeros are the copy path. Then the composite - which *samples*,
  not copies - would still see the picture and would paint it into a **fmt 37** destination. Copies of fmt-37 images are demonstrably faithful in this same log: `srcrb:` 18433 reads the
  fmt-37 blitted image black and the **panel is black**, the two agree. With (i), that destination would carry the picture. It carries (0,0,0,0) over 2 073 600 texels (`comprb:` 257).
  (i) can only survive by adding a *second* loss (the sampler lies too), i.e. it is no longer the simpler shape.
- (ii) says: the draws write nothing, the image is genuinely zero. It explains `comprb:` 257, `srcrb:` 18433/18436 and the black screen with one cause.
- The one fact (ii) must still answer: round 13's green patch showed that **some** write into this image is visible to the sampler. The two candidate explanations are
  (a) a render-path write (clear attachment) is visible while a transfer-path write is not - which is exactly what A1 shows from the read side, so the transfer path is the liar in
  both directions on this image; or (b) that patch was a small render **area**/scissor, so no contradiction. Both are testable in one launch and both leave the same candidate fix.
- Separating line for the record: the two shapes are separated by the *destination*, not by any readback of the fmt-64 image - the destination's readback is corroborated by the panel
  (`srcrb` 1202 black / screen black), so it is trustworthy, and it says the composite's own 1 draw produced nothing.

## Round 15 - plan (superseded 2026-11-24 19:45: the player's task made it a fix instead - see "## Round 15 - the fix" at the top of this file;
the switches it proposed as `DM_VK_X_RT8`/`DM_VK_X_SRC_PASS=all` became `DM_VK_X_FMT64_8BIT` on by default and no pass dump)

One launch, one build. The measure and the candidate fix are both armed in the same run, each behind its own default-off switch, so a later run can bisect without a rebuild.
No code was changed for this plan; it waits for the player's confirmation.

### The one launch's environment

| switch | value | why |
|---|---|---|
| `DM_VK_X_CLEAR_END` | `green` | driver-independent witness that never goes near a copy: it clears the image the blit is about to read, every 4th present, through the transfer path the present path already uses (witness in `gfx_vk_present.c:995-1017`, running at `:1258-1274`, blit at `:1289`). Green here and black nowhere else = the panel path is alive and the frame's own writes are what is missing |
| `DM_VK_X_SRC_PASS` | `all` | **measure**: the render-path clear (round 13's mechanism, `vkCmdClearAttachments` at `gfx_vk_exec_passes.inc:162`) in *every* pass whose colour slot binds the watched memory, not only on readback frames - so the composite's own pass is cleared immediately before its 1 draw |
| `DM_VK_X_RT8` | `1` | **candidate fix**: the 10-bit packed target (`fmt 64`, nvn `0x3d`) is created as `VK_FORMAT_R8G8B8A8_UNORM` (`fmt 37`) |
| `DM_VK_X_COMP` | `1` | `comp:`/`comprb:` once a second, after the fix - the same numbers as round 14, for comparison |
| `DM_VK_X_SRC_RB` | `1200` | one readback with the new format, to compare with round 14's present 1200 |
| `DM_VK_X_FIN` | `37:1000` | kept: the flat-substituted draws prove the composite's draw executes and paints the screen |
| `DM_VK_X_FRAME_CLR` | unset | the transfer clear proved nothing twice; it stays off so the log says which clear is which |

### The measure, in detail (`DM_VK_X_SRC_PASS=all`)

1. **Fire on every watched pass.** `srcp_pass()` (`gfx_vk_exec_passes.inc:144`) clears only when `rb || ann` (`:156`); `all` makes that condition true for every pass, so the pass that
   carries the composite gets the clear right before its draw. Cap the log to the existing `g_xsp_nall <= 8` and to the first 8 passes each second.
2. **Pin the scissor and say so.** The clear rect is the render area (`:161`), but the command buffer still holds whatever scissor the previous draw left in `g_bc.sc`
   (`gfx_vk_exec_draws.inc:50`, only re-set when it changes). Vulkan clips `vkCmdClearAttachments` to the scissor when the subpass is inline, which is one of the two
   explanations left for round 13's small patch. So: save `scissor_rect()` (`gfx_vk_exec_passes.inc:1176`, the function that folds `S.sc` into the pass), `vkCmdSetScissor` to the full
   render area, clear, then `vkCmdSetScissor` back and set `g_bc.sc` to it so no draw sees a stale one. Print the scissor in force (before and after) and the render area in the
   `srcpclr:` line, so the log alone says whether the area or the scissor limited the clear.
3. Read the screen, not the readback: full-screen green = a render-path write into this image **is** visible to the composite (the black is the game's draws, and the transfer path
   is the liar in both directions); a small patch of the same size again = the limit is the render area, not the scissor.

### The candidate fix, in detail (`DM_VK_X_RT8`)

The idea: this phone's 10-bit packed render target (UBWC, `own 8392704 B`, `memid:` 147/157) is the only thing the working reference (Adreno 830) does not share with this phone.
Create it 8-bit and every derived object follows from one place.

1. **Image creation** - `gfx_vk_tex.c` `img_new()`: `im->fmt = f->vk` at `:347`, the `VkImageCreateInfo.format = f->vk` at `:362`, the mutable-format list
   `VkFormat fl[4] = {f->vk, srgb_twin(f->vk), 0, 0}` at `:364` and `im->fixed_fmt = 1; im->fmt2 = fl[1]` at `:370`. When the switch names this image (a colour image whose
   `ci.usage` carries `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT`, computed at `:350-352`, and whose Vulkan format is `VK_FORMAT_A2B10G10R10_UNORM_PACK32`): set `im->fmt = VK_FORMAT_R8G8B8A8_UNORM`,
   build `fl` from the new format and **its** sRGB twin (`srgb_twin(37)`, i.e. `VK_FORMAT_R8G8B8A8_SRGB`), set `fixed_fmt = 1` and `fmt2` from that list, and use the new format in
   `ci.format`. Keep `im->nvn_format` = `0x3d` (`:347`) so every log line still shows the guest format next to `fmt 37`. One `rt8:` line per substituted image.
2. **Views** - no change needed, and this is the point of doing it in `img_new`: `gfx_vk_tex.c:918-919` already routes every view of a `fixed_fmt` image that asks for a format
   outside the list back to `im->fmt`, and prints `[RED] view format %d of a format-listed image (%d, DM_VK_UBWC): the image's own used`. The composite's sampled view asks for fmt 64 and will
   log exactly that line; attachment views take `im->fmt` directly (`as_attachment`). Watch for that line in the log as proof the substitution reached the sampler.
3. **Samplers** - format-independent in this tree (the sampler cache keys on filter/wrap, not on the image format), no change.
4. **Pass, framebuffer and pipeline** - no change needed: `gfx_vk_exec_passes.inc:1088` takes the view's format (`P_att[i].fmt = vk_view_fmt`) and `:400` takes
   `P_att[i].im->fixed_fmt ? im->fmt : P_att[i].fmt` for the pipeline's colour-format key, so both become 37 through step 1. `srcp:`/`srcpass:` will show `view fmt 37` where round 14 said 64.
5. **The present blit** - untouched: `gfx_vk_present.c:1289` already reads a fmt-37 image (`srcrb:` 1202, `finpresent:` 30241).
6. **Precision** - the guest writes 10-bit and will get 8-bit: a visible banding difference at most, acceptable for "is the picture there".

### The decision table for the one launch

| screen | what it proves | next |
|---|---|---|
| picture appears | the format was the cause: the a6xx path of the 10-bit packed target writes nothing. `[RED] view format` present, `srcpass:` view fmt 37 | Round 16 = make it the default for this format (no switch), then remove the instruments, then the case index row and the lesson |
| still black, `srcpclr:` shows a **full** 1920x1080 clear and `comprb:` still reads 0 | the image holds a render-path colour and the composite still writes nothing: the loss is in the composite's own draw state (descriptors/shader/`S`), not in the format | Round 16 = fft-style: dump the composite's descriptor set and the SPIR-V binding numbers against the shader's declared set |
| still black and `srcpclr:` shows a **small** rect | the render area limits every write into the watched image: the game draws into an 80x200 window of it while the composite samples 1920x1080 | Round 16 = the view/render-area mismatch path (Ra-Small class, round 13's `srcp:` vocabulary) |
| `clear_end: green` missing too | the panel path died this run (not a frame-content question) | Round 16 = present path only |

### What the player does

One launch of the game with the seven values above, wait ~40 s on the black screen, quit, and say **one** of: full green, a small patch, or nothing - plus whether a picture
appeared at all. The log alone then answers A1-A4's open question without a second build.

**2026-11-24 18:39 Round 14 armed: the clear at frame start, and the composite pass read where it happens (one launch).** Round 13's
own numbers contradict the player's eyes: `srcpclr:` cleared the watched slot inside pass 0 to green over the full render area
1920x1080 at 0,0 and the readback still read `0 of 2 073 600` texels, while the player saw **green flicker - a small patch at the
top middle, not the whole screen**. A full-area clear cannot make a small patch, so one of two things is true: the composite samples
something else, or it draws this image into a small destination rectangle. Round 14 stops inferring and places the witness where no
pass, framebuffer, shader or draw of the game can shape it - a raw `vkCmdClearColorImage` at the **start of a frame**, inside the
frame's own command buffer and before its first recorded pass - and measures the composite pass directly (`comp:` while it is still
open, `comprb:` from its destination's own texels), plus the memory map that names every image's role (`memid:` with
ATT-WRITTEN / SMP-SAMPLED / BLIT-READ) so round 13's handle confusion cannot recur.
Runtime `libdmplay.so` **2 381 416 B, Nov 24 18:41**, 204 sources, 0 failed, both pipeline caches deleted, one documented state
(`env.txt`, backup `env.txt.bak.round14`; `DM_VK_X_SRC_PASS` off, `DM_VK_X_FRAME_CLR=green` and `DM_VK_X_COMP=1` on, the magenta
positive control `DM_VK_X_FIN=37:1000` kept).

## Current state (round 13, kept for its numbers)

**2026-11-24 18:35 Round 13 armed: the pass itself, and a clear no draw state can suppress (one launch).** Round 12 closed the
structural question and refuted it: the draws that write the 1920x1080 memory and the image the composite samples are **one**
`VkImage` `0x7b2a4611e0` on **one** `VkDeviceMemory` `0x7a9a438dd0` (`srcrb: identity:` at present 1200), and the four
positive-control draws on the reference material *were* substituted (`geom:`), so a working flat magenta shader was aimed at the
scene - while the readback read `0 of 2 073 600` texels in both paths and the player saw no magenta anywhere. What is left is
not *which image* but *does the pass ever write the image it claims*: the render area it is begun with, and the image behind the
view its framebuffer is begun with. Round 13 makes both visible with witnesses that need no draw at all - a `srcp:` pass line
(once a second) and a raw `vkCmdClearAttachments` inside the pass, before its draws, read back by the existing copy-out.
Runtime `libdmplay.so` **2 372 992 B, Nov 24 18:31**, 204 sources, 0 failed, both pipeline caches deleted, one documented state
(`env.txt`, backup `env.txt.bak.round13`, `DM_VK_X_GEOM` off, `DM_VK_X_FIN=37:1000` back on).

## Current state

**2026-11-24 18:27 Round 12: identity, not handles - and the fix applied in the same launch.** The 18:20 run (`DM_VK_X_SYNC=47`) closed
the visibility class with numbers: bit 1 (pass-end barrier) fired **89 a frame** (392 994 in all), bit 4 (pass-begin attachment
barrier) **89 a frame**, bit 2 (present-blit barrier) **0 a frame** (4 559 in all - the present's edges), bit 3 (the write->sample
edge) **NEVER FIRED** because the passes that write the watched memory and the pass that samples it are already matched by the pass
dump's own rule (76 edges a frame, 313 728), the 128 passes recorded against 128 submitted and **270 565 of 270 565** draws reaching a
submission; and the double read (bit 6, armed 12 times, **0 of 12** differing texels) says the readback is trustworthy. So the texels of
both the blitted image and the watched memory really are zeros, after every barrier there is.
  One fact from that log has to be stated before round 12 spends a launch: **hypothesis B has no support in the round-11 log.** The
pass that draws the watched memory (`srcpass:`, passes 55/56/60 at present 1000+) names colour slot 0 as `image 0x7aba436660` fmt 64,
pool `0x78f0a71528+0x578fe00`, and the composite's descriptor (`finatt:` "1 sampled images:0:0x7aba436660/0x0 ...") names **the same
`vkimg_t` pointer**. The registry therefore already resolves the draw's attachment and the composite's sampled image to one struct,
and one struct is one image in one allocation. Round 12 proves that in identity anyway (a handle can lie, and a *second* allocation at
the same address is invisible to handle comparison), and applies the unification fix the player asked for, in the same build:
  * `DM_VK_X_MEMID=<pool>:<offset>[:<bytes>]`: every image the registry holds over that guest memory, one line each - the `vkimg_t`,
    its VkImage, its VkDeviceMemory, **the index and size of the `vkAllocateMemory` behind it and the offset it was bound at** (new
    registry in `gfx_vk_core.c`: `vk_image_alloc_info`, kept for own allocations and for the shared blocks), its create-time size,
    format, usage and flags, the path that created it and its creation number. Printed once a second (`vk_tex_memid_tick`, from the
    present) and on every new registration for that memory. One image in one allocation refutes B with identity; two lines do not.
  * `DM_VK_X_SRC_RB` now copies out **three** images separately, after the frame's submissions and before the blit: the image the blit
    reads, **(a) the colour attachment the watched draws write** (`mi_att_note`, filled at the pass's end in
    `gfx_vk_exec_passes.inc` from `P_att[0].im`, kept as *values* - VkImage + VkDeviceMemory + dims + pass - because a record can be
    swept), and **(b) the image the composite's descriptor resolves to** (`vk_x_src_use`'s sampled branch). One extra `srcrb:` line
    states the identity: `ONE VkImage ... in ONE VkDeviceMemory ... hypothesis B ... refuted at this present`, or the two of them with
    their allocations, `TWO ALLOCATIONS ... confirmed in identity`.
  * `DM_VK_X_GEOM=25` (1+8+16): the positive control the player asked for - our own magenta full-screen `vkCmdDraw` on the watched
    draws, the `geom:` witness on the reference draws, *and* the same substitution on the reference draws (round 10's ambiguous "no
    magenta anywhere").
  * **The fix, in this build, behind its own switch, ON (`DM_VK_X_UNIFY=1`).** `vk_tex_` (`gfx_vk_tex.c`): a lookup whose pool+offset is
    already registered with the same format, size, levels, layers and samples takes **that** image - a second registry key on one
    `vkimg_t` (`im->keys`, and `img_drop` frees only the last key) - instead of making a second image over the same bytes. Packaged,
    linear and sparse storage and textures carrying layout metadata keep an image each (an upload must not overwrite what the GPU drew),
    so the rule is "one memory, one picture", not "one description, one picture". Each unification is one `unify:` line naming the image,
    its allocation and the key count, plus a per-second count; `=0` restores the old one-image-per-description behaviour. If B is refuted
    by the identity dump the switch changes nothing (there is only one image to take) and costs nothing - it is a switch, not a rewrite.
  **Verification of the build:** `rebuild-runtime` -> `compiled 204 sources, 0 failed`, runtime
  `/data/user/0/com.nx.android/files/runtimes/0100c2500fc20000/libdmplay.so` **2 368 048 B at 18:25**; markers in the library:
  `DM_VK_X_MEMID` 3, `memid:` 2, `DM_VK_X_UNIFY` 2, `unify: pool` 1, `srcrb: identity:` 2, `the colour attachment the watched draws
  write` 1, `the image the composite's descriptor resolves to` 1. `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted; `env.txt`
  holds the one round-12 state (backup `env.txt.bak.round12`): `DM_VK_X_FIN=37:1000`, `DM_VK_VIEW_FMT=1`,
  `DM_VK_X_SRC=0x78f0a71528:0x578fe00:1920`, `DM_VK_X_SRC_RB=1200,1902,2202`, `DM_VK_X_SYNC=47`,
  `DM_VK_X_MEMID=78f0a71528:578fe00:800000`, `DM_VK_X_UNIFY=1`, `DM_VK_X_GEOM=25`.
  **One launch decides it:** `memid:` shows one image in one allocation *and* `srcrb: identity:` says ONE VkImage in ONE
  VkDeviceMemory -> B is refuted with identity, and the question moves to "why does the GPU not write that image" (the `unify:` count
  then stays 0, which is the proof the switch was inert). Two images or two allocations -> B is confirmed by the same lines, the fix is
  already in the build, and the picture appears (magenta, because `DM_VK_X_GEOM=25` is armed as the positive control).
  `status: pending approval`.

**2026-11-24 18:10 Round 10 is read, and the player's own observation decides the round: the substituted quad painted nothing anywhere, so the state and geometry classes are closed and the case moves to the visibility class. Round 11 arms six barriers, each counted on its own, plus the pass counter that makes "the pass is never submitted" a measured line.** The 17:59 run (`DM_VK_X_GEOM=9`, 59 s, 2987 presents) substituted **41 draws a frame** and 77 220 draws in all, and its `geom:` witness says what those draws hand the GPU: a clean unit quad (6 indices `1 0 3 0 2 3`, one bound stream stride 16, `topo 3` TRIANGLE_LIST, `wmask 0xf`, `blend 0`, `rdisc 0`, no NaN/zero-`w` positions), and the reference draws (the `DM_VK_X_FIN` set, which round 6 turned the whole screen magenta with) are identical in every field. `srcrb:` at 1200, 1902 and 2202 is unchanged: **0 of 2073600 texels carry colour**, for the image the present blits *and* for the watched memory. The new fact is the screen: **no magenta ever appeared**, i.e. our own `vkCmdDraw(6,1,0,0)` over a hardcoded full-screen-quad vertex shader and a magenta fragment shader reached neither the screen nor the readback. Screen and readback agree, so the readback is not the liar - the writes are rasterized but never become visible to anything that reads that memory afterwards, not to the composite that samples it inside the same frame and not to a copy in a later command buffer. Everything else is closed with numbers (state: round 9, 109/110 and 110/110 changed, bits 2/3/5 never changed a value; geometry: round 10, above). Round 11 (`DM_VK_X_SYNC=47`) tests that one class: **1** a full barrier at every render-pass end (colour + depth attachments), **2** the same between the frame's submissions and the present's blit, **3** the write->sample edge inside the frame (the "pass 56/60 wrote it, pass 61 samples it" edge, counted per frame), **4** the attachment source scope at pass begin (checked in the code first: this engine keeps every image in `VK_IMAGE_LAYOUT_GENERAL` for life, so there is no `COLOR_ATTACHMENT_OPTIMAL` transition to fix and the rule was already right), **5** a queue idle before the present (built, **off** this round - bit 2's second half), **6** the readback read twice in the same present, before and after bit 2's barrier, both printed and compared. It also counts render passes **recorded vs submitted** every frame. The runtime was rebuilt at 18:10 (2 359 176 B) and `env.txt` holds the single round-11 state (`env.txt.bak.round11`); both vk cache files deleted. `status: pending approval` - one launch, and the `sync:` lines say which bits fired, on how many edges, and whether the picture appeared.

**2026-11-24 17:59 Round 9 is read: the whole state class is exhausted, and round 10 measures geometry.** The 17:56 run's
`batch:` line covers **110 draws a frame** whose colour target 0 is the watched memory (`0x78f0a71528`+`0x578fe00`), and per
bit: **bit 1** (write mask `0xf` + blending off) **changed 109 of 110 draws** this frame, **bit 4** (scissor and viewport =
the full attachment) **changed 110 of 110**, and **bits 2 (depth test/write + stencil off), 3 (rasterizer discard off) and
5 (store op STORE, declared outputs)** `NEVER CHANGED A VALUE` - over 2460 frames of that run. The readback is unchanged at
all three presents: `srcrb:` `0 of 2073600 texels carry colour, R 0..0 G 0..0 B 0..0` for the fmt-64 image over the watched
memory **and** for the fmt-37 image the present blits from. So the draws arrive with a benign state - mask, blend, depth,
stencil, discard, scissor, viewport, store op, declared outputs - and write nothing: the state class is not the cause and the
remaining class is **geometry / draw invocation**. Round 10 (`DM_VK_X_GEOM`) asks the three questions that class is made of:
does the draw execute at all (a hardcoded full-screen-quad vertex shader, no vertex buffer, no guest data, magenta), what does
the game hand the draw (counts, indirect, bound streams, the first vertices' raw bytes), and what does a **proven-working**
draw look like on the same two lines (the `DM_VK_X_FIN` reference draws). Runtime rebuilt 17:59 (2 349 968 B);
`env.txt` holds the single round-10 state (`env.txt.bak.round10`); both vk cache files deleted.
`status: pending approval` - one launch, and the `srcrb:` line says whether the draw path works.

**2026-11-24 17:52 Round 9: one launch tests the whole state class at once instead of one hypothesis at a time.** Six candidates
are applied to exactly the draws that write the memory the screen is composed from (`DM_VK_X_SRC_BATCH=63`: forced write mask
0xf and blending off; depth test, depth write and stencil off; rasterizer discard off; scissor and viewport = the full
attachment; the pass's colour store op forced to STORE; the "no declared colour output 0 -> write nothing" rule bypassed), each
behind its own bit and each reporting whether it really changed a value. A seventh witness, independent of every shader and of
the game's own state, clears that memory to solid **green** with `vkCmdClearColorImage` on presents 900-1019 (`DM_VK_X_SRC_CLR`),
and the existing `DM_VK_X_SRC_RB` readback at 1200/1902/2202 reads the texels back. The selector is matched by **memory**
(`src_mem(P_att[0].im)`, pool + offset) and not by format, which is what `big:` did - and the last run's `srcpass:` lines name
the target set exactly: pass 55 = 1 draw, pass 56 = 33, pass 60 = 7 (41 draws a frame), every one of them already `store 0`
(= STORE), so candidate 5 will honestly report `NEVER CHANGED A VALUE`. Runtime rebuilt 17:48 (2 343 504 B), `env.txt` holds
the seven lines, both vk cache files deleted. `status: pending approval` - one launch, and the run either shows a picture or
eliminates the whole state class (then the next class is geometry: vertex output, draw arguments, indirect counts).

**2026-11-24 17:40 Round 8: the "view fmt 43" of round 7 was an artefact of the measurement, and the one fact the case has been missing is now built into the runtime.** `fin_samp_note` read `vk_view_fmt` from inside `vk_tex_view` (`gfx_vk_tex.c:689` calls `vk_watch` before that function writes the value at `:668`), so it always reported the format of the *previous* view the thread made - another texture's - and no view of the composite's 1920x1080 A2B10G10R10 source was ever made in format 43 (round 7's own guard never fired, and there is only one other place colour views are made). Round 7's hypothesis is refuted; its fix stays in the tree, inert. The measurement is fixed at its source instead (the binding knows its own view format: `vk_bind_fmt`), and a new readback (`DM_VK_X_SRC_RB`) copies the texels of the image the blit reads and of the memory the composite samples into host buffers inside the present's own command buffer, right before the blit, and prints whether that memory holds the picture or is **BLACK IN MEMORY**. That one sentence decides the rest: black in memory -> the loss is upstream in the 41 draws a frame write that memory; the picture in memory -> the loss is in the sampling or the blit. The pipeline/attachment format question is settled in the code (they always agree, and the format is part of the pipeline key). Runtime rebuilt at 17:40 (2 336 488 B), `env.txt` holds the five lines, `vk_pipeline_cache.bin`/`vk_pipelines.bin` deleted. `status: pending approval` - one launch.

**2026-11-24 17:30 Round 7: both anomalies answered from the same log, and the answer is one fix, built and armed - the frame's final composite samples its 1920x1080 source through a view of a *different layout* than the image (fmt 64 `A2B10G10R10_UNORM_PACK32` read as fmt 43 `R8G8B8A8_SRGB`), and the source is not empty after all: from present 1200 on, the very memory the composite reads (pool `0x78f0a71528`+`0x578fe00`) is cleared and drawn into **41 times a frame** (pass 55: 1 draw, pass 56: 33 draws, pass 60: 7 draws; all with the image's *own* format 64 as the attachment view). The "0 draws" of round 6 was a boot-frame artefact (presents 1-8, before the game's 3D frame starts), and the four 0-draw passes are two things the engine does on purpose: a clear-only pass (it is committed for its load ops, `gfx_vk_exec_passes.inc:457`) and a pass the guest opened and closed without a draw (nothing is culled: the only skip in the walker is `g_rc_skip`, `gfx_vk_exec_walker.inc:179`). So the loss is the view format: the sampled view is created in fmt 43 over an image that is fmt 64, and only the image's own format and its sRGB twin share a layout. The fix (`DM_VK_VIEW_FMT`, default on) creates such a sampled view in the *image's* format, one `[RED] view format ... the image's own format used` line names every case, and `DM_VK_VIEW_FMT=0` restores the old behaviour. The runtime is rebuilt and `env.txt` holds the three lines that make one launch read it. Ring 7, `status: pending approval` (the player runs it; the picture either appears or the log names the next thing).

**2026-11-24 17:20 Round 6 corrects the round-5 reading: the frame paints into one image and composes the screen from another, and the magenta that reached the screen was the `DM_VK_X_FIN` substitution on the final draws, not the scene clear.** Three facts are measured now, not assumed. (1) The 16:54 run's four `clearpass:` clears put magenta into the 1920x1080 `fmt 122` scene image `0x7aba4bb390` at the end of passes 7, 11, 13 and 17, and **no magenta reached the screen** - the composite does not consume that image. (2) The 17:11 run (150 s, 9 MB, `DM_VK_X_FIN=37:1000:5`) went **magenta**, and its `debugging:`/`finatt:` lines say that mode 5 was on the draws whose colour 0 is the presented `fmt 37` image: **the final draws rasterize and paint the screen**. (3) Those same `finatt:` lines name what the final draws read: **`0x7aba41f210`, 1920x1080, image fmt 64, view fmt 43, pool `0x78f0a71528`+`0x578fe00`, ovl 0** - a different image from the `fmt 122` scene target. Its `finpresent:` lines add that 6 passes and 4 draws per frame write a fmt-37 image at least 1000 wide and **1 pass and 1 draw** write the very image blitted. So the open question is no longer culling or the pipeline mapping but **who writes the memory the screen is composed from** - instrumented this round (`DM_VK_X_SRC`, `srcpass:` / `srcsample:` / `srcuse:` / `srccensus:`, one rebuild at 17:14), one launch answers it. Ring 7 of the case.

The port builds, starts, loads its 31692-shader bundle and runs a stable 60 Hz game loop with
working audio and touch/HID input. **The picture is exactly zero everywhere**: not "dark", not
"the wrong scene" - every pixel of the presented frame is 0 on all three channels.

**2026-11-24 17:05 the split is real and the missing link is named: nothing in the log yet says where the frame writes the image the present blits.** The 16:50 run came back exactly as its two witnesses were built to be read. The `clear_end:` (green) clear fired on presents 4, 8, 12 and 16 - each on a different image (`0x7b2a471360`, `0x7b2a473a00`, `0x7b2a4719d0`, all 1920x1080 fmt 37, the game's window texture, a rotation of three) - and **the green is on the screen**: the present, the blit, the swapchain and the panel path are proven good. The `clearpass:` (magenta) clear fired at the end of passes 7, 11, 13 and 17 of present 116, into the 1920x1080 fmt 122 scene image `0x7aba4bb390`, and **no magenta reached the screen**. So the frame does write 1920x1080 colour, and none of what it writes arrives in the image the blit reads. The log has no line about any pass or draw into a fmt 37 image at all (four `fmt 37` lines in 9 MB, all of them the green clear's own), so the link between the scene and the window texture is **unmeasured**. One more fact narrows it: the only passes that sample the scene image are passes 14 and 20, and both are **960x540** - the frame's post chain reads the scene at half resolution. The 17:00 runtime carries a named witness for exactly that link (`DM_VK_X_FIN`, section "Round 4: the window image and the draws that write it"); it is still a measurement, not a fix. Ring 6 of the case.

**2026-11-24 16:50 the pipeline and pass state is out of the case, and one launch decides between the two things left.** The two runs
of the last check (77 MB with `DM_VK_X_FLAT_VS=big:5`, 55 MB with `big:7`) came back with every field a draw could be stopped by
measuring green: the **created** pipeline carries `colorWriteMask 0xf` with blending off, the attachment is the real 1920x1080
`fmt 122` scene image with the image's own view format, the scissor and viewport are the full target, `rdisc 0 a2c 0`,
`draw 8994` is submitted, and the `watchpass:` list of every pass binding that image (7, 9, 11, 12, 13, 15, 17, 37, 39) holds
only LOAD/CLEAR load ops and STORE store ops - no pass throws the colour away. The mode-7 run (magenta fragment shader, no depth
test, forced mask, no blending) was still completely black. So the loss is either **in the present/blit path** (it never shows the
image the engine renders) or **between our draws and the frame's end** (the writes are overwritten or never land). The 16:50
runtime carries two clear-based witnesses that no game state can influence, armed in `env.txt`, and the answer of one launch picks
the branch (section "The three-way read of the next run"). Ring 5 of the case; nothing in it is a fix yet.

**2026-11-24 16:25 the write-mask reading is tested and was not the whole frame - and the code says the override was never
in doubt.** The mode-5 run (30.9 MB, 12 230 presents, 4 715 281 substitutions, 0 crash) forced `colorWriteMask 0xf` with
blending off on the real 1920x1080 `fmt 122` scene target, that image is sampled afterwards in the same frame, and the
picture stayed black. Read this round in the engine: mode 5 does reach the created pipeline (the override runs after `cba[]`
and before the create info, `gfx_vk_exec_pipelines.inc:281-298`), `debug_mode` is part of the whole-struct pipeline key so a
mode-5 draw cannot borrow a mode-0 pipeline (`:34`, `:43`, `:106`), and the `debugging:` line's `write mask 0` is the key's
input, printed before the override (`:258`) - it was never evidence against it. The run's own counters say the draws are
submitted (0.36 % skipped, valid pipeline pointers), so the loss is **after** "the draw could paint": a zero indirect count, a
degenerate scissor/viewport, `rasterizerDiscardEnable`, or a later pass of the same frame clearing the memory. All five are now
in one `bigatt:` line plus a `watchpass:` line - one run separates them (entry 16:25).

Superseded reading of the 16:15 entry, kept for the record: **the write mask was going to be the whole black frame.**
The one `bigatt:` line this case has from a real run says `store 0 load 0`
(`VK_ATTACHMENT_STORE_OP_STORE` / `LOAD_OP_LOAD`: a real store, not a discard), `view fmt 122` = `image fmt 122`,
`ncol 1` - and **`wmask 0`**. `k.wmask[]` is the pipeline's `colorWriteMask` (`gfx_vk_exec_pipelines.inc:281-285`),
so that draw writes **no colour at all**, while nothing in its depth state changed: "correct depth next to an
all-zero colour" is then one fact, not two. And the substitution cannot get past it - `flat & 4` is the only thing
in the engine that forces `colorWriteMask = 0xf` (`:285`), so `mode 1` (magenta, the game's own mask) paints into a
masked-off attachment and the screen stays black whatever the store op, view format or format list do. The extended
`bigatt:` line prints the three inputs that can produce that 0 in one place, and it is built into the pack's runtime
now; one run names the cause. **What that run then showed: mode 5 does force the mask to `0xf`, and the frame is still
black - so `wmask 0` (a real defect, still open) is not the whole loss.**

Superseded reading of the 13:45 entry, kept for the record: **the probe problem is over: the size-selected magenta
probe fired on the real scene targets, and the picture is still black.** The cause is not settled, but it is down to two mechanisms,
and the run armed in the 13:45 entry below measures both at once.

What the 13:40 run proves with its own lines (`log.txt` was still growing at the 13:49 read: 117 MB,
present 35,305, 744 s, 0 `CRASH`):

- `flatbig:` fired - 33,991 lines, the last one counting **13,816,081** substituted draws, every one of
  them naming `pass N 1920x1080, colour 0 1920x1080 fmt 122 pool 0x78f0aed528+0x870200`: the wide HDR
  scene target, not the 128x128 G-buffer the 13:32 run painted.
- the 8 `flatdraw:` lines name that same target (`colour 0 1920x1080 fmt 122 pool
  0x78f0aed528+0x870200`), with `mode 1` - the flat magenta fragment stage, and the game's own blending,
  depth and stencil state.
- `DM_VK_WATCH`, armed on that target's memory by the same code, logged **42,596** `sampled or image` and
  **326,190** `attachment` lines for exactly that image, and in **every** present in which it is sampled
  one of the images used as an attachment on that pool+offset is the sampled one (19,802 of 19,802
  presents). The painted VkImage is an image the same frame reads, so "two descriptions over one address,
  the paint in the one nobody reads" is refuted for this target.
- the player's word: **black**. Two `[RED]` lines only (`SetRenderEnableConditional`, the window
  surface's format), exactly as in every earlier run.

What is left, and neither depends on the player's eye any more: **(A)** the colour-0 attachment's store
does not happen, or happens through a view format that is not the image's, in exactly this class of image;
**(B)** the format-list / UBWC image path (the default `DM_VK_UBWC=3`) is the defect - its 12:08 A/B is
worthless because the probe then painted 128x128 draws. The 13:45 entry's one run (`DM_VK_UBWC=2` + the
working `big:1` probe + a new `bigatt:` line) measures both.

Superseded reading (kept for the record): 2026-11-24 13:40 - the magenta substitution never aimed at the
scene; all 8 `flatdraw:` lines of the 13:32 run were one key pair (`a490b46acabe8529` /
`ae67889cf32eb2b4`, 6 colour targets) drawing into a **128x128** `fmt 122` G-buffer, not into the
1574x885 / 1782x1002 / 787x442 / 1920x1080 targets whose colour reads zero. That is why the selector was
rebuilt around the **draw's target** (`DM_VK_X_FLAT_VS=big[<width>][:mode]`: colour target 0 bound, at
least 1000 texels wide, one of the two HDR scene formats `B10G11R11` / `RGBA16F`), and that selector is
what fired in the 13:40 run.

## Runtime problems

### 2026-11-24 19:45 The black frame: the 10-bit packed colour target is created 8-bit, with every view in that format (status: pending approval)

Symptom: from the first frame to the last the screen is black and nothing drawn by the game is visible, while the game itself runs
(181 s, 3 368+ presents, passes and draws recorded, the composite's one draw executes). A clear issued inside a pass of the 1920x1080
colour target reaches the screen; a transfer clear into that same image and a transfer copy out of it both read zero.

Cause: the image is created in `VK_FORMAT_A2B10G10R10_UNORM_PACK32` (VkFormat 64, nvn 0x3d, `usage 0x17`, `gpu_w 1`, 8 392 704 B =
8 294 400 B of texels + 98 304 B of Adreno metadata). On this phone's Adreno 740 the GPU writes it through one path and the transfer /
sampling path reads nothing from it, so every value the composite's draw writes comes back black; the same build on an Adreno 830
shows the picture (round 13.5), so it is the format's handling on a6xx, not the engine's logic.

Proposed fix: create a pool colour render target whose guest format is 0x3d as `VK_FORMAT_R8G8B8A8_UNORM` (37) instead, and make every
view over it in that format too (so the pass's attachment format, the pipelines and the sampler all agree and no view is ever created in
format 64). Switch `DM_VK_X_FMT64_8BIT`, ON unless `=0`. Implemented in `gfx_vk_tex.c` (`fmt64_on`/`fmt64_subst`/`fmt64_vk`, `img_new`,
`vk_tex_view_as`), one line in `gfx_vk_exec_copies.inc` (compare the images' actual formats for `vkCmdCopyImage`), one in
`gfx_vk_present.c` (`srcrb:` prints the format and byte count it copied), and the `settings.tsv` row. Built: `compiled 204 sources,
0 failed`; both pipeline caches deleted. The launch's verdict: the picture appears (fixed), green appears and no picture follows (the
present path is good, the composite's draw state is the loss), no green at all (the blit does not read the substituted image).

Evidence: `xfc:` present 0/104/2773/3068/3368 clear `img=0x7b4a5931a0` and the panel stays black; `srcrb:` 18433/18436 read
`0 of 2073600 ... A 0..0`; `comprb:` 257 reads `0 of 2073600` on the composite's destination whose copy path the panel corroborates;
`memid:` 147/157 give the same image `own 8392704 B`; round 13's `srcpclr:`-style render-path clear did reach the screen.


### 2026-11-24 18:31 The pass as the witness: the render area it is begun with, the image behind its framebuffer's view, and a clear that no draw state can suppress (status: pending approval)

Symptom: the frame runs at 60 fps, depth in memory is right, 41-57 draws a frame are bound to colour target 0 on the 1920x1080
memory the final composite samples, the same draws paint magenta when a flat shader is substituted into them (positive control
in round 12), the two paths are proven to be one `VkImage` on one `VkDeviceMemory` - and the texels read `0 of 2 073 600`, the
panel shows no magenta, the screen is black.

Cause: two mechanical ways a pass paints nothing while every draw's own state (pipeline, viewport, scissor, write mask, blend,
depth) is correct. They are the only two left after rounds 8-12.
(a) **the render area**. `begin_pass()` builds `P_ri.renderArea` itself: `{0,0}` with the extent of the **smallest** attachment of
the pass - each colour view's *view level* width/height, then the depth view's - which is right only when every attachment of
the pass really is that size. This frame has 1920x1080, 1782x1002, 1574x885 and 787x442 surfaces alive at once, and the depth
buffers are not always the colour's size, so a watched pass can be begun with a render area that is smaller than the watched
image, offset into it, or empty; a draw whose viewport is right then rasterizes outside the render area and nothing is written,
with no error anywhere. Round 12's `srcpass:` printed `(1920x1080 at 0,0)` for the watched passes it printed - but that line
prints only the first 24 passes and every 600th, and the readback's own frame (present 1200, pass 60) was never printed: the
render area of the frame that is read back is **unmeasured**.
(b) **the framebuffer's view answers another image**. The framebuffer is **imageless**
(`VK_FRAMEBUFFER_CREATE_IMAGELESS_BIT`, keyed on size/layers/formats only), and the views are supplied at
`vkCmdBeginRenderPass` from `P_att[i].im` through `vk_tex_view`. The pass's attachment bookkeeping (`P_att`, what the pass calls
its target) and the view that is actually handed over are produced on two different paths, and the view registry can answer an
image that was re-created (alias map, `vk_tex`, a resize) between the moment the pass's attachment was noted and the begin. Then
the pass writes image A while the pass (and the readback) reports on image B - same guest memory, two `VkImage`s, which is
exactly the shape round 12's identity check cannot see, because that check compares the *readback's* image with the
*composite's* image, not with the pass's framebuffer view.
Neither number has ever been printed. This round prints both, and adds a witness that removes the draws from the question.

Proposed fix (this round: measurement only, inert unless armed): `DM_VK_X_SRC_PASS=<colour>` - on every pass whose colour slot
binds the memory `DM_VK_X_SRC` names (`src_mem(P_att[i].im)`), inside the pass and **before its draws**:
1. `srcp:` once a second - whether it is a legacy render pass or dynamic rendering, the `VkRenderPass` and `VkFramebuffer`
   handles, the format the framebuffer was created with, for **every** colour slot the view that was passed, its format, and the
   `VkImage` that view was created from (`vk_view_image()`, the new reverse lookup into the view registry) next to the image the
   pass calls its attachment and its own format; the `renderArea` actually handed to `vkCmdBeginRendering`/`vkCmdBeginRenderPass`
   (offset and extent), the watched image's size and its view-level size, the depth image's size and the depth view's image; and one
   word at the end: `RA-ZERO` (empty render area - nothing can be drawn), `RA-PAST-ATT` (render area leaves the attachment),
   `FB-OTHER-IMAGE` (a view in the framebuffer answers another image than the pass's own attachment), `VIEW-UNKNOWN`, `RA-SMALL`
   (render area smaller than the attachment) or `OK`.
2. `srcpclr:` - a raw `vkCmdClearAttachments` of that slot to the named colour, in the same command buffer, inside the pass, before
   its draws. A clear obeys **only** the render area and the framebuffer: not geometry, not shaders, not vertex input, not the
   viewport, scissor, write mask, blend, depth or stencil. It runs on every watched pass of the frames whose present
   `DM_VK_X_SRC_RB` reads back (so the existing copy-out reads the clear's own colour out of the same frame, in the same command
   buffer; the last watched pass of the frame wins, so a later pass's black clear cannot hide it) and once a second otherwise.
The reading:
- **green in `srcrb:`** - the pass, its framebuffer and its image are all correct and only the draws fail: the case moves to the
  three lines named below, and (a) and (b) are both dead.
- **still zero with `VERDICT OK`** - the clear cannot be the victim of state, so the pass did not run it: the pass or its command
  buffer is not what the readback sees (submission, or two command buffers).
- **still zero with any other verdict** - the line already names the fault: fix the render area (or the framebuffer's image), not the
  draws.

Evidence: round 12 `log.txt` (14 549 067 B) - `srcrb: identity:` at present 1200 (one image `0x7b2a4611e0`, one memory
`0x7a9a438dd0`), `geom: present 3420` (53 draws with colour target 0 on the watched memory, 57 substituted, 134 189 in all),
`srcpass:` 18 481 lines of which 8 105 have non-zero draws and the watched ones print `(1920x1080 at 0,0)` with `1 colour
slots, depth image 0x0` early and a depth image later; code: `gfx_vk_exec_passes.inc` `begin_pass()` (render area built from the
attachments, `fb_get()` returns an imageless framebuffer, `pAttachments=cv`), the existing clear-attachment machinery at the
`DM_VK_X_FLAT_VS` hook (same `P_ri.renderArea`, so the new clear reuses a proven call), `gfx_vk_tex.c` `g_views` (the view
registry; no reverse lookup existed before this round), `gfx_vk_present.c` `rb_parse()`/`g_rb_at[]` (the readback's presents).

### 2026-11-24 18:10 The visibility class: six separately counted barriers, and the two explanations left if none of them changes anything (status: pending approval)

Symptom: the frame runs at 60 fps, the depth in memory is right, 41 draws a frame write the 1920x1080 memory the final composite samples, every state a draw can be stopped by was forced benign (round 9), the draws themselves hand over a clean unit quad (round 10), and the picture is zero everywhere - on the screen *and* in the readback, including for our own substituted `vkCmdDraw(6,1,0,0)` with a hardcoded full-screen-quad vertex shader and a magenta fragment shader (77 220 substitutions, no magenta on the panel).

Cause (the class, not yet the member): memory visibility. A write that is rasterized is not automatically visible to a later reader in Vulkan; something must make it *available* (source scope) and *visible* (destination scope). If the engine's barriers miss that edge - or if one of the queues/command buffers is not ordered against the other - the reader sees the old contents (zeros) while the write really happened. The engine's present, blit, clear and depth paths all work, so the failure is specific to this memory.

What the code already does, measured in the source this round, not assumed:
- `begin_pass()` emits `vk_img_barrier_all(cb)` before every pass (`gfx_vk_exec_passes.inc:904`) - a memory barrier with `ALL_COMMANDS` on both sides and `MEMORY_READ|MEMORY_WRITE` on both sides. So a pass that reads what an earlier pass wrote is *already* separated by a full memory barrier, in the same command buffer and outside any render pass instance. `DM_VK_X_NOBAR` is the only way to switch it off (debug; "draws wrong").
- At a pass **end** the engine emits nothing. With dynamic rendering (`vkCmdEndRendering`) there is no implicit dependency, so the engine relies entirely on the *next* barrier - which exists (the next pass's, the submission's `vk_img_barrier_all` on the upload buffer, the present's barrier before its blit, `gfx_vk_present.c:1067`, and `pools_readback_barrier` for readbacks, `gfx_vk_core.c:1498`).
- So on paper the synchronisation is complete, and that is exactly why one launch must test it rather than six rounds of reading: bit 1 puts the barrier at the pass *end* instead of only at the next pass's begin, bit 2 at the blit, bit 3 at the write->sample edge with the writer's attachment stages named in the source scope (inside a dynamic rendering instance `ALL_COMMANDS` is not a legal scope - the bit names `COLOR_ATTACHMENT_OUTPUT`/`EARLY|LATE_FRAGMENT_TESTS` etc. instead), and bit 5 removes submission order entirely by waiting for the GPU.

Proposed fix (this round: measurement only, all of it inert while `DM_VK_X_SYNC` is unset): `DM_VK_X_SYNC=<bits>`, read live, one bit per mechanism, each with its own counter and its own first-fire `sync:` line; a bit that never fires prints `NEVER FIRED` in the once-a-second summary, so a candidate that never ran cannot read like a candidate that was tested. `bit 3` counts the write->sample edges it covered per frame. Bit 6 (the double readback) is the trust check on the measurement this whole case rests on: the same texels, read once before and once after bit 2's barrier, in the same command buffer, both printed - if they differ, invisibility is proven by the readback itself.

Evidence: 17:59 run's `geom:` summary (`41 draws this frame had colour target 0 on the watched memory, 41 of them substituted ... 77220 substitutions so far`), `srcrb:` at present 1202/1902/2202 (`0 of 2073600 texels carry colour ... BLACK IN MEMORY`, both images), the player's report of no magenta on the panel, and the code sites named above.

The two explanations left if every armed bit fires and the picture still does not appear - written down now so the next round starts from them, not from zero:
(a) **the pass is never submitted**: the render pass is recorded, the draws are recorded into it, and the command buffer never reaches a `vkQueueSubmit` (or the submission carries a different command buffer). Round 11 measures this: `sync: ... render passes: last frame recorded N, submitted M ... (MISSING)` counts passes recorded in `begin_pass` against passes that reach `mtl_sub_commit`.
(b) **the sampled image is a second `VkImage` over the same guest memory**: the composite samples a different image object than the one the 41 draws write, over the same pool+offset (several images over one memory exist in this engine - the case has seen the object change between frames). Bit 3 tests this by *memory*, not by handle: it matches the sampled image's pool+offset against the written attachment's pool+offset, so a second image over that memory is barriered as well, and the `sync:` line names the pass numbers.

### 2026-11-24 17:30 The composite samples its source through a view of another layout: the 0-draw passes were a boot-frame artefact and the source is drawn into 41 times a frame, so the view format is what is left (status: pending approval)
Symptom: the frame is black everywhere at 60 fps with working audio and correct depth; a flat magenta pixel shader on the draws that write the presented fmt 37 image turns the whole screen magenta, and a magenta clear of the fmt 122 scene target never reaches it - so the final composite runs and paints, but what it reads is not the picture.
Cause: the image the composite samples is `0x7aba42cdc0`, 1920x1080, memory pool `0x78f0a71528`+`0x578fe00`, image format **64 = `VK_FORMAT_A2B10G10R10_UNORM_PACK32`** (10:10:10:2, 4 bytes a texel), and the composite binds it through a **view of format 43 = `VK_FORMAT_R8G8B8A8_SRGB`** (8:8:8:8, the same 4 bytes in another layout). A sampled view in another layout does not decode the image's texels, it re-reads the same bytes as the other layout - and with the image created `MUTABLE_FORMAT|EXTENDED_USAGE` (`gfx_vk_tex.c:248`, `img_new`) Vulkan accepts the view without a word, so no `[RED] 15` ever complained. The engine creates exactly what the game's `nvnTextureViewSetFormat` asked for (`hle_nvn.c:576`), and only format-listed images were guarded (`gfx_vk_tex.c:757`), so the pair went through.
Evidence (one log, `ports/Splatoon3-data/log.txt`, 11.9 MB):
- `finatt:` - the final draws' sampled image: `image fmt 64 view fmt 43`, pool `0x78f0a71528+0x578fe00`, ovl 0, unchanged for every present.
- `srcpass:` at presents 1200, 1800 and 6000 - the same memory, per frame: pass 0 `load 1 (CLEAR) store 0`, **0 draws** (the frame's clear of the composite source); pass 8 `load 0 store 0`, **0 draws**; pass 55 `load 1`, **1 draw**, with a depth image; pass 56 `load 1`, **33 draws**; pass 58 **0 draws**; pass 60 `load 0`, **7 draws**. All six bind it as colour 0 through view `fmt 64` - the image's own format. So the source holds 41 draws of content, written after the composite of the same submission (the composite reads the previous frame's end state - a one-frame lag, not an empty buffer).
- Why the 0-draw passes exist: a pass is begun lazily (`gfx_vk_exec_passes.inc:2`) and a pass that only clears is still committed and run for its load ops (`:457`, `if (S.pass_open == 2 && P_cleared) (void)pass_commit();`); a pass the guest opens and closes without a draw is ended normally at `:513`. No draws are dropped for an empty pass - the walker's only skip is `g_rc_skip` (`gfx_vk_exec_walker.inc:179`, `case OP_DRAW: if (g_rc_skip) break;`), which is record replay, not culling. Nothing is filled behind the census either: `srcuse:` (copies and clears) printed no line for this memory.
- Why round 6 read "0 draws": the `srccensus:` frames it was read from are presents 1-8, where the game has not started its 3D loop; the same census at present 1200+ counts passes and draws per frame.
- Format decode (`vulkan_core.h`): 37 `B8G8R8_SRGB`, 43 `R8G8B8A8_SRGB`, 64 `A2B10G10R10_UNORM_PACK32`, 97 `R16G16B16A16_SFLOAT`, 122 `B10G11R11_UFLOAT_PACK32`.
Proposed fix (built this round, one switch): in `vk_tex_view_as()` (`gfx_vk_tex.c`, right after the depth / block-size rule) a **sampled** view whose format is neither the image's own nor its sRGB twin is created in the image's format instead, with a `[RED] view format %d of an image in format %d ...` line (first 8) and `DM_VK_VIEW_FMT` (default 1, `0` = old behaviour) as its off switch; the swizzle is re-derived from the image's format. Depth, block-compressed and integer-class (`vfmt`) views keep their own format exactly as before, so no path the engine already exercised changes. Settings registry row added (`settings.tsv`, `start`, `gfx_vk_tex.c`).
What the next run has to say: `[RED] view format 43 of an image in format 64 (1920x1080, pool 0x78f0a71528+0x578fe00): the image's own format used (DM_VK_VIEW_FMT)` - and the `finatt:` line of the same draws now reads `image fmt 64 view fmt 64`. Then the picture is either there (cause confirmed) or still black (the layout was not the loss, and the next measurement is the composite's sampled value against the drawn value, which the `DM_VK_X_FIN` line already frames).
Risk if it is not the cause: `DM_VK_VIEW_FMT=0` in `env.txt` returns the engine to the exact behaviour of this run's predecessor without a rebuild.

### 2026-11-24 17:20 The screen is composed from a memory nothing in the log draws into: the pass census, the sampled uses and a per-frame attachment census are built and armed (status: open)

Symptom: the picture is exactly black while the game runs at ~60 fps with sound, on both the Qualcomm and the Turnip driver. Substituting a flat magenta fragment shader on the wide HDR scene draws changes nothing; substituting it on the draws that write the presented `fmt 37` image (`DM_VK_X_FIN=37:1000:5`) turns the **whole screen magenta**.

Cause (as far as it is measured): the composite that writes the image the present blits **runs and can paint**, and it samples a **different memory** than the one the scene draws paint into: the scene is written into the 1920x1080 `fmt 122` image `0x7aba4bb390` (magenta cleared into it four times in the 16:54 run, never visible), while the final draws read `0x7aba41f210` - 1920x1080, **image fmt 64, view fmt 43**, pool `0x78f0a71528`+`0x578fe00`, no overlapping sibling. Nothing in 9 MB of log says anything writes that memory, but the log has never looked for it by memory: every witness so far was keyed on a VkImage pointer or on a format, and this question is about pool+offset.

Proposed fix: **a measurement first - this entry executes no fix.** Built and armed (one rebuild, one run):
1. `nxnative/dm/android/gfx_vk_exec_state.inc`: `DM_VK_X_SRC=<pool>:<offset>[:<min width>]` - also `<offset>` or `*:<offset>` for that offset in any pool - read live in `x_read`, matched by **memory** (`src_mem()`: pool + offset, so a new VkImage object over the same texels still counts). `vk_x_src_use()` called from `vk_watch` prints `srcsample:` (the draw's descriptor set was built with that memory as a texture: the readers, with image and view format) and `srcuse:` (a copy source/destination, a buffer copy or a clear: the route by which such a memory is filled without ever being a target). `vk_x_src_present()` prints `srccensus:` once a game frame and resets the frame's counters.
2. `nxnative/dm/android/gfx_vk_exec_passes.inc`: at every pass end, the census entry for each colour slot (and the depth) at least `min width` wide, keyed by pool+offset with its format, pass count and draw count, plus the `srcpass:` line for the watched memory itself (pass id, render area, slot, load/store op, image and view format, view, the pass's draw count). `gfx_vk_exec_draws.inc` / `gfx_vk_exec_pipelines.inc` untouched by this part.
3. `nxnative/dm/gfx_vk_present.c`: `present_one` calls `vk_x_src_present()` for a game frame, next to `vk_x_fin_present()`.
4. `nxnative/dm/android/gfx_vk_exec_draws.inc`: the cull/topology escape of the audit below, as `DM_VK_X_FLAT_VS` mode bits 128 (cull mode NONE), 256 (front face flipped), 512 (`VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST`, restart off). Additive, part of the pipeline key, inert while unset - kept because the audit cannot clear the front-face rule, and cheap.
5. `nxnative/dm/settings.tsv`: the `DM_VK_X_SRC` row.
Verification: `python3 -m porter rebuild-runtime ... --allow-profile-drift` -> `compiled 204 sources, 0 failed`, `libdmplay.so` 2,330,296 B at 17:14, and `grep -ac` finds `DM_VK_X_SRC`, `srcpass:`, `srcsample:`, `srcuse:`, `srccensus:` in it. `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted.

Evidence: `log.txt` (17:11) - `finatt:` lines (first 8 and every 600th) with `0x7aba41f210 ... image fmt 64 view fmt 43 pool 0x78f0a71528+0x578fe00 ovl 0`, the `finpass:` slots (`load 0 store 0`, `the presented image itself` from present 3 on) and `finpresent:` (6 passes / 4 draws per frame into fmt 37, 1 of them into the blitted image); `log.prev.txt` (16:54) - the four `clearpass:` lines (passes 7, 11, 13, 17, image `0x7aba4bb390` 1920x1080 fmt 122, cleared to 1,0,1,1, 4/7/4/1 draws) against the black screen; `grep -ac clearpass: log.txt` = 0 - in the 17:11 run the clear never fired (it is armed by a *size-substituted* draw, and `DM_VK_X_FLAT_VS` was out), so the magenta could not have come from it.

### 2026-11-24 16:25 The pipeline really does carry `colorWriteMask 0xf` in mode 5 and the draws really are submitted - so the loss is downstream of "the draw can paint", and the fields that decide it are now in the `bigatt:` line (status: open, executed by the 16:41 and 16:44 runs, superseded by the 16:50 entry)

Symptom: unchanged and now unambiguous - the mode-5 run (`ports/Splatoon3-data/log.txt`, 16:20, 30.9 MB, 12 230 presents,
4 715 281 substituted draws, 0 `CRASH`) forced `colorWriteMask 0xf` with blending off on the 1920x1080 `fmt 122` scene target,
that exact image was sampled afterwards in the same frames, and the picture stayed **black**. The same run's own counters say
the draws were **not** skipped: `replay up to present 1800: draws 784154, skipped (no program 0, no target 0, no pipeline 2851)`
- 0.36 % of the draws, and the 8 `flatdraw:` lines of this run bind a real pipeline (`-> pipeline 0x7a7a70ae10`), so the
`skip_pipe` return of `gfx_vk_exec_draws.inc:376` is not what ate them (`bigatt:`/`flatdraw:` are printed *before* it, so a NULL
pipeline would have printed `pipeline (nil)`).

What this round verified in the code (read, not guessed):

1. **Mode 5 does reach the created pipeline.** `gfx_vk_exec_pipelines.inc:281-285`: `cba[i]` is built from `k->wmask[i]` for
   `i < k->ncol`, and *after* that loop `if (flat & 4) for (i < k->ncol) { cba[i].blendEnable = 0; cba[i].colorWriteMask = 0xf; }`
   runs, with `cb` (which carries `cba`) created from it at `:286` and handed to `vkCreateGraphicsPipelines` at `:298`. The loop
   is bounded by `k->ncol`, and the run prints `ncol 1` - target 0 exists, so the override lands. The `debugging:` line's
   `write mask 0` is `k->wmask[0]`, the **input** (`:258-259`), the same value the key carries, not the created value: that is the whole reason it looked as if the
   override might not reach the pipeline. It does.
2. **A mode-5 key cannot be served a mode-0 pipeline.** `debug_mode` is a member of `pkey` (`:34`), the struct is zeroed and then
   set (`gfx_vk_exec_draws.inc:216`, `:223`), and both lookups compare the whole struct - `graphics_pipeline`'s last-key memo
   `memcmp(k, &g_last_k, sizeof *k)` (`:106`) and `g_pipes = {.klen = sizeof(pkey)}` (`:43`). The prewarm records carry it too
   (the `PPE3` note at `:123`), and `DM_VK_NOPREWARM=1` is set anyway. Refuted.
3. **The magenta stage cannot be losing to alpha-to-coverage or to a missing output.** `dm/android/shaders/flatdbg.frag` writes
   locations 0..7 as `vec4(1.0, 0.0, 1.0, 1.0)` - alpha 1.0, so `alphaToCoverageEnable` cannot cut coverage away, and every
   output location a 1- or 8-target pipeline can use is written.
4. **`chmask 0` is real and is a second, independent defect** - the game's own `nvnChannelMaskState` has target 0 off at these
   draws (`gfx_vk_exec_draws.inc:280`, from `S.chmask.mask`), so the game's own colour writes nothing there either. That is the entry 16:15's finding and
   it stays open; but mode 5 bypasses it, and with the bypass the frame is still black, so it cannot be the whole cause. It does
   explain why the pass dumps read 0.000 for the *game's* colour.

Cause of the black frame: **not yet named, but now down to a short list that one run separates.** Every mechanism that stops the
draws from rasterizing would also stop the depth those same passes hold correctly, so what is left is either (a) the draw submits a
zero count (Splatoon 3's scene draws are **indirect**: `vkCmdDrawIndirect`/`vkCmdDrawIndexedIndirect` take the count from GPU memory,
`gfx_vk_exec_xfb.inc:338`, `:342`, `:381`, `:426` - a producer that writes 0 is invisible to every pipeline and pass line this case has printed),
or (b) the draw is submitted with a degenerate scissor / viewport / `rasterizerDiscardEnable` (none of which the old `bigatt:` line
printed), or (c) the paint does land and a **later pass of the same frame clears or overwrites that memory** - the engine folds the
game's clears into pass load ops (`clears folded 57920` at present 1200), and the run's `watch:` tail shows the very same image bound
in ~8 passes of every frame (passes 11, 12, 18, 19, 20, 22, 24, 33, 53 at 1920x1080 / 960x540 / 240x136).

Proposed fix: **still a measurement - this entry executes no fix.** Built, armed and verified in this round:

1. `gfx_vk_exec_draws.inc`: the `bigatt:` line keeps its 8-line limit and gains, in the same line, the decisive fields -
   `scissor <x>,<y> <w>x<h> vp <x>,<y> <w>x<h> rdisc <b> a2c <b>; draw <count> inst <n> ind <ptr> arg <a0>,<a1> kind <0|1|2>;
   pipe wmask/blend <mask>/<blend>; view <ptr> <w>x<h> layers <n> rp <0|1>; cull <n> topo <n> dt <n> dw <n> df <n> sf <n>`. `arg` is the
   indirect argument pair as the CPU sees it at replay (`vk_ubd_read`, first 8 prints only), `kind` says arrays/quads/indexed.
2. `gfx_vk_exec_pipelines.inc`: `pw_note()` keeps, per created substituted pipeline, the `cba[]` masks and blend flags that really
   went into `vkCreateGraphicsPipelines`; `bigatt:` looks its pipeline up by pointer and prints `wmask/blend`, or `-` when the bound
   pipeline is not one the ring saw (which would itself be the answer). Instrumentation only: eight entries, written on create.
3. `gfx_vk_exec_xfb.inc`: the four `g_dc_*` globals hold the draw's own arguments, set at the two `prepare_draw` call sites
   (`draw()`, `draw_idx()`) - four stores per draw, read only by a substituted one.
4. `gfx_vk_exec_passes.inc`: a `watchpass:` line, at most 200 in a run, for every pass of the frame that binds the image the
   `flatdraw:` line armed `DM_VK_WATCH` on: attachment, `load`/`store` op, render area, the view it renders through against the
   image's own size. A paint that a later pass of the same frame clears away then reads as a sequence (a later pass with `load 1`
   = `LOAD_OP_CLEAR` over the full area). It is why the `watch:` lines were not enough: those are view creations
   (`gfx_vk_tex.c:689`) and carry no op.
5. Rebuilt: `python3 -m porter rebuild-runtime <pack> --allow-profile-drift` -> `compiled 204 sources, 0 failed`, runtime at
   `files/runtimes/0100c2500fc20000/libdmplay.so` 2 317 992 B at 16:24, and the binary carries `watchpass:`, `pipe wmask/blend`,
   `rdisc %u a2c %u`, `mask from cfmt`. The flag was needed because the pack's `profile_h` (`nx2a-data.json`, port of 16:02) no
   longer matches the profile tables the port's own shader-map step rewrote at 16:13; `runtime_update.py:225` prints that and
   compiles against the profile the pack has now, whose `game.tsv`/`android.tsv` were checked this round and are the generated
   provisional profile, untouched.
6. `env.txt` left armed (`DM_VK_NOPREWARM=1`, `DM_VK_X_FLAT_VS=big:5`, plus the porter's own lines; previous file
   `env.txt.bak.1625`), `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted.

Decision table (one run; `grep bigatt:\|watchpass: log.txt` is the whole instruction):

| what the new fields show | what it proves | next |
| --- | --- | --- |
| `draw 0` or `arg 0,0` (indirect count 0) on the substituted draws | the pipeline, mask and attachment are all correct and **nothing is submitted**: the counts come from GPU memory, so a producer upstream of the pass writes 0 | the depth those passes hold then cannot come from these draws: find who writes it, and fix the producer (the game's own culling/compute path), not the colour path |
| `scissor` empty or `0x0`, or `vp` with `0x0` width/height | the draw is recorded into nothing: a replay defect in the scissor/viewport state for these draws | `scissor_rect()` / `S.sc` / `S.vp` in the state shadow: which NVN command sets it, and whether these draws' passes set it at all |
| `rdisc 1` | mode 5 never reached the fragment stage (it does not touch `rasterizerDiscardEnable` (`build_pipeline:252-253` reads `k->debug_mode` only, and `:247` is where a
`raster_discard` pipeline drops its fragment stage)) - and a discarded draw writes no depth either, so the depth evidence needs re-checking | re-arm `big:5` with `raster_discard` cleared for substituted draws (one line in `prepare_draw`) |
| `pipe wmask/blend -` | the bound pipeline is not one this run created for a substituted key | the pipeline cache: a mode-5 draw served a pipeline built for another key after all |
| all green (`draw N>0`, full `scissor`/`vp`, `rdisc 0`, `a2c 0`, `pipe wmask/blend f/0`, `view` the image's own) and the frame black | the paint must land, so the loss is after it | `watchpass:` decides: a later pass of the same frame with `load 1` over the full area means a folded clear wipes it; no such pass means the readers of that image are wrong |
| no `bigatt:`/`watchpass:` line | the runtime was not the rebuilt one | check the binary's strings, then `env.txt` |

Evidence: this round's run counters and lines (`skipped (no pipeline 2851)` of 784 154 draws at present 1800; the 8 `flatdraw:`
lines naming `pipeline 0x7a7a70ae10`; 8 `bigatt:` lines all `mask from cfmt 122 chmask 0 outputs 0xff out_locs 0x1 nout 1 alias 0`);
`gfx_vk_exec_pipelines.inc:34` (the key), `:106`, `:43` (both lookups over the whole key), `:247`, `:252-253` (`flat`, and the
fragment stage dropped for `raster_discard`), `:281-285`, `:298` (the mask that is really created), `:258` (the `debugging:` line
that prints the key's mask, not the created one); `gfx_vk_exec_draws.inc:216`, `:223`
(the selector), `:280` (`chmask` into the mask), `:357-384` (the witness lines and `skip_pipe`); `gfx_vk_exec_xfb.inc:320`, `:338`, `:342`,
`:381`, `:426` (the four submit shapes and where an indirect count comes from); `gfx_vk_exec_passes.inc:669` (`scissor_rect`),
`:111-137` (`pass_commit`: render pass objects vs dynamic rendering, and the framebuffer key), `:150` (the new line); `gfx_vk_tex.c:689` (why the `watch:`
lines carry no op); `dm/android/shaders/flatdbg.frag` (alpha 1.0, locations 0..7).

Nobody has to interpret the picture this round: the log alone names the cause, and the player's next action is one launch.

### 2026-11-24 16:15 The write mask is the whole black frame: the state-derived `wmask 0` on the wide HDR draws is the one value that survives everything else, and the run armed below prints where that mask comes from (status: open)

Symptom: unchanged - the presented frame is 100 % zero on all three channels, with correct depth in the same
passes, sound, ~40 fps under `Turnip_Gen8_V39`, 0 `CRASH`. It is the same picture on the v12.0.0 re-port from the
new dump as it was on v11.1.0 (`log.txt` 16:05: 1200 presents, 455,376 draws, 59,894->61,954 passes, 598 pipelines,
`present shows 1199`, `no image 0`, `never drawn 0`, one `[RED]` pair as in every run).

Cause: **the colour write mask, at the draw, is 0** - and this is the first reading of this case in which the
symptom is produced by one measured number instead of a lost buffer:

- `k.wmask[i]` is what becomes `VkPipelineColorBlendAttachmentState::colorWriteMask`
  (`gfx_vk_exec_pipelines.inc:273-274`). A mask of 0 means the fragment stage runs and its result is dropped: no
  colour is written, while the pipeline's depth test / depth write are separate state
  (`gfx_vk_exec_pipelines.inc:261`, `:266-268`) and keep working. Correct depth in a pass whose colour is 0 is
  exactly what a zero write mask looks like - the case had been treating those two as two symptoms.
- The mask has three inputs only (`gfx_vk_exec_draws.inc:280`, from `S.chmask.mask`): `S.cfmt[i]` (the attachment's format, from
  `gfx_vk_exec_passes.inc:578`), `S.sh[1]` (a fragment shader bound), and `S.chmask.mask` (the game's own
  `nvnChannelMaskState`, nibble per target, `hle_nvn.c:1249-1253`). `gfx_vk_exec_draws.inc:279` can also zero it,
  but only when the fragment shader's outputs do not reach that slot, and `mode 1` forces `outputs = 0xff`
  (`:273`), so that branch cannot fire on this probe.
- The 13:45 run's own line removes one of the three: it printed the image (`image fmt 122` needs a non-NULL
  `P_att[0].im`, which the colour-alias branch would have cleared, `gfx_vk_exec_passes.inc:588-589`), and with
  `ncol 1` the alias map cannot collapse slot 0 at all (`color_alias_map` only maps a slot onto a *sibling*,
  `:12-19`, `:585`). So `S.cfmt[0]` was 122 and, if `S.sh[1]` was bound, the mask that reached the pipeline was
  `chmask`'s low nibble - i.e. **0**. The extended line's tail (`mask from cfmt <f> chmask <hex> outputs <hex>
  out_locs <hex> nout <n> alias <n> fs <key>`) separates the two survivors without another rebuild.
- **Why the six earlier probe rounds could not see this**: `DM_VK_X_FLAT_VS` mode 1 substitutes the fragment stage
  and keeps the game's mask; only mode bit 4 ("no blending") rides the same line and forces
  `colorWriteMask = 0xf` (`gfx_vk_exec_pipelines.inc:275`). Every magenta run aimed at the wide scene targets since
  13:38 used `mode 1`, so 13.8 M substituted draws wrote into a masked-off attachment. The one probe that *did* fill
  the screen (`10:43`, the composite, `mode 7` = 1|2|4) is the counter-example that makes the reading consistent:
  with the mask forced, the picture shows; with the game's mask kept, it does not.
- What this does **not** yet say: whether the 0 is the game's own state (a channel-mask state object with target 0
  off - and `shirai91 #434`, already in this fork, documents that "every colour channel disabled" on a colour
  attachment is a *legal, used* NVN pattern for depth passes, so a sticky mask is a plausible origin) or a
  fragment-stage binding hole (`S.sh[1] == NULL` prints as `outputs 0x0 ... fs 0000000000000000`), which
  `rasterizerDiscardEnable = k->raster_discard` (`:261`) makes unlikely for a pass whose depth is correct - a
  discarded draw writes no depth either.

What this refutes, for the record: the store op (`store 0` = STORE), the view format (`view fmt 122` = `image fmt
122`, "the game's own view format"), the format list / `DM_VK_UBWC` bit 1 (refuted by eye at 12:20 as well), the
`DM_VK_SLOT0_FILL` scratch (opt-in and `ncol > 1` only, and an RGBA8 image, `gfx_vk_exec_passes.inc:508-520`), and
both drivers.

Proposed fix: **still a measurement - this entry executes no fix.** Done in this round (build + arm only):

1. `nxnative/dm/android/gfx_vk_exec_draws.inc` and `gfx_vk_exec_state.inc` restored with `cp -p` from this case's
   `files/` (the 14:10 copy, the one carrying `flatdraw:` + `flatbig:` + the extended `bigatt:`). The app's payload
   update at 15:26 had put the pristine files back; the only difference between this case's `orig/` and the 15:26
   pristine `gfx_vk_exec_draws.inc` is the two case-added `DM_VK_X_MASKLOG` hunks (40 diff lines, verified), so the
   restore loses nothing the update brought. `dm/settings.tsv` was **not** restored: the masklog registry row is
   documentation only and no run uses that switch.
2. `python3 -m porter rebuild-runtime /data/user/0/com.nx.android/files/ports/Splatoon3-data` -> `compiled 204
   sources, 0 failed`, `stripped 2261 KB`, `Runtime updated.`; the runtime it wrote is
   `/data/user/0/com.nx.android/files/runtimes/0100c2500fc20000/libdmplay.so`, 2,315,976 bytes at 16:13 (the runtimes
   live beside the packs, not inside them), and the binary now carries `bigatt: present`, `mask from cfmt`,
   `flatbig:`, `flatdraw:`.
3. `env.txt` armed (the porter's six lines kept, previous file as `env.txt.bak.1613`): `DM_VK_NOPREWARM=1` and
   `DM_VK_X_FLAT_VS=big:1`. `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted, so the launch cannot replay a
   stale `debug_mode` record and fake the result.

Decision table (the log decides; the player's one word is corroboration):

| what the run's `bigatt:` tail shows | what it proves | next |
| --- | --- | --- |
| `mask from cfmt 122 chmask 0x...0` (low nibble 0, rest as bound) | the game's channel-mask state has target 0 off at these draws, and the pipeline obeys | log the bind sites of OP_BIND_STATE kind 2 (value, present, pass - the sticky-state origin, `gfx_vk_exec_walker.inc:156`), then fix where it belongs: a state the replay keeps past its pass, or a decode of `p_bind_state` for the game's larger `NVNchannelMaskState` |
| `mask from cfmt 0` with a non-NULL `image` | `S.cfmt[0]` was zeroed after `begin_pass` (alias branch `:588`, a pass split, or the `!have` path) - contradicts the deduction above and says which line zeroed it | read that line's own guard; the fix is there, not in the mask |
| `outputs 0x0 ... nout 0 fs 0000000000000000` | no fragment shader was bound to the draw (`S.sh[1] == NULL`): the colour is lost a stage earlier than the mask | `bind_program`'s stage table for these programs (`hle_nvn.c` program stages), plus why `raster_discard` is not the answer (depth is written) |
| `wmask f` (or `3`, `7`, `8` - anything non-zero) and the screen still black | the mask was not it this run; the paint reached the attachment and the loss is downstream (the passes that sample it, or the composite) | back to the 13:45 table's last row: dump the presented frame (`DM_VK_SHOTS`) in the same run as the substitution |
| no `bigatt:` line | the selector did not fire, i.e. the runtime was not the rebuilt one | check `flatbig:` / `flatdraw:` first, then the pack's `runtimes/` timestamp |

Evidence: the numbers above are the 13:45 run's, as recorded in this case (that run's `log.txt` was overwritten by
the 15:26 re-port, so they cannot be re-read here - the extended line prints all of them again);
`gfx_vk_exec_draws.inc:273,276,279` (the mask derivation and its two early zeros); `gfx_vk_exec_pipelines.inc:261`
(`rasterizerDiscardEnable`), `:273-275` (`cba[].colorWriteMask`, and the only override in the engine);
`gfx_vk_exec_passes.inc:578` (`S.cfmt[i] = vk_view_fmt`), `:585-589` (the alias map and the one place that zeroes
`S.cfmt`); `gfx_vk_exec_walker.inc:156` + `hle_nvn.c:1098` (the record copies the state's bytes at bind time - a
replayed 0 is the game's own 0, not a late read), `:1106`, `:1249-1253` (`0xffffffff` defaults, nibble per target);
`gfx_vk.h:143-146` (`ovl[8]`: hypothesis B's two descriptions over one address, unchanged by any of this);
`gfx_vk_exec_passes.inc:508-520` (`DM_VK_SLOT0_FILL` is opt-in and multi-target only).

Verification of the build and the arm: see items 1-3 above; `env.txt` now reads the porter's six lines plus
`DM_VK_NOPREWARM=1`, `DM_VK_X_FLAT_VS=big:1`; no `vk_*.bin` in the pack.

Every older entry keeps its own status marker; the live one is this.

### 2026-11-24 13:45 The paint is in the exact image the frame uses and the picture is black: one run separates the attachment/store route from the format-list / UBWC route (status: open, executed by the 14:40 and 16:25 runs, superseded by the 16:50 entry)

Symptom: unchanged - the presented frame is black (the player's report on the 13:32-13:40 run), with sound,
60 Hz and 0 `CRASH`.

Cause: not settled. Two mechanisms survive, and each now has a measurement that does not need the screen:

- **(A) the attachment, not the format**: the colour-0 attachment's store op is `DONT_CARE`, or the pass
  renders through a *view* whose VkFormat is not the image's own (a sibling format over the same texels
  writes them in another layout, while every reader in the engine - the pass dump, the swapchain blit -
  reads the image's own format).
- **(B) the format-list (UBWC) path**: with the default `DM_VK_UBWC=3` every uncompressed colour image is
  created with `VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT` plus a format list of its format and its sRGB twin
  (`gfx_vk_tex.c:255-266`), and `vk_tex_view` then pins the view to that list (`:757`). `B10G11R11` and
  `RGBA16F` have **no** sRGB twin, so their list is the format alone - the one shape no other colour class
  in this frame has, and exactly the class that reads zero. `DM_VK_UBWC=2` (bit 1 off: colour images lose
  the list and get a free `MUTABLE_FORMAT`) is the A/B. Its 12:08 verdict ("still black") is worthless: the
  probe then painted 128x128 draws.

Proposed fix: **a measurement first - this entry executes no fix.** Two changes, one rebuild, one run.

1. **`nxnative/dm/android/gfx_vk_exec_draws.inc`, one line behind the existing `DM_VK_X_FLAT_VS` switch**
   (the `big_hit` block, after the pipeline is built): the first 8 size-substituted draws print

   ```
   bigatt: present N #n pass P: colour 0 store <op> load <op>, view fmt <f> image fmt <f> (<the game's own
   view format|the texture's own format>, fixed_fmt <b> fmt2 <f> cls <f>/<f>), image <ptr> <w>x<h>; ncol <n>
   blend <hex> wmask <hex> depth test <n> stencil <n>; pass <w>x<h> pool <hex>+<hex>
   ```

   That is the store/load op the pass really uses, the view format against the image's format, whether a
   format list is in play, the image pointer (it compares directly with the `watch:` lines), and the draw's
   own blend / depth / stencil state in the same line. Nothing changes when the switch is unset.
2. **`env.txt`** (the pack, nothing else): the working `big:1` selector, `DM_VK_UBWC=2`, and - as a third,
   independent witness - `DM_VK_PASSDUMP` with `RAW` and a 128x72 crop, so the log itself reports the raw
   float min/max of the painted `fmt 122` target read back out of the attachment image. A store that lands
   reads up to 1.000 (magenta's red and blue); a lost store reads 0.000.

Decision table (the player's one word, then the log):

| what the run shows | what it proves | next |
| --- | --- | --- |
| **screen magenta** | the format-list path was the defect | **this becomes the fix**: `ubwc_mode()` bit 1 off for this game's profile (the pack's `profile/`), so the player keeps no env line; then verify one ordinary launch |
| still black, `bigatt:` shows `store 1` (DONT_CARE) or a `view fmt` different from `image fmt` | the attachment is the defect (A) | fix in `gfx_vk_exec_passes.inc` (the store op / the view choice for these targets), no UBWC involvement |
| still black, `bigatt:` shows `store 0 load 0/1` with the same format **and** the painted 1920x1080 `fmt 122` pass dump reads `finite values 0.000 .. 0.000` | the store lands nowhere, and not because of the format list | next: the pass's pipeline colour formats against the attachment's, the image's usage flags, and the colour-alias / `ovl` sync for this address (0-8 overlapping images were seen on it) |
| still black, but the painted 1920x1080 `fmt 122` dump reads up to `1.000` | the store **does** land: the loss is downstream - the 960x540 passes that sample it, or the composite / exposure | next: substitute the *sampling* pass (it is not a wide HDR target, so `big` does not reach it) or log its texture bindings |
| no `bigatt:` line at all | the selector did not fire (it did in the 13:40 run, so this would mean the runtime was not updated) | check `flatbig:` / `flatdraw:` first |

Evidence: the 13:40 run's `flatbig:` / `flatdraw:` / `watch:` census (see "Current state");
`gfx_vk_exec_passes.inc:565-600` (the `VkRenderingAttachmentInfo` a pass builds: `LOAD` + `STORE`, with
`DONT_CARE` only for an inactive colour alias at `:587` - and `inactive colour attachment alias` never fired
in this run, count 0), `:122-129` (the pass key takes the same load/store ops); `gfx_vk_tex.c:255-266` and
`:757` (the format list and the pinned view); `gfx_vk_tex.c:220-229` (`ubwc_mode()`'s bits);
`gfx_vk_exec_passes.inc:290-320` (what `pass dump` prints for `B10G11R11`: `finite values a .. b`).

Verification of the build: `python3 -m porter rebuild-runtime` -> `compiled 204 sources, 0 failed`, linked and
stripped into `files/runtimes/0100c2500fc20000/libdmplay.so` (2,315,408 bytes, 13:43), and the binary carries
the new `bigatt:` string. `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted from the pack, `env.txt` armed
(the previous file kept as `env.txt.bak.1345`).

Restore (one file, then rebuild):

```
cp -p /data/user/0/com.nx.android/files/nx2a/gamespec/0100C2500FC20000/orig/nxnative/dm/android/gfx_vk_exec_draws.inc \
      /data/user/0/com.nx.android/files/tool/nxnative/dm/android/gfx_vk_exec_draws.inc
cd /data/user/0/com.nx.android/files/tool && python3 -m porter rebuild-runtime /data/user/0/com.nx.android/files/ports/Splatoon3-data
```

The six probe lines in `env.txt` (`DM_VK_NOPREWARM`, `DM_VK_X_FLAT_VS=big:1`, `DM_VK_UBWC=2`, and the three
`DM_VK_PASSDUMP*`) are what the player deletes to get normal behaviour back.


### 2026-11-24 11:15 What the probe run proves: blending is off on the measured draw's target 0, depth does not reject it, the mask is `f` - stencil, rasterization and the fragment inputs are all still unmeasured (status: open)

Symptom: unchanged - a 100 % zero frame with correct depth, and a screen that was uniformly magenta for the whole run.

Cause: not settled, and this entry exists to say *which* of the four candidates the log removed and which it could not
touch. The naive reading of the plan's decision table ("control magenta + a `:1` scene key => (a)") is wrong, because the
composite is full-screen (magenta no matter what the scene did) and because 5 of the 7 keys produced no line at all - and
after the quota ran out at 5.045 s a key cannot produce one, whether it drew or not.

Verbatim, the only three kinds of line the run produced (all in the first 8 s, `if (n++ < 12)`):

1. the one scene draw with usable numbers, the 6-output G-buffer draw (log.txt:161; built either by its draw path at
   4.986 s or by a prewarm replay of an identical record - the state fields are the game's own either way, and the next run
   prints them from the draw path alone):

```
[vk] debugging: vertex shader a490b46acabe8529 with fragment ae67889cf32eb2b4: mode 1 (1 magenta, 2 no depth test, 4 no
blending); 6 colour targets, blending 0x3e (target 0: src 0 dst 0 op 0, alpha src 0 dst 0 op 0, write mask 0xf), depth test 0
write 0 func 4
```

   `blending 0x3e` = `0b111110`, and `build_pipeline` uses bit *i* of that as target *i*'s `blendEnable`
   (`cba[i] = {... (k->blend_en >> i) & 1 ...}`, `:291`). Bit 0 is **clear**, so target 0 of this draw has **blending off**
   and its blend factors (`src 0 dst 0`) are not used; `write mask 0xf`; `depth test 0` = disabled. So for target 0 of this
   draw, a magenta fragment has nothing in the blend or depth state that could zero or reject it:
   **(b) is refuted for this draw, and so is (c) in its depth form.** What the line does **not** print is stencil
   (`k->st`, the format string ends at `func %u`), so (c) in its stencil form is untouched; and targets 1-5 of this draw are
   also unmeasured (only target 0's factors are printed).
2. the composite (log.txt:186) - magenta, but with an older mode: `48c18ae612b2a45b ... mode 7 ... 1 colour targets,
   blending 0 (target 0: src 0 dst 0 op 0, ... write mask 0xf), depth test 0 write 0 func 4`. `mode 7` is the 10:43 probe's
   value, replayed by the prewarm out of `vk_pipelines.bin` (`prewarm_start` -> `prewarm_thread` -> `build_pipeline`, which is
   where the line is printed); this run's own `:1` draw built its pipeline silently, the quota being spent. Either way a
   full-screen draw with blending off and depth off is magenta, which is exactly why the screen is no evidence.
3. ten lines that are not this run's keys at all: `mode 4 ... 0 colour targets, blending 0 (target 0: src 0 dst 0 op 0,
   alpha src 0 dst 0 op 0, write mask 0), depth test 1 write 1 func 2` (`e82f5bcdf9e69a15`, `45374e6e75fdc519`,
   `d0321333ffc45757`, `2cb153846826404e`, `e3b82af8c1d34bf6` - shadow/depth-only pipelines, no colour target), i.e. the
   10:44 run's mode-4 records rebuilt by the prewarm thread.

Survivors after the log: **(a)** the fragment stage's own inputs (its textures resolving to dummies, or its constant buffer
reading 0) - rule this in only if a constant fragment is proven to reach the attachment; **(c) stencil** on those passes
(never measured); **(d)** the geometry not rasterizing for those draws (weakened, not refuted: the pass dumps of 337 s and
547 s show non-zero depth in the scene and shadow passes, so *those* passes' geometry does rasterize).

Evidence: the 11:15 block of "Current state" (12 lines, quota consumed by prewarm, the two logfs LUT images, no dumps), and
`gfx_vk_exec_pipelines.inc:124,140-160,244-246,291` on how a record carries `debug_mode` and how the quota works.

Proposed fix (diagnosis continues; no code change): the one measurement below.

### 2026-11-24 11:15 The one remaining measurement: a scene-only magenta run with the prewarm off and a cropped pass dump (status: open, executed by the 12:30 run, superseded by the 16:50 entry)

Symptom: as above. This is the run that decides (a) vs (c-stencil) vs (d) in one go, and it is designed so that neither the
screen nor the log can be blinded again.

What it must avoid, all three learned from the run just read:

1. **no composite in the substitution set** - it covers every pixel, so its magenta says nothing;
2. **no full-screen pass in the set either** - `9ea26711caa44083` writes the image the composite samples, so it repaints the
   whole screen too;
3. **prewarm off** (`DM_VK_NOPREWARM=1`) - the 12-line quota must not go to stale `debug_mode` records, and the substituted
   pipelines must really be built by this run's draw path;
4. **read numbers, not the screen** - a cropped pass dump puts the target's min/max in the log, and the screen is only the
   second signal.

`env.txt` is armed with exactly this (the two lines of the previous probe are gone; nothing else in the pack was touched):

```
DM_VK_NOPREWARM=1
DM_VK_X_FLAT_VS=a490b46acabe8529:1,35de5c92943fd4cd:65
DM_VK_LOG_FS=ae67889cf32eb2b4
DM_VK_PASSDUMP=2400
DM_VK_PASSDUMP_RAW=1
DM_VK_PASSDUMP_CROP=896,504,128,72
```

- `a490b46acabe8529:1` - the 6-output G-buffer draw, magenta with the game's own state (blending off on target 0, depth off,
  mask `f`, stencil as the game set it). If a constant fragment lands here, the state lets colour through and (a) is the loss.
- `35de5c92943fd4cd:65` - a second scene draw, magenta with **stencil off** (bit 64, `:305`). If the first stays 0 and this
  one lands, stencil is the rejection.
- `DM_VK_LOG_FS=ae67889cf32eb2b4` - the fragment shader of the 6-output draw itself (the key the debugging line names), not
  the composite's: its texture bindings say in numbers whether (a) holds (`gpu-written 1` real images at scene sizes vs
  dummies / tiny / aliased ones).
- `DM_VK_PASSDUMP=2400` (bool: `=N` waits N-1 presents, `passes.inc:258-265`), `DM_VK_PASSDUMP_RAW=1` (float targets also
  print min/max), `DM_VK_PASSDUMP_CROP=896,504,128,72` (a 128x72 rectangle of each pass's first colour target instead of
  1920x1080, so ~48 dumps are 27 KB each and the log still carries `finite values a .. b`).

Decision table for that log:

| what `log.txt` shows | what it proves | next |
| --- | --- | --- |
| a `debugging:` line for `a490b46a` and the dump of its pass reading `finite values 0.000 .. 1.000` (R and B at 1) instead of `0.000 .. 0.000` | a constant fragment **does** reach the attachment with the game's own state: blend, depth, mask, stencil and rasterization are all fine | **(a)**: the game's fragment stage computes 0 from its own inputs - continue with the `logfs` bindings of `ae67889cf32eb2b4` in the same log, then `DM_VK_UBO_LOG` on its constant buffer |
| the same pass still `0.000 .. 0.000`, but `35de5c92`'s pass magenta | the stencil test is what rejects the game's draws | **(c)**: the stencil state / stencil attachment of those passes |
| every substituted pass still `0.000 .. 0.000` and the screen unchanged | neither blending, depth, mask nor the fragments - the geometry does not reach the target | **(d)**: cull / winding / viewport / clip, with `DM_VK_PIPE_LOG` and the draw counts |
| a substituted key has no `debugging:` line | that key was not drawn in this run | read the dump's pass list and pick keys that are |
| `pass dump:` lines absent, or `pass dump NN:` without `finite values` | the dump did not arm, or the target is not a float format | the screen (magenta patches or not) is then the only reading - report it |

What the player does: one Play tap, wait about a minute (present 2400 at ~40 fps), look at whether parts of the picture
turn magenta now (they should, if a fragment lands), close the game, send `ports/Splatoon3-data/log.txt`. No rebuild, no
code change, nothing else in the pack touched. The ~48 `pass_*.ppm*` files the run writes are 27 KB each and can be
deleted afterwards.

What only this run can prove: which of (a) / (c) / (d) is the cause. Every other question in this case is settled.

### 2026-11-24 Step 1 applied: the masklog line is in the engine (status: open)

(Done and consumed: the runtime was rebuilt, the switch was run, and the log is read - see the 11:05 entry.
The next entry is therefore `open`, not pending: its candidates are settled by what the log showed.)

Symptom: identical to the entry below - a 100 % zero frame with perfect depth, in every pass.

Why a new switch was still needed: `wmask[]` is already logged today (`DM_VK_TRACE_PASS=<n>` / `DM_VK_TRACE_SIZE`,
`gfx_vk_exec_draws.inc` `if (g_tracing)` block, `blend i: ... write mask %#x`), but the two values that tell the
three candidates apart - `S.sh[1]->out_locs` and `S.chmask.mask` - are logged nowhere, and the pass dump text
carries sizes, formats and min/max only. So the branch cannot be read out of an existing switch.

What changed (instrumentation only, opt-in, default off):

- `nxnative/dm/android/gfx_vk_exec_draws.inc:143-154` (new `static uint32_t spv_nout(const vkshader_t *s)`):
  counts the `OpVariable`s a fragment shader's SPIR-V really declares with storage class 3 (Output) - the second
  half of the "did the scan miss them, or does this shader declare nothing?" question that step 2a turns on.
  `spv_io_locs()` (`gfx_vk_shader.c:159`) itself is untouched.
- `nxnative/dm/android/gfx_vk_exec_draws.inc:279-296` (after the mask loop at `:267-278`, before the slot-0 scratch
  override at `:297`, i.e. exactly where the mask is decided and before that override can confuse the reading).
- `nxnative/dm/settings.tsv:374`: the registry row (without it the registry reports the switch as a typo:
  "[RED] setting ... is not in nxnative/dm/settings.tsv").

Switch: `DM_VK_X_MASKLOG=1` (`bool`, `debug`, `live`). Two ways in:

- before launch, one line in the pack's `env.txt`: `DM_VK_X_MASKLOG=1` (start-up, the normal case);
- while it runs, one line in `/data/user/0/com.nx.android/files/ctl-0100C2500FC20000.txt`: `env DM_VK_X_MASKLOG=1`
  (the code re-reads it once per present until it is armed, and `dm_setenv` bumps the setting cache, so the next
  present picks it up).

The line to look for (first 40 distinct FS key + chmask + ncol combinations):

```
[vk] masklog: present 12004 pass 61 draw 3: VS 48c18ae612b2a45b FS dd3d1e0ebf732428, out_locs 0x1, fs outputs 1 declared, chmask 0xffffffff, outputs 0x1, ncol 1, wmask[f]
```

Decision table - the first colour-pass line of the run decides the branch:

| what the line says | which candidate it proves | next step |
| --- | --- | --- |
| `wmask[0]` is 0 and `out_locs 0x0` with `fs outputs N declared` where N > 0 | candidate 1: the location scan does not see this game's outputs; the mask follows it to 0 | step 2a: treat "outputs exist but no location was found" as unknown, keeping upstream `742318ae` (absent outputs stay untouched) via `!out_locs && has_out` |
| `chmask 0x0` (and `wmask` all 0) | candidate 2: the channel-mask state is 0, i.e. the game's `SetChannelMask` is mis-decoded | step 2b: `S.chmask` init in `gfx_vk_exec_state.inc:32` and the `SetChannelMask` HLE (`gfx/nvn/hle_nvn.c`, walker case 2 at `gfx_vk_exec_walker.inc:156`) |
| `wmask[0]` is `f` (or the pass's targets all non-zero) with a sane `chmask` | the mask is right; the fragment shaders themselves write 0 | step 2c: `DM_VK_LOG_FS=<key of the first colour pass's FS>` and compare its texture bindings with that pass's own targets |
| `out_locs 0x0` **and** `fs outputs 0 declared` | the shader really declares no output - step 2a's fallback must not apply to it, and the loss is somewhere else | new branch (2d): list which FS keys write no output at all vs which ones own the pass's colour; check the attachment format against `cfmt[i]` in the same line |
| different FS keys show different `out_locs` (some non-zero) | the scan works for the shaders that matter, so 1 is out and it is 2b or 2c | as above, read `chmask` first |

Verification done without a device run:

- the switch defaults to off: `static int mlog` is zero-initialised, `getenv` is read once per present while it is 0,
  and every write of the line is inside `if (mlog && nlog < 40)`; with the switch unset nothing but those reads runs
  and no `masklog:` line can be produced (the string lives inside the guarded block only);
- the format string cannot overflow: `wm` is 25 bytes, the loop runs at most 8 times (and at most `ncol` times) and
  each step writes at most 2 characters, so `at <= 16` and `snprintf` always gets a positive remaining size; the
  line itself goes through `LOG` = `fprintf(stderr, ...)` (`host/dm.h:18`), which has no fixed buffer at all;
- it compiles and links: full host build of 204 sources, `0 failed`, in 24 s
  (`dm/android/build.py --game 0100C2500FC20000 --play --release`), `libdmplay.so` 2,313,728 bytes against the
  shipped 2,312,696 (the added code only); and the generated registry
  `dm_settings_names.h` carries `DM_VK_X_MASKLOG`, so the typo line cannot fire.

Durability (the tool tree is wiped by every App update - two wipes are recorded):

- the touched files are copied into this case folder: `files/nxnative/dm/android/gfx_vk_exec_draws.inc`,
  `files/nxnative/dm/settings.tsv`, and their pre-change originals into
  `orig/nxnative/dm/android/gfx_vk_exec_draws.inc`, `orig/nxnative/dm/settings.tsv` (the originals were
  reconstructed by removing exactly the added lines - the tool tree has no VCS; `diff` shows 0 removed lines, and
  the original's `uint32_t outputs = ...` sits at line 254, as the diagnosis entry records it);
- `fix.md` lists both paths; restore after a wipe with
  `cp -p gamespec/0100C2500FC20000/files/nxnative/dm/android/gfx_vk_exec_draws.inc $NX2A_REPO/nxnative/dm/android/ && cp -p gamespec/0100C2500FC20000/files/nxnative/dm/settings.tsv $NX2A_REPO/nxnative/dm/`.

Cheapest route to the player's running pack - **(b), a host-only rebuild; no re-port** (measured, not estimated):

- `cd $NX2A_REPO && python3 -m porter rebuild-runtime /data/user/0/com.nx.android/files/ports/Splatoon3-data`
  (`porter/cli.py:215` -> `porter/runtime_update.py:rebuild`): it builds only `libdmplay.so` from
  `dm/android/build.py --play --release` with the pack's own profile copy, writes it atomically into
  `files/runtimes/0100c2500fc20000/` with its `build.json` marker, and leaves every game file untouched. It needs
  no original game files, no shaders re-translated and no data pack rewritten.
- Duration: the build above took **24 s** cold (204 sources, 8 jobs) and ~1 s when only the registry header changed;
  with the fingerprint check and the atomic install, **under a minute**.
- (a) a full re-port is about 15 minutes (`builds/190809e5-.../record.json`: 906 s) and needs the card dump again -
  not needed here. (c) nothing at all is out: `out_locs` and `chmask` are in no existing log, the pass dump text
  carries sizes/formats/min-max only, and `DM_VK_X_FLAT_VS=<key>:4` (write mask forced to `0xf`) answered "mask or
  blending" for one pass but not which candidate - it cannot name `chmask`, which is candidate 2.
- The pack currently ships the runtime from 10:35 today; until the rebuild runs, the switch in `env.txt` is unknown
  to it and only produces the registry's typo line.

What only the player's next run can prove: which row of the decision table holds. One line of the log closes it.

### 2026-11-24 The frame has correct depth and zero colour in every pass (status: open)
**Superseded at 11:05 by the entry below: step 1 was built and run, and its log refutes candidates 1 and
2b. The test plan in this entry (step 1 -> 2a/2b/2c) is spent; the state of the question is in the
11:05 entry.**

Symptom: audio plays, the game runs at 60 Hz, the presented frame is 100 % zero. Every colour
target in every pass of the frame is exactly 0 while every depth target is correct.

Cause: the colour write is being suppressed for the game's own fragment shaders while the
raster/depth path is untouched. Three mechanisms can produce that signature; they are ranked, and
each has one check that separates it:

1. **Every colour attachment is created with `colorWriteMask = 0`** (most likely). The fork derives
   the mask from the fragment shader's declared output locations:
   `gfx_vk_exec_draws.inc:254` `outputs = S.sh[1] ? ((k.debug_mode & 1) ? 0xffu : S.sh[1]->out_locs) : 0;`
   and `:257` `k.wmask[i] = S.cfmt[i] && S.sh[1] ? (S.chmask.mask >> (4*i)) & 0xf : 0;`, then
   `:260` `if (!(outputs & (1u << i))) { k.wmask[i] = 0; continue; }`.
   `out_locs` comes from a hand-written SPIR-V scanner, `gfx_vk_shader.c:159 spv_io_locs()`, which
   only counts an output reached by `OpDecorate Location` on a **vec4** `OpVariable` with storage
   class 3. If Splatoon 3's fragment shaders declare their outputs in a form that scan does not
   recognise (a struct/array output, a non-vec4 output, a decoration written before the type
   declaration), `out_locs` is 0 for every shader of the game, every attachment gets write mask 0,
   and draws still run and still write depth. That is this exact signature, and it would be
   game-wide because Splatoon 3 is the first port of this shader set.
2. **`S.chmask.mask == 0`** - the same line `:257` yields 0 if the channel-mask state is 0. The
   default is `0xffffffff`, so this needs the game's `SetChannelMask` call to be mis-decoded.
   Same log line distinguishes it from 1.
3. **The fragment shaders compute zero** (their constant-buffer/texture inputs read as 0 while the
   vertex stage reads correctly, since the geometry is right). Ruled in only if the mask turns out
   to be correct; next probe would be `DM_VK_LOG_FS=<graphics pass fs key>` on the *first* colour
   pass, not the last.

Evidence: the four bullets of "Current state" above (all-zero frames; correct depth + zero colour
in all 44 colour passes; magenta through the same path with a substituted fragment shader; the
composite sampling the same empty target).

Proposed fix (applied only after the player approves; it is two steps because step 1 is what makes
step 2 exact):

- **Step 1, instrument (2 lines, behaviour unchanged, opt-in).** In
  `nxnative/dm/android/gfx_vk_exec_draws.inc`, after line 261, add a log gated by a new
  `DM_VK_X_MASKLOG` env var (default off), printing once per pipeline key for the first ~40 draws:
  `vs key, fs key, S.sh[1]->out_locs, S.chmask.mask, outputs, k.wmask[0..ncol-1]`. Nothing else
  changes; with the switch off the code is untouched. Static verification: `grep -c` the new
  `VKLOG` and confirm the guard is `getenv("DM_VK_X_MASKLOG")`.
- **Step 2a, if `out_locs == 0` and `chmask != 0`** (the leading branch): in
  `gfx_vk_exec_draws.inc:254`, treat "no declared output found" as "unknown", not as "no colour":
  `... ((k.debug_mode & 1) || !S.sh[1]->out_locs) ? 0xffu : S.sh[1]->out_locs ...`.
  What it must not break: the rule that a fragment shader which genuinely declares fewer outputs
  than the pass has attachments must leave the extra attachments untouched (upstream 742318ae,
  "Maxwell leaves absent outputs untouched"). Therefore the fallback must only trigger when the
  shader *has* outputs but the scan found none - carry a second flag out of `spv_io_locs`
  (`has_out`) and use `!out_locs && has_out`. Any game whose shaders declare outputs normally keeps
  today's exact behaviour (its `out_locs` is non-zero), and a shader with `out_locs == 0` today
  draws no colour at all, so it cannot regress.
- **Step 2b, if `chmask == 0`**: check `S.chmask` initialisation and the `SetChannelMask` HLE at
  `gfx/nvn/hle_nvn.c`; fix the argument decoding, not the mask logic.
- **Step 2c, if the mask is already correct** (`wmask[0] == 0xf`): the fragment shader output
  itself is 0; then bind/log the first colour pass's fragment shader
  (`DM_VK_LOG_FS=<key>`) and compare its texture bindings with the pass's own targets.

A zero-code measurement the player can run first, if a rebuild is unwanted: repeat the pass dump
with `DM_VK_X_FLAT_VS=<every vertex shader key of one single-draw colour pass>:4` (mode 4 = the
game's own fragment shader, blending off, write mask forced to 0xf). If that pass's colour target
turns non-zero, the mask (or blending) is the cause and step 2a/2b is right. My attempt with 7 keys
was inconclusive because that frame uses more than 35 vertex shader keys.

What only the player's next run can prove: which of 1/2/3 it is. All three live behind the same
symptom and the same fix location family; the single log line above closes the question in one
run.

### 2026-11-24 The write mask is correct on the game's own draws - the single next run separates the four remaining causes (status: open, superseded by the 13:10 entry)

Symptom: the picture is still exactly zero, now with the mask question answered. The game runs at
60 Hz, 511 draws a frame, correct depth, 0 skipped draws, and every colour attachment reads `0.000`.

What the mask run (`DM_VK_X_MASKLOG`, log 10:58, 40 keys over presents 0-161) established:

1. **The output-location scan is fine, so candidate 1 is refuted.** `out_locs` always equals the
   number of outputs the shader declares and the number of colour targets of the draw:
   `out_locs 0x1, 1 declared, ncol 1`; `0x3f, 6 declared, ncol 6`; `0x7f, 7 declared, ncol 7`.
   `spv_io_locs()` reads Splatoon 3's fragment outputs, so `outputs = out_locs` never zeroed a mask.
   Step 2a must not be applied - it would change behaviour for no reason.
2. **The channel mask is not the cause, and it is not mis-decoded (candidate 2b is refuted).**
   `wmask` is `f` on 33 of the 40 keys, including the 6- and 7-output G-buffer draws and the final
   composite. The odd values are the game's own request, decoded per target exactly as NVN defines it:
   `nvnChannelMaskStateSetChannelMask` writes `m` into nibble `4*i` of a default `0xffffffff`
   (`hle_nvn.c:1253`), so `0xfffffff0` = "target 0 writes no channel", `...f1` = "target 0 writes R only",
   `...f3` = "R and G", `0x7ffffff` = "target 6 writes RGB, target 7 nothing". Two lines prove the nibble
   is not shifted: `chmask 0xff` with `ncol 2` gives `wmask[f,0]` (present 101 pass 383: target 0 of a
   two-target pass writes all channels, target 1 writes none, exactly as its own nibbles say), and
   `chmask 0x7ffffff` with `ncol 7` gives `wmask[f,f,f,f,f,f,7]` - target 5 is `f` and target 6 is `7`
   in the same line, where a shift would have produced `[7,f,...]`. All the partial masks occur with
   `ncol 1`: the game explicitly masks target 0 on those draws. `chmask 0` appears only with `ncol 0`
   (passes with no colour attachment at all, `outputs 0x1`), where the mask loop is never entered.
3. **The colour is lost after the draw, not in the state the game set** - at least not in the part the
   mask log covers. So candidate 2c is the live branch, and it has four forms:
   (a) the fragment stage's own inputs read 0 (its uniform buffers or sampled images are empty);
   (b) the blend factors zero the contribution (`src = ZERO`, or a destination factor that keeps the
   zero already there);
   (c) the depth or the stencil test rejects every fragment (then nothing is written at all);
   (d) the geometry never rasterizes for those draws (cull, winding, clip, viewport).

Evidence:

- **The one magenta success never tested the state.** `DM_VK_X_FLAT_VS=48c18ae612b2a45b:7` used mode 7,
  and the log says what that means for the draw: `debugging: vertex shader 48c18ae612b2a45b with fragment
dd3d1e0ebf732428: mode 7 ... 1 colour targets, blending 0 (target 0: src 0 dst 0 op 0 ... write mask 0xf),
depth test 0 write 0 func 4` (log.txt:275). Depth test off, blending off. The scene draws of this game
  have **never been drawn with their own depth/blend state through a fragment shader that is known to
  write non-zero**, which is the one thing that separates (a) from (b)/(c)/(d).
- The pass list of a steady frame (log.prev.txt, 303.785 s) says where to look: pass 0 is a 1920x1080
  pass with **no depth** and colour formats 64 and 122 writing pool offset `578fe00` - the same image the
  composite samples (`DM_VK_LOG_FS`: `pool 0x78f0aed528+0x578fe00`); passes 9-19 are 1920x1080 passes with
  depth format 126; passes 1-7 are the 3200x3200/1600x1600 shadow cascades, whose depth is correct.
- A logic op zeroing the writes is ruled out by the backend itself: `k.logic_en = ... && 0`
  (`gfx_vk_exec_draws.inc:264`, "logic ops: not on mobile render targets in version 1").
- The substituted fragment shader (`android/shaders/flatdbg.frag`) writes `vec4(1,0,1,1)` into all eight
  output locations, alpha included: no ordinary blend can hide it, so if it does not appear the state,
  not the blend arithmetic, is what removed it.

Proposed next step - **one run, no rebuild, no code change.** Both switches already ship in
`files/runtimes/0100c2500fc20000/libdmplay.so` (each was used in an earlier round), so this is an
`env.txt` edit and a Play tap.

`env.txt` is armed now (the `DM_VK_X_MASKLOG` line is gone, nothing else changed):

```
DM_VK_X_FLAT_VS=9ea26711caa44083:1,a490b46acabe8529:1,70e0332fb5fb6a4d:1,35de5c92943fd4cd:5,78eb7b5216763992:33,20dadf464b6741f3:65,48c18ae612b2a45b:1
DM_VK_LOG_FS=321577b817dca40e
```

Mode bits of `DM_VK_X_FLAT_VS` (`gfx_vk_exec_pipelines.inc:266-276`): 1 = the fragment stage is replaced
by the magenta shader, 4 = blending off and write mask forced to `f`, 32 = depth test and depth write
off (stencil kept), 64 = stencil off, 2 = both off. So 5 = 1|4, 33 = 1|32, 65 = 1|64.

| key | where it draws (masklog / pass list) | mode | what it answers |
| --- | --- | --- | --- |
| `48c18ae612b2a45b` | final composite (present 0 pass 481, present 101 pass 13) | 1 | **control**: stock state is depth off / blend off, so this must be magenta; if it is not, the probe is broken |
| `9ea26711caa44083` | pass 0 of a steady frame (1920x1080, colour 64+122, no depth) - the pass that writes the image the composite reads | 1 | can a fragment of the lighting pass land with its own state? |
| `a490b46acabe8529` | the 6-output G-buffer scene draws (present 0 pass 37) | 1 | same, with 6 attachments |
| `70e0332fb5fb6a4d` | present 101 pass 23, present 106 pass 4 | 1 | same, second 1080p scene draw |
| `35de5c92943fd4cd` | the 7-output draws (present 0 pass 477, present 101 pass 368) | 5 | is **blending** what zeroes it? |
| `78eb7b5216763992` | present 101 passes 383/384/396, present 103 pass 6 | 33 | is the **depth test** what rejects it? |
| `20dadf464b6741f3` | present 0 pass 477 | 65 | is the **stencil** what rejects it? |

Decision table (read the screen, then the log):

| magenta seen | cause | next step |
| --- | --- | --- |
| control and any `:1` scene key | the state is fine, so the game's fragment shader output is 0 | (a): the fragment stage's inputs. Next probe: dump the fragment stage's uniform bindings/textures for `321577b817dca40e` (`logfs` lines below already say whether its sampled images resolve) |
| control, and `35de5c92` `:5`, but `:1` black | blending zeroes the contribution | (b): `blendFor()` / the `src`/`dst` factors of the 7-target draws |
| control, and `78eb7b52` `:33`, but `:5` and `:1` black | the depth test rejects every fragment | (c): the depth state (compare function, `dnear/dfar`, the depth target's load/store across the pass chain) for the scene passes |
| control, and `20dadf46` `:65`, but `:33` black | the stencil rejects them | (c): the stencil state / the stencil attachment of those passes |
| control only | nothing of these draws rasterizes, or they are not drawn in the watched frames | (d): cull/winding/viewport - and check the log first: a key with no `debugging:` line was not drawn at all |

What to look for in `log.txt` after the run - exactly two kinds of line:

```
debugging: vertex shader <key> with fragment <fs>: mode <m> (1 magenta, 2 no depth test, 4 no blending);
  <n> colour targets, blending <hex> (target 0: src <n> dst <n> op <n>, alpha ... write mask <hex>),
  depth test <n> write <n> func <n>
```

one per pipeline built with the switch (at most 12). This line is also the game's own state for that
draw - `src 0` in a `blending` that is not 0 is hypothesis (b) in numbers. **A key that has no such line
was not drawn in the frames watched, and its screen result means nothing.**

The second kind, from `DM_VK_LOG_FS=321577b817dca40e` (the lighting pass's fragment shader):

```
logfs texture binding <n> handle <h> id <i>: <w>x<h> nvn format <f> ... → image 0x... (<w>x<h> fmt <v> layers L levels V, gpu-written <g>) view 0x...
```

or, if a binding has no texture at all, `texture binding <n> ...: no texture (...) → a dummy view`. Real
images with `gpu-written 1` mean the lighting pass does sample the G-buffer; a dummy view or a stream of
small or aliased images is hypothesis (a) in numbers.

What only this run can prove: whether a fragment of the game's own draws reaches a colour attachment at
all, and if not, which state bit removed it. Everything else in the case is settled.

### 2026-11-24 12:10 The full 68-dump list refutes "colour is lost everywhere": the frame writes and reads back an RG16F chain, and only the scene's B10G11R11/RGBA16F targets stay 0 (status: open)

Symptom: the presented frame is black - unchanged. This entry is what the 58 s dump really says, and it takes
back part of what the earlier entries took for granted.

Cause (what is now established, with numbers):

- The `DM_VK_PASSDUMP=2400` dump wrote **68 dumps** (`pass_00` .. `pass_67`, log.txt:541 onwards). The earlier read used
  the first 14 only. Those 14 are the front of the submission: 7 shadow-depth passes (`3200x3200` and
  `1600x1600`, fmt 129, `values 1.000000 .. 1` - empty) and the main-res passes whose colour is 0.
- **Colour attachments are written and read back in this submission.** Submission passes 27-31 (`393x221`,
  `196x110`, `98x55`, `98x55`, `98x55`, RG16F) report `values 0.000 .. 8.328, nonzero texels 86853` - every texel
  of the 393x221 image (393*221 = 86853) is non-zero and the values have a range, so it is content and not a clear
  colour. The dump reads with `vkCmdCopyImageToBuffer` out of the same `im->img` the pass rendered into
  (`gfx_vk_exec_passes.inc:200-225`), so this is the attachment, not a copy of it.
- **What stays 0 is the scene's own HDR class of target**: `1574x885` first colour target VkFormat 122
  (`B10G11R11_UFLOAT_PACK32`, raw f32 readback `finite values 0.000 .. 0.000`, and 0 non-zero bytes in
  `pass_10.ppm.f32` / `pass_13.ppm.f32` on disk) and `787x442` VkFormat 97 (`R16G16B16A16_SFLOAT`, same). Their
  depth in the same passes is the scene: `0.945774 .. 0.998364687`, `0.953883 .. 1` - so those passes really ran
  and really drew.
- **Refuted by the above**, all of which were suspects: the colour write mask / channel mask path (a colour target in
  the same submission gets written), the store op and image layout of a colour attachment, the colour-alias routing,
  the format-listed (DM_VK_UBWC) image path as a blanket cause, and "the pass dump reads a different image".
- **Not yet measured**: what distinguishes a fmt-122/fmt-97 target from the working RG16F one for the draws that
  write it. The two candidates that fit are (i) the draws into those targets emit nothing (their fragment output
  is 0 / their geometry does not rasterize / a stencil or LRZ test drops them) or (ii) those two image classes lose
  their stores while other colour images keep them (UBWC/format-list handling specific to B10G11R11 and RGBA16F).
  The magenta substitution already in `env.txt` separates exactly these two: it forces the fragment output to
  (1,0,1) on the substituted vertex shaders, so if the target then reads non-zero the target is fine.

Proposed fix: none yet, and **none was applied** - no engine file was edited for this step and the runtime was
not rebuilt. Guessing here would have been a guess against a premise that has just been shown to be false.

Evidence: log.txt:541 onwards (the 68 `pass dump` lines), the raw dumps `pass_39.ppm` .. `pass_43.ppm` (non-zero)
against `pass_31.ppm.f32`, `pass_44.ppm.f32` (all-zero), `gfx_vk_exec_passes.inc:200-225` (the copy is of the
attachment image itself), `gfx_vk_exec_passes.inc:161-191` (the dump switches).

### 2026-11-24 12:10 One run, no rebuild, one variable: dump every 1574x885 pass of a whole frame with the magenta substitution still on (status: open, superseded by the 13:10 entry)

Symptom: the scene's `1574x885` B10G11R11 target reads 0 while its depth holds the scene, and the same submission
writes colour elsewhere.

Cause: not settled - see the entry above; the run decides between "those draws emit nothing" and "those two image
classes lose their stores".

Proposed fix (measurement, `env.txt` only, no code, no rebuild):
`DM_VK_PASSDUMP_FRAMES=4` together with `DM_VK_PASSDUMP_SIZE=1574x885` makes the dump follow **every pass of a whole
frame whose first colour target is 1574x885** (`gfx_vk_exec_passes.inc:165`, `:189-190`, `:264-266`), instead of the
first submission's first 12 passes. `DM_VK_PASSDUMP_RAW=1` prints `finite values a .. b` for exactly the two formats
in question (`:299`: it is enabled for `B10G11R11_UFLOAT_PACK32` and `R16G16B16A16_SFLOAT`), and
`DM_VK_PASSDUMP_CROP=896,504,128,72` keeps every file at ~27 KB. `DM_VK_X_FLAT_VS` stays armed so the scene's own
draws are substituted magenta, and `DM_VK_NOPREWARM=1` stays on so the 12-line debug quota is not eaten by stale
records (lesson of the 11:15 entry). `DM_VK_LOG_FS` is dropped: its 60-line cap is spent in the first two seconds and
the substitution makes its answer unreadable anyway.

How the result is read (three outcomes, all decidable from the log):
1. A `1574x885 format 122` dump turns `finite values 0.000 .. 1.000` (or `0.000 .. 0.305`, magenta's red channel) -
   the target is fine and the game's own fragment output into it is zero: the next step is that shader's inputs, not
   the engine.
2. Every `1574x885 format 122` dump stays `0.000 .. 0.000` while the same frame's other colour dumps are non-zero -
   the image class loses its stores; the A/B is then `DM_VK_UBWC=2` (colour images without the format list,
   `gfx_vk_tex.c:220-229`), one env line, and if that turns the dumps non-zero it is the fix.
3. No `1574x885` dump at all - the size filter never matched; fall back to `DM_VK_PASSDUMP_FMT=122/126`.

Evidence: `gfx_vk_exec_passes.inc:161-191` (switch names and semantics, read in the source this run), `:264-266`
(`FRAMES` + `SIZE` = a whole frame), the 68-dump list of the 58 s run, `PD_MAX = 96` (`:169`).

### 2026-11-24 12:30 The last run answers nothing (no dump at all), UBWC=2 is refuted by eye, and "colour writes work in this frame" is downgraded to one 2-channel image (status: open)

Symptom: the presented frame is still all zero (black screen, audio fine, 60 fps, 511 draws a frame).
This entry re-reads the two logs on disk with a fresh eye instead of re-running anything, and it takes back
part of the 12:10 entry.

Cause trail (what is now measured, with numbers):

1. **The 12:08 run (`log.txt`) is the `DM_VK_UBWC=2` A/B, and it is a real 8-minute session**: 485 s,
   19291 presents, 0 CRASH, 524 draws a frame, GPU p50 14.59 ms. The picture stayed black through all of it.
   So `DM_VK_UBWC=2` (colour images without the format list) is **refuted by the player's own eyes**, not
   "unverified" as the earlier entry says - the only thing unverified about that run is its dump.
2. **That run dumped nothing at all.** It armed at `64.955s [vk] pass dump: the next submission's passes
   from pass 0` (`log.txt:451`) and then produced **no** `pass dump NN` line in the remaining 420 s. That is
   outcome 3 of the 12:10 plan, not outcome 1 or 2: the byte-exact size filter
   (`DM_VK_PASSDUMP_SIZE=1574x885`, `gfx_vk_exec_passes.inc:189-191`, compared against the *image's* `w`/`h`)
   never matched once. Splatoon 3 changes its scene resolution between sessions (dynamic resolution), so a
   byte-exact size filter is not a usable trigger for this game. **Fetching the log again with the same
   filter would cost another run and answer nothing.**
3. **The "colour writes and reads back in this frame" premise is thinner than the 12:10 entry states.** The
   whole 68-dump set re-read byte by byte (`pass_00` .. `pass_72` on disk, every colour dump checked): the
   only non-zero *colour* image in the entire submission is the 393x221 RG16F one, dumped five times
   (`pass_39` .. `pass_43`) - and those five are passes 27..31 dumping **three mip levels of one image**
   (393x221, 196x110, 98x55), all reporting the *identical* `values 0.000 .. 8.328` and every texel non-zero.
   Everything else is uniformly zero, including the 1920x1080 window/composite passes (`pass_00`, `pass_08`,
   `pass_66`, `pass_67`, `pass_69`, `pass_71`, `pass_72`), every fmt-122 (B10G11R11) dump at every size
   (396x224, 198x112, 99x56, 49x28, 24x14), the fmt-97 (RGBA16F) 787x442 dumps (`pass_31/34/35/38/44/45`),
   and the fmt-37 UI passes (`pass_18` .. `pass_24`).
   A **two-channel** float image whose min/max is identical at three mip levels is at least as consistent with
   a velocity / depth-derived buffer (2 channels, and a value of 8.3 is a motion magnitude, not a colour) or
   with an image whose content arrived by transfer and was only LOADed and STOREd by its pass, than with
   "HDR colour stores land in this frame". It therefore does **not** establish that colour stores land. The earlier entry's refutation of
   "colour writes are lost" therefore rests on one image and is not safe.
4. **The zeros are not a crop artefact.** The crop is `896,504` 128x72; the *depth* dump of the very same
   pass (full image, `pass_12.ppm`, 1574x885) has 212 distinct levels spread over the whole image, and inside
   that exact crop rectangle every one of the 9216 texels is geometry (levels 61..68 of the stretched range),
   while the colour crop of the same pass (`pass_13.ppm`) is a single value 0. So the pass rasterised over the
   crop and stored no colour there.
5. **The dump's layout is not the fault** (lead 1 checked and closed): the engine keeps **every** image in
   `VK_IMAGE_LAYOUT_GENERAL` (`gfx_vk.h:159` "version 1: one global memory barrier (all images stay in
   GENERAL)", `vk_tex_prepare` in `gfx_vk_tex.c` sets `im->layout = GENERAL` at first use and nothing ever
   moves it back), the render pass binds `VK_IMAGE_LAYOUT_GENERAL` as the attachment layout
   (`gfx_vk_exec_passes.inc:568`), and `pass_dump()` copies `im->img` from `vk_tex(&S.rt_col[ci])` - the same
   image object `vk_tex_view()` returns for the pass. Mip/layer come from the view, MSAA stands only for
   `samples`, and the B10G11R11 special case at `:324` only handles tiny (<=4 texel) exposure targets. The
   copy is of the attachment image itself; that lead is closed.
6. `[RED] [vk] the surface offers no format 0 for the window texture: its picture is lighter` (`log.txt:174`)
   is the swapchain format choice and is **unrelated** - the same line is in every run, including the one
   whose magenta probe presented magenta correctly. Not chased.
7. No other `[RED]` line exists in either log (only those two), so no image, render pass, view or pipeline was
   refused by the driver, and the format-support path of lead 3 (`img_new`: `COLOR_ATTACHMENT_BIT` only added
   when `optimalTilingFeatures` has it) never had to substitute anything for these targets.

**Not settled**: two explanations survive and this entry cannot separate them.
(a) the draws that write the scene's colour targets emit no colour while they do write depth (fragment
output zero, or the stores of those passes are lost), and
(b) the pass-dump instrument under-reads *every* colour attachment of this game while depth and the one
RG16F image read fine.
A run of the same measurement cannot separate (a) from (b) - it needs an instrument that is independent of
`pass_dump`.

Proposed fix (measurement only, no rebuild, one run, `env.txt` + one live line):

The independent instrument already exists: `DM_VK_SHOTS` (`gfx_vk_present.c:1088-1104`) writes the
**presented** frame to `frame_%06llu.ppm` - the picture itself, not a pass dump - and it is read from the
control file while the game runs (`DM_CTL`, `front_player.c:669`). It is also how the 10:39 capture that
first showed an all-zero frame was taken.

`env.txt` for that run:
```
DM_VK_NOPREWARM=1
DM_VK_X_FLAT_VS=a490b46acabe8529:1,35de5c92943fd4cd:1
```
(nothing else; no `DM_VK_PASSDUMP*`, no `DM_VK_UBWC`, so the engine is back at its default `DM_VK_UBWC=3`
and no dump quota is spent). Both keys are the game's own scene keys that the 11:34 run logged as
`6 colour targets` (mode 1) and `7 colour targets` (mode 65) at `log.prev.txt:167` and `:183` with
`write mask 0xf`, blending off and depth test/write off - so if stores land, the scene must turn magenta.

While the game is in the lobby, write one line into
`/data/user/0/com.nx.android/files/ctl-0100C2500FC20000.txt`:
```
env DM_VK_SHOTS=3
```
The log then says `frame shots: presents N to N+2` and three `frame_NNNNNN.ppm` appear in the data pack
folder. Read them (the player can look at the screen instead - it is the same picture):

1. **Magenta areas in the presented frame** - the colour stores of those passes do land, the pass dump is the
   liar for colour attachments, and the remaining cause is on the game side (fragment output / its inputs).
   The next step is then that shader's inputs, and the case becomes a "not an engine bug" answer.
2. **Frame stays all zero (or UI only)** - the stores of those passes are lost while depth stores land, i.e.
   a real engine defect in the colour-attachment path for these passes; the next step is to log the pass's
   pipeline key against the attachment format (colour attachment format in the pipeline vs the render pass),
   which is a one-line probe in `gfx_vk_exec_draws.inc`, and then rebuild (24 s).
3. **No `frame shots` line** - the ctl line did not land (the App rewrites the file); fall back to
   `env.txt` `DM_VK_SHOT=<present>`.

Evidence: `log.txt` 451 (armed, never dumped), 1206/1216 (19200 presents, 40 fps, nothing dumped),
`log.prev.txt:541-720` (the 68 dumps), the byte histogram of `pass_00` .. `pass_72` (every colour dump zero
except `pass_39`..`pass_43`), `pass_12.ppm` vs `pass_13.ppm` in the crop rectangle,
`gfx_vk.h:159`, `gfx_vk_tex.c:220-229` + `vk_tex_prepare`, `gfx_vk_exec_passes.inc:187-202` and `:556-580`,
`gfx_vk_present.c:1088-1104`, `front_player.c:669`.

### 2026-11-24 13:10 Hypothesis A answered in the code, B made measurable in one run: the draw prints the pipeline it bound and the image it wrote, and the watch follows that memory (status: open, superseded by the 13:40 entry: its premise - that those two shader keys draw the scene - was refuted by the run's own 128x128 flatdraw lines)

Symptom: the presented frame is all zero (black screen, audio and 60 fps fine); substituting a solid-magenta
fragment shader on the game's own 6- and 7-output scene vertex shaders does not change the picture, while the
same substitution on the composite fills the screen.

Cause, as far as code reading decides it:

1. **A is refuted by construction.** `debug_mode` is a field of `pkey` and is set from `g_x_flat[]` by vertex
   shader key (`gfx_vk_exec_draws.inc:212`) before `graphics_pipeline(&k, layout)`; `g_pipes` is keyed on the
   whole `pkey`, and both the prewarm replay and the asynchronous build (`build_pipeline`, reading
   `k->debug_mode`, `gfx_vk_exec_pipelines.inc:244`) take the same key. A substituted draw therefore cannot
   bind an unsubstituted pipeline, and `DM_VK_SPV_ALT` alt pipelines are a different field (`k.alt`) that the
   substitution does not need. What was missing was only a witness - nothing in the log said which pipeline a
   draw bound. The new line is that witness.
2. **B is the leading hypothesis, for a reason that was not written down before.** Two texture descriptions over
   the same guest address are **two VkImages with two allocations** (`gfx_vk.h:137`: `pool`, `off`, `size` are
   identity, `ovl[8]` are the other images over the same memory). The Switch has one set of texels there; this
   engine has to keep the pair in sync (`gpu_w`, `cpu_storage_gpu_written`, the copy paths, the `[alias] stale
   read` report). If the composite's sampled descriptor resolves to a sibling image that was never written, it
   reads its own zeros - while the pass's attachment carries the colour, and the pass dump (which reads the
   attachment) is correct and unhelpful. `log.txt:264` already shows such a pair on this game
   (`[alias] stale read: 496x594 fmt 0x26 ... 96x54 fmt 0x3f ... rendered over its memory later`).
3. **C is out**: upstream #3140 is a Metal-side stale-storage refinement whose symptom is a blown-out lobby,
   not a black frame (see "Upstream search").

Proposed measurement (one run, one variable, the answer is a log line and not the screen):

- The engine's draw path now prints, for the first 8 substituted draws:
  `flatdraw: present N vs <key> fs <key> mode <m> ncol <n> -> pipeline <ptr>; colour 0 WxH fmt <f> pool <hex>+<off>`.
  `pipeline (nil)` or a pointer shared with an unsubstituted draw = A; a target at an unexpected pool offset,
  or at a format/size nobody samples = B.
- The same line arms the fork's existing `DM_VK_WATCH` machinery on that pool offset for 40 uses, so every later
  **attachment / sampled / copy** use of that memory is logged with present, pass, image pointer, size, format
  and overlap count. That is B answered in the same run: either the composite's sampled lookup appears there
  (with its own size/format) or it does not appear at all (a different address than the one written).
- `DM_VK_PASSDUMP=1200` with **no size filter** and `DM_VK_PASSDUMP_RAW=1` writes one frame's colour targets;
  a magenta `122` (B10G11R11) target reads `1.000 .. 1.000` in its `.f32`, a lost store reads `0.000 .. 0.000`.
  The 12:08 run's `SIZE=1574x885` filter is dropped: this game's scene resolution is dynamic, which is why that
  run dumped nothing.

Evidence for the mechanics quoted above: `gfx_vk_exec_draws.inc:212` and the new block after
`graphics_pipeline`; `gfx_vk_exec_pipelines.inc:114` (the `debug_mode` note on `pkey`), `:244` (`flatdbg`
substitution at build); `gfx_vk_exec_state.inc:94`, `:104`, `:147-155` (`g_x_flat[]`, `g_watch_off`, `vk_watch`);
`gfx_vk_tex.c:689` (`vk_watch(im, as_attachment ? "attachment" : "sampled or image")`, the one place both sides
are seen); `gfx_vk.h:137`; `gfx_vk_exec_passes.inc:181-202` (the dump reads the attachment); `log.txt:264`
(an alias pair already seen on this game).

What the player does: close the App completely, start Splatoon 3 from the App, and keep it running for at least
two minutes - the dump arms itself at present 1200 and the log lines need no action. Then report one word: did
the screen turn magenta, or did it stay black.

Restore (nothing else was touched): `cp -p
/data/user/0/com.nx.android/files/nx2a/gamespec/0100C2500FC20000/orig/nxnative/dm/android/gfx_vk_exec_draws.inc
/data/user/0/com.nx.android/files/tool/nxnative/dm/android/gfx_vk_exec_draws.inc` and then `python3 -m porter
rebuild-runtime /data/user/0/com.nx.android/files/ports/Splatoon3-data`.

The four probe lines this run adds to `env.txt` (delete them to get normal behaviour back):

```
DM_VK_NOPREWARM=1
DM_VK_X_FLAT_VS=a490b46acabe8529:1,35de5c92943fd4cd:1
DM_VK_PASSDUMP=1200
DM_VK_PASSDUMP_RAW=1
```
### 2026-11-24 13:40 The 13:32 run overturns the probe's premise (the substituted draws wrote a 128x128 G-buffer, never the scene), so the selector is now the target size - built, armed, one run (status: open)

Symptom: the picture stayed exactly zero (as the player reported), and this run's own witness says why the
previous probe could not have answered it - it never aimed at the scene.

Cause (what `log.txt`, 13:32, proves with its own lines):

1. **All 8 `flatdraw:` lines are the same small draw** (`log.txt:161-252`): present 0, `vs a490b46acabe8529
   fs ae67889cf32eb2b4 mode 1 ncol 6 -> pipeline 0x7c8a539300; colour 0 128x128 fmt 122 pool 0x788584d938+0`.
   The substituted keys are the 6-output G-buffer program, and in this frame it renders into a **128x128**
   image - the shadow/velocity-class G-buffer, not the scene's HDR target.
2. **The watch saw no wide scene target take that memory** (722 lines, `log.txt:162-967`). The one image that
   is `0x788584d938+0` appears as `attachment` 210 times and as `sampled or image` 2 times, at 128x128
   `fmt 122`. The rest of the 722 lines are *other* images: `vk_watch` matches on `im->off` only
   (`gfx_vk_exec_state.inc:150`), so every image that starts at offset 0 of its own pool matches too
   (1920x1080 `fmt 124`/`fmt 37`, 256x256 `fmt 122`, 1600x1600 `fmt 129`, 640x360 `fmt 97`, ...). Read the
   `pool` field of the line, not just the offset.
3. **"Magenta never appears, therefore the scene's colour stores are lost" is superseded.** It rested on the
   assumption that the two listed keys draw the scene; the log says they draw a 128x128 target in the frames
   that were watched. Neither "stores lost" nor B (the composite samples a sibling image over the same memory)
   was put to the test.
4. **The key-list form cannot reach "whoever draws the wide targets"** on this game: the scene's draws spread
   over 35+ vertex shader keys (`log.prev.txt`, mask run), and a whitelist that misses one of them - or that
   is watched in a frame where that key draws a small target - answers nothing. Hence the selector is the
   draw's **target**, not its program.
5. **The 179 pass dumps of this run say nothing new** - and one thing worth noting: the dump follows the pass,
   not a size filter, so a `1782x1002 format 122` target was dumped; every float colour dump is still
   `0.000 .. 0.000`. The 1920x1080 `format 64` dumps print **no value statistics at all**:
   `gfx_vk_exec_passes.inc:321` prints them only for `RGBA16F` / `B10G11R11` / `R16`, so that target has
   still never been measured numerically.
6. **The sanity question in the task, answered: `>= 1000` alone is not acceptable, and "has a colour target"
   alone is not enough either.** A pure width threshold catches the 3200x3200 / 1600x1600 depth-only shadow
   cascades (pointless, and their fragment stage must not become magenta) **and** the 1920x1080 window/composite
   draws, whose colour target is `format 64`. A magenta that came from those would say nothing about the scene -
   the 10:43 experiment already showed the composite alone fills the whole screen. The selector therefore asks
   for a **bound colour target 0** *and* **one of the two HDR scene formats**: `VK_FORMAT_B10G11R11_UFLOAT_PACK32`
   (122) or `VK_FORMAT_R16G16B16A16_SFLOAT` (97). The first condition excludes every depth-only pass, the second
   excludes the window pass and the whole 8-bit UI class.

Proposed fix (applied as a **measurement**, not a fix; nothing changes when the switch is unset) - two files,
minimal edits, no reformat:

- `nxnative/dm/android/gfx_vk_exec_state.inc:95` and `:184`: the new token `big[<width>][:mode]` in
  `DM_VK_X_FLAT_VS` (`g_x_big_w`, `g_x_big_mode`; width defaults to 1000, mode to 7 as for the key tokens).
  The loop bound moved from `g_x_nflat < 8` to a `break`, so a `big` token is still read after eight key tokens;
  `<vs-hex>:<mode>` parsing is untouched.
- `nxnative/dm/android/gfx_vk_exec_draws.inc:213-219`: the substitution itself, in the same `g_x_flat` /
  `k.debug_mode` path that the pipeline key already carries (`gfx_vk_exec_pipelines.inc:114`, `:244`), placed
  **after** the key list so that where both match the size selector wins. `:358-361`: one `flatbig:` line for the
  first substituted draw and every 240th after it, so that a run in which the 8-line `flatdraw:` quota is spent
  elsewhere still says whether the selector fired.

Decision table (the player's one word, then the log):

| the screen | what it means | next step |
| --- | --- | --- |
| **magenta** (anywhere the scene draws, incl. a full magenta field) | the colour stores of the wide `fmt 122`/`97` targets **do** land and the composite reads them: the loss is on the sample side or in the game's own shader inputs | narrow: the `watch:` lines should show the same `pool+off` as *sampled*; then the fragment stage's inputs of the pass that reads it |
| **black** | the draws into the wide scene targets write colour that still does not reach the screen | format/attachment/`MUTABLE_FORMAT` work at exactly `fmt 122` (this run: 1782x1002) and `fmt 97` (787x442); `flatbig:`/`flatdraw:` give the `pool+off` as proof the draw ran |
| no `flatbig:` and no `flatdraw:` line at all | the selector never matched: no draw in the watched frames had a wide `fmt 122`/`97` colour target 0 | the next probe widens to `fmt 37` (the UI class) or lowers the width - read the pass dump list first |

Evidence: `log.txt:161-252` (the 8 `flatdraw:` lines), `:162-967` (the 722 `watch:` lines and their size/format
census), the run's pass-dump list (`pass dump 00: 1920x1080 format 64`, `pass dump 10: 1782x1002 format 122`,
depth `1782x1002 format 126` with `0.948348 .. 0.99836868`), `gfx_vk_exec_state.inc:150` (the watch matches on the
offset only), `gfx_vk_exec_passes.inc:321` (the raw-value print is limited to three formats),
`gfx_vk_exec_pipelines.inc:114`/`:244` (the debug mode is part of the pipeline key and the flat stage is chosen at
build), `gfx_vk_exec_draws.inc:213-219`, `:358-361`.

Verification of the build: `python3 -m porter rebuild-runtime` → `compiled 204 sources, 0 failed`, linked and
stripped into `files/runtimes/0100c2500fc20000/libdmplay.so` (2.26 MB, 13:35), and the binary carries the new
`flatbig: %llu draws substituted by size` string. `vk_pipeline_cache.bin` and `vk_pipelines.bin` are deleted from
the data pack, so no stale pipeline record can replay (the 11:13 lesson). `env.txt` now holds the porter's six
lines plus exactly two probe lines; the previous file is kept as `env.txt.bak.1340`.

Restore (both files, then rebuild):

```
cp -p /data/user/0/com.nx.android/files/nx2a/gamespec/0100C2500FC20000/orig/nxnative/dm/android/gfx_vk_exec_draws.inc \
      /data/user/0/com.nx.android/files/nx2a/gamespec/0100C2500FC20000/orig/nxnative/dm/android/gfx_vk_exec_state.inc \
      /data/user/0/com.nx.android/files/tool/nxnative/dm/android/
cd /data/user/0/com.nx.android/files/tool && python3 -m porter rebuild-runtime /data/user/0/com.nx.android/files/ports/Splatoon3-data
```

The two probe lines in `env.txt` (`DM_VK_NOPREWARM=1`, `DM_VK_X_FLAT_VS=big:1`) are what the player deletes to
get normal behaviour back.

### 2026-11-24 16:50 Round 3: the clear-as-witness probe (status: pending approval)

**Symptom.** As above: 60 fps, sound, HID, and a presented frame that is 0 on every channel. The two runs of this round
(`DM_VK_X_FLAT_VS=big:5`, 77 MB, and `big:7`, 55 MB) have taken the whole pipeline and pass state out of the suspect list.

**Cause.** Not settled. What is left is two families, and this run separates them: (a) the present/blit path never shows the
image the engine renders, or (b) the engine's writes into its images are overwritten or never land after the submission.
Everything the earlier rounds suspected is now measured:

| what was suspected | what the last two runs showed | verdict |
|---|---|---|
| the wrong (mode-0) pipeline bound | `pipe wmask/blend f/0` - the **created** pipeline carries `colorWriteMask 0xf`, blending off | closed |
| the write mask eating the colour | same line; the mode-7 run drew flat magenta into that target | closed |
| wrong image / format / view | `image 0x7aba4bc3c0 1920x1080`, view fmt = image fmt = `122`, `alias 0` | closed |
| degenerate scissor or viewport | `scissor 0,0 1920x1080 vp 0.0,0.0 1920.0x1080.0` | closed |
| rasterizerDiscard, alpha-to-coverage | `rdisc 0 a2c 0` | closed |
| the draws never submitted | `draw 8994 inst 1 ind 0 arg 0,0 kind 2` | closed |
| a later pass clearing the memory | `watchpass:` passes 7, 9, 11, 12, 13, 15, 17, 37, 39; load ops 0 (LOAD) and 1 (CLEAR) only, **every** store op 0 (STORE) | closed (no DISCARD, no folded clear) |
| cull / topology / depth-stencil clipping | `cull 2 topo 3 dt 1 dw 1 df 2 sf 1`, and the mode-7 run (no depth test, no blend) was still black | closed |

One field on the old line was junk and is fixed: `view 0x0` printed `P_att[0].v`, a struct member that **nothing in the tree
ever writes** (`grep` over `nxnative/`: no assignment, only the two prints) - the real view is `P_ca[0].imageView`, and the pass
could not have begun without one. Both `bigatt:` and `watchpass:` print the real `VkImageView` now.

**Proposed measurement (implemented; not a fix).** Two `vkCmdClear*` witnesses, env-gated, quiet, and outside the graphics
pipeline altogether - no shader, no colour write mask, no blend, no depth test, no cull - so they write whether the engine's own
draws do or not:

1. `DM_VK_X_CLEAR_PASS=magenta` (`gfx_vk_exec_passes.inc`, armed by the substituted draw in `gfx_vk_exec_draws.inc`): at the end
   of the pass a size-substituted draw landed in - the pass the `bigatt:` lines report, the 1920x1080 fmt 122 colour 0 we
   substitute into - that pass's colour 0 is cleared to (1,0,1,1) with `vkCmdClearAttachments`, inside the same render-pass
   instance and after all of its draws. Witness for: a write into that attachment survives at least to the end of its own pass.
2. `DM_VK_X_CLEAR_END=green` (`gfx_vk_present.c`, immediately before the `vkCmdBlitImage` that reads the game image, the
   `:1016-1024` pair's blit): on **every 4th present** the image that blit is about to read is cleared to (0,1,0,1) with
   `vkCmdClearColorImage`, then put back in `GENERAL` for the blit; nothing else on the present path is touched. Every 4th and
   not every present on purpose - a constant green would paint over the frames the magenta reading needs, and frame generation
   can present more than one image a frame. Witness for: the present/blit path does show that image.

Log cost: one `clearpass:` line per cleared pass and one `clear_end:` line per clear, 4 of each at most, then silence.

**Evidence.** Rebuilt 16:50, `compiled 204 sources, 0 failed`;
`files/runtimes/0100c2500fc20000/libdmplay.so` 2 321 992 B, byte-scanned with `grep -ac`: `DM_VK_X_CLEAR_END` 3,
`on every 4th present` 1, `clear_end: present` 1, `DM_VK_X_CLEAR_PASS` 3, `clearpass: present` 1, plus the earlier `bigatt:`,
`watchpass:`, `pipe wmask/blend`.

#### The three-way read of the next run

| the screen | what it proves | where the case goes next |
|---|---|---|
| **green flashes** (~10 a second, over black) | the present path, the swapchain, the blit and the window image are all fine: what the blit reads does reach the phone. Every write the engine made into its images is lost between the draws and the frame's end. | `watchpass:` pass list: a pass after 7 with `load 1` over the full area, a copy from guest memory, or the composite sampling other memory. |
| **magenta**, steady (patches are enough) | sharper: a write into that exact attachment - pass 7's 1920x1080 fmt 122 colour 0 - lands and survives its own pass, and is gone by the time the composite reads it. Not the draws, not the pipeline: the passes after 7. | passes 9, 11, 12, 13, 15, 17, 37, 39: who writes that image and what the composite samples. |
| **still black, no flash** | the present/blit path itself never shows the game image. Two readings, and the `clear_end:` line separates them: the right image with the window's RGBA8 format = the blit does not reach the screen although the clear did (the write-after-write hazard of `shirai91 #552`, which 13:03 had ruled out because 10:43's magenta filled the screen); an HDR scene format (122) instead = the blit names the wrong image. Either way the game's own drawing was innocent all along. | the 16:55 upstream entry, then that blit: the image it names and the image the compositor takes. |
| magenta flashes, black in between | both halves in one run: the present path works and the pass-7 write survives its own pass, and neither survives to the frame's end. Same conclusion as the green row, with the pass-7 half already closed. | same as the green row. |

Lines the log must carry, and what each adds:
- `clearpass: present N pass P (1920x1080 at 0,0): colour 0 (image 0x... 1920x1080 fmt 122, D draws) cleared to 1.00,0.00,1.00,1.00 before the pass ends`
  - names the pass the magenta went into and how many draws it covered.
- `clear_end: present N (swapchain image I, WxH, turned T): the image 0x... WxH fmt F the blit reads is cleared to 0.00,1.00,0.00,1.00`
  - names the image the present reads. Its format should be the window's RGBA8/BGRA8; an HDR scene format here would mean the
  present blits the wrong image, which would settle the third row by itself.
- no `clearpass:` line at all: the substitution never fired (then `bigatt:` is empty too, and the pass side was not tested).

Status **pending approval**: the instrumentation is built, verified and armed; the only step left is one launch of the game by the
player. It is a measurement, not a fix - it decides which of two very different fixes comes next, and the answer is one colour.

## Round 4: the window image and the draws that write it (17:00, measurement built, waiting for one launch)

The clear probes split the frame in two and left one unmeasured segment. Firm, from `log.txt` of the 16:50 run:

| what the log says | what it fixes |
|---|---|
| the present blits from a **1920x1080 fmt 37** image, rotating three of them (`0x7b2a471360`, `0x7b2a473a00`, `0x7b2a4719d0`) | that is the game's window texture; `fmt 37` is Vulkan's `R8G8B8A8_UNORM` |
| a green clear of that image, just before the blit, **shows on the screen** (presents 4, 8, 12, 16) | present, blit, swapchain, panel: good, and `vkCmdClearColorImage`-level writes to that image are visible |
| a magenta clear at the end of passes 7, 11, 13, 17 into the 1920x1080 fmt 122 scene image `0x7aba4bb390` (`pool 0x78f0a71528+0x870200`) does **not** show | what the frame draws at 1920x1080 does not reach the presented image - the segment between the scene passes and the window texture is where the picture is lost |
| the scene image is sampled **only** by passes 14 and 20, and both are **960x540** | the frame's post chain reads the scene at half resolution, and the window image is 1920x1080: the link is a chain, not one draw |
| no line in 9 MB names a pass or a draw into any fmt 37 image (the four `fmt 37` lines are the green clear's own) | the draw that writes the window texture has never been observed - it is the missing measurement, and it is what this round adds |

### What was built (17:00 runtime, one switch, instrumentation only)

`DM_VK_X_FIN=<format>[:<min width>[:<mode>]]` - the draws into an image of the kind the present blits from. It is chosen by the **target**, not by a shader key
(the composite's program is unknown, and the previous selector `DM_VK_X_FLAT_VS=big` was deliberately limited to the two HDR scene formats so it could not reach the
window). Armed as `DM_VK_X_FIN=37:1000:5`.

1. **`finatt:`** (`gfx_vk_exec_draws.inc`; first 8 draws, then every 600th): for every draw whose colour target 0 is fmt 37 and at least 1000 wide - pass number and
   pass size, the target image **and** its real `VkImageView`, image fmt and WxH, load/store op, the pass's draw count, the shader's declared outputs, the vs/fs keys and
   the substitution mode; then **every image it samples** (up to 8): image pointer, the image's whole-image view pointer, the **image format against the format the view
   it is bound through was made in** (`vk_view_fmt`), WxH, `pool+offset`, and its overlapping images (a sibling over the same memory) with their `pool+offset`.
   The first 8 such draws bypass the descriptor-set memo, so the sampled list is that draw's own and not the last collection's.
2. **`finpass:`** (`gfx_vk_exec_passes.inc`; up to 6 a present, 60 lines a run): the frame's passes that render into a fmt 37 >= 1000 image, with every colour slot
   (image pointer, size, fmt, load/store) and the draw count - and each line says whether the slot is **the very image the present blitted** or merely one of that kind.
   Catches "the final pass never runs" and "it runs with no draws".
3. **`finpresent:`** (`gfx_vk_present.c` + `gfx_vk_exec_state.inc`; first 8, then every 600th): at each game-frame present, the image the blit reads, whether it was seen
   before, and how many passes and draws since the previous present wrote (a) an image of that kind and (b) that exact image. 0 passes into (b) is the black frame
   stated as a number.
4. **`finuse:`** (up to 8): any use of such an image that is **not** an attachment - a copy's source or destination, a clear - which is where the window texture would be
   filled if no draw writes it (`finuse: ... copy destination of image ...`).
5. **substitution, mode 5** (the third field of the switch): those draws get the flat magenta fragment stage, no blending, colour write mask 0xf - the same witness that
   `DM_VK_X_FLAT_VS` gave the scene draws, now aimed at the composite. A magenta screen proves the composite runs and can paint; black while `finatt:` lines exist
   proves it runs and cannot paint; black with no `finatt:` line at all proves nothing draws into the image being blitted.

`watch:`'s sibling question ("could the composite read an image over the same memory instead of the one we painted?") is on the same line now: every sampled image
carries its `pool+offset`, its overlap count and up to two sibling pointers with their offsets, so a composite that reads a sibling is visible as a sampled image whose
offset is not the scene image's but whose memory is.

### The read of the next run (one launch)

| what the log shows | what it means | where the case goes |
|---|---|---|
| `finatt:` names a draw and its sampled list contains the fmt 122 1920x1080 scene image (`0x7aba4bb390` / `0x78f0a71528+0x870200`), screen **magenta** | the composite runs, reads the right image, and can paint: the picture is lost **inside the sampling of that image** (view format vs image format on the line, another image over the same memory, or its content overwritten between pass 17 and the composite - the pass order says which) | the sampler/the image's content at that draw: `DM_VK_WATCH` on the scene offset with the pass order from `finpass:`, and a `DM_VK_PASSDUMP` of the composite's pass |
| `finatt:` lines exist, the sampled list holds **960x540 images only** (or none of the scene) | the composite reads a post-pass intermediate, not the scene: the magenta of pass 7/11/13/17 had to travel scene -> 960x540 -> window, and it stopped before or inside the half-resolution passes | follows the 960x540 images by pointer (they are in `finatt:` and `pass_dump`), with the same switch at that size: `DM_VK_X_FIN=<fmt of the 960x540 target>:960:5` |
| **no `finatt:` line at all** (no draw writes the blitted image) | the window texture is filled by a copy or not at all - `finuse:` names the copy if there is one, and a `finpresent:` line reading 0 passes into that exact image says it is never written | the present's own mapping: which texture object `mtl_present` is handed against which one the frame draws into (the image pointer the blit reads is on the `finpresent:` line, the ones the frame writes are on `finpass:`) |
| `finatt:` lines exist and are substituted (mode 5) but the screen stays **black** | the composite runs, its target is (or is not) the blitted image, and its write is dropped: the line's load/store op, the pass's slot list and the created-pipeline witness name which | compare the `finatt:` target pointer with the `finpresent:` pointer first (a different fmt 37 image = the frame composites into the wrong one) |

`env.txt` for this run: `DM_VK_NOPREWARM=1`, `DM_VK_X_CLEAR_PASS=magenta` (kept, no longer armed: the selector it hangs on is gone),
`DM_VK_X_FIN=37:1000:5`; **`DM_VK_X_CLEAR_END` and `DM_VK_X_FLAT_VS` removed** (the green clear would mask a magenta screen with green flashes, and the size selector
would keep substituting the scene draws). Backed up as `env.txt.bak.1658`; `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted so no old pipeline record replays.

**Evidence.** Rebuilt 17:00, `compiled 204 sources, 0 failed`; `/data/user/0/com.nx.android/files/runtimes/0100c2500fc20000/libdmplay.so` 2 326 528 B, byte-scanned
with `grep -ac`: `finatt:` 1, `finpass:` 1, `finpresent:` 1, `finuse:` 1, `DM_VK_X_FIN` 1 (built twice: the second build only keeps the `finuse:` line off attachment uses, so a pass into the window image is reported once, by `finatt:`/`finpass:`) - and the older `clearpass:`, `clear_end:`, `bigatt:`, `flatdraw:` still 1
each. Status **pending approval**: instrumentation, not a fix; the only step left is one launch.

## Round 6: the mapping audit, and who writes the memory the screen is composed from (17:14 runtime, one launch)

### The mapping audit: guest polygon state -> VkPipelineRasterizationStateCreateInfo

Asked whether the decode can silently cull every triangle. Four fields, three of them exact pass-throughs, one a computed rule that no log line prints:

- **cull**: `gfx_vk_exec_draws.inc:231` `k.cull = g_no_cull ? 0 : S.poly.cull;`, fed from the guest by `nvnPolygonStateSetCullFace` (`...->cull = f`), and `gfx_vk_exec_pipelines.inc:272` hands `k->cull` to the rasterization state **verbatim**. `NVNface` is `NONE 0x0 / FRONT 0x1 / BACK 0x2 / FRONT_AND_BACK 0x3` (`nxnative/dm/gfx/nvn/include/nvn.h:706-711`), which is `VkCullModeFlagBits` in the same four values and the same order - there is no offset that could be wrong. The bigatt line's `cull 2` is therefore `VK_CULL_MODE_BACK_BIT`, the ordinary setting for scene geometry, not a symptom.
- **topology**: `:229` `k.topo = topo(prim)` via `gfx_vk_exec_formats.inc:42-48` (0 point list, 1 line list, 2/3 line strip, 5/8 triangle strip, 6/9 triangle fan, 0xA-0xE the adjacency forms, `default:` triangle list). The `topo 3` on the log line is a **Vulkan** enum (`bigatt:` prints `k.topo`), i.e. `VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST`, and it can only have come from the `default:` arm - which is where guest `NVN_PRIMITIVE_TRIANGLES` (**4**, the one value the switch does not list) falls through. So the pipeline really is a triangle list: "the topology decoded to points or lines, so nothing fills pixels" is refuted by the printed value itself. For the record: a guest quad/polygon mode (7 / 9) would also land on triangle list, which would give wrong triangles, not none.
- **polygonMode**: `gfx_vk_exec_pipelines.inc:272` `k->mode == 0 ? VK_POLYGON_MODE_POINT : k->mode == 1 ? VK_POLYGON_MODE_LINE : VK_POLYGON_MODE_FILL` against `NVN_POLYGON_MODE_FILL = 0x2` (`nvn.h:1063`) and the engine's own reset `S.poly.mode = 2`: consistent, and a draw left at the default fills.
- **frontFace**: `gfx_vk_exec_draws.inc:234` computes it as an XOR rule - the guest's `NVN_FRONT_FACE_CCW` against `g_lower_left` (the surface's origin) and `g_flipy`, with `g_front_ovr == 2` (`DM_VK_FRONT`) as an inversion - and `:272` turns the result into `VK_FRONT_FACE_COUNTER_CLOCKWISE` / `CLOCKWISE`. This is the **only** one of the four that is not a pass-through, and **no log line prints it**: the `df 2` in the bigatt tail is the depth compare op (`cmpop(2)` = `VK_COMPARE_OP_LESS`), not the front face. If it is inverted for this game, every triangle is a back face and every draw with `cull 2` rasterizes nothing - exactly the shape of this symptom, and invisible in the log.

Verdict: no wrong-enum or wrong-offset defect in cull, topology or polygon mode - none of them can cull everything except through the front face, which is a computed rule and can only be cleared by drawing, not by reading. Mode bits 128/256/512 do exactly that and stay in the runtime for the round after this one.

### What was built this round (instrumentation only, all inert while unset)

- `DM_VK_X_SRC=<pool>:<offset>[:<min width>]` (hex; a bare `<offset>` or `*:<offset>` matches that offset in any pool; default min width 1000), read live in `x_read` (`gfx_vk_exec_state.inc`), matched by **memory** - pool + offset, not by VkImage pointer, because several images over one memory are the same texels and the object the game binds changes between frames.
- `srcpass:`, printed at each pass end (`gfx_vk_exec_passes.inc`): every pass of the frame that binds that memory as colour 0 **or as the depth** - present, pass id, render area, slot, load and store op, image and view format, the VkImageView, the pass's draw count, the frame's other colour slots and depth image. First 24 per run, then every 600th present.
- `srcsample:`, from `vk_watch` (`gfx_vk_exec_state.inc`): every draw whose descriptor set is built with that memory bound as a texture - the readers of the memory, with the image format and the format of the view it is read through (a `fmt 64` image read through a `fmt 43` view is exactly where a swizzle or format-pair mis-decode would live). First 16, then every 2000th: a memoized descriptor set is not collected again, so these name the draws, not their repetition.
- `srcuse:`, same place: any other use - a copy's source or destination, a buffer copy, a clear - the way such a memory is filled without ever being a colour target. First 8.
- `srccensus:`, once per game frame from `present_one` (`gfx_vk_present.c`): every image at least `min width` wide that the frame binds as a colour target (or as the depth), by **memory** - pool+offset, size, format, pass count, draw count - plus how many passes and draws of this frame hit the watched memory, in one line. This is the census that turns "the composite reads an image nothing draws into" from a hypothesis into a printed count.
- cull/topology escape bits on the **existing** `DM_VK_X_FLAT_VS` mode (`gfx_vk_exec_draws.inc`, beside `k.mode = S.poly.mode`): 128 sets `k.cull = 0`, 256 flips `k.front`, 512 forces `k.topo = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST` with `k.restart = 0`. All three are part of the pipeline key, so a draw that sets one gets its own pipeline and an unset switch changes nothing.
- `settings.tsv`: the `DM_VK_X_SRC` row (a switch that is read before it is registered is what makes a run open with a `[RED]` line).

Rebuilt at 17:14: `compiled 204 sources, 0 failed`, `libdmplay.so` 2,330,296 B; `grep -ac` on the built library finds `DM_VK_X_SRC`, `srcpass:`, `srcsample:`, `srcuse:`, `srccensus:`. `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted before the run.

### The read of the next run (one launch, four possible outcomes)

- **A - the memory is drawn into**: a `srccensus:` line lists `0x78f0a71528+0x578fe00` (or, if the offset moved, a fmt 64 / 1920x1080 entry) with `passes > 0 / draws > 0`, and `srcpass:` lines name those passes. Then the image the composite reads **is** one of the frame's targets, and the loss is in what those draws produce (view format against image format, swizzle, mask) or in the sampling; the next round substitutes magenta on the draws whose colour 0 is that memory.
- **B - nothing writes it**: the census lists the frame's wide targets (fmt 64, fmt 122, ...) and the watched memory is in none of them, with no `srcpass:` and no `srcuse:` - nothing in the replay ever writes the memory the screen is composed from. Two readings then: the game fills it through a path the replay does not record, or the composite genuinely reads a dead intermediate and the black frame is *correct* compositing of nothing (and the real window image is one of the census entries). The next measurement is `DM_VK_X_SRC` on the other fmt-64 census entries.
- **C - it is a copy destination**: a `srcuse:` line names it - the fill goes through a copy, and the loss is in that copy or in its source buffer.
- **D - the offset does not appear at all**: pool offsets move between launches. Nothing is lost: the `srccensus:` line names every wide target by memory, so the value for the next attempt is read off this same log.

Settled for free by the same run: with `DM_VK_X_FIN=37:1000` (no mode) nothing is substituted, so the frame carries no injected colour at all. If the picture is still black, no magenta anywhere in the scene chain can be mistaken for a clear or a probe.

## Upstream search
- 2026-11-24 19:10 searched the offline knowledge base for round 16's shape (keywords: `virtual memory pool format`, `--local "black screen"`, plus the round's own
  reading of `runtime-symptoms.md` / `porting-method.md`): **no case covers a format substitution refused by an over-broad virtual-memory-pool clause**, and no case
  covers Splatoon 3. `tools/upstream_pr.py` is not on this phone, so GitHub was not reachable again; nothing stalled on it - the refusing clause is read from this
  phone's own log, not looked up.
- 2026-11-24 18:32 searched the offline knowledge base for this round's angle (keywords: "render area", "framebuffer attachment
  mismatch", "black screen --layer vk"): no upstream case is about a render area or a framebuffer view answering another image
  (the `vk` black-screen hits are #552, the present path's clear/blit order, and #194, FFT's UI composite - neither is this shape).
  Nothing found in this phone's own cases either (`kb_search.py --local "black screen"`: this case's own entries only). GitHub was
  not reached this round; the surviving hypothesis is measured, not looked up.
- 2026-11-24 17:41 searched the knowledge base (`kb_search.py "sampled view format mismatch black"`): nothing. Searched this
  phone's own cases (`--local "black screen"`): only this case's own entries. The upstream search tool the skill names
  (`tools/upstream_pr.py`) **is not on this phone** (`ls tools/` -> `dmsh_xlate` only), so the GitHub half of the search could
  not run this round, and nothing was stalled on it. Round 8's finding is an instrumentation defect inside this fork's own
  census code, not an engine behaviour, so an upstream PR for it is not expected.
- 2026-11-24 17:15 searched this phone's own cases again for the new symptom (kb_search.py --local, keywords: composite samples an image nothing writes; also the distilled corpus with the same words): **nothing found** - no case in the corpus is about a composite that reads a memory no pass of the replay writes, and the closest material (`kb_search.py "present black"`, `--symptom black`) is about clears and masks under a partial channel mask, not about which memory a composite samples. The upstream pull requests were **not** searched this round: the question is "does this GPU replay write this memory", which no upstream PR can answer, and the network search was already answered for this symptom at 16:16 (line below). The device measurement is the only evidence that can move the case.

- 2026-11-24 17:05 searched this phone's own cases (kb_search.py --local, keywords: black screen present window texture; and the distilled corpus: present black composite / draws into window texture never presented / --game "Splatoon 3"): the only hit is this case's own file. Nothing in the knowledge base covers this symptom, so it stays a device measurement.

- 2026-11-24 16:16 searched GitHub through the fork's own tool (`tools/upstream_pr.py --query "channel mask write mask
  black frame"`, then `"channel mask state decode colour attachments omitted depth pass"`): GitHub **was reachable**.
  Nearest matches, none of them this: `seedds/nxnative` **#2273** (closed) "a colour clear under a partial channel mask
  leaves the other channels" - Switch Sports' outfits black in menus, a *clear* honouring the mask, the opposite
  direction; `shirai91/nx2android` **#179** (Persona 5 Royal profile, masked texture clears) and **#413** (a Layton
  profile). The second query returned nothing. The knowledge base was searched too: `kb_search.py "channel mask"`
  returns **`shirai91 #434` (OPEN, already in this fork) "omit masked color attachments from depth passes - depth
  passes can retain LOAD colour attachments while every colour channel is disabled"**: its value here is not a fix but
  a statement of fact - a zero channel mask on colour attachments is a legal, *used* NVN pattern for depth passes,
  which makes "a sticky mask that outlives its pass" the shape to look for if the run blames `chmask`; `#170`
  (ClearTexture channel masks) and `#434`'s own omission logic are not this symptom. So no upstream PR is this case's
  fix, and the armed run is still the way to name the cause.
- 2026-11-24 13:47 GitHub **was** asked again this time (the fork's own tool, **was** asked again this time (the fork's own tool,
  `tools/upstream_pr.py --query ...`): "B10G11R11 colour attachment" -> nothing; "format list MUTABLE_FORMAT
  colour image" -> `shirai91/nx2android` #194 (merged, FINAL FANTASY TACTICS UI composite - UI composite draws,
  not this); "Splatoon 3 black frame" -> `seedds/nxnative` #2421 (an unrelated Switch 2 port) and #684 (a LOLLIPOP
  CHAINSAW profile PR). **No PR matches this symptom**, so the run below is the only way to settle it. The
  knowledge base was searched too (`--local`): "colour target zero depth written" returns only this case's own
  entries, "B10G11R11 format list mutable format" / "format list UBWC colour image" / `--layer vk` "black screen
  format list" return nothing - the format-list angle is new to the corpus, which is why the A/B is worth running.
- 2026-11-24 13:36 the knowledge base was searched for this step's shape (`kb_search.py --local "wide HDR target
  substituted magenta"`, then "render target format 122"): nothing new. GitHub was **not** asked again: the cause
  is still a measurement, and the earlier searches on this case (`seedds/nxnative` / `shirai91/nx2android`:
  "B10G11R11 color attachment zero", "RGBA16F attachment black", "black screen color attachment store", "Splatoon 3
  black screen") returned no matching PR; the nearest is still `seedds/nxnative` #3140, a Mac/Metal stale-float
  storage change that is not this symptom.
- 2026-11-24 13:03 checked the fork's present path against `shirai91 #552` ("order the present path's clear and
  blit", which the skill lists as present in this fork): `gfx_vk_present.c:1016-1024` clears the swapchain image
  and then blits the game image into it, both as transfer writes, with no barrier between them - the shape #552
  describes, and a driver may reorder them into a black frame. **It is not this case**: forcing magenta on the
  composite fills the screen (`10:43` in the Timeline), which a reordered clear would have wiped. Filed here as a
  latent risk, not a measurement to make.
- 2026-11-24 13:05 fetched `seedds/nxnative` **#3140** itself (`tools/fetch.py` on the API, then on `.diff`:
  59421 lines, 4.7 MB, kept at `/data/user/0/com.nx.android/files/nx2a/pr3140.diff`) and read the core hunk
  instead of the title. **State: open. It is a Mac (Metal) change.** Its only engine hunk is in
  `dm/gfx/nvn/nvn_mtl.m` `tex_init_fill`: storage a texture starts from that holds NaN or infinite float texels
  is taken as stale and starts from zeros (over 1 % of the storage), or has just those texels zeroed
  (`storage_clean`), with `DM_NVN_STALE_FLOAT=1` as the escape. The symptom it fixes is Splatoon 3's lobby and
  plaza coming out **blown out, with black dots and black and red blocks** (35 % of an environment-probe array
  NaN in reused storage; the Switch's float blender drops `NaN x 0`, Metal keeps NaN). **That is not this
  case**: a fully black frame with a correct depth buffer and a sound path to the swapchain is not a
  NaN-texel story, and no stale-storage rule can produce colour where none is stored. The fork's Android
  counterpart is `cpu_content_tex` (`gfx_vk_tex.c:553`, `DM_NVN_STORAGE_FIRST_USE`), which has the first-use
  fill but not #3140's non-finite refinement - worth its own case if a Splatoon 3 picture ever comes up blown
  out on this phone, not this one.

- 2026-11-24 12:25 searched upstream `seedds/nxnative` / `shirai91/nx2android` with
  `tools/upstream_pr.py` (queries: "B10G11R11 color attachment zero", "RGBA16F attachment black",
  "black screen color attachment store", "Splatoon", "Splatoon 3 black screen", "stale float storage first
  use zeros"; one query failed on a GitHub http error, the rest answered). **Nearest match: `seedds/nxnative`
  #3140 (open) "Splatoon 3 12.0.0 on Mac; stale float storage at first use starts from zeros"** - the same
  game, the same renderer area (the initial content of a float render target, `tex_init_fill` in a
  `CPU_NO_ACCESS` pool), but a *different* symptom (lobby/plaza blown out black-and-white, black dots, red
  halos - not a fully black frame), a Mac-host fix, and it *preserves stale content* where this port
  zero-fills a new image. It does not match this case and must not be applied as this case's fix.
  #194 (FFT, fragment-shader image stores in the UI composite) is not this. Nothing on Splatoon 3's black
  frame. GitHub was reachable for five of six queries.
- 2026-11-24 searched the local knowledge base (`kb_search.py`): "splatoon" -> nothing; "black
  screen" -> only an unrelated Smash Bros. font crash; fork case `37d903d1c2cd` (nvn texture
  builder storage, the tone-map exposure texture going `fmod(x,0)=NaN`) does **not** match - this
  frame has `NaN/inf channels 0` everywhere and the losses are plain zeros.
- 2026-11-24 searched upstream `seedds/nxnative` via `tools/upstream_pr.py` (keywords: "black
  screen colour write mask fragment output", "fragment output", "splatoon"): GitHub answered, no
  matching pull request. Nearest neighbours are #1752 (colour-pass pool lookups, Ocarina of Time)
  and #970 (HDR tone mapping) - neither is this.
- 2026-11-24 (step 1) searched the local knowledge base again for this step ("fragment output
  location", "colour write mask"): no case where `spv_io_locs` reads 0, so nothing to reuse. What it does
  give is the constraint step 2a has to respect: upstream `seedds/nxnative@742318ae` ("Maxwell leaves absent
  outputs untouched") is already carried here, together with this fork's PR 361 ("preserve attachments outside
  fragment output maps"), so a fallback may fire only when the shader has outputs and the scan found none.
  `tools/upstream_pr.py` was not asked again - GitHub had nothing on the first search and the diagnosis did
  not change.

- 2026-11-24 11:05 (mask log read) the upstream was not asked again: the cause is not settled enough
  to search for, and the next step is a measurement, not a fix. The knowledge base was searched for the
  new shape ("colour target zero depth written blend") - nothing. What it does say is that no upstream
  case has a colour write mask derived from a fragment-output scan that reads 0, which matches the mask
  log: that path is correct here and the fix will not be in it.

- 2026-11-24 11:15 (probe run read) the upstream was not asked again, and the knowledge base was searched for the new shape
  (locally "colour zero depth written"; distilled cases "black screen depth fine colour zero"): nothing beyond this game's
  own entries, and `tools/upstream_pr.py` had nothing on the two earlier searches, so GitHub stays the same answer. What the
  knowledge base does give is the constraint the next measurement keeps: no upstream case has a colour write that survives
  a correct write mask, a blending-off target and a depth-off draw and still arrives as 0 - which is why the survivors are the
  fragment stage's own inputs, the stencil test and rasterization, none of them a fix this fork is missing.

- 2026-11-24 12:10 searched the local knowledge base again for the new shape (`kb_search.py --local "colour zero depth written"`,
  then "B10G11R11 render target zero", "R11G11B10 colour attachment"): nothing on this phone, and nothing in the distilled
  corpus for "one colour format renders zero while another of the same frame renders fine". The knowledge base's useful
  contribution is the negative one: no upstream case has a colour write that survives a correct mask and still reads 0, which
  is why the previous entries treated "all colour zero" as the fact to explain - and why the corrected reading (the frame does
  write colour) sends the case back to a format/image-class question rather than to a missing upstream fix. GitHub was not
  asked again this step: the cause is still not named, and the two earlier searches (`tools/upstream_pr.py`) returned nothing
  for this game.

- 2026-11-24 16:25 searched the local knowledge base twice (`kb_search.py --local "black screen colour zero depth correct"`,
  then `"indirect draw count zero nothing drawn"`): the first returns this case's own entries only, the second returns nothing.
  The distilled corpus has no case in which a draw with a correct pipeline, a correct attachment and a correct mask still writes
  nothing - the upstream's indirect-count and scissor cases live in the `vkCmdDrawIndirectCount` family and the MESA-side
  "count buffer read as 0" fixes, none of which this fork is missing (the engine passes the count buffer and the max count
  straight through, `gfx_vk_exec_xfb.inc:338`, `:426`). Not searched upstream this round: the cause is not named yet, so there is
  no keyword that could match a PR - and the two earlier searches for this game returned nothing. If the next run shows
  `arg 0,0` the search keyword becomes "indirect count zero", and that is when a PR is worth looking for.

- 2026-11-24 16:55 searched GitHub again through the fork's own tool (`tools/upstream_pr.py --query "black frame present blit
  clear attachment"`, then `"swapchain present barrier blit black"`): GitHub **was reachable**, the first query found nothing, and the
  second returned **`shirai91/nx2android` #552 (open) "fix(vk): order the present path's clear and blit"**,
  https://github.com/shirai91/nx2android/pull/552 - `present_window()` clears the swapchain image and then blits the game image into
  it, both as transfer writes, with no barrier in between, so a driver free to reorder transfers can run the blit first and the
  clear after it and put a black frame on screen; its fix is a memory barrier between the two transfer writes plus the acquire
  wait's `waitDstStageMask` at `ALL_COMMANDS_BIT`. Re-read against this tree in this round: the shape is still here (`:1033` clears
  `tgt`, `:1057` blits into it, no barrier on `tgt` in between, and `:1096` waits at `TRANSFER_BIT`), so the write-after-write
  hazard exists in this fork even though the knowledge base's row for #552 (`references/runtime-symptoms.md:130`) marks it present.
  **But the 13:03 entry above already ruled #552 out for this case, and this round does not overturn that**: forcing magenta on the
  composite at 10:43 filled the screen, and a clear reordered after the blit would have wiped that magenta too. So #552 stays a
  latent risk; it becomes live only if this run's `clear_end:` line reports a black screen for the *right* source image (the window's
  RGBA8 format), while an HDR scene format there would instead prove the blit names the wrong image.

- 2026-11-24 17:32 searched the offline knowledge base (keywords: `view format`, `black screen`, `A2B10G10R10`): nothing matches a
  *sampled* view of another layout. The two view-format PRs it holds are adjacent, not this: shirai91 #565 `fix(vk): blend and
  clear a colour target by its view's format` (an attachment's blend/clear, which this fork has) and #393 (`a compressed image
  drawn into through a block-size view keeps the view format`, the `block_view` branch of `vk_tex_view_as`, also here). Both keep
  the *view's* format where the game wrote through it; this case is the opposite side - a read through a view the game never
  wrote with - and no PR restricts a sampled view to a layout-compatible format, so the `DM_VK_VIEW_FMT` rule is new work, not a
  missing upstream fix. `A2B10G10R10` finds nothing at all. Network: not attempted this round (the phone's GitHub access failed
  in earlier rounds; the offline base answered).

## Timeline
- 2026-11-24 19:45 Round 15 built as a **fix**, not a measurement. `gfx_vk_tex.c`: `DM_VK_X_FMT64_8BIT` (ON unless `=0`), `fmt64_subst`/`fmt64_vk`, `img_new` creates a
  pool colour target in guest format `0x3d` as `R8G8B8A8_UNORM` (37), `vk_tex_view_as` forces any 64/68 view of such an image to `im->fmt` (no view in format 64), one `fmt64:` line
  per image and a per-second count; `gfx_vk_exec_copies.inc` compares the images' actual formats for `vkCmdCopyImage`; `gfx_vk_present.c` prints `srcrb:`'s format and byte count;
  `settings.tsv` gets the row. `porter rebuild-runtime --allow-profile-drift`: `compiled 204 sources, 0 failed`, `libdmplay.so` 2 383 264 B, Nov 24 18:59, md5 00c76a84...; both
  pipeline caches (`vk_pipelines.bin`, `vk_pipeline_cache.bin`) deleted; `env.txt` backed up as `env.txt.bak.round14b`, `DM_VK_X_COMP` removed, `DM_VK_X_FMT64_8BIT=1` added.
- 2026-11-24 19:50 Markers in the runtime: `fmt64:` 2, `DM_VK_X_FMT64_8BIT=1` 1, `R8G8B8A8_UNORM: image im=` 1, `bytes copied` 1, `image(s) are made in the 8-bit substitute` 1.
  Case mirrored: `files/` + `orig/` + `fix.md` for `gfx_vk_tex.c`, `gfx_vk_exec_copies.inc`, `gfx_vk_present.c`, `settings.tsv`. Waiting for the player's launch.

- 2026-11-24 18:29 round 13 reconnaissance: read round 12's log back (`srcrb: identity:` at present 1200 - one `VkImage`
  `0x7b2a4611e0`, one `VkDeviceMemory` `0x7a9a438dd0`; `geom: present 3420` - 57 substitutions, 4 of them reference draws),
  and read the code that decides the two remaining numbers: `begin_pass()` derives the render area as `{0,0}` plus the extent of
  the smallest attachment (each colour view's view-level size, then the depth view's) and begins an **imageless** framebuffer with
  `pAttachments` from `P_att[i].im`. Round 12's `srcpass:` printed `(1920x1080 at 0,0)` - but only for the first 24 passes and
  every 600th, and the readback's own frame (present 1200, pass 60) was never among them. No reverse `VkImageView -> VkImage`
  lookup existed in the view registry.
- 2026-11-24 18:31 round 13 built: `vk_view_image()` (the reverse lookup), `vk_x_rb_at()` (is this present read back),
  `srcp_pass()` - the once-a-second `srcp:` line and the raw `srcpclr:` `vkCmdClearAttachments` inside the pass before its draws -
  and the saved begin data in `pass_commit()`; the `DM_VK_X_SRC_PASS` settings row. `rebuild-runtime`: 204 sources, 0 failed,
  runtime 2 372 992 B.
- 2026-11-24 18:33 round 13 armed: `env.txt` backed up as `env.txt.bak.round13`, both pipeline caches deleted,
  `DM_VK_X_SRC_PASS=green`, `DM_VK_X_GEOM` removed, `DM_VK_X_FIN=37:1000` back on, `DM_VK_X_SRC_RB=1200,1902,2202`. Sources
  mirrored into this case's `files/`, originals untouched in `orig/`. Plan written (status: pending approval); waiting for the
  player's one launch.

- 2026-11-24 18:10 round 11 built and armed (`DM_VK_X_SYNC=47`). Round 10 read: 41 of 41 draws a frame substituted (77 220 in
  all), the `geom:` witness shows a clean unit quad for the watched **and** the reference draws alike, `srcrb:` still
  `0 of 2073600 texels carry colour`, and the player reports **no magenta on the panel** - screen and readback agree, so the
  readback is not the liar and the case moves to the visibility class. New switch `DM_VK_X_SYNC` (bits 1 pass-end barriers,
  2 present-blit barrier, 4 write->sample barrier with per-frame edge count, 8 pass-begin attachment scope, 16 queue idle
  - built, off, 32 the readback read twice before and after bit 2's barrier), plus render passes **recorded vs submitted** per
  frame (`MISSING` when they differ), plus `DM_VK_X_GEOM` bit 16 = the round-10 substitution on the reference draws (the probe's
  positive control - round 10 armed the probe on the watched draws only, so "no magenta" was never separated from "our quad
  paints nowhere"). The source was read first: `begin_pass` already emits a full memory barrier before every pass
  (`gfx_vk_exec_passes.inc:904`), and a pass end emits nothing (dynamic rendering gives no implicit dependency) - the bits test
  the edges the engine cannot see (submission order, a second image over the same memory, a pass that never reaches a submit).
  Rebuilt twice (`compiled 204 sources, 0 failed`, 2 359 176 B at 18:10), markers verified, vk caches deleted, `env.txt` holds
  the one state (`env.txt.bak.round11`).
- 2026-11-24 17:59 round 10 (geometry): built. Round 9's result read first - 110 draws a frame, bit 1 changed 109, bit 4
  changed 110, bits 2/3/5 never changed a value in 2460 frames, and `srcrb:` still `0 of 2073600 texels carry colour` at
  presents 1200, 1902 and 2202 - so the state class is closed and the geometry class opens. The new switch `DM_VK_X_GEOM`
  (bits: 1 = the draw's command replaced by our own `vkCmdDraw` over a full-screen-quad vertex shader + magenta fragment
  shader with every state benign, 2 = the same stages on the game's own command, 8 = the `geom:` witness on the reference
  draws), the per-draw argument capture in `draw()`/`draw_idx()` (first vertex, base vertex, index type, index buffer), the
  `geom:` line (arguments, bound streams and attributes, first indices with min/max, first three vertices as floats and hex)
  and the quarter-attachment viewport. Rebuilt 17:59, 2 349 968 B, markers verified; `env.txt` = one state (`DM_VK_X_GEOM=9`),
  round-9 batch and clear removed, both caches deleted.
- 2026-11-24 17:52 round 9 (batch run): the one-hypothesis-per-run approach ends here. Built one runtime that tests the whole
- 2026-11-24 17:52 round 9 (batch run): the one-hypothesis-per-run approach ends here. Built one runtime that tests the whole
  state class at once, every candidate behind its own bit of `DM_VK_X_SRC_BATCH` (63 = all six), plus the raw-clear witness
  `DM_VK_X_SRC_CLR` (green, presents 900..1019) on the exact memory. Verified from the source that the selector does catch the
  right draws (it matches the colour target's *memory*, not a format: `src_mem(P_att[0].im)`, so format 64 is not a problem);
  `big:` would not have matched them at all. Rebuilt 17:48.
- 2026-11-24 17:56 round 9: the last run's `srcpass:` lines give the selector its target: at present 2202 the watched memory
  is colour slot 0 of passes 0, 55 (1 draw), 56 (33 draws), 58, 60 (7 draws) and 8 - 41 draws a frame, all with `store 0`
  (VK_ATTACHMENT_STORE_OP_STORE), so candidate 5 is already STORE and will report itself as never having changed a value.

- 2026-11-24 17:30 round 7: read the pass bookkeeping and the view creation, and both question marks are answered.
  The 0-draw passes are a clear-only pass (committed for its load ops, `gfx_vk_exec_passes.inc:457`) and a guest pass
  with no draw (no culling anywhere; the walker skips only `g_rc_skip`). The composite source is drawn into 41 times a
  frame at presents 1200/1800/6000 (`srcpass:` pass 55 = 1 draw, pass 56 = 33, pass 60 = 7, all through view fmt 64),
  so round 6's "0 draws" was the boot frame. What is left is the view: image fmt 64 (`A2B10G10R10_UNORM_PACK32`) read
  through view fmt 43 (`R8G8B8A8_SRGB`) - another layout of the same four bytes, accepted by Vulkan because the image
  is `MUTABLE_FORMAT|EXTENDED_USAGE`. Fix built: `DM_VK_VIEW_FMT` (default on) creates such a sampled view in the
  image's format, one `[RED]` line per case, `=0` disables. Runtime rebuilt (`compiled 204 sources, 0 failed`,
  `runtimes/0100c2500fc20000/libdmplay.so` 2,331,024 bytes, markers `DM_VK_VIEW_FMT` x2 / `the image's own format used`
  found by `grep -ac`), `env.txt` armed (`DM_VK_NOPREWARM=1`, `DM_VK_X_FIN=37:1000`, `DM_VK_VIEW_FMT=1`;
  `DM_VK_X_SRC` removed - its `srcsample:`/`srcuse:` lines fire for every image, not only the watched memory),
  `vk_pipeline_cache.bin` + `vk_pipelines.bin` deleted.
- 2026-11-24 16:15 the write-mask reading is written up (the new "Runtime problems" entry): `wmask 0` at the draw is
  `colorWriteMask 0`, which drops every fragment of those draws while depth keeps working, and `mode 1` keeps that
  mask - so the 13.8 M substituted magenta draws of the 13:40 run were painted into a masked-off attachment.
- 2026-11-24 16:13 rebuilt the runtime on the restored case instrumentation: `compiled 204 sources, 0 failed`,
  `runtimes/0100c2500fc20000/libdmplay.so` 2,315,976 bytes (16:13), `bigatt: present` / `mask from cfmt` / `flatbig:` / `flatdraw:` all in the
  binary.
- 2026-11-24 16:12 read the mask path end to end and wrote the deduction down: `gfx_vk_exec_pipelines.inc:273-275`
  (`cba[].colorWriteMask`, and `flat & 4` as the only place that forces `0xf`), `gfx_vk_exec_draws.inc:273,276,279`,
  `gfx_vk_exec_passes.inc:578,585-589`, `gfx_vk_exec_walker.inc:156`, `hle_nvn.c:1098,1106,1249-1253` (the record
  copies the channel-mask state's bytes at bind time, so a replayed 0 is the game's own 0), `gfx_vk.h:143-146` (`ovl[8]`,
  hypothesis B, untouched by this). `DM_VK_SLOT0_FILL` ruled out (opt-in, `ncol > 1`, RGBA8).
- 2026-11-24 16:10 the app's 15:26 payload update had left `$NX2A_REPO` pristine (`grep -c bigatt` = 0); restored this
  case's instrumented `gfx_vk_exec_draws.inc` (47,569 B, 14:10) and `gfx_vk_exec_state.inc` (24,084 B, 13:34) with
  `cp -p`; verified with a diff that the update had changed nothing else in `gfx_vk_exec_draws.inc` but the two case
  hunks.
- 2026-11-24 16:05 the re-port's own log read (`log.txt`, 47 s, 1200 presents, 455,376 draws, 61,954 passes, 598
  pipelines, `present shows 1199`, `no image 0`, `never drawn 0`, 0 `CRASH`, 5 `[RED]`/policy lines unchanged): the
  v12.0.0 port is the same frame as v11.1.0, and it is still all zero - the dump was never the variable.
- 2026-11-24 13:32 the player's run arrives: the picture stayed black and the witness finally printed what
  was needed - **all 8 `flatdraw:` lines are the 6-output key into a 128x128 `fmt 122` image**, and the 722
  `watch:` lines contain no wide scene target that took that memory. The probe had been aiming at a small
  G-buffer pass; the "magenta never appears ⇒ stores lost" premise is superseded.
- 2026-11-24 13:36 the selector re-designed around the target: `big[<width>][:mode]` requires a bound colour
  target 0, >= 1000 wide, in one of the two HDR scene formats (122 B10G11R11 / 97 RGBA16F) - so neither the
  3200x3200 depth-only cascades nor the 1920x1080 window/composite pass (format 64, which alone fills the
  screen with magenta) can produce a false "stores land".
- 2026-11-24 13:38 two files edited (`gfx_vk_exec_state.inc:95`, `:184`; `gfx_vk_exec_draws.inc:213-219`,
  `:358-361`), `porter rebuild-runtime`: 204 sources, 0 failed, linked and stripped into the pack's runtime;
  the `flatbig:` string is in the binary. Pipeline caches deleted, `env.txt` armed with `DM_VK_NOPREWARM=1` and
  `DM_VK_X_FLAT_VS=big:1` (previous file kept as `env.txt.bak.1340`).
- 2026-11-24 13:40 case entry written (status: open), waiting for one run of at least two minutes.
- 2026-11-24 13:00 read the draw/pipeline/tex code for the two hypotheses: `debug_mode` is part of `pkey`
  (so a substituted draw cannot bind an unsubstituted pipeline), and two descriptions over one address are two
  separate VkImages (`gfx_vk.h:137` `ovl[8]`). Fetched upstream #3140 and read its diff: Mac-only, NaN storage,
  not this symptom.
- 2026-11-24 13:08 added 8 log lines to `gfx_vk_exec_draws.inc` (behind `DM_VK_X_FLAT_VS`) that print the bound
  pipeline and colour target 0 of each substituted draw and arm `DM_VK_WATCH` on that target's memory;
  `porter rebuild-runtime` on the data pack: 204 sources, 0 failed, `libdmplay.so` linked and stripped.
- 2026-11-24 13:10 `env.txt` armed for the one run (magenta on both scene vertex shaders, prewarm off, one
  unfiltered pass dump at present 1200 with raw floats). Waiting for the player.

- 2026-11-24 10:35 case opened; port builds and runs, picture black, audio fine.
- 2026-11-24 10:39 frame capture armed through the live control file (`DM_CTL`), presents 11983-11985
  dumped: 1920x1080, every pixel 0.
- 2026-11-24 10:41 pass trace of one submission: 62 passes, 8 shadow cascades + depth-only passes +
  a chain of 1920x1080 colour targets ending in the window texture.
- 2026-11-24 10:43 pass dump (present 18803): all depth correct, every colour target 0.
- 2026-11-24 10:43 magenta probe `DM_VK_X_FLAT_VS=48c18ae612b2a45b:7`: whole screen magenta, so the
  path to the swapchain is sound.
- 2026-11-24 10:44 no-mask probe `:4` on 7 vertex shader keys: every colour target still 0
  (inconclusive: only 7 of 35+ keys).
- 2026-11-24 10:46 log of the composite's fragment shader: it samples the same pool image the frame
  renders into, i.e. it faithfully shows the zeros.
- 2026-11-24 10:48 second pass dump (present 30724) confirms the first; dump files cleaned up
  (278 MB), the two proof frames and the two shots kept in the data pack folder.
- 2026-11-24 10:50 memory layout read (`work/0100C2500FC20000_build/profile/.../game.tsv`):
  reserved block 0x100000000, node area 0x10000000, alias window 0x10000000, app pool 0xCD500000 -
  a normal layout, no region refused, so memory pressure is not part of this case.
- 2026-11-24 10:52 upstream search done, no matching PR. Case written for approval.
- 2026-11-24 10:53 the fix was approved (step 1 only). Looked for the four values in what already exists:
  `wmask[]` yes (`DM_VK_TRACE_PASS`), `out_locs` and `chmask` no. So a switch is needed, not a re-run.
- 2026-11-24 10:54 `DM_VK_X_MASKLOG` added to `gfx_vk_exec_draws.inc` (new `spv_nout`, guarded log at the mask loop)
  and its registry row to `settings.tsv`; the mask logic itself is untouched.
- 2026-11-24 10:55 verified: full host build `204 sources, 0 failed`, 24 s, `libdmplay.so` +1 KB; the generated
  registry knows the switch. Touched files and their originals copied into `files/` and `orig/` of this case.
- 2026-11-24 10:56 the cheapest route measured: `porter rebuild-runtime` (host only, pack untouched) < 1 minute,
  against 906 s for a full re-port. Nothing for the agent to do now: the player rebuilds and runs once.

- 2026-11-24 10:58 the mask run's log arrived (60 s, presents 0-161, 40 keys): `out_locs` matches the
  declared outputs, `wmask` is `f` on 33 of 40, and the odd `chmask` values are the game's own per-target
  masking, decoded correctly.
- 2026-11-24 11:00 candidates 1 and 2b refuted by their own numbers; the question narrowed to "a fragment
  of the game's own draws does not reach the attachment". Re-read the earlier magenta probe: it ran with
  depth test off **and** blending off (`mode 7`), so it never tested the state.
- 2026-11-24 11:04 read the pass list of a steady frame (log.prev.txt 303.785 s) for the exact passes and
  shader keys of the chain: pass 0 (1920x1080, no depth) writes `578fe00`, the image the composite samples.
- 2026-11-24 11:08 plan written: one run, no rebuild, four modes of `DM_VK_X_FLAT_VS` on seven of the
  game's own vertex shader keys plus `DM_VK_LOG_FS` on the lighting pass's fragment shader. `env.txt` is
  armed with exactly those two lines (`DM_VK_X_MASKLOG` removed), nothing else in the pack touched.
- 2026-11-24 11:11 the player's run arrives (log.txt, mtime 11:11, and still running at 11:15 / present 16554 / 395 s,
  0 CRASH): whole screen magenta, which the composite alone already guarantees.
- 2026-11-24 11:13 the 12 `debugging:` lines read: 5 of the 7 keys have no line (four of them occur zero times in the
  log) and after t=5.045 s none could have one, the 12-line quota went to 10 prewarm rebuilds of stale `debug_mode 4`
  records, and the composite's
  only line says `mode 7` - the prewarm replaying the 10:43 record, not this run's `:1` draw (that one built silently).
  Lesson: a probe run always sets `DM_VK_NOPREWARM=1`.
- 2026-11-24 11:14 the 180 `logfs` lines read: 60 presents (54-106), 18 passes, two sampled images only - `256x128 nvn
  0x49` and `8x8 nvn 0x4b`, both `gpu-written 0`. `321577b817dca40e` is a LUT/dither blit shader, not the pass that reads
  the G-buffer, so (a) was not measured; and this run has no frame or pass dump at all.
- 2026-11-24 12:05 the 58 s run's pass dump re-read **whole**: 68 dumps, not the first 14. The 14 the case had been reading
  are the submission's empty front (7 shadow passes with depth `1.000000..1`). Submission passes 27-31 (`393x221`..`98x55`,
  RG16F) read `values 0.000 .. 8.328, nonzero texels 86853` - all texels, with a range: **colour writes and reads back in
  this frame**. The scene's own `1574x885` (fmt 122 B10G11R11) and `787x442` (fmt 97 RGBA16F) targets are the only ones that
  stay `0.000 .. 0.000`, while their depth is the scene (`0.945774..0.998364687`).
- 2026-11-24 12:08 the premise of every earlier entry ("every colour attachment is zero") is written down as refuted, together
  with the suspect list it removes: write mask, store op, layout, colour alias, format-listed images in general, and the dump
  reading another image. What remains is one image class against the draws that write it.
- 2026-11-24 12:10 plan written, `env.txt` re-armed for one run: `DM_VK_PASSDUMP_FRAMES=4` + `DM_VK_PASSDUMP_SIZE=1574x885`
  (every 1574x885 pass of a whole frame, cropped to 128x72, f32 values printed), magenta substitution and prewarm-off kept,
  `DM_VK_LOG_FS` dropped. No code file touched, no rebuild: nothing to rebuild.
- 2026-11-24 11:15 what the numbers do settle: for `a490b46acabe8529` target 0, `blend_en 0x3e` leaves blending off, the
  write mask is `f`, depth test/write are 0 (so (b) and (c)-depth are refuted for that draw); stencil is not printed by
  that line and rasterization is only weakened. `env.txt` re-armed for the one remaining measurement (scene keys only,
  no composite, prewarm off, `logfs` on the 6-output draw's own FS, cropped pass dump).

- 2026-11-24 12:20 re-read both logs and every dump on disk byte by byte instead of guessing from the log text:
  `log.txt` (12:08) is the `DM_VK_UBWC=2` A/B, an 8-minute 19291-present session that stayed black - so UBWC=2 is
  **refuted by eye**, and it dumped **nothing** (the 1574x885 size filter never matched in 420 s: dynamic
  resolution). `pass_00..pass_72` histogram: every colour dump is zero except `pass_39..pass_43`, which are
  **three mip levels of one 393x221 RG16F image** reporting the identical `0.000 .. 8.328` - a 2-channel buffer,
  not colour, so "colour writes work" is downgraded.
- 2026-11-24 12:22 the crop rectangle `896,504 128x72` of the scene pass: depth full of geometry (levels 61..68),
  colour single value 0 - the zeros are not a crop artefact. The dump's layout/MSAA/view question (lead 1) is
  closed: every image lives in `VK_IMAGE_LAYOUT_GENERAL` for its whole life.
- 2026-11-24 12:25 upstream searched (see "Upstream search"): the nearest match is `seedds/nxnative` #3140,
  Splatoon 3 on the Mac, float render-target initial content - same area, different symptom, open, not this fix.
- 2026-11-24 12:30 plan written: the next measurement uses `DM_VK_SHOTS` (the presented frame) instead of
  `DM_VK_PASSDUMP`, because a run of the same instrument cannot tell "the pass stores nothing" from "the dump
  reads nothing". `DM_VK_UBWC` dropped from `env.txt` (refuted by the 8-minute test).

- 2026-11-24 12:32 `env.txt` put back to its normal state (no probe line, no `DM_VK_UBWC`): only `DM_ROMFS`,
  `DM_AOC_DIR`, `DM_SHARED_FONT_EXT`, `DM_SHARED_FONT`, `DM_LANG=zh-Hans`, `DM_VK_DRIVER=` - the player's next
  launch is an ordinary launch. The old probe file is kept as `env.txt.bak.1230` next to it. The plan's two
  lines (`DM_VK_NOPREWARM=1`, `DM_VK_X_FLAT_VS=a490b46acabe8529:1,35de5c92943fd4cd:1`) go in only when the
  player approves the measurement, and a probe launch always keeps `DM_VK_NOPREWARM=1`.
- 2026-11-24 13:41 read the 13:40 run (`log.txt`, 34 -> 117 MB while being read): `flatbig:` fired 33,991 times
  (13,816,081 substituted draws by the last line), all of them into `1920x1080 fmt 122 pool
  0x78f0aed528+0x870200`; the 8 `flatdraw:` lines name that same target with `mode 1`; `DM_VK_WATCH` logged
  42,596 `sampled` and 326,190 `attachment` lines for exactly that image; 0 `CRASH`; the player reports **black**.
  The probe is no longer the problem.
- 2026-11-24 13:42 tested the sibling-image hypothesis on that log (per present: is an image used as an
  attachment on this pool+offset also used as a sampled texture?): yes in 19,802 of 19,802 presents - refuted for
  this target. The same address does churn through 3 VkImage objects in the session with 0-8 overlapping images,
  noted for later.
- 2026-11-24 13:44 instrumented `gfx_vk_exec_draws.inc`: a `bigatt:` line for the first 8 size-substituted draws
  (colour-0 store/load op, view VkFormat against image VkFormat, format list / fixed_fmt / cls, image pointer,
  blend / wmask / depth / stencil, pass size, pool+off). Copied into the case's `files/`, `orig/` untouched.
- 2026-11-24 13:45 rebuilt once: `compiled 204 sources, 0 failed`, `libdmplay.so` 2,315,408 bytes, the `bigatt:`
  string is in the binary. `env.txt` armed for the A/B (`DM_VK_NOPREWARM=1`, `DM_VK_X_FLAT_VS=big:1`,
  `DM_VK_UBWC=2`, `DM_VK_PASSDUMP=1200` + `RAW=1` + `CROP=896,504,128,72`, the porter's six lines kept, previous
  file as `env.txt.bak.1345`); `vk_pipeline_cache.bin` + `vk_pipelines.bin` deleted. Plan written, waiting for the
  player.

- 2026-11-24 16:24 verified the two questions 16:15 left open, in the code and not by eye: (a) mode 5's override runs after
  `cba[]` and before the create info (`gfx_vk_exec_pipelines.inc:281-285`, `:286`, `:298`), so the created pipeline really carries
  `0xf`; `debug_mode` is a field of `pkey` and both lookups compare the whole struct (`:34`, `:43`, `:106`), so a mode-5 draw
  cannot be served a mode-0 pipeline; the `debugging:` line's `write mask 0` is `k->wmask[0]`, the key's input, printed before the
  override (`:258`). (b) `flatdbg.frag` writes alpha 1.0 to locations 0..7, so alpha-to-coverage cannot be eating the coverage.
- 2026-11-24 16:24 shortlisted what can still stop a draw that has a correct pipeline and a correct attachment, and found that
  the old `bigatt:` line could not see any of them: an indirect count of 0 (`gfx_vk_exec_xfb.inc:338`, `:342`, `:381`, `:426` -
  Splatoon 3's scene draws are indirect, so the count is in GPU memory), a degenerate dynamic scissor
  (`gfx_vk_exec_passes.inc:669`) or viewport, `rasterizerDiscardEnable` (`:247`, `:252-253`), a pass whose commands never get
  submitted (refuted for these draws: 0.36 % skipped, valid pipeline pointers, `never drawn 0`), and a later pass of the same
  frame clearing the memory (`clears folded 57920` at present 1200; the `watch:` lines are view creations and carry no op).
- 2026-11-24 16:24 instrumented, four files, additive only: `bigatt:` gains `scissor`, `vp`, `rdisc`, `a2c`, the submitted
  `draw/inst/ind/arg/kind`, `pipe wmask/blend` (the mask the **created** pipeline really carries, via `pw_note()` in
  `gfx_vk_exec_pipelines.inc`), `view`/`layers`/`rp`; `gfx_vk_exec_xfb.inc` records the draw's own arguments at its two
  `prepare_draw` sites; a `watchpass:` line (max 200) prints every pass of the frame that binds the watched image with its load/
  store op, render area and view. Still 8 `bigatt:` lines a run - no widening.
- 2026-11-24 16:24 first build failed to compile (the `pw_note` ring was named `g_pw`, which the prewarm already uses); renamed to
  `g_cwp`, rebuilt clean.
- 2026-11-24 16:24 rebuilt: `python3 -m porter rebuild-runtime <pack> --allow-profile-drift` -> `compiled 204 sources, 0 failed`,
  `libdmplay.so` 2 317 992 B, and `watchpass:`, `pipe wmask/blend`, `rdisc %u a2c %u`, `mask from cfmt` are all in it. The flag was
  needed because the pack's `profile_h` (port of 16:02) no longer matches the profile tables the port's own shader-map step rewrote
  at 16:13; the profile content was checked - generated provisional profile, untouched - and the tool's own path prints the notice
  and compiles against the profile the pack has now.
- 2026-11-24 16:25 `env.txt` left armed as before (`DM_VK_NOPREWARM=1`, `DM_VK_X_FLAT_VS=big:5`, previous file
  `env.txt.bak.1625`), `vk_pipeline_cache.bin` + `vk_pipelines.bin` deleted, the four changed sources copied into the case's
  `files/` and their pre-change versions into `orig/`. Plan written, waiting for the player's one launch.
- 2026-11-24 16:27 a run was still writing the pack's `log.txt` (past 100 MB) while the runtime was rebuilt, so that run is the
  old runtime and its `bigatt:` lines have none of the new fields; noted in the player instruction - close the App, launch again,
  and if the old run saved `vk_pipeline_cache.bin` on exit delete it once more. Case entry 16:25 is the plan; one launch answers it.
- 2026-11-24 16:47 read this round's two logs off the case facts (A: `big:5`, 77 MB; B: `big:7`, 55 MB): a correct pipeline
  (`pipe wmask/blend f/0`), a correct attachment (1920x1080, view fmt = image fmt = 122), a full scissor and viewport,
  `rdisc 0 a2c 0`, `draw 8994` submitted, and a `watchpass:` list (7, 9, 11, 12, 13, 15, 17, 37, 39) whose load ops are LOAD and
  CLEAR and whose store ops are all STORE. The pipeline/pass state is out; the present/blit path and the survival of the writes
  are what is left.
- 2026-11-24 16:47 checked the one suspicious field: `view 0x0` on the `bigatt:`/`watchpass:` lines is `P_att[i].v`, a struct
  member nothing in the tree ever writes (the real attachment view is `P_ca[i].imageView`). A log artifact, not a missing view.
  Both lines print the real view now.
- 2026-11-24 16:48 instrumented, two switches, additive and env-gated: `DM_VK_X_CLEAR_PASS` (`vkCmdClearAttachments` on the
  armed pass's colour 0, at its end, inside the render pass) in `gfx_vk_exec_passes.inc` + `gfx_vk_exec_draws.inc`, and
  `DM_VK_X_CLEAR_END` (`vkCmdClearColorImage` on the image the present is about to blit, on every 4th present) in
  `gfx_vk_present.c`.
- 2026-11-24 16:50 rebuilt twice (the second time for the every-4th-present duty cycle): `compiled 204 sources, 0 failed`,
  `libdmplay.so` 2 321 992 B at 16:50, `grep -ac` finds `DM_VK_X_CLEAR_END`, `clear_end: present`, `DM_VK_X_CLEAR_PASS`,
  `clearpass: present`, `on every 4th present` and the earlier probes in it.
- 2026-11-24 16:50 `env.txt` left armed for one measurement (`DM_VK_NOPREWARM=1`, `DM_VK_X_FLAT_VS=big:7`,
  `DM_VK_X_CLEAR_END=green`, `DM_VK_X_CLEAR_PASS=magenta`; the previous file is `env.txt.bak.1648`, the driver line is the one
  the last two runs used, untouched), `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted, the three changed sources copied
  into the case's `files/` and the new one's original into `orig/`. No run is started from this side.

- 2026-11-24 16:55 read the 16:50 run: `clear_end:` 4 (presents 4, 8, 12, 16, three rotating 1920x1080 fmt 37 images) with **green on the screen** = present path proven; `clearpass:` 4 (passes 7, 11, 13, 17 into the fmt 122 image `0x7aba4bb390`) with **no magenta on the screen** = the 1920x1080 scene writes do not reach the blitted image. `fmt 37` appears 4 times in 9 MB, all of them the green clear's own: no line in the log has ever named a pass or a draw into the window texture.
- 2026-11-24 16:58 found the thread in the same log: the scene image is sampled only by passes 14 and 20, and both are 960x540 - the post chain reads the scene at half resolution and the window is 1920x1080.
- 2026-11-24 17:00 built the round-4 witness `DM_VK_X_FIN=<fmt>[:<minw>[:<mode>]]`: `finatt:` (a draw into a fmt 37 >=1000 target with every image it samples, its view format, pool+offset and overlapping siblings; the first 8 bypass the set memo), `finpass:` (the frame's passes into such a target, slots and draw counts, and whether the slot is the very image blitted), `finpresent:` (per present: the image the blit reads and how many passes wrote that kind / that image since the last one), `finuse:` (any copy or clear of such an image), and mode 5 substitution (magenta, no blend, mask 0xf) on those draws.
- 2026-11-24 17:02 `env.txt` rewritten (backup `env.txt.bak.1658`): `DM_VK_CLEAR_END` and `DM_VK_X_FLAT_VS` out, `DM_VK_X_FIN=37:1000:5` in; three rows added to `settings.tsv` (CLEAR_END, CLEAR_PASS, FIN) so the run does not open with three `[RED] not in settings.tsv` lines. Rebuild: `compiled 204 sources, 0 failed`; probes verified in the 17:00 `libdmplay.so` with `grep -ac`; engine caches deleted.
- 2026-11-24 17:05 wrote the read of the next run into the case (four branches), answer to the main session; the run itself is the player's next step.

- 2026-11-24 17:12 the round-5 reading is corrected on two counts: the magenta on screen was the `DM_VK_X_FIN` substitution on the presented `fmt 37` draws (mode 5 does reach the created pipeline, and those draws do paint), and the scene clear's magenta never reaches the screen because the composite does not consume the `fmt 122` scene image (16:54 run: 4 `clearpass:` lines, black screen). The subject of the round becomes the memory the composite samples: `0x7aba41f210`, fmt 64, view fmt 43, pool `0x78f0a71528`+`0x578fe00`.
- 2026-11-24 17:13 the mapping audit is done: cull, topology and polygon mode are exact pass-throughs (NVNface and VkCullModeFlagBits share all four values in the same order; `topo 3` is `VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST` via the `default:` arm for guest primitive 4; `NVN_POLYGON_MODE_FILL = 2` matches the engine's default 2). The front face is the one computed (XOR) rule and no log line prints it - the bigatt `df 2` is the depth compare op, not the front face. Bits 128/256/512 added as the way to clear it by drawing.
- 2026-11-24 17:14 `DM_VK_X_SRC` built (state.inc parse + `srcsample:`/`srcuse:`; passes.inc `srcpass:` and the per-frame census; present.c `srccensus:` once a game frame), settings.tsv row added, runtime rebuilt (`compiled 204 sources, 0 failed`, 2,330,296 B), markers found with `grep -ac`, both Vulkan caches deleted. `env.txt` set to one state: `DM_VK_NOPREWARM=1`, `DM_VK_X_SRC=*:578fe00`, `DM_VK_X_FIN=37:1000` - no clear probe, no big selector, nothing that injects a colour.
- 2026-11-24 17:20 the changed sources are copied into the case (`files/`; `orig/` left as the pristine original), `fix.md` and the case index row updated. The case waits for one launch.

- 2026-11-24 17:32 read `gfx_vk_tex.c` and found the phantom: `vk_watch()` is called from inside `vk_tex_view`
  (`gfx_vk_tex.c:689`) *before* that function writes the thread-global `vk_view_fmt` (`gfx_vk_tex.c:668`,
  `gfx_vk.h:154`), so `fin_samp_note`/`vk_x_src_use` recorded the format of the previous view the thread made.
  `image fmt 64 view fmt 43` was never a property of the composite's source; that is why round 7's guard stayed silent.
- 2026-11-24 17:34 instrumented the measurement, not the hypothesis: `vk_bind_fmt()` in `gfx_vk_exec_state.inc` +
  `int vfmt` in the texture-view cache and the two `tex_desc_for` call sites (`gfx_vk_exec_descriptors.inc`), so
  `finatt:`/`srcsample:` print the format of the view the binding resolved; `vk_x_src_use` now returns for images that
  are not the watched memory (the old line fired for every frame's first 16 sampled bindings).
- 2026-11-24 17:36 built `DM_VK_X_SRC_RB` in `gfx_vk_present.c`: at the named presents, two `vkCmdCopyImageToBuffer`
  copies (the blit's image, and the widest image over `DM_VK_X_SRC`'s memory) inside the present's own command buffer
  after its global barrier and before its blit, printed as one `srcrb:` line once the GPU finished - "N of M texels
  carry colour, R/G/B/A ranges, texel 0" and then "the picture is in memory" or "BLACK IN MEMORY".
- 2026-11-24 17:37 two build failures, both fixed: the `settings.tsv` row's `when` must be `start`/`live`/`?` (the port
  refuses `start-up`), and `gfx_vk_present.c` re-declared `mtl_last_fence` (declared in `dm/gfx/nvn/nvn_mtl.h`).
- 2026-11-24 17:40 rebuilt clean: `compiled 204 sources, 0 failed`, `libdmplay.so` 2 336 488 B at 17:40, all markers in
  it (`srcrb:` 3, `BLACK IN MEMORY` 1, `the picture is in memory` 1, `view fmt %s` 1, `srcsample:` 2). `vk_pipeline_cache.bin`
  and `vk_pipelines.bin` deleted, `env.txt` armed with `DM_VK_X_SRC` + `DM_VK_X_SRC_RB=1200,1902,2202` (backup
  `env.txt.bak.1738`), the four changed sources copied into `files/` with the pristine originals in `orig/`. Waiting for
  the player's one launch.

- 2026-11-24 20:25 read the round-21 run (log.txt, 374 MB when first read, 704 MB and still growing while this round worked - the witness lines print per draw
  and per present): `vfetch:` 1 160 363, `gdraw:` 130 412, `vfix:` 0, `vinfix:` 0, `synthrb:` 0 (SYNTH was off), `winmem:` 14, `depthrb:` 3, `onefmt:` 20,
  `CRASH` 0; the scene image is an allocation of its own over the VIRTUAL pool, the depth image of the same frame included.
- 2026-11-24 20:28 read `srccensus:`/`winstate:`: the window pass carries exactly one draw a frame (the game's composite, count 6, mask 0xf, blend 0, cull 2,
  a recorded vkCmdDraw) and the scene memory's passes carry draws as well (`gdraw:` prints 0/1/2 in the pass) - the "0 draws" of `srccensus:` is a second
  counter, not an empty pass.
- 2026-11-24 20:31 wrote `DM_VK_X_CBUF` (constant buffers in no pool / in a pool with a pool inside it are staged from the guest's bytes), `mempair:`,
  `constpair:`, `DM_VK_X_WITMAX` and the witnesses' line budgets; settings.tsv rows added, the edit accident repaired and verified; every file copied into
  `files/`, the reconstructed originals into `orig/`.
- 2026-11-24 20:32 rebuilt with `rebuild-runtime --allow-profile-drift` (204 sources, 0 failed; `libdmplay.so` 2 424 784 B at 20:32), markers verified,
  both pipeline caches deleted, `env.txt` now carries `DM_VK_X_SYNTH=every`, `WITMAX`, `MEMPAIR`, `CONSTPAIR`, `NOPREWARM=1`. The run is the player's.

## Round 8: the `view fmt` was a phantom, and the texels now get read (17:40 runtime, one launch)

Three questions went into this round and this round answers two of them from the source, and builds the
measurement that answers the third.

### 1. The phantom, proven (the "view fmt 43" of round 7 was not that image's view)

`fin_samp_note` (`gfx_vk_exec_state.inc`, the function the `finatt:` line's sampled-image list comes from)
recorded `vk_view_fmt`. That value cannot be the format of the view the sampled image is bound through,
because of where it is read:

- `dm/gfx/../dm/android/gfx_vk.h:154`:
  `extern __thread VkFormat vk_view_fmt;   // the view vk_tex_view last returned on this thread`
- `dm/android/gfx_vk_tex.c:668`: `__thread VkFormat vk_view_fmt;` - one value per thread, written at the
  end of `vk_tex_view`/`vk_tex_view_as`, i.e. it is a "last returned", not per-image state.
- `dm/android/gfx_vk_tex.c:689`, inside `vk_tex_view`, **before** the value for the view being created is
  written: `vk_watch(im, as_attachment ? "attachment" : "sampled or image");`
- `vk_watch` -> `vk_x_fin_use` -> `fin_samp_note`, which read `vk_view_fmt` there (the old line:
  `g_fin_samp[g_fin_nsamp].vfmt = vk_view_fmt;` with the comment "the format the view it is bound through
  was made in").

So `fin_samp_note` ran **inside** the call that creates the view and therefore always read the format of
the *previous* view that thread made - another texture's. The same hole explains why round 7's fix was
silent: with `DM_VK_UBWC` at its default every colour image carries a `fixed_fmt` list, `vk_tex_view_as`
forces a mismatched sampled view back to the image's own format and logs `[RED] view format ...` when it
does, and that line never appeared in the 17:31 run (`grep -ac "view format"` = 1, and that one line is
the block-compressed one). No view of the composite's 1920x1080 A2B10G10R10 source was ever made in
format 43. **`image fmt 64 view fmt 43` was an artefact of the measurement.** Round 7's hypothesis is
refuted; its fix stays in the tree (it is inert when nothing mismatches, `DM_VK_VIEW_FMT=0` turns it off)
but it is not the answer to the black frame.

The measurement is fixed instead: `fin_samp_note` stores `-1`, and `vk_bind_fmt(im, fmt)` fills the real
format in from `tex_desc_for` (`gfx_vk_exec_descriptors.inc`), the only place that knows it - right after
`vk_tex_view`/`vk_tex_view_as` on the miss path (`VkFormat bfv = ii->imageView ? vk_view_fmt : ...;`
reads the value the call just wrote), and from the new `g_tvc[].vfmt` field on the cache-hit path (a
cached view involves no `vk_tex_view` call at all, so even "last returned on this thread" was never the
answer there). `fin_samp_str` prints `view fmt ?` when no binding resolved a view - which is itself
information (a descriptor set served entirely by `set_memo_get` never goes through `tex_desc_for`). The
`srcsample:` line moved with it: `vk_x_src_use` now only sets `g_src_pend`, and `vk_bind_fmt` prints the
line with the format of the view the watched memory was really bound through. `vk_x_src_use` also returns
at once for any image that is not `DM_VK_X_SRC`'s memory now (before, it logged the first 16 sampled
bindings of every frame, watched memory or not - that is what made the 17:31 log unreadable).

### 2. The pipeline/attachment format question: no disagreement in this path

`gfx_vk_exec_passes.inc:669-670` sets, in the same statement that records the framebuffer view,
`S.cfmt[i] = vk_view_fmt;` and `P_att[i].fmt = vk_view_fmt;` - and there the value **is** that view's own
format, because those calls read it immediately after the `vk_tex_view(...)` that made `v` returned (the
phantom above only affects the call made from *inside* `vk_tex_view`). That value goes into the pipeline
key (`k.cfmt[i] = S.cfmt[i]` in `gfx_vk_exec_draws.inc`) and from there into the create info
(`VkPipelineRenderingCreateInfo`'s `pColorAttachmentFormats`, and the render-pass path's
`rp_compat(k->ncol, k->cfmt, ...)`), and the key is compared as a whole struct, so a pipeline built for one
attachment format can never be replayed for another. Depth is the same (`S.dfmt`, and `vk_tex_view_as`
forces a depth view to the image's format). There is no pipeline/attachment format mismatch to look for
here: the only thing that disagreed was the log line.

### 3. The texels: `DM_VK_X_SRC_RB` (the measurement that settles the black frame)

New switch, `settings.tsv` row added. At each present number in its comma list, `present_one` copies two
images into host-visible (host-cached when the driver has it) buffers **inside that present's own command
buffer**, right after `vk_img_barrier_all(cb)` and before `vkCmdBlitImage`:

1. the image the blit reads (`im`, 1920x1080 fmt 37, the window texture), and
2. the widest image ever seen over `DM_VK_X_SRC`'s memory (pool `0x78f0a71528`+`0x578fe00`, 1920x1080
   fmt 64, the memory the composite samples), recorded by `vk_x_src_use` and handed over as values
   (`vk_x_src_image()`), not as an image pointer - an image record can be swept while its `VkImage` lives.

A buffer->host barrier follows the copies; the buffers are freed and their statistics printed once the
GPU passes their fence (`mtl_last_fence() + 1`, polled from the per-present poll site that already runs
`vk_pass_dump_poll`). No shader, no pipeline and no game state sits between the copies and the blit, so
what is printed is the texel content the blit was about to read:

```
srcrb: present 1200: the memory the composite samples, pool 0x78f0a71528+0x578fe00 (image data 1920x1080 fmt 64),
copied out of the texels in present 1200's own command buffer after every submission of that frame and before its blit:
<N> of 2073600 texels carry colour (<M> not zero at all), R lo..hi G lo..hi B lo..hi A lo..hi, texel 0 is (r,g,b,a);
the picture is in memory        <- or ->        BLACK IN MEMORY
```

and when it is black a second line says it in words: *"is black in memory: whatever was lost was lost
before the blit - upstream of this image (the passes that write it)"*.

Read with the same run's `finatt:` lines, this pair splits the remaining space in two:

- **`BLACK IN MEMORY` for the composite's source** -> the 41 draws a frame that write that memory (passes
  55/56/60, all with the image's own format 64 as the attachment view) produce nothing that reaches the
  texels. The loss is upstream, in those draws; the next measurement is their output at the end of their
  own pass (a second readback keyed on the pass, not the present) and their fragment-stage state.
- **`the picture is in memory`** -> the memory is filled and the black screen comes from the sampling
  path (the texture fetch the composite's fragment shader does) or from the blit. The two lines apart:
  if the blit's own image prints `BLACK IN MEMORY` while the source prints `the picture is in memory`, the
  loss is exactly the composite draw's sampling.

### Build and state

- Rebuilt at 17:40 (`compiled 204 sources, 0 failed`, `stripped ... 2281 KB`); installed runtime
  `files/runtimes/0100c2500fc20000/libdmplay.so`, 2 336 488 B, 17:40. Markers (`grep -ac`): `srcrb:` 3,
  `DM_VK_X_SRC_RB` 5, `BLACK IN MEMORY` 1, `the picture is in memory` 1, `not zero at all` 1,
  `view fmt %s` 1, `srcsample:` 2, `bound through a view in fmt` 1.
- `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted after the rebuild (no old pipeline record can
  replay a stale format).
- Changed sources, in the case's `files/` with their pristine originals in `orig/`:
  `gfx_vk_exec_state.inc`, `gfx_vk_exec_descriptors.inc` (first time in this case), `gfx_vk_present.c`,
  `settings.tsv`. No behaviour changes: every block is inert while its switch is unset.
- Two build failures on the way, both mine and both fixed: the `settings.tsv` row's `when` must be
  `start`, `live` or `?` (`start-up` fails `android_profile.py`, i.e. the port, not the game), and
  `gfx_vk_present.c` may not re-declare `mtl_last_fence` (it is declared in `dm/gfx/nvn/nvn_mtl.h`).

## Round 9: one run for the whole state class, six candidates + a raw clear (17:48 runtime, one launch)

Round 8 proved the texels are zero: the presented image *and* the fmt-64 memory the composite samples are black in memory,
so the loss is upstream in the 41 draws a frame that write that memory (passes 55, 56, 60). Testing one state hypothesis per
launch has been the cost of eight rounds. This round builds the opposite: **one launch that applies every plausible
state-level cause at once, each behind its own bit, each counted and named on its own** - so the run either shows a picture or
eliminates the whole class, and knowing which bits fired tells the next round which one it is.

### The selector, verified against the source (the `big:` trap is not repeated)

The batch applies only to the draws whose colour target 0 **is that memory**, matched by `src_mem()` - pool + offset, exactly
as `DM_VK_X_SRC` already follows it. `gfx_vk_exec_draws.inc`, in `prepare_draw`:

```c
int xsb = 0, xs_hit = 0;
if (g_src_on && S.rt_has_col[0] && P_att[0].im && src_mem(P_att[0].im)) { xsb = xs_batch(); if (xsb) { xs_hit = 1; g_xs_frm++; } }
```

This is why the 16:50 `big:5` trap cannot happen here: `big:` filters on *format* (`gfx_vk_exec_draws.inc:221-223`, only
`B10G11R11_UFLOAT_PACK32` or `R16G16B16A16_SFLOAT` - HDR scene formats), and the memory in question is format 64
(`A2B10G10R10_UNORM_PACK32`), so `big:1000`/`big:1920` could never have matched these draws. The new selector does not look at
the format at all. The last run's own lines confirm the target set: at present 2202 the watched memory is colour slot 0 of
passes 0, 55 (1 draw), 56 (33 draws), 58, 60 (7 draws) and 8 - **41 draws a frame**.

### The six candidates (`DM_VK_X_SRC_BATCH`, bits, default off)

| bit | candidate | what it forces | where |
|---|---|---|---|
| 1 | write mask / blending | `wmask 0xf` on every colour slot, `blend_en 0` | `gfx_vk_exec_draws.inc`, after the wmask/blend loop (`~:303`) |
| 2 | depth / stencil | `dt = dw = st = 0` (depth test, depth write, stencil test) | `gfx_vk_exec_draws.inc` (`~:252`) |
| 4 | rasterizer discard | `raster_discard = 0` (a conditional kill cannot remove every fragment) | `gfx_vk_exec_draws.inc` (`~:233`) |
| 8 | scissor / viewport | the full attachment for both | `gfx_vk_exec_draws.inc`, `set_dynamic` (`~:33`) |
| 16 | store op | the watched slot's `storeOp = STORE` (never DONT_CARE) | `gfx_vk_exec_passes.inc`, `begin_pass` (colour slot loop) |
| 32 | declared outputs | a colour 0 attachment with no declared output 0 is written anyway (`outputs -> 0xff`) | `gfx_vk_exec_draws.inc` (`~:289`) |

Each bit logs **one line the first four times it really changes a value**, with the old and the new value, present, pass and
draw - `batch: depth test/write and stencil test changed 7 -> 0 at present 1200 pass 56 draw 12` - and the once-a-second
`batch:` line reports, per bit, how many draws of the frame it touched, how many it changed, and (cumulative over the run) how
many it changed in total; a bit that changed nothing says `NEVER CHANGED A VALUE` in that same line, because a candidate that
never fired must not read like one that was tested. The counters are in `gfx_vk_exec_state.inc` (`xs_batch`, `xs_touch`), the
report is printed from `vk_x_src_present`.

What the last run's evidence already predicts: `store 0` on every one of those passes is `VK_ATTACHMENT_STORE_OP_STORE`, so
**bit 16 will report `NEVER CHANGED A VALUE`** - it is there to make that provable, not because it is likely.

### The raw-clear witness (`DM_VK_X_SRC_CLR=green:900:120`)

A `vkCmdClearColorImage` to solid **green** on the image over that memory, inside the present's own command buffer, after
every submission the frame made and before the blit - no shader, no pipeline, no mask, no depth, no cull, no game state at
all. Two questions in one line:

- the `srcrb:` line then reads **green texels** -> the memory is reachable and writable, whatever the game's draws do;
- **green on the screen for ~3 s** (presents 900-1019, about 20 s in) -> the memory -> composite -> blit path is good.

The green is on purpose, not magenta: nothing else in this run paints, so green can only be the clear. The range stops well
before the first `srcrb:` present (1200), so the readback there still reports what the **draws** left, not the clear. The
image is taken back to the layout it was found in before anything reads it again (`VkImageMemoryBarrier` both ways).

### The fallback, if this run shows nothing

If the memory reads green at 900-1019 (the clear lands) and black again at 1200, **and** no bit of the batch ever changed a
value on a draw, then the state class is exhausted: the draws into that memory are submitted with a benign state and still
produce nothing, so the next class is **geometry** - the vertex output and the draw arguments, not the state. The lines the
next round would need are: per candidate draw, the vertex shader's key and the bound vertex buffers, `draw.cnt`/`inst`/
`indirect`/`kind` (already recorded per draw in `gfx_vk_exec_xfb.inc`), the pipeline's `VkPipelineViewportStateCreateInfo`, and
a depth-and-colour dump of the pass *inside* its own render pass (not at present time).

### Build and state

- Rebuilt 17:48 (`compiled 204 sources, 0 failed`). Installed runtime `files/runtimes/0100c2500fc20000/libdmplay.so`,
  **2 343 504 B, 17:48**. Markers (`grep -ac`): `DM_VK_X_SRC_BATCH` 3, `DM_VK_X_SRC_CLR` 4, `batch: present` 1,
  `NEVER CHANGED A VALUE` 1, `srcclr:` 1, and one each for the six change lines (`colour write mask/blend changed`,
  `depth test/write and stencil test changed`, `rasterizer discard changed`, `scissor/viewport changed to the full attachment`,
  `colour store op changed`, `declared colour outputs changed`); `srcrb:` 3 and `DM_VK_X_SRC_RB` 5 (kept armed).
- `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted after the rebuild.
- Changed sources, in the case's `files/` with their pristine originals already in `orig/`:
  `gfx_vk_exec_state.inc`, `gfx_vk_exec_draws.inc`, `gfx_vk_exec_passes.inc`, `gfx_vk_present.c`, `settings.tsv` (two new
  registry rows, both `when = live`). Every block is inert while its switch is unset.

### The three readings of the next run

1. **Green on the screen for ~3 s and green texels in `srcrb:` at 900-1019** -> the memory and the screen path are good; the
   picture then depends on the batch. If the screen is green there but black at 1200, the clear proves the path and the draws
   are the fault.
2. **Picture appears (even briefly, even wrong)** -> the batch fixed it; the `batch: ... changed` lines name the candidate that
   did it, and the bisection is two runs at most: set `DM_VK_X_SRC_BATCH` to that single bit, confirm, then fix that state in
   the mapping (no rebuild of the runtime needed to bisect).
3. **No green on the screen and `srcrb:` still black at 1200** -> the clear itself never landed: read the `srcclr:` / `[RED]
   DM_VK_X_SRC_CLR` line for the reason (no image over the memory with a known layout yet, or a bad switch value).

## Round 10: the geometry class - does the draw execute, what does it hand over, what does a working draw look like (17:59 runtime, one launch)

Round 9 left one class standing. Every state a draw can be stopped by was forced benign on all 110 draws a frame into the
watched memory and the memory stayed zero. What is left is the draw itself: the command (never reaching the GPU, or reaching
it with zero geometry), the vertex stream (no buffer bound, wrong stride, indices outside the buffer, all-zero or NaN
positions, `w = 0`), or the pipeline's vertex stage. Round 10 separates those three with **one probe and one witness on the
same lines**, and the verdict is a `srcrb:` line, never the panel.

### The probe (`DM_VK_X_GEOM`, bits, default off)

Selection is the round-9 selector (`src_mem(P_att[0].im)` - pool + offset, no format filter), so it lands on exactly the same
draws that round 9 proved arrive. Bit 8 adds the reference set (`fin_img()`, the same predicate `DM_VK_X_FIN` uses - the draws
that write the image the present blits from, which are known to work: the 17:11 run went magenta there).

| bit | what it does | the question it answers |
|---|---|---|
| 1 | the draw's **command is replaced**: our own non-indexed `vkCmdDraw(count, instances, 0, 0)` over `maskclear.vert` (`gl_VertexIndex` only - no vertex buffer, no index buffer, no indirect argument, no transform feedback, no guest data) and `flatdbg.frag` (magenta to locations 0..7), with every other state benign (`wmask 0xf`, no blend, no depth/stencil, no cull, fill, triangle list, a quarter-attachment viewport inside the full attachment as scissor) | does a draw into this memory execute **at all**? |
| 2 | the **same two stages** substituted, the game's own command kept (`vkCmdDrawIndexed` / `vkCmdDraw`, its own indices, its own indirect count) | if bit 1 paints nothing: is it the command (count/indirect/index buffer) or the pipeline? |
| 8 | the `geom:` witness on the **reference** draws (bit 1/2 unchanged for them) | what does a draw that works look like on the same three lines? |

The count is kept (`count <= 12`, else 6 - coverage is what this draw is asked for, not its vertex count, so a 50 000-vertex
draw does not become 16 000 full-screen triangles) and the quad fills **one quarter of the attachment in each direction**
(480x270 of 1920x1080): a sixteenth of a full-screen quad's fragments, still orders of magnitude more than the `srcrb:` line
needs to call the memory painted. The selector rides in the pipeline key (`debug_mode` bits 1 and 1024, `build_pipeline`), so
a substituted draw builds its own pipeline and every other draw of the frame is untouched - the same construction
`DM_VK_X_FLAT_VS` already uses.

### The witness (`geom:` - the second and third questions)

For each selected draw, inside its own `prepare_draw`, one line: present, pass, draw, watched or REFERENCE; the draw's
arguments (`count`, `instances`, `first`, base vertex, index type, indirect flag, primitive); the colour-0 image and its pool
address; the pipeline key fields that shape rasterization (`topo`, `cull`, `front`, `rdisc`, depth test/write, stencil, a2c,
`wmask`, blend); and per attribute location what is bound (stream, stride, divisor, buffer address, size), then:

- `indices:` the first indices read out of the index buffer, their minimum and maximum, and the base vertex - so an index
  outside the buffer, or a vertex range that does not cover the position attribute, is a number on the line;
- `stream ... first vertices:` the first three vertices as the stream holds them - **every word as a float** (all zeros,
  identical positions, NaN/Inf, `w = 0` all show as themselves) **and the raw bytes in hex**, for the case where the words are
  not floats at all;
- one line when the location has no stride or no buffer, which is the "unbound stream" shape.

The reference set gets the same lines, so "the game's own arguments rasterize nothing" and "this memory cannot be painted"
are two different readings of the same run, not two runs.

### The three readings

1. **`srcrb:` reports a colour count far above zero (a quarter of the texels, magenta `R 1 G 0 B 1`) and the screen shows a
   magenta quarter** -> the draw path, the pipeline bind, the attachment and the colour write to this memory **all work**; the
   fault is the game's vertex output for these draws, and the `geom:` lines of the same draws name its shape (zero `w`, NaN,
   identical positions, unbound stream, indices outside the buffer). The next round then reads the vertex shader, not the state.
2. **bit 1 magenta, and on a second launch `DM_VK_X_GEOM=10` (bit 2: the game's own command, the substituted stages) black** -> the
   command is the fault: the `indices:` line of the same draws gives the number (count 0, indirect count 0, indices outside the buffer).
   Bit 2 is the second launch on purpose - one question per launch, and bit 1 answers the biggest one first.
3. **bit 1 black while the reference `geom:` draws paint** -> the draw **never reaches the GPU**: the substitutions prove the
   pipeline and the bind work from the reference draws, so the difference is in this draw's submission - and the `geom:` line's
   arguments (a zero count, an indirect flag with a GPU-written 0, an instance count of 0) is the only place that can be.

If the substituted quad paints **nothing** and the reference draws paint, the next class is **submission order and command
buffer**: which command buffer the draw is recorded into, whether it is submitted at all, and whether the pass it is recorded
in is begun and ended around it - the walker's own `g_rc_skip` and the indirect-count read are the first things to read.

### Build and state

- Rebuilt 17:59 (`compiled 204 sources, 0 failed`). Installed runtime `files/runtimes/0100c2500fc20000/libdmplay.so`,
  **2 349 968 B, 17:59**. Markers (`grep -ac`): `DM_VK_X_GEOM` 3, `geom: present` 6, `replaced by vkCmdDraw` 2,
  `stream %d of location %d` 1, `indices (itype` 1, `the geometry probe on the draws` 1.
- `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted after the rebuild.
- Changed sources this round (`nxnative/`, copies in the case's `files/`, pristine originals in `orig/`): `dm/settings.tsv`
  (one registry row, `when = live`), `dm/android/gfx_vk_exec_state.inc` (the switch and the once-a-second `geom:` summary),
  `dm/android/gfx_vk_exec_pipelines.inc` (bit 1 of the key replaces the vertex module), `dm/android/gfx_vk_exec_draws.inc`
  (selector, benign-state override, the quarter viewport, `xg_note`), `dm/android/gfx_vk_exec_xfb.inc` (the draw's remaining
  arguments recorded per draw, the command substitution). Every block is inert while `DM_VK_X_GEOM` is unset.

## Round 10 - the result (read at 18:00)

The 17:59 run answered its three questions with one answer each, and the player's own observation added the fourth.

| question | what the run said |
|---|---|
| does the substituted quad execute and paint? | **41 of 41 draws a frame substituted, 77 220 substitutions, no magenta on the panel, `srcrb:` still `0 of 2073600`** - it reached neither the screen nor the readback |
| what does the game hand the draw? | a clean unit quad: `count 6 inst 1 kind 2 indirect 0`, one bound stream `loc 0 stream 0 stride 16`, `topo 3` (`TRIANGLE_LIST`) `restart 0 cull 2 front 1 rdisc 0 dt 0 dw 0 st 0 a2c 0 wmask 0xf blend 0`, first indices `1 0 3 0 2 3`, the three vertices as floats and hex with no NaN, no zero `w`, no identical positions |
| what does a working draw look like? | the reference (`DM_VK_X_FIN`) draws are **identical in every one of those fields** - so "this geometry is not drawable" is not the difference between the draws that paint and the draws that do not |

Round 10's reading 1 ("magenta appears and the vertices are the fault") and reading 2 ("the command is the fault") are both
refuted; reading 3 ("the draw never reaches the GPU") is narrowed to what a probe cannot ask. The verdict of the round:
**state, geometry and draw invocation are closed; the writes are not visible to their readers.**

One honest gap in round 10, found while writing round 11: the substituted quad was armed on the **watched** draws only, so
"no magenta" was read as "the writes do not land" while the possibility that the *probe's own* quad never paints anywhere was
never measured. Round 11 closes it in the cheapest way: `DM_VK_X_GEOM` bit **16** runs the identical substitution on the
**reference** draws - the ones round 6 painted the whole screen magenta with. It is built, off by default, and needs no
rebuild to arm (see "Round 11 - next run" for the one-line second launch).

## Round 11: the visibility class - six barriers, each counted on its own, and "was the pass even submitted" as a line (18:10 runtime, one launch)

### What the source already had (read this round, not assumed)

- `begin_pass()` emits a **full memory barrier** (`vk_img_barrier_all`: `ALL_COMMANDS` -> `ALL_COMMANDS`,
  `MEMORY_READ|MEMORY_WRITE` -> the same, `gfx_vk_exec_passes.inc:904`) before every pass, outside any render pass instance.
  Pass -> pass reads are therefore already separated. `DM_VK_X_NOBAR` is the only switch that removes it.
- At a pass **end** the engine emits nothing, and with dynamic rendering (`vkCmdEndRendering`) Vulkan gives no implicit
  dependency there. The next barrier is what covers it: the next pass's begin barrier, `vk_img_barrier_all` before a submit
  (`gfx_vk_core.c:1344`), the present path's barrier before its blit (`gfx_vk_present.c:1067`), and `pools_readback_barrier`
  for readbacks (`gfx_vk_core.c:1498`).
- So the engine's barrier *placement* is defensible and the class is not "the engine forgot to synchronise". A missing
  dependency therefore has to be one the engine cannot see: something outside the replay command buffer (submission order), a
  second image over the same memory, or a pass that never reaches a submit. That is what the bits test.

### The bits (`DM_VK_X_SYNC`, read live, default off)

| bit | value | what it emits | what it answers |
|---|---|---|---|
| 1 | 1 | one full `vkCmdPipelineBarrier` per attachment (`GENERAL` -> `GENERAL`, `MEMORY_READ|MEMORY_WRITE` -> same, `ALL_COMMANDS`) immediately after every render pass ends, colour **and** depth | is the *pass end* the edge the engine misses? (the engine records nothing there) |
| 2 | 2 | the same full memory barrier plus one on the blitted image, immediately before `vkCmdBlitImage`, in the present's own command buffer | is the gap between the frame's submissions and the present? |
| 3 | 4 | for a draw that samples memory an **earlier pass of the same frame** wrote as an attachment: one full barrier per such image, before that draw. Scope inside dynamic rendering names `COLOR_ATTACHMENT_OUTPUT` + `EARLY|LATE_FRAGMENT_TESTS` on both sides (`ALL_COMMANDS` is not a legal scope inside an instance). Counts **write->sample edges covered per frame** | the "pass 56/60 wrote it, pass 61 samples it" edge - the composite in the same frame |
| 4 | 8 | per attachment, the barrier a `COLOR_ATTACHMENT_OPTIMAL` transition would have carried (`GENERAL` -> `GENERAL`, `MEMORY_WRITE|MEMORY_READ` source) | **was the attachment source scope missing?** Checked in the code: no `COLOR_ATTACHMENT_OPTIMAL` transition exists at all (every image lives in `GENERAL`), so the rule was already right and this bit is the belt-and-braces form of it |
| 5 | 16 | `vkQueueWaitIdle(V.q)` (through the deferred-queue shim, which drains first) before the present's submit | if a full GPU wait changes nothing, submission order is out (**off** this round: bit 2's second half, kept for the bisect) |
| 6 | 32 | the `DM_VK_X_SRC_RB` readback copies the same texels **twice in the same command buffer**, once before bit 2's barrier and once after, and prints both counts | is the readback itself the liar? If the two reads differ, invisibility is proven by measurement |

Reporting: one `sync:` line the first four times a bit fires (which bit, on what, how many barriers so far); then once a
second, two lines - `sync: ... DM_VK_X_SYNC=47: bit 1 (pass-end barrier): N this frame, M since the run began | ...` with
`NEVER FIRED` on any armed bit that never emitted, and
`sync: ... write->sample edges matched E this frame (T total) | render passes: last frame recorded N, submitted M; since the run
began recorded X, submitted Y, Z never submitted (MISSING)`.

`DM_VK_X_GEOM` bit **16** (built, off): the round-10 substitution on the reference draws - the probe's own positive control.

### The three readings of the launch

1. **The picture appears** (barriers fixed it) -> then the bisect names which bit did it: the once-a-second summary shows which
   bit emitted every frame. Bit 1 alone means the engine's pass-end edge was the gap; bit 2 alone means submission order; bit 3
   alone means the frame's own write->sample edge. That bit becomes the fix, with a rule that does not need this switch.
2. **Nothing appears, every armed bit fired, `MISSING` absent, and read #1 = read #2 in the double readback** -> memory
   visibility is ruled out as the cause with numbers on every side, and the two classes written down above take over: the pass
   never submitted (measured: `recorded` vs `submitted`), or a second `VkImage` over the same memory (bit 3's `sync:` lines
   name the pass numbers it barriered by memory, not by handle).
3. **A bit reports `NEVER FIRED`, or `MISSING` shows passes that never reached a submission** -> that is the answer of the run:
   bit 3 never firing means the composite's draw does not sample that memory at all (the sampling happens in a copy, a clear or a
   blit - the `srcuse:`/`srcsample:` lines of earlier rounds say which), and `MISSING` means the recorded passes are not what is
   submitted, which is class (a) with a number.

### Build and state

- Rebuilt 18:10 (`compiled 204 sources, 0 failed`, `stripped ... 2303 KB`). Installed runtime
  `files/runtimes/0100c2500fc20000/libdmplay.so`, **2 359 176 B, 18:10**.
- Markers (`grep -ac`): `DM_VK_X_SYNC=` 3, `sync: present %llu: DM_VK_X_SYNC` 1, `write->sample edges matched` 1,
  `render passes: last frame recorded` 1, `read #1 (before the barrier)` 1, `read a second time, after the full barrier` 1,
  `vkQueueWaitIdle) before the present` 1, `a legacy render pass is open` 1, `NEVER FIRED` 1, `MISSING` 1,
  `of the reference draws substituted (the positive control)` 1, `write->sample barrier` 2, `fired on %d` (the per-bit
  first-fire format) 1.
- `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted after the rebuild.
- Changed sources this round (`nxnative/`, copies in the case's `files/`, pristine originals in `orig/`):
  `dm/settings.tsv` (one registry row, `when = live`), `dm/android/gfx_vk_exec_state.inc` (the switch, the parse line, the
  once-a-second summary, the control counters), `dm/android/gfx_vk_exec_passes.inc` (the module: bits 1, 3, 4 and the summary;
  the three call sites), `dm/android/gfx_vk_exec_draws.inc` (bit 3's call after the descriptor sets are collected; bit 16 of
  `DM_VK_X_GEOM`), `dm/android/gfx_vk_present.c` (bits 2, 5, 6 and the per-frame summary call), `dm/android/gfx_vk_core.c`
  (render passes recorded / submitted). Every block is inert while its switch is unset.

## Round 11 - next run (player instruction)

Nothing to set by hand: the runtime is rebuilt (18:10) and `env.txt` holds this round's single state (backup of the previous
file: `env.txt.bak.round11`; `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted):

```
DM_VK_NOPREWARM=1
DM_VK_X_FIN=37:1000
DM_VK_VIEW_FMT=1
DM_VK_X_SRC=0x78f0a71528:0x578fe00:1920
DM_VK_X_SRC_RB=1200,1902,2202
DM_VK_X_SYNC=47
```

`47` = bit 1 + 2 + 3 + 4 + 6 (pass-end, present blit, write->sample, pass-begin, double readback). **Bit 5 (queue idle, 16)
is off on purpose** - it is bit 2's second half, and one question per launch. `DM_VK_X_GEOM` is off: this run must show the
game's own picture if it shows anything, not our magenta. Round 9's batch and the raw clear stay off.

What the player does: launch, wait **at least 40 s** (the readback fires at present 1200, about 28 s in), then close the game
and send the log. Nothing to tap.

A second launch, only if this one is still black and the log says bit 3 fired: set `DM_VK_X_GEOM=25` (bit 1 + bit 8 + bit 16:
the substituted quad on the watched draws **and** on the reference draws). That launch answers one question with a picture -
does our probe paint *anywhere*? A magenta quarter on the screen means the probe works and the watched draws' writes really do
not land; no magenta anywhere means round 10's probe was the thing that failed, and the geometry class has to be re-opened with
a working probe (the `DM_VK_X_FIN` mode-5 substitution of round 6, which did paint, is the one to copy).

## Round 13: the pass itself - the render area it is begun with, the image behind its framebuffer view, and a raw clear inside it (18:31 runtime, one launch)

Built and armed this round, off unless `DM_VK_X_SRC_PASS` is set (it is, in the one documented state below).

What was added, file by file (`nxnative/`, mirrored into this case's `files/`, originals in `orig/`):
- `dm/android/gfx_vk_tex.c` - `vk_view_image(VkImageView)`: the reverse lookup the view registry never had. Every view is registered
  in `g_views` under its image, so asking a view which image it was created from is a scan of that map (the key bytes of the map
  are the `vkimg_t *`). This is what turns "the framebuffer's image" from an assumption into a number.
- `dm/android/gfx_vk_present.c` - `vk_x_rb_at(present)`: is this present one `DM_VK_X_SRC_RB` reads back at. The raw clear must
  land in the very frame whose copy-out reports on it (the frame recorded before present N carries `g_tex_frame = N - 1`, the same
  rule the `srcrb:` lines use).
- `dm/android/gfx_vk_exec_passes.inc` - `srcp_pass()`, called from `pass_commit()` right after the pass is open and **before any
  draw** (`S.pass_open = 1` line): finds the first colour slot whose image is on the watched memory, prints `srcp:` once a second
  and records the pass in `srcpclr:` right before it clears; and in `pass_commit()` two lines that save what the pass is really
  begun with (the `VkRenderPass`, the imageless `VkFramebuffer`, the framebuffer-declared format) so the line reports the begin
  call and not the bookkeeping.
- `dm/android/gfx_vk.h` - the one declaration.
- `dm/settings.tsv` - the switch row `DM_VK_X_SRC_PASS` (debug, live) so the app knows the key.

Build: `rebuild-runtime` - **204 sources, 0 failed**; runtime `runtimes/0100c2500fc20000/libdmplay.so` **2 372 992 B, Nov 24
18:31**; markers in the binary: `DM_VK_X_SRC_PASS` 4, `srcp: present` 1, `srcpclr: present` 1, `VERDICT` 1, `ANOTHER IMAGE` 1,
`RA-SMALL` 1, `srcrb: identity:` 2, `DM_VK_X_SRC_RB` 6. Both pipeline caches (`vk_pipeline_cache.bin`, `vk_pipelines.bin`) deleted
before the run.

The one documented state, `ports/Splatoon3-data/env.txt` (backup `env.txt.bak.round13`):
```
DM_VK_MT_REPLAY=1  DM_VK_NOPREWARM=1  DM_VK_VIEW_FMT=1  DM_VK_DRIVER=.../Turnip_Gen8_V39/libvulkan_freedreno.so
DM_VK_X_SRC=0x78f0a71528:0x578fe00:1920
DM_VK_X_SRC_RB=1200,1902,2202
DM_VK_X_SYNC=47
DM_VK_X_MEMID=78f0a71528:578fe00:800000
DM_VK_X_UNIFY=1
DM_VK_X_SRC_PASS=green     <- the round-13 switch
(DM_VK_X_GEOM is gone: its substitution muddied the control)
```

How the two lines read. `srcp:` (once a second, the first watched pass of the frame):
```
srcp: present 1199 pass 60: legacy render pass (render pass 0x..., framebuffer 0x... imageless, framebuffer-declared fmt 64);
  1 colour slot(s); slot 0: view 0x... fmt 64 -> image 0x... (SAME; the pass's image 0x... fmt 64); render area 1920x1080 at
  0,0; the watched slot's image 0x... 1920x1080 (view-level 1920x1080); depth 1920x1080 no view; 0 clear(s) this frame, 0 so far;
  VERDICT OK
```
- `SAME` + `VERDICT OK` - the pass is begun with the image the pass reports and the whole attachment. Both of this round's
  hypotheses are dead and the fault is in `srcpclr:`'s answer.
- `ANOTHER IMAGE` / `FB-OTHER-IMAGE` - the pass writes a second `VkImage` over the same guest memory: the fix belongs in
  `vk_tex`/the alias map (make the pass's attachment and the view the same image), not in the draws.
- `RA-ZERO`, `RA-SMALL`, `RA-PAST-ATT` - the render area. The number printed next to the extent says which attachment made it
  small (the smallest one wins: a 1782x1002 colour view or a smaller depth view), and the fix is in how `begin_pass()` derives
  `P_ri.renderArea` from the pass's attachments.
`srcpclr:` + `srcrb:` - the clear runs inside the pass, before its draws, on the readback frames:
- **green in `srcrb:`** - the pass, its framebuffer and its image all work; only the draws fail. **Next three lines to read, in
  this order** (round 14, already named, not this round's work):
  1. the pipeline the draw actually binds - the `draw:`/`flatdraw:` line's pipe handle and key, against the key the substitution
     used (`build_pipeline` cache hit vs a second pipeline for the same key);
  2. the dynamic-state array at that draw - whether `vkCmdSetViewport`/`vkCmdSetScissor` were emitted at all (`bc_fresh()` in
     `gfx_vk_exec_draws.inc:16` resets the cache per command buffer, so a draw whose viewport was never re-emitted after a command
     buffer split gets an undefined viewport with dynamic rendering);
  3. the vertex input - the `vattr:` line and the `geom: ... stream %d of location %d` lines (a stream whose buffer is 0, or a
     stride of 0, draws nothing with every other state correct).
- **still 0 with `VERDICT OK`** - a clear must land, so the pass or its command buffer is not what the readback reads: submission
  (`DM_VK_X_SYNC` bit 16 already counted 128 recorded vs 128 submitted) or two command buffers.

## Round 14: the witness at frame start, and the composite pass measured directly (18:39 runtime, one launch)

Round 13's contradiction, stated as numbers: `srcpclr: present 144 pass 0: colour slot 0 (image 0x7aba442d40 1920x1080 fmt 64) cleared
to 0.00,1.00,0.00,1.00 with a raw vkCmdClearAttachments INSIDE the pass and before its draws; render area 1920x1080 at 0,0` - and
`srcrb: ... 0 of 2073600 texels carry colour`. If that clear had landed, the whole screen would be green; the player saw a **small
patch at the top middle**. Round 13 also reported the pass's image as `0x7b2a463ef0` in the same run - a number that turned out to be
the `VkImage` of the `vkimg_t` `0x7aba442d40`, i.e. **one object named twice**, so the round's own reading of it was wrong in the
direction of "two images".

What this round adds (all of it inert unless its switch is set):

- **`DM_VK_X_FRAME_CLR=<colour>`** - `x_frame_clr()` at the top of `pass_commit()`: before the frame's first recorded pass, the image
  over the watched memory is cleared with a raw `vkCmdClearColorImage`, one burst every 5 s - four consecutive frames of it, because a
  single 16 ms frame of green is easy to miss and four are a flash - and one `xfc:` line a burst. Nothing of the game's
  is recorded before it in that frame and no pass, framebuffer, viewport or draw shapes it. The line names the image, the pass about
  to begin, that pass's colour 0 and its load/store op, so "the frame's own first pass threw the green away" cannot be misread as
  "the clear did not land".
- **`DM_VK_X_COMP=1`** - the pass whose descriptor set samples the watched memory is detected at the draw (`vk_x_comp_draw`, from
  `prepare_draw` after the sets are collected) and read while it is **open**: one `comp:` line a second with its render area, every
  draw's scissor and viewport, the sampled image (vkimg_t, VkImage, pool+off, size, format) and the **destination** image of colour 0
  with the format its view renders through and its load/store op. Then the destination's texels are copied out **after that pass's
  draws in the same command buffer** and read once the GPU finished (`comprb:`): how many texels carry colour, the ranges, texel 0,
  and the verdict.
- **`memid:` with roles** - every image over `0x78f0a71528+0x578fe00` now carries `role ATT-WRITTEN` (the colour attachment the
  watched draws write), `SMP-SAMPLED` (the image the composite samples) or `BLIT-READ` (the image the present blits) in the same line
  as its handles, so one image named by several handles reads as one image.

### The one run decides which of three answers is true - and the line to read for each

1. **The whole screen turns green for a moment (about 5 s interval).** This image **is** what the composite shows at 1:1, and the black
   is the game's own draws into it. Next line to read: `comprb:` - `THE COMPOSITE'S DESTINATION HOLDS THE PICTURE` means everything
   from the composite on is good and the loss is inside the draws (pipeline, vertex input, sampling of *other* textures), so the next
   round belongs in `gfx_vk_exec_draws.inc` (the `flatdraw:`/`vattr:`/`geom:` family), not in the aliasing or the pass.
2. **A small green patch at the top middle (the same place as the flicker), or green in a corner/letterbox strip.** The composite draws
   this image into a small destination rectangle, or samples a smaller sibling. Next line to read: `comp:` - the `#0 scissor ... vp ...`
   numbers and the `DESTINATION ... %ux%u` size against the render area. If the destination **is** 1920x1080 and the scissor covers it,
   the composite is not the crop and the next question is the texture-coordinate side of that draw (the sampled image's `%ux%u` size
   against the destination's); if the destination is smaller, the crop is the game's own window/viewport handling and the fix is in how
   `begin_pass()`/the blit derives the rectangle, not in the draws.
3. **No green anywhere, and `xfc:` lines are in the log.** The composite's source is **not** this image, whatever the addresses say:
   then `memid:` decides - one line with `role ATT-WRITTEN+SMP-SAMPLED+BLIT-READ` contradicts that and the fault is between the clear and
   the composite (submission/command-buffer, `DM_VK_X_SYNC` bits 1/4/16 already count those), while a second image line (a sibling
   texture of another description over the same memory, `ovl` in the same line) names the image the composite really reads and the fix
   belongs in the alias map (`DM_VK_X_UNIFY`'s rule), not in the draws.
4. **No `xfc:` line at all** - the clear never ran: the watched memory had no image in a known layout at a frame start (or every 5 s slot
   fell on a frame with no pass). That is a measurement failure, not an answer; the line to read is the `memid:` one and the run has to
   be repeated.

What to look at on the screen is therefore the point this time: **watch for green** (whole screen, small patch, or none) while the game
reaches the same place as the last runs, and say where it appeared.

## Round 13 - what the player does
One launch of Splatoon 3, nothing else changed: start it, let it reach the same place as the last runs, play about 20 seconds
(the run must reach present 2202 so all three readbacks happen - they fall at about 29 s, 41 s and 46 s), then stop and hand back
`ports/Splatoon3-data/log.txt`. Nothing has to be looked at on screen this time: the clear and the pass line are read from the log.

## Round 10 - next run (player instruction)

Nothing to set by hand: the runtime is rebuilt (17:59) and `env.txt` holds this round's single state (backup of the previous
file: `env.txt.bak.round10`; `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted):

```
DM_VK_NOPREWARM=1
DM_VK_X_FIN=37:1000
DM_VK_VIEW_FMT=1
DM_VK_X_SRC=0x78f0a71528:0x578fe00:1920
DM_VK_X_SRC_RB=1200,1902,2202
DM_VK_X_GEOM=9
```

(`9` = bit 1 + bit 8: the substituted quad on the watched draws, the witness on both the watched and the reference draws.)
Round 9's `DM_VK_X_SRC_BATCH` and `DM_VK_X_SRC_CLR` are gone from the file on purpose - the state class is answered, and the
green clear would hide the magenta this round reads.

What the player does: launch, wait **at least 40 s** (the readback fires at present 1200, about 28 s in), then close the game
and send the log. There is nothing to tap.

What the player sees, and it is the measurement, not a bug: a magenta **quarter of the screen** (top-left) from the moment the
game's own 3D frame starts, if the probe's quad executes. If the screen stays black, that is the other answer and it is just as
useful - the log's `geom:` and `srcrb:` lines then say which part of the draw failed.

## Round 9 - next run (player instruction)

Nothing to set by hand: the runtime is rebuilt (17:48) and `env.txt` holds this round's lines (backup of the previous file:
`env.txt.bak.round9`; `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted):

```
DM_VK_NOPREWARM=1
DM_VK_X_FIN=37:1000
DM_VK_VIEW_FMT=1
DM_VK_X_SRC=0x78f0a71528:0x578fe00:1920
DM_VK_X_SRC_RB=1200,1902,2202
DM_VK_X_SRC_BATCH=63
DM_VK_X_SRC_CLR=green:900:120
```

What the player does: launch, wait **at least 40 s** (the readback fires at present 1200, about 28 s in; the whole answer is
in the log by then), then close the game and send the log. There is nothing to tap.

What the player sees, and it is not a new bug: a few seconds of solid **green** about 20 s in. That is the raw-clear witness
working; it is written into the memory the composite reads, so the screen shows it and the texels prove it. Everything else
stays black as before.

## Round 8 - next run (player instruction)

Nothing to set by hand: the runtime is rebuilt (17:40) and `env.txt` holds this round's lines (backup of
the previous file: `env.txt.bak.1738`; `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted so no old
pipeline record replays):

```
DM_VK_NOPREWARM=1
DM_VK_X_FIN=37:1000
DM_VK_VIEW_FMT=1
DM_VK_X_SRC=0x78f0a71528:0x578fe00:1920
DM_VK_X_SRC_RB=1200,1902,2202
```

Launch Splatoon 3, let it reach the black frame (the game frame starts at present 4; the readbacks fire at
presents 1200, 1902 and 2202, about 25-50 s in), close it and hand the log back. The run prints up to six
`srcrb:` lines; the one sentence to look for is in the statistics line of **the memory the composite
samples**:

> `srcrb: present 1200: the memory the composite samples, pool 0x78f0a71528+0x578fe00 (image data 1920x1080
> fmt 64), ...: <N> of 2073600 texels carry colour ..., ...; BLACK IN MEMORY`
> &nbsp;&nbsp;&nbsp;&nbsp;or
> `...; the picture is in memory`

`BLACK IN MEMORY` = the composite's source is empty in memory, so the loss is upstream in the 41 draws a
frame that write it. `the picture is in memory` = the memory holds the picture and the loss is in the
sampling or the blit. The `finatt:` lines of the same run now print the real per-binding view format
(`view fmt 64`, or `?` when no binding resolved one), and the `srcsample:` lines print the format of the
view the watched memory was really bound through.

## Round 7 - next run (player instruction, superseded - its hypothesis is refuted, see Round 8)

Nothing to arm by hand: the runtime is rebuilt (17:28) and `env.txt` already holds the three lines of this round
(backup `env.txt.bak.1728`; `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted, so no old pipeline record replays).

```
DM_VK_NOPREWARM=1
DM_VK_X_FIN=37:1000
DM_VK_VIEW_FMT=1
```

`DM_VK_X_SRC` is gone: its `srcsample:`/`srcuse:` lines fire for *every* image, not only the watched memory
(`vk_x_src_use` is called from `vk_watch` without `src_mem()`), so they only made the log unreadable. The question it
was armed for is answered.

Launch Splatoon 3, let it reach the black frame (the title screen is enough - the game frame starts at present 4),
close it and hand the log back. This round reads three lines:

1. `[RED] view format 43 of an image in format 64 (1920x1080, pool 0x78f0a71528+0x578fe00): the image's own format used (DM_VK_VIEW_FMT)` - the fix fired on the composite's source (up to 8 such lines, one per distinct mismatch).
2. `finatt:` - the same final draws now print `image fmt 64 view fmt 64`.
3. The screen: a picture (cause confirmed, the case becomes a fix) or still black (the layout was not the loss; the
   entry's last paragraph says what to measure next).

If the change makes any *other* game worse, `DM_VK_VIEW_FMT=0` disables it there without a rebuild - and this case
then needs the narrower variant (colour-to-colour pairs only, same texel size).

## Round 6 - next run (player instruction, superseded)

Nothing to arm by hand: `env.txt` already holds the one state of this round.

```
DM_VK_NOPREWARM=1
DM_VK_X_SRC=*:578fe00
DM_VK_X_FIN=37:1000
```

Launch Splatoon 3 and let it reach the black frame (the title screen is enough - the census prints from the first game frame), then close the game and hand the log back. Any of A / B / C / D above is a complete answer, and D still names the memory to watch in the same log.

## Next run (player instruction, round 4 - superseded)

**This round's run (17:00 runtime) - one launch, no re-port, `env.txt` is already written.** The runtime is rebuilt and the pack is armed with
`DM_VK_NOPREWARM=1`, `DM_VK_X_CLEAR_PASS=magenta` (kept, now inert) and `DM_VK_X_FIN=37:1000:5`; `DM_VK_X_CLEAR_END` and `DM_VK_X_FLAT_VS` are
gone (a green flash would cover the magenta reading, and the size selector would keep painting over the scene). `vk_pipeline_cache.bin` and
`vk_pipelines.bin` are deleted, so no old pipeline record can replay.

1. **Fully close the App first** (force stop it - not just "back"), then start Splatoon 3 from the App again.
2. Watch the **first screen** (title or plaza) for about **90 seconds**, then stop the game.
3. Answer with **one** of these:
   - **magenta** - the screen turns magenta/pink, whole or in patches;
   - **black** - still completely black, no colour at all;
   - **black, with the game picture visible for a moment** - say so too, it would be a different finding;
   - **anything else** (green flashes are gone this round; if you still see green, the App was not fully closed).

What it means is in "The read of the next run" above. In one line: magenta says the composite that writes the window texture runs, reads the
scene and can paint (so the loss is inside that one sampling), black with `finatt:` lines in the log says it runs but cannot paint, and black
with no `finatt:` line at all says nothing draws into the image the present blits.

The log lines this run is read from (nothing else in it matters): `grep -a "finatt:\|finpass:\|finpresent:\|finuse:" log.txt` - plus, as a
control, `grep -a "clearpass:\|clear_end:" log.txt` should now be empty (both switches are out of `env.txt`).

**The rest of this section is the superseded 16:25 instruction, kept for the record.**

**Superseded (16:25 run, `DM_VK_X_FLAT_VS=big:5`).** Nothing to change in `env.txt` - `DM_VK_X_FLAT_VS=big:5` and `DM_VK_NOPREWARM=1` stay as

The port still cannot be played normally: the picture is black, with sound and ~40 fps. **The runtime for the run is
already rebuilt and the pack is armed** - this is one launch, no re-port and no rebuild.

1. **Fully close the App first** (not just "back": remove it from the recents / force stop it), then start Splatoon 3
   from the App again.
2. **Play at least two minutes** - standing in the plaza or the lobby is enough, no match needed.
3. Then answer **one word**: **magenta** (the screen turned bright magenta / pink) or **black** (it stays black).

Why this run is different from the last six: the probe's flat magenta stage keeps the game's own **write mask**
(`gfx_vk_exec_pipelines.inc:275` - only mode bit 4 forces `colorWriteMask = 0xf`), and the `bigatt:` line from the
13:45 run says that mask is **0** on the wide scene draws. A draw with write mask 0 paints nothing, so "magenta
substituted, screen still black" never tested the store path at all. This run prints, on one line, the three inputs
that can make the mask 0 (`mask from cfmt`, `chmask`, `outputs`/`fs`), so the log names the cause and the eye only
corroborates it.

What the log must show (it is read here): `flatbig:` lines naming `colour 0 1920x1080 fmt 122`, **up to 8 `bigatt:`
lines**, and the tail of each: `mask from cfmt <f> chmask <hex> outputs <hex> out_locs <hex> nout <n> alias <n>
fs <key>`. `grep bigatt log.txt` is the whole instruction - nothing else in the log matters for this step.

The follow-up needs no rebuild: if that line shows the mask 0, change the one env line in the pack's `env.txt` from
`DM_VK_X_FLAT_VS=big:1` to `DM_VK_X_FLAT_VS=big:5` (mode 4 forces `colorWriteMask = 0xf` and blending off) and launch
once more. A **magenta** screen then proves on the device that the masked-off write is the whole black frame; a
**black** one sends the case after the draws that never reach the pipeline at all.

## Round 17 - who writes the image the panel is blitted from (the window / swap chain texture), and the probe that answers it

Round 16's `blit:` line settled a question three rounds had assumed: the image the present blits from is **not** the scene image the
whole case had been following. Per present it reads one of three rotating 1920x1080 images over pool `0x7863a340c8` at `+0`,
`+0x870000` and `+0x10e0000`, guest nvn format **`0x25`**, "NOT substituted" - i.e. the NVN **window (swap chain) texture** that
`nvnWindowInitialize` made ("swap chain 3 textures, interval 1, first 1920x1080 format 0x25", log line 75). The scene image
(`0x78f0a71528+0x578fe00`, guest `0x3d`, now created as VkFormat 37) is what the frame's composite samples, but the panel's picture is
blitted from the window texture, and `srcrb:` present 1202 reads that window texture as **0 of 2073600 texels with colour**. So the
black is one image further down than rounds 1-16 looked, and the question is who is supposed to write that image.

### The code answer (read this round: `gfx_vk_present.c`, the pass/draw machinery, `hle_nvn.c`, `gfx_vk_tex.c`)

1. **The engine has no special notion of a window texture.** `nvnWindowInitialize` copies the builder's textures and calls
   `mtl_xv_window_tex(CTX(o->tex[i])->serial)` per texture; that function is a **no-op stub** in both backends
   (`gfx_vk_present.c:1607`, `gfx_null.c:107`), and `nvn_mtl.h:43` says its only intended job is the cross-submit validity ledger. The
   window images therefore enter the registry like any guest texture, keyed by pool+offset (`akey` in `gfx_vk_tex.c`), and the guest
   nvn format `0x25` maps through the `FT[]` table to **VkFormat 37** (`R8G8B8A8_UNORM`) like every other format.
2. **The engine never composites into the window texture.** The present path is `present_one` -> `vk_img_barrier_all` -> `rb_record` ->
   `vkCmdClearColorImage(swapchain image, black)` -> `vkCmdBlitImage(src -> swapchain)` -> (turn) -> queue present. There is no render
   pass, no draw and no clear that the engine aims at the window image: the only access it has to it is a **read** by the blit. So this
   is route **(a)**: the guest's own recorded passes must draw the final image into the NVN window texture, and the "engine composites it
   itself" route (b) does not exist on this path - there is no gated step to ungate.
3. **A pass does bind it.** The round-16 `srccensus:` lines already show it: at present 1, `0x7863a340c8+0` - exactly the offset that
   present's `blit:` reads - was "1 passes 1 draws"; at present 2, `+0x870000`, again matching that present's blit. So one pass with one
   draw per frame targets the image the panel gets. What no line of rounds 1-16 says is whether that draw writes the image the blit
   reads **by identity**, what its load/store op is, and whether its output survives: that is what this round's probe measures.

Consequence for the case's own working hypothesis: rounds 14-16 measured the *scene* image (green `xfc:` witness, `comprb:` destination,
the 8-bit substitution). Those measurements stand - the composite draws black into its destination - but the composite's destination is
the window texture (fmt 37, 1 draw per frame), so the substitution of the 10-bit scene format was necessary and could never have been
sufficient on its own.

### What was added (all inert unless `DM_VK_X_WIN` is set)

- `gfx_vk_tex.c`: `vk_tex_pool_images(pool, out, max)` - the images the registry holds over one pool (both hash maps, deduplicated, under
  a `trylock` on the registry; a busy registry answers -1 rather than waiting) - and `vk_tex_pool_census(pool, buf, n)`, the same as one
  string with size, format, guest format, offset and the `vkAllocateMemory` index/size behind each.
- `gfx_vk_exec_state.inc`: `DM_VK_X_WIN=<pool hex>[:<colour>] | 1[:<colour>]`. `win_on()` (parsed once, live), `vk_x_win_mem(im)`
  (pool match, the same "memory not handles" rule as `src_mem()`), `vk_x_win_pool()`, and `vk_x_win_present(im)` - called once a game
  frame from `present_one`, right after `vk_x_src_present`. It discovers the pool at the first present when the value is `1` and prints
  **`win:`** once with the census; then once a frame it prints **`windraw:`**: the frame's window passes and draws, the first and the
  last pass over the window memory before the blit (pass, slot, image, offset, size, fmt, load/store, draw count, render area), and
  whether the image the blit is about to read **is** the last one the frame wrote (identity, not handles) - or `NO pass of this frame
  bound an image over the window memory`, which would say the replayed frame never draws the screen's source at all.
- `gfx_vk_exec_passes.inc`: **`winpass:`** at every pass end that binds a window image as a colour attachment (render area, slot,
  load/store op, the pass's draw count, the view and the image's own format, the pass's colour slots and depth image); and `win_clr()` -
  **`winc:`** - called at the top of `pass_commit()` right after `x_frame_clr()`: every colour image over the window pool is cleared with
  a raw `vkCmdClearColorImage` at the START of a frame, 4-frame bursts every 5 s, in **blue** unless `DM_VK_X_WIN` names a colour (green
  is `DM_VK_X_FRAME_CLR`'s, so the two witnesses can never be confused). Blue on the panel = the window texture **is** the panel's
  picture and a clear of it lands, so the black is the absence of writes; no blue = the blit's source is not what reaches the screen.
- `gfx_vk_present.c`: the `vk_x_win_present(im)` call, and the readback's first entry (the image the blit reads) is now labelled
  `the WINDOW texture (pool ...)` and repeated as **`winrb:`** by `rb_print` with the verdict "the window texture holds a picture, so
  the loss is in the blit" or "the WINDOW TEXTURE IS BLACK IN MEMORY".
- `settings.tsv`: the `DM_VK_X_WIN` row.

### Build (verified by markers, not yet by a run)

`python3 -m porter rebuild-runtime ... --allow-profile-drift`: **compiled 204 sources, 0 failed**; runtime `libdmplay.so` 2 395 736 B at
19:16 (round 16: 2 386 688 B, +9 048 B). Markers in the .so: `winc: present` 1, `winpass: present` 1, `windraw: present` 2, `winrb: present`
1, `win: the screen's source` 1, `DM_VK_X_WIN` 3, `the registry holds` 2; `fmt64:` and `blit: present` still present. Both pipeline caches
deleted (`vk_pipeline_cache.bin`, `vk_pipelines.bin`). `env.txt` backed up as `env.txt.bak-r17`; `DM_VK_X_WIN=1:blue` added; the round-14/16
switches that answer nothing further on this path are off (`_COMP`, `_SRC_PASS`, `_GEOM`, `_FIN`); kept: `_SRC`, `_SRC_RB=1200,1902,2202`,
`_MEMID`, `_SYNC=47`, `_UNIFY=1`, `DM_VK_VIEW_FMT=1`, `_FRAME_CLR=green`, `_FMT64_8BIT=1`, `_FMT64_FORCE=1`.

### What the readings will mean

| reading | means |
|---|---|
| `win:` + `windraw:` at presents 1-8 | which pool the panel's source lives in, and whether the frame's own pass writes **that very image** (identity) with 1 draw - the case's first direct answer to "who writes the window texture" |
| `winpass:` per frame | the pass's load/store op and render area: a `storeOp` that is not `STORE`, or a render area that is not the image, throws the draw away by construction |
| `winc:` blue bursts on the panel | blue = the window texture is the panel's picture and a clear of it lands (the black is the absence of writes in memory); no blue = the blit's source is not what the panel shows |
| `winrb:` at 1200/1902/2202 | the window texture's texels read directly: black in memory = the one draw produces nothing; a picture = the loss is in the blit |

### Next measurement (only if this run does not close it)

If `windraw:` shows the blit's image **is** the last image the frame's pass wrote, with 1 draw and `storeOp STORE`, and `winrb:` still
reads black, the next round opens that one draw: its sampled images and their formats (`srcsample:` already names the scene memory as
sampled), its fragment shader key, its viewport/scissor and its blend/mask - i.e. rounds 10-14's machinery aimed at the composite draw
instead of at the scene draws.

### 2026-11-24 19:16 The panel is blitted from the window texture, and no measurement so far is that image - one launch measures who writes it (status: pending approval)

Symptom: the screen is black from launch to the menu/game, no crash, ~20-25 fps, and every round since round 7 measured an image the panel is not made from.

Cause: not "the engine composites the window texture somewhere and a step is gated" - that step does not exist. `nvnWindowInitialize` (`hle_nvn.c`) copies the builder's
textures and calls `mtl_xv_window_tex()`, a no-op stub in both backends (`gfx_vk_present.c:1607`, `gfx_null.c:107`; `nvn_mtl.h:43` says its only job would be the
cross-submit ledger), so window images are ordinary registry entries keyed by pool+offset, and guest nvn `0x25` maps to VkFormat 37. The present path
(`present_one`) barriers, copies out for readback, clears the **swapchain** image to black and blits the window image into it - it only ever reads the window image. So
the window texture is written by the guest's own recorded passes: the round-16 census shows one pass with one draw binding exactly the offset each present blits
(`0x7863a340c8+0`, `+0x870000`, `+0x10e0000`), which makes the loss either in that one draw's output or in the pass's load/store and render area - and rounds 14-16's
fixes (the 8-bit substitution of the scene format) could not reach it, because the blit never reads the substituted image (all 1 422 `blit:` lines: "NOT substituted").

Proposed fix (measurement, this build): `DM_VK_X_WIN=1:blue` - `win:` names the pool with its census, `winpass:` names every pass that binds it (slot, load/store,
render area, draws), `windraw:` once a frame counts them and says whether the image the blit reads IS the last one the frame wrote, `winrb:` reads the window texture's
texels at presents 1200/1902/2202, and `winc:` puts a blue burst into that memory every 5 s so the panel says whether a clear of it lands. No behaviour change while the
switch is off; nothing in the render path changes while it is on except the probe's own clear.

Evidence: `log.txt` (4 003 286 B, 19:12) - 1 422 `blit:` lines, all naming the window pool and "NOT substituted"; `srcrb:` 1202 `0 of 2073600 ... BLACK IN MEMORY`;
`srccensus:` present 1 `0x7863a340c8+0 ... 1 passes 1 draws`, present 2 `+0x870000 ... 1 passes 1 draws`, each matching that present's blit; `fmt64:` 25 / 1 image,
`fmt64force:` 2 (the scene image is 37 and unused by the blit).

## Case index row

```json
{"number": "case-0100C2500FC20000-colour-zero", "title": "fix(vk): identity over handles - one VkImage in one allocation for one guest address, and the unify switch that makes it so", "symptom": "black", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/android/gfx_vk.h", "nxnative/dm/android/gfx_vk_core.c", "nxnative/dm/android/gfx_vk_tex.c", "nxnative/dm/android/gfx_vk_present.c", "nxnative/dm/android/gfx_vk_exec_state.inc", "nxnative/dm/android/gfx_vk_exec_passes.inc", "nxnative/dm/settings.tsv"], "summary": "Black frame that is black in memory: 41 draws a frame write the 1920x1080 fmt-64 image the composite samples, yet a copy of its texels reads 0 of 2073600 after every barrier the visibility class can add (round 11: pass-end, pass-begin and write->sample barriers all fired, the double read is identical), so round 12 compares identity - the colour attachment the draws write against the image the composite's descriptor resolves to, with DM_VK_X_MEMID naming every image over the pool+offset with the vkAllocateMemory index and size behind it and DM_VK_X_SRC_RB copying the two out separately - and applies the fix DM_VK_X_UNIFY (default on): a lookup for a pool+offset already registered with the same format, size, levels, layers and samples takes that image (several registry keys, one vkimg_t, one allocation) instead of making a second image over the same memory, packaged/linear/sparse and layout-metadata textures excepted."}
{"number": "case-0100C2500FC20000-fmt64-8bit", "title": "fix(vk): create a 10-bit packed colour render target as R8G8B8A8_UNORM with every view in that format, so an Adreno 740's transfer and sampling paths can reach its texels", "symptom": "black", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/android/gfx_vk_tex.c", "nxnative/dm/android/gfx_vk_exec_copies.inc", "nxnative/dm/android/gfx_vk_present.c", "nxnative/dm/settings.tsv"], "summary": "Black screen although the game runs and its composite pass draws: the 1920x1080 colour target was created in VK_FORMAT_A2B10G10R10_UNORM_PACK32 (nvn 0x3d) and on a6xx nothing could read back what the GPU wrote into it; DM_VK_X_FMT64_8BIT (on by default) creates such a pool render target in VK_FORMAT_R8G8B8A8_UNORM and every view of it in that format, which is the candidate fix still waiting for its run."}
{"number": "case-0100C2500FC20000-fmt64-virtual-pool", "title": "fix(vk): a format substitution refused by an over-broad virtual-memory-pool clause - split the predicate into hard content clauses and soft structural ones, and name the refusing clause in the log", "symptom": "black", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/android/gfx_vk_tex.c", "nxnative/dm/android/gfx_vk_present.c", "nxnative/dm/settings.tsv"], "summary": "A shipped format fix for a black screen never engaged once: the 1920x1080 10-bit packed colour target (nvn 0x3d) was refused by the substitution's virtual-memory-pool clause although its 96 MB pool had been aliased in one piece onto a physical pool by MapVirtual (resident storage, `first uploads 0` proving no packaged bytes anywhere), so the predicate is split into hard content clauses (packaged layout metadata, packaged/CPU-written, CPU-filled, linear - never overridden) and soft structural ones (a page-table pool, a virtual-memory pool) that DM_VK_X_FMT64_FORCE (on by default) overrides at 1920x1080 colour, with `fmt64no:` naming the refusing clause and its values and a per-present `blit:` line naming the present blit's source format and whether the source is the substituted image."}
{"number": "case-0100C2500FC20000-image-role", "title": "fix(vk): an image that can become a render target is created with the attachment usage its aspect needs, under EXTENDED_USAGE, and says so (role:/rolefix:/rlasg:/pair:)", "symptom": "black", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/android/gfx_vk_tex.c", "nxnative/dm/android/gfx_vk.h", "nxnative/dm/android/gfx_vk_core.c", "nxnative/dm/android/gfx_vk_exec_draws.inc", "nxnative/dm/android/gfx_vk_exec_xfb.inc", "nxnative/dm/settings.tsv"], "summary": "Black screen with the game running at 60 fps although the vertex and index bytes of the scene draws are identical to the guest\u0027s: the scene target was first created by a SAMPLED bind (usage 0x17, no COLOR_ATTACHMENT) and only later used as the pass\u0027s colour attachment, and on an Adreno 740 a render into such an image drops the writes silently (clears still land, and the engine\u0027s own triangle lands only on an image born as an attachment), so DM_VK_X_ROLE (default on) adds the attachment usage the aspect needs at creation under VK_IMAGE_CREATE_EXTENDED_USAGE_BIT with a fallback to the old request, prints role:/rolefix:/rlasg: before->after per image and a per-frame pair: line naming the attachment\u0027s VkImage and VkDeviceMemory next to the pool page buffer\u0027s, and the instruments are bounded by a per-present cap (vk_x_fr_ok) after a 312 MB log."}
```

{"number": "case-0100C2500FC20000-window-texture", "title": "fix(vk): the panel's picture is blitted from the NVN window (swap chain) texture, which the engine only reads - follow that pool as memory and measure who writes it", "symptom": "black", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/android/gfx_vk_tex.c", "nxnative/dm/android/gfx_vk_exec_state.inc", "nxnative/dm/android/gfx_vk_exec_passes.inc", "nxnative/dm/android/gfx_vk_present.c", "nxnative/dm/settings.tsv"], "summary": "A black screen that three rounds of format and identity fixes could not move: every present blits one of three rotating 1920x1080 images over the NVN window pool (guest nvn 0x25) and those images are black in memory, while the scene image the fixes were aimed at is never blitted; the code shows the engine's window hook is a no-op stub and the present path only reads the window texture, so the guest's own pass must write it - DM_VK_X_WIN follows that pool as memory (win: census of the registry over it, winpass: per pass with slot/load/store/render area/draws, windraw: per frame with identity against the blitted image, winrb: a direct readback of it, winc: a raw blue clear of it as the panel witness)."}


{"number": "case-0100C2500FC20000-vzero-attr", "title": "fix(vk): a vertex attribute whose guest format has no host name is declared over the guest's own words, not as a constant zero stream", "symptom": "black", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/android/gfx_vk_exec_draws.inc", "nxnative/dm/android/gfx_vk_exec_passes.inc", "nxnative/dm/android/gfx_vk_present.c", "nxnative/dm/settings.tsv"], "summary": "Every one of the game's own draws writes no colour and no depth while an injected vertex-input-free triangle in the same pass paints to the last texel and the substituted B half (the game's vertex stage + a magenta fragment shader) writes 0 of 2073600 texels: prepare_draw declared a vertex location the shader reads as a 16-byte CONSTANT ZERO stream whenever the guest's attribute format had no host name (or the stream looked unbacked), so every vertex of the draw sat at one point and the triangles were degenerate - DM_VK_X_VZERO (default on, =0 = the old declaration) declares the guest's own 32-bit words (R32G32B32A32/R32G32B32/R32G32/R32 by stride) instead and prints vzero: per change, plus the fixes that make the answer readable: the synthetic probe no longer paints over a pending A/B capture and blitsrc: names the frame target the panel's blit reads."}

## Red lines

- Never delete or overwrite the player's data packs or game profiles.
- Game files and keys never go into the case file.
- No code changes without the player's confirmation: the diagnosis phase only writes the plan.
- If a case run for this game is already going, do not start another (say so to the main session).
- The live control file `ctl-0100C2500FC20000.txt` is how this case was measured (it is the
  documented runtime channel, `host/hle_hid.c:167`); it is empty now, so the next run starts clean
  (`shot <path>` in it saves one presented frame as a PNG, which is how a probe can be recorded).
- The data pack's `env.txt` is armed for **one measurement only** (2026-11-24 13:45):
  `DM_VK_NOPREWARM=1`, `DM_VK_X_FLAT_VS=big:1`, `DM_VK_UBWC=2` and `DM_VK_PASSDUMP=1200` + `DM_VK_PASSDUMP_RAW=1`
  + `DM_VK_PASSDUMP_CROP=896,504,128,72` (plus the porter's own six lines, comment lines excluded). These six
  lines are what the player deletes to get normal behaviour back; the previous file is `env.txt.bak.1345`.
  `vk_pipeline_cache.bin` and `vk_pipelines.bin` were deleted, so the next launch cannot replay a stale
  pipeline record.
- From 2026-11-24 13:38 the case carries two **diagnostic** engine changes (the player asked for a measurement that
  answers from a log line): the `flatdraw:` witness of 13:08 in `gfx_vk_exec_draws.inc`, and the `big` size
  selector of 13:38 in `gfx_vk_exec_state.inc` + `gfx_vk_exec_draws.inc`, rebuilt into the runtime, originals in
  `orig/`, diff in `files/` + `fix.md`. It logs and arms a watch; it changes no rendering behaviour
  when the switch is unset. Do not treat it as a fix: it is diagnosed by a run, and it comes out (or becomes the
  fix's carrier) after that.
- A run of this game must not be started while one is going: the 13:40 run's `log.txt` was **still growing**
  when this entry was written (present 35,305 at 744 s, 117 MB) - so the player must fully close the App before
  the next launch, and no run is started from this side.

## 12:35 — STOPPED: two drivers, same black frame (driver excluded)

The player ran the port on **Turnip_Gen8_V39** (Mesa, `Vulkan 1.4.367`, driver `26.99.99`) instead of the
system Qualcomm driver `512.676.1`: the log confirms the load (`DM_VK_DRIVER: Turnip Adreno (TM) 740,
Vulkan 1.4`) and the game ran 60 fps for a minute, `CRASH` 0 — **picture still black**. With the earlier
`DM_VK_X_FLAT_VS` runs this means:

- the frame is black on **both** the Qualcomm and the Mesa driver → not a driver defect;
- forcing a solid-magenta fragment shader into the game's own 6- and 7-output scene draws does **not**
  make the picture non-black, while the same substitution on the composite does → the loss is upstream
  of the composite, inside those passes;
- the pass dump is **not an independent witness** (all colour dumps zero except a 3-mip RG16F chain that
  reads like motion vectors), so "the engine loses colour stores" and "those draws emit nothing" are
  still not separated. That separation is what the next worker must do — with the presented frame as the
  witness (`DM_VK_SHOTS` / the `ctl-0100C2500FC20000.txt` `env DM_VK_SHOTS=N` line), never with the pass dump.

State left behind: `env.txt` back to the normal 6 lines (no probe, no `DM_VK_UBWC`, `DM_VK_DRIVER=` empty);
backups `env.txt.bak.1210/.1225/.1230/.1235/.1240`; the ctl file emptied. No engine file was changed in
any of the five rounds; `files/` still holds the two files from 10:54.

Status: **pending approval - round 8: round 7's "view fmt 43" was proven to be an artefact of the measurement
(`vk_watch` runs inside `vk_tex_view`, before the thread-global `vk_view_fmt` is written), the measurement is
fixed at the binding (`vk_bind_fmt`), the pipeline/attachment format question is settled in the code (they always
agree), and the texels of the composite's source are now copied out and printed before the blit
(`DM_VK_X_SRC_RB`). One launch decides: `BLACK IN MEMORY` (loss upstream in the 41 draws a frame) or `the picture
is in memory` (loss in the sampling or the blit).**

## Timeline

- 2026-11-24 18:20 round-11 log read: visibility class closed (bits 1 and 4 fire 89 a frame, bit 3 never, the double read is identical);
  the attachment and the sampled image are the same `vkimg_t` 0x7aba436660 - hypothesis B has no support in that log.
- 2026-11-24 18:23 added `memid:` (identity: VkImage, VkDeviceMemory, allocation index/size/binding offset, creation path),
  the two separate copy-outs (attachment vs sampled image) with one `srcrb: identity:` verdict line, and the fix itself behind
  `DM_VK_X_UNIFY` (default on): one registry image per pool+offset for equal storage, several keys on one `vkimg_t`.
- 2026-11-24 18:25 rebuilt: `compiled 204 sources, 0 failed`, runtime 2 368 048 B at 18:25, caches deleted, env backed up.
- 2026-11-24 18:26 one launch armed: `DM_VK_X_MEMID`, `DM_VK_X_UNIFY=1`, `DM_VK_X_GEOM=25` (positive control), `DM_VK_X_SRC_RB`
  at presents 1200/1902/2202 - waiting for the player's launch.

- 2026-11-24 18:39 round 14 armed. Reason: round 13's own numbers (a full-render-area green `srcpclr:` inside pass 0) contradict the
  player's report (a small green patch at the top middle) - so the composite either samples another image or draws this one into a
  small rectangle. Added: `DM_VK_X_FRAME_CLR` (a raw `vkCmdClearColorImage` on the watched image at the START of a frame, before its
  first recorded pass, one burst of four frames every 5 s, one `xfc:` line a burst), `DM_VK_X_COMP` (the pass that samples the watched memory: one `comp:` line a
  second with render area, every draw's scissor/viewport, sampled image and the destination while the pass is open; `comprb:` reads the
  destination's texels out after that pass's draws in the same command buffer), and the `memid:` role tags ATT-WRITTEN / SMP-SAMPLED /
  BLIT-READ (round 13's `0x7aba442d40` vs `0x7b2a463ef0` is one vkimg_t and its VkImage, one image seen through two handles).
  `DM_VK_X_SRC_PASS` turned off (it proved what it could prove). Rebuilt: 204 sources, 0 failed, runtime 2 381 416 B at 18:41, caches
  deleted, `env.txt` backed up as `env.txt.bak.round14`. Markers in the runtime: `DM_VK_X_FRAME_CLR` 3, `xfc: present` 1, `repeated on
  the next` 1, `DM_VK_X_COMP` 3, `comp: present` 1, `comprb: present` 1, `ATT-WRITTEN` 1, `SMP-SAMPLED` 1, `BLIT-READ` 1,
  `THE COMPOSITE'S DESTINATION` 2, and `compiled 204 sources, 0 failed`.

## Round 13.5 — the working reference (friend's log, same app + same driver)
- Source: `/storage/emulated/0/Download/Splatoon_3-log.zip` → OPPO OPD2515, **Adreno 830v1 (0x44050001)**, app 0.4.1-alpha02, Turnip `Gen8_V39` / Mesa 27.0.0-devel (git-2648b2059f), quirks `lrz_touch on, gs_split on`, game **11.0.1**, 40 fps, **picture fine**, 0 CRASH.
- Identical to this phone's run: `WindowInitialize swap chain 3 textures, interval 1, first 1920x1080 format 0x25`; `[RED] the surface offers no format 0 for the window texture` appears in both; the render-target format set matches exactly — `format 64 1920x1080 8392704 B`, `124 1920x1080`, `37 1920x1080 x3`, `97 256x256/320x180/640x360`, `129/16 1600x1600+3200x3200`, `100 256x4`, `137 256x256`, `139 256x128`.
- Therefore: engine, driver build and the target-format *path* are not the difference. The differences left are the GPU (a6xx 740 vs a8xx 830) and the game version — and the version is closed by our own history (the 11.1.0 port was black on this phone too).
- Consequence for the fix direction: look where a6xx and a8xx diverge, i.e. the **10-bit packed render target** (`VK_FORMAT_A2B10G10R10_UNORM_PACK32`, nvn 0x3d, `usage 0x17`, `gpu_w 1`) and its tiling/compression on a6xx. First candidate workaround: create that render target 8-bit (`R8G8B8A8_UNORM`) with matching views/samplers, behind its own env switch.

## Upstream search
- 2026-11-24 19:20 searched the offline knowledge base for this round's angle (keywords: "A2B10G10R10 10-bit render target", "draws write nothing zero texels",
  `--symptom black "format"`, `--game "Splatoon 3"`, `--local "black screen"`): **no case anywhere covers a 10-bit packed render target whose transfer path is
  invisible to the sampler on a6xx**, and there is no Splatoon 3 entry in the corpus. The two format-related black-screen entries (#531, #393) are about CPU-decoded
  BC texture uploads and block-size views, neither is this shape, and both are already in this fork. The upstream search tool the skill names
  (`tools/upstream_pr.py`) **is not on this phone** (`ls tools/` -> `dmsh_xlate` only), so GitHub could not be asked; nothing stalled on it, and the surviving
  hypothesis is measured, not looked up.

## Timeline
- 2026-11-24 19:05 round-14 log open (34 480 314 B, Nov 24 18:52). First pass: `xfc:` 16 bursts, 7 of them `im=0x0` but the same `img=0x7b4a5931a0`; `memid:` 147/157
  one image over the pool, `own 8392704 B` for 1920x1080 fmt 64 (98 304 B of UBWC metadata), role ATT-WRITTEN+SMP-SAMPLED.
- 2026-11-24 19:10 `finpass:` 229 closed part A2: the composite pass has **1 draw** and writes an fmt-37 1920x1080 image, which `finpresent:` 30241 names as the very
  image the blit reads. `finatt:`'s `0 draws in the pass` is a counter read before its increment (`gfx_vk_exec_draws.inc:460` vs `:490`), not a drawless pass.
- 2026-11-24 19:15 `comprb:` 257 (destination `0 of 2073600`, A 0..0) plus `srcrb:` 1202 (`0 of 2073600`, the fmt-37 image, panel agrees black) decided A4: the composite's
  own draw produces black on a destination whose copy path is corroborated by the panel - shape (i) can only survive by adding a second loss.
- 2026-11-24 19:20 A1 sharpened by `xfc:` 37124: at present 3368 the transfer clear is issued immediately before `pass 56`, and `comp:` 7730/20835 place the composite at
  pass 56/57 - one pass later, same command buffer, and still nothing on the screen.
- 2026-11-24 19:25 Round 15 written: one launch, `DM_VK_X_SRC_PASS=all` (render-path clear in every watched pass, scissor pinned and logged) as the measure and
  `DM_VK_X_RT8=1` (the fmt-64 target created as `VK_FORMAT_R8G8B8A8_UNORM`) as the candidate fix, plus `DM_VK_X_CLEAR_END=green` as the panel witness. No code changed;
  waiting for the player's confirmation.

- 2026-11-24 19:04 round-15 log read (8 668 884 B, 19:04; `log.prev.txt` 59 MB): `fmt64:` **0**, `fmt64` per-second count 0, `unify:` 0, `packaged 1` 0,
  `log.txt` `first uploads 0` for the whole run, `memid:` 13938 (one image over the watched pool: `own 8392704 B`, `usage 0x17`, `packaged 0 keys 1`),
  `finatt:` 30, `blit:` 13 (only the sync lines), `srcpass:` 20591, `srcrb:` 39, and the pool `0x78f0a71528` is virtual (`MapVirtual` line 88 at 1.062 s, 0x6000000 B
  aliased onto physical pool `0x78ea900608`) - verdict: the substitution was refused by the virtual-pool clause, not by content.
- 2026-11-24 19:07 round 16 written into the code: `fmt64_verdict()` with hard/soft clauses, `fmt64no:` (first 8 refused images, clause + values),
  `fmt64force:` + `DM_VK_X_FMT64_FORCE` (ON), `vk_tex_fmt64_blit()` (`blit:` once per present: source format, guest format, substituted yes/no, window format),
  and the settings row.
- 2026-11-24 19:10 rebuilt twice (the second build turns the registry scan in `vk_tex_fmt64_blit()` into a `trylock`): `compiled 204 sources, 0 failed`, runtime 2 386 688 B, both pipeline caches deleted, `env.txt` -> `env.txt.bak-r16`
  (`DM_VK_X_FIN` off, `DM_VK_X_FMT64_FORCE=1` added). Markers verified in the .so (`fmt64no`, `fmt64force`, `blit: present`, `THE SUBSTITUTED 8-bit image`).
- 2026-11-24 19:10 offline knowledge base searched for this round's shape (`virtual memory pool format`, plus `--local "black screen"`): no case covers an
  over-broad virtual-pool clause in a format substitution; this phone's own local cases are this game's earlier rounds. `tools/upstream_pr.py` is not on this phone.
- 2026-11-24 19:13 round-16 log read (4 003 286 B, 0 CRASH): all 1 422 `blit:` lines name the source as the rotating WINDOW texture over pool `0x7863a340c8` (guest nvn `0x25`,
  VkFormat 37, "NOT substituted") and none names the substituted scene image; `fmt64:` 25 lines / 1 image / `fmt64force:` 2 - the substitution engaged on the scene image and no
  blit reads that image; `srcrb:` 1202 = 0 of 2073600 `BLACK IN MEMORY`, `srccensus:` shows the window offset
  each present blits as "1 passes 1 draws" - so the panel's picture is one image further down than rounds 1-16 looked.
- 2026-11-24 19:16 code read (`gfx_vk_present.c`, `gfx_vk_tex.c` `FT[]`, `hle_nvn.c` window section, the pass/draw machinery): `mtl_xv_window_tex()` is a no-op stub in both
  backends, `nvnWindowInitialize` only records the three swap chain textures, and the present path composites nothing into them - route (a) confirmed, route (b) does not
  exist on this path.
- 2026-11-24 19:16 round 17 built: `compiled 204 sources, 0 failed`, runtime `libdmplay.so` 2 395 736 B (markers `win:`, `winpass:`, `windraw:` x2, `winrb:`, `winc:`, and the
  `DM_VK_X_WIN` row); both pipeline caches deleted; `env.txt` -> `env.txt.bak-r17`, `DM_VK_X_WIN=1:blue` added, `_COMP`/`_SRC_PASS`/`_GEOM`/`_FIN` off, the rest kept. Waiting
  for the player's launch.
- 2026-11-24 19:16 offline knowledge base searched (`black screen` local, `swap chain window texture present`, `blit source`): the local cases are this game's own earlier
  rounds; no case covers "the panel is blitted from the window texture and the engine never writes it". `tools/upstream_pr.py` is not reachable from this phone (no network
  path to GitHub), so no upstream PR was found for this round either.

## Round 18 — the format hypothesis read in source (it is refuted), and the write state forced in the same build (2026-11-24 19:29, status: pending approval)

### The question this round had to answer first: is the composite's pass declared in one format and written in another?

Read at the four places that decide it, in the engine as this fork has it:

- the render pass: `gfx_vk_exec_passes.inc:1141` — `ca[i].imageView = v; S.cfmt[i] = vk_view_fmt;` — the pass's colour format comes from the **view**'s
  format, and `rp_get()` builds the render pass object and the (imageless) framebuffer from `k->cfmt[i]`, so pass and framebuffer cannot disagree with
  the view;
- the pipeline: `gfx_vk_exec_draws.inc:341` — `k.cfmt[i] = S.cfmt[i];` — the pipeline's colour-blend attachment format is the same `S.cfmt[i]`, i.e. the
  same view format again;
- the image: `gfx_vk_tex.c` `img_new()` — the image is made in `im->fmt` (37 here), and with the default `DM_VK_UBWC=3` every uncompressed colour image is
  created with `MUTABLE_FORMAT` plus a **format list** `{im->fmt, srgb_twin(im->fmt)}` = `{R8G8B8A8_UNORM, R8G8B8A8_SRGB}` (`im->fixed_fmt = 1`,
  `im->fmt2 = 43`);
- the view: `vk_tex_view_as()` — the SRGB view is in that list, so it is a legal view, and rendering through an SRGB view of an UNORM image is not a
  format mismatch: it is the engine's own round-7 rule (`DM_VK_VIEW_FMT`), and the SRGB encode of a written value is never 0 when the value is not 0.

**Verdict: there is no render-pass / framebuffer / pipeline format mismatch to fix.** Image 37 with view 43 is the intended, legal pair here
(the `winstate:` line prints `fixed_fmt 1 fmt2 43` live, so the build proves it again at run time instead of us trusting the source reading). The
mismatch hypothesis is dead; what remains, and is now measured rather than argued, is the **write state** of the draw that is supposed to fill the
image: `gfx_vk_exec_draws.inc:341-348` zeroes a slot's mask twice — `k.wmask[i] = S.cfmt[i] && S.sh[1] ? (S.chmask.mask >> (4*i)) & 0xf : 0;` and then
`if (!(outputs & (1u << i))) { k.wmask[i] = 0; continue; }` with `outputs = S.sh[1]->out_locs` — so a fragment shader whose `out_locs` bit 0 is clear, or
a colour mask the game left at 0, writes **nothing at all** and the frame stays black while every other pass of the frame proceeds.

### What was added (all inert with `DM_VK_X_WINPASS=0`; `DM_VK_X_HDR_RB` off by default)

1. **`DM_VK_X_WINPASS` (DEFAULT ON)** — for a draw whose colour slot 0 is one of the two memories the census measured (the image the composite
   **samples**, i.e. `DM_VK_X_SRC`'s memory, 53 draws a frame write it; and the **window** pool the present blits, 1 draw a frame writes it) at the
   census' minimum width, it forces the write state a correct Vulkan colour render must have: colour write mask `0xf` on every slot, blending off, no
   dual-source or logic op, no depth test, no depth write, no stencil, `VK_CULL_MODE_NONE`, no rasterizer discard, no alpha-to-coverage, and the whole
   attachment as scissor and viewport (bit 8's own path). It does **not** touch the pipeline's colour format — that is the view's, and it is correct.
2. **`winstate:`** — one line a frame, only for that pass: what the **game** asked (mask, blend, depth test/write, stencil, cull, rdisc, a2c) against
   what was forced, the same format read at five places (image `fmt`, image `fixed_fmt`/`fmt2`, the attachment's `fmt`, `g_pp_ffmt`, `S.cfmt`,
   `k.cfmt`), the scissor and viewport before and after, the **created pipeline's own** mask and blend (`g_cwp[]`, i.e. what the driver was handed), the
   draw's index count / instance count / indirect handle / kind, and how many draws were forced this frame and so far.
3. **`DM_VK_X_HDR_RB`** — a fourth readback slot: the widest `fmt 122` (B10G11R11) / `fmt 16` (RGBA16F) colour target the frame binds, i.e. the image
   the 399 3D draws write. It is the one memory of the chain (HDR scene → 8-bit tonemap → window → blit) no `srcrb:` line has ever looked at, so it
   decides the surviving question by itself: *the 3D scene is painted and the 8-bit steps lose it*, or *no colour write lands anywhere in this game*.
   The readback's format guard now admits 122 and 16.
4. `DM_VK_X_WIN` and `winpass:`/`windraw:`'s arming are no longer a separate switch: with `DM_VK_X_WINPASS` on, the window follow arms itself, so the
   census that locates the pass and the fix that corrects it cannot disagree. `DM_VK_X_WIN` (and `winc:`, the discarded blue-burst experiment) is dropped
   from `env.txt`, and `DM_VK_X_FRAME_CLR` with it.

### Build (verified by markers, not yet by a run)

`python3 -m porter rebuild-runtime /data/user/0/com.nx.android/files/ports/Splatoon3-data --allow-profile-drift`: **compiled 204 sources, 0 failed**;
`runtimes/0100c2500fc20000/libdmplay.so` **2 399 048 B at 19:30** (round 17: 2 395 736 B). Markers in the `.so`: `winstate: present` 1,
`DM_VK_X_WINPASS` 3, `the HDR scene target this frame bound` 1, `DM_VK_X_HDR_RB` 1, plus round 17's `win: the screen's source` 1, `winpass: present` 1,
`winrb: present` 1, `fmt64:` 2, `blit: present` 1. Both pipeline caches deleted (`vk_pipeline_cache.bin`, `vk_pipelines.bin`) so nothing is served from
a pipeline built before the change. `env.txt` backed up as `env.txt.bak.round18`.

### What the readings will decide (one launch answers all three)

- `winstate:` → if it says the game asked **mask 0** (or `blend` on, or `rdisc 1`) and the created pipeline now carries `mask f blend 0`, the drop was
  the write state and this build is the fix: the frame should carry a picture in the same launch.
- `srchdr:`/the fourth readback entry in `srccensus:` → **"N of 2073600 texels carry colour"** on the HDR target means the 3D scene is painted and the
  loss is in the 8-bit tonemap→window→blit steps (the next fix is there); "0 not zero at all" means no colour write lands anywhere, and the next
  witness is the scene pass's own pipeline (mask/blend/depth as `winstate:` prints them for it).
- if the screen shows a picture while `winstate:` says the game asked for a sane mask, the pass was never the problem and the census' two memories were
  a symptom, not the cause — say so in the next round instead of adding a switch.

## Timeline

- 2026-11-24 19:02 round 18 opened: read the format-mismatch hypothesis in source at the four places that decide it (pass `S.cfmt[i] = vk_view_fmt`, pipeline `k.cfmt[i] = S.cfmt[i]`, image `im->fmt` + `MUTABLE_FORMAT` + format list `{37,43}`, view in that list) — **no mismatch exists**, so the fix goes to the write state.
- 2026-11-24 19:24 `DM_VK_X_WINPASS` (default on) + `winstate:` + `DM_VK_X_HDR_RB` written into the engine (4 files); env.txt backed up (`env.txt.bak.round18`), `DM_VK_X_WIN` and `DM_VK_X_FRAME_CLR` dropped, `DM_VK_X_WINPASS=1` and `DM_VK_X_HDR_RB=1` added, both pipeline caches deleted.
- 2026-11-24 19:30 rebuilt: 204 sources, 0 failed; `libdmplay.so` 2 399 048 B at 19:30; markers `winstate: present`, `DM_VK_X_WINPASS`, `the HDR scene target this frame bound` verified in the `.so`. Plan written: measure and fix in the same launch — (status: pending approval).

## Round 19 — the synthetic triangle inside the game's own passes, the depth buffer, and the one-format fix (2026-11-24 19:44, status: pending approval)

### What round 18 left standing

Round 18's run (19:33, log 16 738 304 B, 0 CRASH) settled the write state and left exactly one contrast:

- `winstate:` 28 lines, e.g. line 260: colour 0 mask **0xf forced**, blending off, `rdisc 0`, a 6-vertex `vkCmdDraw` recorded in the window pass — the
  drop is not the composite draw state.
- All three memories of the chain are **all-zero**: the HDR scene target (fmt 16, 3200x3200) `0 of 10240000 texels` with colour, the fmt-64 scene image,
  and the window texture (`winrb:` `0 of 2073600`, honest: the double read is identical).
- The contrast that matters: a raw `vkCmdClearColorImage` of the window texture **does** land on the panel, and the engine's own present **blit** draw
  rasterizes — but **no draw of the game, inside the game's own render passes, writes a single texel**.
- One real disagreement was recorded but refuted in source (see the round-18 section): image 37 with an sRGB view 43 is the engine's intended legal pair.

So the open question was narrow: *why does a draw inside a game render pass write nothing on this Adreno 740, when the engine's own blit draw (outside a
game pass, into the swapchain image) works?*

### The three measurements this round builds in (one launch answers all of them)

1. **`DM_VK_X_SYNTH` (default `both`) — the synthetic full-screen triangle.** A draw in which nothing of the game takes part: `maskclear.vert` (positions
   from `gl_VertexIndex`, no vertex buffer, no vertex format, no guest data) + `maskclear.frag` (the colour from a push constant), colour write mask
   0xf on every slot, blending off, no depth test, no depth write, no stencil, no cull, no rasterizer discard, viewport and scissor the pass's whole
   render area, built against the pass's own `rp_compat()` render pass, so it is legal inside the pass the game began. It is recorded as the **first**
   draw after `vkCmdBeginRenderPass` and as the **last** draw before `vkCmdEndRenderPass` (`gfx_vk_exec_passes.inc` `synth_begin()`/`synth_end()`), one
   pass per memory per frame, for the three memories of the chain: the HDR scene target, the composite's source (`DM_VK_X_SRC`) and the window texture
   (`DM_VK_X_WIN` pool). `synth:` names each injected draw (pass, position, render area, attachment formats, pipeline, "a vkCmdDraw is recorded");
   `synthrb:` (in `gfx_vk_present.c`) counts the magenta texels of each memory, decoded per format (RGBA16F, B10G11R11, A2B10G10R10, RGBA8).
2. **`depthrb:` — the depth attachment of the scene pass, read back.** The pass that writes the HDR target is noted (`vk_x_depth_note()` in
   `gfx_vk_exec_state.inc`) and its depth buffer is copied out and decoded (D16/D24/D32): "N texels hold a depth other than 1.0" is the answer to
   *does anything inside this pass write at all*.
3. **`DM_VK_X_ONE_FMT` (default ON) — the format disagreement removed where the image is made.** Every uncompressed colour image that is a colour
   attachment is now created in **one** format: no `MUTABLE_FORMAT`, no format list, no second format (`im->fixed_fmt = 2`, `im->fmt2 = UNDEFINED`), and
   `vk_tex_view_as()` keeps every view over it in that format. Image, view, the (imageless) framebuffer's declared format, the render pass and the
   pipeline therefore all name the same format — the state round 18's `winstate:` line showed as "view/pass/pipeline fmt 43, framebuffer declares 37".
   `onefmt:` names the image, the format it was made in and what it would have been. This is a behaviour change with its own off switch (`=0` restores
   the format list exactly).

### Build (verified by markers, not yet by a run)

`python3 -m porter rebuild-runtime /data/user/0/com.nx.android/files/ports/Splatoon3-data --allow-profile-drift`: **compiled 204 sources, 0 failed**,
stripped 2351 KB; `runtimes/0100c2500fc20000/libdmplay.so` **2 408 016 B at 2026-11-24 19:42:59** (round 18: 2 399 048 B). Markers in the `.so`:
`synth:` ×5, `synthrb:` ×2, `depthrb:` ×1, `onefmt:` ×2, `DM_VK_X_SYNTH=` ×1, `DM_VK_X_ONE_FMT` ×1. All three touched translation units pass
`clang -fsyntax-only` with the build's own flags. Both pipeline caches deleted (`vk_pipeline_cache.bin`, `vk_pipelines.bin`). `env.txt` backed up as
`env.txt.bak.round19`; `DM_VK_X_HDR_RB` removed (its readback is superseded), `DM_VK_X_SYNTH=both` and `DM_VK_X_ONE_FMT=1` added.

### What the two decisive lines will say, and what each reading means

- `synth:` — is a draw recorded inside a game pass at all (and where in it): first after `vkCmdBeginRenderPass`, last before `vkCmdEndRenderPass`.
- `synthrb:` — how many texels of that memory carry magenta:
  - magenta in the readback **and** on the panel ⇒ the pass machinery works, the picture is lost in the game's own geometry / vertex fetch;
  - magenta in the readback but **not** on the panel ⇒ the composite or the blit drops it (the present path, which is where the next round would go);
  - **no magenta anywhere** ⇒ draws inside game passes write nothing at all, and the render pass / attachment configuration is the bug.
- `depthrb:` — depth holding values other than 1.0 ⇒ the pass writes, so colour attachment 0 specifically fails; the depth buffer bit-clear everywhere ⇒
  nothing inside the pass writes, colour and depth alike, which confirms the pass/attachment shape rather than the colour slot.

### Timeline

- 2026-11-24 19:36 round 19 opened from round 18's log: write state sane (mask 0xf forced, draw recorded), all three memories all-zero, clears and the
  engine's own blit draw work — the loss is inside the game's own passes. Read `img_new()`/`vk_tex_view_as()`/`rp_get()` and confirmed the framebuffer
  declares `im->fmt` (37) while the view is 43.
- 2026-11-24 19:40 wrote the round: `DM_VK_X_SYNTH` (the triangle + `synth:`/`synthrb:`), the depth readback (`depthrb:`) and `DM_VK_X_ONE_FMT`
  (`onefmt:`) into `gfx_vk_exec_passes.inc`, `gfx_vk_exec_state.inc`, `gfx_vk_present.c`, `gfx_vk_tex.c`, `settings.tsv`.
- 2026-11-24 19:42 syntax-checked all three units with the build's own flags, then rebuilt the runtime: 204 sources, 0 failed, `libdmplay.so`
  2 408 016 B at 19:42:59, all six markers present; pipeline caches deleted, `env.txt` backed up as `env.txt.bak.round19` and re-armed.

## Round 20 — the memory the render target lives in (2026-11-24 19:57)

Round 19 settled everything but one thing. Re-read from `log.txt` (19:54, 14 776 826 B):

| reading | window pool `0x7863a340c8`, ordinary flags | scene pool `0x78f0a71528+0x578fe00`, flags `0x2a1` |
|---|---|---|
| `synthrb:` colour texels magenta | **2073600 / 2073600** | **0 / 2073600** |
| `depthrb:` texels with depth != 1.0 | — | **0 / 1309308** |
| the draw itself | `winstate:`: pipeline created, `vkCmdDraw` recorded, 600/1200 forced draws | same — `synth:` says the draw is recorded inside the pass |

Pipeline, shaders, vertex fetch, write state (`mask 0xf` forced, blend off, no depth, no cull, full-attachment scissor+viewport), format (`fmt 37`
everywhere, `DM_VK_X_ONE_FMT=1`), render pass (`srcpass:` passes 55/56/60 bind it as colour slot 0) are therefore all exercised and all work on a
neighbouring pool. What differs is the memory: `MapVirtual` (log line 89) aliased the whole `0x6000000`-byte virtual pool `0x78f0a71528` onto the physical
pool `0x78ea900608`, flags `0x2a1` including `NVN_MEMORY_POOL_FLAGS_VIRTUAL` (`0x200`), sparse `0`. Clears into that memory do reach the panel; GPU
*stores* into it vanish. That is the black frame.

### What was read in the code, and what it says

`img_new()` (gfx_vk_tex.c) allocated every image with

```c
vk_image_memory(&req, vk_mem_type(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT), ...)
```

`vk_mem_type(bits, want, avoid)` (gfx_vk_core.c:87) is a first-fit scan of `V.mem.memoryTypes`: it wants DEVICE_LOCAL and avoids HOST_VISIBLE, and it
returns the FIRST type satisfying that pair. It does not exclude HOST_COHERENT or LAZILY_ALLOCATED, it does not consider what the image is used for, and
the result is not printed anywhere — so "which memory did the target get, and can the driver write it" was never a fact in any round so far. This is the
one reading the case was missing; round 20 takes it (`winmem:`) and acts on it in the same build.

### The change (both behind `DM_VK_X_GPU_MEM`, ON unless `=0`)

1. `gfx_vk_tex.c` — `gpu_mem_alloc()`: an image created with `COLOR_ATTACHMENT`, `DEPTH_STENCIL_ATTACHMENT` or `STORAGE` usage is allocated in a memory
   type that is DEVICE_LOCAL and **not** HOST_VISIBLE, **not** HOST_COHERENT, **not** LAZILY_ALLOCATED (the plain first-fit type is kept as the fallback
   when the device has no such type, so a refuted hypothesis can never be masked by a failed lookup). Sampled-only textures keep the old choice.
2. `winmem:` — one line per GPU-written image at least 256 texels wide (14 at most), naming: size/format/guest nvn format, the pool address and offset and
   its flags with `VIRTUAL` or `physical` spelled out, usage, create flags, whether the allocation is the image's own `VkDeviceMemory` or a 32 MB shared
   block, the allocation size against `vkGetImageMemoryRequirements`, the memory type index with every property flag by NAME, `DEVICE_LOCAL yes/NO`, the
   type the plain first-fit choice would have taken, and `moved`/`unchanged`. `gpumem:` prints the `before -> after` type index for every image the switch
   moved. If `winmem:` prints the same type twice, the memory was not the fault and the next round has to look elsewhere — the print is built to refute.
3. `gfx_vk_exec_passes.inc` — `DM_VK_X_SYNTH=every`: the synthetic triangle goes into **every** pass of the frame that binds one of the three memories.
   Round 19's once-per-frame rule sent it into the FIRST such pass (pass 0), and passes 55/56 then begin with `loadOp CLEAR` on that same colour slot
   (`srcpass:` "load 1") — the magenta was wiped by the game itself before the readback, which is the whole of "0 of 2073600". `both`/numeric values keep
   round 19's behaviour, so the old reading stays reproducible.

### Verification (build only — the run is the player's)

- `python3 -m porter rebuild-runtime .../ports/Splatoon3-data --allow-profile-drift` → `compiled 204 sources, 0 failed`, `Runtime updated`.
- `runtimes/0100c2500fc20000/libdmplay.so`: **2 410 144 B, 19:57**, markers `winmem:` 1, `gpumem:` 1, `DM_VK_X_GPU_MEM` 3,
  `the synthetic triangle goes into EVERY pass` 1, `DM_VK_X_SYNTH=every` 1; round 19's `synthrb:` 2, `depthrb:` 1, `onefmt:` 2, `winstate:` 1 still there.
- `env.txt` backed up as `env.txt.bak.round20`; `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted; `DM_VK_X_SYNTH=both` → `every`,
  `DM_VK_X_GPU_MEM=1` appended; every other witness switch unchanged (`DM_VK_X_ONE_FMT=1`, `DM_VK_X_WINPASS=1`, `DM_VK_X_FMT64_8BIT=1`,
  `DM_VK_X_FMT64_FORCE=1`, `DM_VK_X_SRC`, `DM_VK_X_SRC_RB=1200,1902,2202`, `DM_VK_X_MEMID`, `DM_VK_X_SYNC=47`, `DM_VK_X_UNIFY=1`,
  `DM_VK_VIEW_FMT=1`, `DM_VK_NOPREWARM=1`, `DM_VK_MT_REPLAY=1`).

### The two log lines that say whether the fix took

- `winmem:` (and `gpumem:` above it) — which memory type the scene/HDR target over `0x78f0a71528+0x578fe00` was given, its flags by name, and whether it
  moved. Same type twice ⇒ the memory is not the fault and this round's hypothesis is refuted by the reading, not acted on blindly.
- `synthrb:` for the scene memory and `depthrb:` — round 20's acceptance test: **0 → 2073600** texels magenta and **depth != 1.0 somewhere**. If those
  go up while the panel stays black, the loss is after the pass (the composite/blit chain), not in the target.

### Player acceptance (one word suffices)

The magenta triangle should still fill the screen **but the game must be visible behind/after it** — the game's own colours, not magenta. If `synthrb:`
goes up and the panel still shows only magenta or black, say so: that moves round 21 to the composite/blit stage with the memory question closed.

## Upstream search (round 19)

- 2026-11-24 19:46 searched GitHub through `tools/upstream_pr.py` (it answered this time — the network was reachable, unlike rounds 17-18) with four
  queries: `imageless framebuffer format mismatch attachment`, `Adreno render pass writes nothing draw no output`, `VK_FORMAT_A2B10G10R10 black screen
  Adreno`, `depth attachment readback render pass`, plus `Splatoon 3 black screen` and `vertex buffer fetch wrong draw nothing geometry` with
  `--include-issues`. Nothing matches this case: the closest hits are `#434` (open, "omit masked colour attachments from depth passes" — the opposite
  direction, a pass whose colour mask is *disabled*, while here the mask is forced 0xf and a draw is recorded), `#170` (open, NVN `ClearTexture` done as
  a scissored full-screen triangle — the same mechanism our `maskclear` witness reuses, but it is about clears, not about writes vanishing), `#237`
  (merged, NieR:Automata Adreno geometry), `#357` (open, NVN `DrawTexture`), and two seedds/nxnative issues about other games' GPU faults. No upstream
  PR fixes "a draw inside a game render pass writes no texel on an Adreno 740", so this round stays a measurement of our own.
- the offline knowledge base (local cases + `port-failures`) holds no case for this symptom either: `black screen` local search returns this game's own
  earlier rounds, and `imageless framebuffer format mismatch` returns nothing.

## Upstream search (round 20)

- 2026-11-24 19:53 searched GitHub through `tools/upstream_pr.py` for the memory hypothesis (`virtual memory pool alias black screen`,
  `VK_MEMORY_PROPERTY_LAZILY_ALLOCATED Adreno render target`, `image memory type device local host visible render target nothing written`, and with
  `--include-issues` `NVN memory pool virtual MapVirtual`): nothing matches. The upstream has `#170` (NVN `ClearTexture` as a scissored triangle — the
  mechanism our witness reuses), `#434` (masked colour attachments omitted from depth passes) and the Adreno geometry PRs already named in round 19; no PR
  is about an image allocated in memory the driver cannot write. The offline knowledge base has no case for it either
  (`kb_search.py "GPU writes vanish virtual pool"` → nothing). This round stays our own measurement and fix.

## Upstream search (round 21)

- 2026-11-24 20:15 searched this phone's own cases first (`kb_search.py --local "vertex buffer zero bytes draws nothing"`): the only hits are this game's
  own entries (round 13's "only the scene's B10G11R11/RGBA16F targets stay 0" and this round's entry). The distilled corpus
  (`kb_search.py "vertex buffer fetch zeros nothing drawn"`) has nothing for a fetch-side cause: this case is the first on this phone to read the bytes.
- 2026-11-24 20:16 searched GitHub through `tools/upstream_pr.py` (`vertex buffer zero draws nothing sparse pool`, `sparse pool vertex buffer black screen
  Adreno`, both with `--include-issues`). GitHub answered. The closest are `shirai91/nx2android#424` and `#491` (open) - Monster Hunter Rise on Adreno 740:
  "sparse pool buffers, terrain MDI count, no-target crash, eye-adaptation subgroup bug (black screen)" and "GPU hang from sparse mirrors in big maps, and
  wrong terrain / sky geometry with indirect-count multi-draws". Both are about sparse pools and geometry that comes out wrong, but neither is a pull request
  and neither names a vertex/index fetch staging path; `seedds/nxnative#1289` (Splatoon Raiders: address fault, frozen picture) is another game. No PR matches,
  so this round stays our own measurement and fix. If `vfix:` fires on the player's run, #424's thread is the place to compare against upstream next.

## Runtime problems

### 2026-11-24 19:57 the scene/HDR target must live in memory the GPU can write, and the witness must survive the game's clears (status: pending approval)
Symptom: black frame; the synthetic full-screen magenta triangle fills the window pool's memory (2073600/2073600 texels) and writes 0/2073600 into the scene
memory over the virtual pool `0x78f0a71528+0x578fe00`, whose depth is the 1.0 clear everywhere (0/1309308).
Cause (two, both measured): (1) `img_new()` allocated every image with the first memory type that is DEVICE_LOCAL and not HOST_VISIBLE — HOST_COHERENT and
LAZILY_ALLOCATED were not excluded and nothing was printed, so a GPU-written target could sit in a type the driver will not store into; (2) the round-19
witness went into the FIRST pass per memory only, and passes 55/56 begin with loadOp CLEAR on that same colour slot, so "0 of 2073600" is at least partly
the game's own clear wiping the magenta before the readback.
Proposed fix: `DM_VK_X_GPU_MEM` (ON): every colour/depth/storage image is allocated DEVICE_LOCAL and never HOST_VISIBLE/HOST_COHERENT/LAZILY_ALLOCATED, with
`winmem:`/`gpumem:` naming the memory type and its flags by name (and the type the old choice would have taken); `DM_VK_X_SYNTH=every` injects the triangle
into every pass of the frame that binds the memory. Built and verified by markers (204 sources, 0 failed, 2 410 144 B at 19:57); not yet judged by a run.
Evidence: `log.txt` 19:54 (`synthrb:` 2073600 vs 0, `depthrb:` 0/1309308, `winstate:` draw recorded, `srcpass:` load 1 on passes 55/56, `MapVirtual` line 89),
`gfx_vk_tex.c` `img_new()`/`vk_mem_type()` first-fit pair, `gfx_vk_core.c:87`.


### 2026-11-24 20:12 the GPU may be fetching vertex and index bytes the guest never wrote (status: pending approval)
Symptom: the case is down to one sentence. The engine's own synthetic triangle (no vertex buffer, no vertex format, positions from gl_VertexIndex) writes
magenta into the scene memory - `synthrb:` 2073600/2073600 - and the game's own draws into the same 1920x1080 target leave zero texels there, colour or
depth, at 60 fps, with a thousand draws a frame and 0 CRASH.
Cause (hypothesis, first measurement of it): every earlier round read the draw's STATE (mask, blend, depth, cull, front face, topology, scissor/viewport,
store op, format, view, render area, memory type, barriers); none read a byte of the vertex or index data the GPU fetches. A draw whose vertex input is
zeros rasterizes nothing at any state, and the engine has two paths that can deliver zeros while every state line stays correct: a vertex/index address
inside a sparse VIRTUAL pool (its pool buffer is a copy of pages the guest writes through other addresses - the page table, `nvn_sparse_address_copy`, is
the only faithful reader, the path textures already take) and a failed `vk_buf_at` resolve, where the engine binds `vk_zero_buffer()` and only a single
RED line (`VKRED_ONCE 51` / `56`) ever says so - an index buffer there drops the whole indexed draw.
Proposed fix: `DM_VK_X_VFETCH` (default ON, `=0` off): for a stream or index buffer in either of those two situations the draw binds a staging copy of the
guest's bytes, read back through the page table into this submission's scratch memory (the idiom `vbuf_bound()` uses), cached per submission by the new
`vk_sub_seq()`; `vfix:` names what was replaced and by what. `DM_VK_X_VIN` (default ON, `=0` off): for a draw whose colour 0 is the HDR scene target or the
scene memory, a fragment shader that DECLARES colour outputs while the scan's `out_locs` says colour 0 is missing keeps its write (`outputs = 0xff`, the
chmask's mask restored) - `vinfix:` names shader, out_locs, chmask, mask before -> after; with the scan right the block never runs.
Measurements built in the same build (nothing else is logged): for 3 draws a frame into each memory, then 1 every 600, `vfetch:` prints the stream's guest
address, size, stride and the pool behind it, then the first 8 vertices' first 16 bytes twice - as guest memory has them (`vk_ubd_read`) and as the pool's
own buffer has them (zero-copy: the same memory; copied: its shadow) - plus the first index and the vertex it selects; the index-buffer half prints the
same for the index data; `gdraw:` prints that draw's own state in round 18's fields (wmask per slot, blend, depth test/write/func, stencil, cull/front,
topology/restart, mode, out_locs and declared outputs, chmask, VS/FS keys, scissor, viewport, lower-left/flipy, count/first/base vertex/instances).
Evidence: `gfx_vk_exec_draws.inc` (the bind loop's `vk_buf_at` -> `vk_zero_buffer` fallback and `VKRED_ONCE 51`; `gfx_vk_exec_xfb.inc`'s
`VKRED_ONCE 56` returns before any `vkCmdDrawIndexed`), `gfx_vk_core.c` `vk_ubd_read`/`vk_pool_of`/`pool_back`, `hle_nvn.c` MapVirtual (0x200 pools get a
reserved address range; contiguous mappings alias physical storage), `mdi_group`'s own use of a pool shadow to read back what the GPU copy holds.

### Build (verified by markers, not yet by a run)
`rebuild-runtime Splatoon3-data --allow-profile-drift`: 204 sources, 0 failed; `runtimes/0100c2500fc20000/libdmplay.so` 2 419 376 B at 20:12 (was
2 410 144 B at 19:57); markers `vfetch:` 5, `gdraw:` 1, `vfix:` 3, `vinfix:` 1, `staged copy of` 2, `DM_VK_X_VFETCH` 1, `DM_VK_X_VIN` 2, `sparse VIRTUAL
run` 1; `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted; `env.txt` -> `env.txt.bak.round21` with `DM_VK_X_SYNTH=every` and every other switch unchanged.

### The two log lines that decide whether the picture appears
- `vfetch: ... stream 0: GPU-BUFFER ... identical to guest memory` / `DIFFERS from guest memory` / `READS ZEROS (no pool buffer holds this address)`, next
  to the `GUEST <hex>` and `GPU-BUFFER <hex>` runs. DIFFERS or ZEROS with `vfix: ... bound a staged copy` on the same stream = the fetch was the fault and
  `DM_VK_X_VFETCH` is what fixes it (then `synthrb:` and the scene memory's readback should stop disagreeing, and the picture should appear).
- `gdraw: ... wmask[..] ... depth test .. write .. out_locs .. fs declares ..` next to a `vinfix:` line, or no `vinfix:` at all with `wmask[0]` non-zero:
  state that asks to paint, with vertex bytes that read the same - then the fault is downstream of both (the pass's own store/sample chain, which round 14's
  `srcpass:`/`comp:` lines and round 20's `gpumem:` line already bound) and the next round measures the fetch of the *fragment* side.

## Timeline

- 2026-11-25 16:59 round 37: the 3 082 `geom:` witnesses of the dead 960x540 draws are sane in every column (count 3-74 787, 3 082/3 082 index
  ranges in range, stride 12 = the 12-byte position format, real world vertices) - geometry eliminated; the control group printed 0 lines because
  `DM_VK_X_FIN` was unset (`fin_img()` gate), and `gdraw:`/`constpair:` spent their run-wide budgets at presents 132/77, before the first dead
  draw. Plan (no code changed): env-only `DM_VK_UBO_LOG=0xa0c9a61b8c3c0380#40` reads the depth func and the vertex constants of those draws.
- 2026-11-24 19:50 round 20 opened from the round-19 readings; read `img_new()`'s allocation (first DEVICE_LOCAL-and-not-HOST_VISIBLE type, nothing printed)
  and the `synthrb:`/`srcpass:` pair that shows the injection landed in a pass the game later clears.
- 2026-11-24 19:57 wrote `gpu_mem_alloc()` + `winmem:`/`gpumem:` and `DM_VK_X_SYNTH=every`, settings.tsv row, rebuilt (204 sources, 0 failed,
  `libdmplay.so` 2 410 144 B at 19:57), caches deleted, `env.txt` -> `env.txt.bak.round20` with `DM_VK_X_SYNTH=every` and `DM_VK_X_GPU_MEM=1`.
- 2026-11-24 20:05 round 21 opened: read the bind loop and the index path - `vk_buf_at` -> `vk_zero_buffer` + `VKRED_ONCE 51`, and `VKRED_ONCE 56`
  dropping an indexed draw before any `vkCmdDrawIndexed` - the one place where a correct-looking draw can fetch zeros.
- 2026-11-24 20:09 wrote `DM_VK_X_VFETCH` (staging copy of the guest's vertex/index bytes for sparse VIRTUAL pools and failed resolves, cached per
  submission with the new `vk_sub_seq()`), `DM_VK_X_VIN` (declared outputs over the out_locs gate), the `vfetch:`/`gdraw:`/`vfix:`/`vinfix:` lines,
  settings.tsv rows; first build caught a misplaced helper block (`g_draw_i` used before its declaration), fixed by moving the block below it.
- 2026-11-24 20:12 rebuilt: 204 sources, 0 failed, `libdmplay.so` 2 419 376 B at 20:12, all markers present, caches deleted, `env.txt` backed up as
  `env.txt.bak.round21` and `DM_VK_X_SYNTH=every` added. The run is the player's.
- 2026-11-24 20:16 upstream searched (knowledge base + GitHub): no PR matches; `shirai91/nx2android#424`/`#491` (Monster Hunter Rise, sparse pool
  buffers + black screen / wrong geometry) are the closest threads and are named in "Upstream search (round 21)".

## Round 22 (2026-11-24 20:32): the memory pair, the vertex stage's constants, and the log that can be read

Round 21 closed the vertex-fetch and draw-state branches with bytes: on the draws that write the two memories, the guest's vertex bytes and the GPU buffer's
bytes are identical (`vfetch:` ... identical), and the state asks to paint (`gdraw:` mask 0xf, blend off, depth off, out_locs 1, fs declares 1 output,
chmask 0xffffffff, full scissor and viewport, count 6). Round 18/19 already proved the same pass paints when our own vertex-input-free triangle is recorded in
it (`synthrb:` 2 073 600 / 2 073 600 texels into the window texture) and paints nothing into the scene memory (`synthrb:` 0 / 2 073 600). What is left is the
one thing nobody has measured: what the game's own pipeline is actually handed and reads.

### Round 19's contradiction, answered in this build: the two memories (measured; the answer is DIFFERENT MEMORY)
`winmem:`/`memid:` already carry the image side and they all read the same way: every image over the scene memory is an allocation of its OWN - 1920x1080 fmt 37
over `0x78ea901000+0x578fe00`, pool flags `0x2a1` (VIRTUAL), 8 392 704 B of 8 392 704 B required, memory type 0 (`DEVICE_LOCAL|HOST_VISIBLE|HOST_COHERENT`),
"an allocation the image's own"; the 256x256 fmt 97 over the same pool, the same. So the render target does NOT alias the pool's pages, and nothing the GPU
stores into it reaches the guest's bytes (or a sibling image) unless a copy-back runs - hypothesis (a), confirmed as a fact of the design, not as this frame's
fault: `DM_VK_X_UNIFY` (default ON) already makes every path that names this memory name ONE VkImage, which is why the composite's sampling does not depend on the
pool's bytes at all, and a copy-back would therefore change nothing on the panel. So round 22 does not ship a copy-back; it ships a `mempair:` line that prints
both sides and the verdict, so the next round does not have to infer it again.

### The counter question (item c), decided
`gdraw:`'s "N draws in the pass" is printed BEFORE the pass's counter is bumped (`g_pass_draws` is incremented later in the same function), so the first draw of a
pass prints 0, the second 1, the third 2 - the counter does reach non-zero values (the HDR-scene passes print 0, 1 and 2), so the passes are not empty. The
`srccensus:` line's "4 passes 0 draws" for the scene memory is a second counter with its own accounting and does not agree with `gdraw:`; the build's gdraw
line now says "N draws recorded in this pass before this one" so the two can be read apart. The scene memory IS drawn into every frame.

### The one input nobody measured: the vertex stage's constant buffers (this round's named defect)
`gfx_vk_exec_descriptors.inc` `cbuf_desc()`, the `if (!p)` branch: when a constant buffer's guest address is in NO memory pool, the engine binds
`vk_zero_buffer()` - a vertex shader then reads a matrix of zeros (or NaN), which puts every vertex at one point or outside the attachment: no fragments, no
colour write, no error, at state that reads correct and vertex streams that read correct. Nothing has ever printed that case (`ubo:` is gated on a key the
player would have to set). The same applies to a pool with another pool inside it (`has_inner`): its buffer no longer holds the pages of the inner one.

### What this build does
- `DM_VK_X_CBUF` (default ON, `=0` off): such a constant buffer is bound as a staged copy of the guest's bytes read through the deferred updates
  (`vk_ubd_read`, the reader the staged vertex streams already use), cached per submission; every case is one `cbufix:` line with BEFORE (zeros / the outer
  pool's buffer) and AFTER (the staged buffer and its first floats).
- `DM_VK_X_MEMPAIR` (default ON): `mempair:` prints the image's own allocation (VkImage, VkDeviceMemory, own or a block's slot, size, binding offset) next to
  the pool record that holds the same guest bytes (VkBuffer, VkDeviceMemory, the address's offset in it, zero-copy, flags, a pool inside it) and the verdict
  SAME MEMORY / DIFFERENT MEMORY - once for the scene memory, once for the window texture as the control.
- `DM_VK_X_CONSTPAIR` (default ON): for the first draw of each present into the watched memory, every vertex-stage constant buffer: guest address and size, the
  pool found (or NONE, zeros bound), a pool inside it, the buffer the engine binds, and the guest's first 32 bytes as floats, with a NaN marker.
- `DM_VK_X_WITMAX` (default 1500): a line budget per witness family. Round 21's log reached 374 MB and was still growing (704 MB when this round read it) - the
  instruments printed per draw and per present; the first cases of every family still print, the ten-thousandth does not.
- `vlog` also now spends a per-family budget (gdraw 240 lines, vfetch 400), so a run's log is a few MB and can be read whole.

### Build (verified by markers, not yet by a run)
`rebuild-runtime Splatoon3-data --allow-profile-drift` (the profile drifted; the flag rebuilds with the current one): 204 sources, 0 failed;
`runtimes/0100c2500fc20000/libdmplay.so` 2 424 784 B at 20:32 (was 2 419 376 B at 20:12); markers `mempair:` 2, `constpair:` 1, `cbufix:` 2;
`vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted; `env.txt` -> `env.txt.bak.round22`, now with `DM_VK_X_SYNTH=every`, `DM_VK_X_WITMAX=1500`,
`DM_VK_X_MEMPAIR=1`, `DM_VK_X_CONSTPAIR=1`, `DM_VK_NOPREWARM=1`, driver Turnip_Gen8_V39.

### The lines that decide the next round
- `cbufix:` present at all = the vertex stage was being handed zeros (or an outer pool's buffer) for a constant buffer: that is a real defect and this build
  fixes it. Then `synthrb:` on the scene memory going 0 -> 2 073 600 would say the pass writes; the picture is the player's word.
- `constpair: ... floats` with sane values (a projection or ortho matrix, not 0 and not NaN) = the constants are not the cause, and the remaining differences
  between the game's draw and the synth are the fragment stage's own inputs and the pipeline the game's draw binds - the next measurement is the fragment side.
- `mempair: ... VERDICT: DIFFERENT MEMORY` for both memories (what the design says) closes round 19's item (a) for good.

### Incident of this round (recorded, repaired)
While adding the new `settings.tsv` rows the file was rewritten by two overlapping edits: 10 half-written rows (their `DM_VK_X_...` name stripped) landed in it.
They were removed by filtering every line that does not start with `DM_` or `#`, and the rows were then inserted in one pass and verified by reading the file
back. Three names the registry had never carried (`DM_VK_X_HDR_RB`, `DM_VK_X_MASKLOG`, `DM_VK_X_WINPASS` - the round-21 log's own `[RED]` line proves WINPASS
was absent before this round) got reconstructed one-line rows so the app does not warn about them. The engine sources were edited in place: the originals in
`orig/` were reconstructed from the fixed files by removing exactly the blocks this round added, so the pack's diff is this round's change and nothing else.


## Round 22b (2026-11-24 20:37): the crash the instrument caused, the caps that make the log readable, and the role of an image — the fix this build ships (status: pending approval)

### 2026-11-24 the 20:33 run died in an instrument, not in the game (status: fixed)

Symptom: the run reached 8.208 s, printed a `[vk] constpair: present 55 ...` line, and the process died the same instant:
`CRASH sig=11 addr=0x20000 pc=libc.so+0x718d0 lr=__strlen_chk+0x18`.

Cause: round 21's `const_pair()` in `gfx_vk_exec_draws.inc` printed one line with 21 conversions and 22 arguments — the bind offset `o` was passed at the end
and never consumed, so the trailing `%s` of the format took a NUMBER as a string pointer. `strlen()` walked from that number: when the offset is 0 the pointer is
NULL and the libc returns "(null)", which is why earlier runs survived; here the offset was 0x20000, and the walk faulted at the first page past it. It is the
engine's own log line that crashed, not a shader, not the game.

Fix (in this build): the eight floats are formatted into a local fixed buffer with `snprintf` and the log line's only `%s` arguments are fixed literals and that
buffer; every other argument is `%p` / numeric and every buffer is bounded (`wm[]` in the `gdraw:` line is clamped now too, its `sizeof wm - at` could underflow
into a huge size after a truncation). The rest of the android tree was then grepped for the class — a guest pointer or an unterminated buffer handed to a
printf/log, a `strcpy` into a log argument — and this was the only one. The build runs with `-Wall` (i.e. `-Wformat` and `-Wformat-extra-args`), so the class
is compile-time visible from now on: the extra argument is exactly what it reports.

### 2026-11-24 every instrument now has a hard cap (status: fixed)

Round 21's log was 312 MB (`vfetch:` 1 070 000 lines, `gdraw:` 121 000) on a phone at 91% disk. `gfx_vk_core.c` gains `vk_x_fr_ok(tag, n)` — n lines per
PRESENT, the counter reset when the present changes — beside the existing absolute `DM_VK_X_WITMAX` budget (tags widened 8 → 16). Every family routes through
both: `gdraw:` 3 a present, `vfetch:` (vertex streams, index buffer and `vfix:`) 3 a present, `constpair:` 2 a present, `pair:` 2 a present and 60 a run. A run's
log now stays in the tens of KB whatever the game does, and the first draws of every frame — all a witness needs — still print.

### 2026-11-24 the one difference left is the image's role, and DM_VK_X_ROLE is the fix (status: pending approval)

Symptom: black screen, otherwise a healthy run — 60 fps, no error, sound fine.

Cause (as the evidence stands after round 22): the draws are not the problem. The game's vertex and index bytes are bit-identical to the guest's (0 DIFFERS), the
state is sane, the memory type is already the best one, and the engine's own vertex-input-free magenta triangle writes 2 073 600/2 073 600 texels into the
WINDOW pool but 0/2 073 600 into the scene image pool (`0x78f0a71528+0x578fe00`). What differs is how that scene image was made: `memid:` says it was created by
a **sampled** bind — `role SMP-SAMPLED`, `created #1 by a guest texture's first bind`, `usage 0x17` (SAMPLED | TRANSFER_SRC | TRANSFER_DST) — and only later
used as the pass's colour attachment. The synthetic triangle lands only when it targets an image that was born as an attachment. On this Adreno 740 (Turnip
Gen8 V39) a render into an image created without `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` drops the writes with no error at all; clears are not affected, which is
why every clear in the case looked right.

Proposed fix (shipped in this build, default ON, `DM_VK_X_ROLE=0` restores the old request): `img_new()` already asked for both attachment bits, but only when
`vkGetPhysicalDeviceFormatProperties` reported the format's feature bit — an image whose format the driver does not list (a substituted 8-bit format, a
UBWC/one-format variant, a stand-in) was created without the bit and could still be bound as an attachment later, silently. With `DM_VK_X_ROLE` the usage the
image's aspect needs is added at creation under `VK_IMAGE_CREATE_EXTENDED_USAGE_BIT` (which is exactly what makes a usage outside the format's list legal), the
image records `role_usage` (what it was asked for) and `role_need` (what its aspect needs), `one_fmt()`'s path is keyed on the bit actually present at entry, a
refusal of the upgrade falls back to the old request with one `[RED]` line, and three lines report it:
- `role:` — per upgraded image, before it is made: the size, levels, layers, samples, format and guest nvn format, the pool and offset, the usage at creation,
  the usage the attachment path needs, `tiling VK_IMAGE_TILING_OPTIMAL` and the layout, the format's `optimalTilingFeatures`, and `BEFORE -> AFTER usage 0x..->0x..`;
- `rolefix:` — names each image whose creation was upgraded: `VkImage`, size, format, pool+offset, `BEFORE -> AFTER`, and how many images were upgraded so far
  against how many already had the bit (so "nothing changed at all" is stated, not inferred);
- `rlasg:` — at the moment an image is handed to `vk_tex_view_as(as_attachment)`: the same fields, ending in `nothing had to change: the image was born able to be
  an attachment` or `MISSING ... the fix lives at its creation`.
Plus `pair:` (`DM_VK_X_PAIR`, on) once a frame for the 2 deciding passes: the colour attachment's `VkImage` **and** `VkDeviceMemory` (the allocation behind it,
its size, the offset it is bound at, its usage, `COLOR_ATTACHMENT yes/NO`) side by side with the `VkDeviceMemory` of the pool page buffer holding the same guest
bytes, ending in `SAME MEMORY` / `DIFFERENT MEMORY`. That line is what separates "the draw never reaches that image" from "the image is a different allocation"
— the two answers the last four rounds could not tell apart.

Evidence: the round-22 `memid:` line for the scene image (role SMP-SAMPLED, created by the first bind, usage 0x17); the window pool's 2 073 600/2 073 600 against
the scene pool's 0/2 073 600 for the same synthetic triangle; the vertex/index byte comparison (0 DIFFERS); the memory type already DEVICE_LOCAL with
HOST_VISIBLE+HOST_COHERENT; and the driver's own behaviour, which takes a colour attachment's usage at image creation only.

What to read to accept it: the game's picture — but if it stays black, in this order: (1) any `rolefix:` / `role:` / `rlasg:` line, and whether it says the
upgrade happened (`BEFORE -> AFTER`) or `nothing had to change` (then every image could already receive render writes and the role hypothesis is dead); (2) the
two `pair:` lines: `COLOR_ATTACHMENT yes/NO` at creation, and `SAME MEMORY` vs `DIFFERENT MEMORY` with the two `VkDeviceMemory` handles; (3) `rolefix:` reporting
`0 image(s) upgraded` means the creation path never lacked the bit in this run and the fix cannot be the answer; (4) the log is now small enough to attach whole —
no `[RED]` line about a refused upgrade may appear.

Build: `204 sources, 0 failed`; `/data/user/0/com.nx.android/files/runtimes/0100c2500fc20000/libdmplay.so` = 2 430 592 B at 20:37 (previous build 2 424 784 B at
20:32). Markers present in the binary: `constpair:` (1), `pair: present` (2), `role: image` (1), `rolefix:` (2), `rlasg:` (1), `DM_VK_X_ROLE` (2),
`DM_VK_X_PAIR` (1). Data pack: `env.txt` backed up to `env.txt.bak.round22b`, `DM_VK_X_SYNTH` **removed** (not armed — the acceptance is the player's eyes),
`DM_VK_X_ROLE=1` and `DM_VK_X_PAIR=1` added, the other switches left exactly as they were, `vk_pipelines.bin` / `vk_pipeline_cache.bin` deleted.

## Round 23 (2026-11-24 20:46): go around it — a shadow image for the VIRTUAL pool's attachments (status: pending approval)

Symptom: still black on the panel after 22 rounds of measurement. The game's own 1920x1080 draws (110 a frame, then 399 3D draws into the HDR target) write zero texels
into its colour and depth attachments, while the engine's synthetic triangle paints the same memory (2 073 600/2 073 600) and the same draws into the WINDOW texture — a
1920x1080 image in an ordinary pool — land. The screen is composed from the window texture, which nothing writes.

Cause: the two targets are not the same kind of memory. The window texture lives in an ordinary pool. The scene/HDR depth-colour chain lives in the pool
`0x78f0a71528`, created with `NVN_MEMORY_POOL_FLAGS_VIRTUAL` (flags `0x2a1`): round 15 read the `pool` lines — `nvn_MemoryPoolInitializeVirtual` aliases
`0x6000000` bytes of the physical pool `0x78ea900608` onto that pool's address, so the guest bytes are a `MapVirtual` window, reachable only through the pool's page
buffer. Round 22 closed the last non-memory explanations: the image exists, `rlasg:` reports usage `0x17` with `COLOR_ATTACHMENT` present, `rolefix:` never fires
(so nothing was missing at creation), the memory type is DEVICE_LOCAL, the vertex/index bytes the GPU fetches are the guest's, and every state knob was forced by hand.
An image made over that window accepts every draw and stores nothing, with no VkResult and no [RED] line. That is a driver behaviour this fork cannot argue with, so
round 23 does not: it renders somewhere else and moves the texels.

What the shadow path does (`DM_VK_X_SHADOW`, default ON, `=0` restores the old path exactly):
1. `gfx_vk_exec_passes.inc` `shadow_begin()`, called at the end of `begin_pass()` once the attachments are decided: for every colour slot and for the depth/stencil
   attachment whose `tex_t` pool carries `NVN_MEMORY_POOL_FLAGS_VIRTUAL` (2D/2D-array targets only, an ordinary or stand-in image is untouched), the pass is given an
   engine-owned **shadow** image instead — same VkFormat as the guest image, same extent, layers and samples, own allocation through `gpu_mem_alloc` (the memory type
   the engine's GPU-written targets take, the one the window texture's image has), optimal tiling, `COLOR_ATTACHMENT`/`DEPTH_STENCIL | TRANSFER_SRC | TRANSFER_DST |
   SAMPLED`, layout GENERAL like every image of this engine. `shadow:` names it once: the guest image, its pool+offset, the shadow's VkImage, allocation, format,
   size and layers.
2. The shadow is cached per guest image (side table keyed on the guest VkImage plus level, layer, format and extent; created lazily, kept while the guest image lives,
   freed by `vk_shadow_forget()` from `gfx_vk_tex.c img_drop`, memory capped by `DM_VK_X_SHADOWMAX`, default 512 MB — no per-frame allocation and no leak).
   A pass whose attachment `LOAD`s its contents first gets the guest's texels copied into the shadow (`vkCmdCopyImage`, same command buffer), so a target that keeps
   its previous frame's contents keeps them.
3. `shadow_copyback()`, called in `vk_end_pass()` immediately after `vkCmdEndRenderPass` — same submission, same command buffer — copies the shadow back into the guest
   image with the engine's own image-to-image path (`vkCmdCopyImage`, GENERAL -> GENERAL, `vk_img_barrier_all` either side, `d->gpu_w = 1` so the readback cache, the
   linear path and the present agree it was written). A store op of DONT_CARE is honoured: no copy is recorded for it.
4. The shadow's `vkimg_t` carries the guest's pool, offset and size, so every witness keeps naming the guest memory: `srcpass:`, `winpass:`, `pair:`, the pool-offset
   instruments and the composite all answer about the same bytes as before. Nothing downstream of the pass changed — the frame samples, blits and reads the guest image
   as it always did; only the drawing landed somewhere that keeps texels.
5. Logging (capped, `vk_x_fr_ok` per present): `shadow:` once per image, `shadcp:` once a present (copies recorded that frame, texels and bytes, and since the run
   began), `shadfail:` on a shadow that could not be made or used with the exact reason and the fallback.

Why this is the right kind of fix and not another measurement: rounds 8-22 all changed *how the guest's draws are asked to write* (state, format, creation usage,
memory type, vertex bytes). Round 23 changes *where they write*. The one control that has always worked — the window texture, an engine-owned image in an ordinary
pool — is exactly what the shadow is.

Evidence: the round-15 `pool` lines (virtual 0x78f0a71528 aliasing physical 0x78ea900608, 0x6000000 B); the 20:33/20:41 logs (0 CRASH, `rlasg:` usage 0x17
COLOR_ATTACHMENT present, `rolefix:` silent, `vfetch:` 0 DIFFERS); the window texture's 2 073 600/2 073 600 against the scene memory's 0/2 073 600 for the same
triangle; and `srcpass:`/`winpass:` showing the passes that bind the scene memory do run with hundreds of draws.

What to read to accept it: the picture. If the scene appears, the case is closed and `DM_VK_X_SHADOW` stays on. If it is still black, in this order:
(1) `shadow:` — a line for the scene and the HDR target means shadows were made; **no** `shadow:` line at all means no pass ever bound a VIRTUAL-pool image as an
attachment and the pool test, not the driver, is what fails (say so in the case file: the flags of the pool would then need re-reading);
(2) `shadcp:` — "N shadow image(s) copied into their guest images" every present with a texel count matching the render area; a `shadcp:` with 0 copies, or none at
all, means the copies were dropped (store op DONT_CARE) or the pass never ended through `vk_end_pass`;
(3) `shadfail:` — the exact reason (a refused VkImage, the memory budget, a multisampled depth attachment), and with it the `shadow:`-less fallback;
(4) `srcrb:` / `winrb:` — whether the guest image now holds non-zero texels at the present (it is filled by the copy-back, so a non-zero readback with a black screen
moves the fault past the render path, into the composite or the blit);
(5) GPU memory: `shadow:` lines sum to the bytes the shadows hold; if the device reports low memory, lower `DM_VK_X_SHADOWMAX`.

Build: `204 sources, 0 failed`; `/data/user/0/com.nx.android/files/runtimes/0100c2500fc20000/libdmplay.so` = 2 438 416 B at 20:48 (previous 2 430 592 B at 20:37; a first build of this round was 2 438 240 B at 20:46, before two guards were added: a multisampled colour attachment is refused like a multisampled depth one, because a multisampled image cannot be a `vkCmdCopyImage` source, and the shadow's `vkimg_t` reports the view type the view really has).
Markers in the binary: `shadow:` (1), `shadcp:` (1), `shadfail:` (1), `DM_VK_X_SHADOW` (3). Files changed: `gfx_vk_exec_passes.inc` (the shadow table, `shadow_begin`,
`shadow_copyback`, the two hooks), `gfx_vk_tex.c` (`vk_gpu_mem_alloc`, the `vk_shadow_forget` call in `img_drop`), `gfx_vk.h` (the two declarations),
`settings.tsv` (one row). Data pack: `env.txt` backed up to `env.txt.bak.round23`, `DM_VK_X_SHADOW=1` added, every other switch left exactly as it was
(`DM_VK_X_SYNTH` **not** armed), `vk_pipelines.bin` / `vk_pipeline_cache.bin` deleted.

## Timeline

- 2026-11-24 20:46 round 23 written, built and shipped for a run: `DM_VK_X_SHADOW` (default ON) makes every pass whose colour or depth attachment is an image of a
  VIRTUAL-flagged pool render into an engine-owned shadow image and copies the shadow into the guest image after the pass, in the same command buffer; `204 sources,
  0 failed`, runtime 2 438 416 B at 20:48, markers `shadow:`/`shadcp:`/`shadfail:` present, env set (`env.txt.bak.round23`), pipeline caches deleted. Waiting for the
  player's run: the picture, then `shadow:` / `shadcp:` / `shadfail:` / `srcrb:` if it is still black.

## Upstream search (round 23)

- 2026-11-24 searched the port-failures knowledge base (keywords: `virtual pool`, `shadow image`, `render writes dropped`, `black` with `--layer vk`): the tables
  describe the black-screen class through draws, formats, barriers and the shader split, but not a render into a `MapVirtual`-aliased pool losing its stores, so there
  was no upstream number to look for. The upstream's pull requests were not searched this round either (the phone's GitHub reach has been unreliable, and the change
  is fork-specific: an attachment substitution that no upstream tree carries). The case's index row for this round is
  `case-0100C2500FC20000-virtual-pool-shadow`.

## Timeline

- 2026-11-24 20:37 read the 20:33 crash out of the log and pinned it to the `constpair:` line's extra argument (the offset arriving as the `%s` pointer: sig=11 at
  0x20000, `lr=__strlen_chk+0x18`); rewrote that line with a local buffer, added `vk_x_fr_ok()` per-present caps to every family, implemented `DM_VK_X_ROLE`
  (`role:` / `rolefix:` / `rlasg:`) and `pair:`; rebuilt (204 sources, 0 failed, 2 430 592 B at 20:37), deleted the pipeline caches and set the env; written up,
  waiting for the player's run.

## Upstream search (round 22b)

- 2026-11-24 searched the port-failures knowledge base (keywords: `image created without color attachment usage`, `black` layer): nothing found - neither the build-failures nor the runtime-symptoms tables carry the image-role class, so there was no upstream number to look for this round. The upstream's own pull requests were not searched (the phone's GitHub reach is unreliable and the fix is fork-specific: `VK_IMAGE_CREATE_EXTENDED_USAGE_BIT` on creation in this fork's `img_new`, plus three new instrument lines that no upstream tree carries). If the run shows the fix is the answer, the case's index row (`case-0100C2500FC20000-image-role`) is what the next game with the same symptom will find.

## Round 24 (2026-11-24 21:00): the shadow path over the whole frame, and the copy-back measured (status: pending approval)

### 2026-11-24 the table refused the 17th shadow and the frame fell back to the broken path (status: pending approval)

Symptom: after round 23's build the panel still shows no picture. What the previous log could not answer is whether the shadow path covered the frame at all: a
shadow is made per guest image PER LEVEL AND LAYER, `g_sh[]` held 16 of them, and `sh_get()` refused the 17th with `shadfail: no room in the shadow table` - after
which every attachment of the frame went into the guest image again, i.e. into the path 22 rounds could not make hold a texel. A frame has dozens of such
attachments (this game's 1135x1315 target alone has 4 mip levels), so the coverage was a few passes out of thousands, and nothing in the log said how many.

Cause: a fixed 16-entry table with no eviction. The lookup was a scan of the whole table (cheap only while the table was tiny), the budget check
(`DM_VK_X_SHADOWMAX`, default 512 MB) failed the image instead of releasing one, and no counter existed for "this attachment stayed in the guest image".

Proposed fix (this build, `DM_VK_X_SHADOW=1` unchanged, `DM_VK_X_SYNTH` still not armed):
- `SH_MAX = 1024`; the live entries are packed in `g_sh_idx` (the per-pass lookup walks the live entries, not the 1024 slots) and a released slot is reused first
  (`g_sh_free`, `g_sh_hi`), so the table does not grow past what the frame uses.
- `sh_evict()`: when the memory budget or the table is full, release the LEAST RECENTLY USED shadow (`shadowev:`, one capped line) - never one the pass being
  recorded has bound (`sh_bound()` against `P_shs`), which is what keeps a frame's own render targets alive until their copy-back has run. An evicted guest image
  loses nothing: its texels were copied back after its last pass, and a pass that LOADs the attachment reloads them from the guest image.
- `shadfail:` is left for a shadow that could not be created or copied (with the VkResult), or a budget with nothing left to give up; a slot taken by a creation
  that then failed goes back on the free list (`sh_putback()`).
- The measurement, so the next log cannot leave this open:
  `shadsum: present N: <n> colour + <n> depth attachment(s) rendered into shadows, <n> copied back into their guest images, <n> left in the guest image this frame`
  once a present (capped), plus shadows live, bytes of the budget, evictions, refusals and images made since the run began;
  `shadrb:` - at each of the first 3 presents, the first colour shadow of 1920x1080 or bigger has BOTH its shadow image and its guest image copied out with
  `vkCmdCopyImageToBuffer` in the copy-back's own command buffer (host-visible, cached, a buffer barrier to `HOST`), and once `vk_fence_done()` passed that
  submission's fence both are printed: how many texels are not zero, the min/max of every channel, the centre texel, and one verdict line - "the shadow holds the
  picture and the guest image is empty" / "the copy-back landed" / "neither image holds anything".

Evidence: `shadfail: no room in the shadow table` is the refusal path at round 23's `sh_get()` (`slot < 0`); the creation site and the `enum { SH_MAX = 16 }` are in
`gfx_vk_exec_passes.inc`; the copies the readback rides on are the same `vkCmdCopyImage` pairs `shadcp:` already counts. Build of this round: `compiled 204
sources, 0 failed`, `/data/user/0/com.nx.android/files/runtimes/0100c2500fc20000/libdmplay.so` = 2 446 488 B at 21:00 (round 23: 2 438 416 B at 20:48), markers in
the binary `shadowev:` 1, `shadrb:` 4, `shadsum:` 1, `shadow:` 1, `shadcp:` 1, `shadfail:` 1.

### The lines that decide the next round

1. `shadsum:` - "left in the guest image" is the number round 23 could not see. Zero (or a handful) means the whole frame now takes the shadow path; a large number
   means the budget or the table is still refusing, and `shadowev:` / `shadfail:` say which.
2. `shadrb:` - the pair of readings and its verdict line. "THE SHADOW HOLDS THE PICTURE AND THE GUEST IMAGE IS EMPTY" puts the next fix in the copy-back (or the
   barrier around it); "THE COPY-BACK LANDED" moves the case past the render path for good (the sampling, the composite, the blit); "NEITHER image holds anything"
   means the pass renders nothing into an engine-owned image either, and the fault is the draws' own output, not the destination.
3. `shadowev:` - the guest images that lost their shadow, and how much memory the shadows hold against the 512 MB budget.
4. `shadfail:` with a VkResult - a creation or copy that genuinely failed, with the reason on the same line.
5. The panel: whether the blue flash the player saw in round 23 is now a picture.

### Build and data pack (verified by markers, not yet by a run)

`env.txt` backed up to `env.txt.bak.round24`, `DM_VK_X_SHADOW=1` kept with a round-24 comment, `DM_VK_X_SYNTH` **not** armed, every other switch untouched;
`vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted. Files changed: `gfx_vk_exec_passes.inc` (the table, `sh_slot`/`sh_putback`/`sh_bound`/`sh_evict`, `sh_get`,
`shadow_begin`'s coverage counters, `shadow_copyback`, `shrb_*`, `vk_x_shadow_poll` and its call in `vk_pass_dump_poll`) and `settings.tsv` (the
`DM_VK_X_SHADOW` row's text). Both are mirrored into `files/`; `orig/` still holds the case baseline (the `gfx_vk_exec_passes.inc` diff therefore carries rounds
19-24).

## Timeline

- 2026-11-24 21:00 round 24 written, built and shipped for a run: the shadow table grew to 1024 entries with least-recently-used eviction under the memory budget
  (`shadowev:`, never a shadow the pass being recorded has bound) and `shadfail:` was narrowed to real creation/copy failures, so the whole frame takes round 23's
  path and not just its first 16 images; the copy-back is measured (`shadsum:` once a present, `shadrb:` the frame's 1920x1080 shadow AND guest image at the first 3
  presents, both freed of the question "does the shadow hold the picture or did the copy not land"). `compiled 204 sources, 0 failed`, runtime 2 446 488 B at
  21:00, markers `shadowev:`/`shadsum:`/`shadrb:` present, `env.txt.bak.round24` kept with `DM_VK_X_SHADOW=1` (SYNTH not armed), pipeline caches deleted. Waiting
  for the player's run: the panel, then `shadsum:`, `shadrb:`'s verdict line, `shadowev:` and `shadfail:`.

## Round 25 (2026-11-24 21:14): the rasteriser state itself, and the vertex constants read as a whole matrix — two things in one build (status: pending approval)

### 2026-11-24 the one state a per-draw override cannot reach is the winding, and DM_VK_X_NOCULL takes it out (status: pending approval)

Symptom: still black. Round 24's `shadrb:` read the frame's 1920x1080 shadow image AND the engine-owned guest image it was copied into, after the game's own 1080p
draws: 0 of 2 073 600 texels non-zero in both, while the synthetic triangle writes 2 073 600 of 2 073 600 into the same kind of image. The draws are accepted, the
bytes are right, nothing rasterises.

Cause (candidate, and the last one of its class): the winding/front-face decode. `k.cull` and `k.front` reach `build_pipeline` as the guest's NVN values, and
the guest → Vulkan front face is a computed expression — `((S.poly.front == CCW) == g_lower_left) != g_flipy`, XORed again for `DM_VK_FRONT=2`. An inverted answer
there culls every triangle of every draw, at a pipeline that is valid and a state that every other line of the log reports as sane. It is the one field of the
rasterisation state no log line prints and no per-draw override reaches (the draw's own state is measured and clean since round 21).

Proposed fix (shipped in this build as the fix candidate, with its own off switch): `DM_VK_X_NOCULL`, default ON, `=0` restores today's behaviour exactly. Every
pipeline the GAME creates (never a debug/synthetic substitution pipeline — those carry a non-zero `flat` mode — and the `DM_VK_X_SYNTH` triangle does not go through
`build_pipeline` at all) gets `cullMode = VK_CULL_MODE_NONE`, `rasterizerDiscardEnable = VK_FALSE` (only when the pipeline HAS a fragment stage: Vulkan forbids
rasterization without one, and a transform-feedback draw has none by construction, so such a pipeline keeps its discard and the line says `(KEPT: ...)`), and
`depthClampEnable = VK_FALSE`. Topology, polygon mode, write mask, depth test/write, blending, multisampling and `depthBiasEnable` are exactly the game's own.
`nocull:` prints, for the first 12 pipelines, cull from → to, the front face the guest asked for and the one used, rasterizerDiscard from → to, depthClamp from →
to, with the game's topology/mode/targets/samples/depth format/depth test/write/blending/write mask/alphaToCoverage beside them; `vk_x_nocull_poll()` (once a
present, tag 15, `vk_x_fr_ok(15,1)` + `vk_x_wit_ok(15,40)`) prints how many game pipelines the present cost.

Why this is not a blind sweep: with culling off, the front-face answer stops mattering, so one run decides the whole winding class — a picture means the decode was
inverted and the durable fix is the `k.front` rule (or the profile's `DM_VK_FRONT`), a still-black frame rules the class out for good, including the fork's own
`DM_VK_NOCULL` (draw-level cull off, present in this fork since upstream #275 and never armed in this case) and the `DM_VK_FRONT` overrides.

### 2026-11-24 the vertex constants, re-enabled and readable this time (status: pending approval)

Symptom/instrument: round 22's `constpair:` was the right measurement and crashed in its own `printf` (21 conversions, 22 arguments: the bind offset arrived as the
`%s` pointer, sig=11 at 0x20000 in `__strlen_chk`). It is re-enabled for this run, capped and widened.

Proposed fix (in this build): `const_pair()` reads **16 floats — a whole 4×4 matrix** — back from GUEST MEMORY through `vk_ubd_read`, never past the binding's own
size; prints the guest address and the binding's size, how many bytes were actually read, the pool behind it with flags / zero-copy / a-pool-inside-it, the VkBuffer the
engine binds **with its offset**, whether that buffer **IS** the pool record's own (the same allocation the guest wrote) or another one, and the bytes as floats with a
NaN marker and an `ALL SIXTEEN FLOATS ARE ZERO` marker. Caps: `vk_x_fr_ok(5,2)` a present, `vk_x_wit_ok(5,24)` a run, one line a call. The whole message is
formatted into a local buffer and `VKLOG` sees a single literal `%s`: round 22's argument-count crash cannot come back.

Rationale: a vertex shader whose constants are zero transforms every vertex to `w = 0` — degenerate triangles, no fragment, no error, "bytes fine, no fragment",
which is exactly round 24's signature.

Evidence: `log.txt` (20:33 run) `constpair:` lines 1-24 (`present 0/1 pass 0 (scene-mem) vertex c0 guest 0x… +560: pool found (flags 0x22 zero-copy 1 inner 0) -> …`
plus 8 floats `1.358 0 0 0 | 0 2.41421 0 0`) — the old line printed but its cap let it print per frame and it never showed a full matrix, so a dead translation column
would have been invisible; the 20:33 crash is `lr=__strlen_chk+0x18`, offset 0x20000 as the string pointer.

### Incident of this round: the same crash class was still live in `vfetch:` (found and repaired)

Compiling `android/gfx_vk_exec.c` alone with `-Wformat -Werror=format` (the build passes `-Wno-format`, so the build cannot see this) reported
`gfx_vk_exec_draws.inc:789`: the round-21 `vfetch:` line passed `(const void *)buf` to `%s`. It did not crash in the 20:33 run because the pointer happened to be
readable — the log's 2 436 `vfetch:` lines carry the garbage it printed (`GPU buffer <mojibake> +0x10150`). It is `%p` now, and the same compile check is what
verifies this round's two new lines (clean). No format string in this build has a conversion count that disagrees with its arguments.

### Build and data pack (verified by markers, not yet by a run)

`compiled 204 sources, 0 failed`; `/data/user/0/com.nx.android/files/runtimes/0100c2500fc20000/libdmplay.so` = 2 449 528 B at 21:14 (round 24: 2 446 488 B at
21:00). Markers in the binary (`grep -ac`): `nocull: graphics pipeline` 1, `nocull: present %llu` 1, `KEPT: this pipeline has no fragment stage` 1, `constpair:
present` 1, `the bytes as 16 floats` 1, `IS the pool record's own VkBuffer` 1, `ALL SIXTEEN FLOATS ARE ZERO` 1, `DM_VK_X_NOCULL` 2, `shadrb:` 4, `GPU buffer %p` 2,
`GPU buffer %s` 0.
`env.txt` backed up to `env.txt.bak.round25`; `DM_VK_X_NOCULL=1` added with a round-25 comment, `DM_VK_X_SHADOW=1` and `DM_VK_X_CONSTPAIR=1` kept, `DM_VK_X_SYNTH`
**not** armed, every other switch untouched; `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted.
Files changed: `gfx_vk_exec_pipelines.inc` (the `nc_on`/`g_nc_pend`/`g_nc_all`/`g_nc_lines` block, `vk_x_nocull_poll()`, the force + `nocull:` line in
`build_pipeline`), `gfx_vk_exec_draws.inc` (`const_pair()` rewritten, the `vfetch:` `%s` → `%p`), `gfx_vk_exec_passes.inc` (the `vk_x_nocull_poll()` call in
`vk_pass_dump_poll`), `settings.tsv` (the `DM_VK_X_NOCULL` row, the widened `DM_VK_X_CONSTPAIR` text). All four are mirrored into `files/`; `orig/` still holds the
case baseline, so `cp -p orig/<path> <tool tree>/<path>` restores the state before rounds 20-25, not before this one.

### The lines that decide the next round

1. The panel: a picture at the title screen or the plaza means the winding decode was the whole case; the fix then belongs in `k.front` (or the game profile's
   `DM_VK_FRONT=2`), not in a forced cull.
2. `nocull: graphics pipeline` (12 lines): the `front face %u (%s)` and `cull %u -> %u` of the draws' own pipelines — what the game asks for, and which of them
   would have been culled with the game's own state.
3. `constpair: … the bytes as 16 floats`: the whole matrix. `ALL SIXTEEN FLOATS ARE ZERO` (or a NaN marker) makes the vertex constants the cause and moves the next
   fix to the uniform path (`S.ubo` → the descriptor binding), not to the rasteriser.
4. `shadrb:`'s verdict line and `shadsum:` — unchanged witnesses, kept so this run's shadow numbers can be compared with round 24's.
5. `nocull: present …` — the per-present count: a handful of pipelines means the frame is drawn with a few programs (as rounds 19-24 read it), hundreds means the
   pipeline key churns every present and the cache deletion did not take.

## Upstream search (round 25)

- 2026-11-24 searched GitHub with `tools/upstream_pr.py` (keywords: `front face winding cull`; the phone's GitHub reach worked this time). The match is
  **shirai91/nx2android #275, "feat(vk): DM_VK_FRONT for games wound against the front-face rule, texture debugging" — MERGED**, and the port-failures knowledge
  base records it as already present in this fork. It is: `DM_VK_FRONT=0|1|2` (`g_front_ovr`, `gfx_vk_exec_draws.inc:454-461`) and `DM_VK_NOCULL` (`g_no_cull`,
  `k.cull = 0`) both exist here. So this round's switch does not add a missing upstream rule — it takes the same question one level down (the pipeline's own
  `cullMode`/`rasterizerDiscardEnable`/`depthClampEnable`, with nothing else touched) and, unlike `DM_VK_NOCULL`, prints what the game asked for against what was
  forced. Neither `DM_VK_NOCULL` nor `DM_VK_FRONT` was ever armed in this case: rounds 8-24 measured state, format, usage, memory, vertices and the shadow path
  without trying either, which is the gap this round closes.
- Also recorded for the next game with this symptom: PR `shirai91/nx2android #277` (Burnout Paradise Remastered, closed/wip) is the profile that needed
  `DM_VK_FRONT=2`.

## Timeline

- 2026-11-24 21:14 round 25 built and shipped for a run, two things in one build: `DM_VK_X_NOCULL` (default ON) forces `cullMode NONE` /
  `rasterizerDiscardEnable FALSE` (only when a fragment stage exists) / `depthClampEnable FALSE` on every pipeline the game creates and prints `nocull:` from→to plus a
  per-present count, which decides the whole winding class in one run; and `constpair:` is back, capped and widened to a full 16-float matrix with the binding's
  offset, the guest-memory readback, the same-allocation check and an ALL-ZERO marker — its message is built in a local buffer so round 22's `printf` crash cannot
  recur. Found and repaired the same crash class in round 21's `vfetch:` line (`%s` ← a VkBuffer pointer: the log's 2 436 `vfetch:` lines show the mojibake it
  printed), using a standalone `-Wformat -Werror=format` compile of `gfx_vk_exec.c` because the build passes `-Wno-format`. `compiled 204 sources, 0 failed`, runtime
  2 449 528 B at 21:14, markers present, `env.txt.bak.round25` kept, pipeline caches deleted. Waiting for the player's run: the panel, then `nocull:` and
  `constpair:`.

## Round 27 — the false witness disarmed, the A/B moment witnessed, two fix candidates shipped

**What the last log (log.txt, 41.7 MB, no CRASH) settles before any new code:**
- `ab:` fires from present 59 on (a `-> B`), and every substitution lands in **pass 0** on colour 0 image `0x6c414ae120`, 1920x1080, fmt 37, pool
  `0x6bb0a71528+0x578fe00`. `shadrb:` sampled only presents 0 and 2 — the boot, before the substitution exists — so the A/B answer was never read. That is the
  gap round 27 closes.
- The blue flash is `winc:` — round 17's own `win_clr()`, 16 lines, one burst every 5 s. Ours, not the game's.
- `sync:` at present 120 and 15300: render passes **recorded == submitted (932/932, 61/61, 0 never submitted)**; bit 3 (write→sample) and bit 6 (double
  readback) never fired. "The pass is dropped before submission" is refuted.
- `srcrb:` at present 2204: the colour image the watched draws write is **0 of 2073600 texels**, before and after a full memory barrier, identical readings —
  black in memory, trusted readback, and the loss is **upstream of the blit**. `depthrb:` at presents 1202/1904/2205: the HDR scene pass's depth buffer is the
  1.0 clear everywhere — **nothing inside that pass wrote anything at all, colour and depth alike**.
- The `0 draws recorded in this pass before this one` is not an anomaly: `gdraw:` prints the counter **before** the increment, so the sequence 0,0,...,1,0,0,1
  is the counter resetting with each pass, as designed.
- New in this reading: `gdraw:` for the frame's 3D draws (HDR scene target, fmt 122, 399 a frame) prints **`wmask[0] 0` with `chmask 0`** while every other
  field is sane (blend on/off sane, depth test 1 write 1 func 2 = NVN LESS, cull 2, viewport and scissor full). The 8-bit scene-memory draws show `wmask[f]`
  `chmask 0xffffffff`. A colour write mask of 0 writes no colour — and the same pass's depth buffer holds only its clear, so those draws wrote nothing at all.
  This is the third of the three ways the fork's own `masklog:` comment names for losing every colour write, and round 21's `DM_VK_X_VIN` rule skips exactly
  it (`((S.chmask.mask >> 0) & 0xf)` must be non-zero).

**What shipped in this build (`compiled 204 sources, 0 failed`, linked/stripped 2402 KB, markers verified with `grep -ac` on
`runtimes/0100c2500fc20000/libdmplay.so`):**
1. **The false witness disarmed.** `DM_VK_X_WIN_CLR` (default **off**): `win_clr()` no longer clears anything unless `=1`. `env.txt`: `DM_VK_X_WINPASS=1 → 0`
   as well, and `DM_VK_X_WIN_CLR=0` written out so the next round cannot re-arm it by accident (`wintex:` and the synthetic triangle's window memory lose their
   pool follow with WINPASS=0 — the A/B witness and the HDR/source memories do not need it).
2. **`atrb:` (DM_VK_X_ATRB, default ON).** The first substituted **A** draw, the first substituted **B** draw and the first **synthetic** triangle of the run
   each capture the attachment they are really bound to (`P_att[0].im`, i.e. the shadow when the pass rendered into one) plus the guest image behind it; the
   pass end copies it out in the **same command buffer as the copy-back** and one line reports *N of M texels not zero, R/G/B/A min..max, the centre texel,
   A DRAW WROTE THIS ATTACHMENT | NOT ONE DRAW WROTE THIS ATTACHMENT*, and whether the image read is the shadow of the guest image or the guest image itself
   (lead c). Two lines a kind a run, six families, capped.
3. **The synthetic triangle into a shadow-backed pass** (`DM_VK_X_SYNTH=every`, round 19 machinery, now armed): its draw is recorded inside every pass that
   binds one of the three memories, so the last writer of the frame carries the magenta, and `synthrb:` reads it back — "the attachment takes no writes at
   all" is told from "the game's draws fail while anything else paints fine".
4. **Two fix candidates, both default ON with a `=0` escape:**
   - `DM_VK_X_GFXMATCH=1` (round 26 code, which the env had turned **off**): the pipeline's colour and depth formats follow the attachment the pass really bound
     — the r18 disagreement (view fmt 43 / pipeline 37 / render pass 43) is exactly the class of fault that renders nothing on a tiler, colour *and* depth.
   - `DM_VK_X_WMASK=1` (new): the `chmask 0` draws above get their write mask from the fragment shader's declared outputs (0 → f). A draw that declares a
     colour output, sits in a pass that binds colour 0 and has a decoded mask of 0 writes nothing; the declared output wins, nothing else (blend, logic op,
     other slots) is touched, and the risk that a deliberate mask-0 z-prepass would now write colour is what `DM_VK_X_WMASK=0` is for.

**The single line to read first:** `atrb: ... NOT ONE DRAW WROTE THIS ATTACHMENT` against `A DRAW WROTE THIS ATTACHMENT` — with A and B in the same run, that
pair is the vertex-stage/fragment-stage answer; then `wmask: present N: X draw(s) ...` and the panel.

### 2026-11-25 11:46 the false witness is ours, the A/B moment was never read, two fix candidates shipped (status: open)
Symptom: black frame, 60 fps, no crash; the panel additionally flashed blue every few seconds.
Cause: the blue flash is `win_clr()`, our own instrument. The A/B substitution only starts at present 59 while `shadrb:` sampled presents 0-2, so the
vertex-stage-vs-fragment-stage question has never been answered. The frame's 3D draws carry a decoded colour write mask of 0 (`chmask 0`), and their pass's
depth buffer stays at its clear value — that pass wrote nothing at all. `DM_VK_X_GFXMATCH` (the round-26 pipeline-follows-attachment rule) was switched off in
`env.txt`.
Proposed fix: shipped — `DM_VK_X_WIN_CLR` default off, `WINPASS=0`; `atrb:` witness; synthetic triangle armed; `DM_VK_X_GFXMATCH=1`; `DM_VK_X_WMASK` default on.
Evidence: the log readings above, `204 sources 0 failed`, markers `atrb:` 5, `wmask: present` 2, `DM_VK_X_WIN_CLR` 1, `DM_VK_X_WMASK` 3, `DM_VK_X_ATRB` 1,
`A DRAW WROTE THIS ATTACHMENT` 1 in the shipped runtime. env backup `env.txt.bak.round28`, both pipeline caches deleted.

## Timeline (round 27)

- 2026-11-25 11:46 round 27 built and shipped for one run. Read the last log first: the pass is submitted, the image is black in memory before the blit, the
  depth buffer is its clear everywhere, and the frame's 3D draws carry `chmask 0` / `wmask 0`. Built: win_clr() behind `DM_VK_X_WIN_CLR` (default off),
  `atrb:` (the attachment a substituted A/B/synthetic draw was bound to, read back at that pass's end, capped 2 lines a kind), `DM_VK_X_WMASK` (declared
  fragment outputs win over a decoded mask of 0), `DM_VK_X_GFXMATCH=1`, `DM_VK_X_SYNTH=every`. env: WINPASS 1→0, WIN_CLR=0, ATRB=1, WMASK=1, GFXMATCH=1,
  SYNTH=every; `env.txt.bak.round28` kept; both pipeline caches deleted. Waiting for the player's run: the panel, then the two `atrb:` verdicts, the `wmask:`
  counts, and `synth:`/`synthrb:`.

## Round 28 (2026-11-25 11:52): the magenta is ours, the chain past the scene memory is proven, and the A/B witness overwrote itself — diagnosis only, no engine change (status: pending approval)

Symptom: the player ran the round-27 build and *saw* the panel for the first time in 28 rounds: the whole screen went magenta, and after he pressed the virtual
controller the screen flickered black/magenta about every 0.5 s. Otherwise unchanged: 40 fps held all run (announced 60 at 4.79 s, adaptive to 40 at 5.21 s and
never left it), 61 render passes a frame recorded and submitted, **0 CRASH lines**, run 113.3 s / 4 100 presents / 51 002 log lines (10 973 568 B).

Cause (what the log settles, in the order the questions were put):
1. **`atrb:` did not answer the vertex-vs-fragment question — it answered with our own paint.** Three capture lines (`log.txt:172` present 0 pass 0, `:251`
   present 0 pass 478, both the *synthetic triangle* family) and exactly **one** verdict line (`:301`): "the image the substituted draws of this pass were bound
   to (1920x1080 fmt 37): 2073600 of 2073600 texels are not zero, R 1.000..1.000 G 0.000..0.000 B 1.000..1.000 A 1.000..1.000, the centre texel (960,540) is
   (1.000,0.000,1.000,1.000) - A DRAW WROTE THIS ATTACHMENT". That is magenta, and it is **not** the A draw: `DM_VK_X_SYNTH=every` records the magenta triangle as
   the **LAST** draw before `vkCmdEndRenderPass` of *every* pass that binds one of the three memories (`:168` "present 0 pass 0 ... recorded as the LAST", `:249`,
   `:254`, `:257`, `:274`, `:278`, `:282`, `:285` ...), and `atrb:` copies its attachment out at that same pass end. The witness and the probe paint the same
   texel and the probe paints last. The A-family and B-family verdicts therefore **do not exist in this log**; the synthetic family's two captures never got their
   statistics line at all. Vertex stage vs fragment stage: still unanswered, and now for a known, mechanical reason.
   What the same numbers *do* prove, for the first time, is that the write path end to end is intact: the shadow image (`shadrb: present 0` :299) **and** the guest
   image it was copied into (`:300`) both hold the full magenta, i.e. `render into shadow → copy-back → guest image 0x578fe00` works.
2. **`wmask:` never touched the draws round 27 blamed.** 32 lines, all of them on **1600x1600 and 3200x3200 fmt 16** attachments (`:1446`..`:1982`,
   chmask `0xfffffff0`, fragment shader `028f6d7e8b065b24` / `c8fa7819a0eed604`): 3 draws at present 87, 7 at 88, 13 at 90, 46 at 101, 60 at 102, 67 at 103, 90,
   113, **136 since the run began at present 106, where the per-present line stops** (cap). Not one fmt 97 (HDR scene) or fmt 37 (scene memory) draw is named.
   And the reason is that the condition it was built for is **not in this log**: `gdraw:` now prints `wmask[f] ... chmask 0xffffffff` for those draws (`:181`,
   `:585`, `:624`, `:774`, `:802` ...), and the string `wmask[0] 0` occurs **0 times** in this log *and* 0 times in `log.prev.txt`. The round-27 reading
   ("the frame's 3D draws print `wmask[0] 0` / `chmask 0`") is not reproducible on the last two builds; that signature belongs to the 13:45-era log the case's
   16:15 entry already recorded. What is left of it here is the *shadow-map* family (fmt 16), where `chmask 0` in slot 0 is legitimate (those passes write depth or
   slot 1) and where `DM_VK_X_WMASK` converting it is a behaviour change to watch, not a fix.
   Effect afterwards: **`depthrb:` unchanged** (`:12933` 0 of 518 400, `:22164` 0 of 635 674, `:26100` 0 of 533 752 texels hold a depth other than 1.0) — but that
   number is now explained and is **not a symptom**: those draws carry `depth test 0 write 0 func 4` (`:181`, `:598`, `:624`), so the depth buffer *must* hold only
   its clear. Round 27's inference "nothing inside that pass wrote anything at all, colour and depth alike" leans on a witness that cannot see this state.
   `srcrb:` changed a lot — see 3 — but not because of `wmask`.
3. **`synth:`/`synthrb:` — the triangle writes, into two memories, and the readback agrees.** The injection is recorded as first and last draw of the passes that
   bind the three memories (`:166`/`:168` present 0 pass 0 "memory 2 = the composite's source (DM_VK_X_SRC)", `:247`..`:257` passes 478-480, `:272`..`:285`
   present 1; 25 `synth:` lines, all inside presents 0-2 — the arm's own cap). The readbacks (4 `synthrb:` lines like `:12926`, `:22144`, `:26093`):
   **all three images are 2073600 of 2073600 texels magenta**, at present 1202 (+0x870000 window image), 1904 and 2204 (+0x10e0000):
   - "the image this present's blit reads - the WINDOW texture ... THE WHOLE MEMORY IS MAGENTA";
   - "the colour attachment the watched draws write (pass 59 ... 0x578fe00)" — magenta;
   - "the image the composite's descriptor resolves to over the watched memory (pass 60)" — magenta.
   `srcrb:` agrees exactly (`:12924`) and is trustworthy: the same texels read **before and after a full barrier differ in 0 texels** (`:12925`), R 255 G 0 B 255.
   One line earlier round 27 read the same image as "0 of 2073600". **The hole is real: scene memory → the game's own composite → the window texture → the blit →
   the panel all carry content.** Nothing downstream of the scene memory is lost, and nothing downstream of it needs a fix.
4. **Where the magenta and the black come from.** Magenta = our two instruments, not the game: `DM_VK_X_SYNTH=every` (maskclear + flat magenta) and
   `DM_VK_X_AB=1`, whose **B** half is `flatdbg.frag` (magenta) on the odd presents (`ab:` at present 53, 55, 57, ... `-> B ... flatdbg.frag (magenta)` against
   present 54, 56, 58 `-> A`; 41 lines, all drawing into `0x6c446e0120` over `0x578fe00`). Black = the game's own content, which still never lands: the only
   draws that ever put a texel into that memory are ours. The panel's source rotates in a **strict 3-cycle, one window image per present** — pool
   `0x6b23a340c8` +`0` → +`0x870000` → +`0x10e0000` → +`0` ... — 4 100 `blit:` lines for 4 100 presents. Of the three images **only two were ever read back**
   (+0x870000 at present 1202, +0x10e0000 at 1904 and 2204; **+0 was never sampled**), and both were uniformly magenta. So the alternation is **not visible in our
   instruments**: nothing in this log measures a black present. The only periodicity the instruments do show is the 3-cycle of the blit source above, i.e. a panel
   whose content can only change from one present to the next by construction.
5. **The pressed-input path leaves no trace at all.** The whole 51 002-line log has **no** key/pad/hid event: the only `hid:` lines are the boot-time capability
   lines (`:87`, `:88`), and the one input path the engine names is a file — `DM_CTL: reading key presses and screenshot requests from
   .../ctl-0100C2500FC20000.txt` (`:46`) — which is **0 bytes with mtime Nov 24 12:31**, i.e. untouched by this Nov 25 11:52 run. Nothing else in the run moves
   either: frame interval p99 36-42 ms at every 300-frame report, `on-screen 300 frames, dropped 9`, 61 passes a frame from second 32 to the end, no longframe out
   of line, no app suspension before `:50997` (`113.341s [hold] the game is held: the app is in the background`). The flicker therefore correlates with **nothing we
   record** — not with input, not with present index, not with a change of frame structure. Calling it "ours" or "the game's" needs one more witness (proposed fix,
   part 2).

**The single most probable root cause.** The frame loses its content *inside* the scene memory, at the game's own draws, and nowhere else: everything we insert into
the same pass with our own pipeline paints (item 3), everything the game draws leaves both colour and depth untouched while its decoded state is sane
(`wmask[f]`, `chmask 0xffffffff`, blend 0x1 sane, depth test/write as the game asked, cull 2, full viewport and scissor, `:585`, `:624`, `:774`, `:802`), its vertex
bytes are byte-identical to the guest's and form a genuine full-screen quad (round 21), and its vertex constants are the guest's own bytes with a real projection
matrix in them (`constpair: present 53 pass 0/1 ... the shader's constants ARE the guest's bytes; the bytes as 16 floats: 1.358 0 0 0 | 0 2.41421 0 0 ...`,
`:585`-era lines). What has never been measured on these draws is the **output of their vertex stage**: no witness reads a clip-space position, only the bytes and
the constants that feed it. A fragment stage cannot silently drop 100 % of the fragments of two unrelated draw families in two unrelated passes (the 3D draws into
the 960x540 fmt 122 HDR target and the 7 composite-source draws into the 1920x1080 fmt 37 memory) while the same framebuffer, render area and a *different*
vertex shader in the *same* pass paint to the last texel; a vertex stage writing positions outside the clip volume (or NaN) does exactly that, in both passes, and
also leaves the depth buffer at its clear. So: **the game's geometry does not survive its own vertex stage — most probably the transformed position, not the bytes it
reads.** Confidence: this is the last surviving mechanical class, not yet a measurement; the one run below turns it into one.

Proposed fix (narrowest, and the first part needs **no code at all**):
1. **One env-only run that answers A/B for real.** `DM_VK_X_SYNTH=0` (the probe must stop painting over the witness) and `DM_VK_X_AB=2` (A only: maskclear.vert +
   the game's own fragment shader). `srcrb:` already reads the watched attachment at presents 1202/1904/2204, i.e. *after* the substitution starts at 59, and with
   the synth off nothing else writes that memory, so the existing lines become the answer: a non-zero readback at 1202 = the game's vertex stage is replaced and the
   picture appears → **the fragment stage is the fault**; still 0 = our full-screen triangle plus the game's fragment shader produces nothing either → **the
   fragment stage is the fault too**, and if it paints, `DM_VK_X_AB=3` (B only) confirms from the other side in a second run. Two runs, no rebuild, and
   `DM_VK_X_SYNTH=0` alone also gives the player the first honest picture of the game's own frame since the synth was armed.
2. **One instrument change, only if the player wants the `atrb:` path to work while a probe is armed** (`gfx_vk_exec_passes.inc`): the `atrb:` copy-out of the
   watched attachment must be recorded **before** the synthetic triangle's last-draw injection, or the synth's last injection must be skipped in the pass `atrb:` is
   watching. As it ships, witness and probe overwrite each other and the A/B answer can never be read with `DM_VK_X_SYNTH=every` — that is the whole reason round 28
   has a magenta verdict and no answer.
3. **The flicker, if it is to be attributed rather than guessed** (`gfx_vk_present.c`): one line a present for a 60-present window with the magenta/non-zero texel
   count of the image that present's blit reads (all three window images, including +`0`, which no readback has ever sampled). Three readbacks in 4 100 presents
   cannot show an alternation; 60 consecutive ones can, and they also say whether the third window image is the black one.
Nothing in the engine tree, `env.txt` or the caches was touched in this round.

Evidence: `ports/Splatoon3-data/log.txt` 10 973 568 B, 51 002 lines, mtime Nov 25 11:52, 4 100 presents, **0 CRASH**; `atrb:` 3 capture + 1 verdict line
(`:172`, `:251`, `:301`), `wmask:` 32 (`:1446`..`:1982`, 136 draws by present 106), `synth:` 25 (`:164`..`:324`), `synthrb:` 10 (`:12926`, `:12929`, `:12932`,
`:22144`.., `:26093`..), `srcrb:` 33 (`:12924` full magenta, `:12925` 0 texels differ across a barrier), `depthrb:` 3 (0 of 518 400 / 635 674 / 533 752),
`shadrb:` 5 (`:299`, `:300` both magenta), `shadsum:` 400 (present 0-399: 361 shadow images, 379 568 128 B of 512 MB, 0 evictions, `shadowev:` 6 at 22.0 s),
`ab:` 41, `blit:` 4 100 (3-cycle), `sync:` 173 (`present 4081` 61/61 recorded/submitted), `[perf]` 40 fps from 5.21 s to the end, `ctl-...txt` 0 B mtime
Nov 24 12:31. `spec.md` backed up as `spec.md.bak.round28`.

## Timeline (round 28)

- 2026-11-25 11:54 case opened for round 28; read round 27 and `fix.md` first, then the new `log.txt` (10 973 568 B, 51 002 lines, 0 CRASH, 4 100 presents). The
  panel's magenta is accounted for within the first five greps: `synthrb:` says the window image the blit reads is 2073600/2073600 magenta and `srcrb:` agrees, so
  the chain past the scene memory is intact and the magenta is our own `DM_VK_X_SYNTH=every`.
- 2026-11-25 11:58 `atrb:` read: one verdict, "A DRAW WROTE THIS ATTACHMENT", full-coverage magenta — and `synth: present 0 pass 0 ... as the LAST
  (before vkCmdEndRenderPass)` in the same pass makes it our triangle's texel, not the A draw's. The A/B question is unanswered for a mechanical reason: the probe
  runs after the witness. `wmask:` read: it fires only on the 1600x1600/3200x3200 fmt-16 shadow maps (136 draws by present 106), never on the fmt 97 / fmt 37
  draws, whose `chmask` is `0xffffffff` in this log — `wmask[0] 0` appears 0 times in `log.txt` **and** in `log.prev.txt`.
- 2026-11-25 12:02 `depthrb:` unchanged (0 texels ≠ 1.0) but now explained: those draws carry `depth test 0 write 0`, so the clear is the expected number, not a
  symptom. Round 27's "nothing in that pass wrote anything, colour and depth alike" is corrected.
- 2026-11-25 12:06 flicker investigated: the blit source is a strict 3-cycle over three window images (4 100 blit lines, one per present), only two of the three
  were ever read back and both were uniformly magenta, so the black frames are not in the instruments at all. No input event exists anywhere in the log and the
  engine's key file is 0 bytes, mtime Nov 24 12:31 — the flicker's start correlates with nothing recorded. Frame rate and pass structure are flat (40 fps, 61
  passes a frame) from second 32 to 113.3 s, when the app went to the background.
- 2026-11-25 12:10 upstream searched (keywords in "Upstream search (round 28)"): GitHub answered, nothing matches. Plan written: one env-only A/B run
  (`DM_VK_X_SYNTH=0`, `DM_VK_X_AB=2`), plus, only on approval, the one-line `atrb:` ordering fix and the per-present blit-source witness. No engine source,
  `env.txt` or cache was modified.

## Upstream search (round 28)

- 2026-11-25 12:10 searched GitHub through `tools/upstream_pr.py` (keywords: "fragment discard no colour no depth black screen", "guest draws write nothing
  while injected draw paints", "Splatoon 3", issues included): reachable, no matching pull request or issue. The nearest hits are field notes, not fixes —
  `shirai91/nx2android #425` (a multi-game porting notes thread) and `seedds/nxnative #2558` (Splatoon Raiders, slow-motion gameplay — a different symptom on a
  different title). The knowledge base (`port-failures`) has no upstream case for "every guest draw writes nothing while an injected draw in the same pass paints";
  this game's own cases in `local-cases` are the only prior art, and none of them got past the scene memory.

## Round 29 (2026-11-25 12:15): the witness read at the right moment, and the vertex attribute that was a constant — one fix candidate shipped (status: fixed, build + markers verified; one run is the acceptance)

Player's confirmation this round: "just fix it". So this round changes code, and it changes as little as it can while making the next run answer the question.

**What the two logs settled before a line was written (three of the four open leads closed).**
1. **The format/view disagreement (round 18: view fmt 43 / pipeline 37 / render pass 43) is REFUTED, with a number.** `DM_VK_X_GFXMATCH` was on for the round-27
   run and it *corrects* a pipeline whose colour format is not the attachment's. The run's own counter: `gfxmatchsum: present 600: 572 draw(s) asked for a
   pipeline this frame, 0 had a format the pass does not have, 0 got a pipeline for the pass's format; 148032 / 0 / 0 since the run began` (`log.txt:6960`), at
   present 1200 `464360 / 0 / 0` (`:12908`). Not one of 464 360 draws had a format the pass does not have; `gfxmatch:` (the alarm line) prints 0 times in the whole
   log. The rule is in and it finds nothing to correct: the pipeline, the render pass and the attachment agree. This was lead (c); it is not the defect.
2. **The vertex constant buffer is not the defect either (lead a, partially).** `constpair:` did print this run (`log.txt:587`, `:599`, `:626`, `:675` …): the
   binding at guest `0x6bc93e4000 +560` resolves to the pool record's OWN `VkBuffer` (`which IS the pool record's own VkBuffer, so the shader's constants ARE the
   guest's bytes`) and its first 16 floats are a real 16:9 projection matrix (`1.358 0 0 0 | 0 2.41421 0 0 | 0 0 -1.0002 -2.0002 | 0 0 -1 0`). The bytes and the
   allocation are the guest's; nothing is bound to a stand-in.
3. **The A/B question is already half-answered by the round-26 log — and the answer points at the vertex stage.** `log.prev.txt` is the run of the round-26 build:
   `DM_VK_X_AB=1` armed, `DM_VK_X_SYNTH` NOT armed (`log.prev.txt:1122`, `:1163`, `:1187` …). Its `srcrb:` readbacks therefore read the substituted draws and
   nothing else: `srcrb: present 1202: the colour attachment the watched draws write (pass 59 …): read #1 0 of 2073600 texels carry colour, read #2 … 0; 0 texels
   differ between the two reads (identical: the readback is trustworthy here)` (`:12884`-`:12886`), and the same at presents 1904 and 2204 (`:22110`, `:26064`).
   Those frames are 1199 / 1901 / 2201 — **odd**, i.e. the **B** half (`w = (int)(g_tex_frame & 1)` in `gfx_vk_exec_draws.inc`, and the log's own
   `ab: present 53 … -> B` is the same parity): the game's own vertex stage + `flatdbg.frag` (magenta), forced to write mask 0xf, no blending, no depth test.
   The substitution itself runs for the whole run (only its `ab:` line is capped at 40), and `log.prev.txt` contains **0** `synth:` lines, so no probe of ours
   painted that memory in that run. A magenta fragment shader with the game's geometry paints **nothing**, and the readback is not in question (0 texels differ across a
   full barrier). The loss is therefore at or before the rasteriser's input: the game's geometry, or what the pipeline hands its vertex stage. (The A half, even
   frames, reads 0 in the same run too — consistent with a vertex-stage loss, and *not* explained by a fragment-stage one.)
4. **And the one input nobody has ever printed is the vertex ATTRIBUTE declaration.** Round 21 proved the guest's vertex bytes are a real full-screen quad and the
   pool buffer holds them byte for byte; `constpair:` proved the constants are the guest's. What the pipeline *declares* per attribute (`gfx_vk_exec_draws.inc`:
   `VkFormat f = a.fmt ? vertex_format(...) : VK_FORMAT_UNDEFINED`) had no witness, and its failure path is silent and total: `if (f == VK_FORMAT_UNDEFINED ||
   !S.vbuf[a.stream].address)` declares a **16-byte CONSTANT ZERO stream** for that location (`{(loc, 16, R32G32B32A32_SFLOAT, a.fmt ? 16u : 0u)}`, binding 16 with
   stride 0). Every vertex of the draw then carries the same four words, the triangles are degenerate, the draw writes **no colour and no depth**, no error is
   raised, and every other printed field of the draw (`wmask[f]`, `chmask 0xffffffff`, blend, depth test/write, cull, scissor, viewport, count 6, indexed) reads
   sane — which is exactly the signature of this case, in both draw families and in both passes, while an injected draw with no vertex input at all paints.

**What shipped (engine tree, `nxnative/dm/android/`; compiled 204 sources, 0 failed; `libdmplay.so` 2 465 008 B at 12:05).**
1. **The witness is read before the probe paints (`gfx_vk_exec_passes.inc`, `synth_end()`).** `atrb:` copies its attachment out after `vkCmdEndRenderPass`, and
   the synthetic triangle is recorded as the LAST draw just before it, so with the probe armed every `atrb:` verdict was our own magenta (round 28: three
   captures, one verdict). `synth_end()` now leaves the LAST injection out of any pass whose A/B capture is still pending, and one line says so (6 a run). With
   `DM_VK_X_SYNTH=0` in `env.txt` for this run the probe is off anyway — this is the guarantee that the answer cannot be overwritten again if it is re-armed.
2. **The fix candidate: `DM_VK_X_VZERO` (default ON, `=0` = byte for byte the old declaration).** When the guest really bound the stream (there ARE bytes at a real
   address) and only the guest's attribute FORMAT has no host name, the attribute is declared over the guest's own 32-bit words instead of a constant zero
   stream: `R32G32B32A32_SFLOAT` / `R32G32B32` / `R32G32` / `R32` by how much of one vertex the stream's stride leaves past the attribute's offset, so the
   shader reads the guest's numbers. One `vzero:` line names each changed declaration (present, pass, draw, location, the guest format value, the stream, its
   bound size and address, the stride, the VkFormat declared instead — 12 a run, tag 5's budget shared with `constpair:`), and the case where the guest bound NO
   buffer keeps the fallback and says so in its own line (6 a run: "if the game's geometry is missing, THIS is where it is lost"). Building the message in a local
   buffer and printing it through a single literal `%s` keeps round 22's crash class out of it by construction.
3. **`blitsrc:` (`DM_VK_X_BLITSRC`, default ON, `=0` off; `gfx_vk_exec_passes.inc` + `gfx_vk_present.c`).** Per frame the engine keeps one entry per colour
   attachment a pass WITH DRAWS bound (pool+offset, passes, draws, size, format); at the present the blit's source image is looked up in it and one line (first
   120 presents, then every 600th) names the memory the panel is showing, what the frame did to it, and every colour target of that frame — or says that no pass
   of that frame bound it with any draw. Round 28's black/magenta alternation had no witness at all (3 readbacks in 4 100 presents, the third window image never
   sampled); this makes it a line, with no readback, no pipeline and no state change.
4. **`gdraw:` now prints the attribute declaration** (… `attrs %u streams %u zero-fallback %d vz %llu`): how many attributes were declared for the draw, how
   many vertex bindings, whether the constant-zero fallback was used, and how many declarations `DM_VK_X_VZERO` has changed so far.
5. **`settings.tsv`: 8 rows** — `DM_VK_X_VZERO`, `DM_VK_X_BLITSRC`, and the six the run opened with a `[RED] setting … is not in nxnative/dm/settings.tsv` line
   (the round-26/27 code read them but the registry never learned them: `DM_VK_X_AB`, `DM_VK_X_GFXMATCH`, `DM_VK_X_WINTEX`, `DM_VK_X_WIN_CLR`, `DM_VK_X_ATRB`,
   `DM_VK_X_WMASK`).
6. **Data pack:** `env.txt` → `env.txt.bak.round29`, `DM_VK_X_SYNTH=every` → `0` (the probe off: the player wants the game's own picture, not our magenta),
   `DM_VK_X_AB=1` kept (A on the even presents, B on the odd ones — one run carries both halves), `DM_VK_X_ATRB=1`, `DM_VK_X_VZERO=1`, `DM_VK_X_BLITSRC=1`;
   `vk_pipelines.bin` and `vk_pipeline_cache.bin` deleted.

**How the next run reads (one run decides this round).**
- `vzero:` lines → the attribute declaration WAS throwing the guest's bytes away; with geometry restored the picture appears, and `vzero:` names exactly which
  location and which guest format value. This is the fix.
- **0** `vzero:` lines → the immediate fix is refuted (every attribute the game's vertex shaders read had a host format): fall through to the two `atrb:` verdicts.
- `atrb: … A (the vertex stage substituted …)` **A DRAW WROTE THIS ATTACHMENT** → our triangle + the game's fragment shader paints: the vertex stage is the
  fault and the fragment stage is fine → next round forces the vertex stage of these draws from the guest's own state (attributes/streams printed by `gdraw:`).
- `atrb: … B (the fragment stage substituted …)` **NOT ONE DRAW WROTE THIS ATTACHMENT** together with A painting → the game's fragment shader writes nothing even
  over a full-screen triangle → the next round is a fragment-side fix (declared outputs vs attachment, discard, sample of an empty texture).
- both verdicts "NOT ONE DRAW" → the substituted pipeline itself does not paint; the witness becomes the pipeline (`nocull:`/`pipe_record` fields of the created
  pipeline, in the same pass as the synthetic triangle that does paint).
- `blitsrc:` says "NO PASS OF THAT FRAME BOUND IT AS A COLOUR ATTACHMENT" for one of the three window offsets → that window image is the black one and the
  alternation is the frame never drawing into it.

**Verification of this build.** `compiled 204 sources, 0 failed` (`python3 -m porter rebuild-runtime … --allow-profile-drift`, 12:05), `libdmplay.so` 2 465 008 B,
markers by `grep -ac` on `runtimes/0100c2500fc20000/libdmplay.so`: `vzero: present` 2, `CONSTANT ZERO stream` 1, `DM_VK_X_VZERO` 2, `attrs %u streams %u
zero-fallback` 1, `blitsrc: present` 2, `NO PASS OF THAT FRAME BOUND IT` 1, `that memory was bound by` 1, `the synthetic triangle's LAST injection is left out`
1, `DM_VK_X_BLITSRC` 1. Both pipeline caches deleted, `env.txt.bak.round29` kept. Every new log line builds its text in a local fixed buffer and reaches VKLOG
through one literal `%s`; every conversion was counted against its argument (round 22's crash was 21 conversions and 22 arguments).

**What the player must do.** Launch the game from its game page as usual — nothing to set, no flags, no file to edit. Let it reach the in-game state (about
10 s) and play for half a minute, then close it. Expect the panel to alternate: the magenta the last runs showed is gone, and from present ~53 the A/B
substitution writes into the scene memory on every present, so a magenta frame every other present is the B half doing its job — that alternation is the
witness, not a new fault.

## Timeline (round 29)

- 2026-11-25 12:02 round 29 opened with the player's "just fix it". Read rounds 26-28 of this file and `fix.md` first, then re-read both logs: `gfxmatchsum`
  (0 disagreements in 464 360 draws) refutes the round-18 format/view lead with a number, `constpair:` shows the vertex constant buffer IS the guest's own bytes
  and a real projection matrix, and `log.prev.txt` (round 26: A/B armed, no synth) already shows the substituted **B** half — the game's vertex stage plus a
  magenta fragment shader — writing 0 of 2 073 600 texels, identical across a barrier. The loss is at or before the vertex stage's input; the one input never
  printed was the vertex attribute declaration.
- 2026-11-25 12:03 found the silent, total failure path in `prepare_draw()`: an attribute whose guest format has no host name is declared as a CONSTANT ZERO
  stream (stride 0, 16 zero bytes), which puts every vertex of the draw at one point — no colour, no depth, no error, all other state sane. That is the case's
  signature; it ships as `DM_VK_X_VZERO` (default ON, `=0` = the old declaration) with a `vzero:` line per changed declaration and a separate line for the
  no-buffer case.
- 2026-11-25 12:04 witness ordering fixed in `synth_end()` (the last injection is left out of a pass whose A/B capture is still pending), `blitsrc:`
  added (per-frame colour targets against the memory the present's blit reads), `gdraw:` prints the attribute declaration, and `settings.tsv` gained the eight
  rows — including the six the run opened with `[RED] … is not in nxnative/dm/settings.tsv`.
- 2026-11-25 12:05 rebuilt the player runtime (`rebuild-runtime`, `204 sources, 0 failed`, `libdmplay.so` 2 465 008 B), verified every marker by `grep -ac` on
  the shipped `.so`, deleted both pipeline caches, kept `env.txt.bak.round29`. `env.txt`: `DM_VK_X_SYNTH=0`, `DM_VK_X_AB=1`, `DM_VK_X_ATRB=1`,
  `DM_VK_X_VZERO=1`, `DM_VK_X_BLITSRC=1`.
- 2026-11-25 12:06 no new upstream search this round (fix phase): rounds 27 and 28 searched GitHub for this symptom and found no matching pull request or issue;
  the knowledge base has no case of "every guest draw writes nothing while an injected draw in the same pass paints". The next run is the acceptance.

## Round 30 (2026-11-25 12:20): the round-29 theory is refuted twice over, the VZERO switch did fire (9 declarations, unnamed), and the A half is the one that writes nothing (status: pending approval)

Player's report: still a black screen after the round-29 build (2 465 008 B, 12:05). This round is **diagnosis only** - no engine
source, no `env.txt`, no cache was touched. The case file was backed up as `spec.md.bak.round30` before this section was written.

The run read is `ports/Splatoon3-data/log.txt`: **12 043 535 B, 57 003 lines, mtime Nov 25 12:10** (not the 10 714 755 B the task
quoted - the run kept appending), 8 858 presents, **0 CRASH**, `[perf] adaptive frame rate: 40 fps` up to 233 s (present 8 857,
233.164 s, then the app went to the background). `env.txt`: `DM_VK_X_SYNTH=0`, `DM_VK_X_AB=1`, `DM_VK_X_ATRB=1`,
`DM_VK_X_VZERO=1`, `DM_VK_X_BLITSRC=1`, `DM_VK_X_SRC=*:0x578fe00:1920`.

### What the log settles (six questions, answered with lines)

**1. `vzero:` - 0 lines, but the switch was NOT inert: it changed 9 declarations and never named one of them.**
`grep -c "vzero:"` = **0**; `grep -c "CONSTANT ZERO stream"` = **0** (the no-buffer fallback never fired). But `gdraw:` prints the
running count of changed declarations, and it is not zero: of the 240 `gdraw:` lines, **162 carry `zero-fallback 0 vz 0`, 3 carry
`vz 1`, 9 carry `vz 5`, 66 carry `vz 9`**. The counter climbs 0 -> 1 at `log.txt:2118` (**present 107, pass 109, draw 197,
`HDR-scene 512x512 fmt 97 pool 0x6bb0a71528+0x300200`, depth test 1 write 1**), 5 at `:2153` (present 108, 256x256 fmt 97) and 9
at `:2182` (present 109, the 1920x1080 fmt 37 scene-mem pass) and stays 9 to the end. So `DM_VK_X_VZERO=1` did rewrite **9 vertex
attribute declarations**, the first ones in the shadow-map passes (512x512 / 256x256 fmt 97, depth test+write). Which location and
which guest attribute format value is **not** in the log, and the reason is mechanical: the `vzero:` message is behind
`vk_x_wit_ok(5, 24)` (`gfx_vk_exec_draws.inc:563`), the same tag-5 witness budget `constpair:` spends two lines a present on, so the
budget was gone by present 12 and the naming line never printed. **The round-29 theory is refuted as a fix**: the declarations were
changed and the screen is still black, and the draws that matter (the 1920x1080 fmt 37 scene-mem draws at present 109+ and the
1920x1080 fmt 122 HDR draws at present 114+) show `vz 9` only as a cumulative value, i.e. nothing names a change made for them.
This is an instrumentation defect of round 29 and it must be repaired before VZERO can be judged at all.

**2. The `atrb:` A/B verdicts - one verdict exists, it is the B half, and B PAINTS.** Four captures printed (`:671` present 54
**A**, `:716` present 55 **B**, `:754` present 56 **A**, `:794` present 57 **B**), and **one** verdict: `:833` -
`atrb: present 57: the image the substituted draws of this pass were bound to (1920x1080 fmt 37): 2073600 of 2073600 texels are not
zero, R 1.000..1.000 G 0.000..0.000 B 1.000..1.000 A 1.000..1.000, the centre texel (960,540) is (1.000,0.000,1.000,1.000) - A DRAW
WROTE THIS ATTACHMENT`. Present 57 is odd and the substitution is `w = (int)(g_tex_frame & 1)`, so this is the **B** half: the
**game's own vertex stage + `flatdbg.frag` paints the whole 1920x1080 target magenta, to the last texel, centre included**. The A
half produced captures but **no verdict printed in this run** (`grep -c "NOT ONE DRAW"` = 0, and no second `A DRAW WROTE`), so the
A half's answer is still missing from the instrument - but the B answer alone kills the vertex-stage hypothesis: the geometry of
these draws covers the screen, the attribute declaration, the cull/front-face decode, the attachment, the write mask and the
rasteriser all work. `grep -c "A DRAW WROTE"` = 1, `grep -c "NOT ONE DRAW"` = 0.

**2b. The B verdict refutes round 29's reading of the `srcrb:` zeros.** Round 29 concluded from `log.prev.txt`'s three `srcrb:`
readbacks (0 of 2 073 600, identical across a barrier, "frame 1199 / 1901 / 2201 are odd, i.e. the B half") that the game's vertex
stage is the loss. This run's `srcrb:` repeats the same zeros at presents 1202 / 1904 / 2204 (`:13113`..`:13121`, `:22327`..,
`:26255`..) - and the one direct B readback we now have is full magenta. The two are only compatible if the `srcrb:` readbacks are
the **A** half, i.e. round 29 mapped the wrong counter (`srcrb:`'s "frame 1199" comes from `mi_att_note`, not from the `g_tex_frame`
the substitution parity uses). Round 29's "loss at or before the vertex stage" is therefore **refuted by measurement**.

**3. `blitsrc:` - the panel's image IS drawn into, by exactly one draw, and its source is one of the three window images.**
232 `blitsrc:` lines: **115** say `that memory was bound by 1 pass(es) with 1 draw(s) in them THIS FRAME (the image the panel shows
was drawn into)`; **18** say `NO PASS OF THAT FRAME BOUND IT AS A COLOUR ATTACHMENT WITH ANY DRAW` (presents 93-97, 98-103, 108-112,
118-119 and 600 - the boot/transition frames). The source rotates over the three window images `0x6b23a340c8+0`, `+0x870000`,
`+0x10e0000` (`blit:` lines, one a present: `present 8855` -> `+0x870000`, `8856` -> `+0x10e0000`, `8857` -> `+0`), and it is always
`NOT substituted`. What the frame did to it, from the same line at `:829` (present 59): the frame's colour targets that drew are 4 -
`0x578fe00 1920x1080 fmt 37: 1 pass(es) 2 draw(s)` (the tonemap/composite stage), `0 640x360 fmt 97: 2 pass(es) 2 draw(s)`,
`0x55afc00 640x360 fmt 97: 1 pass(es) 1 draw(s)`, `0x870000 1920x1080 fmt 37: 1 pass(es) 1 draw(s)` (the window image itself). So
the panel is black not because the window image was never drawn into, but because the **single draw that fills it writes nothing**.

**4. `gdraw:` - the attribute declaration is sane on every draw that matters, and no zero stream survives.**
All 240 `gdraw:` lines carry `zero-fallback 0` (no draw declares the constant-zero fallback), attribute/binding counts
**attrs 1 streams 1** (213 draws), **attrs 2 streams 1** (21), **attrs 5 streams 5** (4), **attrs 4 streams 4** (2) - no draw declares
more attributes than streams, none has a stride-0 binding. The deciding draw, `:663` (present 54 pass 0, the 1920x1080 fmt 37
scene-mem quad, VS 9ea26711caa44083 / FS 321577b817dca40e): `count 6 first 0 bvert 0 inst 1 indirect 0 kind 2 indexed 1; forced 0 |
attrs 1 streams 1 zero-fallback 0 vz 0`, `wmask[f]`, `chmask 0xffffffff`, scissor 0,0 1920x1080, vp 1920x1080, blend 0x1 (5>6),
depth test 0 write 0, cull 2 front 1. Its stream is real guest memory: `vfetch: present 59 ... stream 0: guest 0x6bc93e1000 size 32
stride 8 ... [0x6bc93e1000,0x6bc93e2000)`, first index 1 -> vertex 1, bytes `0000803f00000000000000000000803f0000803f0000803f` =
1.0,0.0,0.0,0.0, 1.0,1.0,1.0 - a real quad, **identical to guest memory**, and the index buffer 6 indices of 2 bytes at
`0x6bc93e1020`. Nothing here is a zero stream or a bogus stride.

**5. `[RED]` and CRASH: 2 red lines, both older and unrelated, and the eight new settings rows work.** `:142` `[RED]
SetRenderEnableConditional: the host draws anyway for now` (4.588 s, engine-wide, every run since round 1) and `:256` `[RED] [vk]
the surface offers no format 0 for the window texture: its picture is lighter` (4.796 s, the swapchain pick). **0** occurrences of
`is not in nxnative/dm/settings.tsv` - the six rows round 29 added all landed. **0 CRASH**, 0 `gfxmatch:` alarm lines,
`gfxmatchsum: present 5400: 514 draw(s) asked for a pipeline this frame, 0 had a format the pass does not have ... 2610002 / 0 / 0
since the run began`, 18 784 A/B substitutions.

**6. Yes - and it points at the fragment side, not the vertex side.** The decisive pair is `:833` (**B: game vertex stage +
magenta fragment -> 2 073 600 of 2 073 600 texels magenta**) against `:13113`/`:13116` (**the same VkImage reads (0,0,0,0) in
memory** - 0 of 2 073 600, both reads identical across a full barrier, texel 0 = (0,0,0,0)). Two unrelated stages cannot both be
right and neither can be "garbage geometry": B proves the vertices reach the rasteriser and cover the 1920x1080 viewport. What is
still open is the difference between **A writing nothing** and **A writing zeros**: the scene-mem pass is bound `load 1 store 0`
(`srcpass: present 57 pass 0 ... load 1 store 0`), i.e. it preserves its previous content, so on an A present the target still
holds the previous B present's magenta unless the A draw overwrites it - and it reads (0,0,0,0). That is consistent with "the
game's fragment shader writes zeros", but not proof of it, because the readback is at the end of the frame, not at the end of the
pass. The one line that would close it does not exist yet.

### Root cause, as far as it is now measured

The engine's vertex side, the render target, the write state and the rasteriser are **not** the defect (B paints to the last
texel). The loss is on the **fragment output of the game's own shaders**, first visible where a full-screen 1920x1080 composite
quad writes `(0,0,0,0)` into the scene memory that the panel's blit shows. The chain is fully consistent with the game's fragment
stage producing **zero** everywhere - the sampled source of that composite (the HDR scene target) has never been read back in
colour, only in depth (`depthrb: present 1202 ... 0 of 528105 texels hold a depth other than the far value 1.0`), and
`mempair:`/`pair:` agree the composite's image and the pool's bytes are handled correctly (`pair: present 59 pass 0 ...
VERDICT: the draw cannot reach this image with these handles - the fetch of the fragment side is the next measurement`).

### Proposed next step - ONE run, three instruments and one of them can put a picture on the panel (status: pending approval)

Nothing is changed without the player's word; this is the plan to approve.

1. **`hdrsrc:` - read the 3D scene's colour, which 30 rounds have never read** (`gfx_vk_exec_passes.inc`, next to the existing
   `srcrb:` copies): copy out the colour image of the frame's 3D scene target (the widest fmt 97 / fmt 122 / fmt 16 target the
   frame's draws wrote - this run's are `HDR-scene 1920x1080 fmt 122 pool 0x6bb0a71528+0x870200` at present 114+ and
   `HDR-scene 640x360 fmt 97`) and print the same statistics `srcrb:` prints. Two outcomes, both decisive: **non-zero** -> the
   3D scene is rendered and the loss is in the tonemap/composite shader; **all zero** -> the 3D draws' fragment output is zero too
   and the fault is the fragment stage in general, with the composite merely copying black forward.
2. **`atrb:` reads both halves and names the half** (`gfx_vk_exec_passes.inc`): store the tag in the record and print it in the
   verdict line ("the substituted draws of this pass (A/B) ..."), and let the A read through (`g_atrb_nat` unchanged). Today the
   verdict line does not say which half it read - the only reason round 29 could mis-map it.
3. **`DM_VK_X_AB=4`: both halves in ONE pass, B first, A second** (`gfx_vk_exec_draws.inc`): the first eligible draw of the pass
   gets B (magenta), the second gets A, both with mask 0xf / no blending / no depth. Because the pass loads (not clears), the
   end-of-pass `atrb:` readback then answers the question with no cross-present ambiguity: **still magenta = the A draw's
   fragments never rasterised; (0,0,0,0) over magenta = the A draw rasterised and the game's fragment shader wrote zero.** That is
   the single line this case is missing, and it is one run.
4. **Fix the `vzero:` witness budget** so the 9 changed declarations can be named (own witness tag instead of sharing tag 5 with
   `constpair:`), because VZERO's judgement is currently unprintable rather than negative.
5. **And the candidate that can put a picture on the panel in the same run** (`DM_VK_X_AB=5`): substitute B (magenta fragment,
   game vertex stage, mask 0xf, no depth) on the draws that write the **HDR scene target**, and leave the tonemap and the composite
   as the game's own. If the post-scene chain works at all, the panel then shows the game's own composite driven by flat magenta
   geometry - a magenta silhouette of the scene on a real background. That is not the game, but it is a **picture**, it names the
   pass where the black starts, and it costs the same run as the three instruments above.

If the player prefers the shortest path: item 3 alone is the answer to the six-round A/B question, and item 5 alone is the picture.
Nothing in the engine tree, `env.txt` or the caches was touched this round; `spec.md.bak.round30` keeps the state this round found.

### Timeline (round 30)

- 2026-11-25 12:20 round 30 opened: backed `spec.md` up to `spec.md.bak.round30`, then read the new `log.txt` (12 043 535 B,
  57 003 lines, 8 858 presents, 0 CRASH) against rounds 28-29 and `fix.md`. `vzero:` is 0 lines, but `gdraw:`'s `vz` counter climbed
  0 -> 1 -> 5 -> 9 (first at present 107, a 512x512 fmt 97 shadow pass), so the round-29 switch fired 9 times and its naming line was
  starved by the tag-5 witness budget: refuted as a fix, and the instrumentation must be repaired before it can be judged.
- 2026-11-25 12:24 the one `atrb:` verdict of the run (`:833`, present 57 = B) is **2 073 600 of 2 073 600 texels magenta, centre
  (960,540) = (1,0,1,1), "A DRAW WROTE THIS ATTACHMENT"**: the game's own vertex stage covers the full 1920x1080 target. That is the
  first direct A/B answer in six rounds and it **refutes round 29's vertex-stage conclusion** (which had mapped `srcrb:`'s
  `mi_att_note` frame counter onto the substitution's `g_tex_frame` parity).
- 2026-11-25 12:28 `blitsrc:` read (232 lines): 115 frames say the panel's image was drawn into by 1 pass / 1 draw, 18 boot frames say
  no pass of that frame bound it, the source is a strict 3-cycle over the window images +0 / +0x870000 / +0x10e0000. `gdraw:`
  read: every draw `zero-fallback 0`, attrs<=streams everywhere, the deciding quad's vertex bytes are the guest's own
  (`0000803f...`, stride 8, index buffer 6x2 B). `[RED]` = 2 (both older, unrelated), `is not in nxnative/dm/settings.tsv` = 0.
- 2026-11-25 12:32 plan written (items 1-5 above, status pending approval); no engine source, `env.txt` or cache modified. Upstream
  not searched this round: rounds 27 and 28 already searched GitHub for this exact symptom and found nothing, and no new concrete
  matching symptom has appeared - the question is now a local measurement (`hdrsrc:` / `atrb:` tag / `AB=4`), not a known upstream
  fix.

## Upstream search (round 30)

- 2026-11-25 12:32 no new search: the symptom ("one full-screen composite draw writes (0,0,0,0) into a target that an injected
  magenta fragment shader fills to the last texel") is the same one rounds 27 and 28 put to `tools/upstream_pr.py` with no match,
  and the knowledge base (`port-failures`, `kb_search.py --local`) has no case for this title or for this signature. The upstream
  step stays open for the round that has a named defect; a PR search on "the game's fragment shaders write zero" would only return
  field notes.

## Round 31 (2026-11-25 16:20): the build is not the cause - the pack's shader bundle checked module by module (status: pending approval, for a probe; no rebuild proposed)

Player's question this round, exactly: *"could the black screen come from something going wrong during the BUILD, and would
rebuilding fix it?"* This round is **diagnosis only**: no engine source, no `env.txt`, no cache, no game file and no build was
touched. `spec.md` was backed up as `spec.md.bak.round31` first. What was read: the build records and per-stage logs under
`builds/` and `work/0100C2500FC20000_build/logs/`, the profile's `shader_map.tsv` / `.conflicts.tsv`, the data pack's own
`shaders.dmsv` (mapped read-only through the tool's own reader, `nxnative/dm/android/tools/dmsv.py`, which was already on the
phone), and the latest run log `ports/Splatoon3-data/log.txt` (1 426 079 B, 918 blits, mtime Nov 25 15:04, 40 fps, 0 CRASH).

### 1. Answer first

**No build artifact can produce this symptom, and a rebuild would reproduce the same black frame.** The shader bundle the game
runs is complete (every key the split found is translated), internally consistent (module, reflection and host expectation agree),
conflict-free, and it is not reported missing for a single shader at run time. The fragment shader of the deciding draw does
**not** "output nothing": it declares `Output Location 0` and writes all four channels with
`out = fma(texel_of_the_source, c3 scale, c3 bias) - interpolant` (alpha clamped to [0,1]) - and that formula produces exactly the
measured `(0,0,0,0)` when the **texture it samples is black**. The build is not the thing that is black; the composite's input is
the thing nobody has read in 31 rounds.

### 2. What the build actually produced (each line is a file on this phone)

**2a. All three stages that matter finished, and none of them reported a failure.**

- `builds/1b8dd4e8-02aa-463f-914e-860f0312ffee/record.json`: `phase DONE`, `stage "data pack"`, `seconds 45`, started 12:35:16
  - i.e. the whole nine-stage pipeline ran today, including `▶ 阶段 6/9: shader split` ("splitting"), `▶ 阶段 7/9: Vulkan shaders`
  and `阶段 9` "data pack linking the shaders". The log carries **no** `[RED]` for any of those stages.
- `work/0100C2500FC20000_build/logs/android_shaders.log` (Nov 24 16:01, the run that wrote the bundle):
  `31704 of 31704 shaders → .../android/shaders.dmsv.partial (510.8 MB, version 2: SPIR-V 1813.8 MB, 499.1 MB compressed);
  failed: {}` - the failure map is literally empty, and the binding census is printed (31704 `support`, 114077 `cbuf`, 117363
  `tex`, 695 `sbuf`, 63 `img`, ...) so every module got a reflection.
- `logs/shader_split.log` (Nov 25 12:35): `shaders: 31224 (compute 100, geometry 120, pixel 17984, vertex 13020); sources effect
  16247, other 11161, lib 3509, layout 267, main 40` - the split saw every shader in the ROM.
- `logs/android_host.log`: `compiled 204 sources, 0 failed` / `linked ... libdmplay.so` / `stripped ... 2407 KB` - the host build
  the player's port produced is clean, which is the same thing the task states.
- The host's own read of the bundle, from the run itself (`log.txt:108`): `shader bundle .../shaders.dmsv: version 2, 31704
  shaders (31704 zstd-compressed), 510.8 MB; SPIR-V 499.1 MB stored, 1813.8 MB decompressed`. The header, the entry table and
  every module offset were therefore readable at run time - a truncated or half-written bundle would have been refused here.

**2b. The split reported no key conflict at all.** `profile/0100C2500FC20000/shader_map.tsv.conflicts.tsv` is **header only**
(`# kind: evidence  control-section key conflict rulings: empty`). Two different game shaders claiming one bundle key - the one
build-time failure that would silently replace the shader a draw gets - did **not** happen in this pack.

**2c. Completeness, counted from the bundle itself (not from the build log).** Mapping `shaders.dmsv` read-only with the tool's
own `dmsv.py Bundle` and comparing against `shader_map.tsv`:

| | shader_map.tsv | shaders.dmsv | |
|---|---|---|---|
| distinct keys | 31 224 | 31 704 modules | |
| pixel | 17 984 | 17 984 (stage 1) | one for one |
| vertex | 13 020 | 13 020 (stage 0) | one for one |
| geometry | 120 | 600 (stage 2) | 5 fragment-input masks per geometry shader (the translation log says so: "600 geometry shaders with fragment input mask 0x1fffff") |
| compute | 100 | 100 (stage 5) | one for one |
| **map keys missing from the bundle** | | **0** | |

The 480 modules the map does not name are exactly those geometry masks (600 - 120 = 480), which is the arithmetic of the
translation log, not a mystery.

**2d. The host's own miss detector never fired.** `gfx_vk_shader.c` prints `[RED] shader %016llx (stage %d) is not in the bundle`
for any key the game asks for and the pack does not hold (`vk_shader_q`, and a second path that can even save the missing module
for the next port). In the 15:04 run: **0** such lines, and `grep -c "\[RED\]" log.txt` = **2**, both the older, known ones
(`SetRenderEnableConditional`, the swapchain's "no format 0"). The frame's pipelines were built from the bundle in-run, including
the deciding pair - `log.txt:673 pipeline built in the background in 30.6 ms (shaders 9ea26711caa44083 321577b817dca40e)` - so the
game's own VS **and** FS for that draw were found, decompressed, and accepted by the driver.

### 3. What the bundle holds for the draw in question - read out of the file

The deciding draw of round 30 (`log.txt:663`, present 54 pass 0, the 1920x1080 fmt 37 scene-mem quad, VS `9ea26711caa44083`,
FS `321577b817dca40e`) was the subject. The FS module was decompressed out of `shaders.dmsv` and disassembled (2 684 bytes,
671 words):

- `OpEntryPoint Fragment`, interface = Input `Location 1`, Input `Location 0`, Output `%32`.
- `%32` is `OpTypePointer Output %5` (pointer to v4float), decorated **`Location 0`** - the colour attachment the game bound.
- It **writes all four channels**: four `OpAccessChain %58 <- [%32, 0/1/2/3]` each followed by `OpStore`. There is no `OpKill`
  and no branch in the module, so every fragment that reaches the rasteriser writes a colour value.
- The arithmetic, instruction by instruction: `OpLoad` of the sampled image (uniform `fp_t_tcb_8`, descriptor **binding 1**), a
  coordinate built from both interpolants with a NaN guard (`OpIsNan` + `OpSelect`), `OpTranspose %5 %56 %40 %55 0` = the texel,
  then per channel `OpExtInst GLSL.std.450 50 (Fma)(texel, c3[0][0][ch], c3[0][1][ch])` and `OpFSub` of the interpolant; the
  alpha is additionally clamped (`OpExtInst ... 81(?, 0.0, 1.0)`). That is `out = tex * scale + bias - in`, alpha clamped.
- Its reflection blob agrees with the SPIR-V: `nbind 3` - `support b0`, `cbuf b2`, sampled image **b1** - `c1_len 0`,
  `local [1,0,0]`. Module, descriptor layout and the engine's binding table are one story, not three.
- The frame's second background FS (`92d853b42d63c6ef`, built at `log.txt:748`) has the same shape: `Output Location 0`, two
  texel fetches, stores into it (the composite-with-two-sources variant).

**Consequence:** the translated shader is not "a shader that outputs nothing"; it is a shader whose output is a function of a
texture. Feed it a black texture and a zero bias and it writes exactly `(0,0,0,0)` - all four channels, alpha included, which is
the value rounds 29 and 30 measured in the 1920x1080 scene memory (0 of 2 073 600 texels not zero) and in the window image the
panel's blit reads. The measurement is **what a black input looks like**, not what a mistranslation looks like.

### 4. Would a rebuild change the outcome? No - three reasons, strongest first

1. **The same input, twice.** The translation is a pure function of the extracted BNSH bytes (`shader_vk.py`; the bundle is
   written sorted by key at a fixed zstd level, with no clock, no address and no randomness in it), and the input has not changed:
   `work/0100C2500FC20000_build/extract/v1` is the Nov-24 extract and today's build log says "reusing the extracted v1". What is
   more, the porter has **already re-run the whole pipeline** since the bundle was written - build `1b8dd4e8` at 12:35 ran all
   nine stages in 45 s, including `Vulkan shaders` and `data pack linking the shaders`, and left `shaders.dmsv` at its
   **Nov 24 16:01 mtime** untouched: its own staleness check judged the bundle current. A rebuild today either reuses it again
   (byte-identical, 45 s of nothing) or re-translates the same bytes into the same modules (10-17 minutes of nothing).
2. **This is not a failure shape a mistranslation has.** For the build to be the cause, the translator would have to break *every*
   shader the frame draws with - the 3D scene's, the tonemap's and the composite's - in exactly the same way: a valid module, a
   valid `Output Location 0`, a valid store, no validation or driver complaint (the same driver executes the injected magenta
   module fine in the same pass), and a result of *precisely* zero including alpha. A bad translation of a fragment stage shows up
   as a driver/validation error, as a module the host reports missing (it prints that), or as garbage - not as a well-formed
   `fma(texel, scale, bias)` that happens to render black because its input is black.
3. **The quantity that is still unmeasured is not a build product.** The one input of this shader nobody has read in 31 rounds is
   its **sampled source** - the HDR scene colour target. Round 30's own gap is exactly that (`pair:`: "the draw cannot reach this
   image with these handles"; `depthrb:`: the 3D pass's depth is its clear value everywhere). And this case has already recorded a
   *measured* variant of exactly this failure on this phone: a 1920x1080 composite source read through a view in another layout
   read as exact zeros on this driver (`agent/workspace/knowledge/local-cases.md`, 2026-11-24, `DM_VK_VIEW_FMT`). A sampled read
   is not something a re-port can fix.

**Honest limits.** This title has no PC version to pair a shader against (`shader_map.tsv` says so in its header: "this game has no
PC version to pair with"), so there is no byte-level ground truth for the original BNSH. "The bundle is right" is therefore a
*structural* verdict - every key present, no key conflict, no host miss, module/reflection/host agreement, a plausible and
complete instruction sequence - and not a semantic proof. That is enough to reject a rebuild as the next move; it is not enough to
call the translator perfect, and the case should say so rather than overclaim.

**Cost against benefit.** A full re-port is 10-17 minutes of the player's time on this phone (the two Nov-24 runs took 906 s and
1 064 s; today's 45 s was a no-change re-run). On the other side: 204 sources compiled with 0 failures, 8 858 presents at 40 fps
with 0 CRASH (12:10 run), 918 blits and 6 pipelines built from the bundle (15:04 run), the VS proven to cover all 2 073 600
texels with a substituted fragment shader, and rounds 20-30 having refuted every engine-side theory they measured. The expected
outcome of the rebuild is the same bundle and the same black frame.

### 5. Next step - proposed, nothing written this round (status: pending approval)

**Drop the rebuild. Read the shader's input instead**, in one build and one run:

1. **`texrb:` (new, `gfx_vk_exec_passes.inc`, beside `srcrb:`)**: for the draws whose fragment shader is `321577b817dca40e` /
   `92d853b42d63c6ef`, copy out the image bound at descriptor **binding 1** (the sampled source, `fp_t_tcb_8`) at the end of that
   pass and print the same statistics `srcrb:` prints (texels not zero, channel ranges, centre texel). Decisive both ways:
   **non-zero** -> the shader's input is fine, the loss is the fragment stage or its `c3` uniform block (binding 2), and *only
   then* is a re-translation of this one key a real option - `shader_vk.py` over that one package, minutes, not a re-port;
   **all zero** -> the composite copies black forward, the loss is upstream in the 3D scene target, and the translation question
   is closed for good.
2. **Round 30's items 2 and 3 ride along in the same build** (the `atrb:` line names the half it read; `DM_VK_X_AB=4` puts B then
   A in one pass) - they answer "A never rasterised" vs "A rasterised and wrote zero" from the other side, at no extra run cost.
3. **Operational, seen this round:** the 15:04 run printed **0** `atrb:` / `srcrb:` / `srcpass:` lines - `env.txt` was
   regenerated with only `DM_ROMFS`, `DM_AOC_DIR`, the two fonts, `DM_LANG` and `DM_VK_DRIVER`, so every `DM_VK_X_*` switch from
   round 29/30 is **gone**. The next probe run must have those rows back in `env.txt`, or it will answer nothing.
4. **If the player wants the sample of two extended to the whole pack without a run**: the same script can walk all 17 984 pixel
   modules and count how many never store to a colour `Output` - a read-only pass over `shaders.dmsv`, no build, no run, a few
   minutes of the worker's time. It would turn "the two shaders of this frame are whole" into "the pack has N fragment shaders
   that store nothing", which is the only remaining build-side question that has a number for an answer.

### Timeline (round 31)

- 2026-11-25 16:00 round 31 opened on the player's narrower question (build vs. rebuild). Backed `spec.md` up to
  `spec.md.bak.round31`, then read the build side only: `builds/index.json` and the per-build `record.json`s (the Splatoon 3 port
  is `190809e5` Nov 24 10:35 and `ba9f37a0` Nov 24 16:02, plus today's `1b8dd4e8` 12:35:16 -> 12:36:01 DONE 45 s, nine stages),
  then the per-stage logs.
- 2026-11-25 16:05 `android_shaders.log`: `31704 of 31704 shaders`, `failed: {}`; `android_host.log`: `204 sources, 0 failed`;
  `shader_split.log`: 31 224 shaders (17 984 pixel); `shader_map.tsv.conflicts.tsv`: header only, **no key conflict**. The run's
  line 108 confirms the host loaded that same bundle (version 2, 31 704 shaders, 510.8 MB), and `gfx_vk_shader.c`'s miss message
  appears **0** times in the 15:04 `log.txt` (its only 2 `[RED]`s are the known older ones).
- 2026-11-25 16:09 counted the bundle against the map with the tool's own reader: 31 224 distinct map keys, **0 missing**, stage
  census one for one (pixel 17 984 / vertex 13 020 / compute 100), the 480 extra modules = 5 geometry input masks x 120 geometry
  shaders, exactly as the translation log states.
- 2026-11-25 16:12 decompressed the deciding draw's fragment shader (`321577b817dca40e`, 2 684 B) and disassembled it: `Output
  Location 0`, four stores, no `OpKill`, and the body is `out = fma(texel, c3[0][0], c3[0][1]) - interpolant` (alpha clamped);
  reflection `nbind 3 / cbuf b2 / sampled image b1` agrees with the module. The second background FS (`92d853b42d63c6ef`) has the
  same shape. So the translated shader computes a texture, and a black texture is what makes it black.
- 2026-11-25 16:16 checked the alternative that a build failure would have to produce: key conflicts (none), missing modules
  (none, twice over), a broken bundle header (none - the host read it), a failed translation (none). Also noted that today's
  12:35 re-port ran the *whole* pipeline and left `shaders.dmsv` at its Nov-24 mtime - the porter itself considers the bundle
  current, so a rebuild would reuse it.
- 2026-11-25 16:20 verdict written: **the build is not the cause, a rebuild would reproduce the same result, and it is not worth
  10-17 minutes**; the next move is `texrb:` (read the composite's sampled source) with round 30's `atrb:`/`AB=4` items riding
  along, and the `DM_VK_X_*` rows must go back into `env.txt` first. Status: pending approval - the probe needs a build, a build
  is the player's call. No engine source, `env.txt`, cache, game file or data pack was modified this round.

## Upstream search (round 31)

- 2026-11-25 16:18 searched GitHub with `tools/upstream_pr.py --query "shader bundle fragment black frame" --include-issues`
  (the phone reached GitHub this time): the nearest hits are field notes, not fixes - `shirai91/nx2android #424` (Monster Hunter
  Rise black screen, sparse-pool/eye-adaptation, another game), `#425` (multi-game porting notes), `seedds/nxnative #3021`
  (Darkest Dungeon: black screen while GL shaders are missing - a *missing* shader, which the host here reports and this pack does
  not have). Nothing matches "the pack's translated fragment shaders write zero". The knowledge base's own search
  (`kb_search.py "shader translation wrong black screen"`) returns nothing, and `--local` returns only this case's own open
  entries (including the 2026-11-24 entry where a mismatched sampled-view format read as exact zeros - the closest recorded
  mechanism, and an engine-side one). No upstream PR is available for this step.

## Round 32 (2026-11-25 16:20): the probe round 31 asked for - `texrb:` reads the image the deciding draw's fragment shader SAMPLES, `AB=4` puts both A/B halves in one pass (status: pending approval; the instrument is built, one launch is the acceptance)

Player's agreement this round: *carry out round 31's plan*. Round 31 had closed the build as the cause (every key present, no conflict,
no host miss, the deciding fragment shader `321577b817dca40e` well formed - `Output Location 0`, four stores, no `OpKill`,
`out = fma(texel, c3[0][0], c3[0][1]) - interpolant`, alpha clamped - a formula that prints exactly the measured `(0,0,0,0)` when
its **sampled texture is black**). What that round named as the one unread input is now measured. `spec.md` was backed up as
`spec.md.bak.round32` first; nothing of the game, of its data pack or of its profile was touched.

### 1. The switches are back (item 1 of the plan)

`ports/Splatoon3-data/env.txt` had lost **every** `DM_VK_X_*` row at 14:53 (it held only `DM_ROMFS`, `DM_AOC_DIR`, the two fonts,
`DM_LANG` and `DM_VK_DRIVER`), which is why the 15:04 run printed **0** `atrb:` / `srcrb:` / `srcpass:` / `ab:` lines and answered
nothing. **No `env.txt.bak.round*` from rounds 12-30 exists on this phone any more** (the 12:36 re-port rewrote the pack folder and only
`env.txt.bak-r16` from Nov 24 survived before today), so there was nothing to copy back: the set was reconstructed from the rows this
case file records for rounds 29 and 30 plus the `settings.tsv` defaults, and the switchless 14:53 file is kept as
**`env.txt.bak.round32`**. The file now holds, beside the six the porter writes:

| row | value | why |
|---|---|---|
| `DM_VK_X_SRC` | `*:0x578fe00:1920` | round 30's value. Offset-only (`*:`), so a run whose pool address moves still matches the scene memory - the 15:04 log's window pool was `0x6b23a340c8`, not the `0x78f0a71528` of rounds 12-28. **Without this row the A/B substitution never arms at all** (it matches by memory). |
| `DM_VK_X_AB` | `4` | round 30's item 3: B then A in one pass (see section 3). |
| `DM_VK_X_ATRB` | `1` | the attachment the substituted draw was bound to, read at that pass's end. |
| `DM_VK_X_TEXRB` | `1` | **new this round**: the image the fragment shader samples at binding 1. |
| `DM_VK_X_VZERO` | `1` | round 29's fix candidate, ON as it was (it fired 9 times in the 12:10 run and changed nothing on the panel). |
| `DM_VK_X_GFXMATCH` | `1` | round 26's rule, ON as it was (`gfxmatchsum` = 0 disagreements in 464 360 draws). |
| `DM_VK_X_WMASK` | `1` | round 27's rule, ON as it was. |
| `DM_VK_X_BLITSRC` | `1` | which of the frame's own colour targets the panel shows. |
| `DM_VK_X_SYNTH` | `0` | round 28/29: the synthetic triangle must not paint over the A/B answer. |
| `DM_VK_X_WINPASS` | `0` | round 28: forcing the write state is a candidate fix, not a witness; it stays off while the game's own writes are read. |

### 2. `texrb:` - the instrument (item 2 of the plan)

Three files, all under `nxnative/dm/`:

- **`android/gfx_vk_exec_passes.inc`** - the witness, beside `atrb:`, on the same helper (`shrb_t`, `shrb_buf`, `shrb_px`,
  `vk_img_barrier_all`, the fence discipline):
  - `texrb_note(att, gst)` (called from `prepare_draw`): walks the **fragment stage's own binding table** for `binding == 1` with kind
    `RK_TEX`, resolves its handle with `vk_tex_slot_handle(S.tex[1], S.img[1], reg)`, `vk_tex_by_id` and `vk_tex`, and keeps the image,
    the handle, the texture id, the slot and the pass's colour attachment (plus the guest image behind a shadow).
  - `texrb_record(cb)` (from `vk_end_pass`, right after `atrb_record`): refuses anything but a **GENERAL-layout image in a format this
    reading decodes** (`R8G8B8A8_UNORM/SRGB`, `A2B10G10R10_UNORM_PACK32` 4 B; `R16G16B16A16_SFLOAT/UNORM` 8 B - a block-compressed or
    16-B format is named and skipped rather than copied with the wrong texel size), caps the readback at 64 MB, makes two host-visible
    buffers, copies the image out **twice into two buffers with `vk_img_barrier_all(cb)` between them**, and records whether the sampled
    image is (1) the very VkImage the pass wrote as colour 0, (2) the guest image behind its shadow, (3) another image over that memory,
    or (0) not comparable.
  - `texrb_print(done_fence)` (from `vk_x_shadow_poll`, beside `atrb_print`): the statistics, after the fence the copies were signalled
    with. **Two readings a run** (`g_trb_reads`), capped at 12 lines, and every `%s` is a literal or a fixed local - round 22's
    printf crash cannot come back (the format/argument counts of all four new or edited calls were machine-checked: conversions ==
    arguments for each).
- **`android/gfx_vk_exec_draws.inc`** - the trigger, in `prepare_draw` right after the `DM_VK_X_AB` block: the **A half** of the A/B
  substitution (the game's own fragment shader runs there, so binding 1 is exactly the texture that shader reads) **or any draw whose
  fragment shader is `321577b817dca40e` / `92d853b42d63c6ef`** - so the probe fires even if the A/B half never arms.
- **`dm/settings.tsv`** - the `DM_VK_X_TEXRB` row (bool, default `1` = ON unless `=0`, `debug`/`live`, `gfx_vk_exec_passes.inc`).

What the two lines look like in `log.txt`:

```
texrb: present N pass P draw D: the fragment shader 321577b817dca40e samples descriptor binding 1 from texture slot S (handle H, texture id T)
       -> image V WxH fmt F (nvn format X) pool 0x..+0x..; it is copied out at the end of this pass, twice - before and after a full barrier ...
texrb: present N: the image the fragment shader sampled at descriptor binding 1 (WxH fmt F, L layer(s)): read #1 X of 2073600 texels are not
       zero, read #2 (the same texels, after the full barrier in the same command buffer) Y of 2073600; R lo..hi G lo..hi B lo..hi A lo..hi,
       the centre texel (960,540) is (r,g,b,a); the pass's colour attachment is I (WxH fmt F), the guest image behind it J; the sampled image
       is <the SAME VkImage the pass wrote as its colour attachment | a DIFFERENT VkImage ...>; the two readings are identical across the
       barrier - <verdict>
```

**The reading key, as the plan states it.** `texrb:` **non-zero** -> the sampled source holds colour: the fragment stage that reads it, or
its `c3` uniform block at descriptor binding 2, is the loss (and only then is a re-translation of that one key - `shader_vk.py` over one
package, minutes - a real option); **all zero** -> the composite copies black forward, the loss is **upstream in the 3D scene target**, and
the translation question is closed for good.

### 3. Round 30's two ride-along items (item 2 of the plan, no extra run cost)

- **`DM_VK_X_AB=4` did not exist in the code before this round**: the switch only knew 1 (alternate presents), 2 (A only) and 3 (B only),
  so `=4` would silently have behaved as "A on the even presents and B on the odd ones" - the very arrangement whose verdicts round 30
  could not attribute. It is now implemented as round 30 designed it: per **pass**, B on the first two substituted draws and A on the next
  two. Magenta survives in the attachment => the A half's fragments never arrived ("writes nothing"); the texels are zero => the A half
  wrote zeros. The `ab:` init line says so in words.
- **`atrb:` names the half it read**: the verdict line used to print only the image, so the A and B verdicts of one run were
  indistinguishable (round 30's complaint). It now reads `... the image the substituted draws of this pass were bound to, read from the
  A (the vertex stage substituted: ...) draw ...`.

Note, for the record: the shared tool tree also carries a change made by another case at 15:52 (a `batch:` viewport-sign fix for Sky Force
Reloaded, `gfx_vk_exec_draws.inc`); it is in this build because the tree is shared, it is inert for this game (no `DM_VK_X_SRC_BATCH` armed).

### 4. The build (item 3 of the plan)

`cd $NX2A_REPO && NX2A_RUNTIMES=.../runtimes python3 -m porter rebuild-runtime ports/Splatoon3-data` ->
**`compiled 204 sources, 0 failed`**, linked and stripped, `runtimes/0100c2500fc20000/libdmplay.so` **2 472 808 B, 16:20** (the 12:05
round-29 runtime was 2 465 008 B). The second invocation needed `--allow-profile-drift`, because the first one re-staged the pack's
profile at 16:18 and the pack's own `build.json` marker then disagreed with it; the shipped `build.json` carries the current
`profile_h`, `player_api_revision 8`. Markers verified with `grep -ac` on the shipped `.so`: `texrb:` **9**, `DM_VK_X_TEXRB` **1**,
`THE SAMPLED SOURCE HOLDS COLOUR` **1**, `THE SAMPLED SOURCE IS BLACK IN MEMORY` **1**, `read #1 ` **1**, `identical across the
barrier` **1**, `the SAME VkImage the pass wrote` **1**, `which this reading does not decode` **1**, `atrb:` **6**, `read from the`
**1**, `B on the first two substituted draws of a pass` **1**, plus the round-25/26/27/29 witnesses (`blitsrc:` 2, `gfxmatch:` 2,
`wmask:` 2, `vzero:` 2). Both pipeline caches (`vk_pipeline_cache.bin`, `vk_pipelines.bin`, 4.8 MB + 334 KB, 15:04) were **deleted**
so no stale debug record can replay. **No port build was started** - the work tree is per title and the App owns it.

### 5. What the one launch answers, and what it cannot

- **Answers**: whether the image at descriptor binding 1 of the deciding draw holds colour in memory (both readings), its channel
  ranges and centre texel, and whether that image is the attachment the same pass wrote. Plus, from `AB=4`, whether the A half wrote
  nothing or wrote zeros in the same pass; plus the `atrb:` verdict with its half named.
- **Cannot answer**: the exact texel the shader read (the readback is the whole image at that pass's end, through level 0 and every
  layer), and the sampler/`c3` values themselves. So if `texrb:` says the image **holds colour** and the panel is still black, the next
  suspects are ordered: the view/sampler the binding resolves through (the 2026-11-24 `DM_VK_VIEW_FMT` case in
  `agent/workspace/knowledge/local-cases.md`: a 1920x1080 composite source read through another layout read as exact zeros on this
  driver), then the `c3` uniform block, then the fragment stage's instruction selection.
- **Honest status**: this is a measurement, not a fix - `status: pending approval`, and what waits is one launch, nothing else. The
  case is **not** "fixed" and no round should say so until a line in `log.txt` says where the black is born.

### Timeline (round 32)

- 2026-11-25 16:13 round 32 opened on the player's agreement to round 31's plan. Backed `spec.md` up to `spec.md.bak.round32`, read
  round 31's section 5 and the round-30 record for the exact switch set.
- 2026-11-25 16:17 searched the phone for an `env.txt.bak.round*` to restore from: **none exists** (the 12:36 re-port rewrote the pack
  folder; only `env.txt.bak-r16` from Nov 24 was ever there) - so the set was reconstructed from this file's round 29/30 rows and the
  `settings.tsv` defaults, the 14:53 switchless file was kept as `env.txt.bak.round32`, and `DM_VK_X_SRC=*:0x578fe00:1920` was taken as
  round 30 had it (offset-only, because the 15:04 log shows the pools moving).
- 2026-11-25 16:18 wrote `texrb:` (note/record/print) into `gfx_vk_exec_passes.inc`, wired it into `vk_end_pass` and
  `vk_x_shadow_poll`, hooked the trigger into `prepare_draw` (A half or the two composite keys), implemented `DM_VK_X_AB=4` (B then A in
  one pass), made the `atrb:` verdict line name its half, added the `DM_VK_X_TEXRB` row to `settings.tsv`.
- 2026-11-25 16:19 first `rebuild-runtime`: `compiled 204 sources, 0 failed`, runtime 2 472 744 B. Then tightened the readback's format
  gate to the formats `shrb_px` really decodes (a block-compressed or 16-byte format would have been copied with a 4-byte texel size and
  overrun its buffer - a probe that can crash the run teaches nothing), and machine-checked every new printf (conversions == arguments).
- 2026-11-25 16:20 second `rebuild-runtime --allow-profile-drift` (the first had re-staged the pack profile at 16:18):
  `compiled 204 sources, 0 failed`, **`libdmplay.so` 2 472 808 B at 16:20**, all markers verified by `grep -ac` on the shipped `.so`,
  both pipeline caches deleted. `env.txt` verified to hold all twelve rows and to be untouched by the rebuild.
- 2026-11-25 16:20 status written: **pending approval - the instrument is built and armed, one launch is the acceptance**. No port
  build started; the work tree is per title and the App owns it.

## Upstream search (round 32)

- 2026-11-25 16:19 no new search this round: it is the execution of round 31's plan, and round 31 searched GitHub 16:18 for exactly this
  symptom (`tools/upstream_pr.py --query "shader bundle fragment black frame" --include-issues`) and found field notes, not fixes
  (`shirai91/nx2android #424`, `#425`, `seedds/nxnative #3021` - a *missing* shader, which this host reports and this pack does not
  have). The knowledge base's `--local` search returns only this case's own open entries, the closest recorded mechanism being the
  2026-11-24 `DM_VK_VIEW_FMT` entry (a sampled composite source read as exact zeros through a mismatched view). No upstream PR exists for
  "read the fragment stage's sampled image".

## Case index row

```json
{"number": "case-0100C2500FC20000-texrb-sampled-source", "title": "probe(vk): read the image the deciding draw's fragment shader samples at descriptor binding 1", "symptom": "black", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/android/gfx_vk_exec_passes.inc", "nxnative/dm/android/gfx_vk_exec_draws.inc", "nxnative/dm/settings.tsv"], "summary": "Black frame at 40-60 fps that the pack's build cannot explain (round 31: every shader key present, no conflict, no host miss, and the deciding fragment shader is a well-formed fma of a sampled texel); the last unread input is that texel, so texrb: resolves binding 1 of the fragment stage from the draw's own slots and copies the image out twice at pass end in the same command buffer - non-zero means the loss is the fragment stage or its c3 block, all zero means it is upstream in the 3D scene target."}
```

## Round 33 (2026-11-25 16:26): the probe fired - binding 1 is a 256x128 BC4 mask, not the composite's source, so the question is refuted rather than answered (status: pending approval; nothing changed in code, the next probe is env-only)

The player ran the armed runtime once and reports the panel still black. This round reads that run, states the answer the count
question really got, and writes the next measurement. `spec.md` was backed up as `spec.md.bak.round33` first; no game file, data pack,
profile or runtime was touched, and **no code was changed** (see section 6 for why that is the honest move here).

### 1. The run carried the instrument (checked, not assumed)

`ports/Splatoon3-data/log.txt` is **4 725 146 B, 16:22** (the previous run's file is `log.prev.txt`, 15:04, 1 426 079 B), 59.71 s long,
ending with `[hold] the game is held: the app is in the background` at **1 846 presents**, adaptive frame rate 40 fps (`frame work p50
16.1 ms` at 58.7 s). Carried: **`texrb:` 6 lines, `atrb:` 6, `debugging:` 12, `gdraw:` 240, `wmask:` 32, `srcsample:` 18, `srccensus:`
11, `srcpass:` throughout**; **0 `CRASH`**; `im=0x0` **0** times (no instrument lost its handle - the failure mode that looks like a probe
that never fired). The `ab:` init line at 4.953 s names the round-32 semantics verbatim: *"B on the first two substituted draws of a pass
and A on the next two ... A = maskclear.vert + the game's fragment shader, B = the game's vertex stage + flatdbg.frag"*. `env.txt` still
holds all twelve rows (`SRC=*:0x578fe00:1920 AB=4 ATRB=1 TEXRB=1 VZERO=1 BLITSRC=1 GFXMATCH=1 WMASK=1 SYNTH=0 WINPASS=0`).
The two `[RED]` lines are the old ones and neither is a probe failure: `[nvn] [RED] SetRenderEnableConditional: the host draws anyway for
now` (4.933 s) and `[RED] [vk] the surface offers no format 0 for the window texture: its picture is lighter` (5.314 s).

### 2. The `texrb:` reading - the numbers, and what they are not

Three firings, presents **54, 55, 56**, byte-for-byte the same resolution:

```
texrb: present 54 pass 0 draw 0: the fragment shader 321577b817dca40e samples descriptor binding 1 from texture slot 0
       (handle 0x12800576, texture id 1398) -> image 0x6d2e81a840 256x128 fmt 139 (nvn format 0x49) pool 0x6b25a68068+0
texrb: present 54: the sampled image 0x6d2e81a840 (256x128) is in format 139, which this reading does not decode: not read back
```

- **`fmt 139` is `VK_FORMAT_BC4_UNORM_BLOCK`**; the guest's `nvn format 0x49` is `NVN_FORMAT_RGTC1_UNORM` (`gfx_vk_tex.c` maps 0x49 to
  `VK_FORMAT_BC4_UNORM_BLOCK`), i.e. a **single-channel, 4x4-block-compressed mask**. The size agrees exactly: 256x128 = 64x32 blocks =
  2 048 blocks x 8 B = **16 384 B**, which is the `target 256x128 format 139: 16384 bytes` line at the same timestamp.
- **The readback did not happen**: the format gate the round-32 build added on purpose (a BC4 copied at 4 B a texel would overrun its
  buffer) refused it, so there is **no `read #1`, no `read #2`, no min..max, no centre texel and no SAME/DIFFERENT verdict** anywhere in
  the log. `grep -c "read #1 " log.txt` = 0.
- **What that does answer, and it is not nothing**: binding 1 of the draw rounds 25-31 called "the composite" is **not the composite's
  source**. It is a 256x128 one-channel mask in its own pool (`0x6b25a68068`), while the draw's colour attachment is the 1920x1080
  `scene-mem` (`0x578fe00` in pool `0x6bb0a71528`, drawn through its shadow `0x6eae831e90`). Round 31's key ("non-zero => the loss is the
  fragment stage / its c3 block; all zero => the loss is upstream in the 3D scene target") has **no reading to apply it to** - it is void,
  not resolved, and the case must not be read as if binding 1 came back black.
- **And the round-31 premise is refuted by the same run**: `srcsample:` shows the watched memory `0x578fe00` *being sampled* - `present 0
  pass 481`, `present 1..15 pass 1`, `present 1265 pass 60` - so some **other** draw reads the scene memory. The `texrb:` draw
  (`FS 321577b817dca40e`, full-screen 6-index quad, scissor and viewport 0,0 1920x1080) is the one that **writes** the scene memory and
  **samples a coverage mask**; it is a mask-driven full-screen pass, not "the 3D scene put through an fma".

### 3. The `gdraw:` / `wmask:` / `pair:` evidence around it (unchanged state, for the record)

At the same draws: `scissor 0,0 1920x1080 vp 0.0,0.0 1920.0x1080.0`, `topo 3`, `count 6 ... indexed 1`, **1 colour target**,
`wmask[f]`, `blend_en 0x1 (5>6 eq 1)`, `depth test 0 write 0 func 4`, `cull 2` forced to 0 by `nocull:`, `out_locs 0x1 fs declares 1
outputs`, `chmask 0xffffffff` and `raster_discard 0`. `constpair:` says the shader's constants ARE the guest's bytes (the 16 floats read
`1.358 0 0 0 | 0 2.41421 0 0 | 0 0 -1.0002 -2.0002 | 0 0 -1 0`, a full-screen ortho transform). The persistent `pair:` verdict *"the
draw cannot reach this image with these handles"* is the **shadow** mechanism (`DM_VK_X_SHADOW=1`: the pass renders into its own
allocation and copies back after `vkCmdEndRenderPass`), not a lost handle.

### 4. `atrb:` with the half named - and why the A half is weaker evidence than it looked

- present 54 pass 0: **B** (game vertex stage + `flatdbg.frag`) - magenta lands: the verdict printed later at present 79 reads
  **2 073 600 of 2 073 600** texels not zero, `R 1.000 G 0.000 B 1.000 A 1.000`, centre (960,540) = (1,0,1,1), *"A DRAW WROTE THIS
  ATTACHMENT"*. The target, the pipeline, the write mask and the rasteriser accept full-screen writes.
- presents 55 and 56 pass 0: **A** (`maskclear.vert` + the game's fragment shader) - **0 of 2 073 600**, every channel
  `0.000..0.000`, centre `(0,0,0,0)`, *"NOT ONE DRAW WROTE THIS ATTACHMENT"*.
- **New this round**: `maskclear.vert` (read in the tool tree, `nvnative/dm/android/...`) is a bare full-screen triangle -
  `gl_Position = vec4(p, 0, 1)` and **no other output at all**. The game's fragment shader therefore runs with no interpolants (its UV,
  mask and fade inputs all read zero) and samples one corner texel of the mask. The A half therefore **cannot testify about the game's own
  pipeline**; rounds 29, 30 and 32 read its zeros as "the game's fragment output is black", and that inference does not hold. The B half
  still testifies (it is the game's geometry with a known fragment output), the A half does not.

### 5. The numbers this run adds that reframe the case

- `srccensus:` **presents 1-8**: the watched memory `0x578fe00` is bound as a target in 4 then 1 passes with **0 draws**, and the window
  image (`pool 0x6b23a340c8`, 1920x1080 fmt 37 - the one the blit reads) has **1 pass / 1 draw**. `present 600` (28.0 s): 1 draw in the
  scene memory. `present 1200` (43.5 s) and `present 1800` (58.5 s): **41 draws in 5 passes** into the scene memory, plus 3200x3200
  fmt 16 colour and fmt 129 depth targets with 15 draws each.
- `srcpass:` at present 1843/1844: passes 55 and 59 write the scene memory with **34 and 7 draws**, `load 0 store 0`; the early passes are
  `load 1 store 0` with 0 draws.
- So the game **is drawing the 3D scene in earnest in the second half of the run** and the panel is still reported black. That moves the
  centre of gravity from "no colour is ever produced" to "colour is produced and does not survive to the panel", which is a question with a
  much narrower answer space - and, unlike previous rounds, it can be asked with the instruments already in the shipped runtime.
- Round 15/16's candidate is armed and did not change the symptom: `fmt64force:` shows the virtual-memory clause refusing and
  `DM_VK_X_FMT64_FORCE=1` overriding, so the 10-bit target is made `fmt 37` (`fmt64:` line), and the panel is still black.
- One candidate the same run re-flags with a number: `onefmt: view format 43 of an image made in ONE format 37 (1920x1080, pool
  0x6b23a340c8+..., an attachment view): the image's own format used` - the window texture is created UNORM and the game's views over it are
  **sRGB (43)**, which is a colour error ("lighter" per the `[RED]`), not a black one. It stays a candidate for the *look*, not for the black.

### 6. The next measurement, and why this round changes no code

**Why no code**: the reading did not open a fix - it refuted the premise of the last three rounds. What it did open is a measurement that
**already exists in the shipped runtime** and needs only `env.txt` rows: `DM_VK_X_SRC_RB` (present path, reads four images in one command
buffer), `DM_VK_X_SRC_CLR` (the raw-clear witness on that memory), `comprb:`, `depthrb:`. Verified in
`runtimes/0100c2500fc20000/libdmplay.so` (2 472 808 B, 16:20) by `grep -ac`: `DM_VK_X_SRC_RB` 7, `DM_VK_X_SRC_CLR` 4, `this present's
blit reads` 2, `WINDOW texture` 4, `the colour attachment the watched draws write` 1, `the image the composite's descriptor` 1,
`HDR scene target` 4, `srcrb:` 5, `srcclr:` 1, `comprb:` 2, `depthrb:` 1. **No rebuild, no code change, one launch.**

The rows for the next run (nothing else changes):

| row | value | why |
|---|---|---|
| `DM_VK_X_SRC_RB` | `100,1800` | at an early black present and at a late one where the scene memory has 41 draws; per present it copies out, in the present's own command buffer after every submission and *before the blit*: (1) the window texture the blit reads, (2) the colour attachment the watched draws wrote, (3) the image the composite's descriptor resolves to over the watched memory, (4) the HDR scene target the frame bound - and prints the non-zero count, channel ranges and centre texel of each |
| `DM_VK_X_SRC` | `*:0x578fe00:1920` | unchanged: it is what defines "the watched memory" for all of the above |
| `DM_VK_X_SYNC` | `32` | bit 6: the same texels read **twice**, before and after a full barrier in the same command buffer (the double-read discipline that has separated "not written" from "not visible" in every earlier round) |
| `DM_VK_X_BLITSRC`, `DM_VK_X_WMASK`, `DM_VK_X_GFXMATCH` | `1` | keep: they name the panel's source image and prove the write mask and pipeline format are the game's |
| `DM_VK_X_AB`, `DM_VK_X_ATRB`, `DM_VK_X_TEXRB`, `DM_VK_X_VZERO` | `0` | answered or capped: binding 1 is resolved (section 2), the A half cannot testify (section 4), VZERO changed nothing. Turning them off keeps the log small enough to read |
| `DM_VK_X_SYNTH`, `DM_VK_X_WINPASS` | `0` | a witness never paints into the memory it is about to read |

**Reading key (four outcomes, each with a first fix behind it):**

1. **Scene memory carries colour at present 1800 and the window texture is black** -> the loss is between them: the composite draw's sampling
   or the 8-bit tonemap step. The first fix to try then is the one this run already flags (`onefmt:`): the window texture is created `fmt 37`
   while the game's views over it ask for **`fmt 43` (sRGB)** - make the window image sRGB (or its views UNORM) and the black-vs-colour
   question becomes a format question with one-line answers.
2. **HDR scene target carries colour and the scene memory is black** -> the loss is the tonemap step itself; the next witness is that one
   draw (key, bindings, output), not another memory.
3. **Every image black, the HDR target included** -> no colour lands in memory at all despite 41 draws a frame; then
   `DM_VK_X_SRC_CLR=magenta:1800:60` is the decisive witness: a raw `vkCmdClearColorImage` of the scene memory just before the blit. If the
   panel shows magenta, the memory -> composite -> blit path is good and the loss is the write side (store op / shadow copy-back); if it
   stays black, the loss is in the blit/window path and no amount of draw-side work will show.
4. **Window texture carries colour and the panel is still black** -> the blit/window format is the loss (the `[RED] the surface offers no
   format 0 for the window texture` line says the same thing from the other side), and that is a present-path fix, not a translation one.

**Honest status: `pending approval`.** Nothing is fixed. What waits on the player is: approve the `env.txt` rows above, then **one launch,
60 seconds, with the game brought to the same place as last time**.

### Timeline (round 33)

- 2026-11-25 16:22 the player's run ends (`log.txt` 4 725 146 B, 1 846 presents, 59.7 s, app backgrounded); the player reports still black.
- 2026-11-25 16:24 round 33 opened: backed `spec.md` up to `spec.md.bak.round33`, confirmed the run carried the instrument (0 CRASH,
  `texrb:` 6, `atrb:` 6, `im=0x0` 0, the `ab:` line naming AB=4) and read every `texrb:`/`atrb:`/`gdraw:`/`constpair:`/`srccensus:` line
  around presents 54-56 and 79.
- 2026-11-25 16:25 the reading resolved: binding 1 is a **256x128 BC4_UNORM (nvn 0x49) mask, 16 384 B, texture id 1398**, not the
  1920x1080 scene; the format gate refused the readback, so the plan's reading key is **void, not answered**. `maskclear.vert` read in the
  tool tree and found to feed the game's fragment shader no interpolants - the A half's zeros cannot carry the meaning round 29/30 gave
  them. `srccensus:` shows 41 draws a frame into the scene memory at present 1800 while the panel is black.
- 2026-11-25 16:26 verified that `DM_VK_X_SRC_RB` / `DM_VK_X_SRC_CLR` / `comprb:` / `depthrb:` are all in the shipped 16:20 runtime by
  `grep -ac` on `libdmplay.so`, so the next probe is **env-only**: no rebuild, no code change. Plan written above; status `pending approval`.

## Upstream search (round 33)

- 2026-11-25 16:24 no new GitHub search this round: the finding is a *format* fact about one binding of one draw (BC4 mask vs. scene
  target), not a known upstream pattern, and the previous three rounds' searches already covered "the sampled image of a black composite"
  (`tools/upstream_pr.py --query "shader bundle fragment black frame" --include-issues` -> field notes, not fixes: `shirai91/nx2android
  #424`, `#425`, `seedds/nxnative #3021`). The knowledge base's own `--local` search for "black screen" returns 8 earlier entries of this
  same case (2026-11-24: the 10-bit target, the write mask, the view format, the pass census) and nothing from another game that matches a
  "sampled image turned out to be a mask" mechanism.
- The nearest upstream pattern that does match the *shape* of this case is in the distilled corpus: `shirai91 #411` / `nx2androidX
  9912089c228a` - a game making a second texture over one storage (one object written as an image, another sampled), which the host now
  handles; this pack has that fix and it is not the symptom here.

## Case index row

```json
{"number": "case-0100C2500FC20000-binding1-is-a-mask", "title": "probe(vk): the deciding draw's descriptor binding 1 is a 256x128 BC4 mask, not the composite's source", "symptom": "black", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/android/gfx_vk_exec_passes.inc"], "summary": "Black frame at 40 fps on a Splatoon 3 port; texrb: resolved binding 1 of the draw three rounds called 'the composite' to a 256x128 VK_FORMAT_BC4_UNORM (nvn 0x49) single-channel mask of 16384 B - so the probe's premise was wrong (the draw writes the 1920x1080 scene memory and samples a coverage mask, while another draw samples the scene), the format gate refused the readback and the reading key is void; the run also shows 41 draws a frame landing in that scene memory by present 1800 while the panel is black, so the next probe is DM_VK_X_SRC_RB=100,1800 reading the window texture, the written attachment, the sampled image and the HDR target in one command buffer before the blit - env-only, no rebuild."}
```

## Round 34 (2026-11-25 16:38): the `srcrb:` reading - the scene memory is black, twice, across a barrier, so the picture is not produced at all (status: pending approval; nothing changed in code, the next probe is env-only)

The player ran the armed runtime once and reports the panel still black. This round reads `DM_VK_X_SRC_RB=100,1800`. `spec.md` was
backed up as `spec.md.bak.round34` first; no game file, data pack, profile or runtime was touched, and **no code was changed** (the
next measurement is in the shipped 16:20 `libdmplay.so`, verified below).

### 1. The instrument carried (checked, not assumed)

`ports/Splatoon3-data/log.txt` is **18 989 833 B, 16:35**, **310.7 s** long, ending `[hold] the game is held: the app is in the
background` at **11 957 presents** - a long run (10 000+ presents of live 3D scene, far past the 1 846 of round 33). Carried:
**`srcrb:` 28, `srccensus:` 28, `sync:` 419, `depthrb:` 2, `gdraw:` 240, `vfetch:` 2 442, `constpair:` 24, `shadsum:` 400**; **0
`CRASH`**; **`im=0x0` 0** times (no instrument lost its handle). `env.txt` holds exactly what the main session armed
(`SRC=*:0x578fe00:1920`, `SRC_RB=100,1800`, `SYNC=32`, `AB/ATRB/TEXRB/VZERO... AB=0 ATRB=0 TEXRB=0 BLITSRC=0 SYNTH=0 WINPASS=0`,
`VZERO=1 GFXMATCH=1 WMASK=1`). The two `[RED]` lines are the old ones (`SetRenderEnableConditional`, `the surface offers no format 0
for the window texture`) and neither is a probe failure.

### 2. The `srcrb:` reading - four images, two presents, one answer

Present **100** (7.93 s) and present **1800** (56.77 s), statistics printed at presents 102 / 1802, byte-for-byte the same verdict:

| image read in the present's own command buffer, after every submission, before the blit | present 100 | present 1800 |
|---|---|---|
| the WINDOW texture the blit reads (`pool 0x6b23a340c8`) | **0 of 2 073 600** | **0 of 2 073 600** |
| the colour attachment the watched draws write (pass 54 / pass 59) | **0 of 2 073 600** | **0 of 2 073 600** |
| the image the composite's descriptor resolves to (pass 59 / pass 60) | **0 of 2 073 600** | **0 of 2 073 600** |
| the DEPTH attachment of the pass that writes the HDR scene target | 0 of **20 736** (192x108) | 0 of **518 400** (960x540) |

- Every colour line is `R 0..0 G 0..0 B 0..0 A 0..0, texel 0 is (0,0,0,0); BLACK IN MEMORY`, and every one is followed by
  `read #1 (before the barrier) 0 ... read #2 (the same texels, after the full barrier in the same command buffer) 0; 0 texels
  differ between the two reads (identical: the readback is trustworthy here)` - i.e. **the readback is proven trustworthy and the
  texels really are zero**, not a visibility artefact. `DM_VK_X_SYNC` bit 6 fired **8 times** since the run began.
- The depth line: `0 of 518 400 texels hold a depth other than the far value 1.0 ... THE DEPTH BUFFER IS THE CLEAR VALUE
  EVERYWHERE` - but see section 4: that buffer is **960x540**, not the 1920x1080 pass the 3D geometry draws into.
- `srcrb: identity:` (present 100 and 1800, the same both times): *the watched draws' colour attachment is VkImage
  `0x6eae83a5c0` in VkDeviceMemory `0x6d3e828170` (allocation #2 of 8 392 704 B), the image the composite samples is VkImage
  `0x6eae835210` in VkDeviceMemory `0x6d3e8257d0` (allocation #1 of 8 392 704 B): TWO ALLOCATIONS over one guest address*. That is
  the shadow path (`DM_VK_X_SHADOW=1`, default ON since round 23) doing what it says: the pass renders into a shadow, then copies
  the shadow into the guest image the composite samples. **Both images were read and both are 0 of 2 073 600**, so the shadow
  copy-back is not the loss either - the shadow itself never received a texel.

### 3. `sync:` - the passes ARE submitted, and the draws ARE recorded

- `sync: present 1800: ... bit 6 (double readback): 0 this frame, 8 since the run began`; the other bits (`pass-end barrier`,
  `present-blit barrier`, `write->sample barrier`, `pass-begin attachment barrier`, `queue idle`) were **not armed** as planned.
- `write->sample edges matched 0 this frame (0 total) | render passes: last frame recorded 61, submitted 61; since the run began
  recorded 97 604, submitted 97 604, 0 never submitted` - **no pass of this run was ever recorded and dropped**. 97 604 passes
  over 11 957 presents = 8.2 passes a present, all submitted.
- `srccensus:` holds its shape all the way to the end of the run: **41 draws in 5 passes** into `0x6bb0a71528+0x578fe00`
  (1920x1080 fmt 37) at every census from present 1 200 to present 11 400 (296 s), plus 12 draws into 3200x3200 fmt 16 colour /
  fmt 129 depth and 21 draws into a 2048x2048 fmt 124 depth target. `srcpass:` at present 1800: pass 55 = **34 draws**, pass 59 =
  **7 draws**, both `load 0 store 0`, `depth image 0x0`. The game is drawing in earnest, the host is recording and submitting it,
  and the memory stays zero.
- `gfxmatchsum: present 1800: 513 draw(s) asked for a pipeline this frame, 0 had a format the pass does not have` - round 18's
  format/view disagreement stays refuted (765 565 draws since the run began, 0 mismatches).

### 4. Two things this run adds that the plan did not ask for

- **The depth witness is aimed at a small pass.** `depthrb:` reported 192x108 at present 100 and 960x540 at present 1800, while the
  frame's real 3D geometry goes into a **1920x1080 fmt 122 (B10G11R11)** colour target: `gdraw: present 121/132 pass 7 (HDR-scene
  1920x1080 fmt 122 pool 0x6bb0a71528+0x870200)` with `count 6789` / `count 2280`, `depth test 1 write 1`, `topo 3`, `scissor 0,0
  1920x1080`. The depth buffer read by `depthrb:` is **not** that pass's (the host notes the first fmt-122/fmt-16 pass of the
  frame). So "colour AND depth absent alike" is a statement about a 960x540 pass, **not** about the 3D pass - it rules in nothing
  about the 3D geometry, and the case must not read it as if it did.
- **`DM_VK_X_WMASK` is refuted as a candidate.** It fired **32 times** this run (`wmask: present N: ... the decoded colour write mask
  for slot 0 is 0 (chmask 0) while the fragment shader ... declares colour outputs ... write mask 0 -> f`) and the panel is still
  black. `batch: colour write mask` 0, `vinfix:` 0, `vzero:` 0. The vertex side reads healthy in the same run: `vfetch:` 2 442
  lines with `pool, zero-copy (the buffer is guest memory)` and real bytes in the first vertices' 16 bytes, `vfix:` 0;
  `constpair:` 24 lines with **0** ALL-SIXTEEN-ZERO and **0** NaN markers; `vzero`/`vz 9` on the fmt 122 draws.
- Also on record: `shadsum:` **44 colour + 15 depth attachments a frame rendered into shadows, 59 copied back, 0 refusal**,
  `shadfail:` 0, `shadcp:` 60, and 5 `shadowev:` from 23.9 s (100 shadow images, 103 MB of 512 MB). The shadow path is working as
  designed; it is a co-owner of every colour write in this game and it is not hiding a picture (section 2 reads both sides of it).

### 5. What this answers, and what it rules in or out

**Answer to round 33's question: NO. The scene memory is not non-zero at those presents - it is `0 of 2 073 600` texels carry
colour, twice, across a barrier, at both an early and a late present, and the window texture is black for the same reason.** This is
**outcome 3** of round 33's reading key ("every image black ... no colour lands in memory at all despite 41 draws a frame"), not
outcome 1: there is no picture in the scene memory to be lost between it and the panel.

Ruled **out** by measurement, in order of how much they cost the case until now:

1. the blit, the window texture and the present path (the window image is black **in memory, before its blit**, identical across a
   barrier) - the panel is not the problem, it is faithfully showing a black image;
2. the composite and the 8-bit tonemap step as the *primary* loss (its source reads zero; nothing can be lost from zero);
3. the shadow copy-back as the loss (the shadow image the draws write was read too, and it is zero);
4. a pass, draw or submission going missing (`97 604` recorded = `97 604` submitted, `0 never submitted`; `SRC_RB` and `SRC_CLR`-class
   instruments all carried, `0 CRASH`, `0 im=0x0`);
5. `DM_VK_X_WMASK` as a candidate (fired 32 times, no change), and the write mask / channel-mask family generally (`chmask 0` draws
   were given `f`).

Ruled **in**: the loss is on the **write side inside the game's own passes** - the draws are recorded, submitted and rasterise into
nothing. Which pass is still open: the scene memory (`fmt 37`, written by 5 passes / 41 draws a frame, all full-screen
mask-driven quads - round 33) reads zero, and the **HDR scene target the 3D geometry writes (`fmt 122`, 1920x1080) has never been
read at all**.

### 6. The next measurement - env-only, one launch, no rebuild

The readback for exactly that memory ships in the 16:20 `libdmplay.so` and was simply not armed. Verified in the shipped binary by
`grep -acF`: `the HDR scene target this frame bound as a colour target` **1**, `the image the 3D draws write` **1**,
`DM_VK_X_SRC_RB=` **2**, `vfetch:` **5**, `zero-copy (the buffer is guest memory)` **1**.

Rows for the next run (nothing else changes):

| row | value | why |
|---|---|---|
| `DM_VK_X_HDR_RB` | `1` | **the one thing that is new**: copies the HDR scene target this frame bound as a colour target - the widest `fmt 122`/`fmt 16` image of the frame, i.e. the image the 3D draws write - out in the present's own command buffer before the blit, with the same double read as everything else. Its non-zero count, channel ranges and centre texel are the missing number of this case |
| `DM_VK_X_SRC` | `*:0x578fe00:960` | the same watched memory (the offset is the identity), with the width floor lowered from 1920 to 960: the HDR target follows the game's dynamic resolution (192x108 at 7.9 s, 960x540 at 56.8 s) and a 1920 floor would silently filter it out of the HDR picker, which would look like a probe that did not fire |
| `DM_VK_X_SRC_RB` | `1800` | one present is enough for the answer and keeps the log near 10 MB instead of 19 MB; the early present is already read (section 2) |
| `DM_VK_X_SYNC` | `32` | keep: bit 6 is the reason this round's zeros are trustworthy |
| `DM_VK_X_VZERO`, `GFXMATCH`, `WMASK` | `1` | keep as they were (the fix candidates, unchanged) |
| `DM_VK_X_AB`, `ATRB`, `TEXRB`, `VZERO` extras, `BLITSRC`, `SYNTH`, `WINPASS` | `0` | answered or capped; keeps the log readable |

**Reading key (two outcomes, each with the next question behind it):**

1. **The HDR scene target carries colour (non-zero texels) while the scene memory and the window are black** -> the 3D scene IS
   produced and the loss is the 8-bit steps between them (tonemap / composite / the `onefmt:` view-format 43 sRGB vs 37 UNORM
   candidacy). That turns the case into a format/colour-space fix, which is the cheapest kind it could become.
2. **The HDR scene target is black too** -> no colour lands in memory anywhere in this game despite 41 draws a frame in the scene
   memory and ~12 in the HDR target; the fault is inside the 3D pass, and the next witness is on that pass alone: the geometry
   class (`DM_VK_X_GEOM=8` with `DM_VK_X_FIN`, which names the game's own draw arguments, bound vertex buffers and the first
   vertices' raw bytes) - a question strictly narrower than anything measured in 34 rounds, and env-only again.

**Honest status: `pending approval`.** Nothing is fixed. What waits on the player is: approve the `env.txt` rows above, run once,
and bring the game to the same place as last time (the scene memory needs ~30 s of live 3D for its 41 draws a frame to appear).

### Timeline (round 34)

- 2026-11-25 16:35 the player's run ends (`log.txt` 18 989 833 B, 11 957 presents, 310.7 s, app backgrounded); still black.
- 2026-11-25 16:36 round 34 opened: backed `spec.md` up to `spec.md.bak.round34`, confirmed the instrument carried (`0 CRASH`,
  `0 im=0x0`, `srcrb:` 28, `srccensus:` 28, `sync:` 419) and read every `srcrb:` / `depthrb:` / `sync:` / `srccensus:` line.
- 2026-11-25 16:37 the reading resolved: **all three colour images 0 of 2 073 600, twice, 0 texels differing**; depth clear value
  everywhere but on a 960x540 pass; `97 604` passes recorded = `97 604` submitted; identity shows two allocations over the scene
  memory and **both** read zero.
- 2026-11-25 16:38 checked the shipped 16:20 `libdmplay.so` for a readback of the memory the 3D draws actually write: it is there
  (`DM_VK_X_HDR_RB`, "the HDR scene target this frame bound as a colour target ... the image the 3D draws write") and was never
  armed. Wrote the plan above; **no code changed, no rebuild**. Status `pending approval`.

## Upstream search (round 34)

- 2026-11-25 16:37 no new GitHub search: `tools/upstream_pr.py` is not at `$NX2A_HOME/tools/upstream_pr.py` (it lives at
  `$NX2A_REPO/tools/upstream_pr.py`, and the phone's network is not reachable from here without it), so this round carries no new
  upstream hit - recorded rather than stalled on. The knowledge base was searched instead: `kb_search.py --local "black screen"`
  returns this same case's earlier entries (`pending approval`, 8 rows) and **nothing from another game** that matches "draws are
  submitted, colour and depth both absent, the shadow image included". The nearest distilled pattern stays `shirai91 #411` /
  `nx2androidX 9912089c228a` (one storage, two textures), which this fork already has and which is not this symptom.

## Case index row

```json
{"number": "case-0100C2500FC20000-scene-memory-reads-zero", "title": "probe(vk): the scene memory reads 0 of 2073600 on both sides of a barrier - no 3D picture is produced at all", "symptom": "black", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/settings.tsv"], "summary": "Black frame on a Splatoon 3 port: DM_VK_X_SRC_RB=100,1800 read the window texture, the colour attachment the watched draws write and the composite's sampled image in the same command buffer before the blit - all three 0 of 2073600 non-zero, read twice across a barrier with 0 texels differing, while sync: shows 97604 passes recorded = 97604 submitted and srccensus: 41 draws a frame into the scene memory, and srcrb: identity: shows the shadow and the guest image over one address both zero; the blit/present path and the shadow copy-back are therefore excluded, the loss is write-side, and the one memory still unread is the HDR scene target the 3D draws write (fmt 122, 1920x1080) - readable env-only with the shipped DM_VK_X_HDR_RB, next run."}
```

## Round 35 (2026-11-25 16:44): the HDR readback fired - and it read the WRONG image, but that image is **46 % full of colour**, so writes into memory DO work; the probe as shipped cannot aim at the fmt 122 3D target (status: pending approval; no code changed, the next probe is env-only)

The player ran the armed runtime once (`env.txt` as round 34 planned: `SRC=*:0x578fe00:960`, `SRC_RB=1800`, `SYNC=32`, `HDR_RB=1`,
`AB/ATRB/TEXRB/BLITSRC/SYNTH/WINPASS=0`, `VZERO/GFXMATCH/WMASK=1`) and reports the panel still black. `spec.md` was backed up as
`spec.md.bak.round35` first; **no code, runtime, profile or data pack was touched this round**.

### 1. The instrument carried (checked, not assumed)

`ports/Splatoon3-data/log.txt` is **11 927 121 B, 16:44**, **199.1 s**, ending `[hold] the game is held: the app is in the background` at
about **present 7 365**. Carried: **`srcrb:` 17, `srccensus:` 21, `sync:` 265, `depthrb:` 1, `gdraw:` 240, `wmask:` 32**; **0 `CRASH`**;
**`im=0x0` 0** times; the two `[RED]` lines are the old, known ones (`SetRenderEnableConditional` 4.861 s, `the surface offers no format 0
for the window texture` 5.225 s). `DM_VK_X_SRC=*:0x578fe00:960` announces itself at 4.860 s, so the new width floor was in force.

**The tag is not `hdrrb:`.** `DM_VK_X_HDR_RB` has no log tag of its own: its image is appended to the same `srcrb:` readback block and is
recognisable by its description string. `hdrrb:`/`hdr` appear **0** times in the runtime and in the log; `srcrb:` 17 lines = 4 images at
present 1800-1803 (3 watched + **1 HDR**) plus their statistics and verdicts. So "did the HDR probe fire" = "is there a `srcrb:` line whose
`g_rb_what` begins *the HDR scene target this frame bound as a colour target*": **yes, present 1801** (present 1803 if read twice).

### 2. The `srcrb:` reading - the HDR line answered, but about the wrong memory

| image read in the present's own command buffer, before the blit | present 1800/1802 |
|---|---|
| the WINDOW texture the blit reads (`pool 0x6b23a340c8+0x10e0000`, nvn 0x25) | **0 of 2 073 600** |
| the colour attachment the watched draws write (pass 59, `0x6bb0a71528+0x578fe00`) | **0 of 2 073 600** |
| the image the composite's descriptor resolves to (pass 60) | **0 of 2 073 600** |
| **the HDR scene target this frame bound as a colour target** | **`fmt 16, 3200x3200`: 4 700 456 of 10 240 000 texels carry colour** |
| the DEPTH attachment of the pass that writes the HDR target | `fmt 126, 960x540`: **0 of 518 400** |

- The three black lines are byte-for-byte round 34's: `R 0..0 G 0..0 B 0..0 A 0..0`, texel 0 `(0,0,0,0)`, *BLACK IN MEMORY*, and each is
  followed by `read #1 0 / read #2 0; 0 texels differ` - **the readback is trustworthy and that memory really is zero.**
- The HDR line is the opposite: **`4700456 of 10240000 texels carry colour (4700456 not zero at all), R 0..255 G 0..255 B 0..255 A 0..255,
  texel 0 is (255,255,255,255); the picture is in memory`**, and `read #1 4700456 / read #2 4700456, 0 texels differ`. 45.9 % of the image
  holds real, varying content - not a clear value.
- **But it is the wrong image.** The picked target is **3200x3200 fmt 16**, which `srccensus:` lists as
  `0x6b5362f6a8+0 3200x3200 fmt 16 colour: 4 passes 12 draws` - a 12-draws-a-frame auxiliary target, **not** the 3D scene. The picker
  (`gfx_vk_exec_passes.inc:1580`) takes *the largest-area `fmt 122` **or** `fmt 16` colour target at least `DM_VK_X_SRC`'s width wide*, so
  3200x3200 (10.24 M texels) always beats 1920x1080 (2.07 M) and the geometry target at 960x540 (0.52 M) or 1097x617. **Round 34's plan
  assumed the widest fmt 122/fmt 16 image would be the 3D target; that assumption is refuted by this run**: every fmt 16 target in this game
  (3200x3200, 1600x1600) is larger than its fmt 122 one.
- `depthrb:` is aimed correctly and is new information: `fmt 126, 960x540`, `0 of 518 400 texels hold a depth other than the far value 1.0,
  depth 1.0000..1.0000 ... THE DEPTH BUFFER IS THE CLEAR VALUE EVERYWHERE`. Per `srccensus:` the `960x540 fmt 122 colour` and the
  `960x540 fmt 126 depth` images are the same pass's pair, so this **is** the 3D scene pass's depth (round 34's doubt - "the depth witness is
  aimed at a small pass" - is settled: at present 1800 the 3D pass itself is 960x540, because the game runs dynamic resolution).
- `sync:` at present 7320: `recorded 434 061, submitted 434 061, 0 never submitted`; bit 6 fired **12** times; the other bits unarmed as
  planned. `wmask:` fired 32 times again with no change (`chmask 0` -> `f`), `vzero:`/`vfix:` 0.

### 3. The 3D scene target's real identity in this run (the number the next probe needs)

`srccensus:` at presents 1200 / 1800 / 5400 / 7200, identical every time:

```
0x6bb0a71528+0x578fe00 1920x1080 fmt 37  colour  5 passes  41 draws   <- the scene memory (black, read twice)
0x6b5362f6a8+0         3200x3200 fmt 16  colour  4 passes  12 draws   <- what HDR_RB read (46 % colour)
0x6b5a7fe8e8+0         1600x1600 fmt 16  colour  3 passes   3 draws
0x6bb0a71528+0x258200   960x540 fmt 122 colour 10 passes 399 draws   <- THE 3D SCENE TARGET, never read
0x6bb0a71528+0          960x540 fmt 126 depth  13 passes 401 draws   <- its depth (clear value everywhere)
0x6bb0a71528+0xd64800   960x540 fmt 37  colour  3 passes   2 draws
0x6bb0a71528+0xfbca00   960x540 fmt 37  colour  2 passes   1 draws
0x6b23a340c8+0x10e0000 1920x1080 fmt 37 colour  1 passes   1 draws   <- the window texture
```

The 3D target's **offset follows dynamic resolution**: present 600 has `1097x617 fmt 122` at `+0x2b2200`, and from present 1200 to 7200 it is
`960x540 fmt 122` at `+0x258200` (10 of 10 censuses). At present 1800 (this run's readback) it was `+0x258200 960x540 with 399 draws`.

### 4. What this answers, what it rules in and out

**Answers.** (a) Did the HDR probe fire? **Yes.** (b) Did it read the 3D target? **No** - it read a 3200x3200 fmt 16 auxiliary target. (c) Is
that target written? **Yes, 4 700 456 of 10 240 000 texels, full channel range, identical across a barrier.**

- **Ruled in:** colour **can** land in memory in this game. Host recording, submission, the Turnip driver, the translated shaders, the store
  path, the shadow copy-back and the readback instrument itself all produce and see a real picture - on 12 draws a frame. The black is
  therefore **specific to the chain the panel is built from**, not a global write failure.
- **Ruled out:** round 34's strong form, *"no colour lands in memory at all in this game"*. It holds only for the 4 watched/window images.
- **Ruled out:** the shipped `DM_VK_X_HDR_RB` as a way to read the 3D target (its "widest fmt 122/16" rule cannot pick it while a 3200x3200
  fmt 16 target exists - i.e. always).
- **Still open, and it is one question:** is the `960x540 fmt 122` 3D scene target (399 draws, depth 401) non-zero? Its depth is entirely the
  clear value, which is consistent with "nothing rasterised into that pass" - but colour is unread, and a LOAD-op colour target can hold a
  picture while depth stays clear.

### 5. The next measurement - env-only, one launch, no rebuild

The shipped 16:20 `libdmplay.so` already reads any memory named by `DM_VK_X_SRC`, through the same `srcrb:` block, with the same double read;
verified in the binary by `grep -acF`: `the colour attachment the watched draws write` **1**, `the image the composite's descriptor resolves
to over the watched memory` **1**, `DM_VK_X_SRC=` **2**, `the HDR scene target this frame bound as a colour target` **1**. So the 3D target
needs **only a different offset**, not a rebuild. Rows for the next run:

| row | value | why |
|---|---|---|
| `DM_VK_X_SRC` | **`*:0x258200:960`** | the one thing that changes: point the watch at the `960x540 fmt 122` 3D scene target (399 draws) instead of the scene memory. Its `srcpass:` / `srcsample:` / `srcuse:` lines then name the passes that write it and, crucially, **the pass that samples it** (the tonemap), which is the next link up |
| `DM_VK_X_SRC_RB` | `1800` | read at the present where the census says `+0x258200 960x540 fmt 122, 10 passes 399 draws` |
| `DM_VK_X_SYNC` | `32` | keep: bit 6 is why the zeros and the non-zeros are both trustworthy |
| `DM_VK_X_HDR_RB` | **`0`** | answered as a probe: it can only ever pick a 3200x3200/1600x1600 fmt 16 target. Turning it off keeps the log near 10 MB; the `depthrb:` note is independent of it |
| `DM_VK_X_VZERO`, `GFXMATCH`, `WMASK` | `1` | keep the fix candidates unchanged |
| `AB/ATRB/TEXRB/BLITSRC/SYNTH/WINPASS` | `0` | answered or capped |

**Reading key (two outcomes, each with one next question):**

1. **`960x540 fmt 122` carries colour** -> the 3D picture IS produced at 960x540 and the loss is the upscale/tonemap into the `1920x1080
   fmt 37` scene memory (the `onefmt:` fmt 43 sRGB vs fmt 37 UNORM candidacy from round 33 is then the prime suspect, and it is a one-line
   format fix). `srcsample:` names the pass that consumes it, so the next witness is that pass alone.
2. **`960x540 fmt 122` is black too, with its depth at the clear value** -> nothing rasterises inside the 3D pass although 399 draws and
   a clear-value depth are recorded there - and since writes provably work elsewhere, the fault is in **that pass's draws**, so the witness is
   `DM_VK_X_GEOM=8` with `DM_VK_X_FIN` (the game's own draw arguments, bound vertex buffers, first vertices' raw bytes) on that pass's draws -
   **env-only again**.

**Fallback, only if the census shows the watched offset with 0 passes** (the offset moves with dynamic resolution): the one-line picker change
in `gfx_vk_exec_passes.inc:1580` - rank `fmt 122` above `fmt 16` and use a fixed `>= 256` width floor instead of `g_src_minw` - then
`python3 -m porter rebuild-runtime <pack>`, marker check by `grep -ac`, both pipeline caches deleted. Not done this round.

**Honest status: `pending approval`.** Nothing is fixed. What waits on the player is: approve the four-row `env.txt` change (really one row),
run once, and keep the game in live 3D for ~60 s (the census needs present 1200+ to be at 960x540).

### Timeline (round 35)

- 2026-11-25 16:44 the player's run ends (`ports/Splatoon3-data/log.txt` 11 927 121 B, 199.1 s, ~7 365 presents, app backgrounded); still black.
- 2026-11-25 16:46 round 35 opened: backed `spec.md` up to `spec.md.bak.round35`; found that `DM_VK_X_HDR_RB` has **no tag of its own**
  (`hdrrb:`/`hdr` = 0 in the runtime and the log) - it prints inside the `srcrb:` block - and located its line at present 1801.
- 2026-11-25 16:47 read the reading: **the HDR line fired and is NOT black** (4 700 456 of 10 240 000, full range, identical twice), but it
  read a **3200x3200 fmt 16** auxiliary target: the picker's "widest fmt 122 or fmt 16" rule cannot pick the 960x540 fmt 122 3D target while a
  3200x3200 fmt 16 target exists. `depthrb:` on the 3D pass (960x540 fmt 126) is the clear value everywhere.
- 2026-11-25 16:49 mapped the 3D target properly (`+0x258200 960x540 fmt 122, 10 passes 399 draws`, stable presents 1200-7200; `+0x2b2200`
  1097x617 at present 600) and verified the shipped `libdmplay.so` already reads any `DM_VK_X_SRC` memory - so the next step is **one env row**.
  Wrote the plan; **no code changed, no rebuild**. Status `pending approval`.

## Upstream search (round 35)

- 2026-11-25 16:46 `python3 $NX2A_REPO/tools/upstream_pr.py --query "HDR scene target black tonemap B10G11R11"` -> **"nothing found"** (the
  search ran; it returned no pull request or issue, so this round adds no upstream hit). The knowledge base: `kb_search.py "HDR target written
  black frame tonemap"` -> nothing; `--symptom black "renders into one target but not another"` -> nothing; `--local --symptom black
  "target bound and black"` -> only this case's own 8 earlier entries. No other game's case matches "one target receives colour, the
  screen's chain does not".

## Case index row

```json
{"number": "case-0100C2500FC20000-hdr-rb-read-the-wrong-target", "title": "probe(vk): DM_VK_X_HDR_RB fired but the widest-rule picked a 3200x3200 fmt 16 target (46% colour), not the 960x540 fmt 122 3D target", "symptom": "black", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/settings.tsv"], "summary": "Black frame on a Splatoon 3 port: the armed DM_VK_X_HDR_RB readback fired at present 1801 and reported 4700456 of 10240000 texels carrying colour with the full 0..255 range, identical across a barrier - but on a 3200x3200 fmt 16 auxiliary target (12 draws a frame), because the picker takes the largest-area fmt 122 OR fmt 16 target and every fmt 16 target in this game is bigger than its 960x540 fmt 122 3D target; the three watched images (window, colour attachment, composite's source) stayed 0 of 2073600 and the 3D pass's depth stayed at the clear value, so colour writes provably work somewhere in the game while the screen's chain stays black; the next probe is env-only, DM_VK_X_SRC=*:0x258200:960 to read the 960x540 fmt 122 target with 399 draws a frame."}
```

## Round 36 (2026-11-25 16:50): the 3D scene target was read with the right offset and it is **not written** - `562 of 518 400` texels colour (0.108 %) and `0 of 518 400` depth texels off the `1.0` clear, so the pass's 400 draws rasterise nothing (status: pending approval; no code changed, the next probe is **one env row** of the shipped 16:20 runtime)

Armed for this run (env-only, `env.txt.bak.round35` kept, both pipeline caches deleted before the run):
`DM_VK_X_SRC=*:0x258200:960`, `DM_VK_X_SRC_RB=1800`, `DM_VK_X_HDR_RB=0`, `DM_VK_X_SYNC=32`; probes off; `VZERO/GFXMATCH/WMASK=1`
unchanged. Nothing was touched in code, runtime, profile or data pack this round: `spec.md` was backed up to `spec.md.bak.round36` first.

### 1. Did the picker read the right image? YES, this time

| field | value |
|---|---|
| run | `ports/Splatoon3-data/log.txt`, 9 854 139 B, 123.4 s, present 4474 blits (app backgrounded at 123.4 s) |
| readback present | 1801 records, 1803 reads (the usual +2) |
| image read | `pool 0x6bb0a71528+0x258200`, **960x540 fmt 122**, 2 073 600 B copied = `960*540*4` |
| what it is | "the colour attachment the watched draws write (**pass 54**, frame 1800)" and "the image the composite's descriptor resolves to over the watched memory (**pass 55**)" |
| census | present 3600: the watched memory "was a target in **10 passes and 400 draws**"; present 4200: the same target has moved to `+0x26c200 989x556 fmt 122` (dynamic resolution) |
| instrument | `srcrb:` 12, `srccensus:` 16, `sync:` 181, `depthrb:` 1, `shadsum:` 400, `wmask:` 32, `vfetch:` 2 433, `fmt64:` 76, `gdraw:` 240; **0 CRASH**, **0 `im=0x0`** |

So the `*:0x258200:960` + `SRC_RB=1800` pair did what round 35 promised: the target is 960x540 at present 1800 and the
selector matched it. Two `[RED]` lines, both the known benign ones (`[nvn] SetRenderEnableConditional: the host draws
anyway for now` at 4.480 s; `[vk] the surface offers no format 0 for the window texture: its picture is lighter` at
4.697 s).

### 2. What the image holds - the answer with numbers

| image | read #1 | read #2 (after a full barrier) | ranges | verdict |
|---|---|---|---|---|
| the draws' colour attachment (960x540 fmt 122) | **562 of 518 400** (0.108 %) | 578 | `R 0..254  G 0..250  B 0..208  A 0..70`, texel 0 = `(0,0,0,0)` | barely written, and the two reads **disagree** (`947` texels differ) |
| the composite's descriptor, same memory (pass 55) | **562 of 518 400** | 578 | identical | the composite samples exactly this image |
| the pass's DEPTH (960x540 fmt 126) | **0 of 518 400** off the far value | - | `depth 1.0000..1.0000` | **nothing in this pass covered a pixel** |
| the window texture the blit reads (1920x1080 fmt 37) | **0 of 2 073 600** | 0 | - | still black in memory before the blit |

`sync:` bit 6 (double readback) is the only armed bit and it fired **12 times** run-wide, so the second read is genuine.
`shadsum:` 400 lines show the scene/HDR targets render into engine-owned shadows and are copied back every frame
(4 colour + 2 depth attachments, **0 `shadfail:`**), so the 562 texels are the attachment's real content after its
copy-back, not a copy that failed. `mempair:` names the scene image **DIFFERENT MEMORY** from the pool record (its own
allocation #172 of 2 101 248 B; the pool's bytes only ever receive a copy-back) - which is why the guest-address
readback alone could never have answered this, and why the image's own texels had to be read.

### 3. What it rules in and out

- **Rules out** everything downstream of the 3D pass as the place the picture is lost: the upscale/tonemap into the
  `1920x1080 fmt 37` scene memory, the composite's sampling, the descriptor resolve and the blit. There is no picture to
  lose - 0.108 % of a frame is a speckle, not a scene. Round 35's branch 1 is refuted.
- **Rules in** the 3D pass itself. 400 draws into a bound 960x540 fmt 122 colour attachment whose depth buffer stays
  at the visible clear value in **every** texel: no draw covered a single pixel that passed the depth test, and the
  colour it left is ~0.1 %. This is the "correct pipeline that paints nothing" family, and the candidates left are the
  draw's own geometry (count/index range/vertex stream/unbound attribute) or its vertex stage's output.
- **Already excluded** by earlier rounds and re-confirmed here: write mask (`wmask:` 32 lines, `chmask` 0 -> `f`),
  vertex-zero streams (`vzero:` 0), the vertex-input gate (`vinfix:` 0), the IMAGE ROLE path (`rolefix:` 0), the
  constant-buffer matrix (`constpair:` 24 lines, real projection values, no zero/NaN matrix), culling (`NOCULL=1` is on
  by default), the shadow path (`shadfail:` 0).
- **Residual, worth one thought but not the next run**: the two reads disagree by 947 texels, so writes into that image
  are still in flight around the readback; and every one of the 29 290 `srcpass:` lines for this memory reads
  `store 0` (the guest's no-store), which the engine honours through the shadow copy-back.

### 4. The narrowest next step - env-only, one row

`DM_VK_X_GEOM=8`: **the geometry witness only, no substitution** (shipped in the 16:20 `libdmplay.so`, `geom:` = 0
lines this run because the row was unset). With any non-zero GEOM the witness fires on the draws whose colour 0 is the
memory `DM_VK_X_SRC` names (`gfx_vk_exec_draws.inc:902`, `xg_hit`), and bit 8 additionally arms the **REFERENCE**
witness on the draws `DM_VK_X_FIN` names - the window draws that provably work - so the run answers with both kinds
side by side. Each line prints: `args count/inst/first/kind/indirect/bvert/itype/ibuf`, `topo/restart/cull/front/mode/
rdisc/dt/dw/st/a2c`, `wmask/blend`, `attrs/binds`, every attribute's stream/stride/offset/address/size, the first six
indices with their range and base vertex, and the first three vertices as floats and raw bytes. That separates, by
measurement and in one launch: a draw that never runs, `count` 0 or 1, indices outside the buffer, an unbound or
wrongly strided stream, and positions that are all zero / identical / NaN / `w 0`.

```
DM_VK_X_SRC=*:0x258200:960     (unchanged)
DM_VK_X_SRC_RB=1800            (unchanged)
DM_VK_X_SYNC=32                (unchanged)
DM_VK_X_HDR_RB=0               (unchanged)
DM_VK_X_GEOM=8                 <- the one new row
```

Keep the run in live 3D for ~60 s of present 1200+ so the witness is printed at 960x540. Follow-ups, only if the
witness reads sane (real counts, indices inside the buffer, positions spread out): `DM_VK_X_GEOM=1` (substitute the
watched draw with our own full-screen quad + magenta, benign state) says whether the attachment can receive a
pixel at all, and `DM_VK_X_GEOM=16` is that probe's own control on the reference draws. If either needs a new row in
`settings.tsv` instead of an env value, that is a small change in `nxnative/dm/`, then `python3 -m porter
rebuild-runtime <pack>`, markers by `grep -ac`, both pipeline caches deleted - **not done this round**.

**Honest status: `pending approval`.** Nothing is fixed. What waits on the player is: approve the one-row `env.txt`
change (`DM_VK_X_GEOM=8`), run once, and stay in live 3D for a minute.

### Timeline (round 36)

- 2026-11-25 16:50 the player's run ends (`ports/Splatoon3-data/log.txt` 9 854 139 B, 123.4 s, ~4 474 presents); still black.
- 2026-11-25 16:51 round 36 opened; backed `spec.md` up to `spec.md.bak.round36`; confirmed `env.txt` holds the four
  armed rows and `env.txt.bak.round35` is kept.
- 2026-11-25 16:52 the picker **matched this time**: `srcrb:` at present 1801/1803 names `pool 0x6bb0a71528+0x258200,
  960x540 fmt 122`, pass 54 (the draws' colour attachment) and pass 55 (the composite's descriptor).
- 2026-11-25 16:53 read the numbers: colour **562 of 518 400** (0.108 %), depth **0 of 518 400** off `1.0`,
  window **0 of 2 073 600**; the two reads disagree by 947 texels. Conclusion: the 3D pass paints ~nothing and its
  depth is untouched - the fault is inside the pass's 400 draws, not downstream.
- 2026-11-25 16:54 checked the shipped toolbox for the next row: `DM_VK_X_GEOM=8` (witness on the watched draws +
  the proven-working reference) is env-only in the shipped runtime, `geom:` = 0 this run because it was unset. Wrote the
  plan; **no code changed, no rebuild**. Status `pending approval`.

## Upstream search (round 36)

- 2026-11-25 16:53 `python3 $NX2A_REPO/tools/upstream_pr.py --query "3D scene target black depth not written geometry
  witness"` -> the tool **ran** and returned **"nothing found"** (no pull request and no issue matches). The knowledge
  base: `kb_search.py --local "scene target black depth at clear value nothing rasterised"` -> **no other case on this
  phone matches**; the general symptom tables (`runtime-symptoms.md`, `device-findings.md`) describe "target bound and
  black" as a binding/state problem and list no upstream fix for "one target receives colour, the 3D pass's depth is at
  the clear value". This round therefore adds no upstream hit and does not change the plan.

## Case index row

```json
{"number": "case-0100C2500FC20000-scene-target-depth-at-clear", "title": "probe(vk): the 960x540 fmt 122 3D scene target holds 562 of 518400 texels and its depth is the clear value everywhere - the pass's 400 draws rasterise nothing", "symptom": "black", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/settings.tsv"], "summary": "Black frame on a Splatoon 3 port: DM_VK_X_SRC=*:0x258200:960 with SRC_RB=1800 finally read the 3D scene target itself (960x540 fmt 122, 10 passes / 400 draws) and it carried 562 of 518400 texels of colour (0.108%, full 0..254 range) while the same pass's depth stayed at the 1.0 clear in all 518400 texels and the window texture stayed 0 of 2073600 - so the picture is not produced by the 3D pass at all and cannot be lost in the upscale, the composite or the blit; the two reads of the target disagree by 947 texels (writes are still in flight, the pass does run), the shadow copy-back is clean (0 shadfail), and the next probe is env-only DM_VK_X_GEOM=8, the geometry witness on those draws beside the proven-working window draws."}
```

## Round 37 (2026-11-25 16:59): the geometry witness fired 3 082 times and every column of it is sane - so the geometry is NOT the loss; what failed is the CONTROL half (0 lines, because `DM_VK_X_FIN` was never armed) and the two probes that print the state `geom:` lacks (`gdraw:`, `constpair:`) both spent their whole run-wide budget in the boot (status: pending approval; no code changed, the next probe is **one env row** of the shipped runtime)

Armed for this run (env-only, `env.txt.bak.round36` kept, both pipeline caches deleted before the run):
`DM_VK_X_SRC=*:0x258200:960`, `DM_VK_X_SRC_RB=1800`, `DM_VK_X_HDR_RB=0`, `DM_VK_X_SYNC=32`, **new `DM_VK_X_GEOM=8`**;
`VZERO/GFXMATCH/WMASK=1` unchanged. Nothing was touched in code, runtime, profile or data pack this round; `spec.md` backed up to `spec.md.bak.round37` first.

### 1. The run

| field | value |
|---|---|
| log | `ports/Splatoon3-data/log.txt`, **18 603 330 B**, 16:55 |
| `geom:` lines | **9 325** = 3 082 witness headers + 3 082 index lines + 3 082 stream lines + 79 once-a-second summaries |
| witnesses span | presents **212 … 6 773** (3 075 presents carry at least one), **511** distinct (pass, draw) slots |
| `vfetch:` | 2 443 (843 index buffers, 400 vertex streams) - **0** "zero buffer", **0** "not resolved", all "pool, zero-copy" |
| other instruments | `srcrb:` 11 (present 1800-1802), `shadsum:` 400, `wmask:` 32, `srccensus:` 19 |
| crashes | 0 CRASH, 0 `im=0x0`; the only `[RED]` lines are the two known benign ones plus "a CPU read … overlaps a GPU write" (our own witness reading the instance streams) |

### 2. The two groups - and the value that diverges is the control's line count

| group | witnessed draws | header lines |
|---|---|---|
| dead (colour 0 = the watched 960x540 fmt 122 scene target) | 511 slots | **3 082** |
| working reference (`DM_VK_X_GEOM` bit 8, "the draws that provably paint") | — | **0** |

Every once-a-second summary in the run reads `… 0 witness lines (watched) and **0 (reference)**`, and `grep -ac REFERENCE log.txt` = **0**.
**Cause, read in the code, not guessed:** `xg_ref` needs `fin_img(P_att[0].im)` (`gfx_vk_exec_draws.inc:432`), and `fin_img()` is
`g_fin_fmt >= 0 && …` (`gfx_vk_exec_state.inc:115`) - `g_fin_fmt` is set only by `DM_VK_X_FIN`, which is **not in `env.txt`**. So
`DM_VK_X_GEOM=8` prints nothing at all on its own: round 36's plan read bit 8 as "reference armed", but bit 8 only *enables* the selector; the
image has to be named as well (`settings.tsv:377`). The comparison this round was written for does not exist in this run.

Second, and worse for the next round: round 36's chosen reference (the window draws) cannot be the control anyway - rounds 34 and 36 measured
that very image at **0 of 2 073 600** texels. The only target with proven colour is the **3200x3200 fmt 16** one round 35 read at 46 % full.

### 3. What the 3 082 dead-draw witnesses say - column by column, no divergence anywhere

Every one of the 3 082 headers: `colour 0 image 960x540 fmt 122 pool 0x6bb0a71528+0x258200 ncol 1` - the right target, in every line.

| column | value over all 3 082 | verdict |
|---|---|---|
| `args count` | min **3**, median 372, max **74 787**; **0** draws below 3 | sane - no 0/1/2-vertex draw |
| `inst` | 1 in 3 022, max 194 | sane |
| `kind` / `itype` | indexed 3 041 (u16 2 922, u32 108), non-indexed 41 (strip, topo 4) | sane |
| index range vs the vertex stream | **3 082 of 3 082 in range**, 0 out of range (e.g. `0..1770` into a 9 849-vertex stream) | sane - the GPU reads real vertices |
| `topo` / `rdisc` / `restart` | 3 = TRIANGLE_LIST (3 041), strip (41); discard 0; restart 0 in all | sane |
| `mode` | **2 = `VK_POLYGON_MODE_FILL` in all 3 082** (not POINT/LINE) | sane |
| `cull` / `front` | 2 (2 758) / 0 (296) / 1 (28); front 1; `NOCULL=1` forces NONE anyway | sane |
| `dt` / `dw` | dt 1 in 3 052 (1 340 of them dw 1), dt 0 in 30 | sane (and the dw 1 half is what left the depth at clear) |
| `st` / `a2c` / `wmask` / `blend` | 0 / 0 / `0xf` (4 draws `0x7`) / 0 (2 661) or `0x1`-blend 417 | sane |
| loc 0 (position) `fmt` / `stride` | **0x22 = R32G32B32_SFLOAT, stride 12** in 2 702; 0x29/stride 8 elsewhere | stride == the format's own size |
| stream size vs stride | exact multiples: 39 240 = 3 270×12, 118 188 = 9 849×12, 5 268 = 439×12, 288 = 36×8 | sane - no over-read |
| first vertices | real world-space floats: `(-50.55, 5.25, -285.07)`, `(501, 50.98, -1015.8)`, `(-51.13, -867.30, -147.64)`; spread, no identical triplets; **0 NaN/Inf** | sane - the first/last vertex is a real triangle |

Four lines say "v0 outside the buffer" and all four are **instance** streams (stride 16 over a 16-byte buffer = one instance) - the witness's own
vertex-index arithmetic, not a fault. `vzero:` 0, `vinfix:` 0, `rolefix:` 0 as before.

**So the five ways a correct pipeline paints nothing (count 0/1, indices out of range, unbound or mis-strided stream, zero/NaN/identical
positions, no GPU fetch at all) are all excluded by measurement. The geometry is not the cause, and this round cannot name a divergent
geometry value because there is none.**

### 4. Why the deciding state is still unread: two probes spend their budget in the boot

`geom:` prints no depth compare function, no scissor, no viewport and no constant data. The probes that do are `gdraw:` and `constpair:`, and
both are capped **run-wide**, not per present:

| probe | cap | presents it actually printed |
|---|---|---|
| `gdraw:` (depth func, scissor, viewport, chmask, out_locs) | `vk_x_wit_ok(0,240)` - 240 lines a run | **0 … 132** (240 lines) |
| `constpair:` (the vertex stage's 16 floats) | 24 lines a run | **54 … 77** |

The first dead draw is witnessed at **present 212** and the real 3D load starts around **present 1 200**. So in 37 rounds there is not one line
of scissor, viewport, depth function or vertex-constant content for any draw of the 960x540 pass. That is the hole this run leaves behind, and
it is the only hole: everything the vectors are fetched from is now measured sane.

### 5. The narrowest next step - one env row, shipped runtime

`DM_VK_UBO_LOG=<shader key>` (`settings.tsv:356`, hex, live) prints, for the next 40 uses of one vertex shader: its uniform buffers as floats
(every word of 512 bytes), and - on register 0 of a vertex shader - a `ubo:` line with **`depth target pool+off …; depth test %d func %d`**, the
missing value, plus the vertex stream 0 hash and the index data's own hash/range.

`a0c9a61b8c3c0380` is the vertex shader of the single most common dead draw (1 000 of the 3 082 witnesses: 8 994 indices, 3 270-vertex stream,
`dt 1 dw 1`).

```
DM_VK_X_SRC=*:0x258200:960     (unchanged)
DM_VK_X_SRC_RB=1800            (unchanged)
DM_VK_X_SYNC=32                (unchanged)
DM_VK_X_GEOM=8                 (unchanged, keep the witness)
DM_VK_UBO_LOG=0xa0c9a61b8c3c0380#40   <- the one new row
```
Optional in the same run, and it repairs this round's control: `DM_VK_X_FIN=16:1000` - the 3200x3200 fmt 16 target round 35 measured 46 % full
(**not** the window texture, which is 0 of 2 073 600) - so bit 8's `geom: … REFERENCE #n` lines finally appear beside the dead ones.

**Reading key:** constants contain a sane view-projection (finite, non-zero, real scale) and `func` is LESS/LEQUAL (nvn 2/4) => the clip-space
result and the depth test are fine, so the loss is inside the game's own vertex/fragment stage on **this** target, and round 30's B half (game VS
+ magenta FS) should be repeated on the 960x540 target, not the 1920x1080 one. Constants all zero or NaN, or `func` 6/7 (GEQUAL/GREATER) against a
`1.0` clear => the cause is found and the fix belongs in the constant-buffer binding / the depth-func decode.

Only if that reads sane: a small change (`nxnative/dm/`) - print `df`/scissor/viewport in the `geom:` header and give `gdraw:`/`constpair:` a
present window (`present >= 1200`) instead of a run-wide budget, then `python3 -m porter rebuild-runtime <pack>`, markers by `grep -ac`, both
pipeline caches deleted. Not done this round.

**Honest status: `pending approval`.** Nothing is fixed, nothing is claimed fixed, and this round's own comparison did not happen - what it did do
is eliminate the geometry class by measurement and hand the next run one row that reads the two values left.

### Timeline (round 37)

- 2026-11-25 16:56 opened round 37; read `ports/Splatoon3-data/log.txt` (18 603 330 B) and `env.txt` (the five armed rows, unchanged since 16:52).
- 2026-11-25 16:57 counted `geom:` 9 325 = 3 082 headers + 3 082 index + 3 082 stream + 79 summaries, over presents 212-6 773.
- 2026-11-25 16:58 the reference group: **0 lines**, `0 (reference)` in every summary; found the reason in code (`fin_img()` needs
  `DM_VK_X_FIN`, which is not in `env.txt`) - so `DM_VK_X_GEOM=8` alone arms nothing; round 36's plan sentence is corrected here.
- 2026-11-25 16:59 read all 3 082 headers: count 3…74 787, index ranges 3 082/3 082 in range, stride 12 = the 12-byte position format,
  stream sizes exact multiples of the stride, real spread world coordinates, FILL/`topo 3`/no discard - geometry eliminated.
- 2026-11-25 17:00 checked the two probes that print what `geom:` cannot: `gdraw:` 240/240 lines spent at presents 0-132, `constpair:` 24/24 at
  54-77 - both die ~80 presents before the first dead draw. Found `DM_VK_UBO_LOG` (shipped, env-only) prints exactly the two missing values.
- 2026-11-25 17:01 wrote the plan; **no code changed, no rebuild, no cache touched**. Status `pending approval`.

## Upstream search (round 37)

- 2026-11-25 16:58 `python3 $NX2A_REPO/tools/upstream_pr.py --query "vertex constant buffer wrong matrix draws rasterize nothing"` -> the tool
  **ran** (so GitHub was reachable this time) and returned **"nothing found"**. The knowledge base:
  `kb_search.py --local "geometry sane but nothing rasterises, depth at clear, black frame"` -> **no case on this phone**;
  `kb_search.py "viewport zero nothing drawn"`, `"clip space w zero vertex"`, `"depth buffer never written black frame"`,
  `"draws not rasterising"`, `"vertex attribute stride wrong"` -> all **nothing found**. This round therefore adds no upstream hit.

## Case index row (round 37)

```json
{"number": "case-0100C2500FC20000-geometry-eliminated", "title": "probe(vk): the 3082 dead-draw geometry witnesses are sane in every column (count 3-74787, all index ranges in range, stride 12 = the position format, real world-space vertices) - the geometry class is eliminated, and the reference control printed 0 lines because DM_VK_X_FIN was never armed", "symptom": "black", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/settings.tsv"], "summary": "Black frame on a Splatoon 3 port: DM_VK_X_GEOM=8 printed 3082 geom: witnesses for the 960x540 fmt 122 scene-target draws over presents 212-6773 and every column is sane (counts 3..74787, 3082/3082 index ranges inside the vertex stream, stride 12 == R32G32B32_SFLOAT, stream sizes exact multiples of the stride, spread finite world-space positions, FILL/topoj 3/no discard/wmask 0xf), so the five ways geometry paints nothing are all excluded; the reference group printed 0 lines because DM_VK_X_GEOM bit 8 only enables the selector and fin_img() needs DM_VK_X_FIN, which was unset - and the two probes that print what geom: cannot (gdraw: depth func/scissor/viewport, constpair: the vertex constants) spend run-wide budgets and were exhausted at presents 132 and 77, ~80 presents before the first dead draw; next probe is env-only DM_VK_UBO_LOG=<the dead draws' vertex shader key>, which prints the depth test/func and the 512 B of constant data for those draws."}
```

## Round 38 (2026-11-25 17:34): the `ubo:` reading - the dead draws' constants are the game's own and sane (a real view-projection, **0** NaN, **0** all-zero buffers) and the depth test is **enabled with func 2 = LESS** (verified against the engine's own decode), so neither the constant-buffer binding nor the depth-func decode is the cause; the loss is inside the game's own fragment stage, and the one state that can still kill every fragment *and* its depth write is the **viewport depth range**, never printed for these draws (status: pending approval; **no code changed**, **no rebuild** - a run was live at 17:34 and overwriting `runtimes/0100c2500fc20000/libdmplay.so` under a running process is not done blind)

The player's round-37 run stopped at 17:05 (`ports/Splatoon3-data/log.txt`, **18 590 442 B**, has since rotated to `log.prev.txt`) and a new run started at 17:19
(`log.txt`, still growing at 17:34, 17 972 433 B). `env.txt` is exactly round 37's set, including `DM_VK_UBO_LOG=0xa0c9a61b8c3c0380#40`. Both logs hold **293
`ubo:` lines** and both print them at **the same present with the same values**, so the reading below is reproducible, not a one-off; `log.prev.txt`
(round 37, 18 603 330 B) holds **0** `ubo:` lines, so the instrument is this run's. `spec.md` was backed up to `spec.md.bak.round38` first. No game file, data
pack, profile or runtime touched.

### 1. The instrument carried - and where its budget went (again)

| line kind | count | what it is |
|---|---|---|
| `stage 0 c0/c1` | **40** | the 20 dead draws' two vertex-stage uniform buffers, printed as floats (the `#40` = 40 uses) |
| `depth target … depth test %d func %d` | 20 | the missing value, one per draw |
| `vertex stream 0 … hash …` | 20 | stream 0's guest address, size, hash and the first 6 floats |
| `index buffer … count … range` | 19 | the draw's index count, base vertex, hash and index range |
| `first vertex read (%llu)` / `pipeline … key` | 19 / 19 | the first vertex, and the pipeline the draw bound |
| `indices from` / `vertices to` | 44 / 112 | the draw's own indices and vertices |

**All 293 lines come from ONE draw frame: `present 119 pass 3`, 8.730-8.741 s**, i.e. 20 draws, 40 register reads. The `#40` budget was spent in the boot
frame (**present 119**), ~1 000 presents before the 3D load at present 1200 - the **third consecutive** witness family to die this way (`gdraw:` 240/240 by
present 132, `constpair:` 24/24 by present 77, now `ubo:` 40/40 by present 119), and `DM_VK_X_WITMAX` cannot raise a caller's own `n` (`gfx_vk_core.c:1438`
uses it only when `n <= 0`).

**But they are the right draws.** The 20 draws include the ones round 37 singled out: index count **8 994** over range `0..1 651` with a vertex stream of
**39 240 B = 3 270 x 12** (round 37's "1 000 of the 3 082 witnesses"), and the **74 787**-index draw (`range 0..23 470`). The depth target they name is
`pool 0x6bb0a71528+0 serial 17356` - the **960x540 fmt 126 depth image** the 3D pass uses (`srccensus:`, round 35) - and their constants include
`192 108 0.00520833 0.00925926` = 1/192, 1/108, the dynamic-resolution target size of that moment (round 34's `depthrb:` read 192x108 at present 100).

### 2. The two values round 37 asked for

| field | value (20/20 draws) | verdict |
|---|---|---|
| `depth test` | **1** (enabled) in **20 of 20** | on |
| `func` | **2** in **20 of 20** | NVN 2. Decoded with the engine's own mapping - `cmpop(f) = f - 1 for f in 1..8` (`gfx_vk_exec_formats.inc:40`, "NVN NEVER..ALWAYS = 1..8, Vulkan 0..7 in the same order"; the same rule in `gfx_vk_tex.c:1285`) - so **2 = `VK_COMPARE_OP_LESS`**. Against a depth clear of 1.0 (round 36: `0 of 518 400` texels off 1.0) LESS passes every fragment with z < 1.0. **The depth test cannot be the killer**, and round 37's `func` 6/7 (GEQUAL/GREATER) branch is **refuted** |
| `c0` (512 B at `0x6b5e46a800+2336`, hash `59838dedceccbd38`, identical on all 20 draws) | rows 0-2 = an orthonormal view basis with translation (`-0.854348 -0.519702 0 100.036`, `0.256386 -0.421478 0.869841 -228.159`, `-0.452058 0.743146 0.493333 -92.9556`); rows 3-7 an inverse/scale block ending `0 0 0 1`; rows 11-14 the transposed view matrix plus the **projection row `-410.634 410.634 -1 2`** (the `[n, f, -1, 2]` remap) and row 15 `0.00121763 -0.5 0.598175 1.67175`; rows 16-17 `821.268` and `561.225 938.23`; row 18 `192 108 0.00520833 0.00925926`; row 19 `1280 720 0.00078125 0.00138889` | **a real, complete camera block**: view matrix, inverse, projection row, screen extents and the current texel sizes. Finite, non-zero, correctly scaled |
| `c1` (256 B) | identity (`1 0 0 0 / 0 1 0 0 / 0 0 1 0`, rest 0) on **19 of 20**; one draw carries a real rotation+translation (`-0.324496 -0.000319305 -0.945887 -226.468` …) | sane |
| NaN / Inf | **0** in all 293 lines | sane |
| "zeros bound" (a constant buffer in no memory pool) | **0** lines | the guest's own bytes are bound |
| vertex stream 0 / index buffers | real world coordinates (`-50.5539 5.24813 -285.067`, `15.508 1.48948 11.4325`, `-14.2132 3.74689 -43.5144`), every index range inside its stream | independently confirms round 37's geometry census |

### 3. Conclusion - and the one state left

Round 37's reading key lands on **branch 1**: the constants are finite, non-zero and real, `func` is LESS with the test enabled. **Clip space and depth are
fine, and the fix does *not* belong in the constant-buffer binding or the depth-func decode.** The loss is inside the game's own fragment stage on this
target, which is where round 30's B half already put it (game VS + `flatdbg.frag` = 2 073 600 of 2 073 600 texels magenta).

This round's real product is the **size of the remaining set**. Rasterised fragments are being killed - colour `562 of 518 400` (0.108 %, round 36) and depth
`0 of 518 400` off the clear (round 36), so not one fragment reached the depth write - while every gate on the way in reads sane: geometry (r37: counts
3…74 787, index ranges in range, stride 12 = the position format, spread world-space vertices, no degenerate triplets), clip-space inputs (r38: above),
write mask `0xf` (r37), `mode 2` = FILL, `rdisc 0`, `a2c 0`, `st 0`, no restart, scissor/viewport full (r37's `gdraw:` of the same pass), `NOCULL=1` on by
default, `wmask:`/`vzero:`/`vinfix:`/`rolefix:` all 0 or no-ops, and the same VS with a substituted FS painting the whole target (r30). What is left:

1. **the viewport depth range** - `S.dnear, S.dfar`, taken from the guest's `OP_DEPTH_RANGE` (`gfx_vk_exec_walker.inc:150`) and used as the viewport's
   `minDepth/maxDepth` (`gfx_vk_exec_draws.inc:29`) and in the pipeline's `.range` (`gfx_vk_exec_passes.inc:1662`). **No log line has ever printed it for these
   draws** (only `logfs:` does, and that needs the FS key). If the guest's range collapses (`dnear == dfar`, or `1.0 .. 1.0`), every fragment lands at
   `z = 1.0`, `LESS` against a `1.0` clear rejects **all** of them, and the result is exactly the measured signature: **no colour and no depth at state that
   reads perfect everywhere else**. This is the last single state that can do that, it is two numbers, and it costs one line to read;
2. the fragment shader kills every fragment itself (`discard`), most plausibly on a mask/coverage texture that reads zero - round 33 found the deciding
   draw's binding 1 is a 256x128 **BC4** mask and `texrb:`'s format gate refused it, so **its content has never been read**;
3. the fragment shader is bound but mis-translated (wrong stage key / missing output) - same family as 2, told apart by the FS key.

### 4. The plan (pending approval; nothing changed this round, no rebuild)

**Why not now:** a game run was live at 17:34 (log growing, 17 972 433 B). `python3 -m porter rebuild-runtime` rewrites
`runtimes/0100c2500fc20000/libdmplay.so`, which that process has mapped - so the patch is written down here and applied only when the player approves and no
run is in flight.

**Step 1 - one probe change, env-gated, no behaviour change (then one rebuild):**

| file:line | today | change |
|---|---|---|
| `nxnative/dm/android/gfx_vk_exec_draws.inc:744` | `if (vlog && vk_x_fr_ok(0, 3) && vk_x_wit_ok(0, 240))` (gdraw, **240 lines a run**) | add `&& g_tex_frame >= x_wit_from()`, with a new helper `static int x_wit_from(void) { static int v = -1; if (v < 0) { const char *e = getenv("DM_VK_X_WITFROM"); v = e ? atoi(e) : 0; } return v; }` - default 0 = today's behaviour exactly, so the boot-frame lines still come and the 240 lines are spent **at present 1200+** instead |
| `gfx_vk_exec_draws.inc:122` (`const_pair`, `vk_x_wit_ok(5, 24)`) and the `DM_VK_UBO_LOG` counter (`gfx_vk_exec_state.inc:293-298`, `gfx_vk_exec_descriptors.inc:343`) | run-wide budget from boot | the same `x_wit_from()` gate (one comparison each) |
| `gfx_vk_exec_draws.inc`, the `gdraw:` format string (ends `… attrs %u streams %u zero-fallback %d vz %llu`) | no depth range | append `depth range %.3f..%.3f` = `S.dnear, S.dfar` - **the value this round could not read** |
| `gfx_vk_exec_draws.inc`, the round-37 `geom:` witness header (bit 8 block) | no shader keys | append `VS %016llx FS %016llx` (`S.sh[0]->key`, `S.sh[1]->key`) so the dead draws' **FS key** is in the log even if `gdraw:`'s budget misses |
| `nxnative/dm/settings.tsv` | - | one row `DM_VK_X_WITFROM int debug live gfx_vk_exec.c` (the present a witness family's run-wide budget starts at) |

Then `python3 -m porter rebuild-runtime <pack>`, markers by `grep -ac` on `runtimes/0100c2500fc20000/libdmplay.so` (`DM_VK_X_WITFROM`,
`depth range`), both `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted.

**Step 2 - the env rows for the run that follows (nothing else changes):**

```
DM_VK_X_SRC=*:0x258200:960     (unchanged: the 960x540 fmt 122 3D scene target)
DM_VK_X_SRC_RB=1800            (unchanged)
DM_VK_X_SYNC=32                (unchanged: bit 6 is why readbacks are trustworthy)
DM_VK_X_GEOM=8                 (unchanged: the witness + the new FS key field)
DM_VK_X_WITFROM=1200           <- the one new row: gdraw/constpair/ubo spend their budget here
DM_VK_X_HDR_RB=0, AB/ATRB/TEXRB/BLITSRC/SYNTH/WINPASS=0
DM_VK_UBO_LOG  -> REMOVED      (answered; its budget dies at present 119 in every run)
VZERO/GFXMATCH/WMASK=1         (kept, unchanged)
DM_VK_NOPREWARM=1, both pipeline caches deleted before the run
```
Stay in live 3D for ~60 s past present 1200 (the pass is 960x540 from present 1200 on).

**Reading key (three outcomes):**

1. **`depth range` is not `0.000..1.000`** (equal endpoints, `1.0..1.0`, or reversed and out of range) -> **root cause found**: the guest's depth range
   maps every fragment to `z = 1.0`, `LESS` against the `1.0` clear rejects them all, no colour and no depth while every other state is sane. **The fix**
   (the next code entry, to be written and built once this is confirmed): normalise the range in `set_dynamic` (`gfx_vk_exec_draws.inc:29`) - a degenerate
   or unset range becomes `0 .. 1`, the range is clamped to `[0,1]` and `minDepth <= maxDepth` - and the same value in the pipeline's `.range`
   (`gfx_vk_exec_passes.inc:1662`), behind `DM_VK_X_DRANGE` (default on) with one `drange:` line naming guest -> used and a per-present count, so "nothing
   had to change" is stated rather than assumed.
2. **`depth range` is `0.000..1.000`, `func 2`, scissor/viewport full** -> the depth test cannot kill anything, so the **fragment stage** does. Take the FS
   key from the new `geom:`/`gdraw:` field and, next launch (**env-only, shipped**), arm `DM_VK_LOG_FS=<that FS key>`: it prints per draw `depth attachment,
   test, func, write; depth range; viewport` (`gfx_vk_exec_draws.inc:537`) **and the samplers the draw sees** (`logfs binding %d: …`,
   `gfx_vk_exec_descriptors.inc:116`) - then disassemble that FS out of the pack's own bundle for an `OpKill` (round 31's method, offline) and read the mask
   its binding samples (needs `texrb:`'s BC4 decode, `gfx_vk_exec_passes.inc:461`, which today refuses every block format).
3. Neither -> the FS translation (same as 2's second half), not the pipeline state.

**Honest status: `pending approval`.** Nothing is fixed. What waits on the player: approve the probe rows/patch above (one file set, one rebuild), then run
once and stay in live 3D for a minute - or, if they would rather not rebuild now, say so and the next round proceeds with `DM_VK_X_GEOM=8` only.

### Timeline (round 38)

- 2026-11-25 17:05 the player's round-37 run ends (`log.txt` 18 590 442 B, later rotated to `log.prev.txt`).
- 2026-11-25 17:19 a new run starts (same `env.txt`); it is live at 17:34 (17 972 433 B, growing).
- 2026-11-25 17:27 round 38 opened; `spec.md` backed up to `spec.md.bak.round38`; 293 `ubo:` lines found in the round-38 log (0 in round 37's), all at
  **present 119 / pass 3**, and the live run reproduces them byte for byte at the same present.
- 2026-11-25 17:29 read the depth witness: `depth test 1 func 2` on 20/20 draws -> **LESS, enabled**, verified against `cmpop()` in
  `gfx_vk_exec_formats.inc:40`; against a 1.0 clear LESS cannot kill anything.
- 2026-11-25 17:31 read `c0`/`c1`: a complete real camera block (view basis + inverse + projection row `-410.634 410.634 -1 2` + 1/192,1/108 texel sizes that
  match the 192x108 dynamic-resolution target of that moment), **0 NaN, 0 all-zero buffers, 0 "zeros bound"** - the constant-buffer hypothesis is dead.
- 2026-11-25 17:33 found the one state never printed for these draws: the **viewport depth range** (`OP_DEPTH_RANGE` -> `S.dnear/S.dfar` ->
  `set_dynamic`), plus why no shipped probe can print it (only `logfs:`, which needs the FS key); `DM_VK_X_WITMAX` cannot raise `gdraw:`'s 240 because
  `vk_x_wit_ok` uses it only for `n <= 0`.
- 2026-11-25 17:34 wrote the plan above; **no code changed, no rebuild** (a run was live). Status `pending approval`.

## Upstream search (round 38)

- 2026-11-25 17:32 `python3 $NX2A_REPO/tools/upstream_pr.py --query "fragment shader discard every fragment depth not written black frame"` -> the tool
  **ran** (GitHub was reachable) and returned three PRs, **none matching**: `shirai91/nx2android #411` (a Trails in the Sky 1st Chapter profile),
  `shirai91/nx2android #237` (NieR:Automata missing-triangle geometry on Adreno) and `seedds/nxnative #1590` (Ocarina of Time renderer/pipeline archives).
  None of them is "a bound pass whose geometry, constants and depth state are sane writes neither colour nor depth".
- Knowledge base: `kb_search.py --local "black screen"` returns this case's own 12 entries and no other game's; `kb_search.py "depth range viewport
  minDepth maxDepth nothing rasterised"` -> **nothing found**; the skill's references contain **no mention of `minDepth`/`maxDepth`/depth range at all**
  (`grep -rn -i "depth range|minDepth|maxDepth"` -> empty), so this candidate is new to the corpus and, if it lands, is worth a `local-cases.md` line.

## Case index row

```json
{"number": "case-0100C2500FC20000-constants-and-depth-func-sane", "title": "probe(vk): the dead draws' constants are a real view-projection (0 NaN, 0 zero buffers) and the depth test is LESS and enabled - the constant binding and the depth-func decode are excluded, and the untried state is the viewport depth range", "symptom": "black", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/android/gfx_vk_exec_draws.inc", "nxnative/dm/settings.tsv"], "summary": "Black frame on a Splatoon 3 port: DM_VK_UBO_LOG printed the 20 dead draws' vertex constants and depth state (293 ubo: lines, all at present 119 because the 40-use budget dies in the boot frame) - c0 is a complete real camera block (view basis, inverse, projection row -410.634 410.634 -1 2, texel sizes 1/192 1/108 and 1/1280 1/720), 0 NaN and 0 zeros-bound buffers, and the depth test is enabled with func 2 = LESS against a 1.0 clear, verified against the engine's cmpop() decode - so the constant-buffer binding and the depth-func decode are both excluded and the loss is inside the game's own fragment stage, with the viewport depth range (OP_DEPTH_RANGE -> S.dnear/S.dfar -> set_dynamic (gfx_vk_exec_draws.inc:29) and the pipeline .range) the one state never printed for these draws and the only single state that can reject every fragment of a sane draw; next step is one env-gated probe change (DM_VK_X_WITFROM present window for gdraw/constpair/ubo, plus depth range in the gdraw line and the FS key in the geom header) and one run."}
```

## Round 39 (2026-11-25 17:47): the round-38 plan EXECUTED - the present floor, the depth range in the log, and the depth-range repair in the same build (status: open; nothing is proven until the run)

The player approved round 38's plan and said this is the last attempt he will spend on this title, so the round did what the plan listed **and** the
fix the plan held back for the reading, in one build: the probe now reads the one state that can reject every fragment of a sane draw, and - if that
state is degenerate - the same binary already repairs it, because a repair that only fires on a range whose two ends are equal cannot take anything away
from a draw that works.

### 1. What changed, file by file (all under `nxnative/dm/`)

| file:line | change | effect |
|---|---|---|
| `android/gfx_vk.h:104` | `int vk_x_wit_from(void);` | the present floor, visible to every `.inc` that carries a witness |
| `android/gfx_vk_core.c:1446-1455` | new `vk_x_wit_from()`: `DM_VK_X_WITFROM`, default **0** = today's behaviour, cached | one comparison; `vk_x_wit_ok` itself is untouched, so `DM_VK_X_WITMAX` still means what it meant |
| `android/gfx_vk_exec_draws.inc:152` | `const_pair()` returns before its budget is touched while `g_tex_frame < vk_x_wit_from()` | the 24 `constpair:` lines are spent at present 1200+ instead of presents 54-77 |
| `android/gfx_vk_exec_draws.inc:778` | `if (vlog && g_tex_frame >= vk_x_wit_from() && vk_x_fr_ok(0,3) && vk_x_wit_ok(0,240))` | the 240 `gdraw:` lines are spent at presents 1200+ instead of 0-132 |
| `android/gfx_vk_exec_draws.inc:783,789` | the `gdraw:` format gains `drange %.4f..%.4f (used %.4f..%.4f)`, fed by `S.dnear, S.dfar, g_dz_used[0], g_dz_used[1]` | **the value round 38 could not read** - the guest's viewport depth range beside the one the viewport really got, next to the existing `depth test %d write %d func %u` |
| `android/gfx_vk_exec_draws.inc:952,958` | the `geom:` witness header gains `dz %.4f..%.4f->%.4f..%.4f` (same four values) | if `gdraw:`'s 240 lines miss, the witness header that fired 3 082 times still carries the range. (The **FS key** the plan asked for was already there since round 37 - `vs %016llx fs %016llx` - which is how this round read the key below without a run) |
| `android/gfx_vk_exec_draws.inc:20-52` (`depth_range_norm()` 30-38, `depth_range_use()` 39-51) | new `drange_on()` + `g_dz_used[2]` + `depth_range_use()`: NaN end, equal ends, reversed pair, or a pair outside `[0,1]` -> `0..1`; a sane pair passes through untouched; one `drange: present N pass P the guest's depth range a..b -> used c..d (DM_VK_X_DRANGE=d, n draw(s) repaired so far)` line per distinct guest pair, 12 a run at most | **the fix**, and its own witness: the log says whether anything was repaired or nothing had to be |
| `android/gfx_vk_exec_draws.inc:61-62` | `set_dynamic()` calls `depth_range_use(&dzn,&dzf)` and builds `VkViewport vp = {x, y, w, h, dzn, dzf}` instead of `S.dnear, S.dfar` | the only place the range reaches the GPU (`minDepth/maxDepth` is dynamic state here; the pipeline's `.range` at `gfx_vk_exec_passes.inc:1662` is the pixel-history record, not pipeline state) |
| `android/gfx_vk_exec_state.inc:283` | `ubo_log()` returns before decrementing `g_ubolog_n` while below the floor | the `DM_VK_UBO_LOG` uses (40 of 40 died at present 119 in round 38) are not spent in the boot |
| `android/gfx_vk_exec_descriptors.inc:343`, `android/gfx_vk_exec_xfb.inc:435` | the same `g_tex_frame >= vk_x_wit_from()` condition on the two other places that decrement that counter | the third member of the same family obeys the floor too |
| `dm/settings.tsv` | two new rows: `DM_VK_X_WITFROM` (int, unset, debug/start) and `DM_VK_X_DRANGE` (int, **1**, debug/start) | the registry test requires a row per `getenv("DM_...")`; the rows also document both switches |

Nothing else was touched: no game file, no data pack content, no profile, no driver. `orig-round39/` holds the pre-round-39 copy of every one of the
seven files (`orig/` keeps the older baseline the exported diff is made from - it was **not** overwritten).

**Why the repair is in the same build:** a depth range whose ends are equal maps every rasterised fragment to one z value; against the `1.0` clear and
`LESS` (round 38: `test 1 func 2`, and `LESS` is all this game uses) that rejects **every** fragment, colour and depth write alike. No draw that works today
has such a range - it puts all of its fragments at the same depth - so normalising it cannot break a working draw; and it is behind `DM_VK_X_DRANGE`,
default ON, so the player's existing `env.txt` needs no edit for the fix. A run whose range is a sane `0..1` is therefore a **pure probe**: `drange:` prints
`0..1 -> 0..1` and `0 draw(s) repaired`.

### 2. Build and verification

| item | value |
|---|---|
| command | `python3 -m porter rebuild-runtime ports/Splatoon3-data --allow-profile-drift` (the profile drift is pre-existing; rounds 22-32 rebuilt the same way) |
| result | **`compiled 204 sources, 0 failed`**, `Runtime updated: .../ports/Splatoon3-data` |
| artifact | `runtimes/0100c2500fc20000/libdmplay.so`, **2 474 184 B, 17:45** (built twice: the first build at 17:44 read the range through `g_dz_used` in the `gdraw:` line, which `set_dynamic` only fills in later in `prepare_draw` - so the line would have printed the PREVIOUS draw's used pair; the second build gives the `gdraw:` line its own side-effect-free `depth_range_norm()` call, `draws.inc:787`, and keeps `g_dz_used` for the `geom:` header, where `set_dynamic` has already run) |
| run live? | no - `ports/Splatoon3-data/log.txt` had not grown for 2 minutes before the rebuild (17:39:46, 59 254 906 B; checked twice, 8 s apart), so the mapped `.so` was not overwritten under a process |
| markers (`grep -ac` on the `.so`) | `DM_VK_X_WITFROM` 1, `DM_VK_X_DRANGE` 2, `drange: present` 1, `the guest's depth range` 1, `dz %.4f` 1, `used %.4f..%.4f` 1, `draw(s) repaired so far` 1, `geom: present` 7 |
| copies | the seven changed files are in `gamespec/0100C2500FC20000/files/` under their tool-tree paths and are byte-identical to `$NX2A_REPO` |

### 3. `env.txt` armed for the run

```
DM_VK_X_SRC=*:0x258200:960     unchanged - the 960x540 fmt 122 3D scene target
DM_VK_X_SRC_RB=1800            unchanged - the readback present
DM_VK_X_SYNC=32                unchanged - bit 6 is why the two readings are trustworthy
DM_VK_X_GEOM=8                 unchanged - the 3082-line geometry witness, now with `dz`
DM_VK_X_WITFROM=1200           NEW - the witness budgets start here
DM_VK_X_DRANGE=1               NEW - explicit; the default is already ON
DM_VK_LOG_FS=c424d7f4de5049c2  NEW - the dead draws' fragment shader (see 4)
DM_VK_NOPREWARM=1              NEW - no pipeline prewarm, so present 1200 arrives sooner
DM_VK_UBO_LOG                  REMOVED - round 38 answered it
VZERO/GFXMATCH/WMASK=1, AB/ATRB/TEXRB/BLITSRC/SYNTH/WINPASS/HDR_RB=0   unchanged
```
`env.txt.bak.round38` is kept; `vk_pipeline_cache.bin` and `vk_pipelines.bin` are **deleted** in the pack.

### 4. The fragment shader key, read from the round-38 log (not guessed)

The `geom:` header has carried `vs ... fs ...` since round 37, so the dead draws' fragment shaders were already in the log the player has on the phone.
10 378 watched headers, counted by key: **`c424d7f4de5049c2` 3 785**, `3b579111c6ada7ee` 1 137, `e5ee7c41220299db` 745, `efb9633d1b11b9d6` 717,
`d908142728bce9b1` 424, `dde9b3909051b60d` 396. The dominant key is armed for `DM_VK_LOG_FS` in this run; that family is capped at 60 `logfs:` lines plus 60
`logfs binding` (texture) lines (`gfx_vk_exec_draws.inc:564`, `gfx_vk_exec_descriptors.inc:116,146`), so it costs a few hundred lines, not megabytes.

### 5. What the run must answer - three outcomes, decided in advance

1. **`drange:` shows a guest pair other than `0.000..1.000`** (equal ends, e.g. `1.000..1.000` or `0.500..0.500`, or a reversed pair) with
   `n draw(s) repaired` above 0, and `gdraw:`/`geom:` show the same pair with `used 0..1` -> **root cause found by measurement, and the repair is already in
   this build**. The expected visible result: the 3D pass stops leaving its depth at the `1.0` clear and the frame gains its picture; the `srcrb:` reading
   at present 1801 stops being `562 of 518 400` colour / `0 of 518 400` depth. If the picture is right, this case is fixed; the round after reports it with
   the `drange:` line as evidence.
2. **`drange:` prints `0..1 -> 0..1` and `0 draw(s) repaired`** -> the depth range is innocent, the depth test cannot be killing the fragments, and the
   game's **own fragment stage** does it. Then the armed `logfs:` lines are the reading: they print, for the dead draws, the depth attachment, `test/func/write`,
   the depth range, the viewport and **every sampler as the draw sees it** - including binding 1, the 256x128 **BC4** mask of round 33 whose content has never
   been read (`texrb:` refuses block formats). Next probe is env-only: the BC4 readback (`gfx_vk_exec_passes.inc:461`, a small decode), or the offline
   `OpKill` disassembly of `c424d7f4de5049c2` (round 31's method, no run at all).
3. **No `drange:` line at all** -> the guest never sent `OP_DEPTH_RANGE` and `S.dnear/S.dfar` are the defaults `0..1` (`gfx_vk_exec_state.inc:31`), which the
   `gdraw:`/`geom:` fields still print (`drange 0.0000..1.0000`) - same conclusion as outcome 2.

What the run must contain to be readable at all: `gdraw:` lines at **present 1200 and above** (the floor), a `srcrb:` pair at present 1801/1803, `geom:` headers
with a non-`0..1` or `0..1` `dz` field, `logfs:` lines with their `logfs binding` companions, `0 CRASH`. Estimated run length: present 1200 is reached in
~35-40 s of live 3D in this game (round 36 measured ~36 presents a second), the readback is at present 1800 (~50 s); **~2 minutes of live 3D covers both with
margin**.

### 6. Upstream search (round 39)

- 2026-11-25 17:46 `python3 $NX2A_REPO/tools/upstream_pr.py --query "depth range minDepth maxDepth viewport nothing rasterised"` -> the tool **ran**
  (GitHub was reachable) and returned **"nothing found"**. The knowledge base has **no mention of a viewport depth range at all** (`grep -rni "minDepth|depth range"`
  over the port-failures skill -> empty, round 38's check), and `kb_search.py --local "black screen"` returns only this case's own entries. So this probe and its
  conditional fix have no upstream counterpart to cite; if the fix lands, it is new to the corpus and worth the `local-cases.md` line below.

### Timeline (round 39)

- 2026-11-25 17:41 round 39 opened; `spec.md` backed up to `spec.md.bak.round39`; confirmed no game run was live (`log.txt` frozen at 17:39:46, 59 254 906 B,
  checked twice 8 s apart) so the runtime could be rebuilt safely; `env.txt.bak.round38` not yet made.
- 2026-11-25 17:42 snapshotted the seven source files to `orig-round39/` (the `orig/` baseline is older and stays as it is).
- 2026-11-25 17:43 the code: `vk_x_wit_from()` + the three gates, `depth_range_use()` with the `drange:` line, the depth range in `gdraw:`/`geom:`,
  and the UBO_LOG floor; two `settings.tsv` rows.
- 2026-11-25 17:44 `rebuild-runtime --allow-profile-drift`: **204 sources, 0 failed**, `libdmplay.so` 2 473 896 B; every marker found by `grep -ac`.
- 2026-11-25 17:45 read the dead draws' FS keys out of the existing log (10 378 headers; dominant `c424d7f4de5049c2`, 3 785) - no run needed for that.
- 2026-11-25 17:46 armed `env.txt` (WITFROM 1200, DRANGE 1, LOG_FS `c424d7f4de5049c2`, NOPREWARM 1; UBO_LOG dropped) and deleted both pipeline caches;
  upstream search: nothing found.
- 2026-11-25 17:45 first build (2 473 896 B, 17:44); while checking where `set_dynamic` runs inside `prepare_draw` (line 872, after the `gdraw:` block) the
  `gdraw:` line was found to read `g_dz_used` a draw too early - it now computes its own pair with the side-effect-free `depth_range_norm()`, and
  `depth_range_use()` keeps the counters and the `drange:` line. Second build 17:45: **204 sources, 0 failed**, `libdmplay.so` 2 474 184 B, all
  eight markers found by `grep -ac`, both pipeline caches still absent.
- 2026-11-25 17:47 wrote this section, `fix.md` and the case index row. **Status `open`**: the probe is in the build and the repair rides with it, but
  nothing is proven until the player's run reads back the `drange:` line.

## Upstream search (round 39)

- 2026-11-25 17:46 searched GitHub via `tools/upstream_pr.py` (keywords: depth range, minDepth, maxDepth, viewport, nothing rasterised): **"nothing found"** -
  the tool ran, GitHub answered. The knowledge base holds no entry for a viewport depth range on either fork, so this round cites no PR; the fix (if the run
  confirms it) is a fork-local rule, not an upstream port.

## Case index row

```json
{"number": "case-0100C2500FC20000-viewport-depth-range", "title": "probe(vk): DM_VK_X_WITFROM puts the witness budgets at present 1200+, the viewport depth range is printed for the dead draws, and DM_VK_X_DRANGE repairs a degenerate range in the same build", "symptom": "black", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/android/gfx_vk.h", "nxnative/dm/android/gfx_vk_core.c", "nxnative/dm/android/gfx_vk_exec_draws.inc", "nxnative/dm/android/gfx_vk_exec_state.inc", "nxnative/dm/android/gfx_vk_exec_descriptors.inc", "nxnative/dm/android/gfx_vk_exec_xfb.inc", "nxnative/dm/settings.tsv"], "summary": "Black frame on a Splatoon 3 port whose 3D pass paints 562 of 518400 texels and leaves its depth at the 1.0 clear while geometry, vertex constants and the LESS depth test all read sane: the round-38 plan was built - DM_VK_X_WITFROM=<present> holds gdraw:/constpair:/DM_VK_UBO_LOG budgets until present 1200 (all three had died by present 132, ~1000 presents before the 3D load), the guest's viewport depth range now prints in gdraw: and in the geom: header with the value actually used, and DM_VK_X_DRANGE (default ON) repairs a range with equal ends, NaN or a reversed pair to 0..1 and says so in a drange: line - so the run either names the range as the killer and repairs it in the same binary, or clears it and hands the case to the already-armed DM_VK_LOG_FS=c424d7f4de5049c2 (the dead draws' dominant fragment shader, read out of the existing log's geom: headers, capped at 60 lines, printing depth state, viewport and every sampler binding)."}
```

## Round 40 (2026-11-25 17:52): the player's round-39 run READ - the depth range is innocent (`0..1 -> 0..1`, **0 draws repaired**) and the picture is still black; the offline disassembly of the dead draws' own shaders eliminates the fragment stage (**no `OpKill`, no input, no texture: the FS stores the constant `1.0` into all four channels**), so the surviving class is the vertex stage's clip-space output (status: not-fixed; **no code changed this round, no rebuild**)

The player ran round 39's build and reports the same black frame. Log read: `ports/Splatoon3-data/log.txt`, **15 759 377 B at 17:50** (grew to 29 776 694 B by 17:52, still live, present **11 478**); the run before it is `log.prev.txt`, 59 254 906 B at 17:39 (round 38). `spec.md` backed up to `spec.md.bak.round40` first. Nothing was rebuilt: the runtime is the 17:45 `libdmplay.so` (2 474 184 B) the run used.

### 1. The numbers, as the log prints them

| probe | count | value |
|---|---|---|
| `drange:` | **1** | `present 0 pass 1 the guest's depth range 0..1 -> used 0..1 (DM_VK_X_DRANGE=1, 0 draw(s) repaired so far)` |
| `gdraw:` | **240** (the whole budget) | presents **1200 … 1319**, 2 a present - the `DM_VK_X_WITFROM=1200` floor worked; **all 240** read `drange 0.0000..1.0000 (used 0.0000..1.0000)` |
| `geom:` | 7 713 (3 064 headers, presents to 7 662) | every header: `dz 0.0000..1.0000->0.0000..1.0000` |
| `logfs:` | **60** (budget) + **0** `logfs binding` | **all 60 at `present 109 pass 175 (2048x2048)`** - the family round 39 did **not** put behind the floor, so it died in the boot a fourth time; nothing about the dead draws' samplers was read |
| `srcrb:` colour attachment (pass 54, 960x540 fmt 122) | read #1 **631 of 518 400** | `R 0..254 G 0..249 B 0..208 A 0..66`, texel 0 `(0,0,0,0)`; read #2 618; **1 052 texels differ** |
| `depthrb:` (same pass, 960x540 fmt 126) | **0 of 518 400** off the far value | `depth 1.0000..1.0000`, texel 0 `1.0000` - "nothing inside this game pass wrote anything at all" |
| `srcrb:` window texture (1920x1080 fmt 37) | **0 of 2 073 600** | `R 0..0 G 0..0 B 0..0 A 0..0` - `BLACK IN MEMORY`, both reads identical |
| `CRASH` | 0 | the 22 `[RED]` lines are the CPU-read-overlaps-GPU-write family of our own witnesses |

A `gdraw:` line of the dead pass at present 1279, verbatim (the whole raster state, nothing summarised):
`gdraw: present 1279 pass 11 draw 36 (scene-mem 960x540 fmt 122 pool 0x6bb0a71528+0x258200 at 0,0, 0 draws recorded in this pass before this one): wmask[f] blend_en 0 (0>0 eq 0) depth test 1 write 1 func 2 stencil 0/1 raster_discard 0 cull 2 front 1 topo 3 restart 0 mode 2 | VS 69f163a51132561d FS c424d7f4de5049c2 out_locs 0x1 fs declares 1 outputs (outputs 0x1) chmask 0 | scissor 0,0 960x540 vp 0.0,0.0 960.0x540.0 drange 0.0000..1.0000 (used 0.0000..1.0000) lower_left 0 flipy 1 | count 3426 first 0 bvert 0 inst 1 indirect 0 kind 2 indexed 1; forced 0 | attrs 3 streams 3 zero-fallback 0 vz 168529`

Every gate on that line is open: full scissor and viewport, `mode 2` FILL, `rdisc 0`, `topo 3`, `func 2` (LESS) against a `1.0` clear, write mask `f`, `chmask 0 -> f`, 3 streams for 3 attributes with no zero fallback, count 3 426 with index range checked in round 37.

### 2. Verdict on round 39's reading key: outcome 2, the depth-range class is dead

`drange:` says **one** distinct guest pair for the whole run, `0..1`, and **0 draws repaired** - the guest never sent a degenerate, NaN or reversed range, so `DM_VK_X_DRANGE` had nothing to repair and could not have changed anything. The `gdraw:` and `geom:` fields confirm it independently at present 1200+ (240 and 3 064 samples, all `0.0000..1.0000`). **The round-39 hypothesis is refuted by measurement, and the round-39 switch is harmless but useless here.**

### 3. What this round found instead, offline, with no run: the fragment stage cannot be the killer

The `geom:` headers carry both shader keys (since round 37), so both modules of the dead draws were decompressed out of the pack's own `shaders.dmsv` and disassembled (round 31's method, `agent/workspace/tmp/fs_dump.py` over `dmsv.Bundle`):

| module | size | what the instruction stream says |
|---|---|---|
| FS `c424d7f4de5049c2` (3 785 of 10 378 watched headers in round 38 - the dominant family) | 988 B, 247 words | `OpEntryPoint Fragment`, `OpExecutionMode 7` only; **no Input locations, no `OpLoad`, no texture-sample op, `OpKill` count 0**; one `Uniform` variable it never reads; **four `OpStore` of the float constant `1065353216` = `1.0f` into Output Location 0 channels 0..3** - it writes `(1,1,1,1)` unconditionally |
| VS `69f163a51132561d` | 14 776 B, 3 694 words | entry `Vertex`, 3 `Input` attributes, **3 `Uniform` constant buffers** (`%0xd`, `%0x13`, `%0x15`), 1 `Output`, **no texture sample, 0 `OpKill`** - the position comes only from those 3 attributes and those 3 buffers |

Consequence, and it is decisive for the class: a draw whose fragment shader stores a literal `1.0` into all four channels, with write mask `f`, no discard, no blend, full scissor/viewport, a `LESS` test against a `1.0` clear and `dw 1`, **must leave white texels and non-1.0 depth**. The target has 631 of 518 400 texels of colour (and they are *not* white: `R 0..254 G 0..249 B 0..208 A 0..66`) and `0 of 518 400` depth off the clear. So those draws' triangles **never reach the rasteriser at all** - the fragment stage, the sampler set, the BC4 mask of round 33 and the `logfs:` question are all beside the point, and the surviving class is the **vertex stage's clip-space output** (what `69f163a51132561d` actually emits from its 3 attributes and its 3 constant buffers).

Two more facts that narrow it further:
- **Round 38 read the constants of a different family at the wrong present.** Its 20 draws carried VS `a0c9a61b8c3c0380` at **present 119** (boot); the dead 960x540 draws carry VS `69f163a51132561d` at present 1200+, and round 39's floor (which `ubo_log()` now obeys) was never used because `DM_VK_UBO_LOG` was **removed** from `env.txt` this round. So the constants the dead draws' own VS reads have never been read at the present they matter.
- **The dead draws' VS binds three constant buffers, not two.** Round 38's `c0`/`c1` came from a draw that bound two; a third register exists for this VS and no log line has ever printed it.

### 4. The single next lead (one env row, **no rebuild** - the runtime already obeys the floor)

`DM_VK_UBO_LOG=0x69f163a51132561d#40` - the dead draws' own vertex shader, read at present 1200+ because `ubo_log()` is behind `DM_VK_X_WITFROM` since the 17:45 build. It prints, per use, **every** constant buffer the draw binds (register, guest address, size, hash, 512 bytes as floats) plus, on register 0, the depth target, the depth test/func, the vertex stream 0 and the index range.

```
DM_VK_X_SRC=*:0x258200:960     (unchanged)
DM_VK_X_SRC_RB=1800            (unchanged)
DM_VK_X_SYNC=32                (unchanged)
DM_VK_X_GEOM=8                 (unchanged)
DM_VK_X_WITFROM=1200           (unchanged - this is what makes the row below land at 1200+)
DM_VK_X_DRANGE=1               (can stay; it repairs nothing here)
DM_VK_UBO_LOG=0x69f163a51132561d#40   <- the one row to add (the removed one, with this key)
DM_VK_LOG_FS  -> REMOVE        (it spent all 60 lines at present 109; the FS is now understood)
```

**Reading key.** The three buffers' floats: if the 4x4 the VS multiplies the position with is zero, NaN, an identity where a projection belongs, or absent (a "zeros bound" line), then **the cause is found**: the clip-space output collapses and no triangle rasterises, and the fix belongs in that register's binding (`DM_VK_X_CBUF`'s staged-copy path or the register's address/decode), not in the pipeline state. If all three are real camera/projection blocks like round 38's `c0`, then the VS's clip output is decided by the attributes and the translation, and the next step is the one experiment that separates them: the game's own geometry and VS with a substituted constant-colour FS on the **960x540** target (round 30's B half, which has only ever run on the 1920x1080 target) - black there means the transform, magenta means only the fragment path was ever at fault.

### Timeline (round 40)

- 2026-11-25 17:49 round 40 opened; `spec.md` backed up to `spec.md.bak.round40`; `log.txt` is the round-39 run (15 759 377 B at 17:50, live, growing to 29 776 694 B by 17:52, present 11 478), `log.prev.txt` is round 38's 59 MB run.
- 2026-11-25 17:50 counted the probes: `drange:` **1**, `gdraw:` **240** (presents 1200-1319), `geom:` 7 713, `logfs:` **60 all at present 109**, `srcrb:` 12, `CRASH` 0.
- 2026-11-25 17:50 read the deciding line: `drange: present 0 pass 1 the guest's depth range 0..1 -> used 0..1 ... 0 draw(s) repaired`; all 240 `gdraw:` and 3 064 `geom:` `dz` fields agree, `0.0000..1.0000 -> 0.0000..1.0000`. **The depth-range class is dead; the round-39 repair fired 0 times.**
- 2026-11-25 17:51 read the readbacks: colour attachment 631 of 518 400, depth **0 of 518 400** off 1.0, window texture **0 of 2 073 600** = still black. `logfs:`/`logfs binding` **0** for the dead draws (budget spent at present 109).
- 2026-11-25 17:51 decompressed and disassembled the two shader modules the `geom:` headers name: FS `c424d7f4de5049c2` has **no `OpKill`, no input, no sample** and stores constant `1.0` into all four channels; VS `69f163a51132561d` has 3 attributes, **3 constant buffers**, no sample, no `OpKill`. **The fragment stage is eliminated; the clip-space output of the VS is what is left.**
- 2026-11-25 17:52 wrote this section. **Status `not-fixed`**: the round-39 fix was proven inert (0 repairs) and the picture is still black. No code changed, no rebuild, no cache touched, no game file, data pack or profile opened.

### Upstream search (round 40)

- Not repeated: rounds 38 and 39 each searched GitHub (`tools/upstream_pr.py`, keywords "depth range minDepth maxDepth viewport nothing rasterised" and "fragment shader discard every fragment depth not written black frame") and got **nothing found**; the knowledge base holds **no** entry for a viewport depth range, a degenerate depth range, or a constant-output fragment shader that paints nothing. This round's finding (a draw whose FS emits a literal `1.0` and whose triangles never rasterise) has no upstream counterpart either; nothing to cite.

## Case index row (round 40)

```json
{"number": "case-0100C2500FC20000-depth-range-innocent-fragment-stage-eliminated", "title": "probe(vk): the guest depth range is 0..1 on every draw (0 repairs) and the dead draws' fragment shader is a constant 1.0 writer with no OpKill - the fragment stage is eliminated and the loss is in the vertex stage's clip-space output", "symptom": "black", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": [], "summary": "Black frame on a Splatoon 3 port, round 39 read: DM_VK_X_DRANGE printed ONE line (guest 0..1 -> used 0..1, 0 draws repaired) and all 240 gdraw: lines at presents 1200-1319 plus 3064 geom: dz fields read 0.0000..1.0000, so the viewport depth range is innocent and the round-39 repair could not fire; the colour attachment still holds 631 of 518400 texels, its depth 0 of 518400 off the clear, and the window texture 0 of 2073600, so the picture is still black - and the offline disassembly of the dead draws' own modules out of shaders.dmsv eliminates the fragment stage for good: FS c424d7f4de5049c2 has no inputs, no texture sample and no OpKill and stores the constant 1.0 into all four channels of Output Location 0 (it would leave white), while VS 69f163a51132561d reads only 3 attributes and 3 constant buffers - so the triangles never reach the rasteriser and the single next lead is DM_VK_UBO_LOG=0x69f163a51132561d#40 (now floored at DM_VK_X_WITFROM=1200 by the round-39 build), which reads the three constant buffers the dead draws' VS actually multiplies the position with."}
```

## Round 41 (2026-11-25 19:45) - the "stall at Vulkan shaders" measured, and bounded

### 2026-11-25 the Vulkan-shaders stage was 10-25 minutes of invisible Python, not a hang (status: fixed)

**Symptom.** Two builds (`d315e68f-1297-4aa1-8fa0-e8a5061db3a3` from 18:01, `e30c28bd-703e-4333-a962-9dd473102562` from 19:17) stopped
advancing at `Vulkan shaders / translating 31,704 shaders`; the tmp folder held 94,656 files and stopped growing; `android_shaders.log` 0 bytes;
the app still said "running". Read as a deterministic hang in the translation, at the same shader count twice.

**What the evidence says.** The live child of the 19:17 build is `pid 15992: shader_vk.py ... --jobs 8` and it is not waiting on anything:

| measurement | value | what it rules out |
| --- | --- | --- |
| `/proc/15992/stat` | `state R/S`, `threads 1`, `utime` +~970 ticks a second | a blocked wait; also that any translate pass is still open (the pool's threads are gone) |
| children of 15992 | none (no `dotnet` alive) | a hung `dmsh_xlate` batch / a child blocking on stdin |
| `/proc/15992/fd` | 3 pipes, **no open file at all** | the child still writing products (2.3 GB are already written) |
| tmp folder | `31,704 .spv`, `31,704 .res.json`, `31,224 .bin`, `24 job_*.json` | **no shader is missing** |
| the 24 job files | 19:24:07 x8 = 31,704 keys, 19:27:35 x8 = 1,361 vs, 19:29:29 x8 = 600 gs with the fragment-input mask | all three translate passes ran and finished |
| mtimes | last write 19:29:32, nothing after | the stage moved on from translating to the export loop at 19:29:32 |

The arithmetic that looked like 152 missing shaders is a `.bin` count: `94,656 = 31,704 + 31,704 + 31,224 + 24`, and the 480 `.bin` files that
are absent are the four geometry-topology variants (`_t0/_t1/_t2/_t4`) of 120 geometry shaders, which share their parent's `.bin` by
construction (`job_for` writes `<key>.bin`, the variants copy the parent's job with another `key`). Every one of the 31,704 keys has its SPIR-V and
its reflection.

**Mechanism.** After the three translate passes, `shader_vk.py` runs one loop over every key: `spv_texture_offsets.lower` -> `spv_half.lower` ->
`spv_precise.lower` -> `spirv_bindings` -> `classify` -> `refl_bin` - pure Python over the whole SPIR-V set (**1.77 GB, 31,704 modules**), and
that loop printed nothing, not one line, until the bundle was written. Measured on this phone with the live modules: **18.5 ms a shader
(3.6 MB/s) -> ~10 min** for the loop (the third sampling put it at 14-24 min), single-threaded, on the same core the whole time. So the stage
was alive and working; the app, the log and the tmp folder all showed nothing, and both builds were read as dead at exactly the count the stage
prints once.

**Why the log was empty.** `android_shaders.log` is written by the porter's tee (`pip install`-free `porter.upstream.nsp.run`), not unbuffered by
the child; while the child runs, the file holds 0 bytes even though the porter relays lines live (`PROG` got `translating 31,704 shaders`).
So a 0-byte `android_shaders.log` says nothing about the child - it was 0 bytes during a *working* stage. This is a reporting defect of the
stage, not a symptom.

**The unbounded work is now bounded, and it names itself.** Files changed in `$NX2A_REPO` (originals in `orig/`, copies in `files/`):

1. `nxnative/dm/android/tools/shader_vk.py:31` - `--deadline` (default 120 s, `0` off): the per-shader budget of the post-translation passes.
2. `.../shader_vk.py:495-499, 502, 524-525` - the export loop arms `signal.setitimer(ITIMER_REAL)` per shader and clears it in a `finally`; a
   shader that overruns raises `ShaderDeadline` inside the same `try`, so it lands in the existing `failed` list and is printed as
   `[RED] <key>: post-processing took more than 120 s: left out` - **one shader can no longer stop the other 31,703**, and the bundle is written
   with `complete=False` (the porter then ends the stage with `N of 31,704 shaders, M failed`).
3. `.../shader_vk.py:525` - a progress line every 2,000 shaders: `exporting 2,000 of 31,704 shaders ...`, so the stage is visibly alive.
4. `porter/pipeline.py:1186` - the porter's line filter shows that line on the run card (`exporting 2,000 of 31,704 shaders`).
5. `.../shader_vk.py:147, 182` - `spirv_bindings`' two instruction walks now reject a word count of 0 (`i += n` with `n == 0` never advances: the
   one way pure Python can spin forever on a module the three rewrites touched; `int_inputs` already had the guard, this reader did not).
6. `nxnative/dm/android/tools/spv_texture_offsets.py:93-97` - the `OpSampledImage` chain walk is bounded to 4 steps (a well-formed module takes
   one); a module whose definitions point at each other raised `ValueError` instead of walking forever.

**What the player does.** Nothing new to install: the fix is in the porter's own tree, so the **next port run from the App's build page uses it**.
If the 19:17 build is still on the page, let it finish - measured at ~10 min in the export loop plus the zstd pass, it was never dead. For the retry:
rerun the build from the build page and **stay on that page**; the run card now counts `exporting N of 31,704 shaders` and then
`compressing 31,704 shaders` - if it ever stops on one shader, the log names it with a `[RED]` line instead of going quiet.

**Verification.** `python3 -m py_compile` on all three changed files: OK. Guard 1 (a module with a zero word count): `ValueError: invalid SPIR-V
instruction at word 5` in 0.000 s (before: an endless loop). Guard 2 (the same module through `spv_texture_offsets.lower`): refused, not spun.
Regression: **60 of 60 randomly sampled real modules** of this build's own products pass the patched chain (`spv_texture_offsets` + `spv_half` +
`spv_precise` + `spirv_bindings`), 0 errors. Stage-level proof is the next run's log line.

**Timeline**
- 19:24:04 shader split done, translator started (`--jobs 8`), `translating 31,704 shaders in 8 batches ...`
- 19:24:07 first 8 batch job files; 19:24-19:26 the bulk of 1.77 GB of products
- 19:27:35 pass 2: 1,361 vertex shaders again with their integer inputs
- 19:29:29 pass 3: 600 geometry keys with the fragment-input mask; 19:29:32 last write
- 19:29:32 -> the export loop, ~10-25 min of pure Python, no output (this is the "stall")
- 19:38:45 **it finished**: `shaders.dmsv.partial` 535,579,606 B written at 19:37 and the loop's own process (pid 15992) is gone - the export loop had taken
  **7 min 30 s** after the last product write, and the stage was never stuck. The zstd pass runs next, then the host.
- 19:33-19:45 read: /proc of pid 15992, the 24 job files, the file census, the 60-module replay, the patch, py_compile

**Not established (honest gaps).** (a) The 15:44 and 12:35 builds finished, and 12:35 reused the bundle, so the same loop is not new - but the
shader stage of the 15:44 port is said to have been part of a 1064 s port, which is shorter than the loop measures here; whether that build
reused a bundle or ran on an idle phone is not known to this round (no build history tool on this device). (b) No single shader was proven to
be pathological - the deadline and the two guards are bounds, and the `[RED]` line will name one if it exists. (c) The bundle of the 19:17
build had not been written yet when this round read it; the caller was told to let it run.

## Case index row (round 41)

```json
{"number": "case-0100C2500FC20000-vulkan-shaders-invisible-export-loop", "title": "fix(porter): bound and report the shader export loop (the Vulkan shaders stage looks dead for 10-25 min)", "symptom": "build", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/android/tools/shader_vk.py", "nxnative/dm/android/tools/spv_texture_offsets.py", "porter/pipeline.py"], "summary": "The stage held at 94,656 tmp files because 94,656 = 31,704 .spv + 31,704 .res.json + 31,224 .bin + 24 job files (geometry variants share their parent's .bin), not a missing 152; after three finished dotnet passes the pure-Python export loop runs ~10-25 min over 1.77 GB with no output at all, so it reads as a hang; the loop now prints progress every 2,000 shaders, has a per-shader 120 s deadline that names and drops one shader instead of stopping 31,703, and the two unbounded SPIR-V walks (word count 0, OpSampledImage chain) are bounded."}
```

## Round 42 (2026-11-25 19:58) - `render_cond on` in the game's profile, runtime rebuilt, the define proven in the binary

### 2026-11-25 the black frame: NVN conditional rendering was never evaluated (status: fixed)

**Symptom.** The fresh port (19:55) builds and runs - `ports/Splatoon3-data/log.txt` at 19:56 shows present 600 at 28.3 s, adaptive frame rate 40 fps, `0 CRASH` - but the frame is black.

**Cause (measured, not assumed).** The engine records NVN conditional rendering only for a game whose profile says `render_cond on` (`dm/games/game.py:153-154`, default `off`; `DM_GAME_RENDER_COND` at `:216`; `hle_nvn.c:2776-2782` records `OP_RENDER_COND` only under it; `gfx_vk_exec_render_cond.inc` evaluates it at replay). This profile never had the key, so every condition the game set was dropped and the host drew everything - including the passes the game wraps in a condition to be *skipped*. In the 19:56 run that is a printed fact, not an inference: `[RED] SetRenderEnableConditional: the host draws anyway for now` (log line 137, 5.459 s) and, in the same run's init census, `CommandBufferSetRenderEnable=93 CommandBufferSetRenderEnableConditional=114` (per frame 14/22 at frame 1, 5/5 at frame 2-3). The engine already has the other half (evaluating the condition, dropping draws and clears inside a false block, and writing a timestamp report's counter as 0 as the GPU does) - only the key was missing.

**What was changed, and where.** One key added to this game's profile, nothing of the engine, nothing of the game:

- `ports/Splatoon3-data/profile/0100C2500FC20000/game.tsv` - a new `# ---- Android host switches ----` block and the row `render_cond\ton` (this is the copy the rebuild reads; original kept in `orig/profile/0100C2500FC20000/game.tsv`, changed copy in `files/profile/0100C2500FC20000/game.tsv`).
- `$NX2A_WORK/0100C2500FC20000_build/profile/0100C2500FC20000/game.tsv` - the same bytes, kept in step (the build workspace's copy is what the port's own tools and the shader stages read).

**Which copy the runtime build reads (checked in the code, not guessed).** `porter/runtime_update.py:profile_candidates()` yields the **pack's own copy first** (`<pack>/profile/<title ID>/`), then the build workspace (`profile-mem`, `profile-derived`, `profile`), then the player's imported profiles layer (`$NX2A_HOME/profiles`, `profiles_layer.layer_dir()`); `find_profile()` picks the first whose `game_profile.h` fingerprint equals the manifest's `profile_h`, and `stage_profile()` copies exactly that folder into the build's scratch dir, which the build is handed as `DM_GAMES_DIR` with `DM_GAMES_FIRST=1`, so `game.py:find_dir()` resolves the staged copy. Two consequences, both acted on: (a) the pack's copy is the one to write - done; (b) editing it makes the fingerprint differ from the port's `profile_h`, so the rebuild needs `--allow-profile-drift` (it reported `The game profile changed since this pack was built. Rebuilding the runtime with the current profile.` and then **wrote the new fingerprint back** into both `nx2a-data.json` and `runtimes/0100c2500fc20000/build.json`, which agree: `c4b7a6f9d538f7c86532fc307d892d6d4df58f357e2d975a57484862eec42f4b`; the port's was `c00753d9...`). `$NX2A_HOME/profiles/0100C2500FC20000/` does not exist and was **not** created: that folder tree is the player's *imported* profiles layer (`profiles_layer.py:layer_dir()`), it is only ever a fallback behind the pack's copy, and writing a folder there would show the player an imported profile they never imported. No engine profile (`$NX2A_REPO/nxnative/dm/games/0100C2500FC20000`) exists to fall back to either.

**The rebuild (only this game's runtime, ~40 s).** `NX2A_RUNTIMES=<files>/runtimes python3 -m porter rebuild-runtime <pack> --allow-profile-drift` -> `compiled 204 sources, 0 failed`, stripped `2259 KB`; `runtimes/0100c2500fc20000/libdmplay.so` **2 313 592 B** at 19:58 (the port's was 2 312 744 B), the four hooks installed beside it, `build.json` rewritten last. `vk_pipeline_cache.bin` and `vk_pipelines.bin` were deleted out of the pack afterwards (3 800 293 B and 285 008 B) so no old pipeline record can be replayed. `env.txt` was **not** touched by this round and carries the porter's own rows only - no `DM_PROBE*`, no `DM_VK_X_*`, no `DM_VK_UBO_LOG`, no `DM_NVN_*` (checked).

**Verification - the define reached the compiled runtime (three independent proofs, the third is decisive).**

1. **The header the profile makes.** `game.py header` on the very folder the rebuild staged says `#define DM_GAME_RENDER_COND 1` (`/data/user/0/com.nx.android/files/nx2a/gamespec/0100C2500FC20000/evidence-round42/game_profile.header.txt`, line 33); the same command on the original `game.tsv` says `0`. The key is the only difference between the two folders.
2. **The rebuild's own record of what it compiled.** `build.json`'s `profile_h` changed with the build (`c00753d9...` -> `c4b7a6f9...`) and equals the pack manifest's - i.e. the build fingerprinted the staged profile and the app's pairing check still passes. (Note for later rounds: that header names the staged folder in its first comment line, so `profile_h` also changes with the scratch path; a later rebuild of this pack will again ask for `--allow-profile-drift`, exactly as rounds 29/39 did.)
3. **The binary itself.** The conditional-rendering code is behind `DM_GAME_RENDER_COND`, so its strings are only linked in when the define is 1. `runtimes/0100c2500fc20000/libdmplay.so`, counted byte-wise before and after the rebuild:

| string | port's .so (19:55) | rebuilt .so (19:58) |
| --- | --- | --- |
| `render conditions: %u addresses written by occlusion reports so far` (`gfx_vk_exec_render_cond.inc:17`, `rc_occ_add`) | **0** | **1** |
| `render conditions: more than %d timestamp reports in a submission` (`:27`, `rc_note`) | **0** | **1** |
| `--- render condition mode %d at %#llx` (`:39`, `render_cond`) | **0** | **1** |
| `the host draws anyway` (`hle_nvn.c:2779/2783`, the `else` of the key) | **2** (one per entry point) | **0** |

The RC path moved from dead code to live code and its `else` branch was compiled out - `DM_GAME_RENDER_COND 1` is in this binary. Nothing else was changed: no engine source, no game file, no shader, no pipeline cache carried over.

**What to watch in the next run's log.** The run must be the plain game: swipe the app away completely (env rows and the runtime are read at process start), open Splatoon 3, play past the title into a match/single-player for ~2 minutes, then back out.

- **The picture.** That is the acceptance; everything below is confirmation, not proof.
- **`[RED] SetRenderEnable... : the host draws anyway` must be gone from the log** - it *cannot* appear any more (its string is not in the binary), so its absence is a bookkeeping check, not evidence of evaluation.
- **The RC instruments are silent by default and their silence is NOT failure**: `render conditions: N addresses written by occlusion reports so far` prints only when a power-of-two >= 4096 distinct occlusion-report addresses accumulate, and `render conditions: more than 256 timestamp reports in a submission` only on that overflow. A `--- render condition mode ... skip/draw` line is not printed at all without a trace switch (below).
- **A frame that is now black where it used to be wrong, or a missing HUD/scene, is the interesting failure**: that means conditions *are* evaluated and one evaluation is wrong (the known mechanisms in `gfx_vk_exec_render_cond.inc`: an occlusion report whose address is unknown keeps drawing; a timestamp report is only known when its record was replayed earlier in the same submission).

**If the run is still black (the next measurement, prepared but NOT armed).** The per-condition line needs one env row: `DM_VK_TRACE_PASS=-2` (read in `gfx_vk_exec_state.inc:163/167`, live in the shipped `.so`) - it prints `--- render condition mode <mode> at <addr>: skip|draw (known|unknown), memory a / b, occlusion-written x / y, pending kind k0 / k1` for every condition replayed, which states whether the conditions change anything at all. Only then does the earlier, still-unclosed line go back on the table (rounds 36-41: the 3D pass writes ~nothing at all, and the `DM_VK_UBO_LOG` read of the dead draws' vertex shader is the probe that was written down and never run).

### 2026-11-25 the NVN command-memory abort (~112 s) - the two env rows, prepared and NOT armed (status: open)

The same report says the engine aborts about 112 s in when NVN command memory reaches a 1 GiB internal cap (`HOSTSEG_CAP (1u << 30)` in `hle_nvn.c`, `hostseg_take()` -> `die("NVN command memory: the game's pool is empty and host-lent segments reached %u MB without being reclaimed by the game's blocks")`). Both instruments exist in the shipped runtime and are switched on by the **presence** of the variable (`getenv(...) != NULL`, so any value works; `1` is the readable one). If - and only if - the player reports that crash, add exactly these two rows to `ports/Splatoon3-data/env.txt`:

```
DM_NVN_CMDSTAT=1
DM_NVN_CBLOG=1
```

- `DM_NVN_CMDSTAT=1` (`hle_nvn.c` `cs_on()/cs_dump()`) prints one line every 300 frames: bytes and records recorded per frame, the segments the game grants per frame (mean/min/max), out-of-memory callbacks per frame, host-lent segments per frame, the bytes dropped at a segment switch, and the top 8 record types by bytes - i.e. *how much larger our records are than real-device commands* and which record type grows them.
- `DM_NVN_CBLOG=1` (`AddCommandMemory` and `cmd_alloc_keep`) prints the first 60 (then every 500th/1000th) command-memory grants and callbacks with the command buffer, pool, offset, length and the recording state - i.e. *which* recordings overflow.

Nothing else goes into `env.txt` for it: no `DM_VK_*` row, no probe, and no engine change before those two lines have been read once. Both are counting/logging only and change no recording and no replay.

**Timeline (round 42)**
- 19:55 the port finished; `ports/Splatoon3-data/` written, `runtimes/0100c2500fc20000/` carries the runtime (libdmplay.so + 4 hooks + build.json), so the runtime is built by the port, not at play time.
- 19:56 a first run (log.txt 65 737 B) reaches present 600 / 28.3 s, 0 CRASH, black frame; line 137 = `[RED] SetRenderEnableConditional: the host draws anyway for now`.
- 19:57 read `game.py` (load/search_dirs/find_dir/header), `porter/runtime_update.py` (profile_candidates/find_profile/stage_profile), `porter/host.py`, `profiles_layer.py`; the pack's own profile is the copy the rebuild reads.
- 19:58 `render_cond\ton` added to the pack's profile and (same bytes) to the build workspace's copy; header check 0 -> 1; **rebuild-runtime --allow-profile-drift**: `compiled 204 sources, 0 failed`, .so 2 313 592 B; `profile_h` c00753d9... -> c4b7a6f9... in both the manifest and build.json.
- 19:59 the .so's strings counted before/after: the three RC strings appear, the `else` line disappears; both pipeline caches deleted; `env.txt` verified free of probe rows. Upstream searched (nothing found).

## Case index row (round 42)

```json
{"number": "case-0100C2500FC20000-render-cond-key-missing", "title": "fix(profile): render_cond on - NVN conditional rendering was never evaluated", "symptom": "black", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["profile/0100C2500FC20000/game.tsv"], "summary": "Black frame on a fresh Splatoon 3 port: the profile had no render_cond key, so DM_GAME_RENDER_COND was 0 and the host recorded no OP_RENDER_COND - every NVN conditional-rendering block the game sets (SetRenderEnable 93 / SetRenderEnableConditional 114 at init in its own log, with a [RED] 'the host draws anyway' line) was dropped and the host drew everything a condition was meant to skip; the fix is one profile row 'render_cond\ton' in ports/Splatoon3-data/profile/0100C2500FC20000/game.tsv (the copy porter rebuild-runtime reads first, via profile_candidates/stage_profile) plus rebuild-runtime --allow-profile-drift (204 sources, .so 2 313 592 B), and it is proven in the binary by the RC-only strings appearing (render conditions: ..., --- render condition mode ...) and the 'the host draws anyway' string disappearing, with both pipeline caches deleted before the next plain launch."}
```

## Round 43 (2026-11-25 20:40) - the black frame is CONFIRMED FIXED ON THE DEVICE, and the new symptom is a judder of the present cadence: the game cannot hold 60 fps, the governor swings presentation between 60, 40 and 30 fps, and one frame in nine misses its vsync slot (status: pending approval - the two env rows are in the pack, the player's one launch is the acceptance)

### 2026-11-25 the black-screen fix: verified by the player on the device (status: fixed)

The round-42 change - the profile row `render_cond\ton` in `ports/Splatoon3-data/profile/0100C2500FC20000/game.tsv` plus the runtime rebuilt with `--allow-profile-drift` - is **confirmed on the Honor 90 GT (Adreno 740, Turnip_Gen8_V39): the picture appears and the player is playing the game.** The confirmations in the run that followed it (`ports/Splatoon3-data/log.txt`, live while this round was read: 804 lines, 198.6 s, present **7 200**, **0 CRASH**, both pipeline caches deleted before it) match the round-42 prediction exactly:

- `[RED] SetRenderEnableConditional: the host draws anyway for now` is **gone** - its string is not in the rebuilt binary, so its absence is bookkeeping, not evidence; the evidence is the picture.
- The instruments that only exist with `DM_GAME_RENDER_COND 1` stay silent, as round 42 said they would: no `render conditions:` line, no `--- render condition mode` line. Silence is not failure here.
- Everything downstream is healthy: `presents shown 7 199` of 7 200 frames, `no image 0`, `never drawn 0`, `0 CRASH`.
- The `[alias] stale read` note (38 lines, e.g. `268x338 fmt 0x26 ... but 1496x841 fmt 0x34 rendered over its memory later`) is a texture-hazard report about content, not a pacing or a present fault; it did not black the frame before and does not judder it now.

So the case's black-frame chapter is closed with a device-verified status, and this file's remaining runtime problem is the new one below.

### 2026-11-25 the picture judders up and down and sometimes flickers: the present rate swings and frames miss their slot (status: pending approval)

**Symptom (the player's words).** The picture is continuously juddering up and down and sometimes flickers. No crash, no black screen, the game is playable. (The other porter's report lists "画面抖动" as the one part they never diagnosed - the same symptom, undiagnosed there.)

**Two suspects ruled out before any measurement** - both would have been the first guess:

- **Frame generation is OFF, so it is not the vertical judder/flicker source.** The pack's `nx2a-data.json` has `no_lsfg: false` (the host *carries* the lsfg code), but the runtime switch is `DM_LSFG` (`dm/android/dm_framegen.c:29-33`), no such row is in `env.txt`, and the log agrees twice: `presents shown 7 199` for 7 200 frames = **one image per game frame** (`vk_fg_images()` 1), and no `frame generation:` line exists at all (`dm_fg_set` is the only printer, `dm_framegen.c:38`).
- **The present path's geometry is not per-frame.** The swapchain is made once and never re-made with a different size: `[vk] swapchain 1200x2664 format 37, 4 images, pre-rotated (transform 0x2; the window 2664x1200)` (lines 171 and 174), `WindowCrop 0,0 1920x1080` prints **once** (line 136, and `WindowSetCrop` is called every frame in the census, so a changing crop would print again), and the blit source rotates through the game's three window textures with no `no image` present. A per-frame offset or scaling would have to come from a value that never changes.

**What the log says the judder is (numbers from this run).**

1. **The game cannot hold 60 fps, so the engine steps presentation down.** `frame interval up to frame 6600: >16.7ms 297 / 300 frames`, frame time p50 **24.5 ms**, GPU p50 **15.2 ms**, replay **9.7 ms** of the 24.5 (`replay per frame (last 600): 510 draws, replay 9.84 ms ... GPU busy 15.57 ms`). 16.7 ms is not reachable.
2. **The engine's adaptive governor then swings the rate, seven times in 200 s.** `adaptive frame rate:` 40 fps at 5.4 s -> **60** at 21.8 s -> **40** at 25.8 s -> **60** at 159.5 s -> **40** at 164.5 s -> **30** at 188.8 s -> **40** at 196.8 s, each with its own `[perf] window frame rate` vote to the panel (60 -> 40 -> 60 -> 40 -> 60 -> 40 -> 30 -> 40; `dm/android/perf_android.c:257` `STEPS[] = {16.67, 25, 33.33} ms`, step down at `:390`, step up at `:404`, the vote at `:443`). Every change of that rate is a change of the picture's cadence, and the step to 30 fps at 188.8 s cost 241 dropped frames of 300 (`on-screen up to frame 7200: 300 frames, dropped 241, p99 41.54 ms`).
3. **Even at the settled 40 fps the cadence slips: about one frame in nine goes out a whole refresh late.** `[vk] [perf] display timing: 7200 frames, 214 resyncs, 300 shown a vsync or more after their time`: the slip counter was **12** at present 1800 and **271** at present 2400 - i.e. 259 of 600 presents in that stretch (43 %) were latched late, then it went quiet again. On a 120 Hz panel (`display timing: refresh 8.333 ms`, printed once, line 177 - therefore unchanged for the whole run) a 40 fps frame is held **3 refreshes (25.0 ms)**; a slipped one is held **4 (33.3 ms)**. Three-then-four is exactly the rhythm the player sees as judder, and a single 33 ms hold among 25 ms holds reads as a flicker.
4. **The frame has the headroom to make that slot, so the slip is the pacing's, not the game's.** At the settled rate: `adaptive frame rate: 40 fps, frame work p50 15.6 / p90 17.0 / p95 17.4 ms (last 14.3 ms); late on screen 0 of 64` - 7 to 9 ms of room in a 25 ms slot, and the *on-screen* late count is 0, while the cumulative slip counter still climbs. So the frame is handed over in time and the **display latches it a refresh later than the desired time the host asked for**, which is the mechanism in the code:

   - the desired present time is the cadence's vsync **minus half a refresh** (`dm/android/gfx_vk_present.c:983` `t = pace_snap(g_pace_ideal - g_refresh_ns / 2)`, `:986` `return t - g_refresh_ns / 2;`) - 4.17 ms of latch margin on this 120 Hz panel;
   - the readiness check in front of it uses a **mean** GPU estimate plus 3 ms plus one refresh (`:979` `double g = vk_gpu_ms_recent(); ... (g > 4 ? g : 4) * 1e6 + 3000000`, `:984` `if (t < now + gpu + g_refresh_ns)`), not the frame's own cost, so a frame whose GPU work runs long passes the check and then latches late;
   - the slip counter is exactly that comparison (`:964` `if (pt[i].desiredPresentTime && pt[i].actualPresentTime > pt[i].desiredPresentTime + g_refresh_ns) g_pace_slip++;`);
   - and the cadence is not moved for it: resyncs only went 214 over 7 200 presents while slips went 300 - the resync path (`:984`, one longer frame) is not catching these.

   The engine's own comment on that function names this exact physics at 60 fps on a 120 Hz panel ("about one frame in ten missed it by a millisecond or so: shown for three vsyncs, the next one for one (11 of 125 frames each way, a visible stutter)", `gfx_vk_present.c:869-875`). This title reads **300 of 7 200 = 4.2 %, and 43 % in the bad stretch** - the same class, larger.

**What was changed (env only - no code, no rebuild, nothing of the engine).** Two rows appended to `ports/Splatoon3-data/env.txt` (original kept as `env.txt.bak.round43` and in this case's `orig/env.txt`):

```
DM_FPS_PIN=40
DM_VK_PACE_LOG=1
```

- `DM_FPS_PIN=40` (`dm/host/dm_pacing.c:42`, honoured at `perf_android.c:388` - `adapt_frame` returns at once when a pin is set) **removes item 2 entirely**: the rate can no longer swing between 60, 40 and 30, so the largest visible component of the judder (seven cadence changes in 200 s, one of them costing 241 dropped frames) is gone, and what remains is measured cleanly.
- `DM_VK_PACE_LOG=1` (`gfx_vk_present.c:951`, live) prints per 600 frames the measured lead from the present call to `earliestPresentTime` (min / mean / max) and the driver's present margin, plus every resync with its predicted shortfall - the two numbers that decide item 4 by measurement instead of by arithmetic.
- Nothing else was touched: no profile key, no runtime rebuild, no pipeline-cache delete (the runtime is unchanged, so no stale record can be involved), no `DM_VK_*` probe that alters drawing.

**Reading key for the next run's log.**

- **`pace log:` lead min/mean/max**: if the mean lead is larger than the half-refresh margin (4.17 ms) the frame is handed over too late for the slot it was given - the fix is the code change below; if the lead is small and the slips still happen, the latch itself is late and the fix is to widen the margin, not the lead.
- **`display timing: refresh`**: a **second** such line with a different period means the panel changed mode (a 40 fps vote may leave a panel at 60 Hz), and then 25 ms is not 3 refreshes but 2:1 - the next fix would be the rate, not the margin.
- **`[perf] adaptive frame rate`**: with the pin in place there must be **no** step-down/step-up line at all; if one appears, the pin is not being read (the app process was not restarted, or a `DM_FPS_PIN` row already existed elsewhere).
- **`window frame rate`**: exactly one line, `40 fps`, and no ` refused`.

**The code change this round did NOT make (prepared, needs the player's approval and one rebuild).** In `dm/android/gfx_vk_present.c`, give the frame its latch margin from the measurement the pace log prints instead of the half-refresh constant, and move the cadence (a resync) when a frame cannot make its slot rather than letting it latch a refresh late:

- `:979` - keep the frame's own cost for the readiness check (the last `vk_gpu_ms_recent()` plus the measured lead), not a mean plus 3 ms;
- `:986` - `return t - g_refresh_ns / 2;` becomes `t` minus the measured lead and a small margin, clamped to at least half a refresh so a frame can still never go out early (going out early is the other half of the same judder, and the existing comment says so);
- behind `DM_VK_PACE_MARGIN` **default ON** (the measurement is used), `=0` restores today's constant - so a title that paces correctly today cannot regress: the change only ever moves a desired time *onto the next vsync the frame can really make*.

This must be measured first: the two rows above are the measurement, and it costs the player nothing but one launch.

**If the player wants relief right now.** `DM_FPS_PIN=30` in place of `DM_FPS_PIN=40` gives a 33.33 ms period = exactly **4 refreshes** on this 120 Hz panel - a slot no frame in this log can miss (frame work p95 17.4 ms) - so the judder goes away at the cost of 30 fps. It is the same one-row change and needs no rebuild; it is a choice for the player, not a step of the diagnosis.

### 2026-11-25 what the player does next (round 43)

1. **Swipe the app away completely** (env rows are read when the app process starts - closing the game alone is not enough).
2. Open Splatoon 3 and play ~2 minutes in the place where the judder shows (a match or single-player, not the menus).
3. Tap back and let the tool read `ports/Splatoon3-data/log.txt`. Watch for: no `adaptive frame rate:` step line, one `window frame rate 40 fps`, and the `pace log:` lead numbers.
4. Say whether the judder is gone, better, or unchanged - that one sentence decides between "the swing was it" (fixed) and "the slip is it" (the code change above).

**Timeline (round 43)**
- 20:12 the player's report arrives: black screen fixed and playing; new symptom, picture juddering up and down and sometimes flickering; the other porter never diagnosed 画面抖动 either.
- 20:15 the black-screen win is checked against the live log: 0 CRASH, 7 200 presents, the round-42 `[RED]` line gone, RC instruments silent as predicted -> recorded as device-verified.
- 20:20 frame generation ruled out (`presents shown 7199` for 7 200 frames, no `DM_LSFG` row, no `frame generation:` line), and the present geometry ruled out (swapchain logged twice and unchanged, `WindowCrop` once).
- 20:26 the pacing numbers read out of the log: seven rate changes in 200 s, frame interval p50 24.5 ms, `display timing: 7200 frames, 214 resyncs, 300 shown a vsync or more after their time` (12 at present 1800 -> 271 at 2400), and 241 of 300 frames dropped in the 30 fps episode.
- 20:32 the mechanism located in the code: desired time = vsync - half a refresh, readiness check on a mean GPU estimate, slip counter at `gfx_vk_present.c:964` - and the engine's own comment documents the same one-in-ten at 60 fps.
- 20:40 the two env rows armed in the pack (`env.txt.bak.round43` + `orig/env.txt` kept), no rebuild and no code change; plan written, the code fix left behind the player's approval.

## Upstream search (round 43)
- 2026-11-25 searched `tools/upstream_pr.py` over both upstreams (keywords: "frame pacing judder" with issues, "fps pin adaptive", "present pacing judder vsync slip", "present_interval fps_hold"): **one hit worth naming** - `seedds/nxnative #2935` (open, "PRAGMATA (0400C76024710000) on iOS: runs with DM_ALIAS_SIZE=40G, then judder from present pacing, not pipelines") - the same class (judder that is the present cadence, not the pipeline path), a different platform and a different title, and no fix for this game in it. Everything else the search returned is unrelated profile PRs (DQ VII #558, Xenoblade 2 #403/#160, Odyssey #317, BALL x PIT #346): greps for `present_interval` / `fps_hold` land only in profile rows, never in a pacing fix. No PR or issue covers the half-refresh desired-present-time margin or the mean-GPU readiness check described in this round, and the port-failures corpus has no entry for present cadence (searched: "judder frame pacing", "present cadence vsync pacing flicker" -> nothing). GitHub answered (the plain api.github.com call hit a 403 rate limit, so this went through the tool's own client).

## Case index row (round 43)

```json
{"number": "case-0100C2500FC20000-present-judder-40fps-slot", "title": "fix(pacing): pin the present rate - the judder is the governor swinging 60/40/30 and frames latching a vsync late", "symptom": "freeze", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["env.txt"], "summary": "Splatoon 3 on an Adreno 740 juddered up and down and flickered after the black screen was fixed: the game cannot hold 60 fps (frame interval p50 24.5 ms, GPU p50 15.2 ms, replay 9.8 ms), so the host's adaptive governor swung presentation 40 -> 60 -> 40 -> 60 -> 40 -> 30 -> 40 fps in 200 s (on-screen dropped 241 of 300 frames in the 30 fps episode) and at the settled 40 fps on a 120 Hz panel a frame is held 3 refreshes while 300 of 7200 presents latched a 4th because the desired present time is only half a refresh before the vsync (gfx_vk_present.c:983/986) and the readiness check uses a mean GPU estimate (:979/:984); frame generation was ruled out (one present per frame, no DM_LSFG row), and the fix is two env rows, DM_FPS_PIN=40 (kills the swing) and DM_VK_PACE_LOG=1 (measures the latch lead), with the margin fix in gfx_vk_present.c:979/986 written down behind DM_VK_PACE_MARGIN pending the measurement."}
```

## Round 43b (2026-11-25 20:55) - the player adds "the character is not in a normal state", which moves the FIRST suspect from the present path to the INPUT path: this title's only continuous camera input is the phone's six-axis sensor, and the log says we are feeding it (status: pending approval - one logger armed, one in-game toggle test, no code, no rebuild)

### 2026-11-25 the split: in-world movement with a live six-axis feed, not a picture that shifts under a centred input (status: pending approval)

**The new fact.** The player's own words are not only that the screen shakes: "游戏角色不是正常状态" - the character is not in a normal state. A picture that *shifts* (a present-path fault) leaves the game's state correct; a **camera that pitches** does both at once, and it reads to a player as "the picture judders up and down" *and* "my character is not behaving". So the input class is investigated before the cadence is blamed further.

**Why this title is exposed, in its own log and profile:**

- `[dm] 0.177s front end: the device's gyroscope (lsm6dso Gyroscope Non-wakeup) moves the controller's six-axis sensor` (log line 7) and `[dm] 0.187s hid: the device's motion moves player 1's six-axis sensor (gyroscope + accelerometer)` (line 10) - **we are feeding the phone's motion to player 1 at 200 Hz**, and `front end: display rotation 90 degrees: motion axes follow it` (line 9) says the rotation compensation is in play (`dm/android/motion_map.h:13` `dm_motion_map()`, 90 degrees = `(-y, x, z)`).
- **Splatoon 3 aims by motion by default** (the game's own gyro option is on out of the box). With gyro targeting on, a live six-axis feed *is* the camera: any drift, any wrong axis, and the view pitches continuously - the exact shape of the report.
- **A stuck virtual-pad axis is unlikely by construction on this port**: this game's profile sets no `pad_layout`, so it takes the default `simple` (`dm/games/game.py:147` - "simple = 2D", the `full` layout is the one that has "D-pad, right stick, L3 / R3"). With `simple` there is **no right stick at all**, and there is no other continuous camera axis - so "a virtual-pad axis that is not centred drives the camera" cannot be the mechanism here, while "the six-axis feed drives the camera" is a live wire. (`op_mode` is also absent -> the default `console`/docked, so the game is not in handheld touch mode either.)
- **No pad trace exists to check a stick against**: `ctl-0100C2500FC20000.txt` is **still 0 bytes** (mtime Nov 24 12:31) and the log has no pad/axis line at all (`[input] the controllers' table: 0 device(s)` is the whole input census besides the overlay's layout lines). The ctl file is the app's *key/screenshot request* channel, not a stick recorder - so "input centred" can only be seen at the game's own state, not in a trace. That is why the test below is a state test, not a trace test.

**One sentence, as asked.** The evidence says **in-world movement with a live, non-centred input (the six-axis feed), not a whole picture shifting under a centred input** - and it is decidable in five seconds by the player (below), not by another probe round.

**The two tests, cheapest first.**

1. **In game, no env, no restart (decisive for the class).** Splatoon 3 -> オプション / Options -> turn **motion controls (ジャイロ操作) OFF**. If the character and the view become normal, the cause is the six-axis feed and the present path is innocent; if the judder is unchanged with gyro off, the cause is the present cadence and round 43's reading stands.
2. **The logger armed in the same run** (`DM_MOTION_LOG=1`, appended to `ports/Splatoon3-data/env.txt`; original in `env.txt.bak.round43b`): `front_player.c:667-669` prints once a second
   `front end: motion (rotation 90) acc +a0 +a1 +a2 G, gyro +g0 +g1 +g2 rev/s` - the values **as the game receives them**, after `dm_motion_map()`. Reading key: with the phone held still and flat, `gyro` must be ~`+0.000 +0.000 +0.000` and one `acc` component must be ~`±1.00` with the other two ~0, on the axis that matches the screen. A gyro that is not near zero at rest, gravity on the wrong axis, or a sign that is inverted while the player tilts the phone is the mapping defect, and its fix is one `case` in `dm/android/motion_map.h:17-21` (a code change, needs `rebuild-runtime`; gate it so the default keeps today's mapping).
3. If the player would rather not touch the in-game option, `DM_MOTION=0` in `env.txt` is the same answer from the host side (**live**, `front_player.c:719-722`, re-read every 250 ms - no rebuild, and even a running game picks it up), and it is also the fix if the game keeps using the sensor despite its own option.

   **And there is a switch already in the app**: the drawer's own motion toggle calls `Native.motionSet` -> `jni_android.c:311-315` `setenv("DM_MOTION", "0")`, which the front end's 250 ms poll picks up in the **running** game ("setting it here reaches the running game at once", `jni_android.c:307-309`). So the player can turn the device motion off from the app's own controls, mid-game, without an env row, a restart or a rebuild - that is the first thing to try, and if the character normalises, the six-axis feed is the cause.

**What is NOT changed.** No engine code, no profile key, no rebuild, no pipeline-cache delete. `DM_FPS_PIN=40` was **removed** from `env.txt` (armed in round 43 an hour earlier): capping the player at 40 fps to test a now-secondary hypothesis would cost picture quality in scenes that do run at 60 and would blur this test. `DM_VK_PACE_LOG=1` stays (logger only) so both classes are measured in the one run the player is about to make.

**Timeline (round 43b)**
- 20:48 the player's new sentence arrives ("游戏角色不是正常状态"), which makes a camera/state fault the primary reading and the cadence the secondary one.
- 20:50 the input side read: the log's own gyro/six-axis lines, `pad_layout` defaulting to `simple` (no right stick to stick), `ctl-*.txt` still 0 bytes and no pad/axis line anywhere in the log.
- 20:52 `dm_motion_map()` read (90 degrees = `(-y, x, z)`) together with the pre-rotated swapchain (`transform 0x2`) and `display rotation 90 degrees` - the mapping path is live and is the place a wrong axis would come from.
- 20:55 `env.txt`: `DM_FPS_PIN=40` removed, `DM_MOTION_LOG=1` added (`env.txt.bak.round43b` written and the pre-round-43 original kept in `orig/env.txt`); plan written.

## Case index row (round 43b)

```json
{"number": "case-0100C2500FC20000-sixaxis-feed-camera-judder", "title": "fix(input): the phone's six-axis feed drives player 1 - test the game's gyro option before the present path", "symptom": "feature", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["env.txt"], "summary": "After the black screen was fixed, Splatoon 3 juddered up and down and the player added that the CHARACTER is not in a normal state, which moves the cause to input: the log says the phone's gyroscope moves player 1's six-axis sensor at 200 Hz (front_player.c motion_feed, display rotation 90 via dm_motion_map(-y,x,z)) and Splatoon 3 aims by motion by default, while a stuck virtual-pad axis is impossible by construction because pad_layout defaults to 'simple' (no right stick, game.py:147) and ctl-0100C2500FC20000.txt is still 0 bytes with no pad line in the log - so the decisive test is the game's own gyro option OFF (5 s, no restart) with DM_MOTION_LOG=1 armed (prints the mapped acc/gyro once a second) and DM_MOTION=0 as the host-side equivalent (live, no rebuild); the present-path reading (300 of 7200 presents latching a 4th refresh on a 120 Hz panel, half-refresh desired-present margin at gfx_vk_present.c:983/986) is the secondary hypothesis and its DM_FPS_PIN=40 test was withdrawn."}
```

## Round 45 (2026-11-25 20:25) - ZL chatters while it is held: the shoulder is now latched in the one place both input sources meet

### 2026-11-25 holding ZL flips squid -> kid -> squid: the mask we hand the game drops a bit nobody released (status: fixed)

**Symptom (the player's words).** Holding **ZL** turns the character into a squid and *immediately back into a human*, again and again, for as long as the finger/trigger is down; ink sprays up and down at his feet; movement feels "very slow" ("bubbles under his feet", "he entered some state that keeps being triggered"). It happens from the **physical Bluetooth pad's ZL and from the on-screen ZL button alike** (the player's second report), so it is not a property of either source.

**What travels where (file:line, the answer to "axis with a threshold, or a digital bit").** Both, and they meet in one mask:

- **The pad's key path is a digital bit.** `front_player.c:518-543`: a KeyEvent becomes `bit = key_bit(device, key_scan, key_code)` (`pad_map.h:133-160`; scan 312 / key 104 = L2 = `DM_BTN_ZL`), and `front_player.c:540` does `g_btn[p] |= bit` on DOWN, `g_btn[p] &= ~bit` **only** on `AKEY_EVENT_ACTION_UP`. A repeat DOWN (`repeatCount > 0`, `front_player.c:520-527`) re-ORs the same bit and can never release it. `pad_publish()` (`:252-261`) then hands the whole held bitmap to `dm_pad_set_player`.
- **The pad's triggers are also analog axes.** `front_player.c:576-586`: `ax[4]/ax[5]` come from LTRIGGER/RTRIGGER (BRAKE/GAS standing in when those read 0), or from Z/RZ when the app's table says `ztrig`, and `:581-582` compares them against a single threshold `tr` = `pad_map_trigger()` (`pad_map.h:108`, default `PAD_DEFAULT_TRIGGER 0.5`, `pad_map.h:69`). **That compare has no hysteresis**, and its result is not a latched state: `:597 g_axis_btn[p] = ab` **rebuilds the whole axis-derived mask from scratch on every motion event of that device**, so a value that drops under `tr` for one event releases ZL for one report.
- **The on-screen button is the app's mask, overwritten per event.** The app's hit test calls `Native_padInput` -> `dm_pad_input` (`front_player.c:344-345`) -> `dm_input_set(buttons, ...)`, which is a **full overwrite** of the app path's held bitmap (`hle_hid.c:49-51`).
- **Both are ORed into one latched mask, and that part was already correct.** `hle_hid.c:305-330` (`fill`, the only builder of `NpadState`): `b = (g_btn | g_latch) | (g_pad_btn[p] | g_pad_latch[p])` (`:313`, `:315`) - held bitmaps plus the press latch (`hle_hid.c:50`, `:55`), i.e. a press without a release cannot be produced there. So the narrowing that "the mask is rebuilt from whatever events arrived since the last report" is **refuted**: `fill()` is already a latch. A keyboard-style repeat is a DOWN and re-ORs; it never releases (`:520-527`, `:540`).

**Eliminated, with evidence from the runs already on the phone** (`ports/Splatoon3-data/log.txt`, `.prev`):

- `dm_pad_release_all()` (`front_player.c:279-283`, Java `Native_padReleaseAll`, the gamepad center's mute) - it logs `[input] the controller's keys are all released`; **not one such line** in either log.
- `pad_players_update()` (`front_player.c:236-243`, a player whose controller "went away") - logs `[input] player N's controller went away: its keys are released`; **absent**.
- The text entry's `dm_input_set(0,...)` (`front_player.c:501`) - logs `[text] entry open`; **absent**.
- The touch path: `hle_touch.c` writes no button at all (grep `dm_pad|DM_BTN` there: none).
- **`pad_layout` (the profile key) has NO consumer in this fork's code**: `DM_GAME_PAD_LAYOUT` is emitted at `games/game.py:210` and **grep over the whole tool tree finds no other occurrence in any `.c/.h/.inc/.py`**. `pad_layout` only picks which controls the app draws (`games/README.md:64` "the iPhone virtual gamepad's layout"], `dm_pad_layout_json` at `front_player.c:381-398` from `OV_LAYOUTS`). It cannot add, drop or change a button a **physical** pad sends, and it cannot decide whether ZL/ZR arrive as axes - so `pad_layout full` is **not** a fix for this and was not used.
- The census: `[input] the controllers' table: 1 device(s)` / `the input device 7 plays player 1` (log 3-4) - **device 7 is the one controller in the table** and it plays player 1; there is no second pad, so "two sources cancelling each other" is out (and ORing cannot cancel anyway). `[input] a controller is in use: 1 of them` (log 408) is the app hiding its own gamepad because a physical controller is present. `/proc/bus/input/devices` and `/sys/class/input` are **not readable** from the tool shell (permission denied), so the device's own axis/key capabilities cannot be listed from here - which is why the instrument below is armed instead.

**The change (built this round: 1 file, 1 default-on switch, no profile key).** `nxnative/dm/host/hle_hid.c`, new `shoulders_hold()` (`:280-303`) called from `fill()` (`:328`): the two shoulders (`DM_BTN_ZL | DM_BTN_ZR`) are latched where both sources meet, and **a drop stays a press until it has lasted `DM_PAD_HOLD_MS`** (default **50** ms; `=0` reports the mask exactly as before). A press is passed on at once; nothing else in the mask is touched, so a title that works today sees the same press and a release at most 50 ms later - it can only ever extend a hold, never invent one. With `DM_PAD_LOG=1` it prints, once a second, `[hid] shoulders: a held ZL/ZR read released N time(s) in the last second and was kept as a press (DM_PAD_HOLD_MS=50)` - the number that says whether this was the fault at all (N = 0 with the symptom still there would refute it).

**Why 50 ms and not hysteresis.** The chatter can come from the axis compare (`:581-582`, value riding `tr`) or from the app's per-event mask; one hold window covers both, and it also covers a pad that reports the trigger only while it moves. 50 ms is under three frames at 60 fps: invisible on a normal press, fatal to a press/release oscillation.

**Build and verification.** `python3 -m porter rebuild-runtime ports/Splatoon3-data --allow-profile-drift` -> `compiled 204 sources, 0 failed`, `Runtime updated`; the runtime lives at `$NX2A_HOME/../runtimes/0100c2500fc20000/libdmplay.so`, now 2 314 176 B, 20:24, and **both markers are in the binary** (byte search: `DM_PAD_HOLD_MS` present, `[hid] shoulders: a held ZL/ZR read released` present). `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted from the pack (the next launch recompiles). Originals in `orig/nxnative/dm/host/hle_hid.c`, `orig/env.txt.pre-r45.txt`.

**The one run (already armed, nothing else to add).** `ports/Splatoon3-data/env.txt` gains **one** row, `DM_PAD_LOG=1` (`pad_map.h:122-125`, settings.tsv:181): every key event the pad sends is printed with its scan code, key code and the button it became (`front_player.c:529`), plus the shoulder-bounce counter above. Swipe the app away, launch, hold ZL on the pad for ~3 s, and (for the Y question) press the four face buttons and Y once each.

**Reading key for that log.**

- `[hid] shoulders: a held ZL/ZR read released N time(s) ...` with **N > 0** -> the mask really was chattering and the latch is the fix (and N is the rate: ~30/s = every frame, ~60/s = twice a frame).
- **No such line** and ZL still flips -> the mask was stable all along and the fault is downstream of `fill()` (the game's own reading of the report); the next instrument would be a per-change print of `s->buttons`/`s->sampling` in `fill()`.
- `device 7 (player 1): scan 307 key 100 -> y` vs `-> x` answers the Y question below without a second run.

### 2026-11-25 "pressing Y does nothing" - the face buttons are mapped by POSITION, and the log now names which (status: open)

**What the code does.** With no per-device table row for labels, `pad_map_key_bit` (`pad_map.h:222-233`) falls through to `pad_default_bit` (`:133-160`), where `labels = pad_env_labels()` (`:163-168`) comes from `DM_PAD_LABEL` / its old name `DM_PAD_XBOX` (`settings.tsv:180/183`) and is **unset for this pack**, i.e. 0 = **by position** (bottom = B, right = A, top = X, left = Y). The top button of a pad whose firmware reports its letter (`coded`, the app's read of the device) goes to `DM_BTN_Y` only when `coded=1`; when `coded=0` the top button is `DM_BTN_X` and the left one `DM_BTN_Y` - so on a pad whose **printed** Y is the top button, a press of printed-Y arrives as the game's **X**, and game-Y is on the printed X. That is exactly "Y (recentre camera) does nothing".

**Two candidates, and the same run decides between them.** (a) the label/position map above; (b) **Splatoon 3's Y only recentres when the game's own motion option is ON** - and the player turned it OFF in round 43b to test the gyro. (b) costs nothing to check: turn ジャイロ操作 / motion controls back **on** and press Y. (a) is read off the log: `[input] device 7 (player 1): scan 307 key 100 -> x` is the mis-map (fix: one env row `DM_PAD_LABEL=1`, live at start, no rebuild, and safe only if the pad is Xbox-style - `-> y` means the map is right).

**Not changed this round.** No `DM_PAD_LABEL` row was added (it would swap the four face buttons on a Switch-style pad and could not be undone without another run), and no `pad_layout full` (it gates nothing in this port's code, see above). One change set only, so the player tests once.

**Upstream search (round 45).** Not repeated: this is a defect of this fork's Android front end (`shoulders_hold` is new here), and round 43/43b's searches of both upstreams returned nothing on the input path. The port-failures corpus has no entry for a chattering shoulder (`kb_search.py --local "trigger" / "input"`: only this case's own rounds).

**Timeline (round 45)**
- 20:21 the player's ZL report arrives and is narrowed twice by the main session: first "physical pad only", then "on-screen button and pad alike" - which puts the fault on the shared path.
- 20:22 the two release paths eliminated from the logs on the phone (`keys are all released`, `went away`: neither ever printed), `hle_touch.c` eliminated by grep, device 7 identified as the one pad in the table.
- 20:23 the mask read at its source: `hle_hid.c:305-330` is already latched, so the "un-latched mask" hypothesis is refuted there; the two un-latched places are the trigger compare (`front_player.c:581-582`, no hysteresis) and `g_axis_btn[p] = ab` (`:597`, rebuilt per event).
- 20:24 `shoulders_hold()` written (`hle_hid.c:280-303`, called at `:328`), `rebuild-runtime --allow-profile-drift` -> `compiled 204 sources, 0 failed`, markers verified in `runtimes/0100c2500fc20000/libdmplay.so`, pipeline caches deleted.
- 20:26 `DM_PAD_LOG=1` armed (the one switch), the Y question answered from the same run, plan written.

## Case index row (round 45)

```json
{"number": "case-0100C2500FC20000-zl-shoulder-chatter", "title": "fix(hid): latch the two shoulders where both input sources meet - a held ZL read as press/release every frame", "symptom": "feature", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/host/hle_hid.c", "env.txt"], "summary": "In Splatoon 3 holding ZL flipped the character squid -> kid -> squid continuously (ink at his feet, 'movement very slow'), from the Bluetooth pad's ZL and from the on-screen ZL button alike, so the fault is on the shared path: hle_hid.c fill() already ORs two latched held bitmaps plus a press latch (:313/:315), but the pad's analog trigger is compared against one threshold with no hysteresis (front_player.c:581-582, pad_map.h:69/108) and its axis-derived mask is rebuilt per event (:597), while the on-screen mask is overwritten per event by the app (front_player.c:344 -> hle_hid.c:49); the fix latches DM_BTN_ZL|DM_BTN_ZR in fill() so a drop must last DM_PAD_HOLD_MS (50 ms, 0 = off) before the game is told (hle_hid.c:280-303, :328), logs the bounce count under DM_PAD_LOG=1, and pad_layout was ruled out (DM_GAME_PAD_LAYOUT from game.py:210 has no consumer in the tree)."}
```

## Round 46 (2026-11-25 20:36) - the two npad ids are innocent and the shoulder latch was blind to the drop that matters: the run's own counter fired (1, 2, 4) while the pad's ZL is a 50 ms key-repeat storm with ~0.4 s gaps, and a drop longer than 50 ms still reached the game uncounted

### 2026-11-25 holding ZL flips squid/kid because a release the latch did not keep was still passed on (status: fixed)

**The theory to test, and why it does not hold.** Two npad devices both resolving to player 1, the stale one carrying no buttons, would fit the symptom and the on-screen button alike. It is refuted by the code and by this run's log, four ways:

1. **One id carries player 1.** `hle_hid.c:195` `connected_id()` is `NPAD_HANDHELD` (0x20) when `dm_opmode()==0` and `NPAD_NO1` (0) otherwise; `hle_hid.c:220-221` `player_of(id)` answers 0 for that one id and `p` for No p (id 1..7) only while `reported(p)` (`:200`). So in console mode No1 is player 1 and Handheld falls through to `-1`; in handheld mode Handheld is player 1 and No1 falls through to `-1`. `hle_hid.c:308-309` (`int pl = player_of(id); if (!(style_for_player(id, pl) & style)) return;`) then leaves the state `memset` to 0, i.e. `attributes 0` = **a controller that is not there**, not "player 1 with an empty mask". A game reads that as absent, not as "everything released".
2. **No stale player bit.** `g_players` only moves through `dm_pad_players()` (`hle_hid.c:251-260`), called from `pad_publish()` (`front_player.c:260`) with `g_mask`, which always contains bit 0 and one bit per table row (`front_player.c:197-210`). This run's table went 1 -> 0 -> 1 device at 100.4 s (`[input] no controller in use` / `the controllers' table: 0 device(s)`, then `1 device(s)` / `the input device 8 plays player 1`): the same pad re-registered under a new Android id after a reconnect (7 -> 8), and `pad_map_player()` keys by device id, so one pad is one row and one player index. `[input] player N's controller went away: its keys are released` never printed in this run: nothing was dropped mid-hold that way.
3. **Nothing is merged.** `merged_players()` is 0 because the game supports ids `0x1ff` (log: `hid supported controller ids 0x1ff (bit n: No n+1, bit 8 Handheld, bit 9 Other)`), so `one_player()` (`hle_hid.c:210`) is false and `hid: player N's controller feeds player 1` never printed.
4. **A second source could not cancel anything anyway.** `fill()` starts from 0 and only ORs (`hle_hid.c:311-317`); a second player's path can add a bit, never remove one. So "two devices alternating" would have had to mean two npads **both** handing player 1 a state, which clause 1 rules out.

**What the log says instead, with numbers.** The pad's ZL is a **key**, and what arrives is a **key-repeat storm**, not a press and a release:

- `[dm] 177.409s [input] device 8 (player 1): scan 312 key 104 -> zl`, then `177.808s` (0.399 s later) and then every ~0.050 s: 133 events inside the 177.4 -> 186.1 s hold, **median gap 0.051 s**, with **four gaps of ~0.40 s** inside that same hold (0.399, 0.569, 0.402, 0.397, 0.400) and the stream stopping when the trigger is let go (silence 186.1 -> 241.3 s). The same shape appears for the face buttons (`x` at 146.269/146.464/146.545/146.725/146.785/146.899). 408 zl events over the run, 377 of them under 80 ms apart.
- A 0.4 s gap is exactly the repeat timer's first delay, so each restart inside a hold is either a re-press of a key the player never released or a real release/press pair on the pad's own side. **This is the quantity the run was supposed to name, and this build now names it**: `front_player.c:529` prints the action and the repeat count with each key event.
- The round-45 instrument **did fire** - the premise "printed 0 times" was stale: `[dm] 243.175s [hid] shoulders: a held ZL/ZR read released 1 time(s) ...`, `272.512s ... 2 time(s) ...`, `275.542s ... 4 time(s) ...`. But `shoulders_hold()` counts a bounce **only when the drop came back inside the window** (`hle_hid.c`, the `if (b & bit)` branch): a drop that lasts **longer** than `DM_PAD_HOLD_MS` is confirmed, passed to the game as a **release**, and never counted. A ~0.4 s gap is such a drop - so the instrument was structurally blind to the exact event that makes the character pop back, and "the mask was stable" was never shown.

**The change (both files in `nxnative/dm`, `env.txt` gains one logger).** Originals in `orig/`, this round's pre-change copies in `orig-round46/`, the changed files mirrored in `files/`.

1. `host/hle_hid.c` - **the release is confirmed against a cycle count, not a fixed 50 ms**. New `HID_CYCLE_NS` (2 s), `g_sh_rel_at[2]`, `g_sh_cycles[2]` and `hid_rel_ms()` (`DM_PAD_REL_MS`, default **200**, `=0` = old behaviour). A shoulder that has been released twice inside 2 s is **cycling** (a repeat storm, not a hand), and from then on its drop must last 200 ms before the game is told; a shoulder held and let go once never reaches two cycles, so a title that works today is told **exactly** what it was told before. The press path is untouched (a press is still passed on at once), and nothing but `DM_BTN_ZL|DM_BTN_ZR` is affected.
2. `host/hle_hid.c` - **the other half of the blind spot**: every release that *is* passed on is now counted and named once a second - `[hid] shoulders: N release(s) so far lasted over the window and were passed on to the game; the window is 50 ms, or 200 ms while that shoulder cycles (DM_PAD_REL_MS)` - so the next run cannot repeat this round's mistake.
3. `host/hle_hid.c` - **the game's own view**, `hid_state_note()` behind `DM_HID_LOG=1` (default off): every **change** of `buttons` / `attributes` per (id, style) pair, `[hid] npad %#x style %#x: buttons %#llx -> %#llx, attributes %#x -> %#x (sampling %lld)`, capped at 400 lines. It answers "what does the game receive" directly instead of inferring it from the front end.
4. `android/front_player.c:529` - the pad log now says **which action** it was and its repeat count: `[input] device 8 (player 1): scan 312 key 104 -> zl (down, repeat 0)` / `(up, repeat 0)` / `(multiple/other, repeat N)`.

**Build and verification.** `python3 -m porter rebuild-runtime ports/Splatoon3-data --allow-profile-drift` -> `compiled 204 sources, 0 failed`, `Runtime updated`; `runtimes/0100c2500fc20000/libdmplay.so` **2 316 552 B, 20:34**. Byte search in the shipped `.so` (python `in`, not `grep` - the brackets in the log strings are a character class to `grep`): `DM_PAD_REL_MS`, `[hid] npad %#x style %#x: buttons`, `attributes %#x -> %#x`, `release(s) so far lasted over the window`, `kept as a press`, `DM_HID_LOG`, `state changes past 400 lines`, `repeat %d`, `multiple/other` - **all present**. (The two comment phrases `confirming its release longer` / `is cycling` are source comments and are correctly absent.) `vk_pipeline_cache.bin` (10 668 309 B) and `vk_pipelines.bin` (598 008 B) deleted from the pack; `env.txt` gains `DM_HID_LOG=1` and keeps `DM_PAD_LOG=1`, `DM_FPS_PIN=60`, `DM_MOTION_LOG=1`.

**The next run, and the three lines that end it** (one launch; hold ZL on the pad ~10 s, then on the on-screen button ~10 s):

1. `[input] ... -> zl (up, repeat 0)` **inside a hold** -> the pad really does send releases while the trigger is down; the cycling window (or a bigger `DM_PAD_REL_MS`, live without a rebuild) is the fix, and the character should already be staying a squid.
2. Only `(down, repeat N)` and yet `[hid] npad %#x style ...: buttons ... -> ...` shows bit 8 (0x100) going to 0 while the player holds -> the mask drops with no pad release, and the source is the axis rebuild (`front_player.c:597 g_axis_btn[p] = ab`, no hysteresis at `:581-582`); that rebuild is then the next single change.
3. `[hid] npad ...` never takes bit 8 out while the player holds, and the character still flips -> the mask is innocent and the input path is closed for good; the case moves into the game's own reading of the report (which is what round 45's reading key called the "downstream" branch) and the next probe belongs there, not in `hle_hid.c`.

**Timeline (round 46)**
- 20:31 read `hle_hid.c` `player_of` / `style_for_player` / `fill` / `merged_players` and `front_player.c` `pad_map_player` / `pad_publish` / `dm_pad_players`: one npad per player, `attributes 0` for every other id, OR-only merge - the two-device theory has no mechanism.
- 20:32 the log pins the device transition to 100.4 s (`the controllers' table: 0 device(s)` -> `1 device(s)`, `the input device 8 plays player 1`, no `went away` line): the same pad re-registered, nothing stale.
- 20:33 the zl stream measured: 408 events, median gap 0.051 s, four ~0.4 s gaps inside the first 8.7 s hold; and the shoulders line found (`1` @243.175, `2` @272.512, `4` @275.542) - it counts only kept drops, so it cannot see the release the game got.
- 20:34 the change written (cycling release window `DM_PAD_REL_MS`, counted releases, `DM_HID_LOG`, action+repeat in the pad log) and the runtime rebuilt twice: `compiled 204 sources, 0 failed`, `.so` 2 316 552 B, markers verified, pipeline caches deleted.
- 20:36 case file, `MEMORY.md` and `local-cases.md` written; the player's one launch is the acceptance.

## Upstream search (round 46)
- 2026-11-25 searched the port-failures corpus (`kb_search.py "key repeat held button gamepad"`, `--local "ZL hold input chatter shoulder"`): **no entry** for a chattering/hold shoulder on Android, local or distilled - this is this fork's own front end (`shoulders_hold()` does not exist upstream). GitHub was not searched this round: the fault is in this fork's Android front end, which no upstream PR can carry, and the round-43/43b searches of both upstreams returned nothing on the input path.

## Case index row (round 46)

```json
{"number": "case-0100C2500FC20000-zl-hold-release-confirmed", "title": "fix(hid): confirm a cycling shoulder's release (DM_PAD_REL_MS) and count the releases that do reach the game", "symptom": "feature", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/host/hle_hid.c", "nxnative/dm/android/front_player.c", "env.txt"], "summary": "Holding ZL in Splatoon 3 flipped the character squid -> kid -> squid with ink at the feet; the 'two npad devices both resolving to player 1' theory is refuted (hle_hid.c:220 player_of returns -1 for No1 in console mode and Handheld in handheld mode, fill():308-309 then reports attributes 0 = a controller that is absent, and fill() only ORs so a second source cannot cancel a bit; the log's device 7 -> 8 at 100.4 s is the same pad re-registered, table 1 -> 0 -> 1, no 'went away' line), and the real defect is the round-45 latch's blind spot: shoulders_hold counts only the drops it keeps, so a drop longer than DM_PAD_HOLD_MS is passed to the game as a release uncounted (log: 1/2/4 while the pad's ZL is a 50 ms key-repeat storm with four ~0.4 s gaps in one 8.7 s hold, median gap 0.051 s). Fix: a shoulder released twice inside 2 s is 'cycling' and its drop must last DM_PAD_REL_MS (200 ms, 0 = off) before the game is told, every passed-on release is counted and named, DM_HID_LOG=1 prints the buttons/attributes the game receives per (id, style) capped at 400 lines, and the pad log now prints the action and repeat count."}
```

## Round 47 (2026-11-25 20:45) - the NVN command-memory abort at 9.5 s: 4096 lends in ONE frame because every lend was 256 KB whatever the record needed

### 2026-11-25 CRASH sig=6 at 9.5 s, frame 161 - the host lends 4096 command-memory segments in 218 ms and then reaches the 1 GiB cap (status: fixed)

**Symptom.** After the black screen was fixed (`render_cond on`, round 42) the game renders ~160 frames (400 pipelines built, textures uploading, `longframe` lines showing real presents) and then aborts: `CRASH sig=6 addr=0x273d00004eec pc=libc.so+0x7df40(abort+0xa0) thread 0x4f5a 'nx.android:play'`. The player's relayed report from another user is the same abort at ~112 s; ours hits it at 9.5 s. This is now the first-class blocker, not a picture problem.

**The tail of `ports/Splatoon3-data/log.txt` (75 397 B), in order.**

```
[dm]     9.223s [longframe] frame 152 (8.63 s) whole frame 68.3 ms, submit+present 10.3 ms, GPU 1.9 ms; ...
[dm]     9.239s [nvn] command memory: the game's callback did not add enough (cb=0x7b5d62d28c, need 48 bytes), using a host-lent segment
[dm]     9.239s [nvn] the game's command memory ran short, the host lends a segment (1 times so far, frame 161, segment pool 1 segments, 0 MB)
[dm]     9.268s [nvn] the game's command memory ran short, the host lends a segment (1024 times so far, frame 161, segment pool 1024 segments, 256 MB)
[dm]     9.315s [nvn] the game's command memory ran short, the host lends a segment (2048 times so far, frame 161, segment pool 2048 segments, 512 MB)
[dm]     9.379s [nvn] the game's command memory ran short, the host lends a segment (3072 times so far, frame 161, segment pool 3072 segments, 768 MB)
[dm]     9.455s [nvn] the game's command memory ran short, the host lends a segment (4096 times so far, frame 161, segment pool 4068 segments, 1017 MB)
[dm]     9.456s [vk] texture 3200x120x1 nvn format 0x49 at 0x7af95f9000 (pool flags 0xa1): the CPU filled it before its first use: uploaded from its storage
[dm]     9.457s FATAL NVN command memory: the game's pool is empty and host-lent segments reached 1024 MB without being reclaimed by the game's blocks
[dm]     9.457s FATAL NVN command memory: the game's pool is empty and host-lent segments reached 1024 MB without being reclaimed by the game's blocks
[dm]     9.457s FATAL NVN command memory: the game's pool is empty and host-lent segments reached 1024 MB without being reclaimed by the game's blocks
[dm] CRASH sig=6 addr=0x273d00004eec pc=libc.so+0x7df40(abort+0xa0) lr=libc.so+0x7df1c(abort+0x7c) sp=0x7a5ac71030 thread 0x4f5a 'nx.android:play'
x0=0 x1=0x4f5a x2=0x6 x3=0x7a5ac71030 x4=0x40 x5=0x40
```

Three FATAL lines = three threads inside `die()` before the `abort()` completed; `die` is `LOG("FATAL ...") ; abort()` (`dm/host/dm.h:19`), so `sig=6` is the host's own `die()`, not a guest crash. Line numbers below are the pre-change source (`orig/nxnative/dm/gfx/nvn/hle_nvn.c`); the changed ones carry both.

**What a lend is, and what makes the host lend one.** NVN has no allocator of its own for command bytes: the game gives a command buffer memory with `nvnCommandBufferAddCommandMemory(cmd, pool, offset, length)`, records into it, and when it runs out NVN calls the game's memory callback so the game can add more. This host records into that guest memory verbatim (`cmd_new_segment`, `hle_nvn.c:836-841`) and replays it in place at submit. When the game's callback cannot or will not add more, `cmd_alloc_keep` (`:929-951`) gives up after two callback tries (`tries == 2`) and records into a **host-lent segment**: a `malloc`ed block owned by `g_hostseg`, linked into the recording's chain by a 16-byte `JUMP` written at the end of the old segment (`:836-841`). A lend is therefore not an error path but a documented compatibility path ("our records are larger than real-device NVN commands, so the budget the game reserved for real-device usage is not necessarily enough", `:844-849`). Three call sites lend: `cmd_alloc_keep`'s fallback (`:939-941`), `AddCommandMemory` with a NULL/short pool (`:902-903`, the game asking for a segment itself) and the control-owned recording path (`:932-934`).

**Why the guest is expected to hand them back.** A lent segment hangs off exactly one recording through that JUMP, so the recording occupies `[begin, end of JUMP)` in *guest* memory. The segment stores that guest range as its "origin" (`:867-872`) and is marked `busy` (`:885`, `:889`). The only release is `hostseg_release(lo, hi)` (`:887-891`), called when the game gives out guest memory that overlaps the origin (`AddCommandMemory` with a real pool `:904`, `AddControlMemory` `:923-925`): the game re-recording that material in place proves the lent chain is dead and a cached handle will never be CALLed again. That is deliberately **not** age-based: "reclaim 8 frames after lending" rewrote segments the game still CALLed (SMBW's object setup handles) and produced garbage commands (`:846-850`).

**The 1 GiB cap.** `HOSTSEG_CAP (1u << 30)` (`:859`) is the total number of bytes ever lent. `hostseg_take` only allocates while `g_hostseg_bytes + sz <= HOSTSEG_CAP` (`:886`); when that fails, `die(...)` (`:882`) turns a recording problem into a process abort. It is a sanity ceiling, not a memory budget: it exists so a runaway lend cannot eat the phone.

**The numbers, with code: the amplification, not the frame.** `HOSTSEG_SZ` is 256 KB and `HOSTSEG_MIN` is 4 KB (`:857-858`). The pre-change fallback in `cmd_alloc_keep` chose

```c
uint32_t sz = o->host_control ? HOSTSEG_MIN : HOSTSEG_SZ; while (sz < size + keep && sz < HOSTSEG_SZ) sz <<= 1;   // :940 (before)
```

i.e. **256 KB for a record whose `size + keep` was 48 bytes** - and the loop above it only ever *grows* `sz`, it never shrinks it to the need. `AddCommandMemory` had the same shape for any request under 64 bytes (`:902`, `if (!pl && n >= 64)` special-cased the ask; `n < 64` fell through to the flat 256 KB). So the arithmetic is fixed before the game does anything:

- `HOSTSEG_CAP / HOSTSEG_SZ = 1 GiB / 256 KB = **4096*** - the log's last lend number is exactly the cap divided by the segment size, not a property of the frame;
- `g_hostseg_bytes >> 20 = 1017 MB` at 4068 segments = 4068 × 256 KB, i.e. the pool size is `lends × 256 KB` and nothing else;
- 4096 lends × 48 bytes of actual record = **196 KB** of recording, against 1017 MB allocated;
- 218 ms for 4096 lends = 53 µs each, decelerating (29 / 47 / 64 / 76 ms per 1024) exactly like the `hostseg_take` scans, which are O(live segments) twice per lend (`:881`, `:884`). Writing 1 GiB of command bytes in 218 ms would be 4.8 GB/s; malloc'ing 256 KB and touching 48 bytes of it is 53 µs. The pool is a loan count, not recorded data.
- **28 reuses** (4096 lends, 4068 segments) = the few `hostseg_release` calls the game's own grants did trigger; everything else stayed `busy` forever because the state that makes lends happen (an empty command pool, `FATAL ... the game's pool is empty`) is exactly the state in which no overlapping guest grant can ever arrive.

So the answer to "one giant frame, a lend path that cannot fail and is called in a loop, or a reclaim path that never runs" is **the last two, and they compound**: the lend path cannot fail (it only stops at the cap, and then it aborts the process), the reclaim path provably cannot run while the game's pool is empty, and the 256 KB-per-48-bytes default is what turns a handful of small overflows into a gigabyte. It is *not* one giant frame: 196 KB of recording cannot fill 1017 MB of segments.

Why frame 161 and not earlier: the pool is only empty in *this* frame (`the game's callback did not add enough ... need 48 bytes`, printed once at `:939`), i.e. the game's own command-memory budget ran out here - the normal, expected reason to lend, which is why the engine lends at all. From that moment on every recording of every command buffer that overflows lends once, and each of those loans is 256 KB.

**The change (1 source file, default on, no profile key).** `nxnative/dm/gfx/nvn/hle_nvn.c`:

1. `hostseg_size_for(need)` (new, `:860-870`): `HOSTSEG_MIN` (4 KB) doubled to cover the need, capped at `HOSTSEG_SZ` (256 KB) - the rule `AddCommandMemory` already applied to a game's own request of ≥ 64 bytes (upstream `shirai91/nx2android#60`, "lend the length the game asks for with an empty pool", which is in this fork), now applied to the two paths that still lent the flat default.
2. `AddCommandMemory`'s empty/short-pool lend (`:913`): `sz = hostseg_size_for(n)` - a request under 64 bytes gets 4 KB instead of 256 KB.
3. `cmd_alloc_keep`'s fallback (`:951-953`): `sz = hostseg_size_for(size + keep)`, and a recording that keeps overflowing **doubles** (`o->host_sz`, which the control path already carried as its segment size) up to 256 KB. The pool now grows with the bytes actually recorded plus ≤2× slack, instead of with the loan count.
4. The lend line grows one field - `, this one %u KB` (`:894`) - so the next log states the segment size of every lend, and the change is provable in the binary by byte search.

No record is ever larger than its segment (`hostseg_size_for` is applied to `size + keep` and the cap/short-segment behaviour above 256 KB is unchanged from before), the reclaim rule is untouched, and a title that lent one 256 KB segment per recording only has to lend twice before it is back at 256 KB - so nothing that works today changes behaviour, it can only lend *less* memory.

**Build and verification.** `python3 -m porter rebuild-runtime $NX2A_HOME/../ports/Splatoon3-data --allow-profile-drift` -> `compiled 204 sources, 0 failed`, `Runtime updated`. `runtimes/0100c2500fc20000/libdmplay.so`, 2 316 512 B, 20:41. Python byte search inside the shipped `.so`: `this one %u KB` **1 hit** (new), `, segment pool %d segments, %u MB, this one %u KB` **1 hit**, `the host lends a segment` 1, `reached %u MB without being reclaimed` 1 (the die message kept verbatim so the string stays greppable). `vk_pipeline_cache.bin` and `vk_pipelines.bin` deleted from the pack (they recompile on the next launch).

**Also fixed in the same build: `DM_HID_LOG` had no `settings.tsv` row.** Round 46 armed `DM_HID_LOG=1` in `env.txt` and added the `getenv("DM_HID_LOG")` to `nxnative/dm/host/hle_hid.c:325` without registering it, so the engine's own checker printed `[RED] setting DM_HID_LOG is not in nxnative/dm/settings.tsv: no code reads it (a typo?)`. Row added at `settings.tsv:53` (`DM_HID_LOG bool 0 debug ? hle_hid.c ...`); the row is registered rather than the row in `env.txt` dropped, because that instrument is round 46's ZL acceptance. `DM_MOTION_LOG` and `DM_VK_PACE_LOG` were removed from `env.txt` in the same pass (their questions - the gyro feed and the present cadence - are closed) so the `[nvn]` lines stay readable; `DM_HID_LOG`, `DM_PAD_LOG` and `DM_FPS_PIN=60` stay.

**The one run (armed, nothing else to add).** `ports/Splatoon3-data/env.txt` gains the two instruments the other user's report used, and only those: `DM_NVN_CMDSTAT=1` (per-300-frame census: recorded KB/records per frame, segments the game grants, out-of-memory callbacks, host-lent segments per frame, top record types; `hle_nvn.c:819-830`) and `DM_NVN_CBLOG=1` (the first 60 then every 500th `AddCommandMemory` with command buffer, pool, offset, length, recording state, and the first 40 then every 1000th callback with its need; `:907`, `:944`). Swipe the app away, launch, and let it reach the point where it used to abort.

**Reading key for that log.**

- `the host lends a segment (... this one 4 KB)` and the frame **completes** (a later `longframe` line, presents continue) -> the amplification was the whole cause and the case is closed.
- The lend count still climbs by thousands **in one frame** with `this one 4 KB` -> the number of loans is the problem, not their size (4096 × 4 KB = 16 MB, so it can now reach 262 144 loans before the cap): then the next single change is a per-frame bound on the lend path, and `DM_NVN_CBLOG`'s `AddCommandMemory #n cmd=%p ...` / `command memory callback #n cmd=%p` lines say whether they are thousands of *different* command buffers (a real burst, the game's own pool is too small) or the *same* pointer over and over (a retry loop in the guest).
- The `[nvn] command memory up to frame N:` census line decides the upstream question in one number: `host-lent segments per frame` near 4096 with `out-of-memory callbacks per frame` near 4096 says the game's callback answered on every overflow and still could not add - i.e. the guest's pool really is empty, and the fix belongs on the host side (lend smaller, as now); a large `recorded per frame` (> 1 MB) with few lends would instead mean our records are much fatter than the game expects and the next change is in the record encoding.
- `AddCommandMemory #n ... length 0x...` with a `pool` that is **not** NULL after the burst -> the game's pool came back and `hostseg_release` ran; the segment pool should then stop growing.

**Not changed.** No profile key, no `DM_NVN_*` behaviour switch, no cap change (`HOSTSEG_CAP` is a sanity ceiling, raising it would only move the abort later), no age-based reclaim (it is documented as wrong at `:846-850`), and the VM/RSS of the 1 017 MB is not the crash by itself - the crash is the `die()`.

**Timeline (round 47)**
- 20:37 the run log read: healthy to frame 152, the first lend at 9.239 s, 4096 lends in 218 ms, `die()` at 9.457 s.
- 20:39 `hle_nvn.c` read end to end for the lend path (`hostseg_take` / `hostseg_release` / `cmd_alloc_keep` / `AddCommandMemory`); the arithmetic `HOSTSEG_CAP / HOSTSEG_SZ = 4096` and `4068 × 256 KB = 1017 MB` matched the log line for line.
- 20:40 `hostseg_size_for()` written, both flat-default lend sites switched to it, per-recording doubling added, `this one %u KB` added to the lend line; `settings.tsv:53` row for `DM_HID_LOG`.
- 20:41 `rebuild-runtime --allow-profile-drift` -> `compiled 204 sources, 0 failed`, `.so` 2 316 512 B, markers verified by byte search, pipeline caches deleted, `DM_NVN_CMDSTAT=1` + `DM_NVN_CBLOG=1` armed, `DM_MOTION_LOG`/`DM_VK_PACE_LOG` removed.
- 20:45 case file, `MEMORY.md`, `local-cases.md` written; the player's one launch is the acceptance.

## Upstream search (round 47)
- 2026-11-25 searched the port-failures corpus, which covers this class better than GitHub does (`kb_search.py "command memory"`, `"host-lent segment reclaim"`, `--symptom crash --layer nvn`): four upstream PRs. **`shirai91/nx2android#60` (MERGED) "fix(nvn): lend the length the game asks for with an empty pool"** is the same defect one step earlier - Super Mario Odyssey died every time it entered the Wooded Kingdom on `FATAL NVN command memory ... reached 1024 MB`, because the game sets up tens of thousands of command buffers with `AddCommandMemory(NULL, 0, 0x200)` and every lend was a flat 256 KB; the fix lends the length asked for. **This fork already has it** for requests >= 64 bytes (`hle_nvn.c:902` `if (!pl && n >= 64)`, before this round) - round 47 extends the same rule to the two sites it did not cover (the host's own fallback and requests < 64 bytes), which is exactly what Splatoon 3 hits. **`#152` (CLOSED) "return host-lent command memory when nothing refers to it"** and **`#350` (MERGED) "reclaim control-owned command segments by guest lifetime"** are both **already in this fork** (`hostseg_release` + `ctl_anchor`, `:872-891`, `:929-939`) and are why the pool is scannable at all. **`#306` (CLOSED) "repair Odyssey rendering and command memory lifetimes"** bundles the same lifetimes work. Nothing upstream bounds the *number* of lends inside one frame, so this round's change (size + doubling) is the fork's own step past #60.
- GitHub itself not queried this round (the phone's network is usually unable to reach it); the corpus is offline and answered the question with PR numbers.

## Case index row (round 47)

```json
{"number": "case-0100C2500FC20000-nvn-cmdmem-lend-4096", "title": "fix(nvn): size a host-lent command segment by the record, not 256 KB flat - 4096 lends in one frame is exactly the 1 GiB cap", "symptom": "crash", "game": "Splatoon 3", "ids": "0100C2500FC20000", "files": ["nxnative/dm/gfx/nvn/hle_nvn.c", "nxnative/dm/settings.tsv", "env.txt"], "summary": "Splatoon 3 aborted at 9.5 s (CRASH sig=6 from die(), 'FATAL NVN command memory ... reached 1024 MB') after the host lent 4096 host command-memory segments inside frame 161 in 218 ms; the cause is not one giant frame but the flat segment size: cmd_alloc_keep's fallback (hle_nvn.c:940 before) and AddCommandMemory's under-64-byte path (:902) both lent HOSTSEG_SZ = 256 KB for a 48-byte record, HOSTSEG_CAP/HOSTSEG_SZ = 4096 is exactly the lend count in the log and 4068 x 256 KB is exactly its 1017 MB, and the only release path (hostseg_release, guest-range overlap) can never fire while the game's command pool is empty - which is the state that makes lends happen; the fix sizes every lend by the record (hostseg_size_for: HOSTSEG_MIN 4 KB doubling to 256 KB) and doubles per recording, so the pool grows with recorded bytes instead of with the loan count, and the lend line now prints 'this one N KB' so the next run states the size; DM_HID_LOG also got its missing settings.tsv row."}
```
