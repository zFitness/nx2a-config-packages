# DRAGON QUEST MONSTERS: The Withered World / 勇者斗恶龙怪兽篇4 (01000F1021FB0000) case file

## Current state
RUNTIME, third wall, **fixed offline, not yet proven on the device** (2026-12-03, host C `nxnative/dm/host/hle_audren.c`): the SDK 21
audio-device entry `nn::audio::SetDeviceOutputVolumeAutoTuneModeEnabled` that ended the 10:33 run with `0xe15` / SIGABRT is now a forced host
take-over (a remembered switch, no service call, plus its getter as a guard). Verification so far: compiles with the port's Android clang flags
(0 warnings), both mangled names checked against the pack's own dynsym/JMPREL (main's `R_AARCH64_JUMP_SLOT` at GOT `0x92f80c0`), and the emitted
object carries those names in its `swforce` entries. **The player's next step is one re-port plus one launch** - the log should show
`audio device volume auto-tune off ...` once and no `[RED] sf: ... audren:u` line, and the game should pass the platform setup into its own init.

RUNTIME, second wall (2026-12-03 10:33, run after the `nntimeStartup` fix): the time fix works - the run is now 1.3 s long instead of
0.26 s, the `init takeover: nntimeStartup` line prints its success wording, NVN/Vulkan come up, three frames are presented on a
1208x2624 60 Hz swapchain and the player sees the logo. Then the game's platform-setup routine calls the SDK 21 audio-device API
`nn::audio::SetDeviceOutputVolumeAutoTuneModeEnabled`, which the host has no hook for; the SDK's own implementation lazily creates the
audio renderer manager over HIPC, the host refuses the connect to `audren:u` with `0xe15` (sm `ResultNotRegistered`), the SDK's
`R_ABORT_UNLESS` calls `nn::diag::detail::AbortImpl`, and the process dies with `SIGABRT` in `abort()`. Plan written (host C,
`nxnative/dm/host/hle_audren.c`), **awaiting the player's approval - no code was changed by this diagnosis**.

RUNTIME, fixed 2026-12-03 (host C, `nxnative/dm/host/hle_time.c`): the host takes over `nntimeStartup` and puts the
C library's CLOCK_MONOTONIC source back to mode 0 (the system tick the host serves) while leaving the real-time selection as the SDK
makes it. Verified offline: it compiles with the port's own Android flags (0 warnings), the emitted code was disassembled and checked,
and the selector it calls was confirmed in the pack's own `sdk.patched.bin`. **Proven on the device by the 10:33 run**: the log carries
`init takeover: nntimeStartup (real time as the SDK selects it; CLOCK_MONOTONIC = the system tick, mode 0)`, no `[RED]` line comes from
`hle_time.c`, and the game gets 1.3 s past the NVN init into presented frames instead of ending in the `Break#2 reason=0` pair.

RUNTIME (before the fix, this case): the port completed and the pack is installed (`ports/DragonQuestMonstersTheWitheredWorld-data`,
made 2026-12-03 09:36, provisional profile). The game starts, reaches `nnMain`, mounts the RomFS and the 20 DLC,
initialises NVN and the Vulkan backend, loads the shader bundle (26,397 shaders), allocates its first render targets -
and then dies 0.26 s later, before one frame is presented: `std::chrono::steady_clock::now()` fails in the guest
(`clock_gettime(CLOCK_MONOTONIC)`), libc++ throws `std::system_error`, nothing catches it, and `nn::diag`'s abort ends
the process. Identical in all four runs so far (log.txt, log.prev.txt, and the DM_DBG and DM_PROBE runs).

BUILD TRACK (closed, see "Build problems"): build b123e238-76cb-4127-a460-6e74e8cdba55 (2026-12-03 08:56 UTC, config: experimental on, 60 fps on,
16 GB alias headroom) failed after 932 s at stage 6/10 "UE shader decode", before the shader split,
the rewrite of the graphics layer and the packaging. The extract, the survey, the provisional profile,
the rewrite of `main` (1117/1120 pieces at the last progress line) and the DLC extraction all finished.
Nothing else has been run for this game: this is the first case.

**Fixed on 2026-12-03 (tool fix, verified on the extraction): `uepak.job` now keys the encrypted IoStore
container. The shader decode reads both libraries (26,828 shaders) and hands 4,033 Oodle streams to the
game's decoder instead of stopping on the container. Not yet proven: the Oodle decode itself, the shader
split and the packaging - they need a full re-run of the port, which is the player's next step.**

Source: `勇者斗恶龙怪兽篇4[01000F1021FB0000][1.0.1][1G+1U+20D][US][NS211COM][23.0.1].xci`
(base + update v1 + 20 DLC; UE 4.27-era build, SDK 21, modules main / subsdk0 (NintendoSDK_movie) / sdk).

## Build problems

### 2026-12-03 UE shader decode stops on an encrypted IoStore container: no key is passed to the reader (status: fixed)
Symptom: the build stops at "UE shader decode" with

```
[RED] v1: the Unreal shader code archives do not read: .../extract/v1/RomFS/Blossom/Content/Paks/pakchunk0-Switch.utoc:
      the container is encrypted and no key was given
[RED] 退出 1
```

Cause: a missing key argument in the tool that reads Unreal's IoStore containers, not an unreadable game.

* `nxnative/dm/gfx/tools/uepak.py`, `job()`: `t = Toc(tp)` opens every IoStore container with
  **no key** (line ~499 in this tree), while the pak branch ten lines below finds the game's AES key
  from `main` (`find_key` → the 32-byte window that decrypts the pak index start to `"../../../"`).
  `Toc.__init__` (line 368) refuses an encrypted container without a key → `ValueError`.
* `porter/pipeline.py`, `device_ue()` line 1067 turns that `ValueError` into the fatal
  `BuildError` quoted above (the `want` set is still empty, so the round loop gives up at once).
* The game's shaders are only reachable through that container: `pakchunk0-Switch.pak` (5256 files,
  index encrypted, one method `Oodle`) holds **no** `.ushaderbytecode`, so the "find the archives in
  the pak" route cannot help.

Evidence (read-only probes on the extraction):

* `pakchunk0-Switch.utoc`: IoStore TOC **version 8**, 52,405 chunks, 198,859 blocks of 64 KB, one
  compression method name `Oodle`, `KeyGuid` all zeros, header flags byte `0x0b` (the encryption flag
  the reader tests is set). Chunk types: 37,502 type 1, 10,695 type 2, **2 type 8 (ShaderLibrary)**,
  **4,205 type 9 (ShaderCode)**, 1 type 6. `global.utoc` is not encrypted (it is skipped by the reader).
* `pakchunk0-Switch.ucas` is 5.2 GB and uniformly AES-random; every sampled 64 KB block has full
  entropy, and the blocks of both shader libraries are *stored* (method 0), so the plaintext there is
  deterministic and testable.
* **The key already exists and the pipeline already knows how to find it.** `uepak.nso_image(main)`
  then the existing `find_key` finds one 32-byte window at image offset **127,430,056** of `main`
  (78 MB) that decrypts the pak index start to `"../../../"`; the scan took 3.9 s. `uepak.Pak` with
  that key lists 5256 real paths.
* **The same key decrypts the IoStore container too.** With it, `Toc` parses, and ShaderCode chunk 9
  reads as `8c 0a 00 60 3a 88 60 38` + `4c 53 4c 47` (`LSLG`) + `53 56` — an Oodle "Mermaid" block
  header followed by reversed-GLSL Switch shader bytecode. `io_archive` on library chunk 35,695 gets
  through the whole UE5 shader-library parse (version 1, hashes, groups, chunk IDs) and only stops
  because the probe passed `decode=None`; that is the expected Oodle step, not a format mismatch.
* `RomFS/Manifest_UFSFiles_Switch.txt` names both archives the survey wanted and the reader must
  name: `ShaderArchive-Blossom_Chunk0-SF_GLSL_SWITCH_MOBILE-SP_GLSL_SWITCH_MOBILE.ushaderbytecode` and
  `ShaderArchive-Global-SF_GLSL_SWITCH_MOBILE-SP_GLSL_SWITCH_MOBILE.ushaderbytecode` (the two type-8
  chunk IDs hash to those names, so `io_library_name` will resolve them).
* No external key is needed: the AES key is Unreal's own, embedded in the game's own executable
  (`UE_REGISTER_ENCRYPTION_KEY`'s key), which the player already owns. Nothing has to be bought,
  dumped or obtained from a third party, and the tool keeps keys in memory only.

Proposed fix (fork-side, engine tool; ~30 lines, no changes to the game):

1. `nxnative/dm/gfx/tools/uepak.py`, new `io_key(img, lo, hi, romfs)`: the same key search as
   `find_key` (`code_keys` first, then the 32-byte windows of `main`), but validated against the
   container instead of a pak index: decrypt the AES block that holds a ShaderLibrary chunk's start
   (`toc.ranges[i]` / block start) and accept when its first u32 is 1 (the library version) and the
   following shader-map count is plausible. Optionally accept the pak key when the RomFS has an
   encrypted pak (cheapest and true for this game).
2. `job()`: find the key once before the IoStore loop and open `Toc(tp, key)`; pass the same key in
   `io_shader_tocs()` instead of the `b'\0' * 32` probe key (the probe only needs the unencrypted TOC
   tables, so it keeps working).
3. Re-run the same port. Expected next hurdle, already implemented here: 177,643 of the blocks are
   `Oodle`, so the 4,205 ShaderCode chunks have to be decoded by the game's own Oodle
   (`device_ue`'s rounds → `local_oodle_job`, 4 rounds, `ue_streams/` caches partial progress).
   If a round fails, the log line will say so and that is the next case entry.

Why not a profile- or player-side workaround: there is nothing to switch off. A profile can skip the
Unreal decode only by skipping the shaders, which leaves the game with no shader bundle at all.

Fix (applied 2026-12-03, fork-side, engine tool only, no game change):

1. `nxnative/dm/gfx/tools/uepak.py`, new `io_key(toc, img, lo, hi, romfs)`: the same candidates as
   `find_key` (`code_keys` first, then the key of a pak whose encrypted index opens, then main's
   32-byte windows), but every candidate is tested on the container: the first ShaderLibrary chunk that
   starts in a **stored** block (`blocks[first][3] == 0`) begins with u32 version `1` and its shader map
   count (20-byte hashes follow), so the test decrypts the AES block holding those bytes and accepts only
   `version == 1 and 0 < count and 8 + 20 * count <= chunk length`. No key passes → `None`, and `job()`
   then fails with `<tp>: the container is encrypted and no key of main decrypts its shader libraries`.
   No nonsense key is ever returned, and nothing is cached, printed or written.
2. `io_shader_tocs(romfs, key=None)`: takes the container key when the caller has it (the probe still
   reads with the dummy key, because a TOC's own tables are never encrypted - only the `.ucas` data is).
3. `job()`: opens each container as a probe (`Toc(tp, b'\0' * 32)`), and for an encrypted one finds the
   key with `io_key` and reopens it as `Toc(tp, key)`. The pak branch below keeps its own `find_key`
   call, so a game whose two keys differ cannot be broken by the reuse.

Verification on the existing extraction (`work/01000F1021FB0000_build/extract/v1`, no full port):

* Before: `Toc(pakchunk0-Switch.utoc)` → "the container is encrypted and no key was given" (the exact
  build failure). TOC: version 8, 52,405 chunks, 198,859 blocks of 64 KB, method `Oodle`, types
  1: 37,502, 2: 10,695, 6: 1, **8: 2**, **9: 4,205**.
* `io_key` finds the key in **9.1 s** (the pak's `find_key` scan; the container test is 1 AES block per
  candidate) and the reopened container reports
  `encrypted 1, libraries 2, shader code chunks 4,205`.
* Both libraries parse whole (`io_archive`, `decode=None` for the library chunk itself):
  chunk 35695 → `ShaderArchive-Global-SF_GLSL_SWITCH_MOBILE-SP_GLSL_SWITCH_MOBILE`, 74,700 bytes,
  version 1, 154 shader maps, 1,839 shaders, 162 groups;
  chunk 48160 → `ShaderArchive-Blossom_Chunk0-SF_GLSL_SWITCH_MOBILE-SP_GLSL_SWITCH_MOBILE`, 1,262,152
  bytes, version 1, 3,494 shader maps, 24,989 shaders. Every group's first container block is stored
  (method 0), every group is Oodle-compressed as a whole (162 of 162 in the Global library).
* The full `uepak.job(...)` with a decoder that answers zeros - exactly what `device_ue`'s round 1 does -
  finished in **14.2 s** and wrote both archives (19,343,428 and 18,048,971 bytes, 1,839 + 24,989
  shaders, `compression: IoStore, decoded`), asking for **4,033 distinct Oodle streams** (4,206 calls,
  ~210 MB of raw shader code) and **0** pak Oodle records. Neither archive is empty and `archive()` reads
  both back. So the stop moved from "the container" to "the game's Oodle", which is the next stage.
* Hard failure checked: with `io_key` returning `None` the job raises the reason above instead of
  continuing.
* `python3 -m py_compile` on the changed file: OK.
* Not proven here: the Oodle decode of those 4,033 streams (needs the host/`oodle_job`), the shader split
  (stage 7), the graphics rewrite and the packaging. Only a re-run of the port shows those.

## Runtime problems

### 2026-12-03 Launch dies in an uncaught libc++ `std::system_error` (superseded by the 09:53 entry below)

Symptom (the signature, from `log_triage.py` and the log's own tail):

* `log_triage.py` reports **no crash signature** - no `CRASH sig=`, no `[RED]` line. The log simply stops.
* The last lines of the guest's life are the host's fatal-break handler (`host/hle_svc.c`, svc 0x26):

```
[dm]  1954.857s Break#1 reason=0x80000007 Result=0 svc at sdk+0x1823c0
[dm] bt: sdk+0x66374c sdk+0x6636e8 sdk+0x5ee7e0 main+0x82738 main+0x38dd4 ... libdmplay.so+0x1ab4e8
[dm]  1954.857s Break#2 reason=0 Result=0 svc at sdk+0x1823c0
[dm] bt: sdk+0xa88d8 sdk+0x9e11c sdk+0x9e144 sdk+0x6645d4 sdk+0x64bbc8 sdk+0x66374c sdk+0x6636e8 sdk+0x5ee7e0 main+0x82738 main+0x38dd4 ... libdmplay.so+0x1ab4e8
```

* `Break#1` has the high bit set, so the host treats it as a notification and continues; `Break#2` is reason `0`
  (panic) with no high bit, so the handler calls `_exit(42)` - that is the app's "process exited abnormally (1)".
* Everything before it is a *healthy* boot: `fs mount rom`, 20 `aoc` mounts, `oe::SetFocusHandlingMode`,
  `[nvn] device API 55.15 (SDK 21)`, the Vulkan device (Adreno 850 / Turnip), `shader bundle ... 26397 shaders`,
  three render targets (`768x8 fmt 9`, `512x512 fmt 44`, `256x256 fmt 44`), `vi::GetDisplayVsyncEvent ... 60 Hz`,
  `prewarm: 0 pipelines recorded` - **no frame was ever drawn**, and there is no fatal NVN/Vulkan line anywhere.
* Deterministic: `log.txt` (09:39, `1954.857s`) and `log.prev.txt` (the run before it) break at the same instruction
  with the same backtrace. Not memory pressure (`alias region mapped 0.26 GB` of a 3.21 GB pool), not a race.

Cause (symbolised against the pack's own modules - `mods/sdk.patched.bin`'s dynamic symbols,
`mods/main.patched.bin`'s dynsym + rela):

1. The innermost frame of the panic is `sdk+0xa88d8` = `nn::diag::detail::VAbortImpl(char const*, char const*, char const*,
   int, nn::Result const*, nn::os::UserExceptionInfo const*, char const*, __va_list&)` +0xd8 - the SDK's fatal-abort
   printer. Inside it the guest raises the notification break, then the panic.
2. The frames just above it are the C++ runtime giving up: `sdk+0x6636e8` = `_ZSt9terminatev` (`std::terminate`) +0x38,
   and `sdk+0x66374c` sits on the function whose rodata strings are `libc++abi: terminate_handler unexpectedly returned`
   (0x936bb8) and `libc++abi: terminate_handler unexpectedly threw an exception` (0x931b3e).
3. The frame below them, `sdk+0x5ee7e0` = `std::error_category::error_category()`, is what `std::__throw_system_error`
   builds before it throws - an exception was being constructed on this stack.
4. The caller of all that is `main+0x82738`, inside main's statically linked libc++ condition variable:
   * `main+0x82734  bl 0x720f6b0` -> import `_ZNSt3__16chrono12steady_clock3nowEv`
   * `main+0x827b0  bl 0x720f6c0` -> import `pthread_cond_clockwait`, retried while the result is `0` or `0x6e` (ETIMEDOUT)
   * `main+0x827c0  adrp/add x1, 0x7916e84` = **"condition_variable timed_wait failed"**, then `bl 0x720f6d0` ->
     import `_ZNSt3__120__throw_system_errorEiPKc`
   * `main+0x82740  mov w0,#1` (EPERM) with `0x791a04d` = "condition_variable::timed wait: mutex not locked" is the
     neighbouring hardening path of the same inlined function.

So the story the log tells: **`pthread_cond_clockwait` came back with an errno libc++ does not expect (anything but
0 / ETIMEDOUT), libc++ threw `std::system_error("condition_variable timed_wait failed")`, nothing caught it, and
`std::terminate` -> `nn::diag::VAbortImpl` -> `svcBreak(0)` ended the process.** It is a C++ exception: not a segfault,
not a GPU refusal, not a missing shader.

Ruled out (with the evidence that rules it out):

* **The IoStore `io_key()` fix.** Build-time only, and it did its job here: the RomFS is mounted, the shader bundle loads
  whole (26,397 shaders, 299 MB, no "shaders not in the bundle" line), and the crash is in the guest's C++ runtime.
* **A missing SDK service / unresolved import.** The loader reports `stubs=0`, `force: 475 entries hit`, every
  `init takeover` is served, the 20 DLC report and mount, and `nn::diag::detail::VAbortImpl` runs (the SDK itself works).
  A refused service would have logged `[RED] sf: the game connects to service X itself` or a `Result` in the break line;
  the break line says `Result=0`.
* **The GPU backend / driver / shader library.** NVN device init, the Vulkan device, the memory pools, the shader bundle
  and three render targets all succeed; no `FATAL [vk]`, no `vkAllocateMemory ... failed`, no pipeline created at all.
* **Memory.** `alias region mapped 0.26 GB` of the 3.21 GB application pool; no `AllocateAddressRegion ... refused`.

What is *not* known yet, and is one measurement away: **which errno**. The host has the text - `nn::diag::detail::VAbortImpl`
prints file/function/line and the message through the guest's debug output (svc 0x27), and libc++abi's
"terminating with uncaught exception of type std::__1::system_error: condition_variable timed_wait failed: <strerror>"
goes to the guest's console - but `host/hle_svc.c:308` prints that debug output **only when `DM_DBG` is set**, and the
pack's `env.txt` does not set it. So the host threw away the one line that names the errno. (On a fatal break the host
also prints only `Result=` from x1, not the message arguments.)

**Update 2026-12-03 09:50 - the DM_DBG run gave nothing, and cannot.** `DM_DBG=1` was in `env.txt` and the run still ends
with the same pair (`Break#1 reason=0x80000007`, `Break#2 reason=0`, 677.370s), no `[guest]` line, no exception text.
`g_flag.dbg` has exactly **one** consumer in this host: `hle_svc.c:308`, the svc 0x27 `OutputDebugString` handler. So
`DM_DBG` only prints what the guest sends with `svcOutputDebugString`, and this abort does not go that way: libc++abi's
`abort_message` uses the `vfprintf`-shaped printer at `sdk+0x664570` (no `svc` in it) and `nn::diag::detail::VAbortImpl`
writes to the guest's own console - both end up on guest fd 2, which the host does not funnel anywhere. **DM_DBG is a dead
end for this case; the errno has to come out of the guest's registers.**

**What the host can return for this wait** (read out of `host/hle_thread.c`, which narrows the probe down a lot): for a
condition wait (`block(t, 2, ns)`, svc 0x1C) the only values are `0` (woken - `lock_acquire_for` is the only path that
wakes kind 2, and it calls `wake(t, 0)` from svc 0x1D) and `R_TIMEOUT` `0xEA01` (the timeout, or `ns == 0`). `wake(w, -1)`
is reserved for `WaitSynchronization` waiters (kind 4) and `CancelSynchronization`; `R_BAD_STATE` only comes from svc
0x34/0x17 and `R_CANCELLED` only from svc 0x18. The guest's musl turns `0` into "woken" and `0xEA01` into `ETIMEDOUT`,
and libc++ accepts both - so **no value of the condvar SVC pair itself can make libc++ throw.** Either the guest rejected
the call before waiting (its own clock-id / timespec check: EINVAL, or libc++'s hardening check: EPERM), or the wait went
through `WaitForAddress` / `SignalToAddress` (svc 0x34/0x35, where the host can answer `R_BAD_STATE` `0xFA01`) and the
guest mapped that into an errno. The probe tells these apart in one launch.

**Proposed fix v2 - one probe run, no code change (superseded by the 09:53 run and the offline entry; nothing to confirm).**

The probe (`host/probe.c`) patches the instruction at an address, prints a register block and a backtrace, and carries on:

```
[dm] PROBE main+0x827b4 #1 [677.4s] T=<thread> x0=<return value> x1=... x8=... lr=...
[dm] bt: ...
```

Rows to add at the **end** of `ports/DragonQuestMonstersTheWitheredWorld-data/env.txt` (exactly these, one per line):

```
DM_PROBE=main:0x827b4,main:0x827c0
DM_PROBE_ALL=1
```

`main+0x827b4` is the instruction after `bl pthread_cond_clockwait`, so **x0 there is that call's return value** on every
wait; `main+0x827c0` is the error branch that calls `std::__throw_system_error`, so **x0 there is the errno libc++ is
about to throw**. `DM_PROBE_ALL=1` adds x9-x18 (the mutex/condvar pointers, if wanted later); it can be dropped.

Order of actions for the player (the porter rewrites `env.txt` when a port runs, so the rows must not come before one):

1. Do not start a port run or a rebuild now.
2. Append the two rows above to `env.txt` (it already has the harmless `DM_DBG=1` row; it may stay or go - it changes
   nothing either way).
3. Launch the game once from the library. It dies on its own in about a second; no need to touch anything.
4. Send the new `log.txt`. The `PROBE` lines are at the very end, just before the two `Break#` lines.
5. If a rebuild or a re-port happens before the launch, check `env.txt` again and re-add the rows.

What the run will say, and the conclusion that follows:

| the probe shows | what it means | layer of the fix |
|---|---|---|
| `PROBE main+0x827c0 ... x0=0x16` (22, `EINVAL`) | the guest's own musl rejected the call before waiting: clock id, or the absolute timespec built from the `steady_clock` deadline | build-time guest patch (or a profile switch that sends the engine to `pthread_cond_timedwait`); the host is innocent |
| `x0=0x1` (1, `EPERM`) | libc++'s hardening check fired - probe `main+0x82784c` as well to confirm - so the mutex was not owned when the wait began | host C: the mutex SVCs (0x1A `ArbitrateLock` / 0x1B `Unlock`) lose ownership, or a stale `wtag` |
| `x0=0x6e` (110) at `0x827b4`, and `0x827c0` never hit | the wait behaves and the throw comes from somewhere else | re-probe `main+0x82738` and the terminate frames; the diagnosis of the throw site is wrong, not the errno |
| any other `x0` (not 0 and not 0x6e), e.g. `0xfa01`, `0x16` from a `0x34`-path wait | the guest turned a host wait result into an errno | host C: `hle_thread.c` `block()` / case 0x1C / case 0x34 |
| **no `PROBE` line at all** | the probe did not install (module name or offset) or this address never runs | fall back to `DM_PROBE=main:0x82738` and the frame checks; nothing lost |

Why this is the cheapest reliable way: `DM_DBG` is proven dead (its only consumer is svc 0x27 and the guest does not use
it here); a full rebuild is unnecessary because both addresses live in the pack's already-patched `main`; and reading
`hle_thread.c` first has already ruled half the possibilities out, so the probe only has to choose between "the guest
rejected it" and "the host answered something the guest did not expect".

Why not a player-side workaround: there is nothing to switch off. The throw happens in the boot path before the first
frame, so no graphics setting, fps limit or DLC toggle changes it.

Evidence: the two logged backtraces above; `mods/sdk.patched.bin` dynsym (dynstr 0x7b32a0, 23,432 symbols - the
libc++ / `nn::diag` frames) and `mods/main.patched.bin` (dynsym 883 symbols at 0x727cd08, dynstr 0x7281fd0, rela tables
at 0x722d940 - the import names); rodata strings `0x7916e84`, `0x791a04d`, `0x936bb8`, `0x931b3e`; `host/hle_svc.c` case
0x26 (break handling, the `0x80000000` notification rule, `_exit(42)`); `host/hle_thread.c` `block()` / 0x1C / 0x1D;
`DM_DBG` at `host/main.c:44` and `host/hle_svc.c:308`.

### 2026-12-03 09:53 the probe run moves the fault to `steady_clock::now()`: the guest's CLOCK_MONOTONIC fails (superseded by the offline entry below)

Symptom of this run (log.txt 13,662 B, 09:53): the probes installed - `probe main+0x827b4 (original instruction
34fffde0)`, `probe main+0x827c0 (original instruction 9003c4a1)`, both matching this image's bytes - and **neither ever
fired**. The run still ends with `Break#1 reason=0x80000007` and `Break#2 reason=0` at 815.237s and the same two
backtraces. So the condition wait is never reached: everything after `main+0x827b0` (`pthread_cond_clockwait`) is not
part of this crash, and **`main+0x827c0` is dead code for this case - do not chase it again**.

Cause, now closed by symbolising the frame the backtrace actually names:

1. `main+0x82610` is one hand-written timed wait in the game's own code (no libc++ condvar class): it stores `1` in a
   "locked" flag at `[sp,#8]` (0x82630), takes `std::mutex::lock` (stub 0x720f540), computes the seconds left
   (`main+0x1e0fb0`), converts them to `ceil(ms)`, adds `std::chrono::steady_clock::now()` (stub 0x720f6b0, nanoseconds),
   turns that into a `timespec` (magic `/1e9` at 0x82744), then loops on `now()`, the signalled flag at `obj+0x10`, and
   `pthread_cond_clockwait(obj+8, mutex, CLOCK_MONOTONIC = 1, &ts)` (stub 0x720f6c0); it ends with `std::mutex::unlock`
   (stub 0x720f560). Its 0x720f690 stub is `_ZTHN13LowLevelTasks7Private20FOversubscriptionTls...`, so the callers are
   Unreal's LowLevelTasks task-wait code - the game's task graph waiting on a worker.
2. The 0x82840 branch (EPERM, "condition_variable::timed wait: mutex not locked") is **unreachable**: the flag it tests is
   written `1` at 0x82630 and never changed, so that throw never fires either.
3. The failing frame is `main+0x82738`, i.e. the instruction after `bl 0x720f6b0` at **0x82734**, and the probes prove
   nothing past it ran. That stub is `std::chrono::steady_clock::now()`, which lives at `sdk+0x5ee790` (size 0x50):
   `clock_gettime(CLOCK_MONOTONIC, &ts)` through the trampoline at `sdk+0x671880`, and **on a nonzero return** its
   failure path (0x5ee7c8-0x5ee7dc) loads `errno` (`__errno_location`), calls the throw helper `sdk+0x679d40` with the
   string at sdk rodata **0x934f20 = "clock_gettime(CLOCK_MONOTONIC) failed"**, then `abort()` at 0x5ee7dc - whose return
   address is exactly the `sdk+0x5ee7e0` the first backtrace shows, followed by `std::terminate` (`sdk+0x6636e8`),
   libc++abi's `abort_message` (`sdk+0x66374c`) and the panic printer `nn::diag::detail::VAbortImpl` (`sdk+0xa88d8`).
   Frame list, strings and the dead probes now agree: **the throw is `steady_clock::now()`, throwing
   `std::system_error` because the clock call failed.**
4. Which errno: the sdk's `clock_gettime` (export `sdk+0xa1670` -> implementation `sdk+0xa4350`) returns -1 with
   **EAGAIN (11)** when its monotonic source fails (0x43ac: `mov w19,#0xb`), `EINVAL (22)` only for a clock id outside
   {0, 1}, and `EOPNOTSUPP (95)` outside [2..11]. For `CLOCK_MONOTONIC` the source is an **indirect call through the
   sdk's own pointer table**, `sdk+0x9e4d0`: `ldr x1,[x8,#0x20]` from 0xb9e020, `br x1`. So the exception is
   `std::system_error(EAGAIN, "clock_gettime(CLOCK_MONOTONIC) failed")`, uncaught -> `std::terminate` -> `nn::diag`
   abort -> `svcBreak(0)` -> exit.
5. **Root cause: the guest's CLOCK_MONOTONIC is not available.** Not the condvar, not the mutex, not the game's logic, and
   not the IoStore key (which stays build-time only). The monotonic implementation pointer in the SDK module either was
   never installed (an SDK initialiser the host takes over as a no-op: `nninitInitializeSdkModule` / `nninitStartup` /
   `nnosInitialize` are all in the log's `init takeover` list) or points at a stub that refuses because the host does not
   provide the tick/shared-memory source it reads. A sweep of the sdk's own `.text` found no store to `0xb9e018/0xb9e020`
   and no RELA that fills it, so the value is written by SDK initialisation code at run time - which is exactly what the
   host's init takeovers stand in for.

Proposed fix v3 (layer: **host C**; the probe below only names the pointer).

1. Measurement, one launch, no code change. Rows at the end of `env.txt`, replacing the two dead probes:

```
DM_PROBE=sdk:0x9e4d8,sdk:0xa43ac
```

`print at sdk+0x9e4d8` is one instruction after `ldr x1,[x8,#0x20]`, so **x1 is the installed CLOCK_MONOTONIC
implementation** (resolve that value offline against `mods/sdk.patched.bin`, as the frames above were); `sdk+0xa43ac` is
the EAGAIN sighting, and its backtrace names its caller. Both hits are a handful of lines, and the game still dies by
itself.
2. The fix, then decided: if x1 points at a refusing stub (a function whose body returns nonzero immediately), the
   missing piece is the SDK initialisation the host replaced - the fix installs the time source in the host's init
   takeover (`hle.c`/`hle_os.c`'s `init takeover` table) or points that slot at a tick-based implementation;
   if x1 already is a `nn::os::GetSystemTick`-based implementation, the time it converts comes from the host's
   `svc 0x1E` HLE (`hle_svc.c` case 0x1E: `regs[0] = guest_ns() * 12 / 625`) and that is what must be corrected.
3. The cheapest verification that needs **no** device run exists only for step 2's symbolisation (offline, as above).
   The engine cannot be run off-device here, so one probe launch is the minimum - and it is a launch, not a rebuild.

`env.txt` housekeeping: strip `DM_DBG=1` (it proved useless here - its only consumer is the svc 0x27 handler) and the two
old probe offsets; `env.txt.bak-probe4` can go once these rows are in. Rows must be appended after any port run, since
the porter rewrites the file.

### 2026-12-03 offline: `nntimeStartup` selects the adjustable user clock for CLOCK_MONOTONIC, and the host never maps its shared memory (status: fixed)

**Root cause, closed from the files alone.** No device run was needed for this step.

1. **Who installs `sdk+0xb9e020`** (raw `adrp #0xb9e000` sweep over the sdk's whole `.text` - 44 sites - then a
   disassembly of each): the only writer of that slot is the *selector* `sdk+0x9e464`, whose last two instructions are
   `adrp x9,#0xb9e000; str x8,[x9,#0x20]`. It takes a mode in `w0`: `0` installs the **system-tick source at
   `sdk+0x9e410`** (the value the file itself already holds: `clock_gettime(1)` -> `bl nnosGetSystemTick`,
   `bl nnosGetSystemTickFrequency`, divide by 1e9, `mov w0,wzr`, `stp x8,x9,[x19]`, `ret` - it cannot fail),
   `3` installs whatever function the SDK registered in its table at **`sdk+0xb8b048`**, and any other value aborts
   (`sdk+0x9e4b4`). Its realtime twin is `sdk+0x9e39c` for slot `sdk+0xb9e018` (modes 1 / 3, table `sdk+0xb8b040`).
2. **What drives the selector**: `sdk+0x438eb0` is **`nntimeStartup`** (exact symbol, offset 0). It asks the time
   service (`bl sdk+0x6863a0`), and **when that succeeds** it installs `1` for the realtime clock and `3` - the
   *adjustable user clock* - for the monotonic one, replacing the working tick-based default.
3. **The host is why that succeeds.** `nxnative/dm/host/hle_time.c:26` force-binds `nn::time::Initialize` to a bare
   `return RES_OK` (`h_time_Initialize`) - no session, no shared memory, and no log line, which is why the log's seven
   `init takeover:` lines (nndiagStartup, oe, aoc, err, fs, pctl, diag) name every SDK init *except* this one.
   `nntimeStartup` is **not** force-bound, so the SDK's own copy runs and believes the time service is there.
4. **Then mode 3 fails.** That source reads the time service's **shared memory, which the host never opens** - the very
   mechanism `hle_time.c` already documents for its adjustable-clock take-over ("an abort in
   MonotonicSystemClock::GetCurrentTime, sdk+0x4421cc on that build"). Its failure is what the sdk's `clock_gettime`
   turns into `-1` with **EAGAIN (11)** (`sdk+0xa4350`, the `mov w19,#0xb` path), and `std::chrono::steady_clock::now()`
   (`sdk+0x5ee790`) then throws `std::system_error(11, "clock_gettime(CLOCK_MONOTONIC) failed")` - the abort at
   `sdk+0x5ee7dc`, the `sdk+0x5ee7e0` frame, `std::terminate`, libc++abi, `nn::diag::detail::VAbortImpl`, exit.
   So the chain is: host's `time::Initialize` no-op -> `nntimeStartup` picks the adjustable clock -> its shared memory is
   absent -> monotonic clock fails -> Unreal LowLevelTasks' timed wait dies in its first `steady_clock::now()`.

**The host clock the fix must reuse** (no new clock is needed): `hle_os.c` `now_ns()` (mach_absolute_time) and
`guest_ns()`, the guest clock behind both `mrs cntpct` and `svc 0x1E GetSystemTick` (`hle_svc.c:306` returns
`guest_ns() * 12 / 625`, with the `DM_TICK_HOLD` freeze for tests); `hle_time.c:36` already reads
`clock_gettime_nsec_np(CLOCK_MONOTONIC)`, and `hle_time.c:64-66` already serves the *realtime* C-library timespec from
the host clock (`GetStandardUserSystemClockCurrentTimespec` / `GetAdjustableUserSystemClockCurrentTimespec`). The
monotonic source is the one thing that list is missing.

**Proposed fix (host C, one file, `nxnative/dm/host/hle_time.c`).** Two ways, the first is the smaller:

* **A (preferred): take over `nntimeStartup`.** Add
  `HLE_FORCE("_Z13nntimeStartupv", "...", void, h_time_nntimeStartup, void)` next to the existing `time::Initialize`
  entry. It must run the SDK's own selectors with the mode a console uses when nobody serves the clock:
  `selector(w0 = 0)` for the realtime slot (`sdk+0x9e39c`) and for the monotonic slot (`sdk+0x9e464`), reached with the
  module base the host already has (`guest_sym`/`base + offset`, the same shape `h_time_AdjAdjust` uses for
  `AdjustableUserSystemClock::Adjust`). Mode 0 installs `sdk+0x9e410`, whose time comes from the tick the host already
  serves - monotonic since boot, exactly what `steady_clock` means. Nothing else changes; `clock_gettime(CLOCK_REALTIME)`
  stays on the source the host's timespec getter already feeds.
* **B: serve the selected source.** If mode 3 must stay (a game that reads the adjustable user clock), the host must
  answer what that source asks instead of leaving the shared page unmapped - i.e. the monotonic timespec from
  `clock_gettime_nsec_np(CLOCK_MONOTONIC)`, in the shape of the existing `h_time_timespec`.

**Cost and verification.** A host change means the native library is rebuilt, so the verification is one port re-run plus
one launch; the game should pass the 0.26 s point where it currently dies. There is **no** offline way to run the engine
here, but the change is testable without a device *only* in this sense: `DM_PROBE=sdk:0x9e4d8` prints, in x1, the source
currently installed at `sdk+0xb9e020` - before the fix it is the registered mode-3 function (not `base+0x9e410`), after
the fix it must be `base+0x9e410`. That probe is optional now: the selection is established from the code, and mode 0 is
the SDK's own default, not a hack.

**`env.txt`**: strip `DM_DBG=1` and the two dead probe rows (`main:0x827b4`, `main:0x827c0`); `env.txt.bak-probe4` can go
once they are gone. No probe row is required for the fix run.

**Fix applied 2026-12-03 (host C, one file, `nxnative/dm/host/hle_time.c`; the game, its profile and the guest modules are untouched).**

Route taken: the plan's A in the shape B would allow - the host runs the SDK's own startup and then corrects **only** the monotonic
slot; the real-time selection stays exactly what the SDK makes.

* New forced takeover `HLE_FORCE("nntimeStartup", ...)` / `h_time_nntimeStartup`. The symbol is the SDK's own **unmangled C name**
  `nntimeStartup`, not `_Z13nntimeStartupv`: the sdk's dynsym carries it as `nntimeStartup`, defined at `sdk+0x438eb0`. It runs the
  SDK's own startup through `guest_sym("nntimeStartup")` - the same shape `h_time_AdjAdjust` uses for
  `AdjustableUserSystemClock::Adjust` - so the real-time clock (mode 1 → `h_time_StdTimespec`, the host's real time), the service
  session and its bookkeeping stay unchanged, and then calls the SDK's monotonic selector `sdk+0x9e464` with **mode 0**, which
  installs `sdk+0x9e410` (the system-tick source the SDK itself starts with) into `sdk+0xb9e020`.
* **Why not simply a no-op** (the `hle_sdkinit.c` style): with no selection at all the *real-time* slot keeps mode 0 too, and
  `clock_gettime(CLOCK_REALTIME)` would then read the system tick = seconds since boot, bypassing the user-clock getters this file
  already answers (the Ace Attorney Investigations Collection fix at line 60). Mode 0 is used only where it is correct.
* **Why not serve mode 3 from the host clock** (option B in the narrow sense): the mode-3 source is a pointer the SDK keeps in its
  own table (`sdk+0xb8b048`) and calls with the guest ABI against a shared-memory context; a host function or a faked shared page
  would be more code and more assumptions than calling the SDK's own selector. The tick is monotonic since boot, which is what
  `steady_clock` means, and it is the clock the host already serves.
* Offsets: `NNTIME_STARTUP_OFF 0x438eb0` (the anchor, the address `guest_sym` returns) and `NNTIME_MONO_SELECT_OFF 0x9e464`. The
  selector is called only after its first three words are checked (`a9bf7bfd 910003fd 7100101f` = `stp x29,x30,[sp,#-0x10]!` /
  `mov x29,sp` / `cmp w0,#4`); on another SDK build the takeover logs
  `[RED] time: nntimeStartup: sdk+0x9e464 does not hold the monotonic selector ...` and leaves the SDK's choice alone instead of
  calling whatever is there.
* Log line, in the mechanism's own form (the run card shows it): `init takeover: nntimeStartup (real time as the SDK selects it;
  CLOCK_MONOTONIC = the system tick, mode 0)`, printed once.
* `nn::time::Initialize` (line 26) keeps `RES_OK` - that is what lets `nntimeStartup`'s query succeed, which is the path the
  takeover now runs - and its reason string was updated to say what the clocks now are ("real time from the user clock, monotonic
  from the system tick"), so the binding and the route agree.

**Evidence found while applying it (all offline, from the extraction and from the pack's own modules):**

* The sdk exports `nntimeStartup` (dynsym #18430, value `0x438eb0`) and **exactly one** relocation references it: an
  `R_AARCH64_JUMP_SLOT` for the GOT slot `0xb91098` - the slot the SDK's init chain calls through. That is why a forced takeover
  fires at all (`bind_sym` asks the force table first), the same mechanism behind the log's other `init takeover:` lines.
* `sdk+0x438eb0` disassembled: `bl sdk+0x6863a0` (the service), `cbnz` → panic, then `mov w0,#1; bl sdk+0x9e39c` and
  `mov w0,#3; b sdk+0x9e464` - exactly the chain the diagnosis describes.
* `sdk+0x9e464` (mode → source): `cmp w0,#4`; `cbz w0` → `adr x8,#0x9e410; str x8,[x9,#0x20]`; `cmp w0,#3` → `ldr x8,[x8,#0x48]`
  (the table mode 3 comes from); every other mode aborts. So 0 is the only usable mode besides 3.
* `sdk+0x9e410` (mode 0's source): `mov x19,x0` (the `timespec*`), `bl nn::os::GetSystemTick`,
  `bl nn::os::GetSystemTickFrequency`, divide by 1e9 (magic `0x112e0be826d694b3`, `asr #0x1a`, `madd` with -1000000000), `mov w0,wzr`,
  `stp x8,x9,[x19]` - it returns success unconditionally and stores `{sec, nsec}`.
* `nn::os::GetSystemTick` is `mrs x0, cntpct_el0; ret` at `sdk+0x14aa00`, and **that instruction is one of the profile's 44 `cntpct`
  gates** (`mods/sdk.gates.tsv`): the host serves it, so mode 0's value is the host's own monotonic clock (`guest_ns()`), the same
  one `hle_time.c:36` uses. The read cannot fail.
* The pack's own rewritten module agrees with the extraction: `mods/sdk.patched.bin` at `0x9e464` holds
  `a9bf7bfd 910003fd 7100101f` (the guard passes) and `nntimeStartup` is byte-identical at `0x438eb0` (the profile's two `cuts` are
  at `0x14fbf0` / `0x14fc5c`, so nothing moved).

**Verification (no device needed, and none ran):**

* Compiles with the port's own Android flags - the clang/NDK invocation `dm/android/build.py` uses
  (`--target=aarch64-linux-android31`, `-O2 -g -fPIC -fno-omit-frame-pointer -ffixed-x18`, `-DDM_ANDROID=1`, the same
  `-I`/`-include` set, up to `-Werror=incompatible-pointer-types`): **0 errors, 0 warnings**. The unmodified original compiles the
  same way, so these are the established flags and nothing else in the file was disturbed.
* The emitted code was disassembled out of the object: `guest_sym("nntimeStartup")` → `blr` (the SDK's own startup), then
  `ldr w8,[native-0x39aa4c]` (= `base+0x9e464`), three `cmp`/`b.ne` against `0xa9bf7bfd` / `0x910003fd` / `0x7100101f`, then
  `mov w0,wzr; blr x21` (the selector, mode 0), then the one-time log line; the `[RED]` path carries `w2=0x9e464` and the three words.
  The entry sits in `swforce` like every other takeover in the file.
* The guard words were checked against both the extracted `sdk` and the pack's `sdk.patched.bin`, so on this game the takeover takes
  the mode-0 path, not the `[RED]` one.
* Case-file copies: original in `orig/nxnative/dm/host/hle_time.c`, fixed file in `files/nxnative/dm/host/hle_time.c`, listed in
  `fix.md`.
* **Not proven without a device** (this is what the next run decides): that the game passes the 0.26 s point. A host change
  rebuilds the native library, so the proof is one re-port (a fresh `libdmplay.so`) plus one launch: the log should carry
  `init takeover: nntimeStartup ...`, `force:` should report one hit more, and the run should get past the NVN init into frames
  instead of ending in the `Break#2 reason=0` pair.

### 2026-12-03 10:37 Audio init calls an SDK 21 audio-device API the host does not hook; the SDK's own client is refused `audren:u` and aborts (status: fixed)

**Symptom.** The logo is drawn (frames 1-3 presented, `[nvn] WindowInitialize swap chain 2 textures, interval 1, first 1280x720`, a
1208x2624 60 Hz swapchain, ADPF open, pacing 60 fps), then at 119.205 s of the host clock:

```
[dm]   119.205s [RED] sf: the game connects to service audren:u itself, which the host does not serve
[dm]   119.205s game called nn::diag abort: Result 0xe15, call site sdk+0x22c128
[dm]   119.205s FATAL game aborted
[dm] CRASH sig=6 ... pc=libc.so+0x7be10(abort+0xa0) thread 0x34bb 'nx.android:play'
```

SIGABRT from `abort()`, not a segfault, and not a host `die()` of its own: the guest asked for the abort and the host's `diag_abort`
(`hle_sdk16.c:352`) is only the last step of it. Nothing else is red: no Vulkan error, no assert in a `hle_*.c`, no `[RED]` from
`hle_time.c`, the one other `[RED]` in the log (`[vk] the surface offers no format 0`) is the known cosmetic note.

**Cause.** `main`'s platform-setup wrapper (the function at `main+0x5190d50`, which in the same run sets the copyright visibility,
lists the output devices, sets the device volume and the on-screen-keyboard texts) calls
`nn::audio::SetDeviceOutputVolumeAutoTuneModeEnabled` - an SDK 21 device-volume API added after the SDK the host's audio layer was
written against. The host has no hook for it, so the SDK's own body runs: it calls `nn::audio::detail::GetAudioDeviceService()`, which
lazily calls `nn::audio::CreateAudioRendererManager()`, whose HIPC form (`CreateAudioRendererManagerByHipc`) opens the session to
**`audren:u`**. The host's sf layer (`hle_sf.c:20`, `sf_served[] = {"olsc:u", "bt", "btm:u"}`) refuses every other name with
`0xe15` (sm `ResultNotRegistered`, `hle_sf.c:49`), the manager creation raises `R_ABORT_UNLESS`, and `nn::diag` aborts. The game does
not use the audren *service* on this host at all - the host renders in-process through the SDK's own renderer (`hle_audren.c`) - so no
sound path was even attempted; the abort is a host gap, not a game fault.

**The full chain, symbolised read-only against the pack's own rewritten modules** (`ports/DragonQuestMonstersTheWitheredWorld-data/mods/main.patched.bin`
and `sdk.patched.bin`; module images, so file offset = module address, the same convention the earlier entries used; dynsym /
`R_AARCH64_JUMP_SLOT` read out of the MOD0 dynamic section, `eh_frame_hdr` for function bounds):

| frame in the log | what it is |
|---|---|
| `main+0x5190d70` | return of the call at `main+0x5190d6c`, PLT stub `main+0x7210d90`, GOT `0x92f80c0` = `_ZN2nn5audio40SetDeviceOutputVolumeAutoTuneModeEnabledEb` (JMPREL at `0x722d988`, 823 entries). The same wrapper's next calls resolve to `SetCopyrightVisibility`, `ListAudioOutputDeviceName`, `SetAudioDeviceOutputVolume`, `SetCopyrightImage`, the two swkbd setters |
| `sdk+0x1fcedc` | return of the `bl` at `sdk+0x1fced8` inside `_ZN2nn5audio40SetDeviceOutputVolumeAutoTuneModeEnabledEb` (dynsym value `0x1fcec0`, size 0x64); GOT `0xb940f8` = `_ZN2nn5audio6detail21GetAudioDeviceServiceEv` |
| `sdk+0x1fc3d8` | return of the `bl` at `sdk+0x1fc3d4` inside that `GetAudioDeviceService` (`0x1fc3a0`, size 0x94); GOT `0xb94108` = `_ZN2nn5audio26CreateAudioRendererManagerEb` (a 12-byte stub at `sdk+0x227900` that jumps on to the HIPC form) |
| `sdk+0x22c128` | inside `_ZN2nn5audio32CreateAudioRendererManagerByHipcEv` (`0x22bfa0`, size 0x188): the site `0x22c11c-0x22c124` is `add x0,sp,#8; str w20,[sp,#8]; bl` a thunk whose GOT `0xb8f738` is `_ZN2nn4diag6detail9AbortImplEPKNS_6ResultE` - `w20` is the failed `R_ABORT_UNLESS` result, 0xe15 |

The same trace is in the log's own `bt:` line, and the crash dump repeats it. Supporting facts:

* `main.patched.bin` holds **no** `audren:u` string (grep: 0 hits), so the refused connect is the SDK's client code, not the game's.
* Import diff of `main` (874 imports) against every `HLE` / `HLE_FORCE` / `HLE_FORCE_BIG` name in `nxnative/dm/host/*.c` and
  `nxnative/dm/gfx/*`: of the 55 `nn::audio` imports, 31 are unhooked, and **exactly one of those touches a service** -
  `SetDeviceOutputVolumeAutoTuneModeEnabled`; the other 30 are in-process helpers (config/parameter builders, voice slots, resampler
  maths, memory pool accessors). Everything else this wrapper calls is already served: `ListAudioOutputDeviceName`,
  `GetActiveAudioOutputDeviceName`, `Set`/`GetAudioDeviceOutputVolume`, `AcquireAudioDeviceNotificationForOutput`,
  `GetActiveAudioDeviceChannelCountForOutput` (`hle_audren.c:476-489`).
* The `nntimeStartup` take-over is **ruled out**: its takeover line prints the mode-0 wording (not the `[RED]` guard path), no
  `[RED]` comes from `hle_time.c`, the run is 1.3 s and three frames long instead of 0.26 s, and the guest got as far as vsync, ADPF
  and present pacing - all clock consumers - before the audio call. Every frame of the abort chain is `nn::audio`.
* This is the pattern the knowledge base's table already knows as `Break 0xe15` / "the NFC service is not served" (`#391`, host
  `hle_sdk16.c`): the fix is to hook the SDK client entry so the guest never connects. No case in this fork's own corpus or in the
  offline base covers this particular SDK 21 audio entry.

**Proposed fix (host C, one file, `nxnative/dm/host/hle_audren.c`, next to `h_ad_SetVol` / `h_ad_GetVol` at lines 484-485):**

```c
static int g_autotune;   // SDK 21's device volume auto-tune switch: the host owns the device volume, so it is only remembered
HLE_FORCE("_ZN2nn5audio40SetDeviceOutputVolumeAutoTuneModeEnabledEb",
          "device volume auto-tune: remembered, not applied (the host sets the device volume itself)",
          void, h_ad_AutoTune, int on) {
    static int once; if (!once++) LOG("audio device volume auto-tune %s (the host applies the device volume itself)", on ? "on" : "off");
    g_autotune = on;
}
HLE_FORCE("_ZN2nn5audio39IsDeviceOutputVolumeAutoTuneModeEnabledEv",
          "device volume auto-tune state: what the game last set", int, h_ad_AutoTuneGet, void) { return g_autotune; }
```

* Layer: the **host** (`libdmplay.so`), function `nn::audio::SetDeviceOutputVolumeAutoTuneModeEnabled` (the SDK 21 body is replaced), plus
  its getter as a guard. `HLE_FORCE` is right because `main` *imports* the symbol (it is one of the 823 JUMP_SLOTs); the other
  device hooks in the same file are `HLE_FORCE` too.
* Why a no-op is enough: the auto-tune mode only changes *how the device volume is chosen*. This host already hands out one fixed
  output device, keeps the volume the game sets (`g_dev_vol`) and never touches the Android device volume itself, so the switch has
  nothing to act on - the same reason `h_ad_SetVol` is "kept for the getter, not applied".
* The getter is not imported by `main`, so it is only a guard against the same lazy `GetAudioDeviceService` connect from some other
  SDK-internal path; one extra line, no risk.
* **Not** the fix: adding `"audren:u"` to `sf_served[]` in `hle_sf.c`. That would let the manager session be created and then answer
  every audren request with zeroed data, and the host does not implement that service on purpose - its audio goes through the SDK's
  own renderer in-process (`hle_audren.c`). The guest must stay out of that path, which is what the NFC hooks in `hle_sdk16.c` do for
  the same shape of failure.

**Verification (one re-port because a host file changes, then one launch):** the log should show
`[dm] audio device volume auto-tune off ...` once, **no** `[RED] sf: ... audren:u` line, and the run should move past the platform
setup into the game's own init - the next expected audio line is `audren: OpenAudioRenderer ... rate 48000 samples per frame ...` from the
host's renderer hook. If instead a *different* `[RED] sf: ... <service>` line appears, the same treatment applies to that entry (that
line names the next unserved service).

**Not known yet:** whether the game gets past this into actual gameplay - this wall was simply the first thing after the clock fix.

**Fix applied 2026-12-03 (host C, one file, `nxnative/dm/host/hle_audren.c`, next to `h_ad_SetVol` / `h_ad_GetVol`; the game, its profile and the guest modules are untouched).**

* `HLE_FORCE("_ZN2nn5audio40SetDeviceOutputVolumeAutoTuneModeEnabledEb", ...)` / `h_ad_AutoTune`: logs once
  (`audio device volume auto-tune on|off (the host sets the device volume itself)`) and remembers the switch in `g_autotune`. It never touches the
  device volume the host keeps (`g_dev_vol`) and never calls the SDK body.
* `HLE_FORCE("_ZN2nn5audio39IsDeviceOutputVolumeAutoTuneModeEnabledEv", ...)` / `h_ad_AutoTuneGet`: returns the remembered value; the storage is
  zero-initialised, so before the game sets anything it answers **`false` = auto-tune disabled**, which is the SDK's own start state - its body
  (`sdk+0x1fcf30`) stores `0` into its out byte (`sturb wzr,[x29,#-4]`) before it asks the service, so a caller that reads back before setting
gets exactly what a console would say.
* The argument is normalised with `(on & 0xff)`, because the guest passes a `bool` and only its low byte is defined; the emitted code is
  `and w20,w0,#0xff` then `cset w8,ne` / `stlr w8,[x9]` (an atomic store of 0/1).
* **Not done on purpose:** `audren:u` was *not* added to `sf_served[]` - the host renders through the SDK's own renderer in-process
  (`hle_audren.c` above), and a faked audren server would answer every request with empty data. This is the same shape as the NFC hooks in
  `hle_sdk16.c` (`#391`): hook the SDK's client entry so the guest never connects.

**Symbol names checked, not guessed (this was the one thing that could have silently done nothing):** the pack's own dynsym / JMPREL were
read with the same MOD0 reader the earlier entries used.

* `main.patched.bin`, dynsym #585 = `_ZN2nn5audio40SetDeviceOutputVolumeAutoTuneModeEnabledEb`, an `R_AARCH64_JUMP_SLOT` (type 1026, addend 0)
  at GOT **`0x92f80c0`** - the slot `force_lookup` binds, so the takeover fires. It is main's **only** `AutoTune` import.
* `sdk.patched.bin` exports the pair at `0x1fcec0` (setter, 0x64 bytes) and `0x1fcf30` (getter, 0x60 bytes) under those exact names. Both bodies
  do nothing but `bl sdk+0x67a450` (the service getter) and then a vtable call (`+0xb0` set, `+0xb8` get) - i.e. they are service clients only,
  which is why a hook is enough and no state has to be mirrored.
* No `bl` anywhere in `sdk.patched.bin` targets either body (a full-image sweep for `bl` with those targets: 0 hits), so the modules' import
  tables are the only way in - the GOT slot above covers main, the only caller.
* The getter is referenced by **no** module here (`JUMP_SLOT=0` in main, sdk and subsdk0), so its entry is the guard the plan wanted, not a
  live path. `loader.c`'s `force_check()` only *notes* an unreferenced entry (`forced takeover entry with no reference at all: ...`, printed
  when `DM_IMPORTS` is set) and counts it in `force: N entries hit, M not referenced by this game`; it aborts only with `DM_FORCE_STRICT=1`. So
  the extra entry costs one line under a diagnostic switch and nothing in a normal run.

**Other games on this phone - no risk (checked, not assumed):** every `*.patched.bin` of every installed pack and of every build left under
`work/*/android/patched_*` was scanned for the two names (01003C101454A000, AnimalCrossingNewHorizons, TalesOfEterniaRemastered,
010006E0230AC000, 01006F8002326000, and this game). The public `SetDeviceOutputVolumeAutoTuneModeEnabled` is imported by **exactly one module
in the whole set: this game's `main`**; the getter by none. The `AutoTune` references that do exist in the other SDK modules are the
**server-side** symbols (`nn::audio::server::AudioRendererManagerImpl::AudioDeviceImpl::Set/IsAudioDeviceOutputVolumeAutoTuneEnabled`, and the
`server::detail::` wrappers) - different names, untouched by this hook. So the change is inert for every other pack, and where a future pack does
call it, the semantics stay benign: the host owns the device volume (`g_dev_vol`, kept for the getter, never applied to Android's), renders
in-process, and never tunes anything, so a game that switches auto-tune on still hears its own mix.

**Verification (offline, no device run):**

* Compiles with the port's own Android clang/NDK flags - the `dm/android/build.py` invocation (`--target=aarch64-linux-android31`, `-O2 -g
  -fPIC -fno-omit-frame-pointer -ffixed-x18 -Wall`, `-DDM_ANDROID=1`, the full `-I`/`-include` set, up to `-Werror=incompatible-pointer-types`,
  the NDK sysroot/`-resource-dir`/`-rtlib=compiler-rt` of the arm64 host): **0 errors, 0 warnings**. The unmodified original compiles the same way
  with the same command, so these are the established flags and the rest of the file is undisturbed (the diff is the 12 added lines).
* The emitted force entries were read out of the object: both `swforce` sections resolve to `.rodata.str1.1` =
  `_ZN2nn5audio40SetDeviceOutputVolumeAutoTuneModeEnabledEb` + `h_ad_AutoTune` + its reason, and
  `_ZN2nn5audio39IsDeviceOutputVolumeAutoTuneModeEnabledEv` + `h_ad_AutoTuneGet` + its reason - i.e. the strings are byte-identical to the
  pack's import name above.
* The emitted code was disassembled: the setter normalises the bool (`and w20,w0,#0xff`), runs the one-time log, stores `cset ne` with `stlr`;
  the getter is `ldar w0,[x8]; ret` - an atomic load, no service call, no abort path.
* **Not proven without a device** (this is what the next run decides): a host change rebuilds the native library, so the proof is one re-port (a
  fresh `libdmplay.so`) plus one launch. The log should carry `audio device volume auto-tune off (the host sets the device volume itself)` once,
  **no** `[RED] sf: ... audren:u` line, and the game should move past the platform setup into its own init; the next expected audio line is
  `audren: OpenAudioRenderer ...`. If another `[RED] sf: ... <service>` line appears instead, that entry needs the same treatment.
* Case-file copies: original in `orig/nxnative/dm/host/hle_audren.c`, fixed file in `files/nxnative/dm/host/hle_audren.c`, both listed in
  `fix.md`.

## Upstream search
- 2026-12-03 10:44 re-searched before implementing (`kb_search.py "device volume auto-tune audren"`, `--local "audio auto-tune service"`): nothing on
either side, as with the 10:37 query. GitHub is still unreachable from this build (`tools/upstream_pr.py` is not shipped), so this stays a host-C
gap of this fork with no PR reference; the case-index row below is what the next game with this symptom will find.
- 2026-12-03 searched the offline knowledge base for this start-of-run abort (`kb_search.py --docs "0xe15"`, then
  `"ResultNotRegistered audren sf connect abort"`, `--local "service not served abort"` and `--local "0xe15"`): the `0xe15` query
  returns exactly one row, `runtime-symptoms.md` "Crash" - *A crash after the NFC tutorial / `Break 0xe15` / the NFC service is not
  served / host (`hle_sdk16.c`) / `#391`*, i.e. the same shape (an SDK client connecting to a service this host does not serve) but a
  different service and a different game. Nothing matches `audren:u` or an SDK 21 audio-device entry, and this phone's own cases have
  nothing. `tools/upstream_pr.py` is still not shipped in this build, so GitHub was not queried; this is a host-C gap of this fork.
- 2026-12-03 searched the offline knowledge base (`kb_search.py --docs` for `utoc`, `encrypted`,
  `IoStore encrypted`, `shader code archives`, `no key`; `--local` for `utoc`, `encrypted container`):
  the closest upstream cases are **#473** (an IoStore-only shader library is not "no Unreal step"; this
  fork has it - `profile_guess.py` counts `uepak.io_shader_tocs`), **#429** (Unreal 4.26 shaders inline
  in IoStore export bundles), **#402** (the split must not read modern paks whole) and **#428** (a pak
  key that `main` builds in code from two 16-byte literals - `uepak.code_keys`, present here; it yielded
  10 candidates for this game, none of which opens the pak index). **No case or PR covers an encrypted
  IoStore container / a key for the IoStore reader**, so this is a new gap in this fork's own tool,
  not a missing upstream fix.
- `tools/upstream_pr.py` is not shipped in this build of the app, so GitHub was not queried; the
  case-index table above is the offline equivalent and it answered.
- 2026-12-03 searched the offline knowledge base for the **runtime** symptom (keywords: `terminate exception abort`,
  `libc++abi`, `uncaught exception unwinder`, `abort at boot nvn`, `nvn boot abort sdk module assert`; section queries
  "Triage", "Crashes and boots", "Crash", "Read a crash report"; `--local` for `crash at boot`, `black screen`):
  **nothing covers a guest `std::terminate` / libc++abi abort.** The nearest entries are the `Break 0xe15` NFC case
  (`#391`), the boot-time rows of `runtime-symptoms.md` "Crash at boot, 1-3 s" (font glyph, read past a module, an
  unserved service, too small an address space) and `device-findings.md`'s NEO boot table - none is a C++ exception, and
  the log shows none of their markers (`CRASH sig=`, `[RED] sf:`, `AllocateAddressRegion ... refused`). So this is a new
  runtime case for this fork, not a known upstream fix.
- 2026-12-03 before implementing, re-searched the offline base for the fix itself (`kb_search.py "nntimeStartup adjustable user clock
  monotonic"`, `--local "clock_gettime monotonic"`): nothing on either side. The upstream is still not reachable from this build
  (`tools/upstream_pr.py` is not shipped), so no PR reference exists for this case - it is a host-C gap of this fork.

## Timeline
- 2026-12-03 10:41 player confirmed the audio plan. Read the pack's own dynsym/JMPREL first: main's import is
  `_ZN2nn5audio40SetDeviceOutputVolumeAutoTuneModeEnabledEb` as an `R_AARCH64_JUMP_SLOT` at GOT `0x92f80c0`, the sdk exports that and
  `_ZN2nn5audio39IsDeviceOutputVolumeAutoTuneModeEnabledEv` (0x1fcec0 / 0x1fcf30), and neither body has an in-module `bl` caller - the import
  tables are the only way in.
- 2026-12-03 10:43 fix written in `hle_audren.c` next to the device-volume hooks: a `HLE_FORCE` for the setter (one-time log line, the value
  remembered, never applied) and one for the getter (answers `off` = the SDK's own start state until the game sets something). `audren:u` stays
  out of `sf_served[]` on purpose.
- 2026-12-03 10:44 cross-game check: every installed pack and every build left under `work/*/android/patched_*` was scanned for both names -
  only this game's `main` imports the setter, none imports the getter, and the other SDKs' `AutoTune` references are the server-side symbols.
  The change is inert for the other three packs.
- 2026-12-03 10:45 verified offline: the file compiles with the port's own clang/NDK flags (0 errors, 0 warnings, the original likewise); the
  object's two `swforce` entries name exactly those mangled symbols, the setter disassembles to `and w20,w0,#0xff` + log + `stlr`, the getter to
  `ldar w0,[x8]; ret`. Original in `orig/`, fixed file in `files/`, `fix.md` extended; status fixed, the proof is one re-port plus one launch.
- 2026-12-03 10:33 a launch after the `nntimeStartup` fix: 61,885-byte log, 1.3 s, logo drawn (3 frames), then SIGABRT at the audio
  setup - `[RED] sf: ... audren:u`, `nn::diag abort: Result 0xe15, call site sdk+0x22c128`.
- 2026-12-03 10:36 symbolised the abort chain read-only against the pack's `main.patched.bin` / `sdk.patched.bin`: main called
  `nn::audio::SetDeviceOutputVolumeAutoTuneModeEnabled` -> `detail::GetAudioDeviceService` -> `CreateAudioRendererManager` ->
  `CreateAudioRendererManagerByHipc` -> `AbortImpl(0xe15)`. The 0xe15 is the host's own `hle_sf.c:49` answer for an unserved name.
- 2026-12-03 10:37 import diff of `main` against the host's hooks: `SetDeviceOutputVolumeAutoTuneModeEnabled` is the only
  service-touching `nn::audio` import left unhooked (the other 30 are in-process helpers), so one `HLE_FORCE` no-op is the fix.
  The `nntimeStartup` take-over is ruled out (it printed its mode-0 success wording) and the plan is written, awaiting approval.
- 2026-12-03 08:56 build b123e238 starts; survey, provisional profile, extract v1, 20 DLC extracted.
- 2026-12-03 09:12 rewrite of `main` reaches 1117/1120 pieces; "UE shader decode" fails on the
  encrypted `pakchunk0-Switch.utoc`; build recorded FAILED, no artifact.
- 2026-12-03 case opened; the case file written before the investigation.
- 2026-12-03 root cause located in `uepak.job()` (IoStore container opened without a key) and
  proven: the game's own key in `main` decrypts both the pak index and the `.ucas` container, and the
  two shader libraries parse. Plan written, awaiting the player.
- 2026-12-03 player confirmed the plan; `io_key()` added to `nxnative/dm/gfx/tools/uepak.py` and wired
  into `job()` and `io_shader_tocs()`; original kept in `orig/nxnative/dm/gfx/tools/uepak.py`, the
  changed file in `files/`, `fix.md` written.
- 2026-12-03 verification on the existing extraction: the container opens with the key (9.1 s to find
  it), both libraries parse (1,839 + 24,989 shaders) and `job()` runs its round in 14.2 s, asking for
  4,033 Oodle streams instead of failing on the container. Status fixed; the player re-runs the port.
- 2026-12-03 the port completed and the pack was made (09:36); the first launch (09:39) dies 0.26 s after the NVN init,
  before a frame, and the app records "process exited abnormally (1)".
- 2026-12-03 runtime case opened (build track closed). `log_triage.py`: no crash signature, the log just stops; the tail
  is the host's fatal-break handler (`Break#1 reason=0x80000007` notification, then `Break#2 reason=0` panic ->
  `_exit(42)`). Two runs, identical.
- 2026-12-03 symbolised both backtraces against the pack's own `mods/sdk.patched.bin` and `mods/main.patched.bin`: the
  abort is `nn::diag::detail::VAbortImpl` reached from `std::terminate` (libc++abi), thrown out of main's libc++ condition
  variable - `pthread_cond_clockwait` (main+0x827b0) returned an unexpected errno and
  `std::__throw_system_error("condition_variable timed_wait failed")` (main+0x827c0) was called.
- 2026-12-03 both suspects checked on the way: the IoStore `io_key()` fix is build-time only and the packs load fine
  (RomFS, 20 DLC, 26,397-shader bundle); no SDK service is refused (`stubs=0`, every init takeover served, `Result=0`).
  GPU/driver and memory are clean too. Root cause narrowed to the guest's condition-variable timed wait; the one unknown
  is the errno libc++ rejected, and the host dropped it (`DM_DBG` is off, so `nn::diag`'s message never reached the log).
  Plan written: one `DM_DBG=1` launch, then the fix at whichever layer the errno names.
- 2026-12-03 09:50 the `DM_DBG=1` run gave no text at all: `g_flag.dbg`'s only consumer is the svc 0x27
  `OutputDebugString` handler (`hle_svc.c:308`), and this abort does not go through it (libc++abi prints through
  `sdk+0x664570`, nn::diag through the guest's console, both on guest fd 2). DM_DBG is a dead end for this case.
- 2026-12-03 read `hle_thread.c` for the wait path: a condition wait (`block(t,2,ns)`, svc 0x1C) can only return `0` or
  `R_TIMEOUT 0xEA01`, both of which the guest maps to success/ETIMEDOUT and libc++ accepts; `R_BAD_STATE`/`R_CANCELLED`
  belong to svc 0x34/0x17/0x18. So the unexpected errno is either the guest's own (EINVAL/EPERM) or comes through
  `WaitForAddress`. Plan v2 written: probe `main+0x827c0` (errno in x0) and `main+0x827b4` (pthread_cond_clockwait's
  return value) in one launch, `DM_PROBE=main:0x827b4,main:0x827c0`, with a table of what each value proves.
- 2026-12-03 09:53 the DM_PROBE run (probes at main+0x827b4 and main+0x827c0, both installed with the expected original
  instructions) produced **no hit at all**: the condition wait is never reached, so main+0x827c0 is dead for this case.
- 2026-12-03 symbolised that run: main+0x82610 is Unreal LowLevelTasks' hand-written timed wait (std::mutex::lock,
  std::condition_variable::wait, pthread_cond_clockwait, mutex::unlock), and the frame `main+0x82738` is the return of
  `bl std::chrono::steady_clock::now()` at 0x82734. That function (sdk+0x5ee790) calls `clock_gettime(CLOCK_MONOTONIC)`
  and, on a nonzero return, throws `std::system_error(errno, "clock_gettime(CLOCK_MONOTONIC) failed")` (string at sdk
  rodata 0x934f20, abort at sdk+0x5ee7dc = the sdk+0x5ee7e0 frame) before std::terminate, libc++abi and nn::diag's
  VAbortImpl. The sdk's clock_gettime returns EAGAIN (11) for a failing monotonic source (indirect call through the sdk
  pointer at 0xb9e020). So the crash is a missing/failing CLOCK_MONOTONIC in the guest, not the condvar or the mutex.
- 2026-12-03 plan v3 written: probe `sdk:0x9e4d8` (x1 = the installed monotonic implementation) and `sdk:0xa43ac` (the
  EAGAIN site), then fix in the host: the SDK init takeover that should install the time source, or the svc 0x1E
  GetSystemTick HLE if the implementation is already tick-based. DM_DBG and the two old probe rows should be dropped.
- 2026-12-03 offline (no device run): a raw `adrp #0xb9e000` sweep of the sdk's `.text` found the only writer of
  `sdk+0xb9e020` - the selector `sdk+0x9e464` (`str x8,[x9,#0x20]`), which installs mode 0 = the system-tick source at
  `sdk+0x9e410` (the file's own default, which cannot fail) or mode 3 = the function registered in its table at
  `sdk+0xb8b048`. The caller is `sdk+0x438eb0` = **`nntimeStartup`**: it asks the time service, and on success installs
  mode 1 (realtime) and **mode 3, the adjustable user clock, for CLOCK_MONOTONIC**.
- 2026-12-03 the host is what makes that query succeed: `hle_time.c:26` force-binds `nn::time::Initialize` to a bare
  `return RES_OK` (no session, no shared page, and no log line - hence the log's seven `init takeover:` lines naming
  every SDK init except this one), while `nntimeStartup` is not force-bound, so the SDK's own copy runs. The mode-3
  source reads the time service's shared memory, which the host never maps - the failure `hle_time.c` already documents
  for its adjustable-clock take-over - so `clock_gettime(CLOCK_MONOTONIC)` returns EAGAIN (11) and libc++ throws.
- 2026-12-03 plan written (host C, `nxnative/dm/host/hle_time.c`): take over `nntimeStartup` and run the SDK's own
  selectors with mode 0 (the tick source the host already serves through `guest_ns()` / svc 0x1E), or serve the mode-3
  source from `clock_gettime_nsec_np(CLOCK_MONOTONIC)` in the shape of the existing `h_time_timespec`. Verification: one
  port re-run (host rebuild) plus one launch; `DM_PROBE=sdk:0x9e4d8` (x1) would show `base+0x9e410` afterwards, but no
  probe run is needed.
- 2026-12-03 player confirmed the plan. Checked the mechanism first: the sdk exports `nntimeStartup` as an **unmangled** symbol at
  `0x438eb0` with exactly one `R_AARCH64_JUMP_SLOT` relocation (GOT slot `0xb91098`), so a forced takeover fires - the plan's
  `_Z13nntimeStartupv` spelling would have been an entry nothing references.
- 2026-12-03 disassembled the chain from the extraction to pin the route: `sdk+0x438eb0` = service query → mode 1 (real time) →
  mode 3 (monotonic); `sdk+0x9e464` mode 0 installs `sdk+0x9e410`, whose value comes from `nn::os::GetSystemTick`
  (`mrs cntpct` at `sdk+0x14aa00`, one of the profile's `cntpct` gates = the host clock) and which returns success always. Decided to
  keep the real-time selection and correct only the monotonic slot: mode 0 for both would hand `CLOCK_REALTIME` the tick and bypass
  the host's real-time getters.
- 2026-12-03 fix written in `hle_time.c`: `HLE_FORCE("nntimeStartup", ...)`, runs the SDK's own startup via `guest_sym`, then calls
  `sdk+0x9e464` with mode 0 behind a three-word instruction guard, with the `init takeover: nntimeStartup ...` log line. Original
  copied to `orig/`, fixed file to `files/`, `fix.md` extended.
- 2026-12-03 env.txt needs nothing: the last port run rewrote it, so the old `DM_DBG=1` and the two dead probe rows are already gone
  (the file now holds only `DM_ROMFS`, `DM_AOC_DIR`, the two fonts, `DM_VK_MT_REPLAY`, `DM_LANG`, `DM_VK_DRIVER`). No probe row is needed for
  the fix run - the `init takeover: nntimeStartup ...` line it prints says whether the mode-0 path was taken.
- 2026-12-03 verified offline: compiles with the port's Android clang/NDK flags (0 errors, 0 warnings; the original compiles the same
  way), the object disassembles to exactly the intended call sequence, and the guard words match `mods/sdk.patched.bin` at `0x9e464`.
  Status fixed; the player re-ports and launches to prove the fix on the device.

## Case index row
```json
{"number": "case-01000F1021FB0000-audio-autotune-abort", "title": "fix(host): hook nn::audio::SetDeviceOutputVolumeAutoTuneModeEnabled so the SDK never creates the audren:u renderer manager this host does not serve", "symptom": "crash", "game": "DRAGON QUEST MONSTERS: The Withered World", "ids": "01000F1021FB0000", "files": ["nxnative/dm/host/hle_audren.c"], "summary": "With the clock fixed the run reached presented frames (the logo) and then died 1.3 s in with SIGABRT from abort(): the game's platform-setup wrapper (main+0x5190d50) called nn::audio::SetDeviceOutputVolumeAutoTuneModeEnabled (SDK 21, imported at main's GOT 0x92f80c0, the pack's only AutoTune import), which the host does not hook, so the SDK's own body (sdk+0x1fcec0, a pure service client) ran and called detail::GetAudioDeviceService -> nn::audio::CreateAudioRendererManager -> CreateAudioRendererManagerByHipc (sdk+0x22bfa0), which opens audren:u; hle_sf.c refuses every name outside sf_served with 0xe15 (ResultNotRegistered), R_ABORT_UNLESS called nn::diag AbortImpl and the guest aborted - the fix is a HLE_FORCE no-op plus its getter (sdk+0x1fcf30, answering off, the SDK's own start state) in hle_audren.c next to the other device-volume hooks, because the host owns the device volume and renders in-process; verified offline: compiles with the port's Android clang flags (0 warnings), the object's swforce entries name those exact mangled symbols, and no other installed pack imports either."}
```
```json
{"number": "case-01000F1021FB0000-condvar-terminate", "title": "fix(host): take over nntimeStartup so CLOCK_MONOTONIC keeps the SDK's system-tick source instead of the unservable adjustable user clock", "symptom": "crash", "game": "DRAGON QUEST MONSTERS: The Withered World", "ids": "01000F1021FB0000", "files": ["nxnative/dm/host/hle_time.c"], "summary": "The first launch died 0.26 s after the NVN init with no frame drawn, as an uncaught std::system_error: the SDK's nntimeStartup (sdk+0x438eb0, an unmangled symbol with one JUMP_SLOT relocation at sdk+0xb91098) asked the time service, succeeded because the host force-binds nn::time::Initialize to RES_OK, and selected mode 3 - the adjustable user clock, which reads time-service shared memory the host never maps - as the C library's CLOCK_MONOTONIC source (sdk+0x9e464 writes sdk+0xb9e020), replacing the system-tick default at sdk+0x9e410; clock_gettime(CLOCK_MONOTONIC) returned EAGAIN and std::chrono::steady_clock::now() (sdk+0x5ee790) threw, std::terminate and nn::diag abort ended the process; the fix force-takes-over nntimeStartup in hle_time.c, runs the SDK's own startup (real time stays the host user clock) and then calls the monotonic selector with mode 0 - the tick source the host serves through the gated mrs cntpct at sdk+0x14aa00 - behind a three-instruction guard, logging 'init takeover: nntimeStartup'."}
```
```json
{"number": "case-01000F1021FB0000-iostore-key", "title": "fix(tooling): pass the game's own AES key to the IoStore reader, not just to the pak reader", "symptom": "build", "game": "DRAGON QUEST MONSTERS: The Withered World", "ids": "01000F1021FB0000", "files": ["nxnative/dm/gfx/tools/uepak.py"], "summary": "The Unreal shader decode stopped with 'the container is encrypted and no key was given': uepak.job opened every IoStore .utoc without a key although find_key already finds the game's AES key in main, and that same key decrypts the .ucas shader libraries; the fix adds io_key, which searches like find_key but validates a candidate on a stored ShaderLibrary chunk's version-1 stamp, and passes it to Toc in job() and io_shader_tocs()."}
```

## Red lines
- Never delete or overwrite the player's data packs or game profiles.
- Game files and keys never go into the case file.
- No code changes without the player's confirmation: the diagnosis phase only writes the plan.
- If a case run for this game is already going, do not start another (say so to the main session).
