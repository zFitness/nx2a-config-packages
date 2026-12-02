# OCTOPATH TRAVELER II / 歧路旅人II (0100A3501946E000) case file

## Current state
The build succeeds (the inline-shader fix below) and the launch crash's configuration is now in the tree and the
profile: the 2 GB engine region (`game_args`), the build-keyed allocator cut + gate (`patches.py` + `ue_malloc.tsv`),
the SDK 12.3.2 node-area cut (`sdk_patches.py`) and the rewriter's `obs_calls` fix (`patch_nso.py`). Nothing was run
against the real game files (they are not in the case worker's sandbox): the player has to re-run the port, and it
is the rewrite + launch on the phone that will show whether the 62 GB refusal is gone. Only the current runtime
crash is addressed; the next expected stop is the follow-up list in the runtime entry (long-play allocator clauses).

## Build problems

### 2026-11-23 UE shader decode gate rejects a version-11 pak whose shaders are inline, not in a shader code archive (status: fixed)

Symptom:
- All four real builds fail at the same stage, "UE shader decode", with the same first
  and only error:
  `[RED] the RomFS has Unreal paks, but none under .../extract/v131072/RomFS holds a
  shader code archive: where the shaders are has to be found first`, then `退出 1`.
- Build history (`builds.py` / builds/index.json):
  - f4e78143, base .nsp, FAILED at "UE shader decode", 311 s, stage "UE shader decode".
  - 03ff66e6, base .nsp, FAILED at the same stage, 316 s.
  - 52313c8d, .nsp re-run reusing the merged extraction, FAILED at the same stage, 1 s
    (the pak index scan is cheap; nothing about the data differs).
  - 38060ed3, .nsz of the same title/update, FAILED at the same stage, 329 s.
  - 647613bf, cancelled by the player during the rewrite stage — unrelated, no error.
- Determinism: 4/4 real runs, identical message, identical stage. The 1-second reuse
  run proves the failure is in the static RomFS/pak analysis, not in a device round or
  in flaky compression. `.nsp` and `.nsz` behave identically: once decompressed the
  RomFS is the same.

Cause:
- The game is Unreal Engine 4.27 (`++UE4+Release-4.27`), update 1.1.1 (v131072). Its
  whole RomFS content is one pak,
  `RomFS/Majesty/Content/Paks/Majesty-Switch.pak`: pak version 11 (0xcc footer),
  ~3.34 GB, 376,601 directory entries, unencrypted index, Zlib pak blocks. There are
  no `.utoc`/`.ucas` IoStore containers, no `.ushaderbytecode` files, and no nested
  paks (verified from the pak footer/index only, without reading game contents).
- This project was cooked with shared material shader code disabled. Its 13,980
  shaders (1,910 vertex, 11,346 pixel, 694 compute, 30 geometry) are stored as LZ4
  records **inline inside the cooked `.uexp` packages** plus
  `Engine/GlobalShaderCache-SF_GLSL_SWITCH.bin` inside that one pak; the pak index has
  only four shader-named entries and no standalone shader code archive.
- The Android fork's Unreal pipeline only knows two shader layouts:
  1. version-11 paks / IoStore whose shaders sit in separate shader code archives,
     decoded on-device with the game's own Oodle (`pipeline.py device_ue`,
     `uepak.job`), and
  2. legacy version <= 8 paks, treated as whole files on the legacy path.
  `shader_split.py` explicitly skips modern (version >= 9) paks for the inline path
  ("version 11 and IoStore hold the shaders in their decoded shader code archives").
  For this game `uepak.job` therefore returns an empty archive list
  (`tmp/ue/job_v131072/job.json`: `"archives": []`, `"records": []`, empty
  `archives/` dir), and the guard at `porter/pipeline.py:1085` (the twin guard is at
  `nxnative/scripts/build_ipa_from_nsp.py:1207`) raises the exact RED line in the log.
- The profile already shipped in this fork (`profiles/0100A3501946E000/`, game.tsv
  marked "everything in one pak with the shaders inline in the cooked packages",
  13,983-line shader_map.tsv keyed to `Majesty-Switch.pak#...uexp#UE...`) describes
  the inline layout, and its README "Found on this game" lists the generic reader
  changes this layout needs — but the tool changes themselves are absent from the
  fork: no `shader_archive_sources`/`shader_layout`/`inline_shaders` symbols exist in
  its `uepak.py`/`shader_split.py`, and `profile_guess.py` still documents that
  version-11 paks keep shaders in Oodle archives. So the profile landed without the
  build-time reader it requires.

Proposed fix (plan only — needs the player's confirmation before any code change):
- Port the generic "Unreal paks with inline shaders read in version 11" support from
  upstream shirai91/nx2android PR #484 (head 8023dc4) into this fork, adapted to its
  current tree:
  1. `nxnative/dm/gfx/tools/uepak.py`: add `shader_layout()` /
     `shader_archive_sources()` (pak-index classification, no whole-pak read for
     version 11), `inline_shaders()`, the `Pak.read` Zlib/LZ4 block reader in pure
     Python, `shader_map_entries()` with the package-summary vs. Oodle-table proof,
     and the job/finish plumbing for an inline job (no game decoder needed: Zlib and
     LZ4 decode in Python; `lz4` is already installed here).
  2. `nxnative/dm/gfx/tools/shader_split.py`: add `ue_inline_shaders()` and
     `ue_packages()`; route a version-11 pak classified as inline through the
     existing `ue_legacy_jobs`/legacy split path instead of skipping it, keeping the
     version-8 patch/deletion handling and the Octopath Traveler 0 Oodle-archive path
     intact.
  3. `nxnative/dm/games/profile_guess.py` and the graphics gate in
     `porter/pipeline.py` (and the duplicated gate in
     `nxnative/scripts/build_ipa_from_nsp.py`): let an inline-only version-11 pak pass
     without a shader code archive and without the on-device Oodle round; the split
     then reads the cooked packages directly. This is the change that removes the
     failing RED guard rather than bypassing it.
  4. Carry over the false-positive guard from seedds/nxnative PR #1333 (an export
     entry of a package summary must not be read as an Oodle shader table; six such
     packages otherwise stop the split at 11,832 of 13,980 shaders). PR #484's
     `shader_map_entries` proof covers the same case.
  5. Bring the upstream unit test `tests/test_ue_inline_shaders.py` (synthetic
     version-11 pak, inline LZ4 records) so the path can be validated without game
     files, then run a real port to confirm all 13,980 shaders translate.
- Scope note: this is generic engine-tool work, not a profile tweak. The fork already
  contains the later runtime fixes PR #484 needed (the Unreal allocator in
  `dm/host/hle_uemalloc.c` already forces >=16-byte alignment, which is the PhysX
  SIGSEGV fix from that PR's testing), so after the build path is fixed the game
  should reach the runtime behaviour the profile was validated for.

Evidence:
- The four failed build logs all end on the pipeline.py:1085 guard; the extracted
  RomFS and the empty `tmp/ue/job_v131072/` job survive under the work folder and
  confirm `archives: []`, `records: []`.
- Pak footer/index read-only inspection: version 11, 376,601 entries, Zlib,
  unencrypted index; shader-named entries are only
  `Engine/GlobalShaderCache-SF_GLSL_SWITCH.bin` and three non-archive shader files;
  no `.ushaderbytecode`, `.utoc`, `.ucas`, or nested `.pak` anywhere in the index.
- Fork tool inspection: `shader_split.py` skips version >= 9 paks on the inline
  path; `uepak.py` has no inline/`shader_layout` API; `grep` finds no
  `shader_archive_sources`/`shader_layout` in nxnative or porter.
- Local profile README explicitly documents the layout and the generic reader changes
  required ("Unreal paks with inline shaders read in version 11, and Zlib / LZ4 pak
  blocks decoded in Python"; "a package's export list read as an Oodle shader table").
- Diffs against the PR #484 head versions of `uepak.py` and `shader_split.py` show
  precisely these functions added there and missing here; the NSP build script diff
  shows the gate/note changes accompanying them.

Player headline: 歧路旅人II 的移植在第 3 步"UE 着色器解码"必然失败，无法生成 APK。
Player cause: 这游戏的 UE 4.27 把 13,980 个着色器以 LZ4 形式内嵌在唯一的版本 11 pak 的 cooked 包内，没有独立的着色器归档；当前移植工具只认识"独立归档 + 设备端 Oodle 解码"和旧版 pak 两种布局，找不到归档就主动报错退出。.nsp 和 .nsz 的结果完全一样，与压缩格式无关。
Player fix: 上游 PR #484 已实现并经真机验证的通用修复（让版本 11 pak 支持读取内嵌 LZ4 着色器，纯 Python 解 Zlib/LZ4，无需设备端解码，另含包摘要误判保护）需要移植到本仓库的 uepak.py / shader_split.py / profile_guess.py / pipeline.py；这是引擎工具改动，需你确认后才动代码，完成后重跑移植并核对 13,980 个着色器全部转换。

Fix applied and verified (2026-11-23):
- `nxnative/dm/gfx/tools/uepak.py`: `Pak.__init__` split into `__init__` + `_read_index()` (file handle closed on index-read failure); `shader_layout()` (LEGACY → inline, `.ushaderbytecode` → archive, `.uexp`/`globalshadercache-*.bin` → inline, else None); `shader_archive_sources(romfs)` (IoStore TOCs + archive/unreadable paks, passed through for the extraction job); `Pak.read` Zlib/**LZ4** block decoding; `lslg()` rejects control sections shorter than 0x708 before reading the code length.
- `nxnative/dm/gfx/tools/shader_split.py`: `ue_legacy_jobs(..., archive_paks=())` now takes every non-archive pak (including version 11) through the inline route and returns `taken` (the paks it actually scanned); version-11 inline entries use `pk.entry()`; `ue_inline_shaders()` gained the UE 4.27 `FShaderMapResourceCode` LZ4 record scanner (`_ue_lz4_starts`, `MAX_UE_SHADER_SIZE`, frequency check); main() collects `archive_paks` from `uepak.shader_archive_sources()` per version and per add-on so a sibling cooked package or global cache is not misread as inline when the shader-code sharing setting differs. **Fork-local adaptation (not in upstream PR #484):** this tree's `ue_modern_pack()` skip in `scan_file()` previously skipped every version-11 pak; it now skips only IoStore and non-inline version-11 paks (`shader_layout() != 'inline'`), so the inline pak reaches the `UE_LEGACY` scan branch. Upstream head has no `ue_modern_pack`; that guard is a local optimization that would otherwise still drop the inline v11 pak.
- `nxnative/dm/games/profile_guess.py`: `ue_decode` description now covers extraction from paks/IoStore and the game's own decoder only when needed; `build_sources()` counts `shader_archive_sources()` minus IoStore TOCs for `ue_decode`, so an inline-only pak no longer forces the on-device Oodle round. This also means `porter/pipeline.py`'s `device_ue()` guard (line ~1085) is now unreachable for this game (`ue_why` stays empty), so `porter/pipeline.py` **needs no change** — it was only in the plan speculatively.
- `nxnative/scripts/build_ipa_from_nsp.py`: the UE note text now says the build reads pak directory indexes to find archives or inline shaders.
- `tests/test_ue_inline_shaders.py`: the upstream synthetic test, plus a self-contained synthetic `game.tsv` so `shader_split` can be imported here (this fork keeps no `dm/games/0100000000010000/` profile).
- Verification: `python3 -m py_compile` clean on all five files; `python3 tests/test_ue_inline_shaders.py -v` → **16/16 OK**, including the full `shader_split.main()` subprocess tests that exercise the inline route and the archive-vs-inline routing.
- Not yet re-run in this sandbox: the actual port against `Majesty-Switch.pak` (3.34 GB, 376,601 entries, unencrypted Zlib index) to count the 13,980 translated shaders, because the game files and the player's NDK are not mounted here. That is the player's next action (start the port again from the app).

## Runtime problems

### 2026-11-23 Launch crash in nninitStartup: Unreal's 62 GB engine address region refused (status: fixed)

Symptom:
- The rebuilt APK loads and rewrites main / subsdk0 / sdk (relocation and fixups complete)
  but crashes at 1.325 s during Unreal's nninitStartup, before any title screen. Both run
  logs end the same way (deterministic, not a race):
  - `[dm] 1.325s [RED] [mem] AllocateAddressRegion +0xf80000000 refused: 0 address regions live, 0.00 GB reserved, region ends up to +0.00 GB of the alias region (3.12 GB), 0.00 GB mapped`
  - `[dm] 1.325s [RED] [mem] AllocateAddressRegion result 0x1803 (0x1803: no free range that large left in the alias region)`
  - `Break#1 reason=0 Result=0 svc at sdk+0x3973a0`, backtrace `sdk+0x1470d8 … main+0xbec648 …`.
- There are no [vk]/shader/pass-dump lines before the crash: it stops before any graphics work.

Cause:
- UE 4.27's nninitStartup reserves the engine's address region with nn::os::AllocateAddressRegion
  at a 62 GB default (+0xf80000000). The host's alias region is only 3.12 GB (profile mem_alias
  0xC8000000), so the request is refused (0x1803) and nninitStartup hits Break. The crash
  backtrace main+0xbec648 is that region-reserve call site; the profile README documents
  main+0xbebd44 / main+0xbec3b4 / main+0xbec3b0.
- The synced profile (game.tsv line 35 + README "What it needs") caps the 62 GB store through an
  engine-wide rewriter rule `dm/tools/ue_region.py` (observation gate OBS_UE_REGION on the size
  store at main+0xbec3b0, using the host's "room" from hle_svc.c) and replaces the allocator
  through `dm/tools/ue_malloc.py`. The older per-game `game_args -SwitchVirtualAddressSpaceSize=2048`
  was removed from this newer profile.
- None of that tool support is in this fork: no `ue_region.py` / `ue_malloc.py`, no `OBS_UE_REGION`
  in dm.h (only OBS_UE_MALLOC=21), and no host "room" provider in hle_svc.c. Nothing rewrites the
  62 GB store, so the game asks for the whole 62 GB.
- Same class as the earlier shader gap: the profile was synced without the tool changes it depends
  on. This is NOT the PhysX allocator-alignment issue (that would come later, after the region
  succeeds); it is the region reservation failing before any allocator exists.

Evidence:
- The two RED lines and the Break backtrace (identical in log.txt and log.prev.txt).
- Profile game.tsv line 35 names `ue_region.py; hle_svc.c` and "until 2026-10-31
  -SwitchVirtualAddressSpaceSize=2048 in game_args"; the baked port profile
  (ports/…/profile/0100A3501946E000/game.tsv) has mem_reserve/mem_alias/mem_stack/app_pool/
  sys_resource but no `game_args` key (grep finds none).
- Fork inspection: grep finds no `ue_region`/`OBS_UE_REGION` in nxnative; dm/tools has no
  ue_region.py/ue_malloc.py; dm/host/dm.h enum has only OBS_UE_MALLOC=21.
- The rewriter applied only its built-in gates (spin/cntpct) and no per-game patches:
  mods/main.cuts.tsv, main.obs.tsv, sdk.cuts.tsv are all header-only (no FMallocBinned3 cut,
  no OBS_UE_MALLOC gate, no SDK node-area cut).
- PR #484's own description states the same gap: "The memory layout deliberately uses the original
  explicit 2 GB Unreal region argument, build-keyed allocator cut and observation gate, and SDK
  12.3.2 node-area cuts. Current upstream instead relies on engine-wide rules that this fork does
  not have."

Proposed fix (plan only — needs the player's confirmation): restore the per-game configuration this
fork's tooling already supports — exactly PR #484's device-validated configuration (~30 min clean
gameplay on Adreno 640 / Turnip):
1. `game_args` `-SwitchVirtualAddressSpaceSize=2048` in the profile's game.tsv (cap the region at
   2 GB; all other memory keys are already correct). 2 GB fits the 3.12 GB alias region.
2. Add the profile's `patches.py` for build `0d9649011312f62e93f6a5673a09d7e9`: CUTS 0xbecc08
   `dc820194` → `1f2003d5` (FMallocBinned3 constructor `bl` → `nop`); OBS 0xbecc0c gate
   OBS_UE_MALLOC=21, original `aa1303e0` — so hle_uemalloc.c replaces Unreal's own
   region-consuming allocator.
3. Add `ue_malloc.tsv`: `0d9649011312f62e93f6a5673a09d7e9\tOCTOPATH TRAVELER II 1.1.1\tUE4_27\t0x0\t0x64710b0\t0xbecc08`.
4. `sdk_patches.py`: add the SDK 12.3.2 build `5bcf525f24eb28658a8d67ac27800d9b` AddressRegionManager
   node-area cut at 0x346190 / 0x34622c (1 GB → 62 MB) so the 2 GB region sits at alias+62 MB.
5. `patch_nso.py`: port PR #484's `obs_calls` fix so the OBS gate placed right after the NOP'd `bl`
   passes the rewriter's "after a bl" assertion (without it, adding patches.py makes the rewriter assert-fail).
6. Follow-up (not this crash; before long play): hle_uemalloc.c alloc()/realloc_aligned() still lacks
   PR #484's `if (n < 16) n = 16;` tiny-bin clamp. The earlier case note that "align_of ≥ 16" was
   already the PhysX fix is imprecise — `align_of()` ≥ 16 was pre-existing; PR #484's actual PhysX
   fix is the size clamp.
- Placement caveat to settle in the fix phase: the rewriter only auto-loads patches.py from the
  repo's dm/games/<id>/ (patch_nso.py:71 and build_ipa_from_nsp.py patch_files()) and explicitly
  refuses an external/DM_GAMES_DIR patches.py (build_ipa_from_nsp.py:1025 "[RED] … not loaded
  automatically from an external profile"); game.tsv / ue_malloc.tsv are read from the profile
  folder via game.py (repo dm/games or DM_GAMES_DIR).

Player headline: 歧路旅人II 现在能出 APK 了，但一启动就在 Unreal 初始化阶段闪退（还没到标题画面）。
Player cause: 这游戏的 UE 4.27 一启动就要预留 62 GB 的引擎地址空间，而宿主只留了 3.12 GB 的 alias 区，申请被拒绝(0x1803)后引擎直接中止。当前 profile 靠引擎级重写规则 ue_region.py/ue_malloc.py 把 62 GB 改成 2.81 GB 并接管分配器，但本仓库没有这两个规则文件，旧的 game_args -SwitchVirtualAddressSpaceSize=2048 又随新 profile 一起被删了——于是没有任何东西限制这 62 GB，还是上次那个"profile 同步了、工具没同步"的问题。
Player fix: 建议回到本仓库真正支持、且上游 PR #484 已真机实测约 30 分钟正常游玩的方案：game.tsv 加回 game_args -SwitchVirtualAddressSpaceSize=2048（限制为 2 GB）；补上该构建的 patches.py + ue_malloc.tsv（跳过 Unreal 自带分配器、改用宿主分配器）；在 sdk_patches.py 补 SDK 12.3.2 的节点区裁剪(1 GB→62 MB)；并移植 patch_nso.py 的 obs_calls 修复；另外 hle_uemalloc.c 还缺 PR #484 的 n<16 对齐修复（PhysX 长期游玩闪退），作为后续项。需要你确认后才动代码。

Fix applied and verified (2026-11-23, the six points of the confirmed plan):
1. Profile `game.tsv` (in the player's profile layer, see the placement note): added `game_args`
   `-SwitchVirtualAddressSpaceSize=2048`, and rewrote the stale Memory comment block (it named the
   engine-wide `ue_region.py` / `ue_malloc.py` rules this fork does not have; it now names the
   per-game mechanism actually used here). All other memory keys unchanged
   (`mem_reserve 0xF0000000`, `mem_alias 0xC8000000`, `mem_stack 0x10000000`, `app_pool 0xCD500000`,
   `sys_resource 0x5000000`). Verification: `dm/games/game.py header` on the real profile emits
   `#define DM_GAME_ARGS "-SwitchVirtualAddressSpaceSize=2048"` — the host picks it up through
   `main.c` (`DM_GAME_ARGS` when no `--` arguments are given, which is how the app starts it).
2. Profile `patches.py` (new), build `0d9649011312f62e93f6a5673a09d7e9`: `CUTS` 0xbecc08
   `dc820194` → `1f2003d5` (bytes: `bl 0x60b70` → `nop`) and `OBS` 0xbecc0c id 21 (`OBS_UE_MALLOC`)
   original word `aa1303e0` (`mov x0, x19`). Bytes re-checked with capstone: the cut's new bytes are
   word 0xd503201f (`nop`), which is exactly what `hle_uemalloc.c` asserts before installing the vtable;
   the OBS entry holds the instruction *word* (0xaa1303e0), the form `patch_nso.py` compares against.
3. Profile `ue_malloc.tsv` (new):
   `0d9649011312f62e93f6a5673a09d7e9\tOCTOPATH TRAVELER II 1.1.1\tUE4_27\t0x0\t0x64710b0\t0xbecc08`.
   Verification: the row parses under `game.py build_table` (6 columns, layout `UE4_27`, obj 0,
   vtable 0x64710b0, cut 0xbecc08) and `game.py header` emits
   `#define DM_GAME_UE_MALLOC { "0d9649…", "OCTOPATH TRAVELER II 1.1.1", UE4_27, 0x0, 0x64710b0, 0xbecc08 }`
   plus `DM_GAME_UE_MALLOC_N 1`, so `hle_uemalloc.c` finds the build, requires the cut NOP and the
   `OBS_UE_MALLOC` gate, and swaps in the host zone's vtable at the gate.
4. `nxnative/dm/tools/sdk_patches.py`: new `CUTS` row for SDK 12.3.2 build
   `5bcf525f24eb28658a8d67ac27800d9b`, the AddressRegionManager node area 1 GB → 62 MB:
   0x346190 `08fca752` → `087ca052`, 0x34622c `09fca752` → `097ca052`. capstone confirms
   `mov w8, #0x3fe00000` → `mov w8, #0x3e00000` and `mov w9, #0x3fe00000` → `mov w9, #0x3e00000`
   (the same encodings the already-registered Engage / Ace Attorney / Z-A rows use). 62 MB node area +
   2 GB region (+ 256 MB for later regions) = ~2.3 GB, inside the 3.125 GB alias region.
5. `nxnative/dm/tools/patch_nso.py`: PR #484's `obs_calls` fix — the set of OBS offsets whose preceding
   instruction was a `bl` *before* the cuts are applied; after the cuts that `bl` is a `nop`, so the
   "after a bl" boundary test now also accepts `0xd503201f` when that offset is in `obs_calls` (a NOP
   from anywhere else still fails the assert, as does a call replaced by a non-NOP). Without this the
   rewrite would abort on the new `patches.py` with "observation gate neither at a function entry, after
   a bl nor before a call…". Verified by the upstream test `tests/test_observation_cut_calls.py`:
   **7/7 OK** (it runs the production cut-validation + OBS emission on synthetic code: NOP'd-bl boundary
   accepted, plain NOP rejected, `bl`→non-NOP rejected, byte-mismatch and overlap asserts intact).
6. `nxnative/dm/host/hle_uemalloc.c` (PR #484's PhysX alignment fix, the follow-up): `alloc()` and
   `realloc_aligned()` clamp `if (n < 16) n = 16;` before touching the host allocator, so Android
   jemalloc never puts an Unreal allocation in its eight-byte-aligned tiny class (and a shrink cannot
   move a live block there either). The fork's `n ? n : 1` fallbacks are gone: 16 covers the zero case.
   `tests/unreal_allocator.c` + `tests/test_unreal_allocator.py` (upstream) added; **not run here** —
   this sandbox has no C compiler (`cc`/`gcc`/`clang` all absent), so the test skips with its own
   `skipUnless`. That is the one change with no execution evidence; it is a two-line clamp against the
   file's own `malloc_zone_*` shim (`dm/android/compat/include/malloc/malloc.h`).

Placement, and why each file sits where it does:
- The rewriter only loads `patches.py` from `dm/tools/../games/*/patches.py` (`patch_nso.py:72`,
  `PATCH_FILES`) and `build_ipa_from_nsp.py:984` (`patch_files()`) globs the same directory; an
  external `DM_GAMES_DIR` profile's `patches.py` is refused (`build_ipa_from_nsp.py:1025`).
- The Android porter therefore copies the player's imported profile into the tree's `dm/games/<id>/`
  for the duration of a port (`porter/profiles_layer.py copy_to_games`, called from
  `porter/pipeline.py sync_profile`), and removes it at the end (`drop_profile`). So all three profile
  files went into the **player's profile layer**, `$NX2A_HOME/profiles/0100A3501946E000/`:
  `patches.py` reaches the rewriter through that copy, `game.tsv` and `ue_malloc.tsv` are read from the
  same folder (`game.py`), and nothing is written into the tool tree that an app update would replace.
- Verified the copy path with the real loader code: a temporary `nxnative/dm/games/0100A3501946E000/`
  holding only `patches.py` makes `PATCH_FILES` find it and `load_patches`-style loading put both the
  main build's `CUTS`/`OBS` and the SDK build's cuts in the tables, with no build ID claimed twice
  (the temporary folder was removed again; the porter creates it itself).
- Consequence for the next port: `patch_files()` feeds the rewrite's reuse key, so the new `patches.py`
  and `sdk_patches.py` invalidate the previous rewrite — main and sdk are rewritten again (no need to
  clear anything by hand). `game.tsv` is newer than the build folder's `profile/<id>/game.tsv` copy, so
  `porter/pipeline.py:600` refreshes that copy and the new `game_args` reaches the host header.

Still needs the player:
- Re-run the port from the app (the game files and the NDK are not in this sandbox). Expect: the
  "UE shader decode"/rewrite stages to pass with the new cuts listed in `logs/rewrite_main.log` and
  `rewrite_sdk.log` (main: 1 cut + 1 obs; sdk: 2 cuts), then an APK.
- On launch watch the log: `game arguments from the game profile: -SwitchVirtualAddressSpaceSize=2048`
  should appear, then either `Unreal's allocator (FMallocBinned3, made at run time at …) runs on a host
  malloc zone` and no `AllocateAddressRegion +0x180000000 refused` — or a new stop to diagnose.

Remaining risk:
- The cut/OBS original bytes were taken from upstream's device-validated profile (seedds/nxnative
  16f4889, PR #484). They were not re-read from this player's `main` here (game files not available).
  If they differ, the rewriter stops with "cut original bytes mismatch 0xbecc08: …" (or an OBS original
  mismatch) and changes nothing — a clean failure, reported in the rewrite log.
- The SDK row is the one PR #484 added for this exact sdk build; if that module build differs from
  `5bcf525f…` the row does not apply and the 2 GB region is still placed at alias +1 GB (2.81 GB deep
  into a 3.125 GB alias region) — the launch would then stop in a region refusal again, with a smaller
  request.
- Point 6 (the `n < 16` clamp) is the only untested change; it can only affect allocations below
  16 bytes, which the previous build did not reach anyway.

Player status (zh): 六项修改已全部完成并写入。重启移植后，main 会带上 -SwitchVirtualAddressSpaceSize=2048
（2 GB），sdk 的节点区被裁到 62 MB，Unreal 自带的分配器构造被跳过改由宿主分配，重写器也不会再因为
“OBS 门前一条 bl 被 NOP 掉”而报错。

## Upstream search
- 2026-11-23, local knowledge base (port-failures skill + kb_search.py): no case for
  inline version-11 paks or this title; `--local` case search: no prior gamespec case.
- 2026-11-23, GitHub API (reachable):
  - shirai91/nx2android PR #484 "OCTOPATH TRAVELER II (0100A3501946E000) Android
    profile, update 1.1.1 (v131072)", state OPEN, head 8023dc4. Exact match: adds
    generic version-11 inline-shader support (`uepak.py` inline_shaders / Pak.read /
    shader_archive_sources / shader_layout / shader_map_entries,
    `shader_split.py` ue_inline_shaders / ue_packages, build-script gate changes,
    `profile_guess.py` ue_legacy handling, `tests/test_ue_inline_shaders.py`) plus
    this game's profile and the ue_malloc gate/allocator alignment fixes. PR comments
    record a full device validation: rewrite gate fix, then a PhysX 16-byte alignment
    SIGSEGV fixed in host allocator commit 914c432, then ~30 min of clean gameplay;
    PR marked ready to merge but still open/unmerged at diagnosis time.
  - shirai91/nx2android PR #472 (merged): version-8 Unreal shader code archives only;
    present in this fork but does not cover version-11 inline layouts.
  - seedds/nxnative PR #1333 (closed, unmerged): same game, fixes shader extraction
    mistaking package-summary integers for Oodle shader tables; restores all 13,980
    shaders. Its guard is effectively included in PR #484's shader_map_entries proof.
  - seedds/nxnative issues #863 and #837: same failure class — UE 4.27 version-11
    pak, inline shaders, no .ushaderbytecode, "holds a shader code archive" abort.
- 2026-11-23, memory-layout search (kb_search.py "address region", symptom memory): the same
  failure class has upstream siblings — shirai91/nx2android #453 (Fire Emblem Engage, alias region
  exhausted, `AllocateAddressRegion … refused` / result `0x1803`), #119 (Picross S+, eight `0x1803`
  then SIGSEGV), #251 (Android tagged pointers in vm_region_64), #349 (whole-function SDK memory
  cut matching, not present in this fork's build-ID-keyed sdk_patches.py). PR #484's own body
  already states the gap: "Current upstream instead relies on engine-wide rules that this fork
  does not have." `--local` search: no prior gamespec case matches "AllocateAddressRegion"/"62 GB".
- 2026-11-23 (fix phase) upstream reference used from the local copy `pr484.diff` (downloaded earlier,
  GitHub not needed): PR #484's `patches.py`, `ue_malloc.tsv`, `game.tsv` `game_args`, `sdk_patches.py`
  row for SDK 12.3.2, `patch_nso.py` `obs_calls` and `hle_uemalloc.c` `n < 16` clamp, plus its
  `tests/test_observation_cut_calls.py` and `tests/unreal_allocator.*`. No further network search was run.
- Conclusion: the fix exists upstream but is NOT in this fork; the profile files were
  synced without the tool-side support they depend on (both for the build shader gate and now the
  runtime region/allocator rules).

## Timeline
- 2026-11-23 17:0x UTC case opened; build history and all four failed logs read;
  failure confirmed deterministic at "UE shader decode", same for .nsp and .nsz.
- 2026-11-23 17:1x UTC pak footer/index of Majesty-Switch.pak inspected read-only:
  version 11, 376,601 entries, Zlib, no shader archive; leftover ue job shows empty
  archives/records; fork tools confirmed to lack the inline version-11 path.
- 2026-11-23 18:0x-18:2x UTC fix phase: PR #484 support ported into uepak.py / shader_split.py / profile_guess.py / build_ipa_from_nsp.py; upstream test added. First test run hit the fork's missing dm/games/0100000000010000 profile (self-contained profile added) and then the fork-local `ue_modern_pack` skip still dropped inline v11 paks in scan_file (adapted to skip only non-inline paks).
- 2026-11-23 18:2x UTC unit test green: 16/16 pass, including the two full shader_split.main() subprocess tests. py_compile clean. Changed files copied to files/ and fix.md written. Real 13,980-shader port left for the player to re-run (game files/NDK not in sandbox).
- 2026-11-23 18:30 UTC status changed to fixed (tool side); real-port confirmation pending the player's next build.
- 2026-11-23 (runtime) player re-ran the build; APK now produced. Both run logs read: crash at
  1.325 s in nninitStartup — `AllocateAddressRegion +0xf80000000 refused` (alias region 3.12 GB),
  result 0x1803 → Break; no [vk]/shader activity before it.
- 2026-11-23 (runtime) root cause pinned: the synced profile caps the 62 GB UE region via
  dm/tools/ue_region.py + ue_malloc.py (engine-wide rules), both absent from this fork; the old
  game_args -SwitchVirtualAddressSpaceSize=2048 was dropped. grep confirms no ue_region/OBS_UE_REGION
  anywhere and the baked profile has no game_args key; rewriter output (main/sdk cuts+obs) is header-only.
- 2026-11-23 (runtime) plan written (status: pending approval): restore PR #484's per-game config —
  game_args=2048, patches.py + ue_malloc.tsv, SDK 12.3.2 node-area cut, patch_nso.py obs_calls fix;
  follow-up hle_uemalloc.c n<16 clamp.
- 2026-11-23 (fix phase, confirmed by the player) all six points implemented: profile `game_args`,
  profile `patches.py` + `ue_malloc.tsv` (into the player's profile layer, which the porter copies into
  `dm/games/<id>/` for the rewrite), `sdk_patches.py` SDK 12.3.2 node-area cuts, `patch_nso.py` `obs_calls`,
  `hle_uemalloc.c` `n < 16` clamp. Verified: `game.py header` emits the new `DM_GAME_ARGS` and
  `DM_GAME_UE_MALLOC`; capstone decodes every cut/OBS word as intended; a temporary `dm/games/<id>/patches.py`
  shows the rewriter's loader picks it up with no build-ID clash (removed again); `py_compile` clean on all
  touched Python; `tests/test_observation_cut_calls.py` 7/7 OK and `tests/test_ue_inline_shaders.py` 16/16 OK
  (shader work not regressed). `tests/test_unreal_allocator.py` skipped: no C compiler in the sandbox.
  Real port/launch on the phone is the player's next step.

## Red lines
- Never delete or overwrite the player's data packs or game profiles.
- Game files and keys never go into the case file.
- No code changes without the player's confirmation: the diagnosis phase only writes the plan.
- If a case run for this game is already going, do not start another (say so to the main session).
