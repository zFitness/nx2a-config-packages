# Bayonetta 1 (010076F0049A2000) case file

## Current state
**Round 3 applied 2026-11-25: the code is changed, it compiles and links (204 sources, 0 failed; `libdmhost.so`
linked). The picture is NOT verified — the black character is "fixed, awaiting the player's run" until a real run
shows it.**

The black screen is **fixed and confirmed by the player** ("画面出来了"): rounds 1–2 made `copy_t2t()` hand a
cross-format resolve over with a blit, and the 794 s run of 2026-11-25 13:01 proves the frame reaches the
screen every frame — `texture resolves converted across formats 44995 (refused 0)`, `presents shown 44999, no
image 0, never drawn 0`, `cross-format resolve handed over: image formats 37 -> 44, samples 1 -> 1 … blit
(NEAREST)`.

The new symptom (a different case, not a regression): the picture renders, but **the character the player
controls is a solid black silhouette** while the world, the props and the HUD render normally. See the captured
frame `frame_038947.png` of that run: the graveyard, the fence, the ground, the guns and the HUD all show,
the body is flat black with no material detail.

Round-3 diagnosis: the character's environment probe — a 32x32x6 RGBA8 cube-capable 2D array — is sampled
through a **cube view the guest narrowed to one face**; `vk_tex_view_as` refuses a narrowed cube view instead
of widening it, so the descriptor falls back to the zeroed dummy and every sample of that probe returns 0. A
shader that lights with the probe then draws its body black. Fix applied 2026-11-25 (the entry under Runtime
problems, "fix applied"): the narrowed cube view is widened to its face group in `nxnative/dm/android/gfx_vk_tex.c`
behind `DM_VK_CUBE_WIDEN` (default on), and the replay summary counts `cube views narrowed N (widened M)`.

How it looked in rounds 1 and 2 (kept as evidence — the black screen those rounds fixed):
The game booted, kept a healthy loop (249–380 draws a frame, 3599 presents of 3600, audio 0 underruns) and
showed a black screen from the first frame. Round 1 changed `copy_t2t()` to hand a cross-format resolve over
with a temporary image plus `vkCmdBlitImage` (NEAREST) — and that change never fired: the gate in front of it
refused the pair first, for two reasons at once. The player's run of 2026-11-25 12:40 (61 s) proves it with the
counters — `texture resolves converted across formats 0 (refused 600)`, then 1200, 1800 … at each later
present. Round 2 fixed the gate and covered a single-sample source.
The game boots and runs: the guest reaches steady state (91 NVN functions, ~10.8k calls a
frame, 249 draws a frame at frame 900), audio comes out of the 6-channel AudioOut with 0
underruns, and every frame is presented (599 presents of 600, `no image 0`, `never drawn
0`). The screen stays black from the first frame on. Build bbc52e6a (stage "data pack",
541 s, 2026-11-25 12:18) finished OK; the run in the data pack's log.txt is 22 s long and
ends with the app going to the background.

How it looked before the fix (the evidence the diagnosis rests on):
The game boots and runs: the guest reaches steady state (91 NVN functions, ~10.8k calls a
frame, 249 draws a frame at frame 900), audio comes out of the 6-channel AudioOut with 0
underruns, and every frame is presented (599 presents of 600, `no image 0`, `never drawn
0`). The screen stays black from the first frame on. Build bbc52e6a (stage "data pack",
541 s, 2026-11-25 12:18) finished OK; the run in the data pack's log.txt is 22 s long and
ends with the app going to the background.

## Build problems
(none)

## Runtime problems

### 2026-11-25 The scene→window transfer is a cross-format resolve (RGBA8 → BGRA8) the Vulkan backend refuses, so the window textures are never written (status: fixed — the player confirmed the picture, "画面出来了")

(Kept as the record of the black screen. Confirmed fixed on the device by the 794 s run of 2026-11-25 13:01:
`texture resolves converted across formats 44995 (refused 0)` and a picture from the first logo on.)

Symptom: the game launches, the audio plays, the loop is healthy, but the screen is black —
no logo, no title, nothing, for the whole run.

Cause: the window (swap chain) texture this title asks for is **NVN format 0x9A =
`NVN_FORMAT_BGRA8`** (`nvnative/dm/gfx/nvn/include/nvn.h:552`). The host maps the guest's own
scene target `NVN_FORMAT_RGBA8` (0x25) to `VK_FORMAT_R8G8B8A8_UNORM` (37) and the window
texture to `VK_FORMAT_B8G8R8A8_UNORM` (44) — two images with the same texel layout but a
different channel order. The game hands its finished picture over with a **resolve**
(`NVNcopyFlags` RESOLVE) from the RGBA8 image into the BGRA8 window texture. In
`nxnative/dm/android/gfx_vk_exec_copies.inc`, `copy_t2t()`, the resolve branch only accepts a
cross-format resolve for the two pairs `R8G8B8A8_SRGB → R8G8B8A8_UNORM` and
`B8G8R8A8_SRGB → B8G8R8A8_UNORM` (the "MSAA sRGB is not a family image" case, lines
238-247). An RGBA8 → BGRA8 pair matches none of the accepted cases, so the transfer is
refused:

```
[dm] 1.929s [RED] [vk] texture resolve between incompatible image formats 37 -> 44 (texture formats 37 -> 44): skipped
```

The destination is prepared (`vk_tex_prepare`) before the branch, so the window texture is
left in `GENERAL` — which is why the host's own counters still report `never drawn 0` and
present it — but its contents are the zeroed pool memory it was created in. Every presented
frame is therefore black, while the audio thread, the present thread and the game loop are
all fine. This is why the symptom is "audio plays, screen black": nothing crashes, nothing
is slow, the picture simply never reaches the texture that is scanned out.

Note the log prints this once even if it happens every frame: `VKRED_ONCE` is
`static int once` per call site (gfx_vk.h:20), so a single line means "at least once", not
"once in the run". That is the one thing this diagnosis still needs a number for — see
Verification step 1.

Supporting evidence:
- window texture format: `[nvn] WindowInitialize swap chain 3 textures, interval 1, first
  1280x720 format 0x9a` (log line 89) and `nvn.h:552 NVN_FORMAT_BGRA8 = 0x9A`.
- format map: `gfx_vk_tex.c` `FT[]` — `[0x25] = F(VK_FORMAT_R8G8B8A8_UNORM)` (37),
  `[0x99] = FX(VK_FORMAT_B8G8R8A8_UNORM)` (0x9A → 44).
- the three window textures in the log: `target 1280x720 format 44` appears exactly three
  times (lines 125, 130, 133) — the swap chain's three textures; the guest's own targets are
  the four `target 1280x720 format 37` entries (lines 121-124).
- the only refused transfer in the whole run is the one into format 44 (line 126).
- the present path is healthy: `presents shown 599, no image 0, never drawn 0` (line 196),
  no `[RED] present` line, and `swapchain 1600x2560 format 37, 5 images, pre-rotated`
  (lines 135 and 137) is created without error.
- the guest side is right: the profile of this title says it shows the picture on the Metal
  path (`profile/010076F0049A2000/README.md`: "the picture was right on the route to the
  first fight ... the two fixes made for Bayonetta 2 cover this engine"), and all 458
  shaders the split lists are in the bundle (`[vk] shader bundle ... 458 shaders`), so this
  is an Android/Vulkan-only gap, not a bad port.

Proposed fix (core change: one file of the backend, plus one counter):

`nxnative/dm/android/gfx_vk_exec_copies.inc`, `copy_t2t()`, the `DM_COPY_RESOLVE` branch
(lines 236-255). Today: if the formats differ, either the pair is sRGB↔UNORM and the picture
is resolved into a temporary source-format image and byte-copied, or the transfer is
dropped. Change the "else" so that a pair which cannot be byte-copied but **can** be
converted stops being dropped:

1. Resolve the source (MSAA) image into `transfer_image(cb, s->fmt, w, h)` as it does now —
   `vkCmdResolveImage` needs one format on both sides, so the temporary image stays.
2. Replace the plain `vkCmdCopyImage(tmp → d)` with a format-aware hand-over:
   - the same formats, or the same-channel-order sRGB twin (the two pairs accepted today):
     keep the byte copy, exactly as now, so no other game's picture changes;
   - otherwise, when `sf->bpb == df->bpb` (one texel layout: 4 bytes for both RGBA8 and
     BGRA8), both formats are colour, and the device reports
     `VK_FORMAT_FEATURE_BLIT_SRC_BIT` for the temporary image's format and
     `VK_FORMAT_FEATURE_BLIT_DST_BIT` for the destination: `vkCmdBlitImage(tmp → d,
     VK_FILTER_NEAREST)` with the same region. A blit converts the channel order (R·B swap),
     which is exactly what the guest asked for and what a `vkCmdCopyImage` may not do.
3. Keep `VKRED_ONCE(107, …)` for the cases that are still impossible (different block size,
   depth vs colour, a device without blit support). Add a counter next to it — see below.

Why this cannot hurt another title: the branch it replaces **skips** the transfer. A skip
leaves the destination at its previous contents; nothing can depend on that and stay correct.
The change turns "no picture" into "converted picture" for pairs of equal texel size and
leaves every pair that works today on its current path.

Verification:
1. **Make it countable first** (same edit, ~5 lines): add a static
   `g_resolve_xfmt` counter in `gfx_vk_exec_copies.inc` (incremented where the resolve goes
   through the new blit and where it is still refused) and print it in the replay summary in
   `gfx_vk_present.c` (~line 1232, "replay up to present N: draws …, skipped …"), e.g.
   `resolves cross-format %llu (refused %llu)`. After one run the case has a number instead
   of a `VKRED_ONCE`: 0 / 0 means the hypothesis is wrong and the black comes from somewhere
   else; ~600 per 600 frames means it is the frame's hand-over, as diagnosed.
2. Before the fix, capture the presented frame to confirm the window texture is empty rather
   than wrong: `env DM_VK_SHOT=200` through the data pack's `ctl-010076F0049A2000.txt`, then
   `python3 $NX2A_REPO/tools/shot.py stats <data>/frame_000200.ppm`. All-zero pixels with
   249 draws a frame = the picture never reached the window texture; a bright, correct frame
   = the blit/scale at present time is at fault instead, and this plan is wrong.
3. Re-port this title (the change lives in the engine, so the native library has to be
   rebuilt) and run it again. Pass: no `[RED] [vk] texture resolve between incompatible
   image formats 37 -> 44` in log.txt, and a picture from the first logo on. `shot.py stats`
   on a captured frame should show a mean well above 0.
4. Regression: run Bayonetta 3 (01004A4010FEA000) and OCTOPATH TRAVELER II
   (0100A3501946E000) once, same build, and check their logs for new `[RED]` lines — both
   were fine before, so any change there is this edit's fault.

What is **not** the cause (checked, so nobody re-opens it):
- **The missing `profiles/010076F0049A2000/`.** The app-side profile folder is empty for this
  title, but the runtime profile travels in the data pack:
  `ports/Bayonetta-data/profile/010076F0049A2000/` (game.tsv, android.tsv, shader_map.tsv,
  pso_manifest.tsv, marked `.nx2a-imported`). The log shows it is in force — `heap 3.11 GB
  (heap region 3.25 GB)` and `guest AS … heap 0x6be0000000 alias 0x6bc0000000 stack
  0x6bd0000000` are `game.tsv`'s `mem_reserve / mem_alias / mem_stack / app_pool`, and the
  pacing line quotes "game profile present_interval". No row of that profile is about
  presentation.
- **A missing shader or texture stage.** `shaders.dmsv` holds 458 shaders, exactly the 458
  the split lists (236 pixel / 222 vertex); `skipped (… no program 0, no target 0 …)` in the
  replay summary says no draw lost its program, and only 281 of 149 687 draws were skipped
  for a missing pipeline over 600 frames (a startup handful, not a frame's worth).
- **The window texture being undrawn because nothing targets it** — the host does present it
  (`no image 0`, `never drawn 0`), which is precisely why the skip is invisible to the
  counters.
- **Performance or a hang**: frame time p50 16.65 ms, GPU 2.12 ms p50 at frame 600 — the game
  is running at its normal rate (the Mac profile gives GPU 2–4 ms a frame for this title).
- **The second `[RED]` line**, `the surface offers no format 0 for the window texture: its
  picture is lighter` (line 136): it is a brightness note about the swapchain's sRGB pick,
  not a black frame, and it does not stop anything. One caution for whoever implements the
  fix: in this tool tree (`gfx_vk_present.c:1085`) the sRGB pick cannot come out as 0, yet
  the phone printed `format 0`, so the engine build the phone runs differs from
  `$NX2A_REPO` at that line. Rebuild from `$NX2A_REPO` before judging that line again.
- **`[vk] prewarm: 0 pipelines recorded`** while `pso_manifest.tsv` has 513 rows: a separate,
  perf-only observation (first-use pipeline compiles show up as the 281 skipped draws and the
  long frames in the first 5 s). Worth its own case; it cannot black the screen.

### 2026-11-25 Fix applied: a cross-format resolve is converted with a blit instead of being skipped (status: not fixed)

(The cause below is right, the change below it was in the binary but never ran — the gate in front of it refused
the pair. Superseded by the round-2 entry; kept because it holds the diagnosis and the first change's detail.)

What changed (two files of the engine tree `$NX2A_REPO/nxnative`):

1. `nxnative/dm/android/gfx_vk_exec_copies.inc`, `copy_t2t()`, the `DM_COPY_RESOLVE` cross-format branch
   (was lines 243-256). The old code accepted only the two sRGB↔UNORM twins and refused everything else.
   Now:
   - `twin` — the two pairs that worked (R8G8B8A8_SRGB→R8G8B8A8_UNORM, B8G8R8A8_SRGB→B8G8R8A8_UNORM)
     keep the byte copy they always had, so no other title's picture changes.
   - `conv` — otherwise, when both formats are colour, uncompressed, one block texel (`bw == bh == 1`),
     not CPU-decoded, with **the same texel size** (`sf->bpb == df->bpb`), and the device reports
     `VK_FORMAT_FEATURE_BLIT_SRC_BIT` for the source format and `VK_FORMAT_FEATURE_BLIT_DST_BIT` for the
     destination format, the transfer is converted instead of dropped: resolve into
     `transfer_image(cb, s->fmt, w, h)` (unchanged — the file's own temporary image: `TRANSFER_SRC|TRANSFER_DST`,
     `vk_image_memory` + `vk_defer_free_image`, so it is retired with the submission and never leaked), then
     `vkCmdBlitImage(tmp → d, NEAREST)` over the same region the resolve used.
   - everything else (different block size, depth vs colour, no blit support on the device) still prints
     the same `VKRED_ONCE(107, "texture resolve between incompatible image formats …": skipped)`.
   - the blit is safe against the rest of the file's rules: the temp image has BLIT_SRC usage, the
     destination is a texture image (`img_new` gives every texture `TRANSFER_DST`), both stay in
     `VK_IMAGE_LAYOUT_GENERAL`, `vk_img_barrier_all()` is recorded between the resolve and the blit (as
     before) and again at the end of `copy_t2t()`, and NEAREST needs no device feature (only LINEAR does).
2. `nxnative/dm/android/gfx_vk_exec_copies.inc` (top of the copy section): two counters,
   `uint64_t g_resolve_xfmt, g_resolve_xfmt_refused` — resolves converted by the new blit, and resolves
   still refused. `nxnative/dm/android/gfx_vk_present.c` (line 1230 extern list and the "replay up to
   present N" line at 1232) prints them as
   `texture resolves converted across formats %llu (refused %llu)`, because `VKRED_ONCE` only says
   "at least once" — this number says whether it is every frame.

Why this is the fix and not a new risk: the branch it replaces *skipped* the transfer, so the destination
kept its previous contents (zeroed pool memory) — nothing could depend on that and stay correct. The
change turns "no picture" into "converted picture" for equal-texel-size pairs and leaves every pair that
works today on its exact current path.

What was verified here (and how):
- **Compiles and links.** `nxnative/dm/android/build.py --game 010076F0049A2000 --ndk
  <toolchain>/ndk --out <scratch> --only-compile --jobs 7` → `compiled 204 sources, 0 failed`;
  then `--lib` → `linked …/libdmhost.so`. (The tool tree has no `dm/games/010076F0049A2000/game.tsv` on
  this phone — the profile travels in the data pack — so the check generated its `game_profile.h` from a
  stand-in `game.tsv` via `DM_GAMES_DIR`; the stand-in and the scratch build were deleted afterwards.
  glslc needs `LD_LIBRARY_PATH=<toolchain>/lib` for `libshaderc.so.1`.) The check proves the new code is
  type-correct and that the `extern` counters resolve at link time. It says nothing about the picture.
- **Not verified: the black screen.** No run has been made with this binary yet.

Verification the player does next:
1. **Re-run the port** for this title (build page → Bayonetta → the same steps as last time: game folder,
   keys, port). The change is in `nxnative/`, the tree the port compiles on the spot with the phone's own
   NDK/clang, so the port's host stage rebuilds `libdmhost.so` with it — **re-installing the existing APK
   is not the path, and neither is re-installing the data pack**: the pack carries data, the picture fix is
   in the library the port builds.
2. Launch the game and watch the first logo. Pass: picture from the first logo on, no
   `[RED] [vk] texture resolve between incompatible image formats 37 -> 44` in `log.txt`.
3. Read the new number in the log, 600 presents in:
   `replay up to present 600: … texture resolves converted across formats N (refused M)`.
   - `N ≈ 600, M = 0` → the resolve into the window texture happens every frame and is now converted:
     the diagnosis was right.
   - `N = 0, M = 0` and still black → something else blacks the screen; the next step is
     `DM_VK_SHOT=200` in the pack's env (`ctl-010076F0049A2000.txt`) plus
     `python3 $NX2A_REPO/tools/shot.py stats <data>/frame_000200.ppm` to see whether the window texture
     itself is empty.
   - `M > 0` → the pair still hits the refusal path; the `[RED]` line's two format numbers say why (the
     blit feature query is the first thing to look at).
4. Sanity check on another title that worked before (Bayonetta 3, OCTOPATH TRAVELER II): any new `[RED]`
   line there is this edit's fault; the counter `texture resolves converted across formats 0 (refused 0)`
   means that title never takes the new path.

Files: `gamespec/010076F0049A2000/files/…` (the changed sources), `orig/…` (what they were),
`fix.md` (the list).

### 2026-11-25 (round 2) The gate in front of the cross-format resolve refused every frame: it demanded equal texture formats and an MSAA source (status: fixed — verified on the device)

Symptom: after round 1 was ported and the game launched, the picture is still black from the first frame on;
nothing else changed — audio plays, the loop and the present path are healthy (3599 presents of 3600, 836 640
draws over 3600 frames, GPU ~4 ms a frame).

Cause (two rejecting conditions, both true for this pair):

1. **`sf->vk != df->vk`** — the source texture is RGBA8 (VkFormat 37) and the destination BGRA8 (44), so the gate
   rejected a genuinely cross-format pair *before* the twin/blit tests written for exactly that case could run.
   The log prints the pair itself: `texture resolve between incompatible image formats 37 -> 44 (texture formats
   37 -> 44)`. What that condition was standing in for — "both sides one channel order, so a byte copy is legal"
   — is now tested on the **image** formats, which are what a byte copy copies and what a blit converts, instead
   of on the texture formats.
2. **`s->samples <= 1`** — the source is a *single-sample* image, so this is not an MSAA resolve at all and
   `vkCmdResolveImage` was not even usable. Evidence: the guest's four targets print as `target 1280x720 format
   37 (format-listed): 3710976 bytes`, and 1280x720 x 4 B = 3 686 400 B — the printed size is that colour plane
   plus 24 576 B (0.7%, the format-listed image's extra allocation). A 4x MSAA RGBA8 image is four times the
   colour size (≈14.7 MB) and cannot be 3.7 MB; the three window textures print the same 3 710 976 B.

Counter evidence: `refused` grows by exactly the present count (600, 1200, 1800, …) while `converted` stays 0, so
one refusal is the frame's entire hand-over, every frame — the whole picture, lost once per frame.

Proposed fix (applied this round, one file): `nxnative/dm/android/gfx_vk_exec_copies.inc`, `copy_t2t()`, the
`DM_COPY_RESOLVE` else-branch:

- the gate now refuses only a pair that truly cannot be handed over: a non-colour aspect, a multi-sample
  *destination*, a source image whose format is not the texture's mapped format, or a pair that is neither the
  same channel order nor blittable. `s->samples <= 1` is no longer a refusal — a single-sample source needs no
  resolve, only a transfer.
- the channel-order test (`twin`) is on the image formats: {R8G8B8A8_UNORM, R8G8B8A8_SRGB} to
  {R8G8B8A8_UNORM, R8G8B8A8_SRGB}, and the B8G8R8A8 family the same way. It is a superset of the two pairs that
  were accepted before, so every pair that worked keeps its byte copy.
- the hand-over source is `s->img` itself when the source is single-sample, and the temporary image
  (`transfer_image`, unchanged) filled by `vkCmdResolveImage` when it is multi-sample. Byte copy where `twin`,
  `vkCmdBlitImage(NEAREST)` where the formats differ only in channel order (guarded by the device's
  `BLIT_SRC`/`BLIT_DST` bits for the two image formats), and the same `VKRED_ONCE(107, …)` with the samples and
  bpb added when the pair is still impossible.
- a one-shot `cross-format resolve handed over: image formats %d -> %d, samples %u -> %u, %ux%u at %d,%d: %s`
  line says, in the next log, exactly which path the frame took — so the next round does not have to guess again.
- untouched, as required: the same-format `vkCmdResolveImage` path, the sRGB/UNORM byte copy, and the refusal for
  impossible pairs.

What this does not risk: for a multi-sample source nothing about the old working path changed (same temporary
image, same resolve, same copy), and for a single-sample source the only previous behaviour was the refusal.

### Verification of the round-2 change
- `nxnative/dm/android/build.py --game 010076F0049A2000 --ndk <toolchain>/ndk --out <scratch> --only-compile
  --jobs 7` → `compiled 204 sources, 0 failed`; `--lib` → `linked …/libdmhost.so` (10 333 288 B). The check used
  `DM_GAMES_DIR=/data/user/0/com.nx.android/files/work/010076F0049A2000_build/profile` (read-only: this phone's
  tool tree has no `dm/games/010076F0049A2000/game.tsv`, the profile lives in the port's work folder) and
  `LD_LIBRARY_PATH=<rootfs libs>:<toolchain>/lib` for glslc's `libshaderc.so.1`. The scratch build was deleted.
- **Not verified: the black screen.** That needs the player's re-port and a run.

What to look for in the next run's `ports/Bayonetta-data/log.txt`:
1. `cross-format resolve handed over: image formats 37 -> 44, samples 1 -> 1, 1280x720 at 0,0: blit (NEAREST)`
   (once, near the first present) — this says the pair went through and which way.
2. `texture resolves converted across formats N (refused M)` at present 600: **N ≈ 600 and M = 0** is the fix
   working; `N = 0, M = 600` means the gate still refuses; `M = 600` with a `[RED] … samples 1 -> 1, bpb 4 -> 4`
   line means the device lacks `BLIT_SRC`/`BLIT_DST` for one of the two formats (the next thing to fix would be
   a shader-based conversion instead of a blit).
3. picture from the first logo on; `DM_VK_SHOT=200` plus `python3 $NX2A_REPO/tools/shot.py stats
   <data>/frame_000200.ppm` should show a mean well above 0.
4. regression: Bayonetta 3 (01004A4010FEA000) and OCTOPATH TRAVELER II (0100A3501946E000) once — their
   `texture resolves converted across formats 0 (refused 0)` means they never take the new path at all.

Checked and **not** part of this case:
- `[RED] [vk] the surface offers no format 0 for the window texture: its picture is lighter` (line 133): the
  swapchain's sRGB pick (`gfx_vk_present.c:180-182`). The swapchain is created as RGBA8 (37) — `swapchain
  1600x2560 format 37, 5 images, pre-rotated` — and the present path blits the BGRA8 window texture into it
  with `vkCmdBlitImage` (`gfx_vk_present.c:1024`), i.e. the 44 → 37 conversion happens every frame at present
  time and is not refused. A wrong sRGB pick changes brightness, not blackness, and the frames are presented.
  The one oddity: the message prints `format 0` where this tree's `g_want` can only be 37 or 43. It can only be
  judged against a picture that is not black, so it is left for later.
- `[RED] yield watchdog: thread 0x1001 'main thread' … has yielded 114080 times a second for 30 s` (line 238):
  a real second problem, not this one — the guest's main thread spins (~114k yields/s) for 30 s while the render
  and present threads hold 60 fps (`replay up to present 3000` at 51 s, 3599 presents at 61 s). This run is the
  first longer than 30 s (round 1's was 22 s), so it is not new; it costs CPU and power, not the picture. Own
  case needed.
- Latent, not touched (out of this case's scope by the round-2 brief): a `DM_COPY_RESOLVE` copy whose two images
  are the *same* format but single-sample still records `vkCmdResolveImage`, which Vulkan forbids for a
  single-sample source (it would fail the whole submission). Bayonetta does not hit it (37 != 44), and the
  same-format path was to be left byte-for-byte as it is; worth its own case if a title ever shows a silently
  rejected submission.

Files: `gamespec/010076F0049A2000/files/nxnative/dm/android/gfx_vk_exec_copies.inc` (round-2 version),
`files/…/gfx_vk_present.c` (unchanged this round: the counters were already there), and `orig/…` holds the
**pristine** pre-round-1 sources, so the exported diff still shows the whole change from the original.

### 2026-11-25 (round 3) The character's environment probe is a cube view narrowed to one face; the host refuses the view, the sampler reads the zeroed dummy, and the body draws black (status: fixed — applied, awaiting the player's run)

Symptom: the picture is there (the black screen is gone), but the character the player controls is a solid
black silhouette with no material detail — no skin, no leather shading, no highlights — while the world, the
props (the guns keep their shape and a metal sheen), the effects and the HUD render normally. Captured in the
run's own frame `ports/Bayonetta-data/frame_038947.png` (2026-11-25 12:59, ~frame 38 947 of the 794 s run):
the character is flat black on a visible graveyard scene. It is not a black screen and not a crash: 60 fps,
`presents shown 44999, no image 0, never drawn 0`, `skipped (no program 0, no target 0, …)`.

Cause: the game lights the character from a small **environment probe**: a 32x32, 6-layer, single-sample,
single-level RGBA8 image created with `VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT`. The shader declares a **cube**
sampler, but the texture view the game hands the draw was narrowed to **one face** (`nvnTextureViewSetLayers(v,
0, 1)`). `vk_tex_view_as` (`nxnative/dm/android/gfx_vk_tex.c`, the cube branch, lines 725-735) refuses that
view — a cube view must have 6 layers — returns `VK_NULL_HANDLE`, and `tex_desc_for`
(`gfx_vk_exec_descriptors.inc:201-205`) then binds `vk_dummy_view(dim 3 …)`, a **zero-cleared** cube
(`gfx_vk_tex.c:946-970`, `vkCmdClearColorImage` with zeros). Every sample of the probe therefore returns
(0,0,0,0), so whatever the body's shader multiplies by that probe — ambient/irradiance or reflection — goes to
zero and the body draws black, while materials that do not read it (world, props, HUD) stay lit.

Reading the log line (`ports/Bayonetta-data/log.prev.txt:944` at 279.841 s, and the same in the later
`log.txt` at 29.820 s):

```
[RED] [vk] cube view refused: image 32x32x1 layers 6 cflags 0x18, levels 0+1 range 0+1 type 3; texture nvn target 4 format 0x25 32x32x6
```

- `image 32x32x1 layers 6` — the image is 32x32, 6 layers, 1 level, single-sample: the shape of an
  irradiance/reflection probe.
- `cflags 0x18` = `VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT` (0x8) | `VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT` (0x10).
  `img_new` (`gfx_vk_tex.c:248`) sets MUTABLE_FORMAT on every image and CUBE_COMPATIBLE for target 8/9, or for
  target 4 with ≥6 square single-sample layers — so **the image is already cube-capable and that flag is not
  what failed**.
- `levels 0+1 range 0+1` — the view takes level 0 (one level) and **layers: min 0, count 1**: the guest
  narrowed the view to a single face (`nvnTextureViewSetLayers`, `hle_nvn.c:575`).
- `type 3` — `VK_IMAGE_VIEW_TYPE_CUBE`, i.e. what the shader declares (`dim 3`, a `samplerCube`-style binding),
  which wins over the texture object's own target.
- `texture nvn target 4 format 0x25 32x32x6` — target 4 is `NVN_TEXTURE_TARGET_2D_ARRAY` (`nvn.h:782`; the
  cubemap targets are 8 and 9), and format `0x25` is `NVN_FORMAT_RGBA8` (`nvn.h:435`), which this backend maps
  to `VK_FORMAT_R8G8B8A8_UNORM` (37). So the guest made a plain 2D array of six square faces and samples it as
  a cube — the same shape Apple's Metal backend accepts without complaint (the profile says the picture is
  right on the Metal route), because there a cube texture always has its six slices.
- The one condition that fails is `nly < 6`: `if (!(im->cflags & VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT) || nly <
  6 || (want == CUBE_ARRAY && nly % 6))` (`gfx_vk_tex.c:728`). Nothing else in the line is wrong.

That this view is the one the character reads is a hypothesis, not a proof: the refusal prints once (the
`VKRED_ONCE` at the site), and nothing in the log names the shader that binds it. What is proven is that a
bound cube-sampled probe in this title loses its contents completely, in both runs, within the first 30 s of
gameplay — and that a model drawn black while its neighbours are lit is exactly what a zeroed probe produces.
The counter in the plan below turns the guess into a number, and the fix itself is the A/B.

Supporting evidence that the rest of the frame is healthy (so the black body is one input, not the pipeline):
- the cross-format hand-over of rounds 1–2 works every frame in this run: `texture resolves converted across
  formats 44995 (refused 0)`, presents 44999 of 45000, `no image 0`, `never drawn 0`;
- no draw lost its program or its target over 794 s: `skipped (no program 0, no target 0, no pipeline 9120)`
  (the 9120 are the first-use pipeline compiles), 422 pipelines, 1303 draws a frame at frame 16 200;
- no constant-buffer `[RED]` line of the #103 kind in the run, and `uniform updates landed 0 (superseded 0,
  shadows 0, CPU reads racing a GPU write 0)` — the body's shape is right in the screenshot, so vertex data,
  skinning and the draw itself are fine;
- frame time p50 16.7 ms, GPU ~6-7 ms, 60 fps: not a performance or a hang case.

Proposed fix (one file of the backend, plus one counter):

1. `nxnative/dm/android/gfx_vk_tex.c`, `vk_tex_view_as`, the cube branch (lines 725-735). Before the refusal
   test, when the shader wants `VK_IMAGE_VIEW_TYPE_CUBE` or `CUBE_ARRAY` **and** the image carries
   `CUBE_COMPATIBLE`, widen the guest's narrowed layer range to the face group that contains it instead of
   refusing:
   - `CUBE`: `ly0 = ly0 / 6 * 6; nly = 6;`
   - `CUBE_ARRAY`: `ly0 = ly0 / 6 * 6; nly = ((nly + 5) / 6) * 6;`
   - if `ly0 + nly > im->layers`, use `ly0 = 0, nly = im->layers - im->layers % 6`, and refuse only if that is
     still under 6.
   This is what upstream PR `#530` does for Pokémon Sword and Shield's reflection probes
   (`DM_VK_CUBE_WIDEN`) — this fork does not have it (see Upstream search).
2. A switch read once, in the file's own style (`DM_VK_BC_DRAW` at line 707): `DM_VK_CUBE_WIDEN`, **default 1**
   in this fork so the player only has to re-port and run; `0` restores today's behaviour (refuse and bind the
   dummy) for an A/B.
3. One `VKLOG` (not `VKRED`) once when it fires, so the next log proves the path ran:
   `cube view widened: image %ux%ux%u layers %u, layers %u+%u -> %u+%u (DM_VK_CUBE_WIDEN)`. Keep the existing
   `VKRED_ONCE(106, …)` for the genuinely un-formable case (no CUBE_COMPATIBLE: a non-square image, a
   multi-sample one, fewer than six layers) and add the samples and the chosen range to that line.
4. A counter: `uint64_t g_cube_narrowed, g_cube_widened` in `gfx_vk_tex.c`, incremented where the branch runs,
   printed in the replay summary of `nxnative/dm/android/gfx_vk_present.c` (the "replay up to present N" line,
   ~line 1232, next to `texture resolves converted across formats`) as
   `cube views narrowed %llu (widened %llu)`, because `VKRED_ONCE` only says "at least once".

The counter is what closes the one gap in this diagnosis: the refusal is tested on every bind of that
binding (the view cache lookup comes after it), so a widened count that grows with the frames proves the probe
is sampled every frame, while a count of 1 proves the texture is bound once and the blackness would need
another explanation.

Why this cannot hurt another title: today that bind gets **no view at all** and the shader reads zeros, so
widening can only replace "no probe" with "the six faces the shader declared". The attachment path is
untouched (`as_attachment` leaves this branch at line 735 before the type override), the view cache key holds
`nly`, and a cube view is only asked for where the image's own creation rule already guarantees square,
single-sample and ≥6 layers. The probe's content is written by the game through its per-face 2D attachment
views, which this edit does not touch.

What is **not** the cause (checked this round, so nobody re-opens it):
- **the sRGB pick note** `[RED] [vk] the surface offers no format 0 for the window texture: its picture is
  lighter` — one line at the very start, about the swapchain's format choice; it changes the brightness of the
  whole picture, and the picture is not black any more. It cannot blacken one model.
- **the `yield watchdog`** `main thread … has yielded 113172 times a second for 30 s` — the guest's main thread
  spinning (`libdmplay.so+0x10814c …`); it costs CPU and power while the render and present threads hold 60
  fps. Not a picture cause. Still worth its own case.
- **the black screen of rounds 1–2** — a different failure (the whole frame), fixed and confirmed.
- **performance / a dropped pipeline** — 60 fps, GPU ~6 ms, `no pipeline` skips are first-use compiles only.

What else could blacken the body, and what tells it apart (if the widen does not fix it):
- **the body's own textures read as zeros** (the first-use upload family: `#231`/`#107`/`#456`/`#314`/`#303`).
  The run's `packaged textures: first uploads 0` says that whole path never ran for this title. Tell them
  apart: `DM_VK_LOG_UPLOADS=1` (which packaged textures are uploaded) and `DM_NVN_CPU_TEX2D_FIRST_USE=1` as an
  A/B; a zero-albedo body would be black *without* any shading gradient inside the silhouette, the same as
  here — so the decisive evidence is the bind dump below, not the picture.
- **a material constant read as zero** (`#103`-style). The run has no such `[RED]` line and `uniform updates
  landed 0`, so the known form of it is absent; a bind/uniform range dump over the character's draw would
  settle it.
- **which slot the body actually reads**: `DM_VK_TRACE_PASS=<n>` (every draw of a pass,
  `gfx_vk_exec_state.inc:163`) or `DM_VK_LOG_FS=<fragment shader key in hex>` (one line per draw of that
  shader with its samplers, `gfx_vk_exec_state.inc:183`) on a frame with the character, looking for
  `texture binding N …: no texture (…) → a dummy view` (`gfx_vk_exec_descriptors.inc:201`). That names the slot
  and its texture in one run and removes all doubt.

Verification the player's next run should show:
1. `cube view widened: image 32x32x1 layers 6, layers 0+1 -> 0+6 (DM_VK_CUBE_WIDEN)` once — the path ran.
2. In the replay summary, `cube views narrowed 0 (widened N)` with N growing from present to present (a few
   probes a frame would mean every frame; N = 1 would mean the texture is bound once).
3. The character in the graveyard scene of `frame_038947.png` shows skin, leather and highlights instead of a
   black silhouette.
4. Regression: Bayonetta 3 (01004A4010FEA000) and OCTOPATH TRAVELER II (0100A3501946E000) once with the same
   build: their `cube views narrowed 0 (widened 0)` means they never take the new path; any new `[RED]` line
   or a changed model there is this edit's fault.

Files (to be changed only after the player approves): `nxnative/dm/android/gfx_vk_tex.c`,
`nxnative/dm/android/gfx_vk_present.c`.

### 2026-11-25 (round 3) Fix applied: a cube view the guest narrowed to one face is widened to its face group instead of refused (status: fixed — awaiting the player's run)

Symptom: the picture renders (rounds 1–2), but the character the player controls is a solid black silhouette with no
material detail while the world, the props and the HUD are lit.

Cause (as diagnosed in the entry above): the probe is a 32x32x6 RGBA8 image created with `CUBE_COMPATIBLE`, and the game
samples it through a cube view narrowed to one face (`range 0+1`, `type 3`). `vk_tex_view_as` (`gfx_vk_tex.c`, the cube
branch) refused any cube view with fewer than six layers, returned `VK_NULL_HANDLE`, and `tex_desc_for` bound the
zero-cleared dummy cube, so every sample of the probe read 0.

What changed (two files of the engine tree `$NX2A_REPO/nxnative`):

1. `nxnative/dm/android/gfx_vk_tex.c`, `vk_tex_view_as()`, the cube branch (the `want == CUBE || want == CUBE_ARRAY`
   block that used to refuse and return NULL):
   - a new `formable` test says what may be a cube view at all — the image carries
     `VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT`, it is square, single-sample, has at least six layers, and the requested range
     lies inside the image's own layers with a whole number of faces. That is exactly the old acceptance rule, written out.
   - when that fails **and** the switch is on **and** the image could still form a face group (cube-compatible, square,
     single-sample, six layers or more), the guest's narrowed range is widened to the face group that holds it:
     `VK_IMAGE_VIEW_TYPE_CUBE` → `ly0 = ly0 / 6 * 6, nly = 6`; `VK_IMAGE_VIEW_TYPE_CUBE_ARRAY` → whole groups from
     `ly0 / 6 * 6` to `(ly0 + nly + 5) / 6 * 6`. If that group is cut short by the image's layer count, it falls back to
     the image's own whole groups (`ly0 = 0, nly = nlay - nlay % 6`) and refuses if that is still under six — so a
     widened view can never point past the image's layers.
   - `DM_VK_CUBE_WIDEN` gates it, read once in the file's own style (`DM_VK_BC_DRAW` beside it): **default 1**, so only
     a re-port is needed; `DM_VK_CUBE_WIDEN=0` in the pack's env restores today's refusal and the dummy cube for an A/B.
   - a `VKLOG` (not `VKRED`) fires up to 8 times: `cube view widened: image %ux%ux%u layers %u cflags %#x, layers %u+%u ->
     %u+%u type %d; texture nvn target %d format %#x %ux%ux%u (DM_VK_CUBE_WIDEN=0 refuses and binds the dummy cube)`.
   - the refusal is kept and still RED for everything that cannot be widened: no `CUBE_COMPATIBLE`, a non-square image, a
     multi-sample image, an image with fewer than six layers. Its line now also prints `samples %u`.
   - the view cache is not poisoned: the cache key is `(type, fmt, lv0, nlv, ly0, nly, aspect, attach, swz)`, and the
     widening happens **before** the lookup, so the widened view is stored under its own six-layer key. A caller that
     legitimately wants one layer asks for a 2D/2D_ARRAY view (a different `type`, hence a different key) — a one-layer
     *cube* view cannot exist in Vulkan at all.
2. `nxnative/dm/android/gfx_vk_tex.c` (file scope, beside `vk_tex_view`) and `nxnative/dm/android/gfx_vk_present.c`
   (the `extern` list and the "replay up to present N" line at 1232): two counters `uint64_t g_cube_narrowed,
   g_cube_widened` — every bind that still refuses, every bind that is widened — printed as
   `cube views narrowed %llu (widened %llu)` next to `texture resolves converted across formats`. `VKRED_ONCE` only says
   "at least once"; the counter says whether the probe is sampled every frame.

Why this cannot hurt another title: today that bind gets **no view at all** and the shader reads zeros, so widening can only
replace "no probe" with "the six faces the shader declared". `as_attachment` leaves the branch before it, and an image only
gets `CUBE_COMPATIBLE` from `img_new` when it is a square, single-sample 2D array of six layers or more. Titles that never
narrow a cube view keep `cube views narrowed 0 (widened 0)` and take no new path.

Verification done here (compile only — it says nothing about the picture):
- `nxnative/dm/android/build.py --game 010076F0049A2000 --ndk <toolchain>/ndk --out <scratch> --only-compile --jobs 7`
  → `compiled 204 sources, 0 failed`; then `--lib` → `linked …/libdmhost.so` (10 335 320 B). The scratch build was
  deleted. As in rounds 1–2 the phone's tool tree has no `dm/games/010076F0049A2000/game.tsv`, so the check pointed
  `DM_GAMES_DIR` at the port's own work folder (`work/010076F0049A2000_build/profile`), and glslc was reached through a
  one-line wrapper that sets `LD_LIBRARY_PATH` to the toolchain's `lib` — the NDK's `glslc` has no rpath to its
  `libshaderc.so.1`.
- **Not verified: the picture.** No run has been made with this binary.

What the player's next run should show:
1. `cube view widened: image 32x32x1 layers 6 cflags 0x18, layers 0+1 -> 0+6 type 3; texture nvn target 4 format 0x25
   32x32x6 (DM_VK_CUBE_WIDEN=0 refuses and binds the dummy cube)` — up to 8 times — the path ran.
2. In the replay summary: `cube views narrowed 0 (widened N)` with N growing from present to present (a few binds a frame);
   N = 0 means the branch never ran in gameplay, N = 1 means the texture is bound once (then the blackness needs another
   explanation). `narrowed` staying 0 means no cube bind is still refused.
3. The character in the graveyard scene of `frame_038947.png` shows skin, leather and highlights instead of a black
   silhouette.
4. Regression: Bayonetta 3 (01004A4010FEA000) and OCTOPATH TRAVELER II (0100A3501946E000) once with the same build —
   `cube views narrowed 0 (widened 0)` and no new `[RED]` line means they never take the new path.
5. If the body is still black with `widened` growing: the probe is not the input that blacks it, and the next measurement
   is named in the entry above (`DM_VK_LOG_FS=<shader key>` / `DM_VK_TRACE_PASS=n` looking for `texture binding N …: no
   texture (…) → a dummy view`).

Files: `gamespec/010076F0049A2000/files/nxnative/dm/android/gfx_vk_tex.c`,
`files/…/gfx_vk_present.c`, `files/…/gfx_vk_exec_copies.inc`; `orig/…` holds the pre-change sources (the pristine
pre-round-1 ones for the two files rounds 1–2 changed, the pre-round-3 one for `gfx_vk_tex.c`), so the exported diff is
the whole change. `fix.md` lists the three paths.

## Upstream search
- 2026-11-25 (round 3) the offline knowledge base, first: `kb_search.py "530 cube widen one face"` and
  `--docs "cube view"` → **shirai91 #530, OPEN, "fix(vk): Pokémon Sword and Shield's black lakes and rivers
  (widen narrowed cube views)", switch `DM_VK_CUBE_WIDEN`, games 01008DB008C2C000 / 0100ABF008968000, fork:
  no.** It matches this case exactly: a 6-layer cube-compatible probe (there 16x16, here 32x32) sampled through
  a cube view narrowed to `range 0+1`, refused by `vk_tex_view_as`, so the sampler read the dummy and the
  water came out flat black. `grep -rn CUBE_WIDEN nxnative/` in this tree: **no hit** — this fork does not have
  the fix, which is why the refusal fired here. Also searched `--local "cube"` (the phone's own cases: only
  Bayonetta 3's dynamic-resolution collapse, unrelated).
- 2026-11-25 (round 3) GitHub through `tools/upstream_pr.py --query "cube view refused widened layers
  cubemap" --include-issues`: reachable, **nothing found** — so the PR above stays the only upstream answer,
  and the fix belongs in this fork's `gfx_vk_tex.c` (the upstream PR is open, not merged into main).
- 2026-11-25 (round 2) searched this phone's own cases (`kb_search.py --local "resolve incompatible image
  formats"`) and the distilled corpus (`"cross-format resolve channel order blit"`): the only hit is this
  case itself, no other title ever had a refused resolve. GitHub was not searched again: round 1's search for
  this format pair found nothing, and round 2's cause is a gate condition in this fork's own code
  (`gfx_vk_exec_copies.inc`), not an upstream behaviour to port.
- 2026-11-25 searched the offline knowledge base (`kb_search.py`): "black screen" (index),
  `--local` (the phone's own cases: only Bayonetta 3's dynamic-resolution collapse, a
  different symptom), `--docs "black screen but audio plays"`, the whole "Black screen"
  section of runtime-symptoms.md, `--docs --section "Black and missing"` (device-findings),
  "BGRA8 window texture", "resolve texture formats", "texture resolve between incompatible
  image formats". No case covers a resolve refused because source and destination differ in
  channel order. The nearest neighbours are `#194` (a draw with no target skipped — not this:
  `no target 0`), `#146/#393` (an attachment view keeping a block-compressed format) and
  `#530` (a cube view refused → the sampler read the dummy). This gap is not in the
  knowledge base.
- 2026-11-25 searched the upstream on GitHub (`tools/upstream_pr.py`, network reachable):
  "resolve incompatible image formats" + Bayonetta (found nothing on this; the hits were
  Odyssey rendering experiments, Bayonetta 2 water artifacts on M1, internal-resolution
  issues, unrelated), "BGRA8 resolve copy channel swap Vulkan" (nothing), "black screen sound
  on Android Bayonetta window texture" (nothing). No upstream fix exists for this, so the fix
  belongs in this fork's core.

## Timeline
- 2026-11-25 13:11 (round 3, fix phase) the player approved the plan. `vk_tex_view_as`'s cube branch now widens a
  narrowed cube view to its face group behind `DM_VK_CUBE_WIDEN` (default 1) instead of refusing it; the refusal stays for
  images that cannot form a cube view (no `CUBE_COMPATIBLE`, non-square, multi-sample, fewer than six layers) and now prints
  the sample count; `g_cube_narrowed` / `g_cube_widened` are printed as `cube views narrowed N (widened M)` in the replay
  summary. `--only-compile` → 204 sources, 0 failed; `--lib` → `libdmhost.so` linked. The picture is not verified yet: the
  case waits for the player's re-port and run.
- 2026-11-25 13:10 (round 3) the player reports the black screen gone ("画面出来了") and a new symptom: the
  controlled character is entirely black. Checked the 794 s run (`ports/Bayonetta-data/log.prev.txt`; the
  latest `log.txt` is a 105 s run of the same build): one `[RED] [vk] cube view refused: image 32x32x1 layers 6
  cflags 0x18, levels 0+1 range 0+1 type 3; texture nvn target 4 format 0x25 32x32x6` (279.841 s; the same line
  at 29.820 s in the newer run), one sRGB-pick note and one yield watchdog. Everything else healthy.
- 2026-11-25 13:20 (round 3) the refusal decoded from the tree: `cflags 0x18` = MUTABLE_FORMAT |
  CUBE_COMPATIBLE, so the image *is* cube-capable (`gfx_vk_tex.c:248`); target 4 is
  `NVN_TEXTURE_TARGET_2D_ARRAY` (`nvn.h:782`, not the cubemap 8) and format `0x25` is `NVN_FORMAT_RGBA8`
  (`nvn.h:435`); the failing condition is only `nly < 6` at `gfx_vk_tex.c:728`, because the guest narrowed the
  view to one face (`nvnTextureViewSetLayers`, `hle_nvn.c:575`). The NULL view becomes `vk_dummy_view(dim 3)`,
  a zero-cleared cube (`gfx_vk_tex.c:946`, `gfx_vk_exec_descriptors.inc:205`): the probe reads all zeros.
- 2026-11-25 13:26 (round 3) the run's own frame `frame_038947.png` inspected: the character is a flat black
  silhouette with no skin or leather shading on a visible graveyard, while the guns keep their shape and a
  metal sheen and the HUD is intact — one material input lost, not the pipeline.
- 2026-11-25 13:30 (round 3) knowledge base answers: shirai91 **#530** (OPEN) is this exact shape (narrowed cube
  view refused → sampler reads the dummy → flat black) with a `DM_VK_CUBE_WIDEN` switch; this fork has no such
  switch (`grep CUBE_WIDEN nxnative/`: no hit). Fix planned in `gfx_vk_tex.c` (widen to the six faces, default
  on, `DM_VK_CUBE_WIDEN=0` to A/B) plus a `cube views narrowed/widened` counter in the replay summary. No code
  changed; the plan waits for the player's approval.
- 2026-11-25 12:29 case opened: black screen with working audio, build bbc52e6a OK, no
  app-side game profile, starting the black-screen playbook.
- 2026-11-25 12:40 log triage of `ports/Bayonetta-data/log.txt` (228 lines, 22 s run): no
  crash, no movie, two `[RED]` lines only; 599 presents, 249 draws a frame, GPU 2.1 ms p50 —
  the game is running normally with a black picture.
- 2026-11-25 12:50 the window texture is NVN `0x9A` (BGRA8 → VkFormat 44), the guest's own
  targets are RGBA8 (37), and the only refused transfer in the run is a resolve 37 → 44:
  the picture is resolved into the window texture and the resolve is skipped.
- 2026-11-25 13:00 cause written up; fix planned in `gfx_vk_exec_copies.inc` (resolve →
  temporary → blit for equal-texel-layout cross-format pairs) plus a counter so the
  `VKRED_ONCE` becomes a number. Knowledge base and GitHub searched: neither has this case.
  Waiting for the player's approval.
- 2026-11-25 12:37 player confirmed the plan; fix phase. `copy_t2t()`'s cross-format resolve branch now
  converts an equal-texel-size pair with a temporary image + `vkCmdBlitImage` (NEAREST) instead of
  skipping it; the sRGB↔UNORM byte-copy path and the refusal for genuinely impossible pairs are kept;
  `g_resolve_xfmt` / `g_resolve_xfmt_refused` are printed in the replay summary.
- 2026-11-25 12:45 the engine tree compiles and links with the change (204 sources, 0 failed;
  `libdmhost.so` linked the extern counters). The picture itself is not verified — the case waits for the
  player's re-port and run.
- 2026-11-25 12:52 round 2: the player's run after round 1 (61 s, 3599 presents) is still black, and its new
  counter line says why: `texture resolves converted across formats 0 (refused 600)`, then 1200, 1800, 2400,
  3000, 3600 — the change is in the binary (the line prints) but its gate refuses the transfer every frame.
  Line 123 still holds `[RED] … texture resolve between incompatible image formats 37 -> 44 … skipped`.
- 2026-11-25 12:58 the two rejecting gate conditions are named from the evidence: `sf->vk != df->vk` (the log
  prints the pair, `texture formats 37 -> 44`) and `s->samples <= 1` (the RGBA8 targets are 3 710 976 B each =
  1280x720x4 + single-sample UBWC metadata; 4x MSAA would be ~14.7 MB). The two other `[RED]` lines of the run
  are checked and are not this case (sRGB pick note; a main-thread spin that costs CPU, not the picture).
- 2026-11-25 13:04 round-2 change written in `gfx_vk_exec_copies.inc`: the gate no longer refuses a
  single-sample source or a cross-format pair, the channel-order test moved to the image formats, and the
  hand-over is a direct copy/blit from the source image when it is single-sample. `--only-compile` → 204
  sources, 0 failed; `--lib` → `libdmhost.so` linked. Still not verified on the device: the case waits for the
  player's re-port and run, and `local-cases.md` gets its entry only once that run shows a picture.

## Case index row
(the black-screen row below is closed and the player confirmed the picture; the round-3 row is the open one)
```json
{"number": "case-010076F0049A2000-bgraresolve", "title": "fix(vk): hand a cross-format resolve over with a blit instead of skipping it",
 "symptom": "black", "game": "Bayonetta", "ids": "010076F0049A2000",
 "files": ["nxnative/dm/android/gfx_vk_exec_copies.inc", "nxnative/dm/android/gfx_vk_present.c"],
 "summary": "Bayonetta plays audio with a black screen because its whole frame reaches the presented BGRA8 window texture through a resolve from a single-sample RGBA8 target, and copy_t2t's resolve branch refused that pair twice over — its gate demanded equal texture formats (sf->vk == df->vk) and an MSAA source (s->samples > 1) — so the window texture stayed at its zeroed pool memory; the gate now refuses only truly impossible pairs, tests the channel order on the image formats, takes a single-sample source straight from its image (no resolve, no temporary) and hands the frame over with vkCmdCopyImage for the sRGB/UNORM twins or vkCmdBlitImage (NEAREST) for a pure channel-order difference, while the replay summary counts converted and refused cross-format resolves."}
```

```json
{"number": "case-010076F0049A2000-cubewiden", "title": "fix(vk): widen a cube view the game narrowed to one face instead of refusing it",
 "symptom": "black", "game": "Bayonetta", "ids": "010076F0049A2000",
 "files": ["nxnative/dm/android/gfx_vk_tex.c", "nxnative/dm/android/gfx_vk_present.c"],
 "summary": "With the black screen fixed the controlled character still drew as a flat black silhouette in a lit scene because its 32x32x6 cube-compatible RGBA8 environment probe was sampled through a cube view the guest had narrowed to one face (range 0+1), vk_tex_view_as refused a cube view with fewer than six layers and returned NULL, and tex_desc_for bound the zero-cleared dummy cube, so the probe read all zeros; the fix widens the narrowed range to the six faces the shader declares (CUBE 0+6, CUBE_ARRAY rounded up to a multiple of six from the face group that holds it) behind DM_VK_CUBE_WIDEN (default on) and counts narrowed/widened views in the replay summary (upstream #530, DM_VK_CUBE_WIDEN, not in this fork before)."}
```

## Red lines
- Never delete or overwrite the player's data packs or game profiles.
- Game files and keys never go into the case file.
- No code changes without the player's confirmation: the diagnosis phase only writes the plan.
- If a case run for this game is already going, do not start another (say so to the main
  session).
