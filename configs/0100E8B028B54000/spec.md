# 하늘의 궤적 the 2nd (the 2nd) (0100E8B028B54000) case file

## Current state
The plan was executed on 2026-11-24. Two of the three plan items are done and verified; the third
(the picture) did not work, and on 2026-11-24 (later) the real cause of the flat grey ground was
found: **the terrain is never drawn at all** - every instanced draw of the game (the terrain
tiles, the cliffs, the shore, the grass, the furniture) is an *indirect* draw whose
`instanceCount` the instance-culling compute shader wrote as **0**. What we see as "flat grey
ground" is the empty G-buffer behind the missing terrain, not a wrong terrain shader.

1. **The engine tree has the black-scene fix again** (the two builder getters, the ZCull no-op)
   and the two NVN entries of PR #411 this tree lacked (`nvnTextureBuilderGetDepthStencilMode`,
   `nvnCommandBufferSetControlMemoryCallbackEnabled`). The runtime was rebuilt from the tree
   (`files/runtimes/0100e8b028b54000/libdmplay.so`, Nov 24 12:04) and the headless run has no
   NVN red line any more.
2. **The fork's own `dm/android/` changes the 10:28 sync took out are back**
   (`crash_install()` after the Vulkan device was made, the chunked pool copy helper
   `chunk_span()`).
3. **The G-buffer's integer outputs are declared uint** (the profile's
   `shader_facts_manual.tsv`, upstream PR #411's rule) and the new bundle is in the pack - but
   **the picture is unchanged**: the terrain is already flat grey in the G-buffer's own colour
   target (pass 08 of the pass dump), so the rule is not this game's problem.
4. **The flat grey ground is the missing terrain** (found 2026-11-24, see the entry "The ground is
   flat grey because no instanced draw is drawn at all"): the game's indirect draws all carry
   `instances 0`, written by the culling compute shader `37727c65c9440244`
   (`/asset/nx/shader/instance_cull.nvn`). The fix (upstream PR #411's per-shader SPIR-V patch of
   that shader) is **not in this fork** and needs core work; the plan is written down, waiting for
   the player's approval.

The port builds, the game boots and runs, no crash, no black screen.

**On this phone (2026-11-30) the game does not build yet**: the first build attempt here stops at
stage 5/8, the shader split, with `[RED] the split shader tables differ from game profile
0100E8B028B54000's: shader_facts.tsv`. The game files are the right version (see the build entry
below): the profile's derived `shader_facts.tsv` is stale against its own `shader_facts_manual.tsv`
and only needs to be regenerated. The plan waits for the player's approval.

## Lifecycle
Current stage: 1 (it builds)
- [x] stage 0 - assets and identification: the base NSP, the update `1.0.3a` (`0100E8B028B54800`,
  22.5.0) and 27 DLC are recognised and the profile is the game's own (build log lines 5-6, 104-131;
  the profile's `game.tsv` registers update 1.0.3a = v1 with the build hashes)
- [ ] stage 1 - it builds: the build stops at 5/8, the shader split - the profile's `shader_facts.tsv`
  is stale (this case's open entry)
- [ ] stage 2 - it runs correctly: ran on the other phone (11340 shaders, boots, no crash), never
  built on this phone yet
- [ ] stage 3 - performance and stability: nothing measured on this phone
- [ ] stage 4 - the player confirms it is playable: not yet
- [ ] stage 5 - it can go upstream: the terrain's `instanceCount 0` and the flat grey G-buffer are
  still open (see the runtime entries)

## Build problems

### 2026-11-30 The build stops at the shader split: the profile's `shader_facts.tsv` is a stale derived table (43 rows against the split's 9,224) (status: pending approval) [stage 1]

Symptom:
The player pressed build and it failed after 217 s at stage 5/8 (shader split), with
`[RED] the split shader tables differ from game profile 0100E8B028B54000's: shader_facts.tsv
(game files not the versions the profile registers?)` (build `f36ba463-05ca-4393-ba0f-78f2d7d2daca`,
log line 186). Stages 1-4 (extract the update, extract the DLC, rewrite) succeeded.

Cause:
The guard at `nxnative/scripts/build_ipa_from_nsp.py:1437-1439` compares the **data rows** of the
three tables the split has just written in this build's own work folder against the profile's
copies, byte for byte, and stops on any difference. Two of the three are **byte-identical** here,
so the game files are exactly the version the profile registers:

| table | this build's split | the profile | verdict |
|---|---|---|---|
| `shader_map.tsv` | 11,341 data rows | 11,341 data rows | byte-identical |
| `shader_pairs.tsv` | 2,116 data rows | 2,116 data rows | byte-identical |
| `shader_facts.tsv` | **9,224 data rows** | **43 data rows** | different |

The one table that differs differs for a reason that has nothing to do with the game: the split's
9,224 rows are the 43 compute-shader answers it generates (`shader_split.py:2425`, one row per
compute shader: `local`/`shared`) **plus the 9,181 fragment-output rows it merges in from the
profile's own `shader_facts_manual.tsv`** (`shader_split.py:2438-2445`). The profile's
`shader_facts.tsv` holds only the 43 generated compute rows - all 43 keys present in the split's
table with the same JSON - and none of the manual rows. So the profile's `shader_facts.tsv` is a
**stale derived file**: it was generated before `shader_facts_manual.tsv` existed and was never
regenerated when the previous case wrote the manual table into the player's profile folder on
2026-11-24 (that case's step 2 re-ran the split with the *work dir's* profile, whose table was
written; the player's profile folder got `shader_facts_manual.tsv` only - see this file's
2026-11-24 entry, "What was done", and its note that the work dir's table had 32 rows).

The porters' message is therefore misleading for this case: it says "game files not the versions
the profile registers", but the game files are right and the profile's derived table is old.

What this is not:
* not the shader control-hash keys: `shader_map.tsv` - which is the key/control-hash/source table -
is byte-identical, so the same 11,340 shaders with the same `dm_ctl_sha16` were found in the same
files;
* not the game version: the build used the update `1.0.3a` (`0100E8B028B54800`), which is the
version the profile's `game.tsv` registers (`build v1 1.0.3a`), and the split's own log says the
same shader population as the other phone's build: `shaders: 11340 (compute 43, pixel 9181, vertex
2116)`;
* not a stale split: the tables were written by this build, 13:02, from this build's extracted
files.

Proposed fix:
**Keep the profile's tables; regenerate the one derived table.** `shader_map.tsv`,
`shader_pairs.tsv`, `game.tsv` and `shader_facts_manual.tsv` stay as they are - they are correct
and they are the other phone's verified work. Only `shader_facts.tsv` is replaced by the split's
own output for this build, which is by construction the same file the guard wants (it is the table
`shader_split.py` writes into the package and the profile when the profile is provisional). Nothing
is deleted: the old 43-row table is kept beside it.

A second consequence worth saying out loud: the translator reads its answers from the **profile's**
table (`dmsh_facts.py` -> `dm/games/<id>/shader_facts.tsv`), so with the stale table every pixel
shader's fragment outputs would be answered with the float default - i.e. the 2026-11-24 G-buffer
rule ("every pixel shader declares outputs 1-3 `uint`", 9,181 rows) would silently be dropped in
this phone's bundle. Regenerating the table keeps that rule. The picture itself should not change
from the regeneration: the rule was already in the table the split merged, and the previous case
measured that it does not fix the flat grey ground.

Evidence:
* The comparison (made from the files this build left behind; the failed split's tables survive in
  `$NX2A_HOME/../work/0100E8B028B54000_build/shader/pkg.partial/tables/`, because the guard raises
  before the temporary folder is removed):
  `shader_map.tsv` 11,341 vs 11,341, byte-identical; `shader_pairs.tsv` 2,116 vs 2,116,
  byte-identical; `shader_facts.tsv` 9,224 vs 43, 0 identical lines (the sets are nested, not
  interleaved).
* All 43 profile keys are in the split's table and their JSON is equal (`1512d580b90c45c3
  {"local":[8,8,1],"shared":0}` and so on): the 43 are exactly the split's own compute answers.
* The 9,181 extra rows are exactly the profile's `shader_facts_manual.tsv` (9,181 data rows, all of
  them `{"fout":{"1":"uint","2":"uint","3":"uint"}}`); for every one of them the split's row
  equals the manual row.
* The split's own log, `$NX2A_HOME/../work/0100E8B028B54000_build/logs/shader_split.log:6`:
  `shaders: 11340 (compute 43, pixel 9181, vertex 2116); sources asset 11322, main 18; compute
  shader answers 9224 rows; variation pairs 2116` - 9,224 is the number the guard then compares
  against the profile's 43.
* The guard itself: `nxnative/scripts/build_ipa_from_nsp.py:1437-1439` ("Only data rows are
  compared", one message per differing table).

Plan:
- [ ] 1. Keep the stale table: copy `$NX2A_HOME/profiles/0100E8B028B54000/shader_facts.tsv` to
      `$NX2A_HOME/profiles/0100E8B028B54000/shader_facts.tsv.stale-43rows.bak` - verify: the copy
      exists and has 43 data rows.
- [ ] 2. Replace `$NX2A_HOME/profiles/0100E8B028B54000/shader_facts.tsv` with this build's split
      output, `$NX2A_HOME/../work/0100E8B028B54000_build/shader/pkg.partial/tables/shader_facts.tsv`
      (leave `shader_map.tsv`, `shader_pairs.tsv`, `shader_facts_manual.tsv` and `game.tsv`
      untouched) - verify: the new table has 9,224 data rows, contains all 43 compute keys with
      unchanged JSON, and its 9,181 `fout` rows equal `shader_facts_manual.tsv`'s rows.
- [ ] 3. Press build again (or `python3 -m porter port <the game folder>`) - verify: stage 5/8
      ends with `shader split 11,340 shaders` and no `[RED] ... differ ...` line, and the build
      goes on to stage 6/8 (the shader bundle).
- [ ] 4. If the same stop comes back (a profile copied in from another phone, or a
      `shader_facts_manual.tsv` edited later), make the porter repair a stale derived table instead
      of stopping: in `split_shaders` (`nxnative/scripts/build_ipa_from_nsp.py:1437`), when
      `shader_facts.tsv` is the only differing table **and** every profile data row is present and
      unchanged in the split's table **and** the extra keys are exactly `shader_facts_manual.tsv`'s
      keys, write the split's table into the profile with a note line instead of raising - verify:
      the same build passes and prints the note; a game whose `shader_map.tsv` or `shader_pairs.tsv`
      differs still stops with the same message.

Answers to the two questions the player asked:
* **Can the profile's tables be kept?** Yes - kept, not removed. Two of the three are
  byte-identical to what this build's split writes, and the third is regenerated from this build's
  own split plus the profile's own hand-written answers. Nothing of the other phone's work is lost,
  and the old file is kept as a `.bak`.
* **Are the player's game files the right version for this profile?** Yes. The profile registers
  the base `0100E8B028B54000` with update `1.0.3a` (`0100E8B028B54800`, 22.5.0), the build extracted
  exactly that update, and the split found the same 11,340 shaders with the same control hashes and
  the same vertex/pixel pairs as the profile's tables. The `[22.1.0]` in the base NSP's file name is
  the base game's own version; the game plays on its update, which the player has.

## Runtime problems

### 2026-11-23 The 3D scene is black: the tone map reads an exposure texture that nothing ever wrote (status: fixed)

Symptom:
The game world is black; the menus and the HUD are visible. The port runs the game at 30 fps
without a crash (log.txt: "[nvn] on-screen up to frame 1200: 300 frames", "[vk] replay up to
present 1200: draws 940537, skipped (no program 0, no target 0, no pipeline 0)").

Cause:
The host does not implement `nvnTextureBuilderGetMemoryPool` / `nvnTextureBuilderGetMemoryOffset`,
so the game cannot make a second texture object share the storage of the first one. The game's
tone-mapping chain therefore ends in a texture that no shader ever writes:

* `post_tonemap_update.nvn` (compute, key fb82100b5ea0134b) writes the exposure value into a
  storage image (reflection: two `img`/`storage` bindings, image slot 1, one declared r32ui and
  one with an unknown format).
* `post_tonemap.nvn` (pixel, key 73cccf51df0d8d6a) samples *another* texture object over the
  same storage (reflection: `tex`/`sampled`, texture slot 132, the sampler taken from the texture
  handle) and uses its value in the tone map:
  `result.x = fmod(out.x, exposure)` (SPIR-V `OpFRem` with the fetched 1x1 texel as the divisor).
* Because the two objects do not share the storage, the sampled object stays empty. The pass
  dump shows it as a 1x1 texture that was never GPU-written (its content is zeros), and
  `fmod(colour, 0)` is NaN, so the tone map writes NaN into the scene target: everything drawn
  after the tone map is black. The HUD is drawn later and does not use the exposure, so it
  stays visible - exactly the symptom the player reports.
* The host says so itself, once, in the log:
  `[RED] NVN unimplemented function called: nvnTextureBuilderGetMemoryPool (x0=0x6f0e85a9c8 x1=0x80 x2=0x10)`
  (log.txt line 170, 2911.049 s - at the start of the run, before the first scene frame).
  The same upstream case is "the scene was black" in Trails in the Sky 1st Chapter
  (upstream PR #411): "the game makes a second texture on a texture's storage from
  nvnTextureBuilderGetMemoryPool / GetMemoryOffset ... with no pool the second texture was not
  known to share the first one's storage, the lighting read volumes nothing had written, and the
  whole scene was black."

Proposed fix:
Implement the two missing NVN getters in the shared core, exactly as upstream PR #411 does, in
`$NX2A_REPO/nxnative/dm/gfx/nvn/hle_nvn.c` next to `nvnTextureBuilderSetStorage` (line 317):

```c
// The storage a builder was given: the game makes a second texture on a texture's storage from these (one object to write as an image, one to sample).
// With no pool the second texture was not known to share the first one's storage, and the sampler read what nothing had written (this game: the tone map's
// exposure texture, so fmod(colour, 0) = NaN and the whole scene went black). The header's prototype returns the pool by value, which no caller can use;
// the pointer goes back in x0, as nvnTextureGetMemoryPool's does.
NVN_NOPROTO(nvnTextureBuilderGetMemoryPool, NVNmemoryPool *, const NVNtextureBuilder *b) { return (NVNmemoryPool *)((const tex_builder_t *)b)->pool; }
NVN(nvnTextureBuilderGetMemoryOffset, ptrdiff_t, const NVNtextureBuilder *b) { return (ptrdiff_t)((const tex_builder_t *)b)->off; }
```

Optional, from the same upstream PR (it only silences a red line; the host does no ZCull):
```c
NVN_NOPROTO(nvnCommandBufferSetZCullZF32CompressionEnable, void, NVNcommandBuffer *c, uint32_t on) { (void)c; (void)on; }
```

The change is a core rule, not a per-game hack: it returns what the game itself set with
`nvnTextureBuilderSetStorage`, so no other game can change behaviour. It needs no profile row.
This fork does **not** have it yet (see Evidence), although the knowledge base's index marks
upstream #411 as "in this fork: yes" - the index is right about the PR, not about this hunk.

Evidence:
* log.txt line 170: `[RED] NVN unimplemented function called: nvnTextureBuilderGetMemoryPool
  (x0=0x6f0e85a9c8 x1=0x80 x2=0x10)`; line 127: `nvnTextureBuilderGetDepthStencilMode`
  (also unimplemented, harmless here); line 99: `nvnCommandBufferSetZCullZF32CompressionEnable`.
  The unimplemented stub returns 0 (hle_nvn.c:58-62), so the game gets "no pool, offset 0".
* The getters are declared (nxnative/dm/gfx/nvn/nvn_protos.h:164-165) but there is no
  implementation in the fork: `grep -rn "TextureBuilderGetMemoryPool" $NX2A_REPO/nxnative` finds
  only the prototype, and the same in the upstream checkout
  `$NX2A_WORK/up/nx2androidX-android/nxnative/dm/gfx/nvn/hle_nvn.c`. The function name is in the
  guest's name table (names.txt:185), so adding the implementation is all it takes
  (hle_nvn.c:63-74 registers an implementation by name; nvn_init_slots, line 85-99).
* The shader chain (from the split tables, `$NX2A_WORK/0100E8B028B54000_build/shader/tables2/shader_map.tsv`
  and the bundle's own reflection):
  - `post_tonemap.nvn` = pixel key 73cccf51df0d8d6a: `tex`/`sampled` at texture slot 132 with
    `samp=tex`, and `tex`/`sampled` at slot 128 with `samp=slot 1` (the 1600x900 scene).
    Its SPIR-V fetches the slot-132 texture with `OpImageFetch` and uses the fetched `.x` as the
    divisor of `OpFRem(out.x, exposure)`, `OpFRem(out.y, exposure)`, `OpFRem(out.z, exposure)`.
  - `post_tonemap_update.nvn` = compute key fb82100b5ea0134b: two `img`/`storage` bindings on
    image slot 1 (one declared r32ui, one unknown format) - this is the object that writes the
    exposure.
  - `post_tonemap_histogram.nvn` (compute 938ada1f8e30b97f) and `post_tonemap_clear.nvn`
    (compute dadb084f9cbd61d4) fill the histogram; `post_tonemap_lum.nvn` (pixel 0118c1b06b78e0db)
    samples the scene at slot 128.
* The pass dump (the `pass_NN.ppm` files in the data pack, 2026-11-22) shows where the picture
  dies: passes 0-30 are non-black (the scene at 1600x900 is 96.9 % non-black in pass 08), the
  first all-black pass is 31 (1600x900) and everything after it stays black until the HUD pass
  53 (1920x1080, 12.1 % non-black). The first black pass is the tone map's output target.
* The sampled 1x1 texture in the tone map was never written by the GPU ("gpu-written 0" in the
  pass-36 trace of the earlier session) - while the compute shader writes a *different* object.
  If they were the same object the host would have marked it GPU-written
  (`im->gpu_w = 1`, gfx_vk_exec_descriptors.inc, tex_desc_for, storage case).
* The earlier hypothesis "the textures are never uploaded from the CPU" is dead: the only
  "[nvn] texture ... is CPU-written" line is printed for textures of 16 MB and up
  (hle_nvn.c, ft_log), so a 1x1 texture never appears there. The texture in question is written by
  a compute shader, not by the CPU.
* The "the sampler is not registered (dummy)" detail from the earlier session is a red herring:
  a 1x1 texture needs no filtering, and the dummy sampler returns the texel. What the sampler
  read was zeros - the value, not the sampler.

How to verify after the fix:
1. Rebuild the runtime (`porter` rebuild of the player runtime) and run the game.
2. The log must no longer contain `[RED] NVN unimplemented function called: nvnTextureBuilderGetMemoryPool`.
3. The 3D scene must be visible in the window (the player checks; the frame shots in
   `DM_VK_SHOT_DIR` show the scene).
4. With `DM_VK_PASSDUMP=1` the first black pass must be gone: the pass that the tone map writes
   (pass 31/36 depending on the run) must be non-black, and the window pass must carry the scene,
   not only the HUD.
5. If the scene is still black after this fix, the next measurement is the storage write itself:
   the exposure image is a 1x1 RG32F and only gets `VK_IMAGE_USAGE_STORAGE_BIT` when the
   texture carries `NVN_TEXTURE_FLAGS_IMAGE` and the device reports
   `VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT` for it (gfx_vk_tex.c:241) - a format the driver may not
   support for storage. Then `DM_VK_BIND_DUMP=73cccf51df0d8d6a:1` (gfx_vk_exec_descriptors.inc)
   writes the sampled texture's storage so its content can be read directly.

Fix applied (2026-11-23):
* `nxnative/dm/gfx/nvn/hle_nvn.c:322-323` - `nvnTextureBuilderGetMemoryPool` /
  `nvnTextureBuilderGetMemoryOffset` (the builder's own pool and offset, as
  `nvnTextureBuilderSetStorage` set them);
  `nxnative/dm/gfx/nvn/hle_nvn.c:750` - `nvnCommandBufferSetZCullZF32CompressionEnable` as a no-op.
  The backup of the file before the change is `$TMPDIR/mine/0100E8B028B54000/hle_nvn.c.bak`;
  the diff against it is exactly the three lines above and nothing else.
* The runtime was rebuilt after the change: `files/runtimes/0100e8b028b54000/libdmplay.so`
  (15:04), and the binary holds the new code (`nvnTextureBuilderGetMemoryPool`,
  `nvnTextureBuilderGetMemoryOffset`, `nvnCommandBufferSetZCullZF32CompressionEnable`).
  A headless host built from the same tree (`$TMPDIR/host_2nd/dmhost`) was used for the
  verification runs, so the verification is the same code as the shipped runtime.

Verification (2026-11-23, headless run `$TMPDIR/2nd-run/run8.log`, Turnip 27.0.0 on the
Adreno 750, `DM_KEYS="8:A,30:A,40:A,50:A"` to leave the title screen and continue the save,
`DM_VK_SHOT=3600,4800,6000,7200`, `DM_VK_PASSDUMP=6000`, `DM_VK_BIND_DUMP=73cccf51df0d8d6a:1`):
* The log has **no** `[RED] NVN unimplemented function called: nvnTextureBuilderGetMemoryPool`
  (the only NVN red line left is the harmless `nvnTextureBuilderGetDepthStencilMode`), and no
  `nvnCommandBufferSetZCullZF32CompressionEnable` red line (the NVN init stats now list
  `CommandBufferSetZCullZF32CompressionEnable=1` as an implemented function).
* The frame shots show the game: the title screen (frame 1200, `$TMPDIR/2nd-run/shots5/frame_001200.ppm`)
  and then the 3D world in-game (frames 3600 / 4800 / 6000 / 7200, `$TMPDIR/2nd-run/shots8/`): the character, the
  sea, the ice cliffs, the sky, the minimap and the HUD. The frames are not black: mean
  151/158/159, 0.1% black pixels (the HUD-only frame of the broken build was 87.9% black).
* The pass dump of the in-game frame (present 6000, 57 passes, `pass_00.ppm` ...
  `pass_53.ppm`) has **no all-black pass** in the tone map chain: the first all-black pass of
  the old dump (pass 31, the tone map's own target) is now 140.4/145.4/145.9 with 0% black
  pixels, the mip chain (34-44) and the glow/fxaa chain (45-47) are non-black, and the window
  pass (48, 1920x1080) carries the scene (162.9/166.2/166.0). The only black passes left are
  the depth targets (49, 50, 52) and one 1600x900 clear (06) - the same ones that were black
  in the broken dump.
* The `DM_VK_BIND_DUMP` file (`bind_73cccf51df0d8d6a_b1_1x1_f16_s283.bin`, 512 bytes) is all
  zeros, but that is **not** a failure: the bind dump writes the texture's CPU-side pool
  memory (`t->mem`, gfx_vk_exec_descriptors.inc:161-172), and the exposure is written by a
  compute shader into the GPU image, which never reaches that memory. The picture and the
  pass dump are the evidence that the exposure now arrives.

Player headline: 已修复：3D 场景恢复显示
Player cause: 宿主缺 nvnTextureBuilderGetMemoryPool / GetMemoryOffset，游戏没法把第二个纹理对象放在计算着色器写入的那块存储上；补上后曝光值纹理有内容了，着色器的 fmod(颜色, 曝光) 不再得到 NaN。
Player fix: 已在 nxnative/dm/gfx/nvn/hle_nvn.c 补上这两个 getter（并加 nvnCommandBufferSetZCullZF32CompressionEnable 空实现），重编运行时后重跑：日志里不再有 nvnTextureBuilderGetMemoryPool 未实现提示，画面里角色、海面、冰崖、小地图全部正常显示。

### 2026-11-24 The upstream sync took the black-scene fix out of the engine tree again (status: fixed)

Symptom:
No symptom today - the compiled runtime still carries the fix. The symptom is a *latent* one: the
next runtime rebuild (or the next upstream sync's rebuild) produces a runtime without
`nvnTextureBuilderGetMemoryPool` / `nvnTextureBuilderGetMemoryOffset`, and the 3D scene goes black
again (the tone map's exposure texture stays empty, `fmod(colour, 0)` = NaN, everything from the
tone map on is black, the HUD stays).

Cause:
`$NX2A_REPO/nxnative/dm/gfx/nvn/hle_nvn.c` (2911 lines, mtime Nov 24 10:28) has no
`nvnTextureBuilderGetMemoryPool` and no `nvnTextureBuilderGetMemoryOffset` any more: the whole
`dm/` tree was replaced by the upstream sync of 2026-11-24 10:28. The prototypes are still there
(`dm/gfx/nvn/nvn_protos.h:164-165`), so only the implementation is missing. The same sync also
wiped the `dm/android/` directory (all files mtime Nov 24 10:28): the fork's own changes there
(the `crash_install()` after the device is created, the chunked pool copy helper) are gone too.

Proposed fix:
Re-apply the three lines to `nxnative/dm/gfx/nvn/hle_nvn.c` (next to `nvnTextureBuilderSetStorage`):
the two getters (the builder's own pool and offset, as `nvnTextureBuilderSetStorage` set them) and
the `nvnCommandBufferSetZCullZF32CompressionEnable` no-op. Same code as the case repo's commit
37d903d1 ("fix(nvn): a texture builder tells which storage it was given"). Also add the two NVN
entries upstream PR #411 has and this tree still lacks (see the next entry). Then rebuild the
runtime (`python3 -m porter rebuild-runtime <pack> --jobs N`) and check that the rebuilt binary
still holds the three symbols.

Evidence:
* `grep -n "TextureBuilderGetMemoryPool" $NX2A_REPO/nxnative/dm/gfx/nvn/hle_nvn.c` -> nothing
  (only `nvnTextureViewGetDepthStencilMode` / `nvnTextureGetDepthStencilMode` at 2515 / 2533).
* The runtime binary of Nov 23 15:04 still has the fix: the game's log of 2026-11-24 11:36 has no
  `[RED] NVN unimplemented function called: nvnTextureBuilderGetMemoryPool` any more, and the
  NVN init stats list `CommandBufferSetZCullZF32CompressionEnable=1`.
* `ls -la $NX2A_REPO/nxnative/dm/android/` -> every file Nov 24 10:28 (the whole directory was
  replaced).

Fix applied (2026-11-24):
* `nxnative/dm/gfx/nvn/hle_nvn.c:322-323` - `nvnTextureBuilderGetMemoryPool` /
  `nvnTextureBuilderGetMemoryOffset` (the builder's own pool and offset, as
  `nvnTextureBuilderSetStorage` set them);
  `nxnative/dm/gfx/nvn/hle_nvn.c:752` - `nvnCommandBufferSetZCullZF32CompressionEnable` as a no-op.
  The backup of the file before the change is
  `$TMPDIR/mine/0100E8B028B54000/fix-2026-11-24/hle_nvn.c.bak`; the diff against it is exactly
  those three lines.
* The runtime was rebuilt from the tree: `python3 -m porter rebuild-runtime
  /data/user/0/com.nx.android/files/ports/The2nd-data --jobs 8` ("compiled 204 sources, 0 failed"),
  and `files/runtimes/0100e8b028b54000/libdmplay.so` is the new one (Nov 24 12:04).
* The headless verification (Turnip, `run_2nd_lib2.sh` with a host built from the same tree) has
  **no** `[RED] NVN unimplemented function called: nvnTextureBuilderGetMemoryPool` any more, and no
  `nvnTextureBuilderGetDepthStencilMode` red line either (that one is fixed as well, see below).
  (`strings` on the .so cannot prove it: the names are in the host's own name table, so they are in
  every build. The log's red lines are the proof.)

### 2026-11-24 The ground is flat grey and the sky is washed out: the G-buffer's integer outputs are declared float (status: not fixed)

Symptom:
The 3D world is drawn (character, sea, minimap, HUD correct), but the terrain, the cliffs and
the shore are a **flat light grey** and the sky is **washed out**. The frame of the fresh headless
run (`nx2a/tmpwork/shots9/frame_003600.ppm`, Turnip 27.0.0 on the Adreno 750, `DM_KEYS=8:A,
30:A,40:A,50:A`) shows exactly that: the character is textured and lit, the sea has waves, the
land is one flat grey tone.

Cause:
The engine's G-buffer has **integer** colour targets and the translator declared every fragment
output float. The host's own log of the same run names the targets (the numbers are Vulkan
formats):
```
run11.log:152  [vk] target 1600x900 format 41  (format-listed)   = VK_FORMAT_R8G8B8A8_UINT
run11.log:153  [vk] target 1600x900 format 81  (format-listed)   = VK_FORMAT_R16G16_UINT
run11.log:154  [vk] target 1600x900 format 41  (format-listed)   = VK_FORMAT_R8G8B8A8_UINT
run11.log:156  [vk] target 1600x900 format 122 (format-listed)   = VK_FORMAT_B10G11R11_UFLOAT_PACK32
```
That is the same G-buffer as upstream PR #411 describes for the 1st Chapter
"(B10G11R11F, RGBA8UI, RGBA8UI, RG16UI)": output 0 is the HDR colour, outputs 1 to 3 are integer
targets. The 2nd's translation answer table (`work/0100E8B028B54000_build/profile/
0100E8B028B54000/shader_facts.tsv`) has **no `fout` row at all** (only `local` and `shared`), and
the translator's default for an unknown fragment output is float
(`dm/gfx/tools/dmsh_xlate/Program.cs:112-117`: `fout` -> `AttributeType`, float by default). A float
output into an integer attachment is undefined in Vulkan and gives zeros on Turnip, so the
deferred lighting reads an empty G-buffer: the land and the sky get the ambient only - flat grey.

Proposed fix:
The same fix as upstream PR #411 part 1b, in this fork's own way (the fork's translator already
answers the query):
1. Write `shader_facts_manual.tsv` into the 2nd's profile folder
   (`work/0100E8B028B54000_build/profile/0100E8B028B54000/`, and in the player's profile folder
   `$NX2A_HOME/profiles/0100E8B028B54000/` so a later port keeps it): one row per **pixel**
   shader key of `shader_map.tsv`:
   `000be006137aaa24<TAB>{"fout":{"1":"uint","2":"uint","3":"uint"}}`
   (upstream's rule for the 1st Chapter: "every pixel shader declares outputs 1 to 3 unsigned; a
   shader that does not write them is not changed by the row"). The row format is the one
   `dm/gfx/tools/shader_split.py:2161-2165` merges over the generated facts, and the fact name is
   the one `dmsh_facts.py` and `Program.cs:114` use.
2. Re-run the shader stage so the table and the bundle are rebuilt (the profile folder is
   `work/0100E8B028B54000_build/profile/0100E8B028B54000/`, the package folder is
   `work/0100E8B028B54000_build/shader/pkg/`):
   ```
   cd $NX2A_REPO/nxnative
   DM_GAME=0100E8B028B54000 DM_GAMES_DIR=/data/user/0/com.nx.android/files/work/0100E8B028B54000_build/profile \
     python3 dm/gfx/tools/shader_split.py \
       /data/user/0/com.nx.android/files/work/0100E8B028B54000_build/extract/v1/RomFS \
       /data/user/0/com.nx.android/files/work/0100E8B028B54000_build/extract/v1/ExeFS/main \
       /data/user/0/com.nx.android/files/work/0100E8B028B54000_build/shader/pkg \
       <profile>/shader_map.tsv <profile>/shader_facts.tsv <profile>/shader_pairs.tsv
   DM_GAME=0100E8B028B54000 DM_GAMES_DIR=<...>/profile \
     python3 dm/android/tools/shader_vk.py <...>/shader/pkg <...>/shaders.dmsv --jobs N
   ```
   (`shader_split.py` merges the profile's `shader_facts_manual.tsv` over the generated facts -
   line 2161; the translation is the fork's own translator, `dm/gfx/tools/dmsh_xlate_bin`.)
3. Put the new bundle into the data pack (`ports/The2nd-data/shaders.dmsv`). The host loads the
   bundle from the pack, so **no runtime rebuild is needed for this one** (the pipeline cache is
   keyed by the shader chain and is rebuilt by itself).
4. If the picture breaks somewhere else (a shader that really writes a float into output 1), narrow
   the rule: the host can name the shaders that need it - a small diagnostic in the pipeline
   creation (the colour target's format is known there, and the shader's output types are in its
   reflection): "[RED] shader %016llx: output %d is float, the target is integer".

Evidence:
* The targets above: `run11.log:145-157` (`/data/user/0/com.nx.android/files/tmp/2nd-run/run11.log`,
  a headless run on Turnip 27.0.0; the Vulkan format numbers come from
  `dm/third_party/vulkan-headers/include/vulkan/vulkan_core.h`: 41 = R8G8B8A8_UINT,
  81 = R16G16_UINT, 122 = B10G11R11_UFLOAT_PACK32).
* `work/0100E8B028B54000_build/profile/0100E8B028B54000/shader_facts.tsv` - 32 rows, all of them
  `{"local": ..., "shared": ...}`, no `fout`.
* The fork's translator supports the fact: `dm/gfx/tools/dmsh_xlate/Program.cs:108,112-117`
  (`Attr("uint") -> AttributeType.Uint`) and the fact reaches it through
  `dmsh_build.py:101` / `shader_vk.py:32` (`FACTS`).
* Upstream's own table for the 1st Chapter (fetched 2026-11-24 from
  `raw.githubusercontent.com/G0zsilva/nx2android/feat/trails-in-the-sky-1st-chapter/nxnative/dm/
  games/01002C9022770000/shader_facts_manual.tsv`): one row per pixel shader with
  `{"fout":{"1":"uint","2":"uint","3":"uint"}}`, and the header explains the G-buffer above.
* The picture: `nx2a/tmpwork/shots9/frame_003600.png` (character and sea right, land flat grey).

What was done (2026-11-24) and what it showed:
* The profile's `shader_facts_manual.tsv` was written (one row per **pixel** shader key of
  `shader_map.tsv`, 9181 rows: `{"fout":{"1":"uint","2":"uint","3":"uint"}}`), in the work dir's
  profile folder and in the player's profile folder
  (`$NX2A_HOME/profiles/0100E8B028B54000/shader_facts_manual.tsv`).
* The shader stage was re-run and the new bundle went into the data pack
  (`ports/The2nd-data/shaders.dmsv`, the old one is kept as `shaders.dmsv.bak`).
  The rule really reached the shaders: in the new bundle **8981 of the 9181 pixel shaders** declare
  their outputs 1 to 3 as `int` (uint) where the old bundle declared them `float`
  (read out of the SPIR-V of both bundles, output location -> type).
* **The picture did not change at all.** The in-game frame of the new build
  (`tmp/2nd-run/shots11/frame_003600.ppm`) has the same colour histogram as the old one
  (ground region: mean 146.5/144.7/141.8 and 1805 distinct colours, before 146.5/144.7/141.8 and
  1803; the sky is the same too). The picture was also taken with the pipeline caches deleted
  (`vk_pipeline_cache.bin`, `vk_pipelines.bin`), so it is not a stale-cache artefact.
* **Where the flat grey really comes from:** the pass dump of the in-game frame (present 3600,
  `DM_VK_PASSDUMP=3600`, 54 passes) shows that the terrain is **already flat grey in the G-buffer's
  own colour target** (pass 08, 1600x900, format 122 = B10G11R11_UFLOAT): the ground and the cliffs
  are one uniform grey there, while the character and the crates have their texture. So the terrain's
  own pixel shader writes the grey - it is not the deferred lighting that loses the G-buffer's
  integer targets, and the integer-output rule is not this game's problem.
  Pass 21 (1600x900 RG16F, values -100 .. 0.921) is the lighting pass, pass 46/47 the HDR chain,
  pass 48 the window (1920x1080).
* Conclusion: the rule is upstream's and is correct (a float output into a uint attachment is
  undefined), and it stays in the bundle - but **the flat grey ground and the washed-out sky have
  another cause**. (That cause was found later the same day: the terrain is **not drawn at all** -
  every indirect draw of the game has `instanceCount 0`, written by the culling compute shader;
  see the entry "The ground is flat grey because no instanced draw is drawn at all".)

Two traps found while re-running the shader stage (they belong to the plan's command block):
* The translation must use **the phone's own translator**, `tools/dmsh_xlate/dmsh_xlate.dll`
  (`--xlate`), not the repository's prebuilt `dm/gfx/tools/dmsh_xlate_bin/dmsh_xlate.dll`: the
  prebuilt one fails on 4909 of the 11340 shaders with
  `KeyNotFoundException: Ryujinx.Graphics.Shader.StructuredIr.AstOperand`, and the bundle would
  have lost half the shaders.
* The translation must run with **`--capture <pack>/captured_shaders`**. The game builds one compute
  shader at run time (the control section it hands the host is not the file's), so the host asks for
  the key `ae4027f44fae34ef`, which no split can produce (the file's bytes hash to
  `61b2373911028f85`). Without the capture the bundle misses it and the log says
  `[RED] [vk] dispatch with no compute shader in the bundle: skipped`. With the capture (the file is
  in the pack since 2026-11-22) the bundle has all 11340 shaders and the red line is gone.

### 2026-11-24 The ground is flat grey because no instanced draw is drawn at all (status: pending approval)

Symptom:
The 3D world is drawn (character, sea, minimap, HUD correct), but the terrain, the cliffs and the
shore are **one flat light grey** and the sky is washed out. The picture is unchanged by every
fix tried so far (the NVN getters, the G-buffer's uint fragment outputs).

Cause:
**The terrain is not drawn at all.** Every instanced object of this game (the field tiles, the
cliff walls, the shore, the grass, the furniture) is drawn with an **indirect** draw whose
arguments are written by the instance-culling compute shader
`37727c65c9440244` (`/asset/nx/shader/instance_cull.nvn`, local size 1024, 45,056 bytes of
workgroup memory, dispatched 14x1x1 every frame). That shader writes **instanceCount = 0** into
every indirect draw's arguments, so every indirect draw of the game draws nothing. What is behind
the missing terrain is the empty G-buffer, which the deferred lighting turns into one flat grey
tone (the frame shot's ground region is a single uniform colour, 149/149/147, over hundreds of
samples, while the character and the sea are drawn normally).

This is the same cause as upstream PR #411's second cause for the sibling game (Trails in the Sky
1st Chapter, same engine, same shader file): "the translated shader zeroes an instance's
visibility after its occlusion loops whatever they found, so the indirect draws got 0 instances:
of 452 instances in a room 70 reached the loops, 68 found a visible texel, none survived, and the
furniture was missing." In the 2nd the instanced scenery *is* the ground, so the whole land is
missing and the G-buffer's clear colour shows through as a flat grey.

The three upstream patches of that shader are all candidates here: the visibility store
(`cull_visibility`), the 45,056 bytes of workgroup memory that lie past an Adreno's 32 KB
(`cull_private_memory`) and the NaN from the nearest-depth maximum in the occlusion test
(`cull_pyramid_read`).

Proposed fix:
Upstream's way: a per-shader SPIR-V patch of the translated culling shader, applied by the
profile. **This fork has none of the machinery**, so the fix has three parts:

1. **Core (generic, one game-independent change): the patch hook in the shader stage.**
   * `nxnative/dm/android/tools/spv_post.py` - upstream's new file (PR #411, lines 481-541 of the
     diff): `text_patch(spv, fn, tools, work, name)` (spirv-dis -> the profile's function ->
     spirv-as -> spirv-val) and `demote_discards(spv)`.
   * `nxnative/dm/android/tools/shader_vk.py` - upstream's hook (PR #411, lines 401-480): the
     `spirv_patches()` reader of the profile's `patches.py` (`SPIRV = {shader key: function}`),
     the `--spirv-tools <dir>` argument, and the call after the translation and **before**
     `spirv_bindings(spv)` (the patch changes the module, so the bindings must be read after it).
   * The profile's table is read through the fork's own `GAME.table('patches.py')`, so the file
     goes into the game's profile folder (the work dir's `profile/0100E8B028B54000/` and the
     player's `$NX2A_HOME/profiles/0100E8B028B54000/`).
   * **Tooling gap:** this toolchain has **no spirv-dis / spirv-as / spirv-val** (the NDK in
     `$NX2A_TOOLCHAIN/ndk` has no `shader-tools`), so upstream's text patch cannot be run as it
     is. Two ways out: (a) put SPIRV-Tools on the phone (build or fetch the three binaries) and
     use upstream's code unchanged; (b) write the same patch **in Python on the SPIR-V words**
     (a small `spv_post.py` function that finds the store of the constant 0 into the visibility
     variable after the occlusion loops and replaces it with upstream's conditional - the
     `%fixv` scheme of `cull_visibility`: 0 the loops did not run, 2 they ran and no texel passed
     yet, 1 a texel passed). (b) needs no external tools and is the smaller change.
2. **The 2nd's own patch** (`patches.py`, `SPIRV = {'37727c65c9440244': cull_shader}`): upstream's
   `cull_visibility` + `cull_private_memory` + `cull_pyramid_read`, **with the ids read again for
   this shader** (the ids are the translator's, and this build's shader is a different one:
   upstream's key is `43c2b838b11bc19c`, ours is `37727c65c9440244`). Upstream's own patch raises
   `ValueError` when the text is not the one it was written for, so a wrong id is caught, not
   silently applied. Start with `cull_visibility` alone (the one the evidence points at) and add
   the other two only if the picture asks for them.
3. **Re-run the shader stage and the game** (no runtime rebuild needed - the host loads the
   bundle from the pack):
   ```
   cd $NX2A_REPO/nxnative
   DM_GAME=0100E8B028B54000 DM_GAMES_DIR=<work>/profile \
     python3 dm/gfx/tools/shader_split.py <work>/extract/v1/RomFS <work>/extract/v1/ExeFS/main \
       <work>/shader/pkg <profile>/shader_map.tsv <profile>/shader_facts.tsv <profile>/shader_pairs.tsv
   DM_GAME=0100E8B028B54000 DM_GAMES_DIR=<profile> \
     python3 dm/android/tools/shader_vk.py <work>/shader/pkg <pack>/shaders.dmsv \
       --xlate $NX2A_REPO/tools/dmsh_xlate/dmsh_xlate.dll --capture <pack>/captured_shaders --jobs N
   ```
   (both switches are needed: the phone's own translator, and the capture for the compute shader
   the game builds at run time). Then delete the pipeline caches (`vk_pipeline_cache.bin`,
   `vk_pipelines.bin`) and re-run the game.

Evidence:
* **Every indirect draw of the run has `instances 0`** - the host's own log of the traced frame
  (`tmp/2nd-run/run16.log`, the headless run on Turnip 27.0.0, Adreno 750, `DM_KEYS=8:A,30:A,
  40:A,50:A`, `DM_CTL` file with `env DM_VK_TRACE_PASS=7`): 897 lines
  `indirect arguments at 0x74410a8ca0: count 24 instances 0 first index 0 base vertex 0 base
  instance 0` (run16.log:714 and 897 in all; **no line with instances > 0**) - the count (the
  index count per instance) is non-zero, only the instance count is zero.
* The traced G-buffer pass (run16.log:652 `=== traced pass 7: 1600x900, colour formats 122 41`,
  the pass that writes the G-buffer colour, 928 draws):
  * the **map** shaders (the terrain) appear **only** as indirect draws with count 0:
    `fs 7d3890efd8282a66` (`map#00a0744c`) 148 draws, `fs 10cd95a2a310ea8c` (`map#00a048d6`) 131,
    `fs 3e0376cefeca8bc9` (`map#13bd97c2`) 123, `fs 2b19c89182e602aa` (`map#0cb3b426`) 144;
  * the **character** is drawn with direct draws and real counts: `fs 8810211e1cf8da0c`
    (`chr_skin`) count 7452, `fs 9250f3604dc2f6b8` (`chr_hair`) 7476, `fs eb521aea077b85e3`
    (`chr_cloth`) 15636, `fs 4f5767827e11a70f` (`chr_eye`) 960.
  So the land is never rasterised while the character is.
* The frame shot (`tmp/2nd-run/shots11/frame_003600.ppm`, 1920x1080): the ground rows 880 and 1000
  are one uniform colour (149,149,147) over 450 of 640 samples, the sky rows have real colours
  (54,75,90 / 235,243,243) - the grey is not the sky's colour, it is the empty G-buffer.
* The pass dump of the same frame (the case's earlier finding): the ground is already one flat
  grey in the G-buffer's own colour target (pass 08, 1600x900, B10G11R11) - nothing drew it.
* The culling shader: `shader_map.tsv` -> `37727c65c9440244 compute /asset/nx/shader/
  instance_cull.nvn#GLSLC@0x0`; `shader_facts.tsv` -> `{"local":[1024,1,1],"shared":45056}` (the
  same 45,056 bytes of workgroup memory as upstream's 1st Chapter, over an Adreno's 32 KB); the
  dispatch every frame: `run15.log:702` `--- dispatch 37727c65c9440244 14x1x1 after pass -1`.
* The host's compute warm-up built all the compute pipelines of the bundle without an error
  (run16.log:106 `compute pipelines made ahead: 43 of 43 compute shaders in 60 ms`), so the
  pipeline is not missing: the shader runs and writes the wrong numbers.
* The shader's SPIR-V (the bundle's own, `shaders.dmsv` in the pack) ends in an
  `OpSelect`/`OpReturnValue` pair that returns the visibility, and the main function stores the
  constant 0 into a dozen variables - the store upstream patches has to be found again for this
  shader's ids.

How to verify after the fix:
1. The host's log must show **non-zero instance counts**:
   `indirect arguments at 0x...: count 24 instances 12` (or any number > 0). This is the direct
   measurement of the fix - no picture needed.
2. The G-buffer's colour target in the pass dump (`DM_VK_PASSDUMP=3600`) must show the land with
   its texture instead of one flat tone, and the frame shot (`DM_VK_SHOT=3600`) must show the
   ground with the game's own colours (the histogram must move away from the uniform 149,149,147).
3. The furniture, the grass and the cliff walls must appear (they are instanced too).

What is still open:
* The washed-out sky: the sky dome is a direct fullscreen draw in the same G-buffer pass
  (`fs 3c7046f3d7a54dc9`, `post_skydome.nvn`) and samples two 32x32 textures (serials 289 and 291,
  nvn formats 0x29 and 0x11). The sky region's colours are real (54,75,90), so it is not empty;
  whether it is "washed out" or is the game's own snowy sky needs the player's eye. The next
  measurement if needed: `DM_CTL` `texraw 289 <path>` and `texraw 291 <path>` (the host's own
  texture dump) to see what the dome samples.
* Whether the two companion patches (the 45,056 bytes of workgroup memory, the NaN of the
  nearest-depth maximum) are needed on this device: upstream needed all three for the 1st
  Chapter on an Adreno 830. This device created the pipeline without complaint, so the memory
  patch may not be needed here; the picture after the visibility patch will say.

### 2026-11-24 The NVN entries of PR #411 that this tree still lacks (status: fixed)

Symptom:
The game's log of 2026-11-24 11:36 (`ports/The2nd-data/log.txt:126`):
`[RED] NVN unimplemented function called: nvnTextureBuilderGetDepthStencilMode (x0=0x6ff5581398 x1=0x6ff79b10fc x2=0x18)`
(the host's stub returns 0, so the game gets "no depth-stencil mode" for a texture builder; the
2nd draws its depth correctly, so this is a red line, not a wrong picture).

Cause:
The tree never took the upstream PR #411 hunk for this entry (nor for
`nvnCommandBufferSetControlMemoryCallbackEnabled`, which this game does not call in the runs
recorded so far: it is not in the NVN init stats).

Proposed fix:
Both are generic host entries, no profile row:
* `nvnTextureBuilderGetDepthStencilMode`: return the builder's own mode, as
  `nvnTextureBuilderSetDepthStencilMode` set it (the tree's `tex_builder_t` has the field next to
  the pool/offset the two getters above read).
* `nvnCommandBufferSetControlMemoryCallbackEnabled`: a no-op (the host does no control memory
  callback).
Evidence: `log.txt:126`; `grep -n "GetDepthStencilMode" nxnative/dm/gfx/nvn/hle_nvn.c` -> only
`nvnTextureViewGetDepthStencilMode` (2515) and `nvnTextureGetDepthStencilMode` (2533).

Fix applied (2026-11-24):
* `nxnative/dm/gfx/nvn/hle_nvn.c:330` - `nvnTextureBuilderGetDepthStencilMode` returns the
  builder's own mode (the `stencil` bit `nvnTextureBuilderSetDepthStencilMode` sets, as
  `nvnTextureGetDepthStencilMode` does for the texture);
  `nxnative/dm/gfx/nvn/hle_nvn.c:2609` - `nvnCommandBufferSetControlMemoryCallbackEnabled` as a
  no-op (beside `nvnCommandBufferSetCommandMemoryCallbackEnabled`).
* Verified in the headless run: the log has **no**
  `[RED] NVN unimplemented function called: nvnTextureBuilderGetDepthStencilMode` any more (the
  2026-11-24 11:36 log in the pack had it at line 126).

### 2026-11-24 The 10:28 sync took the fork's own dm/android/ changes out as well (status: fixed)

Symptom:
No symptom today (the game runs), but the same latent kind: the next runtime rebuild would bring
back the host's silent death on a fault and the cross-chunk copies that are skipped.

Cause:
The sync of 2026-11-24 10:28 replaced the whole `dm/android/` directory (every file has that
mtime). Two of the fork's own changes were in it and were gone:
* `gfx_vk_core.c`: the `crash_install()` right after the Vulkan device was made (the driver resets
  the app's signal handlers to the default action, so a fault in the host kills the process
  silently instead of being reported);
* `gfx_vk_core.c`: the chunked pool copy helper `chunk_span()` (a copy / fill / uniform update that
  runs over the end of a pool's chunk has no buffer and was skipped whole).

Proposed fix:
Re-apply both, from the copies the other case left behind (the fire Emblem case's
`gamespec/010055D009F78000/files/dm/android/gfx_vk_core.c` and the phone's own
`files/tmp/mine/gfx_vk_core.c`), not by restoring the old file (the tree's `dm/android/` is
upstream-newer: it has the gralloc probe for the chunk size and the sparse-address handling the old
copy did not have).

Evidence:
* `grep -n "chunk_span" $NX2A_REPO/nxnative/dm/android/gfx_vk_core.c` -> nothing (the plain
  `vk_buf_at` lookups are back at 1545/1556/1574).
* `grep -n "crash_install" $NX2A_REPO/nxnative/dm/android/gfx_vk_core.c` -> nothing (only
  `crash_handlers_check("after the Vulkan device was made")`, which only reports).
* The copies: `files/tmp/mine/gfx_vk_core.c` (Nov 23 06:21, with `chunk_span`),
  `files/tmp/tree/nxnative/dm/android/gfx_vk_core.c:381` (with the `crash_install()` line).

Fix applied (2026-11-24):
* `nxnative/dm/android/gfx_vk_core.c:381` - `crash_install()` after the device was made (the line
  from the other case's file, unchanged);
* `nxnative/dm/android/gfx_vk_core.c:1549-1600` - the `chunk_span()` helper and the chunked
  `mtl_sub_copy` / `mtl_sub_fill` / `vk_sub_update` / `vk_ubd_land` again (the helper falls back to
  `vk_buf_at` when the address is in no chunked pool, so the sparse translation of the newer tree
  still works).
* The backup of the file before the change is
  `$TMPDIR/mine/0100E8B028B54000/fix-2026-11-24/gfx_vk_core.c.bak`.
* Both compile: the runtime rebuild ("compiled 204 sources, 0 failed") and the headless host
  (`dm/android/build.py --game 0100E8B028B54000 --exe`, 204 sources, 0 failed) both built the file.

### 2026-11-24 The bundle lost the compute shader the game builds at run time (status: fixed)

Symptom:
`[RED] [vk] dispatch with no compute shader in the bundle: skipped` in the headless run, and the
host saving the shader to `captured_shaders/ae4027f44fae34ef.bin` ("the next port translates it").

Cause:
The shader stage was re-run without `--capture`. One compute shader of this game is not in the game
files: the control section the game hands the host at run time is not the file's, so the host's key
(`ae4027f44fae34ef`) is one no split can produce (the file's bytes hash to `61b2373911028f85`).

Proposed fix:
Run the translation with `--capture <pack>/captured_shaders` (the capture the host wrote is in the
pack since 2026-11-22).

Evidence: the headless run's log line
`[vk] shader ae4027f44fae34ef is not in the bundle: saved to .../captured_shaders/ae4027f44fae34ef.bin`.

Fix applied (2026-11-24): the bundle in the pack was built with
`--capture /data/user/0/com.nx.android/files/ports/The2nd-data/captured_shaders`; it holds all
11340 shaders and the new headless run has no red line about a missing compute shader.

### 2026-11-24 The other parts of PR #411, judged for this game (status: open)

* **(c) the instance culling compute shader** - the 2nd has the same shader family: its answer
  table has `37727c65c9440244 {"local":[1024,1,1],"shared":45056}` - the same 45,056 bytes of
  workgroup shared memory that is over the 32 KB an Adreno has (upstream's cause 2 for the 1st
  Chapter). In the run of 2026-11-24 no `[RED] [vk] compute pipeline failed` line appears, so on
  this Adreno 750 the pipeline was created (or the shader was not dispatched in that scene).
  **This is now the confirmed cause of the flat grey ground** (2026-11-24, later): the shader runs
  and writes `instanceCount 0` into every indirect draw, so no instanced scenery is drawn at all.
  The fix is upstream's per-shader patch, and this fork has **no hook for it**
  (`spv_post.py` and the `SPIRV = {shader key: function}` rule of `shader_vk.py` do not exist in
  this tree - only `SPIRV_LITERALS` at shader_vk.py:337) and no spirv-dis/as/val: the plan is in
  the entry "The ground is flat grey because no instanced draw is drawn at all".
* **(d) the exclusive-window rewriter fix (#423)** - not observed on this game (no blown-out
  bloom after a change of area in the runs recorded; the 2nd's profile has no `patches.py`).
  **Does not apply now**; keep it in mind if the player sees objects blown out.
* **(e) `env DM_VK_UBWC=7`** - upstream needed it for **Qualcomm's own driver** (the exposure
  texture read back as r32ui came back wrong there: the scene was almost black). This player runs
  **Turnip** (`ports/The2nd-data/env.txt`: `DM_VK_DRIVER=.../Turnip_27.0.0-R2/...`; the log of
  2026-11-24 11:36: "driver turnip (Mesa 27.0.0-devel)"), where upstream measured the same
  picture with and without the row (GPU 13.3 ms against 12.3 ms). **Does not apply to the current
  setup**; it is a cheap experiment if the exposure ever looks wrong, and it would matter if the
  player switches to the system's Qualcomm driver.
* **(f) `android_discard demote` and the Detail distance row** - the symptoms upstream describes
  (a tree's crown gone for 20 frames at every level-of-detail change) have not been reported for
  the 2nd. **Does not apply now**; `android_discard demote` needs `spv_post.py` in this fork as
  well, and the Detail distance row needs the patched culling shader of (c).

### A note for the next run: the headless runs need Turnip, and Qualcomm's own driver crashes on this game's shaders

A headless run with `run_2nd.sh` (without `LD_LIBRARY_PATH`) falls back to the **system**
Qualcomm driver 512.762.1 and dies in the driver's shader compiler:
`CRASH sig=11 addr=0x48 pc=libllvm-qgl.so+0x463e84 thread 'vk compute warm'` (compute shader
`1b7c5094ae55ea72`) or in the replay thread on `c7eb0fcbcb3292a7`. With `run_2nd_lib.sh` (the
`LD_LIBRARY_PATH` that finds `libadrenotools.so`) the same binary loads **Turnip** and runs fine.
So: run the headless verification with `run_2nd_lib.sh`, and treat a crash in `libllvm-qgl.so`
as "the system's driver, not Turnip".

## Verification (in this order, after the player confirms the plan)
### What was done on 2026-11-24 (the plan's own steps, and what each showed)
1. **The tree first.** DONE. The NVN getters are back in `nxnative/dm/gfx/nvn/hle_nvn.c`, the
   runtime was rebuilt (`python3 -m porter rebuild-runtime
   /data/user/0/com.nx.android/files/ports/The2nd-data --jobs 8` -> "compiled 204 sources, 0
   failed", `files/runtimes/0100e8b028b54000/libdmplay.so`, Nov 24 12:04), and the headless run's
   log has no `nvnTextureBuilderGetMemoryPool` red line any more. (`strings` on the .so is not a
   proof: the names are in the host's own name table, so every build has them.)
2. **Then the G-buffer.** DONE, but it did **not** change the picture: the rule is in the bundle
   (8981 of the 9181 pixel shaders declare outputs 1 to 3 as uint) and the in-game frame is
   unchanged (the same colour histogram as before, and the same with the pipeline caches deleted).
   The pass dump shows the terrain is already flat grey in the G-buffer's own colour target
   (pass 08), so the deferred lighting is not the cause. The cause is still open - see the entry
   "The ground is flat grey and the sky is washed out" above.
3. **Headless, not in the app.** DONE: `run_2nd_lib2.sh` (the copy of `run_2nd_lib.sh` that points
   at the host built from the current tree, `files/tmp/host_2nd_v2/dmhost`), Turnip 27.0.0 on the
   Adreno 750, `DM_KEYS="8:A,30:A,40:A,50:A"`, `DM_VK_SHOT=2400,3600,4800,6000`
   (`files/tmp/2nd-run/shots11/`), `DM_VK_PASSDUMP=3600` for the pass dump
   (`files/tmp/2nd-run/run13.log`, `run14.log`). The game does not exit by itself: the leftover
   dmhost was killed.
4. The furniture / grass / cliff walls: still open (part (c) above).

### The plan's original text
1. **The tree first.** Re-apply the NVN getters to `nxnative/dm/gfx/nvn/hle_nvn.c`, then
   `python3 -m porter rebuild-runtime /data/user/0/com.nx.android/files/ports/The2nd-data --jobs N`
   (the runtime goes to `files/runtimes/0100e8b028b54000/libdmplay.so`). Check that the new
   binary still holds `nvnTextureBuilderGetMemoryPool`, `nvnTextureBuilderGetMemoryOffset` and
   `nvnCommandBufferSetZCullZF32CompressionEnable` (`strings` on the .so), and that the game's
   log has no `[RED] NVN unimplemented function called: nvnTextureBuilderGetMemoryPool`.
2. **Then the G-buffer.** Write the profile's `shader_facts_manual.tsv`, re-run the split and the
   translation, put the new `shaders.dmsv` into the pack, and run the game. The picture must
   change: the land and the cliffs get their textures and the lighting (not a flat grey), the sky
   gets its depth again. The frame shot (`DM_VK_SHOT_DIR` + `DM_VK_SHOT=2400,3600,4800,6000`)
   must show it - the mean brightness will move away from the flat 151/158/159 and the land will
   not be one tone any more.
3. **Headless, not in the app.** The verification runs are headless (`run_2nd_lib.sh`, so that
   Turnip is loaded): `DM_KEYS="8:A,30:A,40:A,50:A"` gets from the title into the 3D world
   (~90 s), `DM_VK_SHOT=2400,3600,4800,6000` writes the frames as PPM. The game does not exit by
   itself: kill the leftover dmhost afterwards.
4. If the land is right but the furniture, the grass or the cliff walls are missing or flicker,
   that is part (c) above (the culling shader): the next step would be upstream's per-shader
   patch, which needs the `SPIRV` hook brought into this fork first.

### Two additions the plan's command block needs (found on 2026-11-24)
* `shader_vk.py` must run with `--xlate $NX2A_REPO/tools/dmsh_xlate/dmsh_xlate.dll` (the phone's own
  translator). With the repository's prebuilt `dm/gfx/tools/dmsh_xlate_bin/dmsh_xlate.dll` 4909 of
  the 11340 shaders fail (`KeyNotFoundException: ...AstOperand`).
* `shader_vk.py` must run with `--capture /data/user/0/com.nx.android/files/ports/The2nd-data/captured_shaders`
  (the compute shader the game builds at run time).
* `dotnet` has to be on the PATH (`$NX2A_TOOLCHAIN/dotnet`) and `LD_LIBRARY_PATH` needs
  `$NX2A_TOOLCHAIN/lib` (glslc's `libshaderc.so.1`).

## Upstream search
- 2026-11-30 the phone's GitHub search (`tools/upstream_pr.py --query "split shader tables differ
  from game profile shader_facts" --include-issues`) reached GitHub and found **no matching PR or
  issue**: only `seedds/nxnative #183` (a TOTK terrain-rendering issue), which is unrelated. The
  knowledge base was searched first and has the symptom, not this cause: `shader-split.md`'s
  "What the split gets wrong" table lists two table-difference cases - `#12` (a Windows path
  separator) and `#469` (two sources with the same name sorted differently) - and both are POSIX
  path/ordering causes; here `shader_map.tsv` and `shader_pairs.tsv` are byte-identical, so neither
  applies. `build-failures.md` carries the same `[RED] ... differ from game profile` line as "the
  game files and the profile do not match", which this case refines: the mismatch can also be a
  **stale derived `shader_facts.tsv`**, whose extra rows come from the profile's own
  `shader_facts_manual.tsv`.
- 2026-11-24 (later) fetched upstream PR #411's diff again with the phone's own tool
  (`cd $NX2A_REPO && python3 tools/fetch.py https://github.com/shirai91/nx2android/pull/411.diff`,
  42,402 lines, saved as `tmp/2nd-run/pr411.diff`): it carries the **per-shader SPIR-V patch
  machinery** this fork lacks - the new file `nxnative/dm/android/tools/spv_post.py`
  (`text_patch` via spirv-dis/spirv-as/spirv-val and `demote_discards`), the `shader_vk.py`
  hook (`spirv_patches()` reading the profile's `patches.py`, the `--spirv-tools` argument, the
  patch applied before `spirv_bindings()`), and the 1st Chapter's own
  `dm/games/01002C9022770000/patches.py` with `SPIRV = {'43c2b838b11bc19c': cull_shader}` -
  `cull_visibility` (the store that zeroes the visibility after the occlusion loops),
  `cull_private_memory` (the 45,056 bytes of workgroup memory past an Adreno's 32 KB, turned
  into a private array) and `cull_pyramid_read` (the NaN of the nearest-depth maximum, FMax ->
  NMax, and a clamped read of the depth pyramid). **The 2nd's own culling shader
  `37727c65c9440244` is the same source file (`instance_cull.nvn`) with the same 45,056 bytes
  of workgroup memory, so the same three patches are the reference; the ids in them are the
  translator's for the 1st Chapter's build and must be read again for this shader.**
- 2026-11-24 fetched upstream PR #411 with the phone's own tool (`cd $NX2A_REPO && python3
  tools/fetch.py https://api.github.com/repos/shirai91/nx2android/pulls/411` and
  `.../pull/411.diff`): state **open**, title "feat(profile): Trails in the Sky 1st Chapter on
  Android and 60 fps on the AYN Odin 3", author G0zsilva (a fork of shirai91/nx2android), head
  `41cef5393f267bc8e8a910951b0c253fe2e8fb36`, updated 2026-11-17. Its body lists four causes
  (black scene = the two NVN getters + the G-buffer's integer outputs; missing/flickering
  furniture = the culling compute shader; a tree's crown gone at every LOD change = the discards;
  two missing SDK 21 NVN entries) and its diff carries the `hle_nvn.c` hunks, the new
  `spv_post.py` + `shader_vk.py` hook, the profile files (`game.tsv`, `android.tsv`,
  `shader_facts_manual.tsv`, `patches.py`) and the rewriter fix of #423.
  The 1st Chapter's profile files were read from the branch
  (`raw.githubusercontent.com/G0zsilva/nx2android/feat/trails-in-the-sky-1st-chapter/nxnative/dm/
  games/01002C9022770000/{game.tsv,android.tsv,patches.py,shader_facts_manual.tsv}`).
- 2026-11-24 this game (0100E8B028B54000) is still unknown upstream: no profile for it, no PR
  for it. The upstream has a profile for the 1st Chapter only.
- 2026-11-23 GitHub via `tools/fetch.py` (api.github.com works; `tools/upstream_pr.py` itself fails
  with "GitHub is not reachable (handshake)"). Search
  `repo:shirai91/nx2android 0100E8B028B54000` (issues + PRs): 0 hits - the upstream has not
  touched this game yet. The upstream has no profile for `0100E8B028B54000`
  (`/repos/shirai91/nx2android/contents/nxnative/dm/games`: 111 entries, none for this title).
- 2026-11-23 Search `repo:shirai91/nx2android "storage image"`: 35 hits; the relevant one is
  **PR #411 "feat(profile): Trails in the Sky 1st Chapter on Android and 60 fps on the AYN Odin 3"**
  (state: open). Its "What was wrong" section says the scene was black because "the game makes a
  second texture on a texture's storage from `nvnTextureBuilderGetMemoryPool` / `GetMemoryOffset`
  ... the host had neither getter, so the lighting read volumes nothing had written". Its diff on
  `nxnative/dm/gfx/nvn/hle_nvn.c` contains exactly the two getters quoted above
  (plus the no-op for `nvnCommandBufferSetZCullZF32CompressionEnable`).
- 2026-11-23 The offline knowledge base (`port-failures`) knows no case for this title;
  `kb_search.py "storage image"` returns #411 ("in this fork: yes") and #289. The code in this
  fork was checked by hand: the two getters are **not** implemented here, so the "yes" does not
  cover this hunk.
- Other upstream cases checked and ruled out for this symptom: #530 (cube view narrowed to one
  face - a water texture, not this), #310/#314/#531 (first-use upload of CPU textures - the
  upload path is not involved; the exposure texture is written by a compute shader), #411's
  second cause (a float fragment output into an integer attachment - the scene renders fine
  here), #259/#365 (missing geometry - the geometry is drawn).

## Timeline
- 2026-11-30 13:0x-13:4x diagnosed the first build on this phone. It stops at stage 5/8 (shader
  split) with `[RED] the split shader tables differ ...: shader_facts.tsv`. The failed split's
  tables survive in `work/0100E8B028B54000_build/shader/pkg.partial/tables/` (the guard raises
  before the temporary folder is removed), so the tables were compared directly: `shader_map.tsv`
  and `shader_pairs.tsv` are **byte-identical** to the profile's (11,341 and 2,116 rows) and only
  `shader_facts.tsv` differs - 9,224 rows against 43, where the 43 are the split's own compute
  answers and the other 9,181 are the profile's `shader_facts_manual.tsv` merged over them. So the
  game files are the version the profile registers and the profile's `shader_facts.tsv` is a stale
  derived table (never regenerated after 2026-11-24 wrote the manual table). The plan (regenerate
  that one table, keep the rest) is written down, waiting for the player's approval; no code was
  changed.
- 2026-11-24 (later, ~13:30-14:10) the flat grey ground was finally pinned down: the headless
  run with `DM_CTL` (the host's live control file: `env DM_VK_TRACE_PASS=7` at the right moment)
  traced the G-buffer pass of the in-game frame (`tmp/2nd-run/run16.log`, 928 draws) and showed
  that **every indirect draw of the game has `instances 0`** (897 lines, none with a non-zero
  instance count) - the terrain, the cliffs, the shore, the grass and the furniture are instanced
  and are never drawn; the flat grey is the empty G-buffer behind them. The writer of those
  numbers is the culling compute shader `37727c65c9440244` (`instance_cull.nvn`, 45,056 bytes of
  workgroup memory, dispatched 14x1x1 a frame) - the same cause as upstream PR #411's second
  cause for the 1st Chapter. The plan (port the per-shader SPIR-V patch machinery + write the
  2nd's own patch) is in the case file, waiting for the player's approval; no code was changed
  (diagnosis phase). The leftover dmhost of the run was killed.
- 2026-11-24 13:0x the fix phase ended. The tree carries the four NVN entries again (the two
  builder getters, the ZCull no-op, the builder's depth-stencil mode, the control-memory callback
  no-op) and the fork's own `dm/android/` changes (the `crash_install()` after the Vulkan device,
  the chunked pool copy helper `chunk_span()`); the runtime was rebuilt (12:04) and the headless
  runs have no NVN red line and no "dispatch with no compute shader in the bundle" any more. The
  profile's `shader_facts_manual.tsv` (upstream's rule) is in the work dir's profile and in the
  player's profile folder, and the new bundle (11340 shaders) is in the pack - but the picture is
  **unchanged**: the terrain is already flat grey in the G-buffer's own colour target (pass 08 of
  the pass dump), so the flat grey has another cause (open). The plan's command block needed two
  additions (`--xlate` the phone's translator, `--capture` the pack's captured shaders).
- 2026-11-24 12:0x the case was reopened for the player's request ("take PR #411's approach for
  the 2nd"). Findings: the engine tree lost the black-scene fix in the 10:28 sync (the runtime
  still has it), the NVN entry `nvnTextureBuilderGetDepthStencilMode` is still missing, and the
  flat grey ground / washed-out sky is the G-buffer's integer outputs (the 2nd's G-buffer targets
  are R8G8B8A8_UINT / R16G16_UINT / R8G8B8A8_UINT + B10G11R11_UFLOAT, the same as the 1st
  Chapter's). The plan is written down; no code was changed (diagnosis phase).
- 2026-11-24 12:1x headless verification runs: `run_2nd.sh` (no `LD_LIBRARY_PATH`) falls back to
  Qualcomm's own driver 512.762.1 and its shader compiler crashes the process
  (`libllvm-qgl.so+0x463e84`); `run_2nd_lib.sh` loads Turnip and the game runs: the fresh frame
  `nx2a/tmpwork/shots9/frame_003600.ppm` shows the flat grey land and the washed-out sky. The
  leftover dmhost process was killed.
- 2026-11-24 08:5x the fix of this case was recovered from the case file's own copy and now lives in the repository:
  `case/0100E8B028B54000-sky2nd`, commit 37d903d1 "fix(nvn): a texture builder tells which storage it was given"
  (the two getters and the ZCull no-op; upstream's PR seedds/nxnative#411), on the product line's `android` branch. It was
  compiled on the phone (204 sources, 0 failed; dmhost and libdmhost.so linked) and put back into the phone's engine tree on
  2026-11-24. It has no pull request yet (the player asked for one per game, and only for the two games below).
- 2026-11-23 14:55 the player ran the game (log.txt, 1200 frames, 30 fps, no crash).
- 2026-11-23 15:00 case opened; the pass dump in the data pack (2026-11-22) re-analysed: the
  scene is non-black up to pass 30, pass 31 (the tone map's target) is the first black one.
- 2026-11-23 15:10 the shader chain read out of the bundle: the tone map samples slot 132 and
  divides by it (`OpFRem`), the update compute writes a storage image on slot 1.
- 2026-11-23 15:20 the host's missing getter found in log.txt (`nvnTextureBuilderGetMemoryPool`
  unimplemented) and matched against upstream PR #411; the fork does not have the fix.
- 2026-11-23 15:30 the plan written down; waiting for the player's approval.
- 2026-11-23 15:04 the player confirmed; the two getters and the ZCull no-op were added to
  `nxnative/dm/gfx/nvn/hle_nvn.c` (backup in `$TMPDIR/mine/0100E8B028B54000/hle_nvn.c.bak`)
  and the runtime was rebuilt (`files/runtimes/0100e8b028b54000/libdmplay.so`, 15:04).
- 2026-11-23 15:12 the previous worker was interrupted before the verification; the data pack's
  `log.txt` (15:11) is from a session that started before the rebuild, so its old red lines
  prove nothing.
- 2026-11-23 15:20 the headless verification run (`$TMPDIR/2nd-run/run8.log`, Turnip on the
  Adreno 750, scripted `DM_KEYS` to continue the save and get into the 3D world): no
  `nvnTextureBuilderGetMemoryPool` red line, the frame shots show the 3D scene, and the pass
  dump of the in-game frame has no all-black pass any more (pass 31 = 140/145/146 instead of 0).
- 2026-11-23 15:30 the case is closed as fixed; the changed file and `fix.md` are in the case
  file.

Open point (not a black screen any more, for the player to judge): in the fixed build the
ground of the 3D world shows as a flat light grey and the sky is washed out - the scene is
drawn, but the textures/lighting may still be off. Separate from the black scene; the player
should say whether the picture looks right in the app.

Open point after the fix phase (2026-11-24, later): the flat grey ground is **not** the G-buffer's
integer outputs either - it is the **missing terrain**: the instanced scenery is never drawn because
the culling compute shader writes instanceCount 0 into every indirect draw (see the entry "The
ground is flat grey because no instanced draw is drawn at all"). The plan for it (upstream PR
#411's per-shader SPIR-V patch) is written down and waiting for the player's approval.

## 2026-11-30 The AI fix package imported on this phone: nothing to apply, the tree is ahead of it

The player handed over `import/0100E8B028B54000-gamespec.zip` (this case, packed on another
phone, `# based on: porter 0.4.1`). `gamespec_unpack.py` brought it in without a conflict; this
phone's porter is 0.4.1 too, so there is no version gap. The package carries two files
(`nxnative/dm/android/gfx_vk_core.c`, `nxnative/dm/gfx/nvn/hle_nvn.c`) and a patch of nine
changes, which are the case's items 1 and 2 (the black-scene NVN getters, the PR #411 entries,
`crash_install()` after the device, the chunked pool copy helper).

**Every one of the nine is already in this phone's tree, in a later form**, so nothing was
applied - applying `diff.patch` would have reverted the tree to the package's base:

| the package's change | this tree |
|---|---|
| `crash_install()` after the Vulkan device | present, `gfx_vk_core.c:410` |
| `chunk_span()` + `mtl_sub_copy` in chunks | present, `:1724`, `:1735` (plus an exported `vk_chunk_span` and a one-buffer fast path) |
| `mtl_sub_fill` in chunks | present, `:1758` (with the same fast path) |
| `vk_sub_update` on `chunk_span` | present, `:1795` (checks `vk_buf_at` first, then `chunk_span`) |
| `vk_ubd_land` sparse translate, then one copy per chunk | present, `:1841` |
| `nvnTextureBuilderGetMemoryPool` / `GetMemoryOffset` | present, `hle_nvn.c:322` |
| `nvnTextureBuilderGetDepthStencilMode` | present, `:2450` |
| `nvnCommandBufferSetZCullZF32CompressionEnable` | present, `:750` |
| `nvnCommandBufferSetControlMemoryCallbackEnabled` | present, `:2617` |

No rebuild and no device run were done, because the tree did not change. The game in the
package (0100E8B028B54000) is not installed on this phone (the library has Dark Souls, TMNT
Shredder's Revenge and Tears of the Kingdom), so this game's port could not be rebuilt here
anyway; the two files are engine-level, so the fork's own ports carry the same code. The one
open problem of the case (the terrain's `instanceCount 0`, the plan waiting for approval) is not
in the package either.

## Case index row
```json
{"number": "case-0100E8B028B54000-sky2nd-nvn-gbuffer", "title": "fix(nvn): the black-scene NVN getters back in the tree, the G-buffer's uint outputs added", "symptom": "black", "game": "haneul the 2nd (Trails in the Sky the 2nd)", "ids": "0100E8B028B54000", "files": ["nxnative/dm/gfx/nvn/hle_nvn.c", "nxnative/dm/android/gfx_vk_core.c"], "summary": "An upstream sync took the fork's NVN builder getters and its dm/android patches out of the engine tree; they were re-applied and the runtime rebuilt (the log's NVN red lines are gone), while the profile's uint fragment-output rule (upstream PR #411) was added to the shader bundle - but the flat grey ground turned out to be written by the terrain's own shader in the G-buffer colour pass, so that cause is still open."}
{"number": "case-0100E8B028B54000-sky2nd-flat-grey-ground", "title": "diag(vk): the flat grey ground is the missing terrain - every indirect draw has instanceCount 0", "symptom": "garble", "game": "haneul the 2nd (Trails in the Sky the 2nd)", "ids": "0100E8B028B54000", "files": ["nxnative/dm/android/tools/spv_post.py", "nxnative/dm/android/tools/shader_vk.py", "profiles/0100E8B028B54000/patches.py"], "summary": "The land, the cliffs and the shore are one flat grey because the instance-culling compute shader (37727c65c9440244, instance_cull.nvn) writes instanceCount 0 into every indirect draw, so no instanced scenery is rasterised and the empty G-buffer shows through; the fix is upstream PR #411's per-shader SPIR-V patch of that shader (cull_visibility, plus the private-memory and pyramid patches), which needs the fork's missing spv_post.py/SPIRV hook."}
```

## Red lines
- Never delete or overwrite the player's data packs or game profiles.
- Game files and keys never go into the case file.
- No code changes without the player's confirmation: the diagnosis phase only writes the plan.
- If a case run for this game is already going, do not start another (say so to the main session).
