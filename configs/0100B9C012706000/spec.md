# Jump Rope Challenge (0100B9C012706000) case file

Game: Jump Rope Challenge 1.2.0 (Unity 2019.3.14f1 IL2CPP, NVN on Vulkan).

## Symptom

The app closed a moment after boot began (`process_exit`, code 1), 1.67 s after `nnMain`,
before any frame was presented. The log ends:

```
[dm] CRASH sig=11 addr=0 pc=sdk+0x2a13d0 lr=sdk+0x2a13c4 sp=0x7a0434a920 thread 0x771f 'com.nx.arm:play'
x0=0 x1=0x7a0434a990 x2=0x1 x3=0x517 x4=0x28 x5=0x28
[dm] bt: main+0x690ea0 main+0x1d51d4 main+0x4fb14 main+0x6a7580 ...
```

`addr=0` with `x0=0`: something returned null and the SDK dereferenced it without a check.
The crash sits 25 lines after `fs mount Rope` / `ToCalendarTime` — in the boot sequence right
after the save mount.

## Root cause

The `pdm` (play log) service is not served by the host, and this game reaches
`QueryApplicationPlayStatistics` through an **overload the host has no hook for**, so the query
fell through to the SDK's own implementation against a host that answers nothing — the null
return is then dereferenced by the caller. (Only the other overload — the `account::Uid`
variant — had a hook.)

## Fix (one file)

`overlay/nxnative/dm/host/hle_offline.c` — one added `HLE_FORCE` entry, `h_pdm_QueryStatsCur`,
placed below the existing `account::Uid` hook: it fills `count` 0x18-byte entries
`{ids[i], 0, 0}`, returns `RES_OK`, and logs only its first call (`static int logged`). The
forced-entry count at boot goes `force: 510 entries hit` → `511`.

No profile tables change; the config is a single source overlay on
`nxnative/dm/host/hle_offline.c`, base `0.4.1@7f7871ab` (base_refs digest `b1c88a8c…`, exact).

## Verification

- Rebuild from the config: 201 sources compiled, 0 failed; `libdmhost.so` linked and the
  runtime landed in the pack (`rebuild-runtime`, exit 0).
- The fixed run answers the query at exactly the log offset where the previous run holds the
  `CRASH` line: `2072.986s play statistics of the current user (1 entries): never played (no
  play log on the host)`. `log_triage.py`: 0 crash lines, 0 `[RED]` lines (the crash survives
  only in `log.prev.txt`, the pre-fix run).
- Frames are presented: `[nvn] frame 1`, then `[nvn] on-screen up to frame 6600: 300 frames,
  dropped 0, p99 16.65 ms`, `[perf] adaptive frame rate: 60 fps … late on screen 0 of 64`.
- The game layer works: ~40 `front end: device shaken (peak N G)` lines (the jump-rope
  input), `save commit #2/#3`, `audio #0 device callbacks … 0 underruns`. Player played full
  rounds afterwards. Verified on Redmi 23117RK66C (Turnip).

## Follow-up: "the smoothness could be better" (no change)

After the fix the player asked whether smoothness could improve. The follow-up run was measured
against the pacing hypothesis and came back clean:

- Frame work and GPU load are small: `frame work p50 3.9 ms`, `GPU p50 3.70 / p95 4.01 / max
  5.10 ms`, replay path 1.00 ms per frame.
- Display cadence is met: 1800 frames, 3 resyncs, 1 frame shown a vsync late; clean windows
  drop `0 of 300` with `p99 16.67 ms`.
- The headline `[nvn] frame interval: >16.7ms 144/300` is a **threshold artefact**: the median
  frame interval (16.58–16.71 ms) sits on the 16.667 ms period, so about half the frames land a
  few hundred microseconds over the line; real spread is `p99 20.42–24.89 ms`, never half a
  period late.
- The three huge intervals (960.2 / 537.0 / 293.3 ms) each coincide with a pause-menu hold —
  the picture is frozen by design, not stuttering.
- 60 fps is the title's own rate (`present interval set by the game 1`), evenly served on the
  120 Hz panel.

Verdict: pacing is already correct and at this title's ceiling; no renderer change is justified.
(The only periodic cost worth naming: the game makes and drops one 16 MB zero-copy pool every
second, 20–40 ms per second on its own threads — a candidate only if a future run shows a frame
actually missing the display during pure play.)
