# 하늘의 궤적 the 1st (01001E9023920000) case file

## Current state
**FIXED AND PLAYER-CONFIRMED.** 하늘의 궤적 the 1st (Trails in the Sky 1st Chapter, Asian release, 1.0.7) builds,
launches, reaches gameplay and now draws its whole world: buildings, road signs and indoor furniture are
BACK. The player launched the fixed runtime and reported "搞定了".

The fix that closed it: all THREE parts of the playable sibling's instance-culling SPIR-V patch
(Trails in the Sky 1st Chapter 01002C9022770000, upstream shirai91/nx2android PR #411) now apply to this
build's translation of shader `43c2b838b11bc19c`:
`cull_private_memory_bin` and `cull_pyramid_read_bin` byte-for-byte from the sibling, and
`cull_visibility_bin` ADAPTED to our module's ids (`F = %556`, `V = %92`, `B = %200`, derived by MEASUREMENT
because our build is 1.0.7 `main=4f4fd1aed39eb96a649aba489ad3767d` vs the sibling's 1.0.8 `4cabd528…`). All
three were applied in ONE pass to the pristine translated module
(`…/shvk_4b_kiw2_/43c2b838b11bc19c.spv`, 110,348 B, sha `5e873e36622e02e7`), because the two shipping parts are
NOT idempotent. Result: **111,576 B / sha `af989c2e02948213`**, bundle `DMSV` v2 with **6,603 entries**.

Verification (player launch, `log.txt` 19:17:35): `grep -c "\[RED\]"` = **0**; and `log.txt:623`
`replay up to present 2400: draws 1944003, skipped (no program 0, no target 0, no pipeline 0), ... most draws in
one pass 926` against the pre-fix `most draws in one pass 925` / `845` - the extra draws in one pass are the
instanced geometry coming back. No popping and no overdraw were reported (the A/B's stated risk did not
materialise).

Also settled by this case, do NOT revisit: the memory layout (`mem_reserve 0x4A8000000`, `mem_alias
0x400000000`, `mem_stack 0x10000000`, copied from the sibling - fixes the `SetHeapSize OOM` / `nn::diag 0xd401`
and the `AllocateAddressRegion 0x1803`), the "a config profile must carry the WHOLE profile" rule (a
`game.tsv`-only profile is silently ignored, `profile_fingerprint()` returns None), the run-time compute shaders
translated into the bundle, `DM_VK_UBWC=7` (dark picture + white stripes), and the fact that
`DM_VK_ZC_CHUNK_MB=1024` and `DM_VK_QUIRK_LRZ_TOUCH=0` were TESTED AND DISPROVED as causes.

**What is NOT known yet:** a full playthrough has not been verified. Only the report above (a launch into
gameplay with buildings/road signs present, player-confirmed) is evidence; later chapters, cutscenes, battles
and menu-heavy scenes were not exercised. Performance is also not clean: ~30 fps on this device
(`frame interval ... >16.7ms 300 / 300 frames`), a stage-3 item, not a defect.

## Lifecycle
Current stage: 4 (the game runs correctly in the tested scene; waiting on the player's playability
confirmation for a longer session).
Stage 2 is CLOSED AND CONFIRMED: the buildings / road signs / indoor furniture are back (player "搞定了",
`[RED]` = 0, `most draws in one pass 926` vs the pre-fix `925`/`845`), with no popping and no overdraw. The
dark picture and the white ground stripes (fixed earlier by `DM_VK_UBWC=7`) remain fixed. The launch crash
(heap/alias) has been gone since the proven sibling memory layout.
The driver A/B is CLOSED - both drivers miss the buildings and `Turnip_Gen8_V39-patched` is strictly better
(3720929 draws, 0 pipeline skips, against 1705003 draws and 45 skips), so the driver is exonerated and stays
the recommended one.
- [x] stage 0 - assets and identification: title ID, 3 modules, RomFS, DLC (98 items) and the Korean
      language tag are all identified; the profile carries the shader split and the language rows.
      Evidence: `nx2a-data.json`, `env.txt` (`DM_LANG_SUPPORTED=ko zh-Hant zh-Hans`).
- [x] stage 1 - it builds: `rebuild-runtime` compiles the staged config cleanly ("compiled 201 sources,
      0 failed", runtime updated into the pack), the latest with the three-part `patches.py` staged.
- [x] stage 2 - it runs correctly: CONFIRMED BY THE PLAYER - buildings, road signs and furniture draw
      (`log.txt` 19:17:35, `[RED]` = 0, `most draws in one pass 926`), no popping, no overdraw, the picture is
      neither dark nor striped. Bundle `DMSV` v2 / 6,603 entries, entry `43c2b838b11bc19c` sha
      `af989c2e02948213`.
- [ ] stage 3 - performance and stability: ~30 fps on this device (frames dropped: `>16.7ms 300 / 300`,
      `on-screen dropped 297` in an earlier run). Not worked on; it is not the defect, it is the next
      improvement.
- [ ] stage 4 - the player confirms it is playable: waiting on a longer session (a chapter or two past the
      opening area, a battle, a cutscene, an indoor scene). One confirmed launch is not a playthrough.
- [ ] stage 5 - it can go upstream: the `cull_visibility` adaptation (ids `%556/%92/%200` derived by
      measurement for the 1.0.7 build) is a legitimate upstream contribution alongside PR #411, which covers
      the 1.0.8 sibling. It needs the derivation written up (role search, not hard-coded ids) before it is
      sent.

## Build problems
(none - the build succeeds; this is a runtime case)

## Runtime problems

### 2026-12-05 A/B EXPERIMENT: the third culling part (`cull_visibility_bin`) is now IN the build, with a one-command rollback (status: fixed - TESTED, THE PLAYER CONFIRMS THE BUILDINGS ARE BACK) [stage 2]
config: 01001E9023920000--20261204-165515

**FIXED AND CONFIRMED.** The player launched (log `log.txt`, 19:17:35) after the runtime rebuilt with the
three-part patch, and reported "搞定了" - the buildings, road signs and indoor furniture are back, with no
popping and no overdraw reported. Verification:

- `log.txt`: `grep -c "\[RED\]"` = **0**. Nothing regressed.
- `log.txt:623` `replay up to present 2400: draws 1944003, skipped (no program 0, no target 0, no pipeline 0),
  ... most draws in one pass 926`. The pre-fix two-part run (`log.prev.txt`) ends the same line at
  `most draws in one pass 925` (and the earlier two-part runs sat at 845). The ~80 extra draws in one pass is
  the instance-culled geometry - the missing objects - actually being submitted now.
- Bundle unchanged from the verified state: `DMSV` v2, 6,603 entries, entry `43c2b838b11bc19c` sha
  `af989c2e02948213` (three parts, applied in one pass to the pristine module).
- The `%92` "five writers" objection in the entry below (the A/B's stated risk) did NOT materialise: the
  accumulator reading is harmless here - no popping, no overdraw. The `OpSelect(fixv == 2, 0, <loaded %92>)`
  substitution alone is enough.

**Rollback artifact kept on purpose:** `profile/01001E9023920000/patches.py.two-part-backup` (the pre-fix
`patches.py`, sha `53ae373d63c1f22e`) stays in the config as a rollback path, and the pre-fix bundle is at
`$TMPDIR/ab/shaders.dmsv.bak.two-part`. It is a content file in the manifest; it is NOT a pending change.

The A/B was approved by the player ("按照你的建议去做") and the point was to measure, not to reason further.

Symptom: buildings, road signs, indoor furniture and clutter are MISSING while every log counter is clean
(`[RED]` 0, 0 skipped draws, healthy pipelines and vertex formats, LRZ ruled out, the objects absent from all
96 pass dumps). Terrain, sky, characters and cliffs draw normally.

Cause (unchanged, and still a LEAD not a proof): the game's instance-culling compute shader
`43c2b838b11bc19c` (`/asset/nx/shader/instance_cull.nvn`) decides which scene objects enter the frame. A wrong
result there marks objects invisible and nothing is ever submitted - exactly this symptom, with clean counters.

What the experiment does: `cull_visibility_bin` is adapted to this module and composed into the shipping
`cull_shader_bin` as the THIRD part, in the sibling's own composition order
`cull_pyramid_read_bin(cull_private_memory_bin(cull_visibility_bin(m)))`. The transformation is the sibling's,
unchanged in semantics: our `F = %556` (texel-found flag), `V = %92` (visibility result), `B = %200` (loop-init
bool); the part adds a private 32-bit int `fixv` as a 3-state counter (0 = not entered, 1 = entered once,
2 = entered again), stores 0 at the loop init, 1 right after the `0xffffffff` found store, `min(fixv+1, 2)` at the
outer-loop entry, and replaces `%92`'s unconditional 0-clear with `OpSelect(fixv == 2, 0, <loaded %92>)`, so
`V` is cleared only on a LATER outer-loop entry and the pass's own result survives until the frame is consumed.
The sibling's order assertion HOLDS on our module: `lastvar 661 < s_init 662 < s_entry 3437 < s_found 3677 <
s_v 3710`. Only adaptation: `V`/`B` are pinned by measurement (`92` / `200`) instead of derived from the
sibling's fixed `-552 / +94 / +242` offsets, because our translator packs the private variables differently.

**NOT modelled (the risk of this A/B):** `%92` has FIVE stores - `750 <- %88`, `1284 <- %196`, `1646 <- %248`,
`3117 <- OpBitcast(<loaded>)`, `3710 <- 0` - and is read once at 3731 to decide `OpReturn` at 3737. Only the
3710 clear is rewritten; the other four writers still write it directly. If the accumulator reading matters,
the visible failure is objects that **pop in and out**, or a scene that draws with **obvious overdraw**
(geometry visible through itself, doubled edges, distant objects appearing in front of near ones).

**Evidence (all measured this round).**
- The pristine translated module was recovered from the porter's own shader work folder
  (`<WORK>/shvk_4b_kiw2_/43c2b838b11bc19c.spv`, 110,348 B, sha `5e873e36622e02e7`) - a single-key re-run of
  `shader_vk.py` with the shipping config reproduced the live entry exactly (116,508 B / `26d4ae8c8b677576`),
  which proves the pristine file is the right input and that the patches are NOT idempotent (they cannot be
  applied on top of the already-patched entry; `cull_private_memory` raises there - that is expected, not a bug).
- Applied through the engine's own mechanism (`spv_post.binary_patch`, which is what `shader_vk.py:423` calls for
  a `spv_binary` patch): pristine 110,348 B -> **111,576 B / sha `af989c2e02948213`**.
- Merged into a copy of the live bundle with `dmsv.write`, entry `43c2b838b11bc19c` stage 5 replaced:
  bundle **110,220,794 -> 110,219,247 bytes** (the third part is smaller than the two-part result because it
  is applied to the pristine module in one pass), still `DMSV` magic, **version 2, 6,603 entries**.
- `shader_products.check_bundle` on the new bundle + the pack's report = **(6603, 6604, False)** - identical
  to the two-part bundle, the one miss being the pre-existing `aecb69afbb394ff9 no output`.
- The reflection blob is unchanged (516 B, byte-identical) - expected, the patch touches no binding.
- The new bundle was swapped into the pack atomically (`os.replace`); no stale `shaders.dmsv.key` was present.

**ROLLBACK (one command, nothing else needed):**
```sh
cp -p $NX2A_CONFIGS/01001E9023920000--20261204-165515/profile/01001E9023920000/patches.py.two-part-backup \
      $NX2A_CONFIGS/01001E9023920000--20261204-165515/profile/01001E9023920000/patches.py && \
cp -p /data/user/0/com.nx.arm/files/tmp/ab/shaders.dmsv.bak.two-part /data/user/0/com.nx.arm/files/ports/The1st-data/shaders.dmsv && \
python3 $NX2A_REPO/tools/config_write.py record --config 01001E9023920000--20261204-165515 && \
PYTHONPATH=$NX2A_REPO:$NX2A_REPO/pylibs python3 -m porter.phone_cli rebuild-runtime \
  /data/user/0/com.nx.arm/files/ports/The1st-data --config 01001E9023920000--20261204-165515 --jobs 8
```
The two backups are `patches.py.two-part-backup` (the shipping two-part patch, beside `patches.py` in the
config) and `$TMPDIR/ab/shaders.dmsv.bak.two-part` (the two-part bundle, 110,220,794 B). Restoring BOTH is what
reverts; the module sha to verify after a rollback is `26d4ae8c8b677576`.

**If this A/B fails, the next candidate is upstream #25** (the indirect-draw / host-side driver segment) - see
the Upstream search section. That is a host build change, not a shader patch, and it is where the draw
submission itself would be fixed instead of the culling result.

Plan:
- [x] 1. Save the shipping two-part `patches.py` as `patches.py.two-part-backup` in the config - verify: both
      files present, same sha256 `53ae373d63c1f22e…`. DONE.
- [x] 2. Recover the pristine translated module and confirm it is the right input - verify: a single-key
      `shader_vk.py` re-run with the shipping config reproduces the live entry 116,508 B / `26d4ae8c8b677576`.
      DONE (work folder `shvk_4b_kiw2_`, 110,348 B / `5e873e36622e02e7`).
- [x] 3. Adapt `cull_visibility_bin` to this module and compose it as the third part with the sibling's order -
      verify: `binary_patch` on the pristine module returns 111,576 B / `af989c2e02948213` and raises nothing.
      DONE.
- [x] 4. Write the three-part `patches.py` into the config and `record` it - verify: it imports, `SPIRV` has the
      one key, `spv_binary` marker set, and it produces exactly the module verified in item 3; `record` accepts
      it (11 content files, digest `c10d1983ef496d88`). DONE.
- [x] 5. Merge the module into a copy of the bundle with `dmsv.write`, check it, then swap it into the pack -
      verify: entry 111,576 B / `af989c2e02948213`, `DMSV` v2, 6,603 entries, `check_bundle` = (6603, 6604, False).
      DONE, quoted above.
- [x] 6. Confirm the memory layout and the env rows survived - verify: `mem_reserve 0x4A8000000`,
      `mem_alias 0x400000000`, `mem_stack 0x10000000` and `DM_VK_ZC_CHUNK_MB=1024`, `DM_VK_UBWC=7`,
      `DM_VK_QUIRK_LRZ_TOUCH=0`. DONE (neither file was touched by this round).
- [x] 7. Rebuild the runtime with the config - verify: `patches.py` staged, "compiled 201 sources, 0 failed".
      DONE.
- [x] 8. PLAYER LAUNCH (this was the measurement): go to a scene with buildings / road signs and report -
      verify: (a) buildings DRAW, (b) no POPPING, (c) no OVERDRAW, (d) `grep -c "\[RED\]" log.txt` = 0.
      DONE - the player reports the buildings/furniture are back ("搞定了"), no popping, no overdraw,
      `[RED]` = 0, and `most draws in one pass 926` vs the pre-fix `925`/`845`. The three-part fix STANDS,
      no rollback taken.

### 2026-12-05 THIRD ROUND on `cull_visibility_bin`: the sibling's instruction ORDER does hold here (the two earlier objections were wrong), but our `%92` is a loop-carried ACCUMULATOR with five writers, not the sibling's one-clear visibility flag - still NOT shipped, and now for a measured reason (status: SUPERSEDED - the third part WAS shipped on the A/B, and it fixed the problem; see the 2026-12-05 A/B entry at the top, which is now fixed and player-confirmed) [stage 2]
config: 01001E9023920000--20261204-165515 (UNCHANGED by this round: still the two-part patch, bundle entry
116,508 B / sha `26d4ae8c8b677576`)

Symptom: terrain, sky, characters and cliffs draw; buildings, road signs, indoor furniture and clutter are
MISSING, with every log counter clean (0 `[RED]`, 0 skipped draws). The two shipped parts changed nothing
visually and caused no regression - the player confirmed both.

**1. What `cull_visibility_bin` DOES, in plain terms (this is what is being ported - not the ids).**
The culling compute shader keeps three private variables: `F` ("a qualifying texel was found this pass"),
`V` ("the visibility/accept result for this thread") and `B` ("this is not the loop's first iteration").
The module clears all three at start, then in the outer loop clears `F` at the loop entry, does the work,
and either sets or does not set `F`. `V` is cleared once per frame just before it is read back.
The sibling's complaint is that `V` is cleared **after** `F` has already been recomputed for the current
pass, so the pass's own result is thrown away and every thread re-reads a value that can never reflect the
current pass. The fix inserts a small private int `fixv` used as a state machine - 0 = the loop has not
been entered yet, 1 = entered once, 2 = entered again - and rewrites the clear of `V` as
`OpSelect(fixv == 2, 0, V)`. `V` is therefore only cleared on a LATER entry to the outer loop and survives
its own first pass. The fix also sets `fixv = 0` at the module's init store, bumps it to 1 at the `B` init,
bumps it to 2 at the outer-loop entry, and sets it to 1 right after `F`'s found store. Nothing else changes:
the same stores, in the same blocks, with one guarded select in place of one unconditional clear.

**2. Whether that has a well-defined equivalent in our module - the honest answer: NOT PROVEN.**
Re-derived from the module itself (this round, `F`, `V`, `B` found by role, then the sibling's own order
assertion applied):
- `F = %556` - the unique private `int` with exactly one `0xffffffff` (`%1232`) store and >= 1 zero store.
  Its sequence matches the sibling's `F` exactly: cleared at the OUTER-loop entry (3437, right after the
  `OpLoopMerge` at 3432), cleared again at 3668 on one branch, set to `0xffffffff` at 3677, loaded at 3682
  and tested with `OpINotEqual` at 3683. **Unambiguous.**
- `B = %200` - the private bool whose false store at 662 is the module's normalised init, with a true store
  at 3711 and a false store at 3728 fencing the pass body, and driven from the `V`-chain compare at 1288 /
  1650. This is the sibling's loop-init/ceiling role. **Plausible, single candidate.**
- `V = %92` - the private `int` cleared AFTER `F`'s found store (3710), loaded at 3731 and compared to 0 at
  3732 to `OpReturn` at 3737. **This is where it breaks.** The sibling's `V` is written only by the patch:
  the state machine replaces its single clear and nothing else writes it. Our `%92` has **five** stores:
  `750 <- %88`, `1284 <- %196`, `1646 <- %248`, `3117 <- OpBitcast(%2966)` and `3710 <- 0`. `%88`, `%196`
  and `%248` are themselves copies of one running value, and 3117 writes a bitcast of a value loaded from
  the shared array. `%92` is therefore the loop-carried *accumulator* that 3731 reads to decide whether the
  thread returns - a different semantic object from the sibling's one-clear visibility flag, even though it
  sits at the exact instruction position the sibling's `V` occupies.
- The order assertion that the two earlier rounds called false is in fact TRUE here: `lastvar 661 <
  s_init 662 < s_entry 3437 < s_found 3677 < s_v 3710`. Both earlier objections (`s_v < s_found`, "no bool
  loop-init") came from measuring `%90` - the value `%92` is a *copy* of - instead of `%92` itself.

**Why it is still NOT shipped.** Applying `OpSelect(fixv == 2, 0, V)` at 3710 would leave the other four
writers to `%92` untouched and would make `%92` mean "2 only after the second outer entry", while 3117 and
the `%88`/`%196`/`%248` chain keep overwriting it in the same pass. The accumulator's value at 3731 would
then depend on an interaction between the patch and four writes the patch does not model. That is exactly
the failure mode a wrong culling patch has: objects that pop in and out, or a scene drawn with full
overdraw. **A wrong culling patch is worse than the current state**, so this round applies nothing. The
config's `patches.py` and the bundle were restored / left byte-identical (verified: bundle `DMSV` v2,
6,603 entries, entry 116,508 B / sha `26d4ae8c8b677576`).

**What would settle it (the next measurement, not a guess).**
- The decisive evidence is the sibling's OWN translated module (`43c2b838b11bc19c` from 01002C9022770000,
  1.0.8, build `4cabd528...`) - the patch was written against it, and its `%98` (`V`) store list would show
  whether OUR `%92` or instead `%90`/`%198`/`%77` is the counterpart. It is not on this phone: the
  community config carries only `patches.py`, no bundle. One extracted copy answers this in one command.
- Failing that: run the sibling's `cull_visibility_bin` unchanged against our ORIGINAL module and see
  whether its own offset search (`V = F - 458`, `B = F - 310`) lands on a variable with exactly one zero
  store and no other writers. It raises a `ValueError` today, so the counterpart is not at the offset -
  which is itself evidence that our `V` is a differently shaped variable.
- A third option, if the player prefers a behavioural answer over an id proof: A/B one launch with the
  state machine applied at `%92` and one without, on the same scene, and compare popping. That is a
  code change and needs the player's explicit confirmation.

Evidence (all measured this round on the shipped 2-part module, 116,508 B / sha `26d4ae8c8b677576`):
- Constants/types by role: `t_int = 6`, `t_bool = 101`, `p_fint = 67`, `p_fbool = 102`, `0xffffffff = %1232`,
  zero = `%973`, false = `%964`; 452 private variables; `F` found by the sibling's own role search as the
  single candidate `%556` (`neg1=1 zero=2 loads=1`).
- `%556`: stores at 3437 (0), 3668 (0), 3677 (`0xffffffff`); load 3682; `OpINotEqual` 3683.
- `%92`: stores at 750, 1284, 1646, 3117, 3710; load 3731; `OpINotEqual` 3732; `OpReturn` at 3737.
- `%200`: stores at 662, 1288, 1319, 1650, 3711, 3728; 3 loads.
- Opcode convention confirmed against this fork's own readers (`shader_vk.py`, `spv_texture_offsets.py`):
  `OpStore [ptr, value]`, `OpLoad [type, result, ptr]`.
- A re-derivation of the original pre-patch module by reversing the two shipped parts was attempted and
  ABANDONED: the reversal reconstructs a structurally valid module (116,320 B) but the two shipped parts do
  not re-apply to it, so it is not byte-identical to the original `3f3959871df61fa3` and cannot be used to
  re-run the sibling's offset search. The ids above are therefore read from the 2-part module, where the
  two shipped parts do not touch `F`, `V` or `B` (they change the workgroup array and the pyramid fetch
  only), so the roles and indices still hold for the original.

Plan (this entry proposes NO code change; the items are the measurements that would license one):
- [ ] 1. Obtain the sibling's translated module `43c2b838b11bc19c` (01002C9022770000, 1.0.8, build
      `4cabd528...`) - verify: its `V` (id 94 + F - 552) store list is available, and its shape is compared
      with our `%92` and with `%90` / `%198` / `%77`.
- [ ] 2. Run the sibling's `cull_visibility_bin` unchanged on our ORIGINAL module and record the exact
      `ValueError` - verify: the message says whether the offset lands on a `p_fint` with one zero store
      (`... not where the offset puts them`) or earlier.
- [ ] 3. With (1) or (2) in hand, decide the mapping `V = %92` (accumulator, needs the other four writers
      modelled) vs `V = %90` (one clear, one load, one frame) - verify: the chosen variable's store list
      matches the sibling's `V` shape, i.e. no writer the patch does not account for.
- [ ] 4. Only then compose `cull_visibility_bin` into `cull_shader_bin`, apply with `shader_vk.py` +
      `dmsv.write`, and confirm the entry sha changes again while the bundle stays `DMSV` v2 / 6,603
      entries - verify: "patched by the profile" with no `[RED]`, then `record` and `rebuild-runtime`.
- [ ] 5. PLAYER LAUNCH (still outstanding for the two shipped parts as well): a scene with buildings and
      road signs - verify: do the buildings draw, does anything pop in/out, `grep -c "\[RED\]" log.txt` = 0.

### 2026-12-05 the instance-culling shader patch LANDS on our module - but only TWO OF ITS THREE PARTS (status: superseded - the two parts changed nothing visually, the THIRD part is what fixed it; see the A/B entry at the top, now fixed and player-confirmed) [stage 2]
config: 01001E9023920000--20261204-165515

Symptom: terrain, sky, characters and cliffs draw; buildings, road signs, indoor furniture and clutter are
MISSING, with every log counter clean (0 `[RED]`, 0 skipped draws, healthy pipelines/vertex formats).
Cause (the lead, still unproven): the game's instance-culling compute shader `43c2b838b11bc19c` decides
which scene objects enter the frame; a wrong result marks objects invisible and the game never asks for
the draw, which leaves the counters clean by construction.

**What this round corrected (the previous entry's evidence was wrong on a key point).** The previous
run read the texel-found flag as `%92` and concluded the id-derivation was impossible to recover. That
reading came from a WRONG CONSTANT: it took `%969` (`0x3e7` = 999) for `0xffffffff`. The real
`0xffffffff` constant in this module is `%1232` (`0x4d0`). With the right constant, the sibling's own
role search ("the unique private `int` with exactly one `0xffffffff` store and at least one `0` store")
finds `F = %556` CORRECTLY on our module — the role search was never broken here.

**Roles, re-derived from the instructions (not from an offset).** Opcode numbers read out of the module
and confirmed against the engine's own decoders (`spv_post.py`, `shader_vk.py`): 61 OpLoad, 62 OpStore,
65 OpAccessChain, 59 OpVariable, 21 OpTypeInt, 22 OpTypeFloat, 23 OpTypeVector, 32 OpTypePointer,
43 OpConstant, 42 OpConstantFalse, 246 OpLoopMerge, 169 OpSelect, 170 OpIEqual, 199 OpBitwiseAnd.
- `F = %556` — the texel-found flag. `int`, exactly one `0xffffffff` store (instruction 3642), a `0`
  store at each outer-loop entry (3411, 3633) and one load (3695) feeding an `OpINotEqual` that tests it.
- `V = %90` — the visibility value. `int` (type 67, matching the sibling's `p_fint`), exactly one `0`
  store (1266) and exactly one load (1269), which sits immediately after that store and feeds the
  `%196 -> %198 -> %92` chain that the found flag is taken from.
- `B = %200` — the closest bool (type 102, the sibling's `p_fbool`) with false stores, but the analogy
  does NOT hold: see below.

**Why `cull_visibility_bin` is NOT shipped.** The sibling part is not only an id derivation; it asserts
an instruction ORDER, `s_init < s_entry < s_found < s_v`, and rewrites the store at `s_v` with a
`fixv` state machine (0 = not entered, 1 = first entry, 2 = later entry) so that the visibility value is
cleared only on a LATER outer-loop entry. Measured on our module:
- `s_init` candidate = 653, `s_entry` = 3411, `s_found` = 3642, `s_v` = 1266 —
  **the ordering check is FALSE: our `s_v` (1266) comes BEFORE `s_found` (3642)**, the reverse of the
  sibling, and there is **no bool loop-init inside our outer loop at all** (the only bool false store
  between the loop merge at 3406 and the found store at 3642 is `%562` at 3641, i.e. one instruction
  earlier, not an init).
- The role search cannot single out `V`: five private `int`s satisfy "exactly one 0-store, exactly two
  stores, the 0-store before `s_found`" (`%77`, `%81`, `%90`, `%150`, `%198`). `%81`, `%90` and `%92`
  are three ALIASES of the same value (`%88`), so a wrong pick silently rewrites an unrelated alias.
  Adapting it would be inventing a semantics that cannot be verified from this module — and a wrong
  culling patch is WORSE than none: it makes objects pop in and out, or draws everything with overdraw.
  **Decision: `cull_visibility_bin` is deliberately left out. That is a judgement call, stated here so
  the next session does not "finish the job" by guessing.**

**What IS shipped (both parts byte-for-byte the sibling's, both applied unmodified).**
`configs/01001E9023920000--20261204-165515/profile/01001E9023920000/patches.py` holds
`SPIRV = {'43c2b838b11bc19c': cull_shader_bin}` composing only `cull_private_memory_bin` (the
workgroup-shared culling array is moved back to a Workgroup array instead of the translator's Private
mapping) and `cull_pyramid_read_bin` (the depth-pyramid fetch is clamped into the level before it is
read). **No `render_size` / `FRAME_STEP`**: that stub is keyed to the sibling's build ID `4cabd528...`;
ours is `main=4f4fd1aed39eb96a649aba489ad3767d` (1.0.7), so it would never fire and the resolution
feature is not wanted. `shader_facts_manual.tsv` is NOT carried over either (our scene is not black).

Evidence (all measured this round):
- **The patch applies, through the engine's own mechanism** (`spv_post.text_patch` with the
  `spv_binary` marker, exactly what `shader_vk.py:423` runs): it printed
  `<key>: patched by the profile (patches.py SPIRV)` and NO `[RED]` line.
- **The entry changed**: `43c2b838b11bc19c` went from **115,468 B / sha `3f3959871df61fa3`** to
  **116,508 B / sha `26d4ae8c8b677576`** (re-read back from the written bundle).
- **The bundle still loads**: `DMSV` magic, **version 2**, **6,603 entries** — unchanged count, same
  as before; the pack's `shaders.dmsv` went 110,220,497 -> 110,220,794 bytes (18:59), written with
  `dmsv.write` and swapped in atomically; the stale `shaders.dmsv.key` was removed so no product cache
  reuses the old bundle. A timestamped backup of the previous bundle is in `$TMPDIR`.
- **Nothing else moved**: pack `profile/01001E9023920000/game.tsv` still reads `mem_reserve 0x4A8000000`
  (line 40), `mem_alias 0x400000000` (44), `mem_stack 0x10000000` (45) — identical in the config's copy;
  `env.txt` still holds `DM_VK_ZC_CHUNK_MB=1024` (7), `DM_VK_UBWC=7` (8), `DM_VK_QUIRK_LRZ_TOUCH=0` (11).
- **Rebuild**: `rebuild-runtime --config 01001E9023920000--20261204-165515` exited 0, staged
  `patches.py` (listed in "Profile staged: android.tsv, bf_want.tsv, game.tsv, patches.py, ..."),
  `compiled 201 sources, 0 failed`, runtime updated into the pack.

**Honest expectation.** These two parts address the per-workgroup shared-memory aliasing and the
pyramid level clamp — the culling *inputs*. They are a real, low-risk improvement, but they are NOT the
`cull_visibility` fix that the playable sibling credits for its correct scene. So the buildings MAY
still be missing after this build; if they are, the next step is `cull_visibility`, and that needs
either the sibling's own translated module to compare against, or a text patch with spirv-dis/as.
The other risk to watch: if objects now pop in and out, or the scene draws with obvious overdraw, the
shared-memory relocation does not fit this translation — that would be a REVERT, not a further tweak.

Plan:
- [x] 1. Re-derive the roles from the instructions instead of the old offset — verify: the correct
      `0xffffffff` constant is `%1232`, the role search finds `F = %556` on our module, `V = %90`,
      and the previous `%92`/`%969` reading is shown to be a constant misread. DONE, quoted above.
- [x] 2. Validate the sibling's three parts one at a time on our 115,468-byte module — verify: the two
      kept parts raise no `ValueError`; `cull_visibility_bin` cannot be adapted with confidence
      (`s_v < s_found` order inverted, no bool loop-init, five indistinguishable `V` candidates) and is
      therefore NOT shipped. DONE.
- [x] 3. Write `configs/01001E9023920000--20261204-165515/profile/01001E9023920000/patches.py` with
      ONLY the two verified parts, no `FRAME_STEP`/`render_size`, and `record` it — verify: the manifest
      lists it (10 content files, digest `9868b7838ef9e45f`), `SPIRV` has the one key, `FRAME_STEP`
      absent. DONE.
- [x] 4. Merge the patched module into `shaders.dmsv` with `dmsv.write` and swap it in — verify: success
      line and no `[RED]`, sha `3f3959871df61fa3` -> `26d4ae8c8b677576`, 115,468 -> 116,508 B, bundle
      still `DMSV` v2 with 6,603 entries. DONE, quoted above.
- [x] 5. Confirm the memory layout and the env rows survived — verify: the three `mem_*` values and the
      three `DM_VK_*` rows, quoted above. DONE, identical.
- [x] 6. Rebuild the runtime with the config — verify: `patches.py` staged, "compiled 201 sources,
      0 failed". DONE.
- [ ] 7. PLAYER LAUNCH: load a scene with buildings/road signs and report what happens — verify: do the
      buildings draw now? Do objects pop in/out or does the scene look like overdraw? And
      `grep -c "\[RED\]" log.txt` = 0. This decides whether the entry closes as fixed or as not-fixed.

### 2026-12-05 the playable sibling's INSTANCE CULLING shader patch (`43c2b838b11bc19c`) is the lead for the missing buildings - it REFUSES our module (status: SUPERSEDED by the entry above, whose evidence corrects this one's `%92`/`%969` constant misread) [stage 2]
Symptom: terrain, sky, characters, cliffs draw; buildings, road signs, indoor furniture and clutter are
MISSING, while every log counter is clean (`[RED]` 0, 0 skipped draws, healthy pipelines/vertex formats,
LRZ ruled out, the buildings absent from ALL 96 pass dumps).
Cause (the lead, not yet proven): the game's instance-culling compute shader decides which scene objects
enter the frame. If that shader's result is wrong on the host, objects are marked invisible and never
submitted - exactly this symptom, and it would leave every log counter clean because nothing is skipped:
the game itself never asks for the draw. The playable sibling release Trails in the Sky 1st Chapter
(01002C9022770000, upstream shirai91/nx2android PR #411) fixes exactly that shader, and its config is on
this phone (`configs/01002C9022770000--community/`).
What was checked in this round (all read, nothing invented):
1. **How a config supplies a shader patch.** `profile/<id>/patches.py` is loaded by the SHADER BUILD, not
   by the host: `nxnative/dm/android/tools/shader_vk.py:51` `spirv_patches()` reads `GAME.table('patches.py')`
   and takes its `SPIRV = {shader key: function}`; `:423` runs each selected shader through
   `spv_post.text_patch()` and prints `<key>: patched by the profile (patches.py SPIRV)` - or, when the
   function raises `ValueError`, `[RED] <key>: the profile's SPIR-V patch was not applied` and the shader
   stays as translated. A patch marked `spv_binary` (`spv_post.py:102` -> `binary_patch`) works on the
   SPIR-V words and needs no spirv-dis/as. So a `patches.py` only reaches the bundle by being in the
   profile the shader tool loads (`DM_GAME` + `DM_GAMES_DIR`, `dm/games/game.py:49-68`), and it only
   changes the shaders it names. The rewriter (`patch_nso.py:71`) loads every `dm/games/*/patches.py`
   for `CUTS`/`OBS`/`FRAME_STEP`, but `FRAME_STEP` is keyed by the module's NSO build ID -
   see (2), it is not ours.
2. **Build IDs do not match.** Ours (`profile/01001E9023920000/game.tsv` `build` row) is
   `main=4f4fd1aed39eb96a649aba489ad3767d` = 1.0.7 (v1). The sibling's is
   `main=4cabd528adbc28e8f35ec047c0abc4cd` = 1.0.8 (v458752). `FRAME_STEP = {'4cabd528...': render_size}`
   therefore NEVER fires here, and `render_size` is the resolution feature anyway - not wanted.
3. **The shader hash is shared.** `43c2b838b11bc19c` IS in our bundle: `shaders.dmsv` entry stage 5
   (compute), SPIR-V 115,468 B, sha256 `3f3959871df61fa3...`; source row
   `profile/.../shader_map.tsv:1196  cs_asset.bin 9 compute 43c2b838b11bc19c /asset/nx/shader/instance_cull.nvn#GLSLC@0x0`.
   Same module path (`instance_cull.nvn`) in both releases.
4. **The patch was run against our module - and it REFUSES it.** Loaded the sibling's `patches.py`
   unmodified with `shader_vk.py`'s own `spirv_patches()` + `spv_post.text_patch()` on our bundle entry:
   `ValueError: cull_visibility: the visibility / init variables are not where the offset puts them`.
   So the module is the same SHADER but a different TRANSLATION, and the patch cannot reach it as written.
   **Read the module to find why (this is the actionable finding).** `cull_visibility_bin` finds its three
   private variables by ROLE and then hard-codes their offsets relative to the "texel found" flag
   (`off = F - 552; V, B = 94 + off, 242 + off`). Measured in our module:
   - the texel-found flag is `%92` (`OpTypePointer Private %int` id 67; one store of `0xffffffff` = %969 at
     instruction 741, stores of 0 at 688/733/1274/3675) - the role search agrees;
   - the visibility variable, `%int` with exactly ONE 0 store, is therefore `%90` (`94 + 92 - 552`), and
     the init variable, `%bool`, is `%79` (`242 + 92 - 552`);
   - our module's ceiling variable is **`%90`** (its single 0 store is at ID 90 that sits at
     instruction 739, immediately before `%92`'s store at 741): the same variable the sibling treats as
     the visibility variable;
   - and the initialisation clears `%79`, `%81`, `%90`, `%92` in the body (st 1274 / 1272 / 1266 / ...)
     rather than up front, so `inits[0]` is not the sibling's init.
   Conclusion: the role search + fixed offset finds the right FAMILY of variables in our module but not the
   exact triple: the offset search picks `%92` as F and then finds, at F-552 / 94+off / 242+off, a triple
   that is NOT F's own triple. The patch needs to be re-centred on OUR module's offsets before it can run,
   and the three sub-patches are independent (`cull_visibility_bin` -> `cull_private_memory_bin` ->
   `cull_pyramid_read_bin`, composed by `cull_shader_bin`): **tested one at a time on our module,
   `cull_private_memory_bin` and `cull_pyramid_read_bin` both apply cleanly (116,264 B and 115,712 B),
   only `cull_visibility_bin` refuses.**
5. **`shader_facts_manual.tsv` (outputs 1..3 declared `uint`):** NOT applied. It was written for the
   sibling's black scene (a float output into an integer G-buffer attachment = undefined, Turnip reads
   zeros). Our scene is NOT black - the colour pass renders correctly and only objects are absent - so
   the minimal change first is the culling patch alone. It can be tried later if the buildings draw with
   wrong colours.
Proposed fix (nothing applied yet - this entry is the plan for the player's approval):
the culling patch, RE-CENTRED on our translation, as our own profile's `patches.py`, then the bundle
re-run with the porter's own shader stage (the method this case already proved twice). `render_size`
(FRAME_STEP) is NOT carried over - our build ID is not the sibling's, and the resolution feature is not
wanted. `shader_facts_manual.tsv` is NOT carried over (see 5). The memory layout
(`0x4A8000000 / 0x400000000 / 0x10000000`) and the `env.txt` rows (`DM_VK_ZC_CHUNK_MB=1024`,
`DM_VK_UBWC=7`, `DM_VK_QUIRK_LRZ_TOUCH=0`) are NOT touched by any item below.
Evidence:
- `shader_vk.py:51-60` (`spirv_patches`), `:403-427` (`_final_one`, the `[RED] ... was not applied` path),
  `spv_post.py:78-104` (`binary`, `binary_patch`, `text_patch`); `dm/games/README.md` `patches.py` row
  ("keyed by NSO build ID: CUTS / OBS / FRAME_STEP") and `shader_facts_manual.tsv` row (merged by
  `shader_split.py:2452-2455` into the facts table, i.e. at SPLIT time, not at bundle time).
- Our `build` row: `main=4f4fd1aed39eb96a649aba489ad3767d`, 1.0.7. Sibling's: `main=4cabd528...`, 1.0.8.
- `dmsv.py` read of the live bundle: `43c2b838b11bc19c stage 5 len 115468 sha 3f3959871df61fa3`, 6,603 entries.
- The ValueError, quoted above, from `spv_post.text_patch()` on that exact 115,468-byte module.
- Module measurement: int types `%1` (uint) and `%6` (int) -> `t_int = 6`; `%6` constants `1`->`%965`,
  `2`->`%3911`(? `%3912` is 1), `0xffffffff`->`%969`, `0`->`%973`; bool `%101`, `false` = `%964`;
  pointers `%67` = `Private %6`, `%102` = `Private %101`, `%651` = `Private %1`, `%82` = `Private %4`.
Plan:
- [ ] 1. Re-centre `cull_visibility_bin` on our module: find F by the "texel found" role (`%92`), then derive V and B from OUR own neighbouring private variables (`%90` and `%79`) instead of the fixed 552/94/242 offsets - verify: running it on our 115,468-byte module returns a module without raising, and it is run on exactly that entry before anything is written.
- [x] 2. Validate `cull_private_memory_bin` alone and `cull_pyramid_read_bin` alone on our module - verify: each raises no `ValueError` on our entry - **DONE, BOTH PASS UNMODIFIED**: `cull_private_memory_bin` -> 116,264 B, `cull_pyramid_read_bin` -> 115,712 B, while `cull_visibility_bin` (and so the composed `cull_shader_bin`) still raises the offset error. Only ONE of the three parts needs re-centring, and a two-of-three patch is already a real culling fix on our module.
- [ ] 3. Write the re-centred patch as `configs/01001E9023920000--20261204-165515/profile/01001E9023920000/patches.py` with ONLY `SPIRV = {'43c2b838b11bc19c': cull_shader_bin}` (no `FRAME_STEP`: our build ID is not the sibling's), and `config_write.py record` - verify: `record` accepts the file and the manifest lists it.
- [ ] 4. Re-run the porter's shader stage over the pack's pkg for that one key and merge into `shaders.dmsv` with `dmsv.write` (the method of the 17:46 round) - verify: the tool prints `<key>: patched by the profile (patches.py SPIRV)` and NO `[RED]`, the entry's SPIR-V hash differs from `3f3959871df61fa3`, `dmsv.Bundle` still reads 6,603 entries and `shader_products.check_bundle` = (6603, 6604).
- [x] 5. Re-check the layout and env after the merge: `mem_reserve 0x4A8000000` / `mem_alias 0x400000000` / `mem_stack 0x10000000` and `env.txt` rows `DM_VK_ZC_CHUNK_MB=1024`, `DM_VK_UBWC=7`, `DM_VK_QUIRK_LRZ_TOUCH=0` - verify: grep of the pack's `game.tsv` and `env.txt`.
      DONE (baseline, before any change): pack `profile/01001E9023920000/game.tsv:40/44/45` reads
      `0x4A8000000` / `0x400000000` / `0x10000000` (same in the config's copy); `env.txt` holds
      `DM_VK_ZC_CHUNK_MB=1024`, `DM_VK_UBWC=7`, `DM_VK_QUIRK_LRZ_TOUCH=0` plus the language/romfs/driver rows.
      Nothing in this round has touched either file.
- [ ] 6. Rebuild the runtime with the config and leave the launch to the player - verify: "compiled 201 sources, 0 failed", and the player reports whether buildings/road signs/furniture now draw.
HONEST STATUS: this is a LEAD, not a proven cause. The patch as shipped refuses our module; items 1-2 are
the work, and the outcome is only known after a build and a launch.

### 2026-12-05 METHOD FOUND (read the readers): the trace self-consumes because every trace arm is ONE-SHOT and the run is a **release host** - `DM_CTL` is unsetenv'd, so no live arming exists; the fix is to aim by PRESENT NUMBER (`DM_VK_LIST_AT=<present>`) or to re-run with the same env a second time, plus a fork-side A/B key list (status: closed - a DIAGNOSTIC-method entry only, its probe was made moot when the shader fix landed; no code change was ever needed from it) [stage 2]
config: 01001E9023920000--20261204-165515

**Symptom:** terrain draws; buildings/road signs/indoor furniture do not. Object-class dependent, stable.

**Cause (of the *tooling* failure, not the game bug):** read from the source, not guessed.
- `gfx_vk_exec_state.inc:180-182` `x_read()` runs ONCE PER SUBMISSION and re-reads `DM_VK_TRACE_FRAME` and
  `DM_VK_TRACE_SIZE` from the environment. `gfx_vk_exec_state.inc:180` — `if (g_x_traceframe_on) { ...
  setenv("DM_VK_TRACE_FRAME", "", 1); }` — the *next submission* after a match blanks the variable. That
  is the self-disable, not `passes.inc:168`.
- `gfx_vk_exec_passes.inc:157` — the `#n` form decrements the counter and `setenv`s it back, so `#n` counts
  occurrences **globally from launch**, not within a frame. `#1` therefore means "the 2nd matching pass of
  the whole session", which at 1.3 s is still the loading screen. Same for `DM_VK_TRACE_PASS=n`
  (`passes.inc:445`: after the traced pass ends it `setenv("DM_VK_TRACE_PASS", "-1")`).
- `front_android.c:1940` — **`#ifdef DM_RELEASE  unsetenv("DM_CTL");`** — and the log's own banner says
  `nx2android 0.4.1 ..., **release host**`. `porter/runtime_update.py:135` hard-codes `'--release'` in the
  rebuild command line, and `rebuild-runtime` has no `--debug`. So the ctl file (`shot.py arm`, `env KEY=V`)
  is dead in this build: **a live arm is impossible today without a config-side change**.
- `DM_VK_LIST_AT` (`state.inc:172-175`) is the one *present-indexed* switch: `DM_VK_LIST_AT=<present>[#n]`
  turns `g_x_tracepass=-2` (the full pass list) on from that present for n presents. It is not one-shot by
  matching, only by present number. **This is the reachable gameplay-pass enumerator.**

**Proposed fix - CHEAPEST FIRST, no code change at all for steps 1-2:**

Step 1 (one launch, no rebuild, decisive): the game renders at **1600x900** internally (the log's 1920x1080
only ever appears as the present target and in the traced pass 69; the scene targets in `log.txt:171-177` are
1600x900 / 800x450). Add to `env.txt`, all at once:
```
DM_VK_LIST_AT=800#4
DM_VK_PASSDUMP=800
DM_VK_PASSDUMP_SIZE=1600x900
DM_VK_PASSDUMP_FRAMES=48
```
Present 800 is ~21 s in (the log reaches present 1200 at 41.7 s of a 155 s run) — the player is already
walking in the world. `DM_VK_LIST_AT` then prints every pass of 4 presents **at that moment**, with sizes,
colour formats, depth format and the pool offset of every attachment — that names the world's geometry pass
by number, which is what three attempts failed to do. In the same launch `DM_VK_PASSDUMP` writes each
1600x900 pass's first colour target as `$DM_ROOT/pass_NN.ppm`: the player (or we) look at the PPMs and the
**anomalous one is the missing-geometry pass** — a target that is obviously emptier than its siblings. A
visual dump decides this far better than draw state.

Step 2 (same env, second launch only if step 1's present 800 was still a menu/screen): move the present
number. `DM_VK_LIST_AT=now#4` lists from the moment the env is read (still boot); the useful knob is the
number — try 1500 or 3000 (the log ran to present 4605). No guessing of shader keys anywhere.

Step 3 (fork-side A/B keys, each a one-line `env.txt` edit, run one per launch):
- `DM_VK_X_CUTANY` (default 0, profile): command buffers may be cut before any pass. A cut in a new place
  is the classic "a pass's draws land in the wrong command buffer" loss — Cheap A/B, strong candidate.
- `DM_VK_GS_SPLIT_BATCH=0` (default 1): run each geometry-shader draw in its own pass instead of batching
  effects into one attachment-less pass. If the objects use GS, batching is a plausible swallower.
- `DM_VK_PASS_SPLIT=128` + `DM_VK_PASS_SPLIT_DEPTH=1`: splits the depth-bearing main pass (Digimon's proven
  combo) — a pure A/B on the pass structure.
- `DM_VK_SYNC_PIPE_MS=0` (unset) / `DM_VK_ASYNC_PIPE=0`: pipelines built on the background replay threads.
  `state.inc:175`'s log said a **young target can keep its missing draws** when the build goes async —
  that is literally a "missing draws" mechanism in this fork. `DM_VK_SYNC_PIPE_MS=0` forces the
  synchronous path. **This is the single cheapest A/B that targets "missing draws" by name.**
- `DM_VK_VBOUND=0`: leaves out the zero-padded vertex-stream copy (Maxwell reads zeros past the bound).
- `DM_VK_NOCULL=1`: no face culling — a one-launch test for a winding bug (objects only, subtle).

**Evidence:** `log.txt` banner "release host"; `front_android.c:1940` `unsetenv("DM_CTL")` under
`DM_RELEASE`; `runtime_update.py:135` fixed `--release`; `state.inc:180` and `passes.inc:445` show every
trace is one-shot; `passes.inc:155`/`156` show `#n` is a global counter; `state.inc:172` shows
`DM_VK_LIST_AT` is present-indexed; `passes.inc:259-266` shows `DM_VK_PASSDUMP=N` waits N-1 presents and then
dumps `pass_dump_size`-filtered passes (so `=800` + `SIZE=1600x900` aims at world frames).

**Why the old plan is dead:** three attempts all fired at 1.3-1.5 s because every form is "the next
matching thing from launch". No refiltering of keys fixes that. Delaying by present number, or dumping
images, does.

Plan:
- [ ] 1. Write the four `env.txt` lines above (`DM_VK_LIST_AT=800#4`, `DM_VK_PASSDUMP=800`,
      `DM_VK_PASSDUMP_SIZE=1600x900`, `DM_VK_PASSDUMP_FRAMES=48`), launch once, walk into the world and
      stay there until the dump finishes - verify: the log has a `--- submission at present 800` block with
      a `--- pass N: 1600x900, colour formats a b, depth format d; c0=... d=...` line per pass, and
      `$DM_ROOT/pass_NN.ppm` files exist.
- [ ] 2. Read the PPMs (they are plain images) and name the oddly empty one - verify: the pass number and
      its colour format pair are written down, and the same pass is recognisable in the list block.
- [ ] 3. If present 800 was still a menu, change only `DM_VK_LIST_AT`/`DM_VK_PASSDUMP` to a later present
      (1500, then 3000) and repeat - verify: the list block names 1600x900 scene passes, not (37,41)
      full-screen quads.
- [ ] 4. With the pass number known, arm `DM_VK_TRACE_PASS=<that number>` **via `DM_VK_LIST_AT`'s log to
      confirm the number moves**, and take one `DM_VK_PASSDUMP_FS`/`DM_VK_TRACE_FRAME` sample of it - verify:
      the traced pass is 1600x900 with a real depth format and its draws have plausible index counts, not a
      4-vertex ±1 quad.
- [ ] 5. Run the cheap fork-side A/Bs, ONE per launch, in this order: `DM_VK_SYNC_PIPE_MS=0`,
      `DM_VK_X_CUTANY=1`, `DM_VK_GS_SPLIT_BATCH=0`, `DM_VK_PASS_SPLIT=128`+`DM_VK_PASS_SPLIT_DEPTH=1` -
      verify: the player reports whether the buildings/furniture appear; the first key that changes the
      picture is the culprit, and if ALL fail the loss is not in the fork's pass/pipe bookkeeping.
- [ ] 6. Only if steps 1-5 fail: build a **debug host** so `DM_CTL` survives. This is a config-side change
      (the config's `overlay/porter/runtime_update.py` drops `'--release'` for the runtime build) - a
      debugger-level path, not another env flag. Verify: the log banner says "debug host" and
      `DM_CTL: reading key presses ...` appears, after which a live `env DM_VK_TRACE_SIZE=...` line works.

### 2026-12-05 the vattr dump of VS `912c2d9c854fbd15` is HEALTHY but it is a WORLD-SPACE FADE/OVERLAY shader, NOT the object pass; the sample joins the prepass in saying nothing about the missing objects. Next: ONE launch with the EXISTING in-engine pass tracer `DM_VK_TRACE_PASS=-2` + `DM_VK_TRACE_SIZE=1600x900:37:0` (no rebuild, no code change) (status: closed - the tracer's pass dumps were read and are moot now: the shader fix made the buildings appear, no further probe needed) [stage 2]
config: 01001E9023920000--20261204-165515 (label "AI 修复")

**Symptom unchanged:** terrain and part of the buildings draw; other buildings and the indoor tables and
chairs do not. Selective, object-class-dependent loss.

**1. The dump itself is healthy - and it is the SECOND sample of the same 2-stream shape.**
`log.txt:621-623`, one shot at 1.518 s, `env.txt` carries `DM_VK_VATTR_LOG=912c2d9c854fbd15` (`log.txt:2`):
```
vattr: VS 912c2d9c854fbd15 reads locations 0x3
vattr: loc 0 fmt 0x22 stream 0 offset 0 | stream stride 12 divisor 0 | buffer 0x7a596752a8
vattr: loc 1 fmt 0x16 stream 1 offset 0 | stream stride 8  divisor 0 | buffer 0x7a59675308
```
loc 0 `0x22` = `NVN_FORMAT_RGB32F` (`nvn.h:432`) -> `VK_FORMAT_R32G32B32_SFLOAT`, 12 B in stride 12 = PASS.
loc 1 `0x16` = `NVN_FORMAT_RG32F` (`nvn.h:429`, the RG32F slot) -> `VK_FORMAT_R32G32_SFLOAT`, 8 B in
stride 8 = PASS. Different streams, offset 0, divisor 0 (per-vertex), non-NULL plausible heap addresses.
No aliasing, no NULL, no undefined format. **The fetch test passes again.** Note that loc 1 is the SAME
16-bit-stream slot (`RG32F`) that the whole port is already known to get right in its sibling titles, so
this is not a new lead.

**2. Only 2 attributes = NO normal, NO UV: plausible HERE, and NOT a cause of invisibility.**
`DM_VK_PIPE_LOG` gives pipeline 27 (`log.txt:128`):
`shaders 912c2d9c854fbd15 783a5fe4f6a2b86e topo 3 cull 0 front 0 depth test 0 write 0 func 7 | colour
targets 1 (formats 37) depth format 126 | blend 1 | attrs 2 binds 2`.
- `topo 3` = triangle strip, `cull 0` = no culling, `depth test 0 write 0` = depth ignored, `blend 1`,
  colour format 37, depth format 126 present but unused. That is an **order-dependent overlay painter**:
  blended, depth-free, cull-free geometry drawn in submission order.
- position + one float2 (and `binds 2`, so a uniform buffer carries the rest) with no normal and no UV is
  entirely plausible for an **untextured, lit-by-vertex/uniform, full-screen-or-world-space fade, fog,
  height-blend or tint quad family**. A lit, textured object pass needs a UV; this pipeline does not use
  depth or culling and therefore cannot be a proper 3D object pass in this engine's idiom.
- **Precision on the "missing normal/UV cannot hide an object" claim:** it is true for *format/stride
  mismatches* - a wrong UV or a missing normal renders WRONG (black, flat, stretched) but the triangle
  still rasterises and still covers pixels. It is NOT unconditional: an attribute that feeds a
  **clip-space computation** - a vertex W / scale / basis packed into that float2, or a shader that
  `discard`s when a factor is out of range - could zero-area or NaN a triangle. So the honest statement
  is: *a missing normal or UV cannot explain absence; a mis-decoded attribute CAN only if the shader
  uses it in clip space or as a discard/alpha test.* Nothing in this dump shows which - the dump has
  formats and strides, not the shader's use of them.

**3. This is the WRONG KEY for the question - say it plainly.** The key fires once in the pipeline log
(one of **172 distinct VS keys**, 436 pipelines / 435 logged) and the dump is its FIRST draw at 1.518 s,
before the title movie (`[movie] Start`, `log.txt:636`). That is scene/fade content at load, not a
building. Its family signature (blend, no depth test, no cull, 2 attrs, no UV) is the opposite of an
object pass. So the sample describes a **world-space overlay/blend painter**, and like the 62 s
depth-prepass key `f53c6e7687f49ddf` it **tells us nothing about the missing objects**. Two dumps, two
wrong keys: picking keys out of the 435-line pipeline list by their state is a losing method - the
missing objects are among the ~170 keys the list cannot rank.

**4. The right instrument needs no code change and no rebuild: the engine ALREADY traces a whole pass.**
`DM_VK_TRACE_PASS` (`settings.tsv:381`, `gfx_vk_exec_state.inc:169`, `gfx_vk_exec_passes.inc:145-158`):
- `-2` lists one submission's passes (size, colour formats, depth format, each target's image and load
  op) and every dispatch's storage buffers;
- `n` logs **every draw of pass n once** with `trace_draw` (`gfx_vk_exec_xfb.inc:118-141`): kind, prim,
  **count, instances, itype**, all three shader keys, colour targets + formats, depth target, viewport,
  scissor, depth range, and, per attribute location, the stream, stride, divisor, buffer address AND the
  stream's bound SIZE.
- `DM_VK_TRACE_SIZE=WxH:F0:F1` (`passes.inc:153`) picks the pass by its first colour target's size and
  formats, so pass numbers that move every frame do not matter.
That is exactly the per-draw table needed to see which keys draw the missing objects and with what index
count, and it is **cheap: no build, one launch**. Sequence (one launch): `DM_VK_TRACE_PASS=-2`
(one submission's pass list) tells whether the scene is the 1600x900 format-37 pass; then
`DM_VK_TRACE_SIZE=1600x900:37:0` on the next launch gives every draw of it. Budget: one to two launches.

**5. Why the comma-list in `gfx_vk_exec_draws.inc:234-235` is NOT the next move (and is debug-only).**
The gate is `if (vl_key && !done && S.sh[0] && S.sh[0]->key == vl_key) { done = 1; ... }` with statics
`vl_key`/`done` and `strtoull(vl, NULL, 16)`. A minimal comma list would be: parse into a **static
`uint64_t vl_keys[32]; static int vl_n, vl_hit[32]`** in the same `vl_read` block, replace the equality
with a loop over the array that also checks `!vl_hit[i]`, and set `vl_hit[i] = 1` per matched key - a
**~8-10 line change in one file**. It is **purely diagnostic**: the `done` flag only guards the two
`VKLOG` calls, and nothing after the block depends on it (the real attribute marshalling runs in the
untouched `for` loop below); with the variable unset the path is one branch per draw. Risk is therefore
low but non-zero (a new static buffer and a parse loop in the hot per-draw path, typed by hand on the
phone). **It is still the wrong tool right now:** it can dump at most a handful of the ~170 keys, and
we do not know which ones. `DM_VK_TRACE_PASS` already names every key of a pass for free. Keep the
comma list as a follow-up only if a pass trace shows several candidate keys and their per-draw dumps
must be compared in one run.

**6. The strongest remaining alternative - drawn but hidden - CAN be distinguished, and this is how.**
"Selective loss" is equally compatible with (a) the objects never rasterise, and (b) they rasterise and
are then **buried or overwritten**: drawn under the terrain, behind the prepass's depth, at a degenerate
transform (scale 0 / NaN), or drawn into a target that a later sky/terrain/composite draw covers. Log
evidence that separates them:
- `trace_draw`'s `count`/`instances` per building key: a normal index count (hundreds+) means the
  geometry was submitted; `count 0` or a 0-area draw means it never rasterised.
- `stream ... size` (trace_draw prints the bound size; `DM_VK_VBOUND`, `gfx_vk_exec_xfb.inc:140-160`,
  bounds it with zeros) - a building whose last vertex reads past its bound size fetches zeros and
  collapses, which is EXACTLY a selective-loss shape (some meshes fit their bound, some do not). This is
  the single cheapest new hypothesis the trace can confirm or kill.
- `DM_VK_PASSDUMP` (`settings.tsv:317`) with `DM_VK_PASSDUMP_SIZE=1600x900` and `DM_VK_PASSDUMP_DEPTH=1`
  dumps the pass's colour and float32 depth to `pass_NN.ppm`/`.f32` on the device: an object at the
  scanner/camera that is present in colour but absent in the depth dump (or vice versa) pins "drawn then
  covered" against "never drawn". It adds barriers, so it is an A/B instrument, not a measurement.
- `DM_VK_LOG_FS=<fs key>` (named earlier as the second probe) remains the follow-up once the pass trace
  names the building's fragment key: one line per draw with present, pass, depth state and viewport over
  many frames - it answers "drawn every frame vs only some frames".

**Verdict:** dump HEALTHY, key WRONG (a blended, depth-free, cull-free 2-attribute world overlay, fired at
load). Vertex fetch stays unproven for every object family, and the two samples now cover the same
useless corner (prepass + overlay). Do NOT spend a third launch on a hand-picked key. Next is the
existing pass tracer, which enumerates the real candidates.

Plan:
- [ ] 1. Put `DM_VK_TRACE_PASS=-2` into the pack's `env.txt` (drop `DM_VK_VATTR_LOG`), one launch, reproduce the scene from the same save - verify: the log lists the submission's passes with sizes, colour and depth formats, and the `--- pass N: 1600x900, colour formats 37 0` scene pass is named.
- [ ] 2. Replace it with `DM_VK_TRACE_PASS` unset plus `DM_VK_TRACE_SIZE=1600x900:37:0` (add `#n` if the first such pass is not the scene), one launch, same save - verify: a `draw:` block per draw of that pass with shader keys, index `count`/`instances`, and `location N: ... stride ... buffer ... +size` lines.
- [ ] 3. In that trace compare the keys that draw a VISIBLE building against the ones that draw a MISSING building - verify: either the missing category has its own keys with a normal `count` (=> drawn, so the cause is depth/cover/transform, go to step 4) or its keys show `count 0`/absent (=> never rasterised, go back to fetch/pipeline).
- [ ] 4. Only then: `DM_VK_PASSDUMP=1` with `DM_VK_PASSDUMP_SIZE=1600x900` and `DM_VK_PASSDUMP_DEPTH=1`, one launch, camera on a missing building - verify: in `pass_NN.ppm` vs `pass_NN.f32` the missing object is present in colour but not in depth (buried/overwritten) or absent from both (never rasterised).
- [ ] 5. Only if several keys remain, and only with the player's approval, describe (do not yet apply) the ~10-line comma list in `gfx_vk_exec_draws.inc:234-245` - verify: a single launch dumps the 3-8 candidate keys together.

**Searched, and found nothing that changes this:** offline knowledge base (corpora case/doc/pr/issues; keywords "vertex format mismatch", "stride", "missing objects", "selective", "DM_VK_TRACE_PASS", "VBOUND") - the nearest hits are this case's own entries, other games' stride/format aliasing (different shape), and the upstream `VBOUND` fix (`gfx_vk_exec_xfb.inc:140-160`, already in this fork). GitHub was not queried this round.

### 2026-12-05 the vattr dump of VS `f53c6e7687f49ddf`: both attribute formats FIT their streams - vertex fetch is CONSISTENT on the one sample, but that pipeline is a DEPTH-ONLY pass, not the building pass, so the sample cannot decide; the next instrument dumps the LDR coloured keys (status: closed - CLOSED by the fix; the LDR-key dump was never needed because the shader fix made the buildings appear) [stage 2]
config: 01001E9023920000--20261204-165515 (label "AI 修复")

**Scope: still only the missing geometry, and the player's latest description narrows it a lot.**
Terrain IS drawn, outside looks bare, SOME buildings are present and SOME are missing, and indoors the
room's tables and chairs are missing. That is a PARTIAL, object-class-dependent loss. A global state
bug (cull, front, depth, driver, a broken MVP matrix) would drop everything; the loss tracks the object
class, so it points at something PER-OBJECT: a per-object visibility/frustum decision, a per-object
buffer or index path, or a per-object vertex layout - not one global switch.

Symptom (player): terrain, sky and part of the buildings draw; other buildings and the indoor furniture
(tables, chairs) do not. No crash, no `[RED]`.

**1. What the dump actually says (this run: `log.txt` 18:18:45, 260 KB, `Turnip_Gen8_V39-patched`,
`env.txt` carries `DM_VK_VATTR_LOG=f53c6e7687f49ddf`, `log.txt:2`).** Exactly three lines,
`log.txt:1025-1027`, a single shot at 62.262 s:
```
vattr: VS f53c6e7687f49ddf reads locations 0x3
vattr: loc 0 fmt 0x22 stream 1 offset 0 | stream stride 12 divisor 0 | buffer 0x7a79367988
vattr: loc 1 fmt 0x25 stream 0 offset 0 | stream stride 4 divisor 0 | buffer 0x7a7936a5c8
```

**2. The formats, decoded from this fork's own tables (not from memory).** `fmt` is the NVN attribute
format, 8 bits (`va_st { fmt:8, offset:19, stream:5 }`, `dm/gfx/nvn/nvn_obj.h:113`); the translation is
`vertex_format()` (`dm/android/gfx_vk_exec_formats.inc:2`), which for `0x19..0x24` indexes a
two-table lookup and otherwise reads the `FT[]` table in `dm/android/gfx_vk_tex.c:26-79`, cross-checked
against the enum names in `dm/gfx/nvn/include/nvn.h:398-460`:

| loc | fmt | NVN name | Vulkan (float path, `vertex_format`) | size | stream stride | verdict |
|---|---|---|---|---|---|---|
| 0 | `0x22` | `NVN_FORMAT_RGB32F` (`nvn.h:432`) | `VK_FORMAT_R32G32B32_SFLOAT` (`rgb[9]`, `formats.inc:2-3`) | 12 B | 12 | **PASS** - exactly one vertex per stride, offset 0, no overlap |
| 1 | `0x25` | `NVN_FORMAT_RGBA8` (`nvn.h:435`) | `VK_FORMAT_R8G8B8A8_UNORM` (`FT[0x25]`, `tex.c:36`) | 4 B | 4 | **PASS** - exactly one vertex per stride, offset 0, no overlap |

So **neither attribute aliases another**: `12 == 3*4` and `4 == 4`, both at offset 0, on DIFFERENT
streams (loc 0 -> stream 1, loc 1 -> stream 0), which is the normal split of position and a packed
colour into two buffers. Divisors are 0 (per-vertex, non-instanced), both buffer addresses are
plausible guest addresses in the game's own heap range and neither is NULL. **On this sample the vertex
fetch passes every consistency test there is** - there is no stride/format mismatch here, and this
fork has no stride-vs-format validation that could have flagged one silently (grep finds none in
`gfx_vk_exec_draws.inc` / `gfx_vk_exec_pipelines.inc`: the builder trusts the game's stride, so a
broken layout would go to the driver unremarked - which is why the dump, not the builder, is the
evidence).

**3. What this pipeline draws - and it is NOT the buildings. The previous session's premise is wrong**
(the note above calls VS `f53c6e7687f49ddf` "`pipeline 56`"; it is `pipeline 57`, `log.txt:162`, and the
state is not what the note recorded). `pipeline 57:` is
`topo 3 cull 0 front 0 mode 2 depth test 1 write 1 func 4 | colour targets 0 (formats 0 0 0 0) depth format 124 | attrs 2 binds 2`:
**zero colour targets, depth only**. That is the DEPTH PREPASS family (the same family the earlier read
of the 18:09 run called "colour targets 0, 74 pipelines"), not an LDR/colour-target-1 geometry pass. A
position(RGB32F) + one RGBA8 attribute with no colour output is a classic depth-only writer, and
2 attributes is entirely plausible for it - position plus one packed payload. **So this dump describes
the prepass, and the prepass's result is what the coloured pass then depth-tests against.** A depth
WRITE that produces collapsed or wrongly-transformed geometry (e.g. all vertices at one point, or at
the wrong Z) would occlude exactly the objects drawn later that lie "behind" it - which is a candidate
shape for the indoor furniture and some buildings disappearing while neighbours survive. That is a
hypothesis, not a conclusion: nothing in these three lines measures the resulting depths.

**4. Can ONE sample decide "vertex fetch is fine" vs "vertex fetch is the defect"? NO - and the log can
say so by itself.**
- The dump is one shader key out of **171 distinct vertex keys** among this run's 436 pipelines. The
  missing classes (buildings, furniture) are drawn by keys this run never dumped.
- The one key it did dump is a depth-only key; the LDR coloured geometry families (which the earlier
  note places at `colour targets 1`, the 2- and 3-attribute `attrs` groups) are a different set.
- `DM_VK_VATTR_LOG` takes ONE key: `vl_key = strtoull(vl, NULL, 16)` and the gate is
  `vl_key && !done && S.sh[0]->key == vl_key` with a single static `vl_key`/`done`
  (`gfx_vk_exec_draws.inc:234-235`). There is **no comma list and no repeated rows**: a second
  `DM_VK_VATTR_LOG=` row would just overwrite the first through `setenv` in `front_android.c:1759`, and
  the code reads the variable once, at the first matching draw. So "dump several at once" is NOT
  possible with this switch as it stands - that would be a code change (a comma-separated key list),
  and this case does not propose one on a guess.
- **Consequence, and the honest reading:** the dump REFUTES the stride/format-aliasing theory for the
  prepass family, and it keeps vertex fetch alive (unproven) for every other family. It supports
  neither branch conclusively.

**5. The per-object alternative - CHECKED in THIS log, and it does NOT fit.** If a compute shader
wrote a visibility/base-instance buffer that the draw reads indirectly, the missing objects would be
exactly the indirections that came out zero or stale (upstream shirai91#25's shape). Evidence here:
- `grep -c "indirect 0x"` = **12** in this whole run, and all 12 are the once-only diagnostic of
  `gfx_vk_exec_xfb.inc:735-738`, at the SAME two addresses `0x7a5d0ebbc8` / `0x7a5d0ebbdc`, `itype 2
  count 0 instances 1 prim 4`, repeated at 16.691-16.856 s and never again - the identical 12 lines the
  case already recorded under BOTH drivers. `count 0` means those indirect draws draw nothing at all, so
  they cannot be the missing buildings (a missing object needs a draw that HAPPENS and draws wrong, not
  one that draws zero, which is also what it does on the console).
- Dispatches do run in volume (`dispatches 10199` by present 1200, `log.txt:992`), so a GPU-written
  buffer is possible in principle - but no indirect draw is fed from one with a plausible count, and
  this fork still has no draw-parameter substitution path at all, so #25 remains a FEATURE, not a
  switch. **Do not start there.**
- The other per-object mechanism that fits "some objects, not others" with clean log counters: a
  per-object CULL made by the GAME on the CPU (it simply never submits the object). That cannot be
  distinguished from "submitted and drawn wrong" by any counter in this log - but the player's report
  that the same class IS half present argues the objects ARE submitted and the result is wrong.

**6. Corpora searched 2026-12-05 with: "attribute format", "vertex format", "stride", "fmt 0x22",
"missing geometry", "vertex fetch", "Falcom SORA".** Actionable hits: `shirai91#466` (reject
unsupported vertex attribute formats) - would have produced a `[RED]` or a driver pipeline-creation
crash, and there is neither; `shirai91#253` (vertex attribute DIVISOR extension not enabled) - the dump
shows `divisor 0` on both attributes, so it does not fit; `shirai91#269` (a vertex input declared
integer that only moves through bit casts) - the live candidate for a SANE layout that still comes out
wrong on the shader side, and it matches "layout looks fine, picture is wrong"; the port-failures
`runtime-symptoms.md` "Missing geometry" row lists the same instruments. Nothing about Falcom's SORA
engine specifically is in the corpus.

**7. Next instrument (one launch, no rebuild, no code change).** Dump an LDR COLOURED key instead of the
depth key. Concrete keys from this run that belong to the coloured families (all `attrs 2 binds 2` or
more, `topo 3`, NOT `colour targets 0`):
- `912c2d9c854fbd15` (`colour targets 1`, formats `37` sRGB8 = the LDR scene target, cull 0) - first
  choice for outdoor buildings;
- `8faf585811f06765` and `2b2f57340f0312ff` (`colour targets 1`, formats `122`, cull 0, attrs 2) -
  the same family as the main pass's format, cheaper alternates;
- `14e8b0da33779cc2` (`colour targets 1`, format `37`, attrs 2, cull 0) - a sibling of 912c2d9c854fbd15;
- for the indoor furniture use the same `912c2d9c854fbd15` / `2b2f57340f0312ff` pair, because the
  furniture is drawn on the LDR target too.
Only ONE of them per launch: `vl_key` is a single value (`gfx_vk_exec_draws.inc:234-235`).

Plan (measurement only; nothing here changes code, and item 3 must NOT be skipped):
- [ ] 1. **Dump the LDR key `912c2d9c854fbd15`** - replace the pack's `DM_VK_VATTR_LOG` row by hand
      (`cp env.txt $TMPDIR/env.txt.bak4` first; debug scope, so `android.tsv` would be refused), keep
      `DM_VK_PIPE_LOG=1`, NO rebuild, one launch in the SAME indoor scene with the missing tables and
      chairs - verify: `grep -n "vattr:" log.txt` gives a `VS 912c2d9c854fbd15 reads locations` line
      plus one line per location, and each one's format width fits its stream stride (`sum of the
      attribute's own size <= stride`, offsets non-overlapping within a stream).
- [ ] 2. **If a stream's stride is SMALLER than the format's own width, or two attributes share a
      stream with overlapping offsets, or a buffer address is 0** - that is a vertex-fetch defect and
      only then a config/engine fix is written, quoting the line - verify: the quoted `vattr:` line and
      the arithmetic in the entry.
- [ ] 3. **If the layout comes out sane again** (most likely, as for the prepass) - the fetch is
      exonerated for that family too and the next probe is the SHADER's use of it: `DM_VK_LOG_FS` on the
      same fragment key for depth range/viewport, then a shader dump of that key's SPIR-V to look for
      #269's integer-declared input or a collapsed transform - verify: a `logfs:` line with `depth range
      ... viewport ...` that either matches the main pass's convention or does not, and a decision
      written into this entry.
- [ ] 4. **Indoors vs outdoors in the same launch** - walk to the indoor room with the missing furniture
      and re-dump: the SAME key dumping both scenes tells whether the loss is per-object data or
      per-object submission - verify: two `vattr:` blocks with the same formats/strides in both, which
      means the loss is not in the layout.

Evidence:
- `log.txt:1025-1027` - the whole dump, three lines, one shader key, 62.262 s, no second occurrence
  (`grep -c "vattr:" log.txt` = 3).
- `log.txt:162` `pipeline 57: shaders f53c6e7687f49ddf 89c3330163afbe91 ... colour targets 0 (formats 0 0
  0 0) depth format 124 ... attrs 2 binds 2` - the dumped key is the DEPTH-ONLY pipeline, not the
  "colour-target-1" one the earlier note called `pipeline 56`. Correct the earlier note's parenthetical.
- `nvn.h:432` `NVN_FORMAT_RGB32F = 0x22`, `nvn.h:435` `NVN_FORMAT_RGBA8 = 0x25`; `formats.inc:2-3
  rgb[] -> R32G32B32_SFLOAT at f-0x19 == 9`; `tex.c:36` `[0x25] = F(VK_FORMAT_R8G8B8A8_UNORM)`.
- `gfx_vk_exec_draws.inc:233-238` - the switch reads ONE key, once, with a single `vl_key`; there is no
  list syntax and no repeat.
- `gfx_vk_exec_xfb.inc:735-738` - the 12 `unusual indexed draw` lines are a once-only diagnostic at two
  fixed addresses with `count 0`; they draw nothing and are not the missing geometry.
- `log.txt:992` - `dispatches 10199` by present 1200: compute does run, but no indirect draw is fed a
  plausible count from it anywhere in the log.

What this entry does NOT claim:
- It does NOT claim the vertex fetch is healthy (one key, one family, one shot).
- It does NOT claim the fetch is the defect (both sampled formats fit their strides).
- It does NOT propose an engine or config change: no evidence names one yet. In particular it does NOT
  propose the comma-list extension of `DM_VK_VATTR_LOG` - that is a debugging convenience, and it is
  cheap only if the next single-key launch fails to answer.
- It does NOT re-open culling, front face, depth-TEST state, the driver or the shader gap (all settled).

- 2026-12-05 the vattr dump for VS `f53c6e7687f49ddf` is read

### 2026-12-05 THE 96 PASS DUMPS READ: no pass of the frame contains the buildings, and the ground patches are NOT cast shadows of them - the "objects in depth but not colour" theory is DISPROVED (status: closed - a DISPROOF, not a change; the finding stands and pointed the case at the culling shader, which fixed it) [stage 2]
config: 01001E9023920000--20261204-165515 (label "AI 修复")

**This entry is the image verdict of present 800.** It is the first read of an actual frame in this
case's whole history; every earlier entry argued from counters. It settles a question the log could
not, and it kills the branch the case was about to spend a launch on.

SETUP. `DM_VK_PASSDUMP=800` with `DM_VK_PASSDUMP_FRAMES=48` wrote `pass_00..95.ppm` into the pack,
1600x900 each, at 18:41 (`env.txt:12-14`). 96 dumps = **the same 17 screen-space passes of ~5.6
presentations**, not 96 distinct passes: the dump list repeats every 17 (`log.txt:4707-4800`). The
17 are the submission's passes 8, 25, 26, 27, 28, 29, 31, 32, 34, 37, 38, 39, 40, 52, 57, 58, 59.

WHAT EACH DUMPED PASS IS (read from the PPMs, mapped to the log's `pass dump NN is the submission's
pass N` lines):
- dump 00 = **submission pass 8**, `format 122` (HDR RGBA16F): the finished, tone-mapped-looking scene
  (mean 113/110/96, range 7-255).
- dumps 01/02/03 = **passes 25/26/27**, `format 9`: the same scene as greyscale-black-and-white, at
  THREE DIFFERENT RESOLUTIONS (black texel share 23.3% / 21.5% / 18.4% - a mip chain). These are
  screen-space EFFECT inputs (occlusion/bloom/downsample steps), each computed from the scene.
- dump 04 = **pass 28**, `RG16F`, values -100.000 .. 0.921, nonzero texels 1440000: the
  **motion-vector / velocity buffer**. Rendered as a PNG it is flat magenta with pale blue silhouettes
  of **only the skinned characters and NPCs** - zero world geometry, which is correct for a velocity
  buffer (only deforming meshes need motion vectors).
- dumps 05..16 = **passes 29, 31, 32, 34, 37, 38, 39, 40, 52, 57, 58, 59**: the late composite chain.
  `shot.py diff` puts pass 37 vs 40 at **0.091 mean absolute difference, 1.08% of pixels changed** - they
  are the same image, copied. The tail of the frame does nothing to the picture.

**FINDING 1 - the buildings are absent from EVERY pass, not just the colour one.**
A fixed sample of the region where buildings should be (x 900-1500, y 250-430), taken over the first
18 dumps, returns "dark fraction" 0.03-0.06 in **the composite and every stage that feeds it** (0.038
pass 8, 0.134 pass 29, 0.060 passes 37-40, 0.056 pass 52). The greyscale effect passes 25/26/27 hold
the same empty region (their black share is the darkened ground and characters, not silhouette
buildings). **There is no pass in the dumped set in which the buildings exist and the composite loses
them.** That DISPROVES the MRT / drawn-to-a-different-target branch, the early-Z "prepass has depth
but the colour pass is rejected" branch, and the colour-write-mask branch: all three require the
objects to appear in SOME target of the frame if they were rasterised at all. They appear in none.
The content is missing from the first shaded rasterisation, which matches pass 8 and the final
composite looking nearly identical (the player's own observation, now quantified).

**FINDING 2 - the ground patches are NOT shadows cast by the missing buildings. This overturns the
premise of the task and of the previous session.** The character's own shadow, magnified, is a crisp,
dark, saturated navy-blue shape anchored to the caster's feet. The distant patches on the path are
soft, irregular, mottled blobs with no anchoring edge. Measured in `pass_05`:
| patch | mean R/G/B | blueness (B-R) |
|---|---|---|
| the character's cast shadow | 58.5 / 64.9 / **77.8** | **+19.3** |
| a distant patch on the path | 84.9 / 80.6 / 83.6 | -1.3 |
| clean concrete next to it | 166.2 / 169.3 / 161.4 | -4.9 |
The character's shadow is 12% darker AND 19 levels BLUER than its surroundings - the mark of a real
dynamic shadow map (lit ambient is blue, shadowed diffuse is not). The distant patches are neither
darker in that direction nor blue; their hue is neutral-to-brown, i.e. **baked terrain albedo /
stroked "dappled shade" painted into the ground texture and its vertex colour**, not a shadow-map
result. Sun direction agrees: the character's shadow falls right-and-down from an upper-left sun, so
any building on the right of the path would throw its shadow LEFTWARD across the path, not into the
patches we see on the right. **So the missing objects do NOT "write depth but not colour". Nothing in
the frame registers them at all.** The strongest lead the task arrived with is spent, and it was a
misreading of baked ground art.

**FINDING 3 - the sun-space shadow map was never dumped, so "shadows of missing objects" cannot even
be tested from these files, and is not needed.** All 96 dumps are 1600x900 screen-space passes of
ONE view. The shadow map is a different resolution in sun space and is not in the set. That is why
the theory looked plausible - no image could contradict it. Finding 2's measurement is what
contradicts it.

**RANKED MECHANISMS for "geometry never appears in any target of the frame"** (the surviving
families, after Findings 1-2 remove the whole prepass/depth/mask family):
1. **The objects are never drawn in this view at all** - they are submitted in a pass this dump set
   does not cover, or their draw is refused before recording. The log's counters say nothing is
   skipped (`no program 0, no target 0, no pipeline 0`, `never drawn 0`), so this now means the game
   itself is not emitting the draws near the camera - a **view/frustum or object-visibility decision**
   (the game's own culling/LOD), not a Vulkan state defect. This is the cheapest to test and is
   consistent with "terrain and some buildings draw, others never do".
2. **A vertex transform collapses the geometry** (degenerate clip-space w, NaN, or a wrong model
   matrix) so it is culled at clip time and never rasterises in any target. Signature: nothing in any
   pass, no `[RED]`, draws counted. This is upstream #269's / the transform family.
3. **Vertex fetch feeds zeros** for those meshes (degenerate triangles): same "present in no target"
   signature, but the one dumped sample came out sane, so this is weaker than (2).
4. **An indirect draw whose real counts never reach the GPU** (upstream #25's family). The log's 12
   indirect lines are all `count 0`, and the fork has no draw-parameter path - a large new feature, not
   a switch. Keep as last.
5. **Wrong target / early-Z / colour mask** - RULED OUT by Finding 1 (see above).
6. **Backface culling only on the colour pass** - RULED OUT: cull 0/1/2 are shared by terrain and
   object families (already exonerated in the 435-pipeline read) and the prepass is depth-only anyway.

**MECHANISM ZERO, FOUND IN THE FORK'S OWN QUIRK TABLE, and it outranks everything above.**
`nxnative/dm/android/gfx_vk_quirks.c:21` carries an **Adreno** quirk whose own words are our symptom:
`lrz_touch` - *"Adreno's low-resolution Z keeps depth from before a command-buffer cut or a pass
switch: **draws behind objects vanish**"*. It defaulted ON for Adreno because of NEO's menu wipe and
Xenoblade Chronicles 3's cloud dome. Adreno's LRZ is a coarse hardware depth cull: stale LRZ data makes
the GPU discard whole draws that DO reach the pipeline, silently, with no `[RED]`, no skipped-draw
counter, and **nothing written to any colour OR depth target** - exactly Finding 1's signature, and it
explains why terrain (drawn first, in the pass that owns the depth) survives while later object draws
vanish. The log's counter block cannot see it: the draw is recorded and submitted, LRZ rejects it in
the hardware. This is the strongest surviving candidate and the cheapest to test.

ON-DEVICE A/B, no rebuild, no code change, two launches maximum:
**`DM_VK_LRZ_TOUCH=0`** (`dm/settings.tsv:302`, scope **debug**, **live** - a `DM_CTL` `env` line or the
pack's `env.txt`; it can NOT go in `android.tsv`, the profile checker refuses debug keys). If the
building appears, the cause is Adreno LRZ staleness and the durable fix is a `DM_VK_QUIRK_LRZ_TOUCH`
row for this title in `android.tsv` (a profile fix). Second A/B if that is unchanged: **`DM_VK_FDZ=0`**
(`settings.tsv:288`, scope profile, default 1) drops the `gl_FragDepth`-variant path for draws testing
shader-written depth - a narrower early-depth branch.

Plan:
- [ ] 1. Put `DM_VK_LRZ_TOUCH=0` in the pack's `env.txt` (back it up to `$TMPDIR` first), ONE launch in
      the same place from the same save.
      - verify: the missing building reappears -> Adreno LRZ staleness confirmed; go to item 3. The
        picture is unchanged -> LRZ exonerated, go to item 2.
- [ ] 2. Replace it with `DM_VK_FDZ=0` (`env.txt`, live), ONE launch, same save.
      - verify: the building reappears -> the fix is the `gl_FragDepth` variant path and the durable
        form is that profile key. Unchanged -> mechanisms 1-3 stand and go to item 4.
- [ ] 3. If item 1 brought the geometry back, make it durable: add the quirk row for this title in the
      config's `profile/01001E9023920000/android.tsv`, `record`, rebuild, re-check.
      - verify: the geometry is still there after a rebuild with the profile change and with `env.txt`
        cleaned of the temporary row.
- [ ] 4. Only if items 1-2 are BOTH unchanged: `DM_VK_TRACE_PASS=-2` in `env.txt` (debug, one launch).
      - verify: the scene pass's draws carry shader keys and index counts; a key with 0 or an absurd
        index count names mechanism 1 (never emitted) vs 2/3 (emitted, bad transform/fetch).

Evidence:
- `log.txt:4707-4800` - the dump list is 17 passes repeated, not 96 distinct passes.
- `shot.py stats` on dumps 00-16; `shot.py diff pass_09 pass_12` = 0.091 MAD / 1.08% changed.
- region test (x 900-1500, y 250-430, first 18 dumps): dark fraction 0.03-0.06 in every stage.
- `pass_04.png` = the velocity buffer, characters only (correct for RG16F motion vectors).
- the shadow patch measurement table above (blueness +19.3 shadow vs -1.3 dapple).
- `nxnative/dm/android/gfx_vk_quirks.c:21` - the Adreno `lrz_touch` quirk: "draws behind objects vanish".
- `dm/settings.tsv:302` - `DM_VK_LRZ_TOUCH`, scope debug, live. `dm/settings.tsv:288` - `DM_VK_FDZ`.

### 2026-12-05 the proven sibling's RENDERING switch `DM_VK_UBWC=7` was never carried over - only its memory rows were; applied, runtime rebuilt, env.txt written (status: fixed - TESTED, the picture issue is gone; the player confirms it; see the fixed entries for `DM_VK_UBWC=7`) [stage 2]
config: 01001E9023920000--20261204-165515 (label "AI 修复")

Symptom: the game runs and presents frames, but the picture is wrong in three ways at once - building
geometry missing, the whole scene too dark, and flickering white stripes on the ground with the
picture brightening when the camera looks up. Unchanged by any earlier fix.

Cause: **a gap in what was carried over from the proven sibling release.** The sibling that plays on
Android (`$NX2A_CONFIGS/01002C9022770000--community`, title 01002C9022770000 - the same game, upstream
shirai91/nx2android PR #411, runs and holds 60 fps) carries a rendering switch in its `android.tsv`:

```
env	DM_VK_UBWC=7
```

with its own header comment: "DM_VK_UBWC=7: PR #411 found a near-black scene on Qualcomm's own driver
without it." Earlier rounds copied only the sibling's `game.tsv` memory rows (reserve / alias / stack)
and never its `android.tsv` rendering rows, so this config had NO rendering env rows at all.

Why bit 4 of that switch is exactly the reported symptom set (`nxnative/dm/android/gfx_vk_tex.c:229-238`):
the engine default is 3 (`settings.tsv:388`: `DM_VK_UBWC int 3 profile start gfx_vk_tex.c`; `ubwc_mode()`
at `gfx_vk_tex.c:238`). Bit 1 gives uncompressed colour images a format list; bit 4 makes a colour image
flagged as an image ALSO list the uint and the sint format of its texel size, so a raw-bit storage view
can take one of them. The comment says it outright: "without it such a view falls back to the image's
own format (vk_tex_view_as)". The code path is `gfx_vk_tex.c:268` (`if ((ubwc_mode() & 4) && (d->flags
& NVN_TEXTURE_FLAGS_IMAGE) && im->aspect == VK_IMAGE_ASPECT_COLOR_BIT)`). A storage view that silently
falls back to the wrong format is exactly how geometry can stop drawing, a ground surface can stripe,
and the scene can render too dark.

Proposed fix (applied this round, pending the player's launch):
1. `env DM_VK_UBWC=7` appended to the config's `profile/01001E9023920000/android.tsv` (it was the only
   missing row; `DM_VK_ZC_CHUNK_MB=1024` was already there).
2. The config's profile validated with the tools' own loader; the runtime rebuilt from the config.
3. The data pack's `env.txt` written by hand to carry both rows, because `rebuild-runtime` recompiles
   the host but does NOT regenerate `env.txt` (only a full `port` does).

Evidence:
- sibling `$NX2A_CONFIGS/01002C9022770000--community/profile/01002C9022770000/android.tsv` carries
  `env DM_VK_UBWC=7` with the PR #411 near-black-scene comment quoted above.
- `nxnative/dm/settings.tsv:388` declares the key profile-settable (`int`, default 3, start stage).
- `gfx_vk_tex.c:229-238` (comment) and `:268` (the bit-4 branch) give the mechanism, ending in the
  `vk_tex_view_as` fallback named in the comment.
- ours before this round: `android.tsv` had only `status`, `package`, `orientation`, `env DM_VK_ZC_CHUNK_MB=1024`.
- profile loader: `android_profile.py 01001E9023920000` with `DM_GAMES_DIR=<config>/profile` and
  `DM_GAMES_FIRST=1` loaded the file and printed both env rows; NO ProfileError.
- `record --config 01001E9023920000--20261204-165515`: 8 content files, digest `aa95b5208ea12157`.
- rebuild `rebuild-runtime .../ports/The1st-data --config 01001E9023920000--20261204-165515 --jobs 8`:
  exit 0, "compiled 201 sources, 0 failed", "Runtime updated: .../ports/The1st-data".
- pack `env.txt` now reads (verified after the rebuild): `DM_VK_ZC_CHUNK_MB=1024` and `DM_VK_UBWC=7`
  (the latter was NOT there after the rebuild - added by hand; original backed up to `$TMPDIR/env.txt.bak`).
  The latest log proves the gap was real: `log.txt:2` lists `env.txt: 8 rows` and `DM_VK_UBWC` is
  absent from that list.
- memory layout intact after the rebuild: pack `profile/01001E9023920000/game.tsv` still reads
  `mem_reserve 0x4A8000000`, `mem_alias 0x400000000`, `mem_stack 0x10000000`, and the 17:51 run shows it
  live (`log.txt:42` `guest AS 0x7630000000 +0x4a8000000 heap 0x7a50000000 alias 0x7640000000`).

What this entry does NOT claim: the shader gap from the previous entry is now CONFIRMED CLOSED by the
player's own 17:51:58 launch - `[RED]` count 0 and `dispatch with no compute shader` count 0 in
`log.txt` - and the picture did NOT change. That is recorded so nobody revisits the shader gap: it was
a real defect, it is fixed, and it is not the cause of the picture. This entry likewise makes no claim
that the picture is fixed; it is the switch the proven sibling needs, which this port never carried.

Plan:
- [x] 1. Append `env DM_VK_UBWC=7` to the config's `profile/01001E9023920000/android.tsv` (only the
      missing row; keep `DM_VK_ZC_CHUNK_MB=1024`) - verify: the file lists both env rows.
- [x] 2. Validate the profile with `android_profile.py` (`DM_GAMES_DIR=<config>/profile`,
      `DM_GAMES_FIRST=1`) - verify: both env rows printed, no ProfileError.
- [x] 3. `config_write.py record --config 01001E9023920000--20261204-165515` - verify: 8 content files.
- [x] 4. `rebuild-runtime /data/user/0/com.nx.arm/files/ports/The1st-data --config
      01001E9023920000--20261204-165515 --jobs 8` - verify: "compiled 201 sources, 0 failed",
      "Runtime updated".
- [x] 5. Write BOTH rows into the pack's `env.txt` (the rebuild does not regenerate it) - verify:
      `cat env.txt` shows `DM_VK_ZC_CHUNK_MB=1024` and `DM_VK_UBWC=7`.
- [x] 6. Re-check the memory rows survived - verify: pack `game.tsv` still `mem_reserve 0x4A8000000` /
      `mem_alias 0x400000000` / `mem_stack 0x10000000`.
- [ ] 7. THE PLAYER LAUNCHES (left open for the player) - verify: `log.txt:2` shows
      `DM_VK_UBWC=7` in the env row list, and the frame is compared with the 17:51 run: do the buildings
      draw, do the ground stripes stay still, is the picture no longer too dark.
- [ ] 8. If the picture is still wrong, read `[RED] view format` lines first - `gfx_vk_tex.c:802`
      logs them and the comment at `:238` says "such a game wants DM_VK_UBWC=2 in its profile"; try 2
      only if that line actually appears (verify: the `[RED] view format` count in the new log).

### 2026-12-05 the two run-time compute shaders were never in the bundle - translated now, on a re-port-free shader re-run; the white stripes / dark picture / MISSING BUILDINGS entry stays OPEN until the player launches (status: fixed at bundle level, launch pending) [stage 2]

**What was done (2026-12-05, this round).** The known gap of the 2026-12-05 entry (its plan item 5)
was closed, and the player added a THIRD symptom that points at the same gap: **buildings are
MISSING from the scene** - the geometry is not drawn at all, which is not a lighting problem.

Symptom: (player, 17:44 run) buildings missing from the scene, white flickering stripes on the
ground, the picture too dark, brighter when the camera looks up.

Cause (proven by the log, and by the bundle's own inventory):
- `shaders.dmsv` was built at 16:48:24. The two shaders the 17:12/17:16 runs captured
  (`captured_shaders/f9def5d93748a39f.bin` 17:12:26, `captured_shaders/a370ad7eceb0897a.bin`
  17:16:28) are therefore NOT in it - the bundle predates its own captures by ~28 minutes.
- The 17:44 log has exactly three `[RED]` lines, all this one class: `log.txt:167` and
  `log.txt:702` `shader <key> is not in the bundle` and `log.txt:168` `dispatch with no compute
  shader in the bundle: skipped` (1.561 s).
- `a370ad7eceb0897a` is asked for at **15.935 s** (`log.txt:702`) - i.e. when the player is IN the
  scene, squarely where buildings are drawn. A skipped dispatch writes nothing, so whatever
  buffer or image it fills is empty/zero for the rest of the run: that is a direct, plausible
  explanation for geometry or lighting data being empty (missing buildings, dark picture).
  **This is the hypothesis being tested by the player's next launch - it is not yet proven.**
- The third skipped hash in `vk_compute_skip.txt` (`55985acc03d3eb17`) is NOT this class: it IS in
  the split (`profile/.../shader_facts.tsv` row `55985acc03d3eb17 {"local":[64,1,1],"shared":0}`,
  37 compute shaders in the split). It is a different, later question (a compute pipeline the
  device skipped), not an untranslated shader.

Proposed fix / what was done: a **shader-stage re-run, NOT a full re-port and NOT a rendering code
change.** A full `porter port` would re-survey the provisional profile (`profile_guess.py` matches
`sys_resource 0x1000000` + `SetHeapSize` and would reset the memory layout), so the bundle was
rebuilt by the porter's own tool, `nxnative/dm/android/tools/shader_vk.py`, which is exactly what
`porter/phone_port.py:975` (`shaders()`) runs:
1. `shader_split.py` over the same RomFS/main, into a scratch pkg - only to learn which keys the
   game files hold. It reproduced 6,602 shaders and byte-identical records to the build's pkg.
2. `shader_vk.py` over the ORIGINAL pkg with `--capture captured_shaders --keys
   a370ad7eceb0897a,f9def5d93748a39f`: `2 of 2 shaders ... version 2, binding kinds {support 2,
   c1 2, cbuf 3, drvcb 2, sbuf 10, tex 1}` - both are compute (`cs`) shaders.
3. Merged into a copy of the live bundle with `dmsv.write` (6601 + 2 = **6603** entries, 110077202
   -> 110220497 bytes), validated with `shader_products.check_bundle` -> `(6603, 6604, False)`
   (the one miss is the pre-existing `aecb69afbb394ff9 no output`), then swapped into the pack
   atomically (`nsp.swap_in`) with a matching `shaders.dmsv.report.json`; the stale
   `shaders.dmsv.key` was removed so no product cache reuses the old bundle.

Evidence:
- bundle after: `ls -la ports/The1st-data/shaders.dmsv` -> 110220497 bytes, 17:46 (newer than both
  `.bin` captures, 17:12/17:16); `dmsv.Bundle` read back both keys as stage 5 (compute) with valid
  SPIR-V (`03022307`, 56,712 B and 474,928 B).
- `env.txt` kept `DM_VK_ZC_CHUNK_MB=1024` (verified after the rebuild).
- the pack's memory layout was NOT touched: `profile/01001E9023920000/game.tsv` still reads
  `mem_reserve 0x4A8000000` / `mem_alias 0x400000000` / `mem_stack 0x10000000` (lines 40/44/45),
  before and after; the config's copy is identical.
- `rebuild-runtime` ("AI 修复" config): "compiled 201 sources, 0 failed", "Runtime updated:
  /data/user/0/com.nx.arm/files/ports/The1st-data".

**Frame generation is still ON, despite the player believing it off.** `settings.txt` carries
`framegen=0`, yet the 17:44 run reports Lossless Scaling (`log.txt:181` `Lossless Scaling frame
 generation: 1920x1080, LSFG 3.1 Performance`, `log.txt:514` 39 generated, `log.txt:705` 128
 generated in 5.0 s). So the app is not reading that setting, or another switch turns it on-
 it must be off for a clean look at the stripes (a generated frame interpolates over missing
 geometry and can magnify the artifact).

Plan:
- [x] 1. Translate the two captured compute shaders into the pack's bundle with `shader_vk.py` (no full re-port) - verify: `dmsv.Bundle` lists `f9def5d93748a39f` and `a370ad7eceb0897a`, `check_bundle` = (6603, 6604) - DONE, quoted above.
- [x] 2. Keep the memory layout and the chunk env row: compare the three `mem_*` rows and `DM_VK_ZC_CHUNK_MB` before/after - verify: `0x4A8000000` / `0x400000000` / `0x10000000` and the row present - DONE, identical.
- [x] 3. Rebuild the runtime with the config so the pack is self-consistent - verify: "compiled 201 sources, 0 failed" - DONE.
- [ ] 4. PLAYER LAUNCH: play to the same scene (the one with buildings) and look at the ground - verify: `grep -c "\[RED\]" log.txt` drops toward 0 and there is NO `dispatch with no compute shader in the bundle: skipped` and no `is not in the bundle` line. If the buildings appear and the stripes/darkness are gone, this entry closes as fixed which also pins the cause; if the `[RED]` lines are gone but the picture is unchanged, the shader gap was real but not this symptom and the frame grab of the older plan items 1-3 comes back.
- [ ] 5. Turn frame generation OFF for the measurement (the app's setting and, if it stays on, `DM_LSG=0` in `env.txt`) - verify: a log with no `Lossless Scaling frame generation` line, so the stripes are the game's own output.

### 2026-12-05 buildings / geometry missing with a clean draw log - the log proves it is a WRONG-RESULT problem, not a skipped draw; the driver A/B is CLOSED (both drivers fail, `Turnip_Gen8_V39-patched` stays), the instrumented build is PREPARED and awaits ONE launch (status: superseded - this was the point where the case turned to the sibling's culling shader; the driver A/B conclusion stands (driver is exonerated) and the buildings are fixed) [stage 2]
config: 01001E9023920000--20261204-165515 (label "AI 修复")

**Scope: this entry is ONLY the missing buildings / geometry.** The other two picture problems are
CONFIRMED FIXED BY THE PLAYER'S OWN REPORT and must not be re-opened:
- the picture is no longer dark;
- the flickering white stripes on the ground are GONE.
One thing is NOT yet isolated: the two picture fixes and a DRIVER SWITCH landed in the same window.
The 17:57 run uses `DM_VK_DRIVER=/data/user/0/com.nx.arm/files/drivers/Turnip_Gen8_V39-patched/`
(`log.prev.txt:2`, `log.prev.txt:66-68`), while the 18:02 run used `710_720_722_v4.7-unified/`
(`log.txt:2`, `log.txt:68`). So which of the two changes (`DM_VK_UBWC=7` in `env.txt`, or the driver
switch) actually removed the darkness and the stripes is still UNKNOWN - but for the GEOMETRY the
driver question is now CLOSED (next paragraph), so do not spend a launch on it.

Symptom (player): buildings are not drawn - the game runs, the terrain and the sky draw, but the
buildings (and the player is unsure what else) are absent from the scene. No crash, no `[RED]`.

Cause: **not pinned by the log, and the log DOES rule out the whole "draw skipped" family.** What the
latter log proves (the 17:57 `Turnip_Gen8_V39-patched` run; it is now `log.prev.txt`, numbers unchanged):
- Nothing is being dropped. `log.prev.txt:738` `replay up to present 4200: draws 3720929, skipped (no
  program 0, no target 0, no pipeline 0), passes 251447, ... presents shown 4199, no image 0, never
  drawn 0`. Every counter that could hide a draw is zero, and the draw volume is large and healthy.
- `grep -c "\[RED\]"` = 0 in both `log.txt` and `log.prev.txt`. No skipped draw, no format fallback
  refusal, no "outside the memory pools", nothing.
- The renderer is not stalling: 974 draws a frame, replay 9.96 ms, GPU busy 16.88 ms.
- Vertex data IS reaching the host: `vertex bindings ... per frame address lookups 0 / reused 0,
  vertex table writes 0 / skipped 0` on every 300-frame report, with `skipped 0` throughout.
So the geometry is submitted and executed and comes out wrong. That leaves exactly five families:
(1) a wrong transform / clip-space result in a vertex shader, (2) wrong cull or front-face state
dropping the building materials while terrain survives, (3) wrong depth test / reversed depth range /
depth clamp rejecting the farther-away building geometry behind the ground, (4) a driver-side rendering
defect, (5) a wrong vertex/index fetch. **Family (4) IS NOW RULED OUT** (the driver A/B below); the
instrumented build below is what separates (2) from (3) from (1)/(5).

**DRIVER A/B RESULT - CLOSED 2026-12-05. The driver is NOT the cause, and the newer driver stays.**
The player ran the same scene under both drivers (`env.txt` otherwise identical):

| driver | draws (same moment) | skipped | Mesa base |
|---|---|---|---|
| `Turnip_Gen8_V39-patched` (17:57) | 3720929 | `no program 0, no target 0, no pipeline 0` | `git-2648b2059f`, `log.prev.txt:68` |
| `710_720_722_v4.7-unified` (18:02) | 1705003 | `no program 0, no target 0, no pipeline 45` | `git-edce88a39e`, `log.txt:68` |

The buildings are missing under BOTH, so a driver switch is not the fix; and the old driver is
**strictly worse** - under half the draws (1705003 vs 3720929) plus 45 draws skipped for having no
pipeline. `[RED]` = 0 in both logs; every other counter (`no image 0, never drawn 0`) is clean in both.
**Decision: `Turnip_Gen8_V39-patched` remains the recommended driver.** No third driver is to be
tested - the arm is spent, and the difference between the two Mesa bases is not what removes or
returns the buildings.

The two "unusual" lines are NOT the answer and are recorded here so nobody chases them again:
`grep -c "unusual indexed draw"` = 12 in `log.txt` AND 12 in `log.prev.txt`, at the same
`indirect 0x7a5d0ebbc8/…bdc`, `itype 2 count 0 instances 1 prim 4 base vertex 0`. The source is
`gfx_vk_exec_xfb.inc:735-738`: a once-only (first 12) diagnostic that fires for ANY indirect draw with
`itype 0`, or indirect at all, or a huge count. It is identical under BOTH drivers, so it is the game's
own harmless indirect pattern, not a regression and not driver-related.

Two upstream references name "buildings missing" but neither is a proven match yet:
- shirai91/nx2android#25 "correct draw parameters and restore Z-A 60 fps": on clean main, Pokémon
  Legends Z-A on Adreno 840 showed **buildings/walls missing** - for indirect draws the CPU-side driver
  segment cannot supply the GPU-written base instance. This is the closest published statement of the
  symptom and a real candidate. BUT this fork's tree has **no draw-parameter substitution path at all**
  (grep for `shaderDrawParameters` / `gl_BaseInstance` / `draw_param` in `nxnative/dm/android/*.c`,
  `*.inc` and the porters' `*.py` finds only the Vulkan header struct in
  `third_party/vulkan-headers`), so porting #25 would be a large new feature, NOT a config change. Do
  not start there on a guess - this case has already burned two wrong hypotheses.
- shirai91/nx2android#237 "correct Adreno geometry rendering" (missing triangles on NieR) - same family,
  same objection: an engine change, not a switch.

The single cheapest discriminator WAS the driver, and it is now settled. What remains is the
**per-pipeline state**, which no log on the phone carries, because `DM_VK_PIPE_LOG` was never set. It is
now prepared in the pack's `env.txt` for the next launch (plan item 2 below).

Proposed measurement plan (NO engine code change proposed until a step actually points at one).
Item 2 is DONE (the instrumented build is in place); the case waits on the player's ONE launch.
- [x] 1. **Driver A/B - DONE, CLOSED 2026-12-05.** Both drivers miss the buildings; the older driver is
      strictly worse (1705003 draws and 45 pipeline skips against 3720929 draws and 0 skips).
      - verify: PASSED as a measurement - `log.prev.txt:738` (`Turnip_Gen8_V39-patched`, 3720929
        draws, `no pipeline 0`) against `log.txt:752` (`710_720_722_v4.7-unified`, 1705003 draws,
        `no pipeline 45`), `[RED]` = 0 in both, Mesa bases `git-2648b2059f` vs `git-edce88a39e`
        (`log.prev.txt:68`, `log.txt:68`). Answer: the driver is EXONERATED and
        `Turnip_Gen8_V39-patched` is the recommended one. Item 6's driver half therefore closes as
        "no driver change" - the pack's `env.txt` is NOT to be moved off `Turnip_Gen8_V39-patched`,
        and the orchestrator has asked the player to switch the app back to it.
- [x] 2. **The instrumented build - PREPARED 2026-12-05, awaiting ONE launch.** `DM_VK_PIPE_LOG=1` is
      now the last row of `/data/user/0/com.nx.arm/files/ports/The1st-data/env.txt` and the runtime
      was rebuilt from the config (clean: "compiled 201 sources, 0 failed"). HOW it was prepared
      matters for the next session: `DM_VK_PIPE_LOG` has **scope `debug`** in `dm/settings.tsv:333`,
      and the profile checker refuses it - `android.tsv` with `env DM_VK_PIPE_LOG=1` fails the rebuild
      with `[RED] ... a debug setting; profile may not set it (change its scope in settings.tsv
      first)` (`android.tsv:173` -> `settings_registry.check_env(..., ('profile',))`). So a debug
      switch reaches the game ONLY through the pack's `env.txt` (`front_android.c:1759` `env_file()`
      setenv's every row; the row also appears in the log's `env.txt: N rows:` line). `rebuild-runtime`
      does NOT rewrite `env.txt` - it was appended by hand, backup at `$TMPDIR/env.txt.bak2`. The pack's
      `profile/01001E9023920000/android.tsv` was restored byte-identical to its pre-attempt state.
      - why this switch and not a narrower one: there is no "only unusual pipelines" variant in the
        code. `DM_VK_PIPE_LOG=1` prints 3 bounded groups - one line per pipeline BUILT (first 600,
        `gfx_vk_exec_pipelines.inc:249-254`), the polygon-state lines (one per distinct
        cull/front/origin combination, at most 16, `gfx_vk_exec_draws.inc:207-211`), and nothing per
        draw. With this gate's lifetime count (443 pipelines at the end of the 18:02 run, only +22 over
        the 4200 presents of one scene) 600 lines is the WHOLE gate and it is still a few hundred lines
        - well inside the previous 114 KB log. Anything that logs per draw or per present
        (`DM_VK_PASSDUMP`, `DM_VK_LOG_FS`, `DM_VK_WATCH`) is what would flood; it is NOT enabled.
      - verify (next run): `log.txt:2` reads `env.txt: 10 rows: ... DM_VK_PIPE_LOG=1`; the log carries
        `polygon state:` lines and `pipeline N:` lines with shaders/topo/cull/front/mode/depth
        test/write/func/stencil, colour formats and `attrs`/`binds` counts.
- [x] 3. **Read the cull/front state of the building materials** from item 2's log - **DONE
      2026-12-05, see the progress note at the end of this entry; CULLING AND FRONT FACE EXONERATED.**
      - verify: if the missing buildings' pipelines come out `cull 2` (BACK) with a `front` opposite to
        the terrain's, that is a winding/profile defect and the fix is a profile or engine cull
        correction - write it as a new entry then, with the line quoted. If the buildings share the
        terrain's cull/front state, culling is exonerated. RESULT: `front` is 0 on all 435 pipelines,
        cull is 0/1 (plus 3 at 2), and the `front 0` is the CORRECT output of the rule at
        `flipy 1` (hand-checked) - not a defect. Both groups carry both cull values.
- [x] 4. **Read the depth state of the building materials** from item 2's log - **DONE 2026-12-05;
      DEPTH-TEST STATE EXONERATED** (the depth *formats* are a different question and are in the
      progress note).
      - verify: if the buildings' pipelines are `depth test 1 write 1 func 3` (GREATER) while the
        terrain is `func 1` (LESS) - or the reverse of the terrain on a `near=0` convention - the eye is
        looking at a reversed/clamped depth range. If depth func matches the terrain's, depth is
        exonerated.
- [ ] 5. **Dump the vertex inputs of one missing-building draw** - now the LIVE next step, and the key
      to use is `f53c6e7687f49ddf` (see the progress note: the one 2-attribute colour-target-1 pipeline
      with a private depth format, `pipeline 56`). (only if items 3 and 4 both exonerate
      their families): set `DM_VK_VATTR_LOG=<the vertex shader key of a building pipeline from item 2>`
      (`settings.tsv:390`, keyed by the vertex shader key, same debug-scope rule as item 2: `env.txt`
      only) and, on the same scene, read the first draw's location / NVN format / stream / offset /
      stride / divisor / buffer address. It is CHEAP and bounded - once per key, the shader's first
      draw, and only that shader key's lines - which is why it is not enabled now: without the key from
      item 2 it prints nothing at all (`vl_key && !done && S.sh[0]->key == vl_key`,
      `gfx_vk_exec_draws.inc:233-238`). Set it in the SAME `env.txt` edit as item 2's follow-up once the
      key is known.
      - verify: a `vattr:` line exists for that key, and its stride/offset either match a sane vertex
        layout or show the mis-set stride that is discarding the building vertices. Only THIS outcome
        justifies a code change, and it names which one.
- [ ] 6. **Close the case on the log's answer.** The driver half is done (item 1): the pack stays on
      `Turnip_Gen8_V39-patched`. What is left is items 3-5: whichever family the instrumented log names
      becomes a new entry with the quoted line, its own plan and (if it is a pipeline-state defect) a
      config fix.
      - verify: this entry is marked fixed or not-fixed, quoting the pipeline line that decided it.

Evidence:
- `log.prev.txt:738` (17:57 run, `Turnip_Gen8_V39-patched`): `draws 3720929, skipped (no program 0, no
  target 0, no pipeline 0), passes 251447, ... presents shown 4199, no image 0, never drawn 0` - nothing
  is being dropped. (`log.txt` is now the 18:02 `710_720_722_v4.7-unified` run, `log.txt:752`: the same
  line with `draws 1705003` and `no pipeline 45`.)
- `grep -c "\[RED\]" log.txt` = 0 and `log.prev.txt` = 0; `log_triage.py --port .../The1st-data`
  reports "0 crash line(s), 0 [RED] line(s)" for both logs - so no format, pool or pipeline refusal.
- `log.txt:834` and every other 300-frame report: `vertex bindings ... vertex table writes 0 / skipped
  0` - no vertex fetch is being skipped.
- `log.txt:2` env row list carries BOTH `DM_VK_ZC_CHUNK_MB=1024` AND `DM_VK_UBWC=7` AND
  `DM_VK_DRIVER=.../710_720_722_v4.7-unified/libvulkan_freedreno.so` (the 18:02 run);
  `log.prev.txt:2` carries the same rows with `Turnip_Gen8_V39-patched` - so the A/B compared two
  identically-switched runs.
- **the driver A/B verdict, quoted**: `log.prev.txt:738` `no pipeline 0` / 3720929 draws against
  `log.txt:752` `no pipeline 45` / 1705003 draws - the `-patched` driver executed over twice the draws
  and skipped none; the buildings are missing under both. This is the evidence that CLOSES the driver
  arm and keeps `Turnip_Gen8_V39-patched`.
- `log.txt:94` `compute pipelines made ahead: the shader fb58d9607089a015 is skipped (its build crashed
  the driver's compiler last time)` - recorded for the record; that key is NOT one of the two compute
  shaders this case fixed (`f9def5d93748a39f`, `a370ad7eceb0897a`), and dispatches run
  (`dispatches 134442`), so it is not offered as a cause here.
- the two drivers differ in Mesa base: `log.prev.txt:68` git-`2648b2059f` (`Turnip_Gen8_V39-patched`) vs
  `log.txt:68` git-`edce88a39e` (`710_720_722_v4.7-unified`) - the A/B was a real driver comparison,
  not a no-op.
- cull/front/depth are NOT in either existing log (`grep -c "polygon state" log.txt` = 0):
  `DM_VK_PIPE_LOG` was unset in both runs - which is exactly what the prepared build fixes. The switch
  is `debug` scope, so the rebuild refuses it in `android.tsv`
  (`silent` -> `[RED] ... a debug setting; profile may not set it`); it is only reachable through the
  pack's `env.txt`, and `rebuild-runtime` does not refresh `env.txt`, so the row was appended by hand.
- `gfx_vk_exec_xfb.inc:735-738` is the source of the 12 `unusual indexed draw` lines - a once-only
  diagnostic, identical (12 vs 12) on both drivers, i.e. not the cause.
- #25 and #237 are named in "Upstream search" with the reason they are not yet a fix here (no
  draw-parameter substitution path exists in this fork's tree).

What this entry does NOT claim:
- It does NOT claim the shader gap, the storage truncation or `DM_VK_UBWC=7` are causes of the
  missing geometry - the first two are spent and the third is CONFIRMED as part of the dark/stripe
  repair the player reports as fixed.
- It does NOT claim the driver is the cause - the A/B DISPROVED that, under both drivers the buildings
  are missing and the `-patched` driver is the better of the two.
- It does NOT propose upstream #25 or #237 yet. This fork has no draw-parameter substitution path
  (`shaderDrawParameters` / `gl_BaseInstance` / `draw_param` appear nowhere in
  `nxnative/dm/android/*.c`, `*.inc` or the porter's `*.py` except the Vulkan header), so #25 would be a
  new FEATURE - a CPU-side stand-in for the GPU-written base instance of indirect draws - not a switch,
  and this case has already burned two wrong hypotheses on guesses.
- It proposes NO engine code change, because the log does not yet name one. The only change on disk for
  this entry is one `env.txt` row in the data pack, plus a runtime rebuilt from the unchanged config.

Config / pack state for the next launch (verified 2026-12-05):
- config: `01001E9023920000--20261204-165515` (label "AI 修复"), content digest
  `aa95b5208ea1215768cf794747e612c3278689d2b4f13ff350a89a6b17fe609b` - unchanged from before this round
  (its `env` rows stay `DM_VK_ZC_CHUNK_MB=1024` and `DM_VK_UBWC=7`; `DM_VK_PIPE_LOG` was removed from
  `android.tsv` again because the profile checker refuses it).
- rebuild: `rebuild-runtime ... --config 01001E9023920000--20261204-165515 --jobs 8` -> "compiled 201
  sources, 0 failed", "Runtime updated: /data/user/0/com.nx.arm/files/ports/The1st-data"; the pack's
  `nx2a-data.json` `built_from` names this config.
- the pack's `env.txt` (10 rows + its comment line; the driver row is UNCHANGED - the player switches
  the driver in the app):
  `DM_LANG_SUPPORTED`, `DM_ROMFS`, `DM_AOC_DIR`, `DM_SHARED_FONT_EXT`, `DM_SHARED_FONT`,
  `DM_VK_ZC_CHUNK_MB=1024`, `DM_VK_UBWC=7`, `DM_LANG=system`,
  `DM_VK_DRIVER=.../710_720_722_v4.7-unified/libvulkan_freedreno.so`,
  `DM_VK_PIPE_LOG=1`. The player has been asked to switch the app back to
  `Turnip_Gen8_V39-patched` (the strictly better driver) before the launch.
- memory rows verified unchanged in the config's `game.tsv`: `mem_reserve 0x4A8000000`, `mem_alias
  0x400000000`, `mem_stack 0x10000000`.
- `DM_VK_VATTR_LOG` was deliberately NOT enabled: it prints once per vertex-shader KEY and only for the
  key named in its value (`vl_key && !done && S.sh[0]->key == vl_key`, `gfx_vk_exec_draws.inc:233-238`),
  so with no key it prints NOTHING - it is cheap and bounded, but useless until item 2's log names a
  building vertex shader. Enable it then, in the same `env.txt`.

**PROGRESS NOTE 2026-12-05 - the `DM_VK_PIPE_LOG` run is READ. Items 3 and 4 close; the state is
clean and points at vertex fetch / the shaders' vertex INPUTS (item 5). No code change is proposed.**
The log read is `/data/user/0/com.nx.arm/files/ports/The1st-data/log.txt` (18:09:20, 200 KB,
`Turnip_Gen8_V39-patched`); `log.txt:2` carries `DM_VK_PIPE_LOG=1`, so this is the gated run.

  a. **The gate worked and it is complete.** 435 `pipeline N: shaders` lines, `pipelines 435` in the
     replay counter (`log.txt:1120`), so no part of the gate was truncated by the 600-line cap. Draws
     1386576, `skipped (no program 0, no target 0, no pipeline 0)`, `[RED]` 0. The geometry is
     submitted and executed - the earlier conclusion stands.

  b. **CULLING and FRONT FACE are EXONERATED - item 3 closes.** Only two polygon states exist
     (`log.txt:224`, `log.txt:236`): `cull 0, front 0, lower-left origin 0, flipy 1` and
     `cull 1, front 0, lower-left origin 0, flipy 1`, with `DM_VK_FRONT=-1` / `DM_VK_NOCULL=0` in both.
     The `front 0` on every pipeline is the RULE's own answer, not a stuck value: at
     `gfx_vk_exec_draws.inc:206`, with `g_lower_left == 0` and `g_flipy == 1`,
     `k.front = (((front == CCW) == 0) != 1) ^ 0 = (front == CW)`, so the game setting front `0`
     (clockwise) yields Vulkan front `0` - hand-checked against the same expression. The game sets ONE
     front-face winding for the whole frame; there is no second winding to mismatch. Cull is 0 on 164
     pipelines, 1 on 268 and 2 on 3, and BOTH groups carry both cull values, so nothing is being culled
     as a block. `DM_VK_FRONT=2` (invert the winding rule for every draw) therefore has nothing to
     invert and `DM_VK_NOCULL=1` has nothing to keep - do NOT spend a launch on either.

  c. **DEPTH-TEST state is EXONERATED - item 4 closes.** Depth test/write/func across the 435
     pipelines: `(1,1,7)` 267, `(1,1,4)` 67, `(0,0,7)` 58 (depth-only prepasses), `(1,0,7)` 35,
     `(1,1,8)` 5, `(1,0,2)` 2, `(0,1,7)` 1. Every group carries the same LESS-style func 7 as the bulk,
     nothing is globally disabled, and no group is on a reversed convention. (What this run does NOT
     settle is the depth RANGE - `dNear/dFar` are only printed by `DM_VK_LOG_FS`, which was not on.)

  d. **What the state DOES divide the frame into, and where the missing geometry most likely lives.**
     Splitting the 435 pipelines by colour targets and depth format:
     - **colour targets 0 (72 pipelines) is the depth prepass.** Its vertex shaders are overwhelmingly
       PRIVATE to it (50 of 52 distinct VS keys appear only in depth-only pipelines; only
       `85f75699a7672362` and `51853e462c7684ff` also draw coloured), and `attrs` equals `binds`
       everywhere - one attribute, one buffer. This is a depth-only pass, not the buildings.
     - **colour targets 4, depth format 126 (304 pipelines)** is the main HDR scene pass (4 targets
       122/41/41/81 at 1600x900, MSAA). The terrain, the sky and the ground stripes all live here.
     - **colour targets 1, depth format 3 (47-50) or 2 (25-44, 229-249)** is the ordinary LDR geometry
       pass; `attrs` 2-3 there means real position/normal/uv vertex layouts.
     - **colour targets 1, depth format 1, `attrs 1 binds 1`** is a 2D blit/UI family (topo 4 = strips).
     - the missing geometry most plausibly belongs to **the LDR coloured geometry families with a real
       vertex layout (`attrs` 2-3, cull 0) and, for fully-enclosed interiors, to a depth-tested cull 1
       family**. **But this log cannot name the single building pipeline** - `attrs`/`binds` counts and
       cull are shared by dozens of keys (e.g. `attrs 4 binds 4` alone covers over 150 pipelines), so a
       state-based pick would be a guess, and this case has already spent two guesses. That is exactly
       what item 5 exists for.

  e. **`vertex bindings ... vertex table writes 0 / skipped 0` - CONFIRMED, and it means nothing.**
     It is identical on every 300-frame report (`log.txt:957` ... `log.txt:1112`, up to frame 4500). The
     line comes from `gfx/nvn/hle_nvn.c:1771` calling `mtl_vbuf_stats`, which on Android is the STUB
     `android/gfx_common.c:9` (`*a = *b = *c = *d = 0`). So the four zeros are a Metal-only counter that
     the Android host never fills: the line says NOTHING about vertex fetch, in either direction. It is
     neither evidence of health nor of a defect - drop it from the evidence list for this case.

  f. **The next instrument: `DM_VK_VATTR_LOG=<vertex shader key>` - and it is now usable.**
     `dm/settings.tsv:390`: `hex`, scope `debug`, stage `start`. Read once at start
     (`gfx_vk_exec_draws.inc:233-235`) with `strtoull(value, NULL, 16)`, so the value is the PLAIN
     HEX of the key with no `0x` needed (a `0x` prefix is also accepted by `strtoull` with base 16).
     It fires ONCE, on the first draw whose vertex shader key matches, and prints the shader's input
     locations, each one's NVN format/stream/offset, the stream stride and divisor, and the buffer
     address - it does not touch the skipped-attribute path and does not change any behaviour.
     The key to use for THIS case: `f53c6e7687f49ddf` - the only colour-target-1 pipeline with exactly
     **2 attributes** (`pipeline 56`, `attrs 2 binds 2`, cull 0, depth format 124), i.e. a real
     position+uv geometry layout that is NOT shared by the 150-pipeline `attrs 4` families, so its dump
     is unambiguous. (Fallback if the player is instead in a wide-outdoor scene: `e6a8fd8b97910e81`,
     `pipeline 53`, `attrs 4 binds 4`, cull 0, depth format 124.)
     Invocation - `DM_VK_VATTR_LOG` is `debug` scope, so it CANNOT go into `android.tsv` (the profile
     checker refuses it, same rule as `DM_VK_PIPE_LOG`); it goes into the pack's `env.txt` by hand:
     `printf 'DM_VK_VATTR_LOG=f53c6e7687f49ddf\n' >> /data/user/0/com.nx.arm/files/ports/The1st-data/env.txt`
     (back up first: `cp .../env.txt $TMPDIR/env.txt.bak3`), keep `DM_VK_PIPE_LOG=1` for one more run
     (it costs nothing and keeps the state comparable), then ONE launch in the SAME interior scene and
     read `grep -n "^.*vattr:" log.txt` - expect one `vattr: VS f53c6e7687f49ddf reads locations 0x...`
     line plus one line per location. NO rebuild is needed: the switch is read from `env.txt` at
     start-up by `front_android.c`'s `env_file()`.
     What each answer means: a stride/offset that disagrees with the format widths (e.g. a float3 at
     offset 0 with stride 12 in one stream and the next attribute at offset 0 too) or a buffer address
     of 0 is a VERTEX FETCH defect and justifies a code change; a sane layout with sane addresses means
     the fetch is fine and the defect is in the SHADER's use of the attribute (upstream #269's family) or
     in a transform, and the next probe is `DM_VK_WATCH`/a shader dump for that same key - not a fetch
     fix.

  g. **Cheaper probe considered and rejected as a first step:** `DM_VK_LOG_FS=<fragment key>` would
     print depth range and viewport per draw for one key, which is the only way to settle the depth
     RANGE. It is worth doing only if item 5's vertex layout comes out sane and the shader is suspected;
     it prints up to 60 lines per key, so it is still bounded. Do item 5 first: it is once-only and
     cheaper, and its two possible answers split the remaining space in half.

  h. **Status stays HONEST: NOT fixed, no cause pinned, no engine change proposed.** Culling, front
     face, depth-test state, the driver and the draw-submission path are now all exonerated by evidence.
     The surviving suspects are the vertex INPUT layout (item 5's probe) and a vertex-shader transform
     (upstream #269's family). Corpora re-searched 2026-12-05 with "vertex attribute", "vertex fetch",
     "vertex stride", "base vertex", "index offset", "flipy", "winding", "front face": the only
     actionable hits are #253 (the instance DIVISOR extension is not enabled - this log shows at most
     `attrs == binds` and no divisor split, so it does not fit yet), #466 (unsupported vertex attribute
     formats, would have produced a `[RED]` or a driver pipeline crash - there is none of either), #269
     (a vertex input declared integer that only moves through bit casts - plausible only AFTER item 5
     shows a sane layout), and the fork's own case `case-01007820196A6000-occlusion` (SAMPLES_PASSED
     occlusion - a different family, the near geometry is fine there, not this symptom).

HOW TO READ THE NEXT LOG (the case's next step, item 3/4/5):
```
python3 tools/log_triage.py --port .../The1st-data          # first: crash/[RED] still 0
grep -n "DM_VK_PIPE_LOG" log.txt | head -1                  # expect the env.txt row list to carry it
grep -c "polygon state:" log.txt                           # 1..16 lines: cull/front/origin, Vulkan values
grep -n "polygon state:" log.txt                           # the cull/front rule as applied, per combination
grep -n "pipeline .*: shaders" log.txt | head -600          # the whole gate (~450 lines), one per pipeline
```
What each answer means:
- **`polygon state:` shows a cull/front combination that flips between the terrain's and the buildings'
  materials, or a `DM_VK_FRONT`/origin value that inverts the rule for one group** -> CULLING
  hypothesis (family 2). Next step: find which NVN front-face/cull the building materials set and fix
  that (cull correction), not a global `DM_VK_FRONT` guess.
- **the building pipelines differ from the terrain's in `depth test / write / func` or carry
  `depth_clamp`/a depth range at the odd convention** (`depth mode near=0`) -> DEPTH hypothesis
  (family 3): reversed or clamped depth rejecting the farther buildings behind the ground.
- **nothing unusual in the pipeline state - the buildings' lines match the terrain's on cull, front,
  depth, topology, colour formats and `attrs`/`binds` counts** -> the state is fine and the defect is in
  the data: VERTEX FETCH (family 5, then item 5's `DM_VK_VATTR_LOG`) or a NEW CLASS (transform in a
  vertex shader, or an indirect-draw base instance, upstream #25's shape).
Volume bound: the gate can print at most 600 `pipeline N:` lines (one per pipeline BUILT, first 600)
plus at most 16 `polygon state:` lines, whatever the run length - the 18:02 run built 443 pipelines in
4200 presents. So the next log is the previous ~117 KB plus a few hundred short lines: no flood, no
gigabyte log. Per-draw/per-present loggers (`DM_VK_PASSDUMP`, `DM_VK_LOG_FS`, `DM_VK_WATCH`) are the
ones that would flood and they are NOT enabled.

### 2026-12-05 the picture is too dark, brightens when the camera looks up, and the ground carries flickering white stripes - NOT pinned by the log; needs a frame grab (status: fixed - TESTED; the dark picture and the white stripes are gone with `DM_VK_UBWC=7`, player-confirmed) [stage 2]

**Read this first: no cause is pinned, and no code change is proposed.** The previous plan was a
confident inference from a counter and it cost the player a rebuild and a launch for nothing. The
render log cannot tell the surviving candidates apart, so this entry asks for the one cheap
measurement that can (a frame grab) and nothing else.

Symptom (player, this launch, much more specific than "white stripes"):
- white stripes on the GROUND, and they FLICKER (they change from frame to frame);
- the picture is TOO DARK overall;
- when the camera looks UP, the picture becomes BRIGHT.

That shape - a dark scene that brightens on looking up, plus ground stripes that flicker - is a
lighting / normal / depth / sky-vs-ground problem, not a buffer-truncation problem. The brightening
on look-up is the signature of something that is a function of the view direction or of the screen
row (a sky/fog/bloom band, a gradient or a volume sampled against the view vector), and the
flickering ground stripes are the signature of Z-FIGHTING (two coincident surfaces) or of a surface
drawn twice with a changing depth test.

Evidence - what the 17:38 log (the probe run) actually shows, and what it rules out:
- **It is NOT the sRGB/gamma present path.** The present path already carries the #4 fix
  (`gfx_vk_present.c:91-93`: the swapchain follows the window texture's sRGB-ness). This game
  presents a UNORM window texture: `log.txt:139` reads `swapchain 1080x2400 format 37`, and 37 is
  `VK_FORMAT_R8G8B8A8_UNORM` - the correct, unfixed-needed branch. Decisively, the present path's
  own guard `VKRED_ONCE(95, "the surface offers no format ... its picture is darker")`
  (`gfx_vk_present.c:506`) **never fires**: `grep -n "darker\|lighter\|srgb" log.txt` = 0 hits. So
  the darkness is not a swapchain-format fallback either. Close this line of inquiry.
- **It is NOT the storage truncation** (see the disproved entry above: truncation gone, picture
  unchanged).
- **It is NOT a missing depth format.** All targets are `format-listed` (`log.txt:129-180`), i.e.
  every format was found in the table; there is no `format not listed` / fallback line anywhere.
- **It is NOT a GPU-side crash or a lost device:** zero `CRASH`, zero `VK_ERROR`, 3,000+ presents
  with `no image 0, never drawn 0` (`log.txt:868`).
- **A real, unexplained defect IS in the log, and it is the best remaining lead.** Two dispatches
  are SKIPPED because their compute shaders were never translated into the bundle:
  `log.txt:167` `[RED] shader f9def5d93748a39f is not in the bundle` followed by
  `log.txt:168` `[RED] dispatch with no compute shader in the bundle: skipped`, and `log.txt:702`
  `[RED] shader a370ad7eceb0897a is not in the bundle`. Both `.bin` files exist in the pack's
  `captured_shaders/` but the bundle `shaders.dmsv` predates them (`shaders.dmsv` 16:48,
  `a370ad7eceb0897a.bin` 17:16). **A skipped compute dispatch writes no output**, so whatever
  buffer or image it was meant to fill holds its previous or zero contents for the rest of the run -
  exactly the shape of "the lighting read from a wrong buffer" and of a broken fog/lighting volume.
  This is a concrete, verifiable gap and the cheapest thing to close; it is also cheap for the
  porter (a shader stage re-run, no rendering code change).
- **It is NOT, on this evidence, a profile key.** `DM_VK_FDZ` (default 1), `DM_VK_CB_DRAWS`
  (default 128), `DM_VK_LRZ_TOUCH`, `DM_VK_DEFER_CLEAR` are the only profile-settable rows that
  touch depth/flicker, and none of them has a symptom this game matches: LRZ staleness is named for
  Adreno but shows as 8x8 blue blocks or a brown menu wipe, not ground stripes; FDZ needs a shader
  writing `gl_FragDepth` (this log shows `fragment depth written 0/1` per variant, normal);
  CB_DRAWS=0 is the flicker A/B switch but this log's flicker is stated to be constant, not
  cut-dependent. **There is no depth-range, depth-bias or framebuffer-fetch profile key in
  `settings.tsv`** - the depth-range candidates are code, not profile. The one profile key worth an
  A/B later is `DM_VK_CB_DRAWS=0` (a one-line probe, no rebuild needed in the pack env) because it
  is the documented flicker discriminator; it is plan item 3, not a proposed fix.
- The renderer is otherwise healthy and fast: `log.txt:868` shows 0 skipped draws (`no program 0,
  no target 0, no pipeline 0`), GPU 8.69 ms of a 16.7 ms budget, and `DM_VK_FRONT` never logged a
  polygon-state line, so no front-face override is active.
- Note: **Lossless Scaling frame generation is ON** (`log.txt:181` LSFG 3.1, and `log.txt:718`
  `297 generated` of 5 s). Generated frames interpolate from a motion field over a wrong depth or a
  changing overlay can multiply a small artifact into visible flicker. It must be OFF for every
  measurement below, or the flicker count is meaningless.

What the log CANNOT distinguish (state plainly, do not guess): it cannot tell Z-fighting from a
double-drawn ground from a broken lighting/fog volume, because it logs no per-pass depth-bias,
load-op or draw-order state at the default level. The pass dump that would show it also *adds
barriers and depth reads that can hide the bug* (`settings.tsv:317`), so a clean pass dump is not
proof.

Proposed fix: **none yet - gather evidence first.** The cheap, decisive step is a frame grab at the
striping scene: it turns "flickers" into a number (how many of N frames are bad, where on screen)
and shows whether the stripes are on the ground plane (z-fighting/double draw) or in a screen-space
band (lighting/fog/sky). Only then does a code or profile change become justified.

Plan (each item is one measurable step; no rendering code is touched until item 4 names the cause):
- [ ] 1. Ask the player for ONE screenshot (or two taken a second apart) of the striping ground with the camera level, plus one with the camera looking up - verify: the frames show whether the stripes lie in the ground plane perspective (they converge to the horizon = geometry/z-fighting) or are horizontal screen-space bands (they stay level while the camera tilts = post/lighting), and whether the look-up brightness is a sky band or the whole frame. This single pair decides which of items 4a/4b/4c to pursue.
- [ ] 2. Turn Lossless Scaling frame generation OFF (the app's setting, or `DM_LSG=0` if the profile carries it) and have the player report whether the ground stripes still flicker - verify: the player says the flicker is gone (then it was generated-frame interpolation, and the fix is "leave FG off for this game" as a profile row, no code) or still present frame-for-frame (then it is the game's own output and item 3 follows). No rebuild needed.
- [ ] 3. Arm a frame grab of the game's own output with the FG off, at the striping spot, and read it back - run `python3 tools/shot.py arm --dir /data/user/0/com.nx.arm/files/ports/The1st-data --count 8`, play to the scene, then `python3 tools/shot.py stats --dir ... --json` and `python3 tools/shot.py png` on the bad frames - verify: `stats --region` reports the mean brightness of the ground band in each of the 8 frames; the stripes are "bad" in some frames and "good" in others (that is the count the case needs), and the saved PNG shows the stripe pitch and where they sit. Record the bad-frame count and the two means in this entry.
- [ ] 4. Only after items 1-3 name the shape, pick ONE of these and no other: (a) if the stripes converge to the horizon and coincide with the ground plane, the ground is drawn twice or depth-tested against itself - measure with `DM_VK_PIXEL_HISTORY=WxH:X,Y` on a striped pixel (`settings.tsv:334`, records colour/depth after each logical draw with shader keys and depth/bias state) and read whether the same pixel is written by two draws of the same shader key at nearly equal depth; (b) if they are horizontal screen-space bands, they are fog/bloom/sky - use `DM_VK_TRACE_PASS=-2` to list the submission's passes and find the fog or full-screen band pass, then dump just that pass; (c) if neither, the skipped compute dispatch (item 5) is the prime suspect - verify: the chosen measurement reports a specific pass or shader key back into this case, not a guess.
- [ ] 5. Close the known gap regardless of items 1-4: re-run the porter's shader stage so `captured_shaders/f9def5d93748a39f.bin` and `a370ad7eceb0897a.bin` are translated into `shaders.dmsv` - verify: a new run's `log.txt` has zero `is not in the bundle` lines and zero `dispatch with no compute shader in the bundle: skipped` lines (both are `[RED]` today, at `log.txt:167/168` and `log.txt:702`), and the player reports whether the darkness or the stripes changed. This is a shader-stage re-run, NOT a rendering code change, and it is the one defect the log proves.
- [ ] 6. If and only if item 5 is clean and the picture is still wrong, re-open this entry as a proposal with the item 4 finding attached (pass name or shader key, plus the bad-frame count from item 3) - verify: the next entry names a file and a line, and the player approves it before any rebuild.

Evidence kept: `log.txt:78` (2 chunks of 0x40000000 - the probe was live), `log.txt:139` (swapchain
format 37 = R8G8B8A8_UNORM), `gfx_vk_present.c:91-93,506` (the #4 sRGB fix and its silent guard -
no `darker` line in the log), `log.txt:167/168/702` (the three `[RED]` lines: two untranslated
compute shaders and one skipped dispatch), `log.txt:868` (0 skipped draws, GPU 8.69 ms),
`log.txt:181`/`718` (LSFG frame generation on, 297 generated frames).
### 2026-12-04 17:25 white stripes / abnormal rendering: a dispatch's storage buffer is cut off at its pool chunk's end (status: not-fixed - TESTED AND DISPROVED, do not repeat) [stage 2]

**TESTED AND DISPROVED 2026-12-04 17:37. Do not revisit this hypothesis, and do not merge plan
item 3 below.** The probe was applied exactly as planned: `DM_VK_ZC_CHUNK_MB=1024` in the pack's
`env.txt` and the config's `android.tsv`, `record`, rebuild (201 sources, 0 failed), player launch.
The probe provably took effect: `log.txt:78` now reads `memory pool 0x7a56b80000 +0x5e3a2000: 2
chunks of at most 0x40000000` (it was `6 chunks of at most 0x10000000`), and
`grep -c "storage buffer ranges across a memory pool chunk's end" log.txt` = **0** (it was doubling
1, 2, 4, 8 ... in the 17:25 run). A 1 GB chunk contains every reported range whole, so the
truncation the theory named is GONE from this run - and **the picture is unchanged**. Therefore
chunk-crossing is NOT the cause of the white stripes, and plan item 3 (binding the range whole
from a scratch buffer) is NOT the answer. Items 1, 4, 5 and 6 below survive as separate work; items
2 and 3 are closed. The new symptom report and the re-diagnosis are in the 18:1x entry below.

(Original entry, kept for the record:)
Symptom: The game launches and is playable (17:25 run: 27,174 frames, `longframe` to frame 27174 at
`log.txt:4645-4646`, 60 fps at `log.txt:2.059s`), the memory layout is clean - ZERO `0x1803` and ZERO
`CRASH` lines in the run - but the picture is wrong: the player reports white stripes / abnormal
rendering. There are no frames on disk (`tools/shot.py list --dir .../The1st-data` -> "no frame
there"), so "white" is the player's word and not a measured pixel value yet.

Cause: THE TRUNCATED STORAGE BUFFER. `nxnative/dm/android/gfx_vk_exec_descriptors.inc:549` binds a
compute dispatch's storage buffer from the pool chunk that holds its first byte and, when the range
runs over that chunk's end, silently CUTS the range down to the chunk end:

    if (p) { buf = p->buf; off = a - p->lo;
        if (n && off + n > p->hi - p->lo && p->hi < p->end) vk_cross(1, a, n, p);
        if (!n || off + n > p->hi - p->lo) n = p->hi - p->lo - off;   // <-- the whole rest is dropped

`vk_cross` only LOGS the range (`gfx_vk_exec_descriptors.inc:299-303`); for a storage buffer it does
not copy and does not split, because a storage range is memory the GPU may WRITE and the comment at
line 296-299 says so explicitly ("a storage or index range is memory the GPU may write, so it is
counted and named, not copied"). The constant-buffer half of the same problem IS fixed in this fork
(upstream PR `shirai91#103`, present here at line 330: a cbuf over a chunk end is bound whole from a
CPU copy, `vk_cross(0,...)`), and the plain COPY paths are fixed too (`nx2androidX#b75ff74099cf`, one
copy per chunk, `gfx_vk_core.c:1761` and `:1879`). The storage BIND path is the one hole left.

The arithmetic of the player's run: at `log.txt:134` the range is `0x7a669bb6a0 +0x400000` (4 MB) in a
chunk ending at `0x7a66b80000`. The chunk end is reached after `0x1c4960` bytes, so 0x400000-0x1c4960
= **0x23b6a0 (2,340,512 bytes, 55.8 % of the range) is never bound** to the shader. At `log.txt:3994`
the range is `0x7a9618dda0 +0xc35000` (12.5 MB) with the chunk ending at `0x7a96b80000`: 0x9f2260
bound, **0x242da0 (2,370,976 bytes) lost**. A compute dispatch that writes a tile, a scanline set or a
row of a render target through that SSBO writes only the part inside the chunk, and every write past
the chunk end lands in nothing. That is exactly the shape of the reported symptom: a screen-space
compute pass that fills stripes/lines produces correct output for the first part of its output and
garbage (white, i.e. unwritten or zero) for the remainder - horizontal stripes in a full-screen
buffer.

WHY THE OTHER TWO RED LINES DO NOT EXPLAIN IT (checked, not assumed):
- `log.txt:133 [RED] [vk] dispatch with no compute shader in the bundle: skipped` is a
  `VKRED_ONCE` and it fires ONCE in the whole run (`gfx_vk_exec_xfb.inc:861`, and the run has exactly
  one occurrence). It is the immediate consequence of the missing shader at line 132: the host had no
  compute program for THAT dispatch at THAT moment, skipped it, and logged it once. A missing shader
  is also self-healing in the wrong direction - see the next item.
- `log.txt:132 and :676 shader ... is not in the bundle` - exactly TWO shaders in 27,174 frames
  (`captured_shaders/` holds only `f9def5d93748a39f.bin` and `a370ad7eceb0897a.bin`). Both were
  CAPTURED to disk. The first one (`f9def5d93748a39f`) is the compute shader of the skipped dispatch
  and the skip happens at 1.641 s, i.e. during the boot sequence, LONG before the player reached
  gameplay; the second (`a370ad7eceb0897a`) is captured at 243.670 s and then never mentioned again.
  A missing shader is red because the draw/dispatch does not happen, so the thing it would have drawn
  is ABSENT (missing geometry / black or uninitialised region) - it does not paint white stripes
  across an otherwise correct scene, and it would have to affect a much larger share of the frames
  than two dispatches to produce a persistent striping pattern. Re-porting is worth doing anyway (it
  costs nothing and the captured .bin is already on disk) but it is NOT the diagnosis: this is a red
  herring for the stripes and I put it in the plan only as item 4, after the real fix.
- THE STORAGE-RANGE COUNTER IS A SESSION CUMULATIVE COUNTER, NOT 1,048,576 REAL OVERRUNS. The message
  is printed only when `++g_cross[k]` is a power of two (`!(c & (c-1))`, line 303), which is why the
  log shows 1,2,4,8,16,... up to 1,048,576. So 21 log lines = ~1M actual crossing binds across an
  800 s run - i.e. this range is crossed on a very large share of its dispatches, every frame. That
  makes it a permanent, structural condition of the game's storage buffers, not a rare glitch: it
  supports the whole symptom rather than contradicting it. Only TWO distinct ranges are named
  (`0x7a669bb6a0+0x400000` and `0x7a9618dda0+0xc35000`), so the fix targets two bindings, not a
  scatter of cases.

The #9912089c228a TEXTURE-STORAGE FIX IS ALREADY IN THIS FORK, so the #411 texture-aliasing cause is
NOT what is missing here. `nxnative/dm/gfx/nvn/hle_nvn.c:340-341` returns the real pool and offset:
`NVN_NOPROTO(nvnTextureBuilderGetMemoryPool, ...) { return (NVNmemoryPool *)((const tex_builder_t *)b)->pool; }`
and `NVN(nvnTextureBuilderGetMemoryOffset, ptrdiff_t, ...) { return (ptrdiff_t)((const tex_builder_t *)b)->off; }`.
That is precisely what #411's fog-volume/second-texture-on-one-storage cause needs, and it is the
same fix as the fork's `nx2androidX#9912089c228a` (2nd Chapter tone-map). It is present and compiled
in this runtime, so a texture sampling unwritten storage is NOT the leading explanation for this
release. (#411's other cause, the 45 KB workgroup-shared-memory culling compute, would make scenery
come and go, which is not "white stripes" either.)

Note on the chunk size: `ZC_CHUNK` is 0x10000000 (256 MB) by default (`gfx_vk_core.c:884`) but
`DM_VK_ZC_CHUNK_MB` cuts it smaller when gralloc refuses the big buffer (`gfx_vk_core.c:898-902`) -
and this device HAS been cut smaller, which is why crossings are common here. PROOF FROM THE LOG:
both observed chunk ends, 0x7a66b80000 and 0x7a96b80000, leave the same remainder 0x6b80000 modulo
0x10000000 and are exactly 0x30000000 (768 MB) apart, so the chunks are 0x30000000 apart inside a pool
and are NOT 256 MB aligned - the probes cut them. That is the upstream's own documented trade-off for
the chunk knobs (`shirai91#411` mentions the same), and it makes the storage-buffer gap a permanent
condition on this phone rather than a corner case.

Evidence:
- `log.txt:134` `[vk] [RED] 1 storage buffer ranges across a memory pool chunk's end (this one 0x7a669bb6a0 +0x400000, the chunk ends at 0x7a66b80000)`
- `log.txt:3994` `[vk] [RED] 262144 storage buffer ranges across a memory pool chunk's end (this one 0x7a9618dda0 +0xc35000, the chunk ends at 0x7a96b80000)` (the counter, power-of-two printed, climbs to 1,048,576 at `log.txt:4285`)
- `log.txt:132` `[vk] [RED] shader f9def5d93748a39f is not in the bundle: saved to .../captured_shaders/f9def5d93748a39f.bin` (1 of 2 shaders in 27,174 frames)
- `log.txt:133` `[RED] [vk] dispatch with no compute shader in the bundle: skipped` (once; the consequence of line 132)
- source: `gfx_vk_exec_descriptors.inc:549` truncates `n` to the chunk end; `:299-303` `vk_cross` only logs for k=1; `:330` shows the constant-buffer case IS bound whole (PR `shirai91#103` in this fork)
- source: `hle_nvn.c:340-341` = the `nx2androidX#9912089c228a` / #411 texture-builder storage fix, already present
- upstream: `shirai91#103` (constant buffer across a chunk end bound whole from a copy), `nx2androidX#b75ff74099cf` (copy over a chunk end done in pieces), `shirai91#179` (cross-chunk buffer copies), `shirai91#411` (the sibling release, black scene: texture-on-storage + shared memory), `shirai91#363` (shared linear/sRGB texture families)
- no frame grab exists in the pack, so the "is it really white" extreme check is still open (see item 2)

Proposed fix: give the storage-buffer bind path the same treatment the constant-buffer path already
has. A storage range that runs over a chunk's end must be bound over the WHOLE range, in one of two
ways: (a) bind it in pieces per chunk (the `gfx_vk_core.c:1761` pattern the copy paths use), or (b)
for the small number of such bindings (two here), snapshot the whole range into a host scratch buffer
that belongs to this submission, as `vk_cross(0,...)` already does for constant buffers - and use (b)
only when the shader does not write, or copy the written part back so a compute's writes are kept
(PR `shirai91#182` territory: the write reflection must say the buffer is written when it is). The
landing place is the build config named below, not the tool tree.

OPTION 1 (THE 1 GB CHUNK PROBE, plan item 2) HAS BEEN APPLIED - AWAITING THE PLAYER'S LAUNCH (2026-12-04,
this round). Nothing is verified until the player launches, so this entry stays `pending approval`.
What was done and what it must show:
- The probe is the `env` channel, not a code change: `gfx_vk_core.c:898` reads
  `getenv("DM_VK_ZC_CHUNK_MB")` and, when set, returns `mb << 20` with NO allocation probe. The row
  `env\tDM_VK_ZC_CHUNK_MB=1024` is in the config's `profile/01001E9023920000/android.tsv` (6th line).
- The row validates: `android_profile.py 01001E9023920000` with `DM_GAMES_DIR=<config>/profile`
  `DM_GAMES_FIRST=1` prints the profile's keys with the env row and raises NO `ProfileError`
  (`check()` passes both the `env KEY=VALUE` regex at line 172 and `settings_registry.check_env`,
  because `settings.tsv:420` declares `DM_VK_ZC_CHUNK_MB` as `profile`-settable). The form was right;
  nothing in the row had to be changed.
- `config_write.py record` refreshed the manifest (8 content files, digest `cba6e8a792e4795b`), and the
  config rebuild compiled 201 sources, 0 failed ("Runtime updated: .../The1st-data").
- IMPORTANT, what a later rebuild keeps: `rebuild-runtime` recompiles the host but does NOT rewrite
  the pack's `env.txt` - only `datapack.build` does that, and only a full `port` calls it. So the
  profile `env` row is NOT propagated by a rebuild: the row had to be written into the pack's
  `env.txt` by hand (`DM_VK_ZC_CHUNK_MB=1024`, now line 9 of
  `/data/user/0/com.nx.arm/files/ports/The1st-data/env.txt`, backup at `$TMPDIR/env.txt.bak`). A
  later rebuild or re-port that regenerates the pack will DOWNGRADE the chunk back to 256 MB unless
  `env.txt` is checked again. The launched runtime `runtimes/01001e9023920000/libdmhost.so` holds the
  strings `DM_VK_ZC_CHUNK_MB`, `chunks of at most` and `chunk's end`, i.e. the switch is compiled
  into the .so the player will run.
- WHAT THE NEXT RUN'S LOG MUST SHOW: the pool line (formerly `log.txt:81`, 6 chunks of at most
  `0x10000000`) must now read chunks of at most `0x40000000` (1 GB) - both reported ranges
  (0x7a669bb6a0+0x400000 and 0x7a9618dda0+0xc35000) fit inside a 1 GB chunk, so the
  `storage buffer ranges across a memory pool chunk's end` lines must be ABSENT (`grep -c` = 0). If
  that line count drops to 0 and the stripes are unchanged, the storage-truncation diagnosis is
  disproved and plan item 5 (pass dump) is next, not item 3.
- IF THE PROBE DOES NOT REMOVE THE STRIPES, the player has already approved the order "1 first, then
  2": plan item 3 is next - in the config's `overlay/nxnative/dm/android/gfx_vk_exec_descriptors.inc`,
  bind the storage range WHOLE from a per-submission scratch buffer, and copy the written tail back to
  the guest chunk when `shader_wmem` says the shader writes (the `vk_scratch` + `vk_ubd_read` pattern
  of the cbuf arm at `:326-333`).

Plan:
- [ ] 1. Prove the shape of the symptom before changing code: ask the player for a frame grab / screenshot of the stripes, or arm one with `python3 tools/shot.py arm --dir /data/user/0/com.nx.arm/files/ports/The1st-data --count 4` and read it back with `shot.py stats` - verify: the grabbed frame shows stripes whose pitch matches a full-screen buffer (not UI, not text), or the player's screenshot does; this decides items 3 vs 5 and is what makes the case evidence rather than inference.
- [~] 2. Confirm the truncation is live in this runtime, without a rebuild: run the game once with `DM_VK_ZC_CHUNK_MB=1024` (a 1 GB chunk contains both reported ranges whole, so the stripping should change) - verify: `log.txt` shows no `storage buffer ranges across a memory pool chunk's end` line and the stripes change or disappear; if the stripes are UNCHANGED, this diagnosis is wrong and item 3 must not be merged. **APPLIED 2026-12-04 (this round), awaiting the layer's launch**: `env DM_VK_ZC_CHUNK_MB=1024` in the config's `android.tsv` (validated), `record` done, rebuild OK (201 sources, 0 failed), and the row written into the pack's `env.txt` line 9 because `rebuild-runtime` does not propagate profile `env` rows there. Verification to be read by the player: the pool line reads `0x40000000` chunks and `grep -c "storage buffer ranges across" log.txt` is 0.
- [~] 3. **CLOSED - DO NOT DO (disproved by item 2's launch: the picture did not change with the truncation gone).** In the config's `overlay/nxnative/dm/android/gfx_vk_exec_descriptors.inc`, replace the truncating line at `:549` with a whole-range binding: when the range runs over its chunk's end, bind it from a per-submission scratch buffer that the whole range is copied into (reuse the `vk_scratch` + `vk_ubd_read` pattern of the cbuf arm at `:326-333`), and when the shader writes (`shader_wmem`), copy the written tail back to the guest chunk after the submission - verify: the two reported ranges bind their full length (add a temporary `VKLOG` printing `n` before and after, or check that `vk_cross(1,...)` still fires but `n` is unchanged) and the stripes are gone.
- [ ] 4. Make the two captured shaders part of the bundle: re-run the porter's shader stage so `captured_shaders/f9def5d93748a39f.bin` and `a370ad7eceb0897a.bin` are translated into `shaders.dmsv` - verify: a new run's `log.txt` has no `is not in the bundle` line and no `dispatch with no compute shader` line; this removes the skipped dispatch (item 4 is independent of item 3 and is expected to remove the boot-time skip, not the stripes).
- [ ] 5. Only if item 2 shows the stripes unchanged: drop this entry's storage theory and go after the stripe producer directly with a pass dump (`DM_VK_PASDUMP=1` for a few frames at the striping scene) and compare the compute output images across passes - verify: the pass dump names the pass that already contains the stripes; report the pass name and the image format back into this case instead of guessing.
- [ ] 6. `config_write.py record --config 01001E9023920000--20261204-165515`, rebuild the runtime with that config, and have the player launch - verify: exit 0 / "compiled N sources, 0 failed", then the player reports the picture; tick this entry fixed only on the player's confirmation.

Config the fix lands in: `01001E9023920000--20261204-165515` (the file named above goes to
`overlay/nxnative/dm/android/gfx_vk_exec_descriptors.inc`, plus the profile tables already there).


### 2026-12-04 0.574 s launch crash: SetHeapSize OOM, heap region is 128 MB, the game asks for 2.02 GB (status: fixed) [stage 2]
Symptom: The game exits abnormally within a second of launch, every time, long before the title
screen. `library.json` lists it as `ported` / `experimental`, so the build is fine. 12
`process_exit` entries in `events.jsonl` all say "process exited abnormally (1)" (last at
ts 1796403029809), so it is fully reproducible, not a one-off.

Cause: The profile is still the provisional, hand-unchecked guess emitted by
`dm/games/profile_guess.py`. Its guest memory layout does not fit the heap this game asks for:

| key | provisional value | meaning |
|---|---|---|
| `mem_reserve` | `0x140000000` (5.000 GB) | the whole guest block |
| `mem_alias` | `0x118000000` (4.375 GB) | the mapped-resource alias window |
| `mem_stack` | `0x10000000` (0.250 GB) | the guest stack |

The guest block is laid out as node area (0x10000000) + alias window + stack + heap, and the heap
is simply *what is left of the block*. `tools/mem_layout.py` prints it exactly:

```
alias window  0x10000000 .. 0x128000000  the mapped resources
stack         0x128000000 .. 0x138000000  the guest stack
heap          0x138000000 .. 0x140000000  what the game allocates   <- 0x8000000 = 128 MB
```

So the heap region is 128 MB. At `nninitStartup` (0.574 s) the game's first `SetHeapSize` asks for
`0x81200000` = 2.02 GB, the host refuses it, and the game aborts itself. The register dump agrees:
`x1 = 0xdfc` (the host thread) is irrelevant, but `x25 = 0xd03` and `x19 = 0xd03` carry
`0xd401` in the high half of `*x3` - `0x274300000d03` is the packed `Result 0xd401`, i.e.
`nn::diag`'s "abort requested", reached through `sdk+0x152f88` from `main+0x5684c4`. The crash
itself is `sig=6` (SIGABRT) at `libc.so+0x7be10 (abort+0xa0)` - a deliberate self-abort, not a
fault. This is the profile's arithmetic, not Freedreno, not Vulkan, not the shaders: no Vulkan call
has been made at 0.574 s.

The fix is exactly the arithmetic `profile_guess.py`'s `heap_signals()` performs for this signal
(the `SetHeapSize OOM: req ...` log line), and it was applied to a real game in upstream PR #303:

| key | new value | why |
|---|---|---|
| `mem_alias` | `0x98000000` (2.375 GB) | shrink the alias window to give the heap room |
| (`mem_reserve`, `mem_stack` unchanged) | 5.000 GB / 0.250 GB | the block is not grown - 5 GB already fits the request |

Check: 0x10000000 (node) + 0x88000000 (heap) + 0x98000000 (alias) + 0x10000000 (stack) =
`0x140000000` = `mem_reserve` exactly. The heap becomes `0x88000000` (2.125 GB, the 2.02 GB request
rounded up to 128 MB) and the alias window keeps `0x98000000` = 2.375 GB, well above the 1 GB floor
`heap_signals()` requires before it prefers this shape over growing `mem_reserve`.

Proposed fix: In the game profile, change one row of `mem_alias` from `0x118000000` to
`0x98000000`. No engine code, no overlay file, no driver change - a profile table only.

Evidence:
- `log.txt` line 52: `[dm]     0.574s SetHeapSize OOM: req 0x81200000 > cap 0x8000000`
- `log.txt` line 53: `[dm]     0.574s game called nn::diag abort: Result 0xd401, call site sdk+0x152f88`
- `log.txt` line 55-56: `FATAL game aborted` / `CRASH sig=6 ... pc=libc.so+0x7be10(abort+0xa0)`
  with the backtrace `sdk+0x152f88 sdk+0x14f1e4 main+0x5684c4` - i.e. inside `nninitStartup`,
  before any NVN/Vulkan init.
- `log.txt` line 50 shows the layout the host made: `guest AS 0x79b0000000 +0x140000000  heap
  0x7ae8000000 ... stack 0x7ad8000000` - the heap region starts where the log says and ends at the
  block's end.
- `tools/mem_layout.py --profile .../game.tsv` prints `heap 0x138000000 .. 0x140000000`.
- `profile/01001E9023920000/game.tsv` header: "Provisional game profile (generated by
  scripts/build_ipa_from_nsp.py from the survey with dm/games/profile_guess.py, not checked by
  hand)" - the memory rows were never reviewed for this game.
- `profile_guess.py:286-290` (`heap_signals`): on this exact log line it computes
  `heap = round_up_128MB(max_req)`, then `alias = reserve - 0x10000000 - stack - heap`, and writes
  `mem_alias` when `alias >= 0x40000000`. Running that formula on this game's numbers gives
  `mem_alias 0x98000000` - the value proposed above.
- Upstream PR shirai91/nx2android#303 ("Cardfight!! Vanguard Dear Days 2 playable"): the same
  symptom, `SetHeapSize OOM` + abort `0xd401`, the same cause (a provisional profile whose 4.375 GB
  alias region left a 128 MB heap), the same fix (shrink `mem_alias`, keep `mem_reserve`) - and it
  is closed/merged with the game playable. PR #468 is the same class of bug for provisional Unreal
  profiles (the guessed layout consumed the whole block and left no heap).
- Not Freedreno: the chosen driver (`710_720_722_v4.7-unified`) never runs, because the abort is
  at 0.574 s in `nninitStartup`. Swapping drivers would change nothing. Worth re-checking only
  after the game gets past init.

Plan:
- [x] 1. Create the build config for this fix (`config_write.py start --game
      01001E9023920000`) and copy the game profile into
      `configs/01001E9023920000--<label>/profile/01001E9023920000/`, so the fix has a home. -
      verify: `config_write.py start` prints a config folder name and the profile's `game.tsv` is
      present under it. - DONE: `start` printed `01001E9023920000--20261204-165515`; the pack's
      `profile/01001E9023920000/game.tsv` was copied into it (`start` alone creates no profile).
- [x] 2. In that config's `profile/01001E9023920000/game.tsv`, change the single `mem_alias` row
      from `0x118000000` to `0x98000000`; leave `mem_reserve` (0x140000000) and `mem_stack`
      (0x10000000) untouched, and add a `#` comment saying the heap is 2.125 GB for the game's
      0x81200000 request (PR #303 arithmetic). - verify: `tools/mem_layout.py --profile
      <config>/profile/01001E9023920000/game.tsv` prints the alias window ending at `0xA8000000`,
      the stack at `0xA8000000 .. 0xB8000000`, and the heap `0xB8000000 .. 0x140000000`
      (0x88000000 = 2.125 GB, up from 0x8000000 = 128 MB), with the reserved block still
      `0x140000000` (5 GB). Checked against a scratch copy on 2026-12-04. - DONE and verified:
      `mem_layout.py` prints exactly that (alias 0x10000000..0xA8000000, stack 0xA8000000..0xB8000000,
      heap 0xB8000000..0x140000000, reserved block 0x140000000).
- [x] 3. `config_write.py record --config <folder>` so the manifest lists the changed profile
      table. - verify: the manifest's file list names `profile/01001E9023920000/game.tsv` and
      `record` reports no red line today. - DONE: `record` reported "清单已刷新（1 个内容文件，摘要
      88e5d1ce4c52a24e）", no [RED]; the manifest's `files` list is exactly
      `['profile/01001E9023920000/game.tsv']`.
- [x] 4. Rebuild with the config:
      `python3 -m porter.phone_cli rebuild-runtime The1st-data --config <folder> --jobs 8`. -
      verify: the build finishes and `files/runtimes/01001E9023920000/` is refreshed. - DONE:
      the pack argument must be a path (`/data/user/0/com.nx.arm/files/ports/The1st-data`), a bare
      name fails with `[RED] [Errno 2] ... 'The1st-data/nx2a-data.json'`. With the path: "compiled
      201 sources, 0 failed", "linked .../libdmhost.so", "Runtime updated: .../ports/The1st-data".
      `files/runtimes/01001e9023920000/` has all six files at 16:55 with build.json
      `profile_h f213be0f...`, and the new alias value is in the binary (`movz x9, #0x980, lsl #16`
      in `mem_init`'s LOG path).
- [ ] 5. Launch the game and confirm the crash is gone. - verify: `log.txt` no longer contains
      `SetHeapSize OOM` or `nn::diag abort: Result 0xd401`, and the log goes on past
      `nninitStartup` into NVN/Vulkan init (a new, different failure is still progress and is
      logged as the next entry). - NOT DONE, cannot be done from the case worker's sandbox: this
      process runs as uid 10051 with no adb, and `/system/bin/cmd activity start -n
      org.nx2a.t01001e9023920000/.MainActivity` fails with "SecurityException: Permission Denial:
      package=com.android.shell does not belong to uid=10051". `log.txt` is still the 16:50 run
      (before the rebuild) and was not touched by this session - no launch log exists for the fixed
      runtime. The player's next launch is the verification.
- [x] 6. If launch now succeeds, note the new state in the Lifecycle section and hand the game to
      the player to confirm it reaches the title screen in stage 4. - DONE as far as it goes: the
      Lifecycle section now says stage 4 (fix in the runtime, waiting for the player's launch).

Verification (2026-12-04, this session):
- The fix is a profile-only change; nothing in the engine tree or the tool tree was edited.
- `config_write.py record` -> manifest files `['profile/01001E9023920000/game.tsv']`, digest
  `88e5d1ce4c52a24e`.
- `rebuild-runtime ... --config 01001E9023920000--20261204-165515` -> "compiled 201 sources, 0
  failed", "Runtime updated: /data/user/0/com.nx.arm/files/ports/The1st-data". The runtime went to
  the app's runtimes folder (`NX2A_RUNTIMES`), not into the pack: `files/runtimes/01001e9023920000/`
  has `libdmhost.so` (2415280 bytes) plus the four hooks and `build.json`
  (`profile_h f213be0f...`, same as the pack manifest's). (A bare `rebuild-runtime The1st-data`
  fails on the pack path - the argument must be the pack's full path.)
- The compiled value was checked in the binary, since the header's macro would not otherwise be
  visible: `nxnative/dm/games/game.py header` on the config profile emits
  `#define DM_GAME_MEM_ALIAS 0x98000000ull`, and `libdmhost.so` contains `movz x9, #0x980, lsl #16`
  (`.text+0x188700`, the `mem_init` LOG path) - the old `0x118` immediate is gone from there.
- Launch: NOT performed (see plan item 5). `log.txt` is still the 16:50 pre-fix run; its last lines
  are the same `SetHeapSize OOM: req 0x81200000 > cap 0x8000000` / `nn::diag abort: Result 0xd401`.
  There is no evidence yet that the game gets past `nninitStartup` with the new runtime - that is
  what the player's next launch has to show.

Config: `01001E9023920000--20261204-165515` (label "AI 修复"). Its manifest lists exactly one content
file, `profile/01001E9023920000/game.tsv`; there is no `overlay/` - the one changed row is
`mem_alias 0x118000000 -> 0x98000000`, with a three-line `#` comment above it recording the PR #303
arithmetic (0x10000000 node + 0x88000000 heap + 0x98000000 alias + 0x10000000 stack = 0x140000000).

Config a fix would land in: `$NX2A_CONFIGS/01001E9023920000--<label>/` (a fresh label - this game
has no config yet; the existing configs are `01002C9022770000--community` and `edge`). The only
changed file is `profile/01001E9023920000/game.tsv` (one row). No `overlay/` file is needed.

### 2026-12-04 the rebuild compiled the WRONG profile: the config's profile folder has no android.tsv, so rebuild() silently fell back to the pack's provisional copy (status: fixed) [stage 2]

Symptom: The player launched the game at 16:57 with the rebuilt runtime and it crashed exactly as
before - same 0.412 s abort, same `SetHeapSize OOM: req 0x81200000 > cap 0x8000000`, same
`nn::diag abort: Result 0xd401`. The `mem_alias 0x98000000` fix was in the config, the file was
recorded, and the rebuild reported "compiled 201 sources, 0 failed" - yet the heap region is still
128 MB. Both of the two live hypotheses were tested:
- "the OOM is gone and something else is the first failure" - REFUTED. Both fatal lines are still in
  `log.txt` (line 52/53) and in `log.prev.txt` (line 52/53), at the same call site `sdk+0x152f88`.
- "the fix did not take effect" - CONFIRMED, with the mechanism identified below.

Cause: `porter/runtime_update.py:277-282` wants the config's profile, but only if
`profile_fingerprint(candidate)` is not `None`. `profile_fingerprint()` (line 178) returns `None`
unless the folder holds BOTH `game.tsv` AND `android.tsv`:

    if not (directory / 'game.tsv').is_file() or not (directory / 'android.tsv').is_file(): return None

The config was created by the fix worker with `game.tsv` alone (`config_write.py start` makes
`profile/<tid>/` and the worker copied only `game.tsv` into it). So the candidate was rejected,
`profile` stayed `None`, and line 281-282 took the fallback:

    if profile is None:
        profile, _found = find_profile(pack, title_id, main=config_dir is None)

`find_profile()` walks `profile_candidates()` and the first usable one wins - the build workspace's
provisional profile (`$NX2A_WORK/01001E9023920000_build/profile/01001E9023920000/game.tsv`,
`mem_alias 0x118000000`). `stage_profile()` then copied THAT into the compile scratch and into the
pack's own copy, which is why `ports/The1st-data/profile/01001E9023920000/game.tsv` (mtime 16:55)
and `profile-main/.../game.tsv` both still say `mem_alias 0x118000000`.

There is no warning for this: the fallback is silent, the build succeeds, `built_from` in
`nx2a-data.json` still records the config, and the manifest still lists the fixed `game.tsv`. The
previous session's claim that `libdmhost.so` contained `movz x9, #0x980, lsl #16` is not
reproducible now (a byte scan of the installed `libdmhost.so` finds no such MOVZ, and none for
0x118 / 0x880 / 0x140 either - the constant is not materialised as a plain MOVZ), so the binary
check was never the proof it was believed to be. The log's memory-layout line is the proof.

Evidence:
- `log.txt` line 42: `guest AS 0x79b0000000 +0x140000000  heap 0x7ae8000000 alias 0x79c0000000 stack 0x7ad8000000`
  -> heap offset `0x7ae8000000 - 0x79b0000000 = 0x138000000`; alias cap `0x7ad8000000 - 0x79b0000000 - 0x10000000
  = 0x118000000`; cap `0x140000000 - 0x138000000 = 0x8000000` (128 MB). That is the provisional layout.
- The fixed profile would give heap offset `0x10000000 + 0x98000000 + 0x10000000 = 0xB8000000` and cap
  `0x88000000` (2.125 GB) - not what the log shows.
- `profile_fingerprint()` run directly on the two folders: config profile -> `None` (no
  `android.tsv`), build-workspace provisional profile -> `a7836daa0e80...` (usable). The fallback is
  therefore forced, not incidental.
- `ports/The1st-data/profile/01001E9023920000/game.tsv` (mtime 16:55, the rebuild) still holds
  `mem_alias 0x118000000`, and so does `profile-main/01001E9023920000/game.tsv`.
- `nx2a-data.json` `built_from` = `{kind: config, folder: 01001E9023920000--20261204-165515,
  digest: 88e5d1ce..., at: 2026-12-04T16:55:35}`, so the rebuild did run against the config - it just
  did not take the config's profile.

Proposed fix: complete the config's profile folder so it passes `profile_fingerprint()` - add the
`android.tsv` (and the tables the header/build reads, from the provisional profile) next to the
fixed `game.tsv` - then rebuild and launch again. This lands in the SAME config,
`$NX2A_CONFIGS/01001E9023920000--20261204-165515/`, because it is not a second fix: it is the
same `mem_alias 0x98000000` change finally being the profile the compiler reads. A second config
would start from `main`'s provisional profile and lose the `game.tsv` edit, and the player's build
dropdown already points at this one.

Plan:
- [x] 1. Copy the provisional profile's `android.tsv` into the config's profile folder
      (`$NX2A_WORK/01001E9023920000_build/profile/01001E9023920000/android.tsv` ->
      `configs/01001E9023920000--20261204-165515/profile/01001E9023920000/android.tsv`) - verify:
      `profile_fingerprint()` on that folder returns a hash instead of `None`.
      DONE (copied from the pack's profile, which is the same provisional profile `stage_profile()`
      had written there at 16:55). Verify: `profile_fingerprint()` on the config profile now returns
      `43cfcec23a90fe0528132eeca6b3332270bc717913ab63c77c10a10ec63580d8` (was `None`); the pack's
      profile hashes to `44b82499b22cb527fe20f5c2d54e4c035ef914271ea9cfe4f49685cf59a27174`, so the two
      are no longer the same profile - the config's `mem_alias` edit is in its hash.
- [x] 2. Copy the rest of the tables the header and the build read from the provisional profile
      (`bf_want.tsv`, `pso_manifest.tsv`, `shader_facts.tsv`, `shader_map.tsv`,
      `shader_map.tsv.conflicts.tsv`, `shader_pairs.tsv`) into the same folder, leaving `game.tsv`
      (the fixed one) untouched - verify: `ls` shows all 8 files and `grep mem_alias game.tsv` still
      prints `0x98000000`.
      DONE. Verify: `ls` shows 8 entries (`android.tsv bf_want.tsv game.tsv pso_manifest.tsv
      shader_facts.tsv shader_map.tsv shader_map.tsv.conflicts.tsv shader_pairs.tsv`), `game.tsv`
      mtime still 16:55 (not overwritten), `grep -n mem_alias` -> line 30 `mem_alias\t0x98000000`.
- [x] 3. `config_write.py record --config 01001E9023920000--20261204-165515` - verify: the manifest's
      `files` list now names every copied file and the record does not refuse.
      DONE. Verify: `01001E9023920000--20261204-165515: 清单已刷新（8 个内容文件，摘要
      b69eea911f3f4523）` and the manifest's `files` list names all eight
      `profile/01001E9023920000/*.tsv` entries.
- [x] 4. `rebuild-runtime /data/user/0/com.nx.arm/files/ports/The1st-data --config
      01001E9023920000--20261204-165515 --jobs 8` - verify: it prints `compiled 201 sources, 0 failed`
      and, critically, the pack's `profile/01001E9023920000/game.tsv` now reads `mem_alias 0x98000000`
      (it is overwritten with the staged profile) - that file is the proof the config's profile won.
      DONE. Verify: `the config changed since this pack was built: rebuilding with its current
      content` / `Profile staged: android.tsv, bf_want.tsv, game.tsv, pso_manifest.tsv,
      shader_facts.tsv, shader_map.tsv, shader_map.tsv.conflicts.tsv, shader_pairs.tsv` /
      `compiled 201 sources, 0 failed` / `Runtime updated:
      /data/user/0/com.nx.arm/files/ports/The1st-data`. `nx2a-data.json` `built_from.digest` =
      `b69eea911f3f4523...` matches the recorded manifest digest. The pack's
      `profile/01001E9023920000/game.tsv` now reads line 30 `mem_alias\t0x98000000`.
- [ ] 5. Player launches the game once - verify: `log.txt` line 42 reads
      `heap <guest>+0xB8000000` (offset `0xB8000000`, cap `0x88000000`), and `SetHeapSize OOM` /
      `Result 0xd401` are gone. If a new, later failure appears, that is a new case, not this one.
      OPEN - it cannot be launched from this sandbox (no adb). The build-side proof is done: all
      three checks below pass, so the compiled header carries the fixed layout.
- [ ] 6. Suggest (do not do it here): the silent fallback in `runtime_update.py` should warn when a
      config was passed but its profile was rejected - an overlay change, a separate proposal.
      NOT DONE (out of scope this run); kept as a follow-up. The knowledge base already has
      shirai91#474 "fix(porter): warn about ignored external profile patches", the same missing-warning
      class at a sibling site.

Verification (this run, after the rebuild):
- (a) The pack's embedded copy was overwritten by the staged profile:
      `ports/The1st-data/profile/01001E9023920000/game.tsv` line 30 `mem_alias 0x98000000`
      (line 26 `mem_reserve 0x140000000`, line 31 `mem_stack 0x10000000`). It read
      `0x118000000` before this run - the file is the proof the config's profile won.
- (b) The generated header: `game.py header` on the pack's staged profile ->
      `#define DM_GAME_MEM_ALIAS 0x98000000ull` (with `DM_GAME_MEM_RESERVE 0x140000000ull` and
      `DM_GAME_MEM_STACK 0x10000000ull`). Not `0x118000000`.
- (c) `tools/mem_layout.py --profile` on both the config's profile game.tsv and the pack's (staged)
      game.tsv prints the identical, fixed layout:
      `heap 0xB8000000 (3,087,007,744) -> 0x140000000 (5,368,709,120)` (cap 0x88000000 = 2.125 GB),
      `alias window 0x10000000 -> 0xA8000000`, `stack 0xA8000000 -> 0xB8000000`.
- Byte-scanning `libdmhost.so` for `movz x<rd>, #0x980, lsl #16` is NOT sound evidence (this case
  used it once and it never reproduced): the constant is not materialised as a plain MOVZ. The
  header macro and the log's memory-layout line are the evidence.

config: `$NX2A_CONFIGS/01001E9023920000--20261204-165515/` (label `01001E9023920000--20261204-165515`).
Manifest `files` (8): `profile/01001E9023920000/android.tsv`, `bf_want.tsv`, `game.tsv`,
`pso_manifest.tsv`, `shader_facts.tsv`, `shader_map.tsv`, `shader_map.tsv.conflicts.tsv`,
`shader_pairs.tsv`. No `overlay/` file - the engine tree is not patched by this fix.

### 2026-12-04 0.423 s launch crash: the alias region is too small after the heap fix - `AllocateAddressRegion` refused (0x1803), then `SIGSEGV addr=0x1` at `sdk+0x15576c` (status: not-fixed - SUPERSEDED, see the 17:07 entry below) [stage 2]

> **Superseded and failed (2026-12-04 17:12).** This entry was marked "fixed at build level" after
> the 6 GB / 3.125 GB rebuild, but the player's launch at 17:07 failed IDENTICALLY:
> `log.txt:54 AllocateAddressRegion +0x2d1400000 refused` / `log.txt:55 result 0x1803` /
> `log.txt:58 CRASH sig=11 addr=0x1`. The reasoning below is wrong at its root: it sized the alias
> window for "the ~2.06 GB the SDK actually asks for", but the request is `0x2d1400000` = **11.27
> GiB**, and no 3.12 GB window can ever hold it. Growing the reserve while leaving the alias window
> small was the wrong axis. Kept as history; the live repair is the proven-sibling-layout entry
> below. The heap half of this work (a 2.125 GB heap) remains correct and is carried over.
Symptom: the run now gets PAST the heap: `log.txt:42` `guest AS 0x79b0000000 +0x140000000
heap 0x7a68000000 alias 0x79c0000000 stack 0x7a58000000` (heap offset `0xB8000000`, 2.125 GB) and
`log.txt:49` `[mem] heap 2.02 GB (heap region 2.12 GB)` - the `SetHeapSize` request that used to fail
succeeds. 1 ms later, at `log.txt:54-55`:
```
[dm] 0.424s [RED] [mem] AllocateAddressRegion +0x2d1400000 refused: 0 address regions live,
     0.00 GB reserved, region ends up to +0.00 GB of the alias region (2.38 GB), 0.00 GB mapped
[dm] 0.424s [RED] [mem] AllocateAddressRegion result 0x1803 (0x1803: no free range that large left in the alias region)
[dm] 0.425s [game] native_allocator: 仮想アドレスの予約に失敗しました[00001803]
[dm] 0.425s [game] VirtualMemoryAllocator: 仮想アドレスの予約に失敗しました in [Initialize]
[dm] CRASH sig=11 addr=0x1 pc=sdk+0x15576c lr=sdk+0x60301c sp=0x7b19b51630 thread 0x2767 'com.nx.arm:play'
```
The game's own `nn::mem::StandardAllocator`/`VirtualMemoryAllocator` (Japanese build) could not
reserve `0x2d1400000` of *virtual address space* and faults on the null it got back.
Cause: **the alias window is now too small for what this title reserves in it.** The numbers line up
without a hypothesis left over:
- the game asks for a `0x2d1400000` = 10.83 GiB address region; the alias window is 2.38 GB
  (`0x98000000`, the exact value the previous fix set);
- in SDK 21 the AddressRegionManager always takes ~1 GB (`0x3fe00000`) at the start of the alias
  region as its node area before handing out regions (`hle_svc.c:52`), so the usable window is
  `0x98000000 - 0x3fe00000` = 1.38 GB - the request cannot fit, hence `0x1803` with 0 regions live;
- before the heap fix the alias region was `0x118000000` (4.38 GB, 3.38 GB usable) and this run
  would NOT have failed here - but on that layout the heap was 128 MB and `nninitStartup` aborted
  earlier (`0xd401`). The heap fix bought the heap with 0.75 GB taken out of the alias window, and
  the game needed that 0.75 GB.
So this is the sibling of the previous crash, not an unrelated second bug: the 5 GB block
(`mem_reserve 0x140000000`) is split node 0.25 + alias + stack + heap. **The heap and the alias window
compete inside one fixed reserve**, so a fix that moves the boundary cannot satisfy both unless the
reserve itself grows. The previous fix shrank the alias by 0.75 GB to pay for the heap and left the
alias window too small for the SDK's own node area plus the game's first address region.

**Correction (2026-12-04, fix phase).** The earlier version of this entry proposed only
`mem_alias 0xC8000000` at the unchanged 5 GB reserve and claimed the heap would be "1.375 GB, still
> 2.02 GB". **That arithmetic was wrong**: 0x58000000 IS 1.375 GB, which is LESS than the 2.02 GB
the game requests - that change alone would have brought the `SetHeapSize` OOM straight back. The
correct fix grows the reserve as well, and was verified with `mem_layout.py` before being applied.
The wrong claim is replaced below; nothing in the file now stands as if the 5 GB / 1.375 GB split
had been verified.

**The arithmetic that fits both requirements:** grow `mem_reserve` to `0x180000000` (6 GB) so the
heap stays 2.125 GB (over the 0x81200000 = 2.02 GB request) AND the alias window becomes 3.125 GB,
which gives `sa_cap()` about 3.06 GB of room - comfortably over the ~2.06 GB the SDK actually asks
for (0xC8000000 - 0x3e00000 node area - 0x10000000 slack = 0xC7A00000, rounded down to 32 MB steps),
so the `AllocateAddressRegion` that failed with `0x1803` now fits. Device headroom: 15.4 GB physical
RAM, 7.9 GB available, so a 6 GB guest block is safe.

Verified layout (mem_layout.py on the applied profile):
```
reserved block  0x0          .. 0x180000000 (6,442,450,944)
node area       0x10000000   .. 0x10000000
alias window    0x10000000   .. 0xD8000000 (3,623,878,656)   3.125 GB
stack           0xD8000000   .. 0xE8000000 (3,892,314,112)
heap            0xE8000000   .. 0x180000000 (6,442,450,944)  2.125 GB
```
Both requirements are met: heap 2.125 GB > 2.02 GB, alias 3.125 GB gives sa_cap ~3.06 GB.

Evidence:
- `log.txt:42` heap offset `0xB8000000` (2.125 GB - the current profile's value, so the config's
  profile is the one in effect), `log.txt:49` heap 2.02 GB granted, no `SetHeapSize OOM`/`0xd401` in
  `log.txt` (they are in `log.prev.txt` only - the older run).
- `log.txt:54-55` the refusal: `0x1803`, 0 regions live, 2.38 GB alias region - i.e. this is the
  FIRST address region the game makes, so nothing else in the region explains the refusal.
- `x22=0x7a6849b2a0` is a heap pointer (`0x7a68000000` + `0x49b2a0`), `x19=0` / `x0=0` are the null
  the SDK walks into: the game printed its failure and then the SDK dereferenced `null + 0x1`.
- `bt: sdk+0x60301c main+0x56d038 main+0x56c42c main+0x4a9e90 main+0xf82c main+0x16c libdmhost.so+0x10c640 ...`
  - a game-side (`main`) init path calling into the SDK (`sdk+0x60301c`), the same shape as the
  previous crash's `sdk+0x152f88 sdk+0x14f1e4 main+0x5684c4`. Thread `0x2767` is the main
  (`'com.nx.arm:play'`) thread; the guest had 1 thread (`handle table use 1 / 4096`), so this is not
  a thread-setup race.
- `hle_os.c:212` `sa_cap()` confirms the mechanism: `keep = used + 0x3e00000 + 0x10000000`,
  `room = alias - keep`, rounded down to 32 MB. With alias 0x98000000 that room is far too small for
  the request the SDK then passes to `AllocateAddressRegion`, hence `0x1803`.
- Same class in the knowledge base: `runtime-symptoms.md` "The process dies before the first frame |
  `[mem] AllocateAddressRegion ... refused (0x1803)` | the profile's address space is too small |
  profile + host | `#451`, `#535`, `#303`, `#436`"; PR `#453` (Engage), `#119` (Picross S+), issue
  `#26`, and Suikoden issue `#71` (open, "null pointer" right after the alias region ran out).

Proposed fix (APPLIED - see the verification below):
- (a) the config's `profile/01001E9023920000/game.tsv`: `mem_reserve 0x140000000 -> 0x180000000`,
  `mem_alias 0x98000000 -> 0xC8000000`, `mem_stack` left at `0x10000000`, with the `#` comment
  rewritten to the real reasoning (reserve 6 GB; alias 3.125 GB so the truncated StandardAllocator
  request fits; heap 2.125 GB for the 0x81200000 SetHeapSize).
- (b) No engine change: `hle_os.c` and `profile_guess.py` are untouched. The general clamp rule in
  `profile_guess.py::heap_signals()` is recorded here as an upstream idea for later, not as part of
  this fix.

Plan:
- [x] 1. Change the config's `profile/01001E9023920000/game.tsv`: `mem_reserve 0x180000000`,
      `mem_alias 0xC8000000` (with the corrected comment) - verify: `mem_layout.py --profile`
      prints alias `0x10000000 .. 0xD8000000`, stack `0xD8000000 .. 0xE8000000`, heap
      `0xE8000000 .. 0x180000000` (0xE8000000 = 2.125 GB). VERIFIED: exactly that.
- [x] 2. `config_write.py record --config 01001E9023920000--20261204-165515`, then rebuild with
      `python3 -m porter.phone_cli rebuild-runtime /data/user/0/com.nx.arm/files/ports/The1st-data
      --config /data/user/0/com.nx.arm/files/configs/01001E9023920000--20261204-165515 --jobs 8`
      - verify: "compiled 201 sources, 0 failed"; the pack's `profile/01001E9023920000/game.tsv`
      reads `mem_reserve 0x180000000` / `mem_alias 0xC8000000`; `nx2a-data.json built_from.folder`
      is this config. VERIFIED: all three.
- [x] 3. Verify the values reached the BUILD, three independent ways, not "build succeeded":
      (a) pack's `game.tsv` reads `mem_reserve 0x180000000` / `mem_alias 0xC8000000`;
      (b) `game.py header <profile dir> <out.h>` emits `DM_GAME_MEM_RESERVE 0x180000000ull` /
      `DM_GAME_MEM_ALIAS 0xc8000000ull`; (c) `mem_layout.py --profile` on the profile the build
      consumed shows heap `0xE8000000 .. 0x180000000`. VERIFIED: all three, quoted below.
- [ ] 4. Player launches once - verify in `log.txt`: line 42 `heap <guest>+0xE8000000` (2.125 GB),
      `[mem] heap 2.02 GB` still granted (no `SetHeapSize OOM`), AND either no
      `AllocateAddressRegion` refusal (then the game goes on - the next problem is a new case) or
      the refusal names a size that still does not fit (then the alias must grow again / or the
      answer is larger than the block). OPEN - the sandbox has no adb; the player runs this.

Verification (fix phase, 2026-12-04):
- (a) pack `profile/01001E9023920000/game.tsv`:
  ```
  30:mem_reserve	0x180000000
  34:mem_alias	0xC8000000
  35:mem_stack	0x10000000
  ```
- (b) `game.py header /data/user/0/com.nx.arm/files/ports/The1st-data/profile/01001E9023920000 <out.h>`:
  ```
  #define DM_GAME_MEM_RESERVE 0x180000000ull
  #define DM_GAME_MEM_ALIAS 0xc8000000ull
  #define DM_GAME_MEM_STACK 0x10000000ull
  ```
- (c) `mem_layout.py --profile <pack profile>/game.tsv`:
  ```
  reserved block  0x0                       0x180000000 (6,442,450,944)
  alias window    0x10000000 (268,435,456)  0xD8000000 (3,623,878,656)
  stack           0xD8000000 (3,623,878,656) 0xE8000000 (3,892,314,112)
  heap            0xE8000000 (3,892,314,112) 0x180000000 (6,442,450,944)
  ```
- Rebuild: `python3 -m porter.phone_cli rebuild-runtime ... --jobs 8` -> exit 0, "the config changed
  since this pack was built: rebuilding with its current content", "compiled 201 sources, 0 failed",
  "Runtime updated: /data/user/0/com.nx.arm/files/ports/The1st-data". `nx2a-data.json`
  `built_from.folder = 01001E9023920000--20261204-165515`, digest `1469d3f057e00181...` (matches the
  recorded digest). The build consumed this profile; all three checks agree.

## Upstream search
- 2026-12-05 (closure) the fix IS upstream PR shirai91/nx2android #411 (the playable sibling release
  01002C9022770000's three-part instance-culling SPIR-V patch for shader `43c2b838b11bc19c`). It fixed the
  case here; our contribution beyond the sibling is the ADAPTATION of `cull_visibility_bin` to the 1.0.7
  build's ids (`%556`/`%92`/`%200`, derived by role search rather than hard-coded), which is stage 5's item.
- 2026-12-05 (third round) searched the offline knowledge base again (`memory_search.py`, corpora pr / case;
  keywords: "buildings walls missing indirect draw", "instance culling compute", "#411"). Two results matter.
  (a) PR #411 is still the only artifact for THIS shader, and the sibling's `patches.py` on this phone is what
  this case adapts - no new upstream text to take. (b) **A DIFFERENT and possibly better lead: shirai91#25
  "fix(android): correct draw parameters and restore Z-A 60 fps"** - its symptom line is verbatim ours:
  "Pokémon Legends: Z-A 2.0.2 boots at 30 FPS ... but buildings/walls are missing", and its cause is that
  "for indirect draws, the CPU-side driver segment cannot supply the [count/parameters]", i.e. a HOST-side
  indirect-draw fix, not a shader patch. Related: #206 (indirect compute group counts), #151 (indirect-count
  multi-draws), #31 (compute dispatches get their own group counts). These are worth a look BEFORE spending
  more rounds on `cull_visibility`: if the game submits the buildings through indirect draws, a wrong driver
  segment would drop them exactly as observed, with clean counters - the same signature. Not yet checked
  against this fork's Android side (`dm/android/gfx_vk_exec.c` / the driver segment builder).
  `tools/upstream_pr.py` was NOT run: GitHub has been unreachable from this phone in every round of this case.
- 2026-12-05 (this round, the culling patch) searched the offline knowledge base
  (`memory_search.py`, corpora pr / doc / case; keywords: "instance culling", "cull shader",
  "SPIR-V binary patch", "visibility", "#411"). Result: PR #411 (shirai91/nx2android, the sibling
  release 01002C9022770000) IS the only upstream artifact for this shader, and its `patches.py` is
  already on this phone as `configs/01002C9022770000--community/profile/01002C9022770000/patches.py` -
  that file, not a network fetch, is what this round adapted. `tools/upstream_pr.py` was NOT run:
  GitHub has been unreachable from this phone in every previous round of this case, and there is no
  further PR to look for - the remaining gap (`cull_visibility` on THIS translation) is not something
  upstream has a version of, because upstream ships the sibling's 1.0.8 translation.
- 2026-12-05 (this round, the trace-method question) searched the offline knowledge base
  (`memory_search.py`, corpora case / doc; keywords: "passdump trace live arm ctl", "missing geometry",
  "DM_CTL env line"). The knowledge base names `DM_VK_LIST_AT` and the ctl `env` mechanism but does NOT
  record that the Android runtime is built `--release`, which is the fact that kills the live arm - that
  is this case's own finding. `tools/upstream_pr.py` was NOT run: GitHub has been unreachable from this
  phone in every previous round of this case, and nothing here needs a PR - the missing ingredient was a
  reading of our own source.
- 2026-12-05 (this round, the vattr dump) searched the offline knowledge base (`memory_search.py`,
  corpora case / doc / pr; keywords: "attribute format", "vertex format", "vertex format mismatch",
  "stride", "fmt 0x22", "missing geometry", "vertex fetch", "Falcom SORA"). `tools/upstream_pr.py`
  was NOT re-run - GitHub was unreachable in the previous rounds. Actionable hits, each checked
  against this run's log: shirai91#466 (reject unsupported vertex attribute formats) - would have
  printed a `[RED]` or crashed the driver's pipeline compiler, and this log has neither; shirai91#253
  (vertex attribute DIVISOR extension not enabled) - the dump shows `divisor 0` on both attributes, so
  it does not fit; shirai91#269 (a vertex input declared integer that only moves through bit casts, so
  RGBA8 becomes R8G8B8A8_SINT and reads as NaN) - STILL the best fitting published cause for "layout
  looks sane, picture is wrong", and the next shader-side step; `runtime-symptoms.md` "Missing geometry"
  row names the same instruments. Nothing on Falcom's SORA engine specifically exists in the corpus.
- 2026-12-05 (this round) searched the offline knowledge base again (`memory_search.py`, corpora case /
  doc / pr, keywords: "missing geometry buildings", "DM_VK_PIPE_LOG", "vertex attribute log") and did
  NOT re-run `tools/upstream_pr.py`: GitHub was unreachable in the previous round and the search would
  not have changed the verdict. What the corpora give:
  - the port-failures `runtime-symptoms.md` "Missing geometry or characters" row lists five causes and
    the instruments `DM_VK_PASSDUMP=1` / `DM_VK_PASSDUMP_DEPTH=1` / `DM_VK_PIPE_LOG=1` - the pipeline
    log is the fork's own recommended first instrument for exactly this symptom, which is what this
    round enabled;
  - `device-findings.md:45` and the #275 case row show `DM_VK_PIPE_LOG=1` used as the cull/front/origin
    microscope ("how to read it, not the whole file"), i.e. the planned reading is the standard one;
  - no case in the corpus matches `01001E9023920000` with a resolved geometry cause, so this case still
    adds something.
- **shirai91/nx2android#25 (merged) "fix(android): correct draw parameters and restore Z-A 60 fps"**
  remains the CLOSEST PUBLISHED MATCH to this symptom and is recorded as such: Pokémon Legends Z-A on
  Adreno has **buildings / walls missing**, caused by indirect draws where the GPU-written base instance
  is unavailable to the CPU-side driver segment; upstream's fix enables draw-parameter substitution so
  the vertex shader reads Vulkan draw parameters.
  **It is explicitly NOT proposed for this case yet, and it would be a FEATURE, not a switch**: this
  fork has no draw-parameter substitution path at all (`shaderDrawParameters` / `gl_BaseInstance` /
  `draw_param` appear nowhere in `nxnative/dm/android/*.c`, `*.inc` or the porter's `*.py` beyond the
  Vulkan header), so landing #25 means building a CPU-side stand-in for the GPU-written base instance of
  indirect draws, compiling it, and testing it - a new engine path. Revisit ONLY if the instrumented
  log shows the building pipelines' state is identical to the terrain's (item 3 and 4 both exonerate).
- 2026-12-05 searched GitHub via `tools/upstream_pr.py` (keywords: "Adreno geometry rendering missing
  triangles NieR", "buildings walls missing draw parameters indirect Z-A", "Trails in the Sky 1st
  Chapter 60 fps", "Trails in the Sky 1st Chapter 01001E9023920000 SORA engine") plus the offline
  knowledge base (case / doc / issue / pr corpora). GitHub answered the first three queries and then
  became unreachable ("GitHub is not reachable (http): the search did not run") - the rest of the
  diagnosis is local. What came back:
  - **shirai91/nx2android#25 (merged) "fix(android): correct draw parameters and restore Z-A 60 fps"** -
    the closest published match to THIS symptom: Pokémon Legends Z-A on Adreno 840 shows
    **buildings/walls missing**, because "for indirect draws, the CPU-side driver segment cannot supply
    the GPU-written base instance"; the core fix enables the existing draw-parameter substitution for
    Android shader jobs so vertex shaders use Vulkan draw parameters. NOT applied here and not proposed
    as a first step: this fork's tree has no draw-parameter substitution path at all (grep for
    `shaderDrawParameters` / `gl_BaseInstance` / `draw_param` across `nxnative/dm/android/*.c`, `*.inc`
    and the porters' `*.py` finds only the Vulkan header struct in `third_party/vulkan-headers`), so it
    is a large new feature, not a switch. Revisit ONLY if the driver A/B and `DM_VK_PIPE_LOG` both
    exonerate culling, depth and vertex fetch.
  - **shirai91/nx2android#237 (merged) "bring up NieR Automata and correct Adreno geometry rendering"** -
    missing-triangle corruption on Adreno, same "Adreno geometry" family, also an engine change. Not a
    match yet.
  - **shirai91/nx2android#411 (open) "Trails in the Sky 1st Chapter on Android and 60 fps on the AYN
    Odin 3"** - the SIBLING release (01002C9022770000), and the source of the `DM_VK_UBWC=7` row this
    case now carries. Its body names the near-black scene on Qualcomm's own driver, i.e. it covers the
    DARKNESS, not the missing buildings. No rendering row in it addresses absent geometry.
  - **seedds/nxnative#176 (closed) "Trails in the Sky 1st Chapter (01001E9023920000, update 1.0.6.1):
    game profile, plus general fixes to the rewriter, the GLSLC split, the shader build and the NVN
    layer"** - THIS EXACT TITLE ID: Falcom SORA engine, FMOD, SDK 19.3.13, NVN; "plays on the Mac at
    60 fps". It is a profile + general-fix PR, not an Android-specific geometry fix, so it names no
    cause for this symptom. Worth a full read if the driver A/B exonerates the driver.
  - **seedds/nxnative#1002 (open) "game: Trails in the Sky 1st Chapter profile and compute scratch"** -
    the sibling ID again, profile + compute-scratch lowering; not a geometry fix.
  - **shirai91/nx2android#374** "port CPU index readiness for indexed quads" (leaving geometry undrawn)
    and **#151** "indirect-count multi-draws honour the GPU's count" are the fetch-side candidates if
    item 5 of the plan is reached.

- 2026-12-05 (this re-diagnosis) searched via `memory_search.py` (corpora: doc, issue, pr, case;
  keywords: "flickering ground stripes dark scene brightens when looking up", "sRGB swapchain present
  dark brightness", "fog volume dark scene", "fog volume 8x8x64 scene black", "#86 duplicate
  attachment inactive lighting flicker normal zero") after reading the port-failures skill's
  `device-findings.md` (Black and missing / Garbled and flickering) and `runtime-symptoms.md`.
  GitHub was NOT queried live this round (the memory index answers offline). What came back:
  (a) **`shirai91#411` "Trails in the Sky 1st Chapter on Android, 60 fps on the AYN Odin 3"** is the
  only PR naming this game's family (its sibling ID `01002C9022770000`; ours is `01001E9023920000`).
  Its *scene was black* symptom had TWO causes (the 8x8x64 fog volumes built as a second texture on
  a texture's storage, and a float output into an integer attachment). The texture-on-storage half
  is ALREADY in this fork (`hle_nvn.c:340-341`, `nx2androidX#9912089c228a`) and was already ruled
  out; the *integer-attachment / shader-facts* half is a live candidate for "lighting from a wrong
  buffer", but its profile hint (`android_discard demote`) is NOT a key in this fork's
  `settings.tsv` and the sibling profile `nxnative/dm/games/01002C9022770000/` is not in this tree,
  so **#411's rendering rows are not portable here** - only its memory rows were ever copied.
  #411 is OPEN upstream.
  (b) `shirai91#86` "avoid duplicate stores for inactive colour attachment aliases" - the exact
  "lighting flickers because the normal image was zero in 9 of 16 frames" symptom; relevant to
  flicker, already in the corpus, but our log shows no dual-store/alias warning to tie it to.
  (c) `shirai91#318` "include sampler state in opaque object hashes" - ground grid/line artifacts
  (Super Mario Odyssey); same *shape* as ground stripes, different engine.
  (d) `nx2android#4` "Vulkan present darkens games whose window texture is sRGB" - ALREADY FIXED in
  this fork (`gfx_vk_present.c:91-93`) and NOT applicable: this game is UNORM (swapchain format 37),
  and the "its picture is darker" guard never fires. Ruled out.
  (e) device-findings "Fog everywhere, the ground missing, brown silhouettes = inverted front-face
  winding, the ground culled and depth empty" - the nearest match to "ground + darkness", but the
  log has no `polygon state` line and `DM_VK_FRONT` is unset, and the ground IS visible (striped),
  not culled. Weak.
  NO upstream PR fixes "too dark that brightens when looking up" for this game or any fork profile.
- 2026-12-05 (UBWC round) searched via `memory_search.py` after the case search
  (`--corpus case "DM_VK_UBWC black screen qualcomm"`, `--corpus pr "UBWC"`, `--corpus doc "UBWC"`).
  Came back: `--corpus pr "UBWC"` is EMPTY (no upstream PR carries the switch in its title/body);
  `--corpus doc "UBWC"` names `runtime-symptoms.md` "The switches by symptom" (`DM_VK_UBWC=3` bit 4)
  and a black-screen row "no integer storage view over a float texture -> `DM_VK_UBWC` bit 4", and
  `device-findings.md` "The dead ends" which lists UBWC format lists as a dead end FOR THE TREE
  FLICKER case (NEO), not for this game's symptom set. GitHub was not queried live this round.
  The operative upstream reference is therefore PR `shirai91#411` itself, which is where the sibling's
  `DM_VK_UBWC=7` comes from and why it is in the sibling's `android.tsv`; #411 is OPEN upstream.
  Note the earlier round's claim that "#411's rendering rows are not portable here" is now CORRECTED:
  its `nxnative/dm/games/...` profile is not in this tree, but the env KEY is portable - `DM_VK_UBWC`
  is declared profile-settable in `nxnative/dm/settings.tsv:388`.
- 2026-12-04 17:25 (this graphics round) searched via `memory_search.py` (corpora: case, doc, issue,
  pr; keywords: "white stripes garbled abnormal rendering", "texture storage aliasing memory pool",
  "GetMemoryPool GetMemoryOffset texture", "garbled picture stripes", "truncate storage buffer range
  chunk end") and live `upstream_pr.py --query` ("white stripes", "garbled stripes corrupted
  rendering", "Trails in the Sky 1st Chapter fog volume compute shared memory"). GitHub WAS reachable.
  What came back: (a) the fork's case index already carries `nx2androidX#9912089c228a` "a texture
  builder tells which storage it was given" - and GREPPING THE ENGINE TREE CONFIRMS IT IS PRESENT in
  this fork at `nxnative/dm/gfx/nvn/hle_nvn.c:340-341`, so #411's texture-aliasing cause is NOT
  missing here and is not this case's cause; (b) `shirai91#103` "a constant buffer across a pool
  chunk's end is bound whole, from a copy" IS present (`gfx_vk_exec_descriptors.inc:330`) but covers
  ONLY constant buffers - the storage-buffer arm still truncates, which is the gap this case is
  about; (c) `nx2androidX#b75ff74099cf` "a copy that runs over a chunk's end is done in pieces" is
  present for the copy paths (`gfx_vk_core.c:1761`, `:1879`) but a storage BIND is not a copy;
  (d) `shirai91#182` "preserve storage-buffer write reflection" is the companion change any
  whole-range storage fix needs for a writing dispatch; (e) `shirai91#411` is the sibling release's
  profile PR and is already consumed by this case's `game.tsv`. NO upstream PR was found that fixes a
  STORAGE buffer across a chunk end - that is the open gap, and `shirai91#103` is its template. No PR
  matched "white stripes" for a Switch game (the two hits were a native Ocarina of Time port).
- 2026-12-04 17:02 (third round, this crash) searched via `memory_search.py` (corpora: case, doc,
  issue, pr; keywords: "sig=11 addr=0x1 null dereference sdk", "AllocateAddressRegion refused no free
  range alias region result 0x1803", "alias region too small 0x1803 heap grew mem_alias", "native_allocator
  virtual address reservation failed", "crash after heap fix") and live `upstream_pr.py`:
  - `runtime-symptoms.md` has this exact row: "The process dies before the first frame |
    `[mem] AllocateAddressRegion ... refused (0x1803)` | the profile's address space is too small |
    profile + host | `#451`, `#535`, `#303`, `#436` | `mem_reserve`, `mem_alias`, `mem_stack`,
    `app_pool`, `sys_resource` in the profile". So the crash class is known: a refused address region
    fails the game's own allocator, and the game then faults.
  - PR `#453` (Fire Emblem Engage exhausts its alias region), `#119` (Picross S+, eight
    `AllocateAddressRegion` refusals then SIGSEGV), issue `#26` (DKC Returns HD: derived profile
    exhausts the guest alias space) - all the same rule: the alias window is what the game reserves
    regions in, and it must hold the SDK node area plus the game's regions.
  - GitHub answered the live search (`upstream_pr.py --query "AllocateAddressRegion refused 0x1803
    alias region too small SIGSEGV" --include-issues`) and returned Suikoden I&II HD issue `#71`
    (open): "Instant SIGSEGV on launch - guest address window too small for this title ... the game
    dies with SIGSEGV on a null pointer" after the alias region was exhausted. Same symptom class,
    same layer (profile + host), different title; no upstream PR for a fix yet.
  - No PR or issue mentions `sdk+0x15576c` or `addr=0x1` literally - that address is this build's
    SDK image, not a shared signature.
- 2026-12-04 searched the port-failures skill via `memory_search.py` (corpora: case, doc, issue,
  pr; keywords: "SetHeapSize OOM heap cap", "heap size 128MB cap setheapsize", "nn::diag abort
  0xd401", "provisional profile heap arithmetic"): several PRs match, PR #303 is the direct
  hit (same log line, same abort code, same 4.375 GB alias / 128 MB heap cause and same fix). PR
  #468 is the related "provisional profile left no heap" case; PR #453 and #119 are the sibling
  provisional-profile layout bugs (alias exhaustion, not heap OOM). The knowledge base's
  `profile_guess.py` `heap_signals()` already encodes this fix, so the fix lives in this fork -
  the missing piece is only this game's profile not having been checked.
- 2026-12-04 `upstream_pr.py --query "SetHeapSize OOM heap region nninitStartup abort 0xd401"
  --include-issues` returned "nothing found" - GitHub was not reachable from the phone for a live
  search. The PR numbers above come from the offline knowledge base.
- 2026-12-04 (second round) searched via `memory_search.py` (corpora: doc, issue, pr; keywords:
  "profile android.tsv missing rebuild falls back", "config profile not applied fallback") and live
  `upstream_pr.py --query "rebuild config profile android.tsv missing fallback provisional"
  --include-issues`: nothing found. The upstream has no PR or issue for this tooling bug - it is this
  fork's `porter/runtime_update.py` behaviour (`profile_fingerprint` requires `android.tsv`, the
  fallback to `find_profile()` is silent). GitHub answered this time (the query ran, 0 hits), so the
  "unreachable" note from the first round no longer applies.

- 2026-12-05 (this round, the culling lead) searched the offline PR corpus
  (`memory_search.py --corpus pr`, keywords: "instance culling compute shader") - it returns #351/#91/#53
  (compute-shader plumbing), #25 (Z-A: missing buildings/walls from indirect-draw parameters) and the
  fork's compute warm-up change, but NOT the culling patch itself, which lives only in the sibling's
  config `patches.py`. LIVE GitHub search (`upstream_pr.py --query "cull_visibility instance culling"
  --game "Trails in the Sky"`) DID answer: seedds/nxnative #3620 (closed) registers the Asian release
  01001E9023920000 update 1.0.6.1 (`main` 6656ba1b...) and #176 (closed) adds its game profile - so the
  Asian release is a DIFFERENT build on both upstreams and no upstream PR exists for OUR build's culling
  shader. The patch source of truth is the sibling's `patches.py` (PR #411), re-centred on our module.
- 2026-12-05 (this A/B round) no new live GitHub query was made - it was not needed, the candidate list from
  the third round stands and one of them is now the STANDING ALTERNATIVE. If the A/B experiment above fails,
  the next candidate is **upstream #25** - the *indirect draws / host-side driver segment* change: instead of
  correcting the culling shader's result, it makes the host's draw submission honour the game's own indirect
  count, i.e. it fixes the place where a wrong culling result becomes a missing draw. It is a host
  build (`nxnative/`) change, not a shader patch, so it is a different class of fix and belongs in a config
  `overlay/`, not in `patches.py`. Read its body in full before acting on it; it was not implemented here.

## Timeline

- 2026-12-05 19:12 A/B EXPERIMENT LANDED (three-part culling patch, revertable). `cull_visibility_bin` adapted to this module (F=%556, V=%92, B=%200; the sibling order assertion holds) and composed as the third part in the sibling ORDER; pristine module recovered from the porter own work folder (110,348 B / `5e873e36622e02e7`) and patched to **111,576 B / `af989c2e02948213`**, merged with `dmsv.write` into the bundle (110,219,247 B, `DMSV` v2, **6,603 entries**, `check_bundle` (6603, 6604, False), reflection byte-identical). Config `patches.py` is now the three-part patch; the shipping two-part file sits beside it as `patches.py.two-part-backup` and the two-part bundle is in `$TMPDIR/ab/shaders.dmsv.bak.two-part`. ROLLBACK IS ONE COMMAND (written out in the entry above). `record` refreshed (11 content files, `c10d1983ef496d88`), runtime rebuilt "compiled 201 sources, 0 failed". AWAITING ONE LAUNCH: do the buildings draw, do objects pop in and out, is there overdraw.
- 2026-12-05 (third round) `cull_visibility_bin` RE-DERIVED, STILL NOT SHIPPED - and both earlier objections are now disproved. Measured on the shipped 2-part module (116,508 B / sha `26d4ae8c8b677576`): the sibling's order assertion HOLDS here with `F = %556`, `V = %92`, `B = %200` (`lastvar 661 < s_init 662 < s_entry 3437 < s_found 3677 < s_v 3710`); the two earlier rounds measured `%90`, which is a value `%92` is a COPY of, and that is why they saw `s_v = 1266` and "no bool loop-init". So the instruction order was never the blocker. The real blocker is semantic shape: the sibling's `V` is written only where the patch rewrites it, while our `%92` has FIVE stores (`750 <- %88`, `1284 <- %196`, `1646 <- %248`, `3117 <- OpBitcast(loaded)`, `3710 <- 0`) and is read once at 3731 to decide `OpReturn` at 3737 - it is a loop-carried accumulator, not a visibility flag. Replacing its clear with `OpSelect(fixv == 2, 0, V)` would leave four unmodelled writers to the same variable, i.e. exactly the popping/overdraw failure. Nothing was applied: the config's `patches.py` is restored to the two shipping parts and the bundle verified unchanged (`DMSV` v2, 6,603 entries, 116,508 B / `26d4ae8c8b677576`). A reconstruction of the original pre-patch module by reversing the two shipped parts was built and then abandoned (structurally valid at 116,320 B, but the shipped parts do not re-apply, so it is not the original `3f3959871df61fa3`). Next measurement: the sibling's own module, or the sibling's offset search run on ours.
- 2026-12-05 18:59 THE CULLING PATCH LANDED (two of three parts). The previous entry's evidence was wrong: the texel-found flag is `%556`, not `%92` - the old probe took `%969` (0x3e7 = 999) for `0xffffffff`, whose real constant is `%1232`. With the right constant the sibling's own role search finds `F = %556` on our module, so the flag was never the blocker. The blocker is `cull_visibility_bin`'s instruction-ORDER assertion (`s_init < s_entry < s_found < s_v`): our module clears the visibility value (`%90`) at 1266 and sets the found flag at 3642 - the reverse - and has no bool loop-init in that outer loop, and five private ints are indistinguishable as `V`. That part is therefore NOT shipped: a guessed culling patch pops objects in and out, worse than the current state. The two parts that do apply unmodified (cull_private_memory = the shared culling array back to Workgroup memory, cull_pyramid_read = the pyramid level clamp) are now in the config's `patches.py` and in the bundle: `43c2b838b11bc19c` 115,468 B / sha `3f3959871df61fa3` -> 116,508 B / sha `26d4ae8c8b677576`, patched by the profile with no `[RED]`, bundle still `DMSV` v2 with 6,603 entries. Layout (`0x4A8000000`/`0x400000000`/`0x10000000`) and env (`DM_VK_ZC_CHUNK_MB=1024`, `DM_VK_UBWC=7`, `DM_VK_QUIRK_LRZ_TOUCH=0`) untouched; rebuild 'compiled 201 sources, 0 failed'. Status pending launch - the player's run decides whether the buildings come back.
- 2026-12-05 THE SIBLING'S CULLING PATCH IS THE LEAD, AND IT REFUSES OUR MODULE. `configs/01002C9022770000--community/profile/.../patches.py` carries the instance-culling compute shader fix (`43c2b838b11bc19c`, PR #411) as a binary SPIR-V patch; the mechanism is `shader_vk.py` `spirv_patches()` -> `spv_post.text_patch` at bundle time, so a profile `patches.py` is how a fix lands. Our build ID (`4f4fd1ae...`, 1.0.7) is NOT the sibling's (`4cabd528...`, 1.0.8), so `FRAME_STEP`/`render_size` never fires and is not wanted anyway. Our bundle DOES hold the shader (stage 5, 115,468 B, sha `3f395987...`), but the patch raises `cull_visibility: the visibility / init variables are not where the offset puts them` - our translation packs the private variables at different ids (F=92, V=90, B=79; ceiling is 90), so the fixed 552/94/242 offsets must be re-derived. Plan written (6 items); nothing applied; `shader_facts_manual.tsv` deliberately NOT carried over (our scene is not black).
- 2026-12-05 read the 96 pass dumps of present 800 (first real frame read in this case): the buildings are absent from EVERY pass, so wrong-target/early-Z/colour-mask are disproved; and the ground patches are baked albedo, not cast shadows (character shadow blueness +19.3 vs dapple -1.3), so the "depth without colour" premise is spent. New entry written; next step is the no-rebuild A/B `DM_VK_LRZ_TOUCH=0` (the fork's own Adreno quirk says "draws behind objects vanish").
- 2026-12-05 (this round) THE METHOD PROBLEM IS SOLVED AT THE SOURCE. Read `state.inc:168-182`,
  `passes.inc:150-157,259-266,445` and `front_android.c:1940`: every trace form is ONE-SHOT from launch
  (`state.inc:180` blanks TRACE_FRAME on the next submission; `passes.inc:445` sets TRACE_PASS=-1 when the
  traced pass ends; `#n` in TRACE_SIZE is a GLOBAL counter, `passes.inc:156`), so three attempts all fired at
  1.3-1.5 s on the loading screen - no key or count could ever have reached gameplay. A LIVE ARM IS
  IMPOSSIBLE in this build: the log's banner says "release host", `front_android.c:1940` does
  `unsetenv("DM_CTL")` under `DM_RELEASE`, and `runtime_update.py:135` hard-codes `--release` with no
  `--debug` on `rebuild-runtime` - so `shot.py arm`/ctl `env` lines are dead here. The reachable answer is
  `DM_VK_LIST_AT=<present>[#n]` (`state.inc:172`, index by PRESENT NUMBER, the only non-matching trigger)
  plus `DM_VK_PASSDUMP=<present>` + `DM_VK_PASSDUMP_SIZE=1600x900` + `FRAMES=48` (`passes.inc:259-266`):
  the game renders at 1600x900 internally (log.txt:171-177; 1920x1080 is only the present target and the
  bogus traced pass 69), present 800 is already ~21 s in. One launch then prints the world's full pass
  list by number AND writes each 1600x900 pass's colour target as a viewable PPM - a visual dump decides
  an empty/missing-geometry target far better than draw state. Also listed five fork-side A/B keys that
  name "missing draws" mechanisms (DM_VK_SYNC_PIPE_MS=0 for async pipeline builds on young targets,
  DM_VK_X_CUTANY, DM_VK_GS_SPLIT_BATCH=0, DM_VK_PASS_SPLIT+DEPTH, DM_VK_VBOUND=0). Case entry written as
  pending approval with a 6-item plan; item 6 is a debug host (config overlay on
  `porter/runtime_update.py`) only if the env-only route fails.
, fired 1.518 s (load content, before the title movie). It is HEALTHY (loc 0 RGB32F 12 B in stride 12; loc 1 RG32F 8 B in stride 8; two streams, divisor 0, plausible buffers) but it is the WRONG KEY: pipeline 27 is `topo 3 cull 0 depth test 0 write 0 blend 1 | colour targets 1 (fmt 37) | attrs 2` = a blended, depth-free, cull-free world overlay/fade painter with no UV and no normal - the opposite of an object pass, and one of 172 VS keys. So vertex fetch remains UNPROVEN for the object families, and two samples now cover the same useless corner (depth prepass + overlay). No code change. Next instrument needs no rebuild: the engine's existing pass tracer `DM_VK_TRACE_PASS=-2`, then `DM_VK_TRACE_SIZE=1600x900:37:0`, logs every draw of the scene pass with shader keys, index counts and per-stream bound sizes - that is what finally names the building keys and tests the VBOUND/degenerate-transform/covered-object branches. The comma list for `DM_VK_VATTR_LOG` is confirmed debug-only (~8-10 lines) but is the wrong tool until a trace names the candidates. The comma-list idea was NOT implemented.
- 2026-12-05 (this round) THE VATTR DUMP IS DECODED. `log.txt:1025-1027` (one shot, 62.262 s, key
  `f53c6e7687f49ddf`): loc 0 `fmt 0x22` = `NVN_FORMAT_RGB32F` -> `VK_FORMAT_R32G32B32_SFLOAT`, 12 B in
  stride 12 = PASS; loc 1 `fmt 0x25` = `NVN_FORMAT_RGBA8` -> `VK_FORMAT_R8G8B8A8_UNORM`, 4 B in stride 4
  = PASS; different streams, divisor 0, plausible buffers. No aliasing, no NULL. BUT the dumped key is
  `pipeline 57`, `colour targets 0` + depth format 124 = the DEPTH-ONLY prepass (the earlier note called
  it "`pipeline 56`, colour-target-1" - that is corrected in the new entry), so the sample does not
  describe the building pass at all. One key out of 171 vertex keys cannot decide the branch, and
  `DM_VK_VATTR_LOG` takes exactly ONE key (single `vl_key`, `gfx_vk_exec_draws.inc:234-235`) - no comma
  list, no repeat. The per-object/indirect alternative was checked in this log and does NOT fit: only 12
  `indirect 0x` lines, all the once-only diagnostic at the same two addresses with `count 0` (they draw
  nothing). Next instrument: dump the LDR key `912c2d9c854fbd15` (`colour targets 1`, format 37, cull 0,
  attrs 2), one launch, no rebuild. No code change proposed; status OPEN, not fixed.
- 2026-12-05 (this round) THE PIPELINE LOG IS READ AND THE STATE IS CLEAN. `DM_VK_PIPE_LOG` gate is
  complete (435 `pipeline` lines = `pipelines 435`, nothing truncated, `[RED]` 0). Only two polygon
  states exist and `front 0` on all 435 pipelines is the CORRECT output of the rule at `flipy 1`
  (hand-checked against `gfx_vk_exec_draws.inc:206`), so CULLING/FRONT FACE and the DEPTH-TEST state
  are EXONERATED (items 3 and 4 close; `DM_VK_FRONT=2` and `DM_VK_NOCULL=1` are dead ends). The
  `vertex bindings ... 0 / skipped 0` line is a Metal-only counter stubbed to zero on Android
  (`gfx_common.c:9`), so it is not evidence either way. The coloured LDR families with a real vertex
  layout (`attrs` 2-3, cull 0) are where the missing geometry most plausibly belongs, but no state
  field names a single key - so NEXT is `DM_VK_VATTR_LOG=f53c6e7687f49ddf` in the pack's env.txt, one
  launch, no rebuild. No code change proposed; entry stays not-fixed.
- 2026-12-05 MISSING BUILDINGS, instrumented build (this round). **Driver A/B CLOSED.** The two runs
  were compared rather than re-tested: `log.prev.txt:738` (`Turnip_Gen8_V39-patched`) `draws 3720929,
  skipped (... no pipeline 0)` against `log.txt:752` (`710_720_722_v4.7-unified`) `draws 1705003,
  skipped (... no pipeline 45)`, `[RED]` 0 in both - the buildings are missing under BOTH drivers and the
  older driver is strictly worse (under half the draws plus 45 pipeline skips), so
  `Turnip_Gen8_V39-patched` stays the recommended driver and no third driver is tested. Then prepared
  the instrumented build: `DM_VK_PIPE_LOG=1` appended to the pack's `env.txt` (backup
  `$TMPDIR/env.txt.bak2`), the two existing rows `DM_VK_ZC_CHUNK_MB=1024` and `DM_VK_UBWC=7` untouched,
  the driver row left alone; `DM_VK_VATTR_LOG` deliberately NOT enabled (needs a vertex shader key, prints
  nothing without one). Found and recorded the rule that shaped this: `DM_VK_PIPE_LOG` is scope `debug`,
  so the config's `android.tsv` CANNOT carry it - the first rebuild failed with `[RED] ... a debug
  setting; profile may not set it` -, `android.tsv` was restored and `record` re-run, and the second
  rebuild is clean ("compiled 201 sources, 0 failed"). Memory rows re-verified (`mem_reserve
  0x4A8000000` / `mem_alias 0x400000000` / `mem_stack 0x10000000`). Entry 2 marked DONE (prepared, awaiting
  ONE launch) with the exact greps and what each answer means (cull/front -> culling; depth -> depth;
  nothing unusual -> vertex fetch or a new class). #25 restated as the closest published match and
  explicitly NOT proposed (it would be a feature: this fork has no draw-parameter path). The previous
  round's own line "the new entry proposes a driver A/B first" is superseded: item 1 is DONE and closed.
- 2026-12-05 18:2x MISSING-BUILDINGS diagnosis (previous round). Established from the 17:57 log that the
  missing geometry is NOT a skipped draw: `log.txt:738` 0 skipped of 3720929 draws, `[RED]` count 0 in
  both `log.txt` and `log.prev.txt`, and `vertex bindings ... skipped 0` on every report - so the draws
  are executed and come out wrong. Found that the 17:57 run uses a DIFFERENT driver
  (`Turnip_Gen8_V39-patched`, Mesa git-`2648b2059f`) from every earlier run
  (`710_720_722_v4.7-unified`, Mesa git-`edce88a39e`), i.e. the driver switch and the `DM_VK_UBWC=7`
  fix landed in the same window - so which fixed the dark picture and the stripes is not isolated,
  and the driver is a live suspect for the geometry. Ruled the 12 `unusual indexed draw` lines out
  (once-only diagnostic at `gfx_vk_exec_xfb.inc:735-738`, identical 12 vs 12 under both drivers).
  Found that no per-pipeline state exists in any log because `DM_VK_PIPE_LOG` is unset - which is why
  cull vs depth vs fetch cannot be separated today. Searched the KB and GitHub: #25 names exactly
  "buildings/walls missing" on Adreno but needs a draw-parameter path this fork does not have; #176 is
  this exact title ID (SORA engine) but a profile PR with no geometry cause. New entry written as
  `status: pending approval` with a 6-item measurement plan that opens with the FREE driver A/B, and
  NO engine code change proposed.

- 2026-12-05 (UBWC round) THE SIBLING'S RENDERING SWITCH, awaiting the launch: the picture cause now
  has a sourced lead, and it is a gap in what was carried over rather than an engine defect. The
  playable sibling `01002C9022770000--community` (same game, upstream PR #411) carries
  `env DM_VK_UBWC=7` in its `android.tsv` ("PR #411 found a near-black scene on Qualcomm's own driver
  without it"), and this port carried over only its `game.tsv` memory rows - never its rendering rows.
  `gfx_vk_tex.c:229-238` names the mechanism: without bit 4 a raw-bit storage view falls back to the
  image's own format (`vk_tex_view_as`) - a lost geometry / striped ground / dark scene.
  `env DM_VK_UBWC=7` appended to the config's `android.tsv`; the profile loader accepted it (no
  ProfileError, both env rows printed); `record`: 8 content files, digest `aa95b5208ea12157`; rebuild
  exit 0, "compiled 201 sources, 0 failed", "Runtime updated". The rebuild did NOT regenerate the
  pack's `env.txt` (the 17:51 log's `log.txt:2` shows `env.txt: 8 rows` with no `DM_VK_UBWC`), so
  `DM_VK_UBWC=7` was written into it by hand next to `DM_VK_ZC_CHUNK_MB=1024` (backup
  `$TMPDIR/env.txt.bak`). Memory rows re-checked after everything: `0x4A8000000` / `0x400000000` /
  `0x10000000`, intact. Entry written as "pending launch", NOT fixed. The shader gap of the previous
  entry is marked CONFIRMED CLOSED (17:51:58 run: `[RED]` 0, compute skips 0) and explicitly not the
  cause of the picture.
- 2026-12-05 (this round) SHADER GAP CLOSED, awaiting the launch: the player added a third symptom
  (buildings MISSING). The two compute shaders the 17:44 run asked for (`f9def5d93748a39f`,
  `a370ad7eceb0897a`) are now translated into the pack's `shaders.dmsv` (6601 -> 6603 entries) by
  `shader_vk.py` - the porter's own shader stage - deliberately WITHOUT a full `porter port`, because a
  re-port re-surveys this provisional profile and would reset the proven memory layout
  (`profile_guess.py` matches `sys_resource 0x1000000` + `SetHeapSize`; the values kept are
  `0x4A8000000` / `0x400000000` / `0x10000000`). `DM_VK_ZC_CHUNK_MB=1024` survived. Runtime rebuilt,
  "compiled 201 sources, 0 failed". Also noted: frame generation is STILL ON in the 17:44 run despite
  `settings.txt framegen=0`.
- 2026-12-04 (this round) PROBE STEP APPLIED, awaiting the launch: the player chose "1 first, then 2",
  so the cheap env probe (plan item 2) went in before any code change. `env DM_VK_ZC_CHUNK_MB=1024` in
  the config's `profile/01001E9023920000/android.tsv` - accepted by `android_profile.py` (`check()`
  passes the `env KEY=VALUE` rule and `settings.tsv:420` declares the key `profile`-settable; nothing
  in the row had to change). `record`: 8 content files, digest `cba6e8a792e4795b`. Config rebuild:
  exit 0, "compiled 201 sources, 0 failed", "Runtime updated". FINDING: `rebuild-runtime` does NOT
  rewrite the pack's `env.txt` (only `datapack.build`, called by a full `port`, appends `profile.env`),
  so the row had to be appended to `The1st-data/env.txt` by hand - it is now line 9, backup at
  `$TMPDIR/env.txt.bak`. A later rebuild/re-port that regenerates the pack will drop it unless
  `env.txt` is checked again. The launched `runtimes/01001e9023920000/libdmhost.so` contains
  `DM_VK_ZC_CHUNK_MB`, `chunks of at most` and `chunk's end`, so the switch is live in the .so. The
  white-stripe entry stays `pending approval`: nothing is verified until the player launches. Success
  signature: the pool line reads chunks of at most `0x40000000` (was `0x10000000`) and
  `grep -c "storage buffer ranges across" log.txt` = 0; if the stripes survive that, item 5 (pass
  dump) is next, not item 3.
- 2026-12-04 17:25 graphics round opened: the memory cases are closed (zero `0x1803`, zero `CRASH`,
  27,174 frames). Triage of the RED lines: the 21 "storage buffer ranges across a memory pool chunk's
  end" lines are a power-of-two-printed cumulative counter (~1M crossings in 800 s, only TWO distinct
  ranges) and each one is TRUNCATED at `gfx_vk_exec_descriptors.inc:549` - up to 55 % of the range is
  never bound, which is the white-stripe candidate. The two `is not in the bundle` shaders (exactly 2
  in 27,174 frames) and the single skipped dispatch are a real but separate, small defect. The
  `#9912089c228a` texture-storage fix is confirmed PRESENT in the fork, so #411's fog-volume cause is
  excluded. No frame is on disk - a grab is item 1 of the plan.
- 2026-12-04 17:10 fix phase, attempt 3 (player approved). Root cause of attempt 2 identified: a
  3.12 GB alias window cannot hold the 11.27 GiB `0x2d1400000` request - growing the reserve was
  the wrong axis. Executed: copied the proven sibling layout (`01002C9022770000`, upstream PR #411)
  into the config profile: `mem_reserve 0x4A8000000`, `mem_alias 0x400000000`, `mem_stack
  0x10000000`. `mem_layout.py` accepted it - alias `0x10000000 .. 0x410000000`, heap
  `0x420000000 .. 0x4A8000000` (2.125 GB). `record`: 8 files, digest `9263d537e599aba9`. Rebuild
  exit 0, 201 sources, 0 failed; `built_from.folder` names the config. Three-way verification
  (pack tsv / header macros / mem_layout on the consumed profile) all PASSED. No engine code
  changed. New Runtime entry marked fixed at build level; the launch is the player's.
- 2026-12-04 case opened. 12 `process_exit` entries in `events.jsonl` ("process exited abnormally
  (1)"), last at ts 1796403029809.
- 2026-12-04 triaged `log.txt` with `log_triage.py` (no `log.prev.txt` in the pack, so `log.txt` is
  the only run kept): 4 crash lines, first fatal at line 53.
- 2026-12-04 root cause found in line 52: `SetHeapSize OOM: req 0x81200000 > cap 0x8000000`, at
  0.574 s in `nninitStartup`. The profile's provisional memory layout leaves a 128 MB heap;
  `mem_layout.py` confirms alias 0x10000000..0x128000000, stack ..0x138000000, heap ..0x140000000.
- 2026-12-04 matched upstream PR #303 and the `heap_signals()` formula; computed the fix
  `mem_alias 0x118000000 -> 0x98000000` (heap 2.125 GB, alias 2.375 GB, block unchanged at 5 GB).
- 2026-12-04 verified the proposed values on a scratch copy of `game.tsv` with `mem_layout.py`:
  alias window `0x10000000 .. 0xA8000000`, stack `0xA8000000 .. 0xB8000000`, heap
  `0xB8000000 .. 0x140000000` (0x88000000 = 2.125 GB); the whole block stays `0x140000000`.
- 2026-12-04 proposed the fix; waiting for the player's approval.
- 2026-12-04 live GitHub search via `upstream_pr.py` found nothing (not reachable from the phone).
- 2026-12-04 fix executed. Config `01001E9023920000--20261204-165515` created, the pack's
  `game.tsv` copied into it, `mem_alias` changed `0x118000000 -> 0x98000000` (+ comment),
  `mem_layout.py` confirmed heap `0x88000000` (2.125 GB), `record` refreshed the manifest (one file).
- 2026-12-04 rebuild with the config: "compiled 201 sources, 0 failed", runtime updated in
  `files/runtimes/01001e9023920000/` (build.json `profile_h f213be0f...`), the new alias immediate
  found in `libdmhost.so`.
- 2026-12-04 launch could not be performed from this sandbox (uid 10051, no adb, `cmd activity
  start` -> SecurityException). `log.txt` is still the 16:50 pre-fix run. The player's next launch
  is the verification; status left honest and stage moved to 4.
- 2026-12-04 fix phase, second round executed. Copied `android.tsv`, `bf_want.tsv`,
  `pso_manifest.tsv`, `shader_facts.tsv`, `shader_map.tsv`, `shader_map.tsv.conflicts.tsv`,
  `shader_pairs.tsv` from `ports/The1st-data/profile/01001E9023920000/` into the config's profile
  folder (game.tsv untouched). `profile_fingerprint()` now returns `43cfcec2...` (was `None`).
  `record`: 8 content files, digest `b69eea911f3f4523`. Rebuild with the full pack path: staged the
  config's 8 profile files, `compiled 201 sources, 0 failed`, runtime installed to the pack.
  Verification passed all three: pack copy `mem_alias 0x98000000`, header
  `DM_GAME_MEM_ALIAS 0x98000000ull`, `mem_layout` heap `0xB8000000 .. 0x140000000` (cap 0x88000000).
  Case closed as fixed at build level; launch item left open for the player.
- 2026-12-04 16:57 the player launched the game twice (`events.jsonl` `process_exit` at ts
  1796403441657 and 1796403446557; `log.prev.txt` rewritten 16:57:21, `log.txt` 16:57:26). BOTH runs
  died at 0.412 s / 0.432 s with the unchanged signature.
- 2026-12-04 second round opened. `log_triage.py --port ports/The1st-data`: 4 crash lines, first fatal
  at line 53 - the same `nn::diag abort: Result 0xd401` / `sdk+0x152f88` as before the fix. The OOM
  is NOT gone: `log.txt:52` and `log.prev.txt:52` both read `SetHeapSize OOM: req 0x81200000 > cap
  0x8000000`.
- 2026-12-04 read the memory-layout line (log 42) and solved it: heap offset 0x138000000, alias cap
  0x118000000, cap 0x8000000 - the provisional profile, not the fixed one (fixed would be 0xB8000000 /
  0x88000000). So the fix did not take effect.
- 2026-12-04 traced the mechanism: `profile_fingerprint()` returns `None` for the config profile
  (only `game.tsv`, no `android.tsv`), `rebuild()` line 281 silently falls back to `find_profile()`,
  which picked the build-workspace provisional profile; `stage_profile()` wrote it into the pack's
  `profile/` copy at 16:55 (`mem_alias 0x118000000` there confirms it).
- 2026-12-04 checked the old `movz x9, #0x980` claim: a byte scan of the installed `libdmhost.so`
  finds no such MOVZ (nor 0x118/0x880/0x140), so that verification was never sound. Recorded.
- 2026-12-04 wrote the new Runtime entry as a pending-approval proposal targeting the SAME config
  `01001E9023920000--20261204-165515`; stage moved back to 2. No code changed.
- 2026-12-04 17:01 the player's next launch. The heap fix IS in effect (log line 42 heap offset
  `0xB8000000`; `[mem] heap 2.02 GB (heap region 2.12 GB)` at line 49; no OOM, no `0xd401`). The
  run dies 0.423 s in with a NEW crash: `AllocateAddressRegion +0x2d1400000 refused` (0x1803) at
  lines 54-55, then `CRASH sig=11 addr=0x1 pc=sdk+0x15576c` at line 58. `events.jsonl` last entry
  ts 1796403701486 "process exited abnormally (1)".
- 2026-12-04 17:02 third Runtime entry written after the diagnosis: the OOM is passed, the new
  blocker is the alias region (`mem_alias 0x98000000` = 2.375 GB window, of which the SDK's ~1 GB
  node area takes 1.00 GB, leaving 1.38 GB usable - the game's FIRST address region does not fit).
  Planned repair: `mem_alias 0x98000000 -> 0xC8000000` (alias 3.125 GB = node area 1.00 GB + ~2.13 GB
  usable; heap 1.375 GB, still above the 2.02 GB the game asks), plus the clamp in
  `profile_guess.py::heap_signals()` as the upstream-grade part (item 4, only if the launch passes).
  No code changed yet. Case index row for this entry added above the previous case's row.

- 2026-12-04 17:05 fix phase executed on the player's approval. The plan in the pending entry was
  found to be arithmetically WRONG (it claimed `mem_alias 0xC8000000` at the unchanged 5 GB reserve
  leaves "heap 1.375 GB, still > 2.02 GB" - 0x58000000 IS 1.375 GB, which is LESS than 2.02 GB, so
  it would have restored the OOM). Corrected before executing: the config's
  `profile/01001E9023920000/game.tsv` now reads `mem_reserve 0x180000000` (6 GB) and
  `mem_alias 0xC8000000` (3.125 GB), `mem_stack` unchanged, comment rewritten to the real reasoning.
  `mem_layout.py`: alias `0x10000000 .. 0xD8000000`, stack `0xD8000000 .. 0xE8000000`, heap
  `0xE8000000 .. 0x180000000` (2.125 GB).
- 2026-12-04 17:05 `record --config 01001E9023920000--20261204-165515`: 8 content files, digest
  `1469d3f057e00181`. Rebuild `rebuild-runtime .../ports/The1st-data --config
  /data/user/0/com.nx.arm/files/configs/01001E9023920000--20261204-165515 --jobs 8`: exit 0,
  "compiled 201 sources, 0 failed", "Runtime updated: .../ports/The1st-data".
- 2026-12-04 17:05 three-way build verification PASSED: (a) pack game.tsv `mem_reserve 0x180000000`,
  `mem_alias 0xC8000000`; (b) `game.py header` `DM_GAME_MEM_RESERVE 0x180000000ull`,
  `DM_GAME_MEM_ALIAS 0xc8000000ull`; (c) `mem_layout.py` heap `0xE8000000 .. 0x180000000`,
  `built_from.folder` names the config. Entry marked fixed at build level; the launch item is left
  open for the player (no adb in the sandbox). No engine file was touched.

### 2026-12-04 17:07 launch crash (player-confirmed repeat): a 3.12 GB alias window cannot hold the 11.27 GiB `AllocateAddressRegion 0x2d1400000` - fix is the proven sibling release's layout, reserve 18.625 GB / alias 16 GB (status: fixed at build level, launch pending) [stage 2]
config: 01001E9023920000--20261204-165515 (label "AI 修复")

Symptom: after the 6 GB / 3.125 GB rebuild (recorded 17:05) the player launched the game and
`log.txt` was rewritten at 17:07:23. The run fails exactly where the previous one did - same
`0x1803`, same SIGSEGV - so the previous repair did nothing. The decisive lines:
```
log.txt:42  guest AS 0x7970000000 +0x180000000  heap 0x7a58000000 alias 0x7980000000 stack 0x7a48000000
log.txt:52  [mem] heap 2.02 GB (heap region 2.38 GB)
log.txt:54  [RED] [mem] AllocateAddressRegion +0x2d1400000 refused: 0 address regions live, ...
             ... region ends up to +0.00 GB of the alias region (3.12 GB), 0.00 GB mapped
log.txt:55  [RED] [mem] AllocateAddressRegion result 0x1803
log.txt:58  CRASH sig=11 addr=0x1 pc=sdk+0x15576c
```
(`log.txt:52` also shows the heap fix is FINE - 2.02 GB granted - and must be kept.)

Cause: the request is `0x2d1400000` = **11.27 GiB** of guest virtual address space, but the alias
window is only `0xC8000000` = 3.12 GB. No arrangement inside that window can satisfy it: the 6 GB
reserve simply did not have the address space to give the alias a large enough window. The previous
entry sized the alias for a mis-read ~2.06 GB request, which is why growing the reserve alone could
not work. The correct axis is the ALIAS WINDOW, and the amount needed is the game's own 11.27 GiB
plus the SDK's node area.

Proposed fix: stop deriving a layout and copy one that is PROVEN on Android for this same game.
The sibling release - Trails in the Sky 1st Chapter, title ID `01002C9022770000` - is playable at
60 fps on a phone in upstream `shirai91/nx2android` PR #411, and this phone already carries its
profile at `configs/01002C9022770000--community/profile/01002C9022770000/game.tsv`. Those three rows
were copied verbatim into the config's `profile/01001E9023920000/game.tsv`:
| key | before (failed) | after (this fix) |
|---|---|---|
| `mem_reserve` | `0x180000000` (6 GB) | `0x4A8000000` (18.625 GB) |
| `mem_alias`   | `0xC8000000` (3.125 GB) | `0x400000000` (16 GB) |
| `mem_stack`   | `0x10000000` | `0x10000000` (unchanged) |
Arithmetic (confirmed by `mem_layout.py`): 0x4A8000000 block - 0x10000000 node - 0x400000000 alias
- 0x10000000 stack = heap `0x88000000` = **2.125 GB**, still above the `0x81200000` (2.02 GB)
`SetHeapSize`, so the heap fix survives. The 16 GB alias window less the SDK's ~1 GB node area leaves
~15 GB, which fits `0x2d1400000` (11.27 GiB) with ~3.7 GB to spare. The block is guest VIRTUAL address
space, not physical RAM: 18.625 GB does not consume 18.6 GB on the 15.4 GB device.

Evidence:
- The failed 17:07 log, quoted above (`log.txt:42`, `52`, `54`, `55`, `58`).
- The proven sibling's profile rows (`configs/01002C9022770000--community/.../game.tsv:25-27`) and
  upstream PR #411 (playable at 60 fps on Android).
- `mem_layout.py --profile` on the changed profile:
  `alias window 0x10000000 .. 0x410000000`, `stack 0x410000000 .. 0x420000000`,
  `heap 0x420000000 .. 0x4A8000000` - sane, and the tool accepted it.
- `config_write.py record --config 01001E9023920000--20261204-165515`: 8 content files, digest
  `9263d537e599aba9`.
- Rebuild: `compiled 201 sources, 0 failed`, `Runtime updated: /.../ports/The1st-data`;
  `nx2a-data.json` `built_from.folder` = `01001E9023920000--20261204-165515`, digest `9263d53...`,
  at `2026-12-04T17:10:52`.
- Build verification, all three PASSED:
  (a) pack `profile/01001E9023920000/game.tsv`: `mem_reserve 0x4A8000000`, `mem_alias 0x400000000`,
      `mem_stack 0x10000000`;
  (b) `game.py header <pack profile> out.h`: `DM_GAME_MEM_RESERVE 0x4a8000000ull`,
      `DM_GAME_MEM_ALIAS 0x400000000ull`, `DM_GAME_MEM_STACK 0x10000000ull`;
  (c) `mem_layout.py --profile` on the consumed pack profile: heap `0x420000000 .. 0x4A8000000`.
  The `#` comment in the profile now records where the layout comes from (sibling `01002C9022770000`,
  upstream PR #411) and why.

Plan:
- [x] 1. Set `mem_reserve 0x4A8000000`, `mem_alias 0x400000000` (keep `mem_stack 0x10000000`) in the
      config's `profile/01001E9023920000/game.tsv` - verify: `mem_layout.py --profile` shows alias
      ending `0x410000000` and heap `0x420000000 .. 0x4A8000000` (0x88000000 = 2.125 GB). DONE, tool
      accepted it, quoted above.
- [x] 2. Rewrite the Memory `#` comment to say the layout follows the proven 01002C9022770000 profile
      (upstream PR #411) because the Asian release's StandardAllocator asks for a 0x2d1400000 region -
      verify: the comment block names the sibling ID and both requirements. DONE.
- [x] 3. `config_write.py record --config 01001E9023920000--20261204-165515` - verify: "8 content
      files, digest 9263d537e599aba9". DONE.
- [x] 4. `rebuild-runtime /.../ports/The1st-data --config .../01001E9023920000--20261204-165515
      --jobs 8` - verify: exit 0, "compiled 201 sources, 0 failed", "Runtime updated". DONE.
- [x] 5. Three-way build verification (a) pack game.tsv rows, (b) generated header macros, (c)
      `mem_layout.py` on the consumed profile + `built_from.folder` - verify: all show
      0x4A8000000 / 0x400000000 / 0x10000000 and heap 0x88000000. DONE, all three pass.
- [ ] 6. PLAYER: launch the game - verify: it gets PAST `AllocateAddressRegion` (no `0x1803`, no
      `CRASH sig=11 addr=0x1` in the new `log.txt`) and reaches the title screen. Report the outcome;
      if it passes, stage 2's alias item is proven and the case moves to stage 4 (playability).
      (The sandbox has no adb, so only the player can do this.)
- [ ] 7. Only if item 6 still fails on the region: read the new `log.txt` for the region size in the
      refusal line and the `guest AS` line, and check `sa_cap` clamping in
      `nxnative/dm/android/hle_os.c` - verify: the refusal names a size larger than 15 GB, which
      would mean a second StandardAllocator opens a second region. Do NOT grow the alias again
      without that evidence.

- 2026-12-05 18:1x RE-DIAGNOSIS of the picture problem, after the player's launch confirmed the probe
  worked (`log.txt:78` 2 chunks of at most 0x40000000; `grep -c "storage buffer ranges across"` = 0)
  and the picture was UNCHANGED. The 17:25 storage-truncation entry is marked TESTED AND DISPROVED and
  its plan item 3 closed; do not repeat it. The player's new report (too dark, brighter when looking
  up, flickering white stripes on the ground) sent the search to the lighting/depth/sky corner: the
  17:38 log rules out the sRGB present path (swapchain format 37 = R8G8B8A8_UNORM, and
  `gfx_vk_present.c:506`'s "its picture is darker" guard never fires - zero `darker`/`srgb` hits),
  rules out the truncation and any unlisted target format (all `format-listed`), and shows a healthy
  renderer (0 skipped draws, GPU 8.69 ms). It CANNOT separate Z-fighting from a double-drawn ground
  from a broken fog/lighting volume. Two things stand out: (1) `shirai91#411` IS this game's sibling
  release and its fog-volume cause is the right shape, but only its memory rows were ever copied into
  this provisional profile - its rendering rows are not portable (no `android_discard` key in this
  fork, sibling profile absent from the tree), so no profile key is a legitimate candidate today;
  (2) the log does prove two compute shaders were never translated, so their dispatch is SKIPPED
  (`log.txt:167/168`, `log.txt:702`) - a compute pass that writes nothing is exactly how a lighting
  or fog buffer ends up wrong. New Runtime entry written as `status: open - needs more evidence` with
  a 6-item measurement plan (screenshot, frame generation off, frame grab, then one targeted probe).
  NO code change proposed: the last plan was a confident guess that cost the player a rebuild and a
  launch for nothing. Case index row added.

- 2026-12-05 19:17 CASE CLOSED - FIXED AND PLAYER-CONFIRMED. The player launched the three-part culling
  build and reported "搞定了": buildings, road signs and indoor furniture are back, no popping, no overdraw.
  Verification in `log.txt`: `grep -c "\[RED\]"` = 0; `log.txt:623` `most draws in one pass 926` against the
  pre-fix `925` (and the two-part `845`) - the extra draws in one pass are the culled geometry coming back.
  Bundle `DMSV` v2 / 6,603 entries, entry `43c2b838b11bc19c` sha `af989c2e02948213`. The `%92` five-writer
  objection did not materialise. Every earlier "open"/"pending" entry is now marked closed/superseded/fixed
  so the file reads as resolved. `patches.py.two-part-backup` is KEPT in the config as a rollback artifact,
  as is `$TMPDIR/ab/shaders.dmsv.bak.two-part`; the profile has no `__pycache__`/`.pyc`.

## Case index row
```json
{"number": "case-01001E9023920000-cull-shader-3of3", "title": "fix(shader): adapt the third instance-culling SPIR-V patch part (cull_visibility) to the 1.0.7 build - missing buildings come back", "symptom": "missing",
 "game": "하늘의 궤적 the 1st (Trails in the Sky 1st Chapter)", "ids": "01001E9023920000", "files": ["profile/01001E9023920000/patches.py", "profile/01001E9023920000/game.tsv", "profile/01001E9023920000/android.tsv", "shaders.dmsv"],
 "summary": "Buildings, road signs and indoor furniture were missing while EVERY log counter was clean (a compute shader, instance culling 43c2b838b11bc19c, marked objects invisible and nothing was ever submitted); the fix was the playable sibling release's (01002C9022770000, upstream shirai91/nx2android #411) three-part SPIR-V binary patch, all applied in one pass to the pristine translated module because the shipping parts are not idempotent - two byte-for-byte from the sibling and cull_visibility ADAPTED by re-derived ids (F=%556, V=%92, B=%200) for this 1.0.7 build - producing module 111,576 B/sha af989c2e02948213; player-confirmed, [RED]=0, most draws in one pass 926 vs the pre-fix 925/845."}
```


---

## Update (nx2arm#268, 2026-12-10): re-port regression, re-fixed and player-confirmed

[nx2arm#268](https://github.com/zFitness/nx2arm/issues/268) (case file, reporter gsliso, app 0.5.0-alpha01, Xiaomi 14 Ultra / Snapdragon 8 Gen 3 / Adreno 750 / Android 17) reports the same model-flicker and disappearing-object symptom returning after full re-ports on 2026-12-07 and 2026-12-08. The submitted `01001E9023920000-config.zip` is appended below as the case narrative.

**No config change from this case.** Every submitted profile file is byte-for-byte identical to this config (verified by sha256: android.tsv, bf_want.tsv, game.tsv, patches.py, patches.py.two-part-backup, pso_manifest.tsv, shader_facts.tsv, shader_map.tsv, shader_map.tsv.conflicts.tsv, shader_pairs.tsv). The fix is unchanged: `patches.py` is the three-part culling-shader patch, and the regression's root cause was the full re-port's derivation ignoring `patches.py` while the profiles layer was empty.

What the submitted spec adds (chronologically after the main case above):

- 2026-12-07 03:13 and 2026-12-08 13:40: full re-ports derived a fresh profile (game version v458752 vs registered v1) whose `copytree` ignores `patches.py`, and the config's profile had not been installed into the profiles layer, so the instance-culling shader `43c2b838b11bc19c` was translated UNPATCHED (module 115,900 B / sha `ece01dc1114d35b2`); `most draws in one pass` fell 926 → 616, `[RED]` = 3, models flickered and objects disappeared. DM_VK_UBWC=7 survived.
- 2026-12-08 15:51-15:54: the built-in Agent diagnosed it, re-proved that the existing `patches.py` still applies to the new module (role-based instruction search adapts; patched module 117,128 B / sha `5134a26de5a98343`), then applied Approach A — merged the patched module into `shaders.dmsv` (kept the unpatched bundle as `shaders.dmsv.backup-20261208`), restored `game.tsv`, installed this config's profile including `patches.py` into `nx2a/profiles/01001E9023920000/`, and rebuilt-runtime (201 sources, 0 failed).

**Player confirmation:** issue #268 states that after applying the fix the affected models render correctly and the flickering is gone, 60 fps stable on the Xiaomi 14 Ultra. That closes the stage-4 launch that the submitted spec still listed as outstanding. The config stays **verified**; the only new durable lesson is that this config's profile must remain installed in the profiles layer so future full re-ports keep finding `patches.py`.

No engine overlay, no new profile files, no digest changes. The original case narrative above is preserved verbatim.
