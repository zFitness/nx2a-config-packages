# Diablo III: Eternal Collection (01001B300B9BE000) case file

## Current state
**Fix applied, awaiting one launch (stage 2).** The one change this case needs - `DM_NVN_CPU_TEX2D_FIRST_USE=1` - is in the
pack's `env.txt` (with `DM_VK_LOG_UPLOADS=1` as the proof), in `profiles/01001B300B9BE000/android.tsv` and in that profile's
README; the game has not been launched since. It is not fixed until that launch shows text.
Before the fix the pack already launched: the game reaches its menus and draws them (world, frames, buttons, the
Blizzard logo movie, the gamma screen, FMOD audio), but
**no font draws a single glyph** - no menu label, no notice, no subtitle, anywhere in the game. The
run log is otherwise quiet: `log.txt` (424 lines, 68 KB, 2026-11-30 19:18) has no `[RED]` line about
text, fonts or textures, and the shared-font path was never entered at all (`nintendo_ext.ttf` is in
the pack, `shared_cjk.ttf` is 3,163,172 bytes and present). The cause is proposed below as the
CPU-filled uncompressed 2D glyph atlas that this backend never uploads without
`DM_NVN_CPU_TEX2D_FIRST_USE=1` - the same case this phone already solved for STAR OCEAN THE SECOND
STORY R, Rune Factory 5 and NieR:Automata.

The port itself: it produces a data pack, `/data/user/0/com.nx.arm/files/ports/DiabloIiiEternalCollection-data`
(49 files, 5.3 GB, `nx2a-data.json` with title ID 01001B300B9BE000, version v1441792, DLC 11/100/101/102).
The shader split finds the profile's 1,324 shaders (562 vertex, 762 pixel, no compute) from the game's
Blizzard console packages, and the split's tables are data-row identical to the shipped profile's, so
the rewrite stage's own comparison passes. Final run (`python3 -m porter.phone_cli port`, 64 s, 2026-11-30 19:14):
extract reuse, rewrite reuse, `shader split (0:28): 1,324 shaders`, `Vulkan shaders (0:09): 1,324 of
1,324 shaders, 6 MB`, `host (0:15): 2.2 MB`, `data pack (0:10): 49 files, 5.3 GB`. It has since been
launched twice (2026-11-30 19:15 and 19:17): it runs, draws and plays sound, and its text is the one
thing missing - the runtime entry below.

## Lifecycle
Current stage: 2 (it runs and draws; the text is missing - the switch is written, one launch decides it)
- [x] stage 0 - assets and identification: identified by build log 25371fee-19dc-4bf2-a8aa-5975f8cca3db and the shipped profile as Diablo III: Eternal Collection base 01001B300B9BE000 with update 01001B300B9BE800 v1441792 (2.7.7.92380) and DLC indices 11, 100, 101, 102; the survey marks Unreal 4 in `main` falsely - the profile records Blizzard's own engine, FMOD, SDK 8.2.0.
- [x] stage 1 - it builds: the shader split reports `shaders: 1324 (pixel 762, vertex 562)` and the port ends with `data pack (0:10): 49 files, 5.3 GB` and `nx2a-data.json` in the pack (phone_cli run of 2026-11-30 19:14, 64 s).
- [ ] stage 2 - it runs correctly: it launches and draws, but every glyph is blank - no text anywhere (see the runtime entry of 2026-11-30 19:20). The switch is now written in the pack's `env.txt` (11 rows) and as a profile `env` row; the evidence that satisfies this stage is one launch with readable text and an `upload: ... nvn format 0x25 ... target 2` line.
- [ ] stage 3 - performance and stability: not reached. Two run logs differ here already: `log.prev.txt` (33.8 s, no crash) and `log.txt` (`CRASH sig=11 addr=0x8 pc=sdk+0x1dec14` at 26.4 s, line 254) - intermittent and separate from the text, to be measured after it.
- [ ] stage 4 - the player confirms it is playable: not reached.
- [ ] stage 5 - it can go upstream: the reader is a general capability (`dm/gfx/tools/d3cpk.py`, `d3cpk_jobs` / `d3cpk_shaders`, `'#D3@'` in `SINGLE_STAGE`); it applies to every Blizzard console package and is not a profile hack.

## Build problems
### 2026-11-30 shader split finds 0 shaders because the Blizzard console-package reader is absent from this tree (status: fixed) [stage 1]
Symptom: Build 25371fee-19dc-4bf2-a8aa-5975f8cca3db (`builds.py`: FAILED, stage `shader split`,
234 s) runs decompress, extract, DLC and rewrite, then stops at stage 6/9 `shader split` with
`[RED] the shader split found no shaders in main or the RomFS: the game keeps them in a form
shader_split.py does not read; locate them (docs/agents) and add a reader` and exit 1; no data pack
is produced. The game's shaders are expected to number 1,324; 0 were found.

Cause: The game keeps everything in Blizzard's console packages - `CPKs/*.cpk` and
`Update/CPKs/*.cpk`, 37 files, 16 GB - which begin `D4 C3 B2 A1` and carry a u32 version 7: they are
not CRI's CPK, which is all this checkout's `cpk_jobs()` opens (`if h != CPK: continue`,
`nxnative/dm/gfx/tools/shader_split.py:726`). Every one of those files therefore falls through to
the loose-file scan, and a loose scan of a package finds nothing, because in it each file is one
zlib stream behind `{u32 decoded length, u16 stored length}` and the shaders sit inside the decoded
SNO records (which start `u32 0xDEADBEEF`), each program a control section directly followed by its
code area; the compressed bytes carry no `BNSH`, no control magic, nothing the loose scan looks for.

The reader is a capability this tree is missing, not a broken dump and not a profile error: the
shipped profile `$NX2A_HOME/profiles/01001B300B9BE000/game.tsv` and its `README.md` describe the
reader by name - `dm/gfx/tools/d3cpk.py` with `d3cpk_jobs` / `d3cpk_shaders` in `shader_split.py`,
`shader_groups /CPKs/=cpks /Update/=update` - and the shaders marked `#D3@` as single-stage
programs. None of that exists here: there is no `nxnative/dm/gfx/tools/d3cpk.py`, `grep -rn d3cpk`
over `nxnative/dm/gfx/tools/*.py` and `nxnative/scripts/build_ipa_from_nsp.py` returns nothing, and
`SINGLE_STAGE` (`shader_split.py:1860`) does not carry `'#D3@'`. The Mac build of this title in the
reference tree reads the same 16 GB in 26 s and finds all 1,324.

This is a *different shape* from the solved Sky Force Anniversary case (010083100B5CA000): that one
was a Unity 2017.4 UnityFS problem - stripped Shader/ComputeShader resources with no type tree, keyed
by serialized type hash in `unityfs.py` (upstream #431). Here there is no Unity at all, no type tree,
no hash-scoped layout, and no parse error: the split never opens the container, so it finds zero
rather than failing on one file. What the two share is only the class of the failure - "the split
found no shaders is a container format nobody read yet" (shader-split.md).

Evidence:
- Build log `$NX2A_HOME/builds/25371fee-19dc-4bf2-a8aa-5975f8cca3db/log.txt:85-89`: `▶ 阶段 6/9：shader split`, the inputs check, `splitting`, then the single `[RED] ... found no shaders ...` line and `[RED] 退出 1`; `record.json` agrees (`stage: shader split`, `phase: FAILED`, 234 s, no output).
- The same log shows the stages before it complete: decompress of the 13.30 GB base and the 3.35 GB update (`:10-11`), extract of v1441792 (`:13-45`), four DLC NSPs (`:47-50`), rewrite of `sdk` (569/569 pieces) and `main` (317/319 pieces) (`:52-83`). Storage (176 GB free), the NSZ decompression and the rewriter are therefore not implicated.
- The extracted RomFS is nothing but packages: `extract/v1441792/RomFS/CPKs/` (24 files, 13 GB, `Act1..5`, `ClientCommon`, `Common`, `CoreCommon`, `ServerCommon`, `enUS_*`) and `extract/v1441792/RomFS/Update/CPKs/` (`Patch2_6_5` … `Patch2_7_7`). `ExeFS/main` is 10,146,049 bytes and holds no shaders of its own.
- Every package's first 16 bytes are `d4 c3 b2 a1 07 00 00 00 …` (checked on `CoreCommon`, `ClientCommon`, `ServerCommon`, `Common`, `Update/CPKs/Patch2_7_7`): the fork's `CPK = b'CPK '` test fails on all of them.
- The profile's expectation, from `$NX2A_HOME/profiles/01001B300B9BE000/shader_map.tsv`: 1,324 data rows - 1,283 from `/CPKs/ClientCommon.cpk`, 33 from `/Update/CPKs/Patch2_6_5.cpk`, 6 from `/Update/CPKs/Patch2_6_7.cpk`, 2 from `/Update/CPKs/Patch2_7_6.cpk`; stages 562 vertex / 762 pixel; packages `vs_cpks.bin` / `ps_cpks.bin`. Its first key is `/CPKs/ClientCommon.cpk@0x1478f23#D3@0x4f54`, i.e. the key format is `<romfs path>@0x<entry offset>#D3@0x<control section offset>`.
- The format decodes exactly as the profile's README says. At `/CPKs/ClientCommon.cpk@0x1478f23`: `u32 37804` (decoded length), `u16 3215` (stored length), then a zlib stream (`78 da`) that inflates to 37,804 bytes beginning `ef be ad de` (0xDEADBEEF) and holding the standard NVN control section `34 12 76 98` (= `CTL_MAGIC`, `shader_split.py:62`) at `0x4f54` - the profile's first key. The second key `@0x147c000#D3@0xadf4` decodes the same way (61,924 bytes, same control magic at `0xadf4`). So the shaders need no new shader format, only the container: the existing control-section checker and stage classifier already know the payload.
- An independent scan written for this diagnosis (in `$TMPDIR`, nothing in the tree) reproduces the container: over `CPKs/ClientCommon.cpk` it finds 57,947 entries whose `{u32, u16}` header is followed by a zlib stream inflating to a record of exactly the declared length starting `0xDEADBEEF`, holding 3,754 control-section magics, and 848 of the profile's 860 distinct entry offsets for that package are among them (the 12 absent ones are page-aligned offsets such as `0x4ac000`, `0x19b0000`, `0x1c00000`, `0x154c000` - entries stored rather than zlib-compressed, which the profile's README also mentions). Reading the archive's own bit-packed tables is not needed.
- The rewrite stage forces the profile's tables to be reproduced: `nxnative/scripts/build_ipa_from_nsp.py:1435-1440` compares the split's data rows with the profile's and raises `the split shader tables differ from game profile …` if they differ, so the reader must produce the profile's 1,324 keys and its `shader_pairs.tsv` exactly - this is a built-in verification, not a risk.

Proposed fix: port the missing general reader - `nxnative/dm/gfx/tools/d3cpk.py` plus
`d3cpk_jobs()` / `d3cpk_shaders()` in `nxnative/dm/gfx/tools/shader_split.py` and the `'#D3@'`
single-stage marker - with the semantics the shipped profile documents. This is a shared-reader
capability, not a Diablo III profile hack: the packages are Blizzard's console package format, and
the profile itself is correct and stays untouched. No change to the profile, the dump, the DLC set,
the rewriter, or the storage.

Verification (all of it run on the phone, 2026-11-30 19:09-19:14):
- the split's own tables against the profile's: `shader_map.tsv` data rows equal: True (1325 rows), `shader_facts.tsv`: True (0 rows), `shader_pairs.tsv`: True (563 rows); only the `#` header
  wording differs (the profile was written by an older shader_split), and `build_ipa_from_nsp.py`'s `data_rows()` compares without the `#` lines.
- the port itself: `python3 -m porter.phone_cli port <folder> -k prod.keys --jobs 8 --experimental` → rc 0, 64 s, `shader split (0:28): 1,324 shaders`, `data pack (0:10): 49 files, 5.3 GB`.

Changed: `nxnative/dm/gfx/tools/d3cpk.py` (new, the reader), `nxnative/dm/gfx/tools/shader_split.py`
(`D3CPK`, `d3cpk_jobs`, `d3_program`, `d3cpk_shaders`, the `scan_file` branch, the `big` / `files`
wiring in `main()`, `'#D3@'` in `SINGLE_STAGE`, one line of the format table at the top). Originals in
`orig/`, the changed files in `files/`, both listed in `fix.md`.

Plan:
- [x] 1. Add `nxnative/dm/gfx/tools/d3cpk.py`: a reader for Blizzard's console packages (magic `D4 C3 B2 A1`, u32 version 7) that yields entry offsets by scanning for `{u32 decoded length, u16 stored length}` + zlib/stored records and decoding them, keeping only records of exactly the declared length that start `u32 0xDEADBEEF`; expose `read(path, entry)` and a `files()`/entry-pair helper like `cpk.py` so `shader_split.py` can call it - verify: run it over `extract/v1441792/RomFS/CPKs/ClientCommon.cpk`; entry `0x1478f23` must decode to exactly 37,804 bytes beginning `0xDEADBEEF`, the scan must find ≥57,900 entries, and it must not raise or allocate more than one package-chunk at a time on all 37 packages.
  - done: `read('CPKs/ClientCommon.cpk', (0x1478f23, 3215, 37804))` → 37,804 bytes, starts `ef be ad de`, control magic `34 12 76 98` at `0x4f54`. `records()` over that package: 57,942 files, 3,528 control magics, largest record 2,495,344 bytes, 11.8 s, peak RSS 21 MB (the file is read a 4 MB window at a time, never mapped or read whole). Over all 37 packages in 8 forked children: 393,948 files, 4,796 control magics, **0 errors**, wall 28 s, peak worker RSS 21 MB, largest record 2,495,344 bytes.
- [x] 2. Add `'#D3@'` to `SINGLE_STAGE` (`nxnative/dm/gfx/tools/shader_split.py:1860`) so each `#D3@` program is one stage and `separable_pairs()` pairs every vertex shader with the pixel cover - verify: a `#D3@` key appears in the pairs table, and the pairs table's row count and hashes match the profile's `shader_pairs.tsv` (1,891 lines, 563 pairs).
  - done: the split prints `single-stage programs: 562 vertex shaders are paired with a cover of 1 pixel shader(s) (07b2d1d74f32d399)`; `shader_pairs.tsv` has 563 lines (header + 562 pairs) and its data rows are byte-identical to the profile's.
- [x] 3. Add `d3cpk_jobs()` / `d3cpk_shaders()` to `nxnative/dm/gfx/tools/shader_split.py` and wire them ahead of `cpk_jobs()` (`:2380`) with the same claim/release pattern (`files = [...] not in …` at `:2383`) so the packages are read as packages and not loose-scanned; per decoded record emit one key per control section, `<romfs rel path>@0x<entry>#D3@0x<ctl>` with the code area that directly follows the 0x850-byte control section, using the existing `check()` / `glslc_stage()` validation - verify: the split's `shader_map.tsv` data rows are byte-identical to the profile's 1,324 rows (first key `/CPKs/ClientCommon.cpk@0x1478f23#D3@0x4f54`, 562 vertex / 762 pixel, 1,283 from ClientCommon, 33 + 6 + 2 from the three patch packages) and `shader_facts.tsv` matches as well.
  - done: a standalone split over `extract/v1441792/RomFS` + `ExeFS/main` (25.8 s) printed `shaders: 1324 (pixel 762, vertex 562)`, and the three tables' data rows equal the profile's (`shader_map.tsv` 1325 rows including the column line, `shader_facts.tsv` 0 rows, `shader_pairs.tsv` 562 pairs). The first ClientCommon key is the profile's (`/CPKs/ClientCommon.cpk@0x1478f23#D3@0x4f54`) and all 1,283 ClientCommon rows match in stage and source string.
  - the reader's one departure from the plan's wording: the profile's records are **not** all SNO files - 12 of the 860 ClientCommon entry offsets hold plain files (`/CPKs/ClientCommon.cpk@0x154c000` decodes to `67 01 00 00 …`, no `0xDEADBEEF`), and the profile's key names a control section inside one of them, so `d3cpk.records()` takes every record whose decoded length matches its header and `d3_program()` filters on the control section itself. Requiring the `0xDEADBEEF` magic would lose those 12 offsets.
- [x] 4. Re-run the port of the same source file (`Diablo III Eternal Collection[01001B300B9BE000][US][v0].nsz` + update v1441792) - verify: stage 6/9 logs a shader count of 1,324 instead of the `[RED]` line, stages 7-9 (translation, host, data pack) run, and a non-empty data pack with `nx2a-data.json` appears.
  - done: `python3 -m porter.phone_cli port "/storage/emulated/0/Download/互传/folder/暗黑3/" -k prod.keys --jobs 8 --progress lines --experimental` → rc 0 in 64 s: `✓ [5/8] shader split (0:28): 1,324 shaders`, `✓ [6/8] Vulkan shaders (0:09): 1,324 of 1,324 shaders, 6 MB`, `✓ [7/8] host (0:15): 2.2 MB`, `✓ [8/8] data pack (0:10): 49 files, 5.3 GB`, `done: /data/user/0/com.nx.arm/files/ports/DiabloIiiEternalCollection-data`. That pack's `nx2a-data.json`: 49 files, 5,658,804,722 bytes, version v1441792, DLC 11/100/101/102. (This entry point numbers the stages 1-8, not 1-9: the six lines above are the same stages.)

## Runtime problems
### 2026-11-30 19:20 no text anywhere: the CPU-filled uncompressed 2D glyph atlas is never uploaded (status: open) [stage 2]

**Fix phase 2026-11-30 19:23 - items 4 and 5 applied and checked; item 1 prepared and waiting on one launch by the player.** Items 4 and 5 (the profile
rows and the write-down) are applied and checked here; item 1's switch and its diagnostic are written into the pack's
`env.txt` and the game has not been launched since, so the entry is **not fixed**: it becomes `fixed` only when the player's
launch shows text. Items 2, 3 and 6 are deliberately left unticked below, with what decides them.

Symptom: the first launch of the new pack reaches the game's menus and draws everything except text:
menu labels, the notices, item and skill names, subtitles - every glyph is missing or blank, while the
3D scene, the UI frames and buttons, the movies and the audio are correct. The player's words: "every
font in the game shows nothing - no text anywhere". Duration of the run: 26.4 s to a crash (see "Not
this problem" below), which is long enough to have shown text if any font had drawn.

Cause: the text this game draws is its own, not the console's shared font - `dm/host/hle_sdk16.c:64`
says so in the port's own words ("The game's own text uses the fonts in its RomFS; shared fonts are
only used in a few places such as system names and button icons"), and the shared-font chain in the
log confirms it by never running. The text comes from a glyph atlas the CPU builds into guest memory
(rasterised glyph bitmaps the GPU samples) - an **uncompressed 2D texture over a CPU-accessible pool**
- and that is the one texture class this backend drops: `cpu_content_tex()`
(`nxnative/dm/android/gfx_vk_tex.c:591-629`) uploads a CPU-filled texture at its first use only when
it is block-compressed (`f->compressed || f->dec`), 3D (`t->d.target != 2`), or `DM_NVN_CPU_TEX2D_FIRST_USE=1`
is set. With the switch off - and this profile sets nothing of the kind, `env.txt` carries 9 rows,
`log.txt:2` - the `!guest_comp && t->d.target != 2 && (!tex2d || no_cpu)` test at `:621-622` returns 0,
the host image keeps the zeros it was created with, and every glyph quad is an opaque-nothing draw:
layout correct, alpha zero. The switch is a registered profile setting (`nxnative/dm/settings.tsv:100`,
kind `profile`, default 0), so this is a profile row, not a code change.

Evidence:
- `log.txt:2` lists the pack's `env.txt`: `DM_LANG_SUPPORTED`, `DM_ROMFS`, `DM_AOC_DIR`,
  `DM_SHARED_FONT_EXT=.../nintendo_ext.ttf`, `DM_SHARED_FONT=.../dm/tools/shared_cjk.ttf`, `DM_LANG=zh-Hans`,
  `DM_VK_DRIVER`, `DM_VK_MT_REPLAY`, `DM_MOVIE_FAST` - 9 rows, **no `DM_NVN_CPU_TEX2D_FIRST_USE`**.
- `log.txt:167-180` is the whole first-use upload list of the run: `2048x2048x1 nvn format 0x44` (three
  times), `8x8x1 0x42`, `128x128x1 0x44`, `128x128x1 0x42`, `32x8x1 0x44`, each "the CPU filled it before
  its first use: uploaded from its storage", plus `64x64x64 0x25` (a 3D volume, which uploads without the
  switch because its target is not 2). `include/nvn.h:463-466` makes `0x42` = `RGBA_DXT1` and `0x44` =
  `RGBA_DXT5`; `0x25` = `RGBA8` but 3D. **The list holds no uncompressed 2D texture at all** - the exact
  discriminator `references/runtime-symptoms.md:41` gives for "The UI is drawn but its text is not".
  The list is also exactly 8 lines, the cap of the `n++ < 8` logger at `gfx_vk_tex.c:628`, so nothing
  more can have been uploaded later and gone unlogged by that path.
- The two other signatures were looked for and are not here. No `shared font (...)` line and no
  `[RED] ... shared font` line exists in the log, so `pl::font` never ran (correct for this title).
  `log.txt:137` does print `TextureBuilderSetSwizzle not identity (2 2 2 1)`, but that is at 4.06 s, when
  the game builds its first textures, and its mapping is B,B,B,1, not the `(0 0 0 2)` of a glyph atlas
  read as alpha from R (`runtime-symptoms.md:41`), so it is not this atlas.
- This phone has already met this exact case and solved it twice over: the knowledge base's
  `case-index.tsv:425` (`case-0100C5601A2E2000-text-atlas`, STAR OCEAN THE SECOND STORY R: "the main
  menu is fully laid out - frames, buttons, background - but no label carries any text"), and two
  profiles shipped on this phone already carry the row - `profiles/01002F7013224000/android.tsv` (Rune
  Factory 5: "Unity blits CPU-filled R16 heightmap sources ... without a first-use upload they stay
  zero") and `profiles/010056B015FE8000/android.tsv` (NieR:Automata: "its 256x16 RGBA8 colour LUT is
  filled by the CPU"), both `env	DM_NVN_CPU_TEX2D_FIRST_USE=1`.

Not this problem (two separate observations, do not fold them into the above):
- `log.txt:254` `CRASH sig=11 addr=0x8 pc=sdk+0x1dec14 lr=sdk+0x1dec04` at 26.4 s, `x1=0x7521614a40` (a heap
  pointer, not a code point - the font-crash signature `addr=0x38 x1=<code point>` is not this), thread
  `com.nx.arm:play`, `[vk] no pipeline was being built`. `log.prev.txt` (the run before it) reached 33.8 s
  with no `CRASH` line at all, so it is intermittent. Measure it after the text draws.
- The 14 `[RED] NVN unimplemented function called: nvnCommandBufferSetStencilCullCriteria` lines (9.9 s
  on) are a known unimplemented NVN call, unrelated to text, and they do not stop the frame loop.

Proposed fix: turn on the first-use upload for uncompressed 2D textures for this title
(`DM_NVN_CPU_TEX2D_FIRST_USE=1`) - first in the pack's `env.txt` to prove it in one launch, then as a
profile `env` row so a re-port keeps it, then written down in the profile's README and in this phone's
`local-cases.md`. Only if a diagnostic run shows the atlas reaches its first use *already flushed*
(the Metal `nvn_flushed` rule, which `device-findings.md` records as missing on the Vulkan side) does a
code change in `gfx_vk_tex.c` come into it, and that is the last item, not the first.

Changed in this fix phase (all copied under `files/` with their originals under `orig/`, listed in `fix.md`):
- `ports/DiabloIiiEternalCollection-data/env.txt` (`pack/env.txt`): two rows appended - `DM_NVN_CPU_TEX2D_FIRST_USE=1`
  and `DM_VK_LOG_UPLOADS=1`, each under a comment saying what it is for; the file is 11 `KEY=VALUE` rows now, was 9.
- `profiles/01001B300B9BE000/android.tsv` (new) and its copy in the pack at `profile/01001B300B9BE000/android.tsv`: the
  profile described in item 4, whose one `env` row is the switch.
- `profiles/01001B300B9BE000/README.md`: the switch-table row and the two `## Open` bullets (item 5).
- `$NX2A_HOME/agent/workspace/knowledge/local-cases.md`: the durable lesson (item 5).
No code changed: `nxnative/` is untouched by this entry (item 6 is not reached).

Plan:
- [ ] 1. Prove and test in one launch: add `DM_NVN_CPU_TEX2D_FIRST_USE=1` and `DM_VK_LOG_UPLOADS=1` to the pack's `env.txt` (`/data/user/0/com.nx.arm/files/ports/DiabloIiiEternalCollection-data/env.txt`) and start the game - verify: the menu labels, the notices and the subtitles now draw their text, and the log holds at least one `upload: serial ... nvn format 0x25` (or `0x1`, `0xD`) 2D texture line, i.e. an uncompressed 2D texture that is not in the eight lines of the previous run (0x42/0x44 only).
  - status: **prepared, launch not done (the player's).** The two rows are in `env.txt`, which is now 11 `KEY=VALUE` rows, so
    the launch itself shows whether they were read: `log.txt` line 2 must read `env.txt: 11 rows` and must name both switches.
    Exact pass criteria for the run this item asks for are in the answer to the main session and repeated here:
    (a) **text draws** - the menu labels, the notices and the subtitles are readable; (b) **the atlas uploaded** - `log.txt`
    holds at least one `[vk] upload: serial <n> <W>x<H>x1 nvn format 0x25` line with `target 2` (or `0x1` / `0xD`), a texture
    format the previous run never uploaded, and no `[RED]` line about textures. `DM_VK_LOG_UPLOADS` logs 60 lines, and the
    first-use logger at `gfx_vk_tex.c:628` stops at 8, so the upload line is the reliable one. A run that shows the 11 rows and
    the upload line but still no text moves the case to item 3, not to item 6.
- [ ] 2. Keep the switch and drop the diagnostic: remove `DM_VK_LOG_UPLOADS` from `env.txt`, leave only `DM_NVN_CPU_TEX2D_FIRST_USE=1` - verify: the text still draws, `env.txt: 10 rows` appears in the log's second line, and there is no `[RED]` line about textures.
  - status: **not done, and deliberately so** - it depends on item 1 passing on the device, and no launch has happened. `DM_VK_LOG_UPLOADS=1` therefore stays in `env.txt` (11 rows) rather than being removed unproven. Do it only after a passing run: then `env.txt` drops to 10 rows and the second line of the next log reads `env.txt: 10 rows`.
- [ ] 3. If some glyph group is still blank (one face, one language, a box where a number should be), run once with `DM_NVN_TEXINFO=<W>x<H>` at the atlas size the step-1 upload line names - verify: the `[nvn] TEXINFO init ... target=0 format=... flags=... pool=... flags=0x..` line for that texture shows whether it sits in a CPU-accessible pool (pool flags without `0x1`) and whether it is flushed before first use, which decides item 6.
  - status: **not done** - conditional on item 1 showing text that is still incomplete. Nothing measured yet.
- [x] 4. Make it survive a re-port: add `env	DM_NVN_CPU_TEX2D_FIRST_USE=1` to `profiles/01001B300B9BE000/android.tsv` (create it; the porter writes only a provisional `status experimental` one into the pack) and to the pack's own `profile/01001B300B9BE000/android.tsv` - verify: the next port's log prints `env.txt: 10 rows` and the fresh pack's `env.txt` carries the row, so a rebuild does not take the text away again.
  - done: `profiles/01001B300B9BE000/android.tsv` created (`status experimental`, `package org.nx2a.t01001b300b9be000` - the package the pack and `nx2a-data.json` already carry, so the install does not become a second app with empty saves - `orientation landscape`, `env	DM_NVN_CPU_TEX2D_FIRST_USE=1`), and the same file written to the pack's own `profile/01001B300B9BE000/android.tsv`, which held only the provisional three rows. Checked with `AndroidProfile`: it parses, `status experimental`, `env ['DM_NVN_CPU_TEX2D_FIRST_USE=1']`, `package org.nx2a.t01001b300b9be000`, no error. The next port's `env.txt` therefore carries the row without the diagnostic. (A re-port was not run: it regenerates the pack and would have thrown away the live `env.txt` this case is testing.)
- [x] 5. Write the row down where the next reader looks: a row in the profile's `README.md` switch table (as `profiles/01002F7013224000/README.md` does for Rune Factory 5) and one line in `$NX2A_HOME/agent/workspace/knowledge/local-cases.md` - verify: the rule reads "a CPU-filled uncompressed 2D glyph atlas needs `DM_NVN_CPU_TEX2D_FIRST_USE=1`", with no dependence on this title's package format.
  - done: a row added to the `## What it needs` table of `profiles/01001B300B9BE000/README.md` (`env DM_NVN_CPU_TEX2D_FIRST_USE=1` / `android.tsv` / the uncompressed-2D glyph-atlas reason, the same row Rune Factory 5's README documents), two bullets under `## Open` (the row is not yet verified on the device; the intermittent `CRASH sig=11 addr=0x8` at 26 s), and the durable lesson prepended to `$NX2A_HOME/agent/workspace/knowledge/local-cases.md`: "UI drawn, every glyph blank" is the CPU-filled uncompressed 2D texture class, the discriminator is the `nvn format` first-use list being all `0x42`/`0x44` plus one 3D `0x25`, and the repair is the profile's `env DM_NVN_CPU_TEX2D_FIRST_USE=1` row proven with `DM_VK_LOG_UPLOADS=1` - no dependence on this title's console packages or its engine.
- [ ] 6. Only if item 3 shows the atlas is flushed before its first use and some text still does not draw: port the Metal path's `nvn_flushed` parity rule into `cpu_content_tex()` in `nxnative/dm/android/gfx_vk_tex.c` (a texture the game flushed is CPU-written even when the switch is off) - verify: the remaining glyphs draw with `DM_NVN_CPU_TEX2D_FIRST_USE` off, and STAR OCEAN's and Rune Factory 5's text still draws with it on.
  - status: **not reached, do not do it now.** It is triggered only by item 3's evidence: a `[nvn] TEXINFO init ... target=0 format=... flags=... pool=...` line for the atlas whose pool flags have no `0x1` (CPU-accessible) and which shows the game flushing the storage before its first use, while some glyphs still do not draw. Without that line the switch alone is the fix and `gfx_vk_tex.c` is not touched.

## Upstream search
- 2026-11-30 searched the knowledge base (`tools/memory_search.py`) across the case, doc, issue and PR corpora (keywords: shader split failed too few shaders found; shader split found no shaders in main or the RomFS; Diablo III Blizzard CPK SNO shader control section; d3cpk D3 control section zlib stream): the answer is `references/shader-split.md` - "the split found no shaders is nearly always a container format nobody read yet" - and its format table has no row for Blizzard's console packages, so no reader for this format exists in this fork.
- 2026-11-30 searched the player's own cases: 010083100B5CA000 (Sky Force Anniversary) is the only solved shader-split case and it is a Unity 2017.4 type-tree fix (upstream #431), a different shape; the newest `local-cases.md` lesson describes that Unity fix and does not cover this container.
- 2026-11-30 queried GitHub through `tools/upstream_pr.py` (queries: `d3cpk Blizzard CPK shaders`, `d3cpk` on `seedds/nxnative`, `Diablo III shader split CPK`, all with `--include-issues`): the requests reached GitHub and returned nothing - no upstream PR or issue for this reader. The reference tree that has it is named by the profile itself (`dm/gfx/tools/d3cpk.py`), so the format is documented there rather than in a pull request this fork can cite.
- 2026-11-30 (runtime, no text) searched the knowledge base across the case, doc, issue and PR corpora (keywords: shared font glyph missing, text not drawn; game's own fonts blank glyphs texture atlas; the CPU-filled glyph atlas is never uploaded on the Vulkan backend): the answer is `references/runtime-symptoms.md:41` - "The UI is drawn but its text is not" - whose first cause and first move are the CPU-filled atlas and `DM_NVN_CPU_TEX2D_FIRST_USE=1`; `references/runtime-symptoms.md:110` and `references/device-findings.md` (this product's own findings) record the same case solved on the phone for STAR OCEAN THE SECOND STORY R, `case-index.tsv:425`, whose file is `nxnative/dm/android/gfx_vk_tex.c` and whose switch is `DM_NVN_CPU_TEX2D_FIRST_USE`. The shared-font section of `device-findings.md` ("The shared fonts") was read and ruled out: this title's text is its own, `hle_sdk16.c:64`.
- 2026-11-30 this phone's own profiles, which are the closest thing to a fix: `profiles/01002F7013224000/android.tsv` (Rune Factory 5) and `profiles/010056B015FE8000/android.tsv` (NieR:Automata) already set `env	DM_NVN_CPU_TEX2D_FIRST_USE=1`, and Rune Factory 5's README documents the row. So the fix is a profile row already proven on this device, not something to write.
- 2026-11-30 queried GitHub through `tools/upstream_pr.py` (queries: `CPU-filled 2D texture first use upload, glyph atlas missing text`, `DM_NVN_CPU_TEX2D_FIRST_USE`, `no text drawn uncompressed texture cpu filled first use`, all with `--include-issues`): GitHub answered; the first two returned nothing, the third returned unrelated texture cases (Ocarina of Time's GPU hang, Hades II's movie textures). No upstream PR is needed - the switch is already in this tree (`gfx_vk_tex.c:617`) and registered as a profile setting (`dm/settings.tsv:100`).
- 2026-11-30 `references/device-findings.md` (this line's own findings) also records that the Metal path's second rule for a *flushed* texture (`nvn_flushed`) has no Vulkan counterpart in this checkout; that is item 6 of the plan, kept conditional on item 3's measurement.

## Timeline
- 2026-11-30 18:47 Opened the case file for build 25371fee-19dc-4bf2-a8aa-5975f8cca3db (FAILED at stage 6/9 `shader split`, 0 shaders of the profile's 1,324, no artifact).
- 2026-11-30 18:52 Read the build log: decompress, extract, DLC and rewrite all complete; the only fatal line is `[RED] the shader split found no shaders in main or the RomFS`, exit 1.
- 2026-11-30 18:55 Found the RomFS is nothing but `CPKs/*.cpk` + `Update/CPKs/*.cpk`, all starting `D4 C3 B2 A1` version 7 - not CRI CPK, so `cpk_jobs()` skips every one of them.
- 2026-11-30 18:58 The shipped profile names the missing reader (`dm/gfx/tools/d3cpk.py`, `d3cpk_shaders`) and documents the format; neither the file nor the function, nor `'#D3@'` in `SINGLE_STAGE`, exists in this tree.
- 2026-11-30 19:02 Decoded `/CPKs/ClientCommon.cpk@0x1478f23` by hand (u32 37,804 / u16 3,215 / zlib -> 0xDEADBEEF record with the control section at 0x4f54) and scanned the package: 57,947 entries, 3,754 control sections, 848 of the profile's 860 entry offsets - the container is readable, only the reader is missing.
- 2026-11-30 19:05 Searched GitHub (nothing for this format) and wrote the four-step plan; awaiting the player's approval. No code changed.
- 2026-11-30 19:08 Player approved; fix phase started. Originals of `shader_split.py` copied into `orig/`.
- 2026-11-30 19:10 Wrote `d3cpk.py` (record scan by header + exact decoded length, 4 MB windows, `read` / `files` / `records`) and verified it on ClientCommon: `0x1478f23` → 37,804 bytes, 3,528 control magics, 21 MB peak RSS.
- 2026-11-30 19:11 All 37 packages in 8 forked children: 0 errors, 393,948 files, 4,796 control magics, 28 s. One bug found and fixed first (`max_length` negative on a 4-byte record in `Act2.cpk`).
- 2026-11-30 19:12 Added `d3cpk_jobs` / `d3_program` / `d3cpk_shaders`, the `scan_file` branch and the `main()` wiring, and `'#D3@'` to `SINGLE_STAGE`. Found that the profile's records are not all SNO files, so the reader keeps every record and filters on the control section.
- 2026-11-30 19:13 Standalone split of the real RomFS: `shaders: 1324 (pixel 762, vertex 562)` in 25.8 s; all three tables' data rows byte-identical to the shipped profile's.
- 2026-11-30 19:14 The port itself (`porter.phone_cli port ... --experimental`): rc 0, 64 s, `shader split (0:28): 1,324 shaders`, `data pack (0:10): 49 files, 5.3 GB` at `ports/DiabloIiiEternalCollection-data`. Case closed as fixed; the game's next step is its first launch on the device.
- 2026-11-30 19:15-19:18 First launch of the pack. The player reports every font blank - no text in menus, notices or subtitles. Two run logs: `log.prev.txt` (DM_LANG=system, 33.8 s, no crash) and `log.txt` (DM_LANG=zh-Hans, 26.4 s, `CRASH sig=11 addr=0x8`).
- 2026-11-30 19:19 Triaged `log.txt` with `tools/log_triage.py`: 14 `[RED]` lines, all `nvnCommandBufferSetStencilCullCriteria`; 34 crash lines from line 254. Nothing red about fonts or textures.
- 2026-11-30 19:20 Grepped the font markers: no `shared font (...)` line, `nintendo_ext.ttf` (4,132 B) and `shared_cjk.ttf` (3,163,172 B) both present, the shared-font path never entered - and `hle_sdk16.c:64` says this title's text is its own. Decoded the run's eight first-use uploads (`log.txt:167-180`): DXT1/DXT5 and one 3D RGBA8, no uncompressed 2D texture - the documented discriminator for a glyph atlas that is never uploaded.
- 2026-11-30 19:21 Confirmed the switch exists here and is a profile setting (`gfx_vk_tex.c:617`, `dm/settings.tsv:100`), and that two of this phone's own profiles already set it. GitHub queried, nothing matching. Wrote the six-step plan; no code and no pack file changed yet - it waits for the player.
- 2026-11-30 19:23 Player confirmed the fix. Applied items 4 and 5: created `profiles/01001B300B9BE000/android.tsv` (parses as
  `AndroidProfile`: `status experimental`, `package org.nx2a.t01001b300b9be000`, `env DM_NVN_CPU_TEX2D_FIRST_USE=1`) and copied it
  into the pack's `profile/01001B300B9BE000/`, added the switch row and two `## Open` bullets to the profile's README, and prepended
  the durable lesson to `local-cases.md`.
- 2026-11-30 19:23 Item 1 prepared, not launched: `DM_NVN_CPU_TEX2D_FIRST_USE=1` and `DM_VK_LOG_UPLOADS=1` appended to the pack's
  `env.txt` (9 -> 11 rows; the host reads it with `env_file`, `front_android.c:1611`, so both switches take effect at the next launch).
  Originals under `orig/`, changed files under `files/`, `fix.md` updated. Items 2, 3 and 6 left open with what decides them;
  entry marked `open` - not `fixed`, because nothing was verified on the device.

## Case index row
```json
{"number": "case-01001B300B9BE000-d3cpk", "title": "fix(shader_split): read Blizzard's console packages ('D4 C3 B2 A1' v7) so Diablo III's 1,324 shaders are found",
 "symptom": "build", "game": "Diablo III: Eternal Collection", "ids": "01001B300B9BE000",
 "files": ["nxnative/dm/gfx/tools/d3cpk.py", "nxnative/dm/gfx/tools/shader_split.py"],
 "summary": "The shader split found 0 of the profile's 1,324 shaders because the RomFS is 37 Blizzard console packages (D4 C3 B2 A1, v7), not CRI CPKs; a reader that finds each file by its own {u32 decoded length, u16 stored length} + zlib record and scans the record for control sections (d3cpk.py, d3cpk_jobs/d3cpk_shaders, '#D3@' single-stage) reproduces the profile's tables exactly and the port produces its data pack."}
```
The runtime case of the same title (not yet device-verified - written when the fix was applied):
```json
{"number": "case-01001B300B9BE000-text-atlas", "title": "fix(profile): upload the CPU-filled uncompressed 2D glyph atlas so the text draws",
 "symptom": "missing", "game": "Diablo III: Eternal Collection", "ids": "01001B300B9BE000",
 "files": ["profiles/01001B300B9BE000/android.tsv", "profiles/01001B300B9BE000/README.md"],
 "summary": "The menus, frames, movies and sound draw but no glyph does: the game's own glyph atlas is a CPU-filled uncompressed 2D texture, which cpu_content_tex() uploads at first use only when it is block-compressed or 3D, so the profile's `env DM_NVN_CPU_TEX2D_FIRST_USE=1` row (proven with DM_VK_LOG_UPLOADS=1) makes the atlas upload; the switch is written, the launch that shows the text is still the player's."}
```
