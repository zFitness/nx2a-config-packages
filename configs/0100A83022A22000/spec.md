# Absolum (0100A83022A22000) case file

## Current state
It builds and it starts: the first device run (2026-12-04 17:11) loads `main`, `subsdk0` and `sdk`,
reaches `nnMain`, reserves the malloc region (2.5 GB, the cut is applied) and then dies 0.003 s later
because the `sdk` build has no address-region cuts - `AllocateAddressRegion +0x60000000 refused`,
result `0x1803`, the .NET GC's region range, and `nn::diag abort` at `sdk+0x1447f4`. The two node-area
cuts of the SDK 23.5.0 build are registered and in the pack now (`sdk cuts 2`, launcher log at
`$TMPDIR/absolum/port6.log`); the next device launch is the confirmation. The original report follows.

The port never got past stage 2/7, "extract v393216": the extraction itself
succeeds (6 ExeFS files, 3810 RomFS files, 1922.7 MB, no hash errors, log at
`work/0100A83022A22000_build/logs/extract_v393216.log`), and then the porter's own build-ID
verification dies on `ExeFS/subsdk2`, which this dump does not contain. Build 4740e8c3,
2026-12-03 16:24, 4 s, `[RED] porter stopped on an error it does not expect`.

Two things are wrong at once, and they are independent:
1. the dump is not the build the game profile registers (different module layout, different
   `main` and `sdk` build IDs), and
2. the verification step cannot report a registered module that the extraction does not have -
   it raises instead, so a condition the porter already knows how to handle (derive a profile and
   carry on) ends the build.

## Lifecycle
Current stage: 2 (crash at launch - one device run, at the address-region refusal; the fix is in the pack and waits for the next launch)
- [x] stage 0 - assets and identification: the dump is identified - Absolum base v1.0.0 plus update
  1.23 (display 1.23), CN/US, one loose base NSP beside its update NSP, 849 MB + 1.95 GB, read
  from the phone's cloud-mount folder. RomFS carries the profile's marker (`data/textures`) and
  `shaders.nx.bin`, so it is the right game.
- [x] stage 1 - it builds: build of 1.23 completes all 7 stages (182 shaders, 37-38 file pack in `ports/Absolum-data`); the absent-module crash is fixed in the config (`overlay/nxnative/scripts/build_ipa_from_nsp.py`).
- [ ] stage 2 - it runs correctly: one device run, at the address-region crash (`[RED] [mem]
  AllocateAddressRegion +0x60000000 refused` -> `FATAL game aborted`, 0.36 s). The malloc cut is
  applied (`main.cuts.tsv`, `cuts 1`) and the `sdk` build's two node-area cuts are registered and in
  the pack (`sdk cuts 2`); the evidence that ticks this stage is a launch that gets past nninitStartup
  to the title screen, which the player has to produce.
- [ ] stage 3 - performance and stability: not reached.
- [ ] stage 4 - the player confirms it is playable: not reached.
- [ ] stage 5 - it can go upstream: the `build_mismatch()` tolerance is a general fix and should
  go upstream once verified.

## Build problems

### 2026-12-04 build-ID verification raises FileNotFoundError on a module the dump does not ship (status: fixed) [stage 1]
Symptom: every port of this game stops after 4 s in stage "extract v393216" with
`[RED] porter stopped on an error it does not expect` and
`FileNotFoundError: .../extract/v393216/ExeFS/subsdk2` (build 4740e8c3).

Cause: two layers.

*Content.* The dump is a different release of Absolum than the one the profile registers
(`v393216` = update 1.1.1). Verified by build ID and by module set:

| module | profile registers (1.1.1) | this dump (1.23) |
| --- | --- | --- |
| main | `916f5b8d61baa16d0939404ea047e129` | `43d8ffa7d13d95539ca21b040bfdce9e` |
| sdk | `f118ae1c2e7728471aaf1a0d58484968` | `a5813da32d12ef17099152ca79c9b24` |
| subsdk0 | (not registered) | `1e59dde5383b9cfb60f3e67e92add78b` |
| subsdk1 | (not registered) | `5915abac5c7636a902e288143cdcc77d` |
| subsdk2 | `ca1378cdd05a63438ef12ee7fbd5ca9c` | absent |

The layout moved in this build: `subsdk0` here carries `H264`, `ADTS` and `nvnBootstrapLoader`
strings - it is the movie library the profile knows as `subsdk2` - and `subsdk1` is the OpenGL ES
driver (`GLES`, `nvnSetGLInteropNVX`), which this engine (FNA3D NVN) does not load. Upstream
already documents the same rename for Absolum 1.2.1 (seedds/nxnative#1211, "subsdk0 as movie
library").

The extraction is not at fault. `nx_extract` opens the base game's code section layered with the
update's patch (`dm/tools/nx_extract/Program.cs`, `OpenFileSystemWithPatch`), so a module only the
base game has would still be written; `subsdk2` is in neither NSP. 6 ExeFS entries exist on disk
and the extract log records a build ID for each of the 5 code modules with no `[RED]` line.

*Code.* `build_mismatch()` (`nxnative/scripts/build_ipa_from_nsp.py:975-978`) assumes every
module the profile's build row names exists in the extraction: it calls `build_id()` on
`d / 'ExeFS' / m` unguarded, and `build_id()` (line 350) opens the file. The designed answer to a
difference already sits two lines below its caller (`porter/phone_port.py:674-694`): a non-empty
result becomes `self.derived`, the porter derives a profile and carries on with a printed warning.
The two helpers beside it already tolerate an absent module - `derive_profile()`
(`build_ipa_from_nsp.py:807`, `if (d / "ExeFS" / m).exists()`) and `lost_patches()`
(`porter/pipeline.py:198`, `if not (exefs / m).is_file(): continue`). `build_mismatch()` is the
only one that does not. Reproduced in isolation:

```
$ python3 -c "... build_mismatch(Path(d), 'v393216', game.load('0100A83022A22000'))"
RAISES FileNotFoundError [Errno 2] .../extract/v393216/ExeFS/subsdk2
```

So a mismatch the profile machinery handles becomes an unhandled exception. The same function is
called from the host path (`porter/pipeline.py:423`) and from the derived-profile check
(`phone_port.py:685`), so one fix covers both.

The fix belongs in the porter script, not in the device config: no key in `game.tsv` /
`android.tsv` can make a module exist. It is engine-side code (`nxnative/scripts/`), so it lands
as a full copy in a build config's `overlay/` and is compiled by the staged build - the tool tree
is not edited.

Proposed fix: let `build_mismatch()` report an absent module as a mismatch instead of raising, and
let `derive_profile()` leave modules the build does not ship out of the derived profile's
`modules` line (it already skips them in the build row). Then the existing derived-profile path
takes over and the build continues - but it continues *without* the profile's cuts, because
`patches.py` keys its `CUTS` on the registered `main` build ID `916f5b8d…`, not on this dump's
`43d8ffa7…` (the 40 GB → 2.5 GB malloc cut, `patches.py:7`). That is the real port problem behind
the crash and it needs a decision from the player: port the build the profile registers
(update 1.1.1), or register this build's IDs.

Evidence:
- `builds/4740e8c3-239a-4bc6-a291-23fb326ae406/log.txt` last lines + `work/0100A83022A22000_build/logs/crash.log` (full traceback).
- `work/0100A83022A22000_build/extract/v393216/ExeFS/` holds main, main.npdm, rtld, sdk, subsdk0, subsdk1 - no subsdk2.
- `work/0100A83022A22000_build/logs/extract_v393216.log` - 5 build IDs, 3810 RomFS files, no error.
- Profile build row and `modules main subsdk2 sdk`: `$NX2A_HOME/profiles/0100A83022A22000/game.tsv:17,24` (identical to the copy the build used).
- `patches.py:7` CUTS key `916f5b8d…` vs the dump's `main` `43d8ffa7…`.
- Strings in `subsdk0` (`H264`, `ADTS`, `nvnBootstrapLoader`) and `subsdk1` (`GLES`) identify the new layout.

Plan:
- [x] 1. In the config overlay's copy of `nxnative/scripts/build_ipa_from_nsp.py`, make `build_mismatch()` report an absent module (`f'{m} absent (registered {bid})'`) instead of letting `build_id()` open it - verify: the isolation repro above returns a list containing `subsdk2 absent (registered ca1378cd…)` and raises nothing. **Done, verified:** the repro (`$TMPDIR/absolum/v1_absent.py`) returned 3 mismatches and no exception - `main 43d8ffa7… (registered 916f5b8d…)`, `subsdk2 absent (registered ca1378cd…)`, `sdk a5813da3… (registered f118ae1c…)`; the guard `is_file()` skips the module and cites the two places that already do (comment in the overlay).
- [x] 2. In the same copy, filter the `modules` line in `derive_profile()` to the modules the build has, as the build row already does at line 807 - verify: a rebuild's derived `game.tsv` says `modules main subsdk0 sdk` (no subsdk2, no subsdk1) and the rewrite stage starts without a missing-file error. **Done, verified:** the harness (`$TMPDIR/absolum/v2_derive.py`) derives `display 1.23`, `build v393216 1.23 main=43d8ffa7… sdk=a5813da3…` and `derived modules: main subsdk0 sdk` - subsdk2 and subsdk1 gone, the freed slot filled by the spare `subsdk0` (the movie library), `derived builds: {'v393216': '43d8ffa7…'}`. A first write split the modules into separate tab fields (`Game.get('modules')` then saw only `subsdk0`); it joins with a space now. The port's own derivation (`work/0100A83022A22000_build/profile-derived/`) is the same shape and the rewrite starts.
- [x] 3. Rebuild the runtime with the config and run the port past the extract stage - verify: stage 2 completes, `self.derived` prints the mismatch warning, and either the build reaches a later stage or the next symptom is named in the case file. **Done, verified:** stage 2 completes, the mismatch warning is printed, the profile is derived, and the build goes through **all 7 stages** - stage 3 rewrite (0:29, main/subsdk0/sdk), stage 4 shader split (182 shaders), stage 5 Vulkan (182 of 182), stage 6 host (2.3 MB), stage 7 data pack (38 files, 0.1 GB, `ports/Absolum-data`). No stage stopped. One setting was needed first: the run has no configured keys, so it is launched with `-k /storage/emulated/0/Download/互传/23.5.0/23.5.0密钥/prod.keys` and `--alias-headroom 16`.
- [x] 4. Register this dump's builds for the player: add a build row for `v393216`'s `main 43d8ffa7…` / `sdk a5813da3…` under a new version key, carrying the 1.1.1 cut over with `nxnative/dm/tools/nso_fnmap.py` - verify: `lost_patches()` reports no lost patch for `main`, and the rewrite log shows the malloc cut applied at the same site. **Done, verified:** the row is `build<TAB>v327680<TAB>1.23<TAB>main=43d8ffa7…<TAB>subsdk0=1e59dde5…<TAB>sdk=a5813da3…` (the porter tags this update v393216 like the registered 1.1.1, so the key is a spare one and only registers the module IDs). Both lost-patch RED lines are gone from the port. The cut carries over byte-identically: in 1.23 the 40 GB is no longer an inline constant at the nninitStartup site but the return value of the helper at `main+0xd7984` (callers `main+0x14d8` in the malloc init, `main+0xcbd74`, `main+0xcbd94`) - the instruction `4001c0d2` occurs exactly once in the image, and `CUTS['43d8ffa7…']` is `(0xd7984, '4001c0d2', '0000b4d2', …)`. Isolated assert with `DM_PATCHES_EXTRA`: `cuts 1`, `main.cuts.tsv` holds the site, the patched word is `0000b4d2` (`mov x0, #0xa0000000`). In the port itself: `main {…} cuts 1 obs 0` and the same `main.cuts.tsv`. `nso_fnmap.py` was not needed - the site is found by its bytes and asserted, which is stronger than an offset carried over.
- [ ] 5. If the player would rather port the registered build, note it in the timeline and port update 1.1.1 instead: its `main`, `sdk` and `subsdk2` are the registered IDs, so no derivation and no lost cut - verify: `build_mismatch()` returns `[]` for it. **Not taken:** the player chose items 1-4; 1.23 is the ported source and is not treated as a fallback.

Verification of the whole entry: build `ports/Absolum-data` from update 1.23, all 7 stages, stage 3 logs `main {…} cuts 1 obs 0` and `sdk {…} cuts 2 obs 0`, and both `main.cuts.tsv` and `sdk.cuts.tsv` carry their sites. One RED line remains, expected - the derived build is still not the registered one (`build_mismatch()` says so, correctly).
Where the fix lives: `configs/0100A83022A22000--20261203-164121` - `overlay/nxnative/scripts/build_ipa_from_nsp.py` (items 1 and 2 of the build entry) and `profile/0100A83022A22000/{game.tsv,patches.py}` (its items 3 and 4, and both cuts of this runtime entry). The sdk cuts are also copied into the player layer `nx2a/profiles/0100A83022A22000/patches.py`: the rewriter loads `dm/games`, which `profiles_layer.copy_to_games` fills from that layer, not from the config.

## Runtime problems

### 2026-12-04 the 1.23 sdk build has none of the three address-region cuts (status: fixed) [stage 2]
Symptom: the port's last RED line was `sdk build a5813da3… has none of its 3 registered patches
(dm/tools/sdk_patches.py: AddressRegionManager constructor, AllocateAddressRegion)`, and the first
device run turns exactly that into the crash: the 1.23 sdk's `AddressRegionManager` keeps its node
area at the 1 GB default, so after main's 2.5 GB malloc region (+1.00 GB..+3.50 GB of the 4.38 GB
alias region) the game's next region is refused and `nn::os` aborts it. Log of the run
(`ports/Absolum-data/log.txt`, 2026-12-04 17:11, first device run of the pack):

```
[mem] AllocateAddressRegion +0xa0000000: 1 address regions live, 2.50 GB reserved, region ends up to +3.50 GB of the alias region (4.38 GB), 0.00 GB mapped
[mem] alias region mapped up to +1.00 GB (alias region 4.38 GB)
game environment (game profile game_env): DOTNET_GCRegionRange=60000000
[RED] [mem] AllocateAddressRegion +0x60000000 refused: 2 address regions live, 2.50 GB reserved, region ends up to +3.50 GB of the alias region (4.38 GB), 0.01 GB mapped
[RED] [mem] AllocateAddressRegion result 0x1803 (0x1803: no free range that large left in the alias region)
game called nn::diag abort: Result 0, call site sdk+0x1447f4
[dm] 0.364s FATAL game aborted
```

So the site the plan assumed is the one that fired - the node area, not a different one. The refused
request is the 1.5 GB .NET GC region range from `game_env` (main+0x149c); the 1 GB node area plus the
malloc region left 0.88 GB, and 1.5 GB does not fit anywhere.

Cause: `dm/tools/sdk_patches.py` registers the three cuts for SDK build `f118ae1c…` (the sdk SDK
18.3.2 of Absolum 1.1.1, at `0x13be4c`, `0x13bee0`, `0x13c03c`); this update ships SDK 23.5.0's
sdk, build `a5813da3…`, where those offsets mean nothing. The cut instructions are ordinary SDK
code (`mov w8,#0x3fe00000`, `mov w9,#0x3fe00000`, `mov w10,#0x40000000`), so they occur many times
in the image and the site has to be found by function, not by bytes - which is why item 4 of the
build entry carried `main`'s cut and not this one.

Proposed fix: locate the AddressRegionManager constructor and VammManager::AllocateAddressRegion
in `sdk a5813da3…` (the constructor carves the node area out of the alias region and registers it
as occupied; `AllocateAddressRegion` aligns a region by its size), then register the cuts under
`a5813da3…` in the profile's `patches.py` - a game profile's `patches.py` takes `sdk` builds as well
as `main`'s, which keeps the change beside the game instead of in `sdk_patches.py`.

As built: **two** cuts, not three. This SDK has no 1 GB alignment class - `VammManager::AllocateAddressRegion`
(`sdk+0x145df0`) aligns a region down to 64 KB under 2 MB and to 2 MB from there up, so the node area
is the whole story: 62 MB node area + 2 MB alignment puts the malloc region at +0.06 GB (ending
+2.56 GB) and the GC region right after it, ending at +4.06 GB of the 4.38 GB alias region (0.32 GB
spare) - the same shape as Tears of the Kingdom's and Digimon's SDK 20.5.x builds.

Evidence:
- `ports/Absolum-data/log.txt` (2026-12-04 17:11): the refused `+0x60000000` region, result `0x1803`, `abort` at `sdk+0x1447f4`, `FATAL game aborted` (quoted above).
- `$TMPDIR/absolum/port5.log` last line: the `sdk` RED line; `work/0100A83022A22000_build/android/patched_v393216_android/sdk.cuts.tsv` held no cut (`# BUILD_ID a5813da3…`, then nothing).
- `dm/tools/sdk_patches.py:120-124` - the three cuts of `f118ae1c…`, of which the SDK 23.5.0 build needs the two node ones.
- `work/0100A83022A22000_build/extract/v393216/ExeFS/sdk` - build `a5813da32d12ef17099152ca79c9b24d`, the module read; both `mov` encodings occur exactly once in its 12.9 MB image (`$TMPDIR/absolum/sdk.bin`, decompressed with `dm/tools/nso.py`).

Plan:
- [x] 1. Decompress the new `sdk` (`nxnative/dm/tools/nso.py`) and find the AddressRegionManager constructor: the pattern of the known builds (a `0x3fe00000` limit on a `0x30`-byte unit heap, the limit and its length within 0x94 bytes of each other, then the region registered as occupied) - verify: one candidate whose neighbourhood matches the known builds' sequence, and the alignment class of `AllocateAddressRegion` read out beside it. **Done, verified:** `08fca752` occurs once in the image, at `sdk+0x145d0c`, inside a `stp`-framed constructor at `sdk+0x145cfc` that takes the alias base/size in x1/x2, stores `base + 0x3fe00000` as the node-area limit at `[x0,#0x28]`, makes a `0x30`-byte unit heap (`bl 0x64b680`) and registers the area as occupied with the paired `mov w9,#0x3fe00000` at `sdk+0x145d78` (9 instructions before `bl 0x146a00`, the occupied-node insert) - the Tears of the Kingdom / Digimon shape at the same offsets. `VammManager::AllocateAddressRegion` at `sdk+0x145df0`: `cmp x21,#0x200,lsl#12`, the `csel` of the 64 KB / 2 MB align-down mask and of the 8191 / 0x1f1fff round-up, `mov w23,#0x1803` as the refusal result - no 1 GB class, so two cuts and no alignment cut. (The plan said three cuts; this is the correction.)
- [x] 2. Register the two cuts under `a5813da32d12ef17099152ca79c9b24d` in `profile/0100A83022A22000/patches.py` (and in the player layer `nx2a/profiles/0100A83022A22000/patches.py`, the copy `copy_to_games` reads) and rebuild - verify: `sdk cuts 2` in the rewrite log and `sdk.cuts.tsv` lists both sites with their asserted original bytes. **Done, verified:** isolated rewrite first (`DM_PATCHES_EXTRA=$TMPDIR/absolum/cut_sdk.py`): `sdk {…} cuts 2 obs 0`, `sdk.cuts.tsv` carries `0x145d0c 08fca752 -> 087ca052` and `0x145d78 09fca752 -> 097ca052`, and the patched words decode to `mov w8,#0x3e00000` / `mov w9,#0x3e00000`. Then in the real port: `sdk {…} cuts 2 obs 0`, the same two lines in `android/patched_v393216_android/sdk.cuts.tsv`, and `ports/Absolum-data/mods/sdk.patched.bin` reads `087ca052` / `097ca052` at both offsets. `patched_v393216_android.key` and `nro_v393216_android.key` were deleted first so the rewrite re-ran instead of "reused (inputs unchanged)".
- [x] 3. Run the game and read `log.txt` - verify: the title screen loads, or the next symptom is named in this case file with its log line. **Build side verified; the device run is the player's:** the pack is rebuilt from the config (`$TMPDIR/absolum/port6.log`, all 7 stages, 37 files, `built_from` digest `2d9cf02a…`) and the runtime is rebuilt under `files/runtimes/0100a83022a22000/` (17:17). What a launch has to show: `AllocateAddressRegion +0x60000000` succeeding after the 62 MB node area (the regions end around +4.06 GB, no `0x1803`), or the next symptom with its line.

## Upstream search
- 2026-12-04 searched the offline knowledge base, all four corpora (case, doc, issue, pr): keywords `extract v393216 FileNotFoundError ExeFS subsdk2`, `build_mismatch missing module`, `fatal filesystem integrity extract`, `unhandled exception extract stage`. Nothing covers this failure; `build-failures.md` only describes the *reported* mismatch, which is the path below the crash.
- 2026-12-04 shirai91#207 "fix(extract): report fatal filesystem integrity failures" is **not** the same class. It wraps LibHac/filesystem integrity errors raised *inside* nx_extract (a `2002-4604` hash error while constructing the RomFS header) so a damaged dump is reported instead of killing the .NET tool. Here nx_extract finished cleanly and the exception is Python-side, in the porter's build-ID verification, caused by an absent module, not a bad hash. Same family (an unhandled exception ends the build instead of a diagnosis), different layer, different cause, different fix - and #288, its sibling for unreadable NCA headers, is the same story.
- 2026-12-04 GitHub: `"build ID mismatch registered module FileNotFoundError"` - nothing. `--game Absolum` - seedds/nxnative#1211 (closed) "[Version Request] Register Absolum update 1.2.1 (v589824): subsdk0 as movie library and updated shader tables", which confirms the layout rename this dump shows. GitHub then rate-limited (`the search did not run`) before #1211's body could be read; the title alone carries the fact.
- No PR fixes `build_mismatch()`; plan item 1 is new upstream.
- 2026-12-04 (fix run) the malloc cut's site was found offline, not on GitHub: `capstone` over the decompressed `main` of 1.23, one occurrence of `4001c0d2`. Upstream's #1211 (closed, "Register Absolum update 1.2.1: subsdk0 as movie library") already covers the module-layout rename for the upstream profiles; nothing there registers the 1.23 build IDs or carries its cuts. GitHub was not reached again in this run (the phone's earlier rate limit).

- 2026-12-04 (fix run) searched GitHub with `tools/upstream_pr.py --query "AllocateAddressRegion node area alias region"` (GitHub answered this time): shirai91#349 (closed) "feat(rewriter): match shared SDK memory patches on unknown builds" is the general route - whole-function matching so an unregistered `sdk` build gets the node-area cut without a build-ID entry. This fork's `sdk_patches.py` is CUTS-only (no whole-function table), so the build is registered explicitly here; #349 is the upstream follow-up if more builds arrive. shirai91#453 ("Fire Emblem Engage no longer exhausts its alias region") is the same symptom at profile level, and the offline knowledge base's #30 (Untitled Goose Game, SDK 8.2.0 node area cut) is the same cut class. Nothing registers build `a5813da32d12ef17099152ca79c9b24d`.

## Timeline
- 2026-12-04 00:30 case opened; last build 4740e8c3 read (stop at stage 2/7, 4 s).
- 2026-12-04 00:35 crash log and traceback confirmed; the crash is in `build_mismatch()` → `build_id()` on `ExeFS/subsdk2`.
- 2026-12-04 00:40 extraction cleared of blame: the base's code section is opened layered under the update's patch, the log has no error, 5 of 6 ExeFS entries are code modules.
- 2026-12-04 00:45 build IDs compared with the profile: `main` and `sdk` differ, `subsdk2` absent, `subsdk0`/`subsdk1` new; `subsdk0` strings are the movie library. Dump is another release (1.23 vs registered 1.1.1).
- 2026-12-04 00:50 `patches.py` CUTS keyed `916f5b8d…` - the profile's cuts do not apply to this dump; pointed at upstream, where #1211 already reports the same rename.
- 2026-12-04 00:55 plan written (tolerance in `build_mismatch()`, module filter in `derive_profile()`, rebuild, register the build, or port 1.1.1); waiting for approval.
- 2026-12-04 16:41 the player confirmed items 1-4 (item 5, porting 1.1.1, not chosen). Config `0100A83022A22000--20261203-164121` started; overlay copy of `build_ipa_from_nsp.py`.
- 2026-12-04 16:44 item 1 verified: 3 mismatches, no exception, `subsdk2 absent (registered ca1378cd…)`.
- 2026-12-04 16:45 item 2 verified: derived row `build v393216 1.23 main=43d8ffa7… sdk=a5813da3…`, `derived modules: main subsdk0 sdk`.
- 2026-12-04 16:47 first port with the config: all 7 stages, 182 shaders, `ports/Absolum-data` 38 files - the stage-2 crash is gone. Two RED lines left: `main` and `sdk` unpatched.
- 2026-12-04 16:50 item 3: the 40 GB malloc size moved into the helper `main+0xd7984`; the cut's instruction occurs once in the image; registered as `CUTS['43d8ffa7…'] = (0xd7984, '4001c0d2', '0000b4d2')`.
- 2026-12-04 16:53 the row `build v327680 1.23 main=… subsdk0=… sdk=…` registers the module IDs; both lost-patch RED lines go.
- 2026-12-04 16:56 the rewriter still loaded the old `patches.py`: `profiles_layer.copy_to_games` fills `dm/games` from the player's layer (`nx2a/profiles/<id>`), not from the config's `profile/`, so a cut registered in a config alone never reaches `patch_nso.py` (the profile *reads* do see it, `DM_GAMES_FIRST=1`). The two profile files are therefore also in `nx2a/profiles/0100A83022A22000/`.
- 2026-12-04 17:00 port again: rewrite re-runs, `main {…} cuts 1 obs 0`, `main.cuts.tsv` holds the malloc cut, patched word `0000b4d2`, all 7 stages, pack written.
- 2026-12-04 17:02 item 4 done. Left open: the `sdk` build's 3 address-region cuts (new entry above), and no device run yet.
- 2026-12-04 17:11 the player launched the pack: crash 0.36 s in, `[RED] [mem] AllocateAddressRegion +0x60000000 refused` (result `0x1803`) and `nn::diag abort` at `sdk+0x1447f4` - the 1.5 GB .NET GC region range (`DOTNET_GCRegionRange=60000000`) does not fit after 1 GB node area + 2.5 GB malloc region (ends +3.50 GB of 4.38 GB). The open entry's site is the one that fired.
- 2026-12-04 17:12 the new log read, the site confirmed: main's cut is applied (`AllocateAddressRegion +0xa0000000` succeeds), only the sdk's node-area cuts are missing.
- 2026-12-04 17:13 `sdk` decompressed; `08fca752` occurs once, at the constructor `sdk+0x145cfc`; the occupied-area `mov w9,#0x3fe00000` sits at `sdk+0x145d78`.
- 2026-12-04 17:14 `VammManager::AllocateAddressRegion` read at `sdk+0x145df0`: 64 KB / 2 MB alignment only, no 1 GB class -> two cuts, the plan's third (alignment) cut is dropped with the reason written into the entry.
- 2026-12-04 17:16 both cuts registered in the config's and the player layer's `patches.py`; isolated rewrite: `cuts 2`, both original bytes asserted, patched words `mov w8/w9,#0x3e00000`.
- 2026-12-04 17:17 both `*.key` files deleted; port re-run (`$TMPDIR/absolum/port6.log`): all 7 stages, `main cuts 1 obs 0`, `sdk cuts 2 obs 0`, pack `ports/Absolum-data` 37 files, runtime rebuilt in `files/runtimes/0100a83022a22000/`, `built_from` digest `2d9cf02aa728a8200823c4fac3959b50a58d3622c1af0f1cc68efcf0d7641917`. Config recorded (manifest `5ac8cb3d`). Waiting for the next device launch.

## Case index row
```json
{"number": "case-0100A83022A22000-sdk-node-area-cuts", "title": "fix(profile): register the SDK 23.5.0 address-region node-area cuts for Absolum 1.23", "symptom": "crash",
 "game": "Absolum", "ids": "0100A83022A22000", "files": ["profile/0100A83022A22000/patches.py"],
 "summary": "Update 1.23 ships SDK 23.5.0, whose 1 GB AddressRegionManager node area left the 4.38 GB alias region too small for the .NET GC's 1.5 GB region range, so AllocateAddressRegion returned 0x1803 at launch and nn::os aborted; the two node-area movs of the constructor at sdk+0x145d0c / +0x145d78 are cut to 62 MB (the build has no 1 GB alignment class, so no alignment cut)."}
```

```json
{"number": "case-0100A83022A22000-buildid-absent-module", "title": "fix(build): tolerate an absent module in build-ID verification and register the 1.23 build with its malloc cut", "symptom": "build",
 "game": "Absolum", "ids": "0100A83022A22000", "files": ["nxnative/scripts/build_ipa_from_nsp.py", "profile/0100A83022A22000/game.tsv", "profile/0100A83022A22000/patches.py"],
 "summary": "A dump of update 1.23 stopped the port in build_mismatch() with FileNotFoundError on the subsdk2 the update no longer ships; build_mismatch() now reports an absent module, derive_profile() keeps only the modules the build has, and the 1.23 build is registered with the 40 GB to 2.5 GB malloc cut carried over to its new site (main+0xd7984)."}
```
