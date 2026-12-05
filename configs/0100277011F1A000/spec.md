# Super Mario Bros. 35 (0100277011F1A000) case file

## Current state
Fixed and verified headless on this phone: the boot no longer aborts in `nn::time`. The game
reaches `nnMain`, brings up nvn/audio/save, makes its snapshots, claims no periodic benefit
(the host now answers that call itself), commits saves, and keeps recording frames for as long
as the run is left alive (90 s / frame 5170+ in the verification run) - instead of dying at
4.4 s with `Break#1 reason=0 Result=0 svc at sdk+0xfca90`. The rebuilt Android runtime carries
the hook. What is left is the player's own launch from the game page (nobody else can launch
the pack: SecurityException, no adb), and with it the title screen and the stage-3 measurement.
The player's original log put the abort at 619.9 s of its own clock (its time base jumps once
during the boot); the headless clock puts the same abort at 4.4 s.

## Lifecycle
Current stage: 2 (it runs but misbehaves) - the boot abort is fixed and verified headless;
the stage stays open until the player confirms the launch
- [x] stage 0 - assets and identification: the survey exists
  (`work/0100277011F1A000_build/0100277011F1A000_survey/survey.md`: nnSdk 9.6.0, NEX-4_6_5 and
  NintendoSDK_NVN-9_6_0, an online title - it imports nn::socket, nn::ssl, nn::account, nn::nifm)
- [x] stage 1 - it builds: the runtime builds and loads; the log shows the module bases, the
  rewriter's gates and sites, nvn init with 164 functions, the first 3 frames and save commit #1
- [ ] stage 2 - it runs correctly: the boot abort in `nn::time` is fixed (the host answers
  `ClaimPeriodicBenefitWithUserSystemClock` now; headless run past it, no `Break#`); NOT ticked -
  the player's own launch from the game page is the confirmation, and nobody else can launch the
  pack (SecurityException, no adb)
- [ ] stage 3 - performance and stability: not measured yet - the headless run has no graphics
  (`--gfx null`), so frame rate and stability need the player's launch
- [ ] stage 4 - the player confirms it is playable: the player has not seen the title screen yet
  (the fix is in the pack; one launch from the game page decides it)
- [ ] stage 5 - it can go upstream: the fix has to work here first; the profile is still the
  "Provisional game profile (... not checked by hand)" one, `android.tsv` status `experimental`

## Build problems
(none - the runtime builds; the failure is at run time)

## Runtime problems

### 2026-12-04 The boot aborts in nn::time::ClaimPeriodicBenefitWithUserSystemClock (status: fixed) [stage 2]
Symptom: the game 闪退s back to the home screen a few seconds after the launch - two runs in
`events.jsonl` (`process_exit`, code 1). The player's `log.txt` ends with no `CRASH` line and
no `[RED]` line: line 216 `[dm] 619.875s Break#1 reason=0 Result=0 svc at sdk+0xfca90`, line
217 the backtrace
`sdk+0x559c0 sdk+0x55a88 sdk+0x55b20 sdk+0x2cd3b8 main+0x3acc main+0x39bc main+0xa04fc …`.
Cause: `main` imports `nn::time::ClaimPeriodicBenefitWithUserSystemClock(PeriodicBenefitClaimContext*,
const ClockSnapshot&, const TimeSpan&, const TimeSpan&, const CheckCalendarTimeCallback*)`
(main+0x3ac8 calls it with the snapshot `ClockSnapshot::CreateWithStandardSystemClock` made at
main+0x3a88) and the host has no hook for it (`nxnative/dm/host/hle_time.c`). `nn::time::Initialize`
is a hook that only returns `RES_OK`, so the SDK's time-service object is never created; the SDK's
own body of ClaimPeriodicBenefit then finds that object null (its guard at sdk+0x2cd334-0x2cd358
jumps to the failure stub at sdk+0x2cd3a0) and runs the SDK's unexpected-state path:
`VAbortImpl` → `AbortImpl` → `OnAssertionFailure` → `svcBreak`. This is the class the knowledge
base already names: runtime-symptoms.md "A crash right after nnMain, `nn::time::Initialize` was a
no-op, so the service object was never made" (host `hle_time.c`, #413), and porting-method.md
rule 1 - a service-reaching SDK function must be replaced by a hook on its public entry point.
The other 14 nn::time imports of `main` are safe as they are (8 hooked; the rest are the
ClockSnapshot constructor, `operator!=`/`operator-` on the plain structs, and
`StandardNetworkSystemClock::now`/`to_time_t`, which run natively and only call hooked getters).
Proposed fix: take ClaimPeriodicBenefitWithUserSystemClock over in `hle_time.c` (a HLE_FORCE
entry on the mangled public symbol): log it once and answer the claim with a failure
(`RES_FAIL`, 0x2A2 - hle.h's convention for a cut service feature) without writing the
game-owned context, so the game's own check (`cmp w0,#2` at main+0x3acc, its "benefit claimed"
state) reads "nothing claimed" and the boot goes on. No engine code else changes; the file
lands in the game's config overlay, never in the tool tree.
Evidence:
- the abort resolves to an SDK abort chain, not graphics and not memory: `sdk+0x559c0` =
  `nn::diag::detail::VAbortImpl+0xc0`, `sdk+0x55a88` = `AbortImpl`, `sdk+0x55b20` =
  `OnAssertionFailure` (nearest dynsym entries of the decompressed `sdk` image), and
  `sdk+0x2cd3b8` is inside `nn::time::ClaimPeriodicBenefitWithUserSystemClock…` (function at
  `sdk+0x2cd320`; 0x2cd3b8 is the instruction after its `bl` into the abort helper)
- the caller at `main+0x3acc` is the return address of `bl #0xa78710`, a PLT stub whose GOT slot
  0xdfe608 is that same symbol; `main+0x3a88` is the GOT slot 0xdfe600 =
  `ClockSnapshot::CreateWithStandardSystemClock` (hooked, and the log's last line before the
  abort is that hook's `ToCalendarTime: first conversion 1796397662 → 2026-12-04 23:21`)
- `hle_time.c` names the situation itself: "the SDK's MonotonicSystemClock whose service object
  the host never creates (time::Initialize is a no-op here)"
- headless reproduction on this phone, identical to the player's log: exit code 42,
  `run1.log` line 131 `[dm] 4.425s Break#1 reason=0 Result=0 svc at sdk+0xfca90` and line 132
  the same backtrace (frames `sdk+0x2cd3b8 main+0x3acc main+0x39bc …`)
- not the memory layout: `mem_layout.py` on this profile gives reserve 4 GB / alias 256 MB /
  stack 256 MB / app_pool 3.2 GB and the headless log has no `[mem]` refusal
  (the neighbouring case 0100FB701C48C000, the same 闪退 with `CRASH sig=11` plus 8 refused
  `AllocateAddressRegion`, is a different cause and its fix does not apply here)
Fix (landed): `overlay/nxnative/dm/host/hle_time.c` gained one `HLE_FORCE` table entry
`h_time_ClaimBenefit` on
`_ZN2nn4time39ClaimPeriodicBenefitWithUserSystemClockEPNS0_27PeriodicBenefitClaimContextERKNS0_13ClockSnapshotERKNS_8TimeSpanES8_PKNS0_25CheckCalendarTimeCallbackE`
right after the `time::Initialize` / `IsInitialized` entries: it logs once
(`time::ClaimPeriodicBenefitWithUserSystemClock: the time service is not served, nothing to
claim (result 0x2a2, the context stays untouched)`), touches none of its five arguments and
`return RES_FAIL;` - the SDK's own body (and with it the abort path) never runs. No other engine
file changed. This is a `HLE_FORCE` and not a `HLE_FORCE_IF` because the entry only replaces a
function the SDK aborts in on this host; it must be in the table or loading reports a symbol
nobody references.
Config: `0100277011F1A000--20261204-153150` (title "Super Mario Bros. 35 time-claim fix").
Its overlay is the shared `edge` config's 51 files (the base this pack was built from,
`base_code_version 0.4.1@a00fdffd`, unchanged since: `drift` is empty) plus the one changed
`nxnative/dm/host/hle_time.c`; its `profile/0100277011F1A000/` holds the game's 8 profile tables
(as the pack's copy). 60 content files, digest 5667ac6c4b01f921.

Reproduction (the phone as its own host - no adb; this is the unfixed baseline and the
verification of the fix). `<pack>` is /data/user/0/com.nx.arm/files/ports/SuperMarioBros35-data,
`<cfg>` the game's config folder under $NX2A_CONFIGS:
- the headless host `dmhost` is built from a tree with the fix applied (see the plan items),
  as `build.py --exe --gfx null --release`; two build quirks on this phone: (a) `glslc` needs
  `LD_LIBRARY_PATH="$NX2A_TOOLCHAIN/lib:$LD_LIBRARY_PATH"` (appending, not replacing - the
  rootfs python is glibc and lives off the same variable), (b) copy the already generated
  `*.spv.h` of `work/0100277011F1A000_build/android/host/gen/0100277011F1A000/` into
  `<out>/gen/0100277011F1A000/` first, or build.py runs glslc and fails on `libshaderc`
- `DM_GAMES_DIR=<pack>/profile` is needed by build.py (the game profile lives in the pack)
- the boot command: `DM_ROOT=<rundir> DM_ROMFS=…/extract/v1/RomFS DM_SAVE=<rundir>/save
  DM_TEMP=<rundir>/temp DM_SHARED_FONT=<pack>/standard.ttf DM_SHARED_FONT_EXT=<pack>/nintendo_ext.ttf
  DM_DBG=1 timeout 90 <out>/dmhost <pack>/mods` - argv[1] must be the pack's `mods` folder
  (the `*.fixups.tsv` files are read from beside the modules; the pack root gives
  `FATAL open …/main.fixups.tsv`)
- what it covers: `--gfx null` means no rendering and no present, so boot-path, nnMain, service,
  memory and network faults reproduce; a graphics-only fault would not show and needs the app
Plan:
- [x] 1. Copy `nxnative/dm/host/hle_time.c` from the tool tree into the config's `overlay/` and add
      `HLE_FORCE("_ZN2nn4time39ClaimPeriodicBenefitWithUserSystemClockEPNS0_27PeriodicBenefitClaimContextERKNS0_13ClockSnapshotERKNS_8TimeSpanES8_PKNS0_25CheckCalendarTimeCallbackE", "the time service is not served; offline nothing to claim", Result, h_time_ClaimBenefit, void *ctx, const void *snap, const void *span1, const void *span2, const void *cb)`
      there - it logs once and `return RES_FAIL;`, writing nothing (the context belongs to the
      game) - verify: `config_write.py record --config <cfg>` accepts it and the manifest lists
      `nxnative/dm/host/hle_time.c`
      -> done: config `0100277011F1A000--20261204-153150`; `record` accepted it (60 content files,
      digest 5667ac6c4b01f921) and the manifest lists `overlay/nxnative/dm/host/hle_time.c`. The
      config carries the shared `edge` config's whole overlay (51 files) plus this file, because the
      pack was built from `edge` - an empty overlay would drop what edge brings on the next rebuild;
      the game's profile tables are in the config's `profile/0100277011F1A000/`
- [x] 2. Build the headless host with that file: `cp -a $NX2A_REPO/nxnative $TMPDIR/nxfix`,
      `cp <cfg>/overlay/nxnative/dm/host/hle_time.c $TMPDIR/nxfix/dm/host/`, then
      `LD_LIBRARY_PATH="$NX2A_TOOLCHAIN/lib:$LD_LIBRARY_PATH" DM_GAMES_DIR=<pack>/profile python3
      $TMPDIR/nxfix/dm/android/build.py --game 0100277011F1A000 --out $TMPDIR/hostfix --jobs 8
      --ndk $NX2A_NDK --exe --gfx null --release` (with the `*.spv.h` copy of the note above) -
      verify: `linked …/hostfix/dmhost`
      -> done: `compiled 190 sources, 0 failed` / `linked $TMPDIR/hostfix/dmhost`
- [x] 3. Run the reproduction boot of the note above twice - once with the current
      `work/…/host-glslc/dmhost` (the baseline) and once with `$TMPDIR/hostfix/dmhost` - verify:
      baseline exits 42 with `Break#1 reason=0 Result=0 svc at sdk+0xfca90` and the
      `sdk+0x2cd3b8` backtrace; the fixed run prints the new
      `time: ClaimPeriodicBenefitWithUserSystemClock …` line, has no `Break#` / `CRASH` / `bt:`
      line at all and is still recording frames when `timeout 90` kills it (exit code 124)
      -> done, and passed: baseline `$TMPDIR/baseline.log` exit 42, line 131
      `[dm] 4.370s Break#1 reason=0 Result=0 svc at sdk+0xfca90`, line 132 the
      `sdk+0x2cd3b8 main+0x3acc …` backtrace (the player's log, reproduced);
      fixed `$TMPDIR/fixed.log` exit 124 at `timeout 90`, line 137
      `[dm] 4.263s time::ClaimPeriodicBenefitWithUserSystemClock: the time service is not served,
      nothing to claim (result 0x2a2, the context stays untouched)`, then save commit #2 at 4.266 s
      and frames on to `[nvn] frame 5100` / 90.002 s (`received SIGTERM: graceful exit`); 0
      `Break#` / `CRASH` / `bt:` lines in the whole file
- [x] 4. If item 3's fixed run stops again at another offset, change only the returned value in
      the same hook to the one the game's own check compares against (`cmp w0,#2` at
      main+0x3acc - `return (Result)2;`) - verify: no `Break#` in the new log; if it aborts
      elsewhere, write that backtrace into this entry instead of guessing a second hook
      -> not needed: item 3's fixed run went on past the claim with `RES_FAIL` (`0x2a2`, which the
      game's `cmp w0,#2` reads as "nothing claimed") and never aborted again - one hook, one value
- [x] 5. Rebuild the Android runtime with the config (`phone_cli rebuild-runtime … --config <cfg>`)
      and put the game in the player's hands: one launch from the game page - verify: the player
      sees the title screen instead of the home screen, and `log.txt` has no `Break#` line
      -> rebuilt: `rebuild-runtime … --config 0100277011F1A000--20261204-153150 --jobs 8`, exit 0,
      `compiled 202 sources, 0 failed`, `Runtime updated:
      /data/user/0/com.nx.arm/files/ports/SuperMarioBros35-data`; the installed
      `runtimes/0100277011f1a000/libdmhost.so` contains the hook's mangled symbol and its reason
      string, `build.json` has `profile_h 6d3a0d06…`, the pack's manifest now records
      `built_from {"kind":"config","folder":"0100277011F1A000--20261204-153150","digest":"5667ac6c4b01f921"}`.
      Also booted the config's own stack headless (a staged copy of the engine with the config's
      overlay and profile, `--exe --gfx null --release`): `compiled 191 sources`, then
      `$TMPDIR/cfg.log` exit 124 at `timeout 45`, hook line at 4.414 s, `[nvn] frame 2400`, 0
      `Break#` / `CRASH` / `bt:`. What is open on this item is only the player's launch itself
- [x] 6. Close the case: `record` again (the settled spec.md travels with the pack), release the
      fix lock with `config_write.py done --game 0100277011F1A000`, and set the Lifecycle's stage
      2 tick from the player's confirmation
      -> done except the stage-2 tick: `record` run again after this entry was settled (the config
      holds the finished spec.md), the fix lock released with `done`; the stage-2 tick waits for the
      player's confirmation, which is the only thing left

## Upstream search
- 2026-12-04 the knowledge base first (offline): runtime-symptoms.md has the row "A crash right
  after nnMain - `sdk+0x211a7c`, `ldr x8,[x0]` with `x0=0` - `nn::time::Initialize` was a no-op,
  so the service object was never made - host (`hle_time.c`) - #413 - dispatch by SDK", and
  porting-method.md rule 1 "a missing hook shows up at run time as an abort … hook the outermost
  public function in that backtrace". #413 is this fork's Layton's Mystery Journey DX+ profile
  work; it fixed the Adjust path of the same missing object, not this function, so it is the
  pattern to follow, not a ready fix.
- 2026-12-04 GitHub (`tools/upstream_pr.py --query "nn::time Initialize no-op time service abort"
  --include-issues`): reachable; the only match is shirai91/nx2android #413 (merged) as above.
  Queries `"nn::time Initialize service object abort"` and `"Super Mario Bros 35"` returned no
  PR or issue for this title or for ClaimPeriodicBenefit.
- 2026-12-04 the fork's own tree: `grep -rn ClaimPeriodicBenefit` over `nxnative/`, `configs/` and
  `gamespec/` finds nothing - no game's config has solved this before, so the fix is a new core
  hook in `hle_time.c`.

## Timeline
- 2026-12-04 15:10 the case opened: two `process_exit` (code 1) events, no crash line in `log.txt`
- 2026-12-04 15:12 `log_triage.py`: "no crash signature in either log"; 0 `[RED]` lines; the last
  lines are the nvn present-policy line and a `Break#1`
- 2026-12-04 15:20 resolved the abort chain to `nn::diag::detail` and the aborting function to
  `nn::time::ClaimPeriodicBenefitWithUserSystemClock` (dynsym of the decompressed `sdk`/`main`)
- 2026-12-04 15:24 built the phone's own headless host (`--exe --gfx null --release`) and
  reproduced the crash at 4.4 s with the player's exact module offsets
- 2026-12-04 15:26 confirmed with the import/GOT tables that `main` imports the function and the
  host does not hook it, and that `nn::time::Initialize` is the no-op hook
- 2026-12-04 15:28 corpus + upstream search done, memory layout checked, plan written
- 2026-12-04 15:31 the player pre-approved the fix (asleep); config
  `0100277011F1A000--20261204-153150` started, `edge`'s overlay copied in as its base, the game's
  profile tables copied into `profile/`, `hle_time.c` copied into the overlay and the hook added
- 2026-12-04 15:33 `record` accepted the config (60 files); the headless host built from the tree
  plus that file (`compiled 190 sources, 0 failed`)
- 2026-12-04 15:35 baseline boot reproduced (exit 42, `Break#1 … sdk+0xfca90`); the fixed boot ran
  90 s past the claim point to frame 5100 with the new hook line and no `Break#` / `CRASH` / `bt:`
  (exit 124 = the timeout killed it, as intended)
- 2026-12-04 15:36 `rebuild-runtime --config 0100277011F1A000--20261204-153150` finished (202
  sources, exit 0): the pack's runtime is now `runtimes/0100277011f1a000/libdmhost.so` with the
  hook in it, `built_from` = this config
- 2026-12-04 15:39 booted the config's own stack headless (staged engine + overlay + profile),
  45 s to frame 2400, hook at 4.414 s, no abort - the runtime the player will launch is the one
  that was verified
- 2026-12-04 15:41 case settled: status fixed, config recorded, lock released; stage 2 waits for
  the player's one launch from the game page

## Case index row
```json
{"number": "case-0100277011F1A000-time-claim", "title": "fix(host): hook nn::time::ClaimPeriodicBenefitWithUserSystemClock so an SDK time-service abort stops killing the boot", "symptom": "crash", "game": "Super Mario Bros. 35", "ids": "0100277011F1A000", "files": ["overlay/nxnative/dm/host/hle_time.c"], "summary": "The boot aborted 4.4 s in with svcBreak at sdk+0xfca90 because main imports nn::time::ClaimPeriodicBenefitWithUserSystemClock and nn::time::Initialize is a no-op on the host, so the SDK's time-service object is null; a HLE_FORCE hook on that symbol answering RES_FAIL (writing nothing) lets the boot run on."}
```
