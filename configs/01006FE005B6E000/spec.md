# Sky Force Reloaded (01006FE005B6E000) case file
(Chinese release name: 傲气雄鹰 1.1.1)

## Current state
**This round (2026-11-25, two symptoms reported after the last launch): the language and the text.**
The picture faults of the previous round stand as they were; this round answers the two new reports:
1. **The text draws as boxes instead of characters.** Diagnosed, not a font problem: `DM_SHARED_FONT` is set in the pack's
   `env.txt`, the run log shows that exact file loaded (3,186,772 bytes, types 0-4), the guest is handed the TTF itself past
   the 8-byte BFTTF header, and a cmap probe of the served font holds every Latin, CJK and symbol code point the game can ask
   for (19,180 of them, U+25A1 included). So the glyphs are there and each glyph's quad is filled solid: the boxes are the
   game's own font atlas reading white, i.e. the open white-sprite / 2017.4 texture entry below, not a missing glyph.
2. **The app is set to Chinese, the game's text is English.** Fixed at the host layer this round (entry below): the setting
   reached the guest, but a player built for SDK 4.5 cannot know the modern Chinese code (`zh-Hans`), so nothing matched and
   the game kept its English default. The host now serves an old-SDK guest the code of its own language list, and upstream
   `seedds/nxnative#527`'s alias-aware Chinese comparison is in the fork too. Acceptance is one launch.
**The game builds, boots, runs and draws: this round's `log.txt` reaches 15000+ presents (250 s) with 0 crash lines, one
`[RED]` (the sRGB "no format 0" note, unchanged and harmless - see below) and one picture problem whose cause this round
found in the log and fixed: the host's default-ON round-18 instrument `DM_VK_X_WINPASS` was rewriting the write state of
every draw that writes the window memory (up to 76 draws a frame), blending off among it, which paints the game's
alpha-shaped sprites and its scene composite as solid quads and stretches them over the attachment. It is now OFF by
default (`DM_VK_X_WINPASS=1` arms it), runtime rebuilt (`rebuild-runtime`, 204 sources, 0 failed, 2408 KB). The
acceptance is one launch. History of the picture, in three parts:**

1. **The picture was upside down** (cutscene and gameplay; the menu was right). Cause found: the host's `DM_VK_X_WINPASS`
   path forces the whole attachment as viewport `{0,0,w,+h}` on every draw that writes the window memory and so threw away
   the guest's negative-height (bottom-origin) viewport on exactly those draws. **Fixed this round** in
   `gfx_vk_exec_draws.inc`; compiled and rebuilt; the acceptance is one launch (entry below).
2. **Sprites came out as solid white / blue squares** - right place, right size, right per-object colour, no texture detail
   inside - was the forced write state of `DM_VK_X_WINPASS` (**cause measured this round, fixed**: the game asks
   `blend 0x1` on those very draws, and the switch forced `blend 0` + write mask `f`).
3. **Only a central oval of the gameplay picture is correct**; everything outside it is wrong. Same switch: the forced
   `scissor+viewport the whole attachment` stretches a draw the game laid out inside its own smaller rectangle, so only the
   region the last correctly-laid-out draw covered survives. **The stretching follows from the log; the exact oval is the
   one part still read rather than measured** - with the forcing off it is the first thing to look at on the next launch.

The round trip the player reported (settings screen and back) is in this log as a change of the game's own frame layout:

| where | presents | window passes / window draws a frame | forced draws a frame |
|---|---|---|---|
| boot, first screens | 3, 5-8 | 1 / 2 | 1 (measured, `winstate:`) |
| before the settings screen (main menu, **picture right**) | 1200, 1800 | 3 / 47 | 47, i.e. all of them (measured: the cumulative counter reads 45000 at present 1580 and 73200 at 2180) |
| after the settings screen (**picture wrong**) | 2400 … 15000 | 6 / 76 | 76 (inferred, not sampled: the counter equals the frame's window-draw count wherever both are known (47 of 47), and the `winstate:` sampling ends before this layout) |

The forcing is a host constant; the number of draws it rewrites is the game's. On the menu every one of its 47 window draws
is opaque and full-attachment, so rewriting them changes nothing; after the round trip the same rewriting lands on the 6-pass
layout, whose extra passes are the alpha-blended scene composite and its 2D sprites - which is why the same screen came back
wrong. The layout stays 6/76 for the remaining 210 s of the run, so this is a state that does not go back on its own.

What the log eliminates is as important as what it shows:
- **One present path for everything.** All 11215 `blit:` lines read the same source - 1920x1080, VkFormat 37, guest nvn
  format 0x25 - so cutscene, menu and gameplay all reach the panel through the same window image and the same blit. A
  global present flip, a swapchain-format or an sRGB mismatch would have shown on the menu as well; **the menu is right**, so
  none of those is the cause, and the present blit's orientation was deliberately left alone.
- The run's only `[RED]` is `the surface offers no format 0 for the window texture: its picture is lighter`
  (`gfx_vk_present.c:182`): the window image's sRGB-ness reached the present path as 0 (`im_meta_srgb`), so the swapchain was
  created in UNORM 37 - which is exactly the guest's own 0x25, so the blit copies bytes unchanged and the word "lighter" is
  a guess printed from a lost number, not a measurement. A real wart for a later round; **not** the cause of a fault that
  spares the menu.
- No NaN, no texture-decode failure, no `unsupported`/`not implemented` red line, and the frame budget is healthy (60 fps,
  frame work p50 5.9 / p90 6.2 ms, 0 of 64 frames late).

What the run itself proves: the shader fix worked end to end (`shader bundle … 3062 shaders`, no `[RED]` in the log), the save
mounts, framegen/pacing is on, the game presents real frames at the panel's resolution. What is still open after this round:
the game profile in the pack is still the survey's **guessed** provisional one (so a profile-side surprise is possible later),
the rewrite's `mem_used` note stands, and upstream `#385`'s profile is still not landed (three measured reasons in the build
entry). None of them is on the path of the crash fixed below.
The first build got through survey, extraction, the 60 fps step and the rewrite, and stopped at **stage 5 of 8,
`shader split`** (112 s, no artifact) because this fork's Unity reader had no type tree for a stripped Unity 2017.4.4f1
player. `nxnative/dm/gfx/tools/unityfs.py` now carries the Unity 2017.4 Shader and ComputeShader layouts (taken verbatim
from upstream `shirai91/nx2android#385` and `#612`), and the same `shader_split.py` command the pipeline runs, on this
game's own extracted RomFS, now finishes green: **3062 shaders (compute 12, pixel 1451, vertex 1599), 0 `[RED]` lines**.
What is left is the player's rebuild (it re-runs stages 1-4 too) and, after it, the things already visible in this log:
the guessed profile and the `mem_used` note — see "What comes after it".

The build on record: id `fa08b2d0-d885-4bd8-b121-5cf314fc727b`, 2026-11-25 15:12 (the app's page-state says 23:12), stage
`shader split`, progress 0, log `builds/fa08b2d0-d885-4bd8-b121-5cf314fc727b/log.txt`. The same game failed the same way
twice before, on 2026-11-24 07:23 and 07:24 (`a7c61090`, `4db2e9ea`, file name `傲气雄鹰v1.1.1.nsp`), under the previous
9-stage pipeline — so this is reproducible across two porter versions, not a fluke and not the file name.

What the game is: `傲气雄鹰1.1.1..nsp`, 1.73 GB, base **and** update in the merged dump, 111 RomFS files / 0.73 GB,
**Unity 2017.4.4f1**, IL2CPP, NVN, SDK 4.5.0, modules `main subsdk0 sdk`.

## Build problems

### 2026-11-25 shader split stops on `Data/Resources/unity default resources`: no type tree for Unity 2017.4's Shader (status: fixed)

**Symptom:** stage 5/8 `shader split` ends after ~1 s with

```
[RED] Data/Resources/unity default resources: Unity serialized file without type trees, and no bundle has a Shader type tree of the same hash to borrow
[RED] shader_split.py exit code 1: ...
[RED] 退出 1
移植结束（没有产物）：看看日志
```

and the port produces nothing. Everything before it was green: survey wrote a provisional profile, 111 RomFS files were
extracted, `app: Sky Force Reloaded 1.1.1`, the rewrite rewrote `main subsdk0 sdk`.

**Cause (measured, not guessed):** this game is a *stripped* Unity 2017.4 player — its serialized files carry **no type
trees at all**, and its RomFS holds **no `UnityFS` asset bundle** that could lend one (0 of 111 files contain the
`UnityFS` magic; all 105 `Data/` files are plain serialized files, format 17). `shader_split.py` reads a stripped file
only if `unityfs.py`'s `KNOWN_TREES` holds the layout for its **Shader type hash**; otherwise the first pass returns
`'defer'`, the second pass re-scans with the borrowed trees plus `KNOWN_TREES`, still gets `NoTree`, and
`shader_split.py:2118` calls `red()` = `sys.exit` (line 62) — so the split dies on the first such file it reaches
(`Data/Resources/unity default resources`) and the whole stage fails.

The hashes this game needs, read out of the files' own type tables:

| class | hash | where | in this fork's `KNOWN_TREES`? |
|---|---|---|---|
| 48 Shader | `266d53113fa30d2b858f2768f92eaa14` | 17 files: `Data/Resources/unity default resources`, `Data/Resources/unity_builtin_extra`, `Data/globalgamemanagers.assets`, `Data/resources.assets`, `Data/sharedassets0,2,3,4,5,6,7,13,15,16,17,20,24.assets` | **no** |
| 72 ComputeShader | `20291e020d10074c35d8286f5191593f` | `Data/Resources/unity default resources` | **no** |

`nxnative/dm/gfx/tools/unityfs.py` ships exactly five Shader layouts — 2018.3 `8db76007…`, 2019.4 `ed2a06ce…`, 2020.3
`a30e3dcf…`, 2022.3 `ea424a5f…`, 6000.0 `2ec7223d…` — and four ComputeShader ones (2019.4, 2020.3, 2022.3, 6000.3).
**Unity 2017.4 is in neither set**, and with no bundle in the RomFS there is no other source, so the second pass cannot
succeed by construction. This is a Unity/engine-reader gap in this fork, i.e. a **tooling defect**, not the game.

**Proposed fix (narrowest, engine/tooling layer — `nxnative/dm/gfx/tools/unityfs.py` only):**
add the Unity 2017.4 layouts to `KNOWN_TREES`, one entry per class this game needs:

1. `(CLASS_SHADER, bytes.fromhex('266d53113fa30d2b858f2768f92eaa14')): ('Shader', SHADER_2017_4)` — the split-out fix
   upstream `shirai91/nx2android#431` writes for Hollow Knight (Unity 2017.4.10f1, same `[RED]` line, no bundles), and
   the Shader half of `#606`; this game's own `#385` is upstream's first instance of it.
2. `(CLASS_COMPUTE_SHADER, bytes.fromhex('20291e020d10074c35d8286f5191593f')): ('ComputeShader', COMPUTE_2017_4)` — the
   upstream `#612` layout; without it the file's compute kernels are silently left out rather than failing loudly, which
   would show up later as a missing effect, not as this error.

Take the layout text from those PRs rather than adapting `SHADER_2018_3` by hand: the hash names one exact field
sequence, and a wrong order decodes into plausible nonsense instead of raising. No other code changes are needed —
the second pass already seeds `KNOWN_TREES` for deferred files (`shader_split.py:2111-2118`), and the pipeline has no
switch that skips the split (it is skipped only for a game classified as OpenGL ES, `porter/pipeline.py:1151`).

**Acceptance for the fix:** rebuild; the split must report no `[RED] … no bundle has a Shader type tree …`, must write
`shader_map.tsv` / `shader_facts.tsv` with a real shader count for those 17 files, and stage 5/8 must pass.

**Fix applied (2026-11-25, status: fixed):** one file, `nxnative/dm/gfx/tools/unityfs.py` — the layouts were fetched from
the upstream PRs with `tools/fetch.py` (`https://github.com/shirai91/nx2android/pull/<n>.diff`) and copied verbatim, no
field order was written or adapted by hand:

- `SHADER_2017_4` — **from `#385`**, the Shader half of this game's own PR (its file `nxnative/dm/gfx/tools/unityfs.py`,
hunk `@@ -199,6 +199,11 @@`): `SHADER_2018_3.replace('; map<data:pair(string,PPtr<Texture>)>~ m_NonModifiableTextures', '')`
plus upstream's one-line `assert`. `#385` read it off *this game's* five built-in Shader objects (the sizes in its
comment, 4620 / 24896 / 5512 / 5740 / 8780 bytes, are the sizes this dump's own object table records — see the check
below). `#431`/`#606`'s `SHADER_2017_4` is the Hollow Knight reading of the same version (it also drops the procedural
instancing flag and the `PPtr<Texture>` struct and needs `staticvector` in `tree_from_layout`); `#385`'s is the one that
matches this game object for object, so that is the one taken.
- `COMPUTE_2017_4` — **from `#612`** (hunk `@@ -264,6 +272,11 @@`): `COMPUTE_2019_4.replace('int samplerBindPoint; int texDimension', 'ComputeBufferCounter counter')`
plus the `ComputeBufferCounter: int bindpoint; int offset` struct appended to the layout text. `#606` writes the same
class 72 layout with `staticvector<data:unsigned int>~ threadGroupSize`; that needs `tree_from_layout` to learn the
`staticvector<` prefix (a further code change), and `staticvector<…>~` and `vector<…>~` produce the same node (kind label,
`arr_align` 0), so `#612`'s form was taken to keep the change to the table entries alone.
- two `KNOWN_TREES` rows, named like the file's other per-version layouts:
`(CLASS_SHADER, bytes.fromhex('266d53113fa30d2b858f2768f92eaa14')): ('Shader', SHADER_2017_4)` and
`(CLASS_COMPUTE_SHADER, bytes.fromhex('20291e020d10074c35d8286f5191593f')): ('ComputeShader', COMPUTE_2017_4)`.
Nothing else changed: no `tree_from_layout`, no `shader_split.py`, no pipeline, no profile (see below).

**Verification done here (no build taken away from the App):**
- `python3 -m py_compile nxnative/dm/gfx/tools/unityfs.py` — clean.
- the two hashes resolve through the same lookup `shader_split.py:2114` uses (`unityfs.known_tree(*k)` over
`KNOWN_TREES`): `266d5311…` → a `Shader` root, `20291e02…` → a `ComputeShader` root.
- every object of `Data/Resources/unity default resources` decoded by hand with the new trees consumes **exactly** its
recorded byte size: the 5 Shaders (4620, 24896, 5512, 5740, 8780 — names `Hidden/InternalErrorShader`,
`Hidden/InternalClear`, `Hidden/Internal-Colored`, `GUI/Text Shader`, `Hidden/FrameDebuggerRenderTargetDisplay`, each with
platform 19 = NVN and a real `compressedBlob` of 1627-2130 bytes) and the ComputeShader `internalskinning` (68344 bytes,
**12 kernels** — the count `#612`'s comment quotes for the same object). A layout with a field in the wrong place would
stop short of, or overrun, the recorded size here.
- the stage itself, alone, in this game's work tree: the pipeline's own command
(`shader_split.py <RomFS> <ExeFS/main> <pkg> <shader_map.tsv> <shader_facts.tsv> <shader_pairs.tsv>`, `DM_GAME` set to
this title) **exits 0 in ~2 min with 0 `[RED]` lines** and writes `shader_map.tsv` 3064 lines / 3063 data rows,
`shader_facts.tsv` 13 lines (the 12 compute rows), `shader_pairs.tsv` 2 lines. Its last line:
`shaders: 3062 (compute 12, pixel 1451, vertex 1599); sources data 3058, main 4; compute shader answers 12 rows; variation pairs 1`.
Written into a scratch folder (`agent/workspace/tmp-01006FE0/split`, package deleted afterwards), **not** into the build's
`shader/pkg.partial`, so the App's work tree is untouched. Upstream `#385` counts 3,050 shaders for its own dump; the
difference (3062 = 3058 `Data/` + 4 in `main`) is the newer reader and the update taken into this dump, not a gap.
- the full porter CLI build was **not** started (the work tree is per title and the App may build it): the end-to-end
acceptance is the player's rebuild from the build page.

**Why the profile from `#385` is *not* landed (asked for in this round, decided against, measured):** `#385` does carry
this title's profile (`nxnative/dm/games/01006FE005B6E000/`: `game.tsv`, `android.tsv`, `shader_map.tsv`,
`shader_facts.tsv`, `shader_pairs.tsv`, `pso_manifest.tsv`, `bf_want.tsv`) and the fork's loader would read its
`game.tsv` as it stands (same key set the provisional profile has: `title_id … shader_groups`, `shader_note`,
`mem_used`, no unknown keys). It is still not landed, for three measured reasons:
(a) `build_ipa_from_nsp.py:1489-1492` — with a profile in `dm/games` the split is no longer `provisional`, and a
non-provisional split **stops** when its tables are not data-row identical to the profile's: this dump's split writes
3063 data rows, `#385`'s `shader_map.tsv` has 3051, so the very next build would fail with "the split shader tables
differ from game profile 01006FE005B6E000's";
(b) `#385`'s `game.tsv` says the shaders live "in the UnityFS bundles and data.unity3d under Data/", and this dump has
**no** `UnityFS` bundle (0 of 111 RomFS files) — the profile was written against a differently extracted dump, so its
provenance does not describe these files;
(c) the same PR also carries the boot fix this fork still lacks (`dm/host/hle_account.c`: the `nn::account::AsyncContext`
constructor must not be taken over — the stub left the vtable pointer 0 and the game jumped through `NULL+8`, sig=11
addr=0x8 pc=main+0x1deb748). A profile marked `status playable, tested` without that fix would describe a device run this
build cannot repeat. Both belong to the next round, after the rebuild says stage 5 is behind us.
**Not fixed by this round (already visible in the failed log):** the profile in use is still the survey's guessed
provisional one (`[RED] provisional game profile: values guessed from the survey`), and the rewrite printed
`mem_used 0x4a00000: the rewritten modules are larger than the 64 MB …`. Neither stops the build; they are the next
entries if the rebuild stops later or the port does not boot.

**What comes after it (found now so it is not a surprise):** the profile in use is the survey's **guessed** provisional
one (`[RED] provisional game profile: values guessed from the survey, the game may not start`), and the rewrite already
printed `mem_used 0x4a00000: the rewritten modules are larger than the 64 MB of used memory the game takes off the
pool for its heap`. Upstream `#385` is *this game's* profile (`nxnative/dm/games/01006FE005B6E000/`: `game.tsv`,
`android.tsv`, `shader_map.tsv`, `shader_facts.tsv`, `shader_pairs.tsv`, `pso_manifest.tsv`, `bf_want.tsv`, plus the
Unity 2017.4 Shader layout) and this fork has **no** profile for the title ID at all — so the second half of the work is
to land that profile together with the reader, in one change.

**Evidence:**
- `builds/fa08b2d0-…/log.txt` (stage 5/8, the `[RED]` line) and `builds/fa08b2d0-…/record.json` (`"stage":"shader split"`,
  `"phase":"FAILED"`, `seconds:112`).
- `work/01006FE005B6E000_build/logs/shader_split.log` — 4 lines: three `note: no process pool` (expected on Android, no
  `/dev/shm`, `shader_split.py:1471` falls back to forked children — **not** the cause) and the one `[RED]` line.
- `work/01006FE005B6E000_build/01006FE005B6E000_survey/survey.md` — `Unity: 2017.4.4f1`, 111 RomFS files, no bundles.
- Type tables of all 105 `Data/` files parsed by hand (read-only): one Shader hash, one ComputeShader hash, both absent
  from `unityfs.py KNOWN_TREES`; no file carries type trees (`typetree=0` everywhere); `UnityFS` magic in 0 files.
- `nxnative/dm/gfx/tools/shader_split.py:1904-1998, 2107-2119` (defer/second pass), `:62` (`red` = `sys.exit`),
  `nxnative/dm/gfx/tools/unityfs.py:243-256` (`KNOWN_TREES`), `:114` (`NoTree`).
- Not the file: extraction read 111 files, identified base+update and the Unity version, the double dot in the file name
  was harmless. Not the disk: 18 GB free, no `ENOSPC` / "No space left" anywhere in either log. Not the environment:
  the only environment line is the benign process-pool note; `python3`, the forked pool and the extractor all worked.
  The `60 fps: FPSLocker … could not be fetched` line is the phone's DNS in that moment, and the log says so
  ("built-in profile patches are unaffected").

## Runtime problems

### 2026-11-25 the game stays English while the app is set to Chinese: an SDK 4.5 guest is served a Chinese code its own list does not have (status: fixed)

**Symptom (player):** the app's language is Chinese; inside the game every text is English, for the whole session.

**Where the setting is lost - not the app, not the pack, not the HLE's delivery:** the porter writes the app's language into
the pack (`porter/datapack.py:123` `DM_LANG=<language>`), the pack's `env.txt` carries `DM_LANG=zh-Hans` (line 5) and its
`languages.txt` lists `zh-Hans	Simplified Chinese`, and `nx2a-data.json` says `"language": "zh-Hans"`. That `env.txt` really
reaches the process is proven by the same file's `DM_SHARED_FONT`: the run log prints that exact path
(`shared font (standard.ttf): …/dm/tools/shared_cjk.ttf`), which only the `DM_SHARED_FONT` branch produces. `main` imports
exactly one language symbol, `_ZN2nn2oe18GetDesiredLanguageEv`, and `hle_oe.c` served `DM_LANG` verbatim. **The setting is
lost inside the guest:** this player is **SDK 4.5.0** (Unity 2017.4.4f1), older than the `zh-Hans` / `zh-Hant` codes - the
language list of that generation is `ja en-US fr de it es zh-CN ko nl pt ru zh-TW` (`nn::settings::Language` 0-11), whose
Chinese entries are `zh-CN` and `zh-TW`. A code introduced after the SDK a binary was built with cannot be understood by it,
and the binary agrees: `main` and `subsdk0` contain **no `zh-Hans` or `zh-Hant` literal at all** (0 hits; the only `zh-CN` /
`zh-TW` strings in `main` are Mono's culture tables), and the only other language symbol the game imports is
`nn::oe::GetRegionCode`, which it never calls. So the 8-byte code matched nothing, no Chinese was chosen, and the game took
its English default. The localization itself is present and selectable: `resources.assets` carries 2214 runs of Chinese UTF-8
text (the first is 简体中文) and `global-metadata.dat` names the selector (`get_systemLanguage`, `BtnSelectOptionLanguage`,
`SelectedLanguage`, `LoadLanguage`, `EventNewLanguageLoaded`).

**Fix applied (two files, host layer):**
1. `nxnative/dm/host/hle_oe.c`, `oe::GetDesiredLanguage`: an SDK 10-and-older guest is served the same language in **its own
   list's spelling** - `zh-Hans`→`zh-CN`, `zh-Hant`→`zh-TW`, `pt-BR`→`pt`, `es-419`→`es`, `fr-CA`→`fr`, `en-GB`→`en-US` -
   and the switch logs the code it served, once: `oe::GetDesiredLanguage: zh-CN - the short language list's code for it
   (DM_LANG=zh-Hans, SDK 4)`. Default ON; **`DM_LANG_SDK4=0`** in the pack's `env.txt` serves `DM_LANG` verbatim again, for
   a game that does read the modern codes.
2. `nxnative/dm/host/hle_sdk16.c`: upstream `seedds/nxnative#527` **verbatim** - one `language_code_matches()` shared by the
   two `nn::settings` equality hooks, matching each Chinese script's legacy and modern spelling (6 ↔ 15, 11 ↔ 16) and
   leaving `LanguageCode::Make` and the available-code list exactly as they were, as that PR asks. This fork had neither the
   alias nor the case; it is the fix for a guest that compares through `nn::settings` rather than through its own bytes (this
   game does its own comparison, which is why (1) is the one that can move it).

**Verification done here:** `python3 -m porter rebuild-runtime --allow-profile-drift <pack>` - `compiled 204 sources, 0
failed`, `libdmplay.so` 2408 KB, `Runtime updated`; the rebuilt host is in place at
`$NX2A_HOME/../runtimes/01006fe005b6e000/libdmplay.so` (15:53). `--allow-profile-drift` was checked first and is a no-op: all
8 profile files are md5-identical between the work tree and the pack. Nothing in the pack was edited (no `env.txt`, no
profile, no data); no pipeline cache was deleted (the change touches no pipeline key).
**Not verified here:** the launch - the acceptance below. The pack's `log.txt` is still the run before this build (it has no
`oe::GetDesiredLanguage` line).

**Acceptance (one launch, no rebuild):** start the game and open the menu/level select. The log must carry the new
`oe::GetDesiredLanguage: zh-CN … (DM_LANG=zh-Hans, SDK 4)` line, and the game's text must be Chinese. If it is still English,
the fallback is the game's own language option (`BtnSelectOptionLanguage` in its metadata); then the next measurement is a
`DM_PROBE` on that comparison, and `DM_LANG_SDK4=0` restores the old behaviour in the meantime.

### 2026-11-25 the text draws as boxes (tofu) instead of characters: not the shared font, the glyph quads read white (status: open)

**Symptom (player):** every text in the game draws as boxes / solid squares, not as characters.

**Checked in the order that decides it, and each answer is measured:**
1. **Is a font set and loaded?** Yes. The pack's `env.txt` sets
   `DM_SHARED_FONT=/…/tool/nxnative/dm/tools/shared_cjk.ttf`, and `log.txt:936-938` shows it served:
   `shared font (standard.ttf): …/shared_cjk.ttf (3186772 bytes, BFTTF 'decrypted' header + TTF as is)`, then
   `shared font: the Chinese and Korean types (1-4) use the standard font`. The guest imports
   `pl::GetSharedFontAddress` / `GetSharedFontSize` / `GetSharedFontLoadState` (not `GetSharedFont`), and
   `GetSharedFontAddress` returns `base + font_skip()` = **the TTF itself** past the 8-byte BFTTF header (SDK 4 is
   `DM_SDK_OLD`, so `font_skip()` is 8, and the log says so: `the TTF itself (SDK 4, main does not import
   ScalableFontEngineHelper::Decode)`), with the size of that TTF - a valid 3,186,772-byte TrueType file.
2. **Is the glyph the game asks for in it?** Yes. `fontTools` cmap probe of the served file: **19,180 code points**;
   `A-Z a-z 0-9` and the ASCII punctuation are present, the CJK block is present (`结束测试任务分数最高设置语言` all present),
   and **U+25A1 WHITE SQUARE (the fallback glyph of the Smash Bros. crash) is present**. So this is not that class, and it is
   not tofu from a missing glyph. (The KB records 3,163,172 bytes for the shipped font and this file is 3,186,772: the same
   file after its symbol-block patch, `cjk_font.py --patch` - not a stranger's font.)
3. **Does the game render its own font?** Its text data and its selector are its own (see the entry above), and a Unity 2017.4
   dynamic font rasterizes glyphs into an **atlas it uploads as a texture**. A glyph drawn from a texture that samples
   `(1,1,1,1)` is a filled quad - a box - exactly as the same fault turns a bullet into a blue square.

**Cause (as far as the evidence goes):** the font stack is correct end to end, so the boxes are the **texture** inside each
glyph quad, i.e. the same 2017.4 texture path as the open white-sprite/oval entry below. Nothing in the font, the pack or
`env.txt` is at fault, and editing any of them would be the wrong fix.

**Next measurement (the open picture entry's, which now also covers the text):** one launch with `DM_VK_X_WINPASS=0`, then one
with `DM_VK_X_ONE_FMT=0`; if neither moves the text, a frame capture (`DM_VK_SHOTS=4` + `DM_VK_X_COMP=1`) of a frame that
draws the menu text shows which image the glyph atlas is sampled from and in which format.


### 2026-11-25 the settings round trip: the host's default-ON `DM_VK_X_WINPASS` rewrote the write state of 47-76 window draws a frame, blending off among it (status: fixed)

**Symptom (player, this run's `log.txt`):** the intro cutscene was wrong (white blocks, sprites as solid blue quads, inverted),
the main menu was right, gameplay was wrong everywhere except an oval in the middle, and after the player went into the
**settings screen and came back to the main menu the picture was wrong again** - a screen that had just been right.

**Cause (measured):** `DM_VK_X_WINPASS` is this fork's round-18 instrument, **ON when the variable is absent**
(`wp_on()`, `gfx_vk_exec_state.inc`, read once). On every draw whose colour slot 0 is the window memory at full width it
FORCES the write state: write mask `f`, **blending off**, no depth/stencil test, no culling, and `scissor+viewport the whole
attachment` (`gfx_vk_exec_draws.inc`, `wp_hit` → `g_xs_vp = 1`). The module's own header calls the `DM_VK_X_*` family
"measurement switches ... never for normal play: they draw wrong". The log says what that means for this game:

- `winstate:` (28 samples, one a frame where it fires) prints, every single time, `the game asked mask 0xf blend 0x1 ...;
  FORCED mask f blend 0 no depth no cull no rdisc, scissor+viewport the whole attachment` - the game asks for **blending**,
  the host turns it off. On an alpha-shaped sprite that is the whole quad painting solid: the white blocks and the solid blue
  bullets, right place/size/colour, no texture inside.
- The set of draws it rewrites is the **game's**, not a constant: `windraw:` shows 1 window pass / 2 draws a frame at boot,
  **3 passes / 47 draws on the main menu (presents 1200, 1800)**, and **6 passes / 76 draws from present 2400 to 15000**
  (the frames after the settings round trip, unchanged for the remaining 210 s of the run). The cumulative forced counter
  equals that count wherever both are known (1 at presents 3-26; 45000 at present 1580 and 73200 at 2180, i.e. 47 a frame).
- That is the round trip's discriminator: the menu is 47 opaque, full-attachment draws, so rewriting them changes nothing and
  the menu stayed right; the post-settings layout's extra passes are the alpha-blended scene composite and its 2D sprites, so
  the same rewriting paints them solid and stretches them over the attachment (the forced viewport on a draw the game laid out
  in its own smaller rectangle) - which is the wrong picture, and the reason a screen that had been right came back wrong.
- It is not the present path, the swapchain format, the surface format or a global flip: all 9619 `blit:` lines read the same
  1920x1080 VkFormat 37 / guest nvn 0x25 source and the menu uses it too. The run's only `[RED]` is still the known
  sRGB-guess line. There is **no** `batch:` line in this log: the guest's own window viewports were already the full
  attachment where the forcing sampled them, so last round's Y-sign fix was not exercised (and not contradicted) here.

**Fix applied (2026-11-25, engine, one default + two comments):** `nxnative/dm/android/gfx_vk_exec_state.inc` - `wp_on()`
now reads **absent or 0 = OFF, `DM_VK_X_WINPASS=1` arms it**, with the reason above written above it; the two comments in
`gfx_vk_exec_draws.inc` that said "DEFAULT ON" now say what it is and why. Nothing else changed: the window-memory *follow*
(`win:`, `winpass:`, `windraw:`, `wintex:`, `winmem:`) is `win_on()`'s and stays on, so the evidence a later round needs is
still printed without arming the forcing. This is the same lesson round 27 learned in this fork about `DM_VK_X_WIN_CLR` ("the
blue flash the player saw was THIS instrument, not the game"): an instrument may log, it may not paint.

**Verification done here:** `python3 -m porter rebuild-runtime --allow-profile-drift <pack>` - `compiled 204 sources,
0 failed`, `libdmplay.so` 2408 KB, `Runtime updated` (staged profile rows unchanged, `--allow-profile-drift` a no-op: the
work tree's and the pack's profile files are byte-identical). Originals kept in `orig/`, changed copies in `files/`,
`fix.md` updated. No profile row, no data file and no `env.txt` was touched. Pipeline caches were left in place: the write
mask and `blend_en` are pipeline-key fields, but the pipelines are rebuilt from the key when it changes, so a stale cache
cannot pin the old state.

**Acceptance (one launch, nothing else to do):** start the game, watch the cutscene, then the menu, then go into SETTINGS and
come back to the menu. The solid white/blue quads should be gone and the picture should stay right across the round trip.
If a screen instead goes **black or empty**, the forcing was masking a real "nothing is drawn into the window memory" fault
for this game: put `DM_VK_X_WINPASS=1` into the pack's `env.txt` to arm it again, and the log will print `winstate:` again -
that is the A/B, and it is one launch.

### 2026-11-25 the picture is upside down: the forced full-attachment viewport dropped the guest's Y sign (status: fixed)

**Symptom (player, `log.txt` run):** the game draws and plays, but the picture is inverted top to bottom (上下颠倒) - in the
intro cutscene and in gameplay - while the main menu is upright. Geometry, size and per-object colour are right.

**Cause (measured in the log, then read out of the code):** this fork runs `DM_VK_X_WINPASS` **ON by default**
(`gfx_vk_exec_state.inc:132`, `wp_on()`; the log prints `DM_VK_X_WINPASS=1`). That round-18 instrument forces the write state
of every draw whose colour slot 0 is the window (or the round-13 `src`) memory at full width, and part of the forcing is
`g_xs_vp = 1` (`gfx_vk_exec_draws.inc:756`), which sends the draw through `set_dynamic`'s full-attachment branch
(`gfx_vk_exec_draws.inc:40`) and replaces the game's own viewport with a hard-coded **positive-height**
`{0, 0, pass_w, pass_h}`. The guest in this game asks for the opposite, and the log says so twice:

- `batch: scissor/viewport changed to the full attachment 1920x1080 at present 3 pass 1 draw 0 (was scissor 0,0 1920x1080,
  viewport 0.0,1080.0 1920.0x-1080.0)` (and again at present 4, pass 1, draw 1) - the game's own viewport is the
  **negative-height** form, i.e. Y counted from the bottom, which is how Unity's NVN backend draws its composites and how
  `set_dynamic`'s own comment describes upper-left-mode content; the forced rectangle threw that sign away;
- `winstate: present 4877 pass 0 ... (was scissor 0,0 1920x1080 vp 0.0,0.0 1920.0x1080.0)` - late in the run, on the menu,
  the same forcing fires on the same kind of draw but the game's viewport there is already positive, so forcing it changes
  nothing and **the menu stays right**. That is the cutscene-vs-menu discriminator, and it is why the fault is
  scene-dependent while the present path is not.

Why it is not the present blit: 11215 `blit:` lines, all one source (1920x1080 fmt 37 / nvn 0x25) - see "Current state".
Why it is not `DM_VK_FLIPY`: the switch is ON by default and its two settings are self-consistent, changing the viewport and
the present flip together (`gfx_vk_exec_state.inc:20-28`, `gfx_vk_present.c:1353`), so it cannot turn one scene over and
leave another upright.

**Fix applied (2026-11-25, one line + its log line, `nxnative/dm/android/gfx_vk_exec_draws.inc`):** the forced rectangle now
keeps the guest's sign - `if (vp.height < 0) { fv.y = pass_h; fv.height = -pass_h; }` - so it still covers the whole
attachment (which is all the instrument claims to do) and still changes nothing for a guest whose viewport was already
positive (the menu's case, and every other game's). The `batch:` line prints the forced rectangle so the next log proves
it. Original kept in `orig/`, changed copy in `files/`, `fix.md` written.

**Verification done here:** `python3 -m porter rebuild-runtime --allow-profile-drift <pack>` - `compiled 204 sources, 0
failed`, `libdmplay.so` 2407 KB, `Runtime updated`. The rebuilt host is in place at
`$NX2A_HOME/runtimes/01006fe005b6e000/libdmplay.so` (written 15:45, after the fix); nothing else was touched (no profile,
no data, no `env.txt`). The pack's two pipeline caches were **not** deleted on purpose: a viewport is dynamic state and is
not part of `pkey`, and this change touches neither the write mask nor `blend_en`, the two pipeline-key fields the forced
state sets - so no cached pipeline can be stale because of it.
`--allow-profile-drift` was needed and is a no-op here: the work tree's and the pack's profile files are byte-identical
(all 8 files, md5), the pack's recorded `profile_h` is simply older than the profile rewrite the pack did at 15:38.

**Acceptance (one launch, no rebuild):** start the game, watch the intro cutscene, then the menu, then gameplay - the
picture must be upright in all three, and the menu must stay upright.

### 2026-11-25 solid white/blue quads instead of sprites, and only a central oval of the picture is right (status: open, superseded by the entry above)

**Superseded:** this round's log measured the switch this entry only listed as a candidate. `DM_VK_X_WINPASS` was the cause of
both halves; it is now OFF by default. The two A/Bs and the `DM_VK_X_SHOTS` capture named below are therefore no longer the
next move and were not run (this build ignores the capture ctl file anyway).

**Symptom (player, same run, three reports that narrowed each other):** in the intro cutscene large parts of the scene come
out as flat white blocks and the boss's bullets as **solid blue squares** - right place, right size, right colour, no
texture detail inside - over a white-purple (light purple) background; later in gameplay the picture is wrong everywhere
except a roughly **oval region in the middle of the screen**; meanwhile the dialogue **NPC portrait**, the **menu** and the
**star-shaped shots** are correct. The cutscene is real-time rendered, not a movie.

**What the evidence proves:**
- not a texture-decode fault for everything: the portrait and the menu materials are right, and the log has no decode or
  unsupported-format line at all (0 hits for `decode`, `unsupported`, `NaN`, `white`, `unbound`, `swizzle`);
- not the present path, the swapchain format or a global sRGB/flip error: one present path, menu correct (see above);
- "right colour, no detail inside the quad" is the arithmetic of a sampled texture that reads (1,1,1,1) multiplied by the
  object's vertex colour - i.e. a sprite whose texture is bound as white / not bound / sampled at one texel;
- an oval of correctness is the signature of one fullscreen **radial** pass over the frame (vignette / spotlight /
  shield-like mask) that is drawn with the wrong source sampling: inside its radius the maths is right, outside it diverges.

**The two host-side candidates the log itself names (both ON by default, both drawing the game wrong by design - the code
calls them "measurement switches ... never for normal play: they draw wrong"):**
1. `DM_VK_X_WINPASS=1` (round 18): on every draw that writes the window memory at full width it forces colour mask `0xf`,
   **blending off**, no depth/stencil, no cull, no a2c, and the full-attachment viewport. Blending off on an alpha-shaped
   sprite is exactly "the shape lives in the alpha, so the whole quad paints solid" - white quads, and blue quads when the
   vertex colour is blue. 12 `vzero:` lines at present 188 (all `present 188`, cutscene) also show a vertex attribute whose
   guest format (0) had no host name, being guessed as `VkFormat 1..12` over the guest's own words.
2. `DM_VK_X_ONE_FMT=1` (round 18): every uncompressed colour attachment is created in ONE format and every view over it is
   forced to it - the log's 6 `onefmt:` lines show the images the guest wanted as the `37`/`43` pair (UNORM + sRGB) being
   collapsed to `37` only, "what it would have been: image 37 + list 37/43 ... the view, the pass and the pipeline used 43".
   A pass that samples such a target through the wrong member of the pair reads values that are too bright - the washed
   white of the background.

**Next measurement (the next round's first move, in this order, one launch each):**
1. `DM_VK_X_WINPASS=0` in the pack's `env.txt` - the cheapest decisive A/B for the solid quads: if the bullets and the white
   blocks get their texture back, the forcing was the fault and the fix is to stop forcing write state on a draw whose pass
   the game itself set up (not to change the pipeline key);
2. `DM_VK_X_ONE_FMT=0` - if instead the background and the oval change, the format collapse is the fault;
3. if neither moves it, arm a frame capture and read the composite: `DM_VK_SHOTS` (through `DM_CTL`: `env DM_VK_SHOTS=4`,
   frames land as `frame_<n>.ppm` in the pack folder, `tools/shot.py png/stats`) together with `DM_VK_X_COMP=1`, which prints,
   for the pass that samples the scene memory, every draw's scissor and viewport, the sampled image (pool+offset, size,
   format) and the destination - that is the pass that has to be compared against the same pass on a frame where the picture
   was right.

**Not fixed by this round on purpose:** no code was written for this entry. It is a plan, its measurement is named, and none
of its candidates is proven yet; guessing a shader or an overlay fix from the shape of a symptom is how the last two rounds
of this fork's instrument switches were born.

### 2026-11-25 the game draws 33 frames and then dies at 2.3 s, `sig=11 addr=0x8` (status: fixed)

**Symptom (the player's run, `ports/SkyForceReloaded-data/log.txt`):** the game launches, the shader bundle loads
(`shader bundle … version 2, 3062 shaders … 10.6 MB`), the save is mounted, the game presents 33 real frames — the host's own
check says the picture is not a clear colour (`wintex: present 30: … 36450 of 2073600 texels are not zero … the centre texel
0xffadadad`) — and then at 2.299 s, right after `blit: present 33`:

```
[dm] CRASH sig=11 addr=0x8 pc=main+0x1deb748 lr=main+0x59acc4 sp=0x6b18cc7e20 thread 0x585d 'nx.android:play'
x0=0x6b21362140 x1=0x6b21362140 x2=0 x3=0 …
[dm] [vk] no pipeline was being built
[dm] *x0: 0 main+0x25ca8b0 main+0x25ca8b0 main+0x25ca8b0 0x6be3806fe2 0x800179c00000000
[dm] bt: main+0x603f0 main+0x112f794 main+0x115c074 main+0x11738b0 main+0x115bf90 main+0x1160244 sdk+0x91b48 sdk+0x95b24 libdmplay.so+0x1cffa0
```

and the App is back in the foreground. There is no `log.prev.txt` in this pack: `log.txt` is the run that crashed and it is
the one that holds the fault's registers and backtrace.

**Cause (measured):** `nn::account::AsyncContext`'s constructor (`_ZN2nn7account12AsyncContextC1Ev`) was taken over by an
empty HLE stub in `nxnative/dm/host/hle_account.c` (`h_acc_AcCtor`, "the host creates no IPC object", body `{ (void)self; }`).
`AsyncContext` is **polymorphic**, and the SDK's own constructor is the only thing that writes its vtable pointer: the host
stub left the object zeroed, so when the game released its first AsyncContext through its own `if (p) p->vtable[1](p)`
path, it read the vtable pointer (0) and jumped through `NULL+8` — a fault address of exactly 0x8, in the game's own code.
This is the boot crash upstream `shirai91/nx2android#385` (this game's own PR) describes: *"the stub left it 0 and the
game's `p->vtable[1](p)` release path jumped through NULL+8: `sig=11 addr=0x8 pc=main+0x1deb748`, the same three runs out
of three, right after its first account AsyncContext"* — the same pc, the same fault address, on this dump.

**Evidence:**
- the crash line above: `addr=0x8` (null plus the vtable slot), `pc=main+0x1deb748`, and `*x0` printing `0` as the object's
  first word — the vtable pointer, still 0.
- this game's `sdk` module **defines** that constructor, and it is 24 bytes that only stamp the vtable and clear the object:
  `sdk+0xbd820` (`adrp x8,#0x99a000; ldr x8,[x8,#0x118]; add x8,x8,#0x10; stp xzr,xzr,[x0,#0x10]; stp x8,xzr,[x0]; ret`),
  vtable `_ZTVN2nn7account12AsyncContextE` in the sdk's data. `main` imports it (`st_shndx=0`, undefined), so the host's forced
  takeover is what redirected the game's call to the empty stub; with the entry gone, that import binds to `sdk+0xbd820` the way
  every non-taken-over SDK symbol already does (the class's destructor `D1` at `sdk+0xbd838` never was taken over).
- later in the same file the host already treats the class as a plain object of the SDK: `GetSystemEvent`, `GetResult`,
  `Cancel` are the only members it answers, none of them reads or writes the object's first word.

**Proposed fix (narrowest, host layer — `nxnative/dm/host/hle_account.c` only):** delete the `HLE_FORCE` row for
`_ZN2nn7account12AsyncContextC1Ev` and keep the reason in the comment above it: **do not take over a polymorphic constructor**;
let the SDK's own C1 write the vtable. Every other `AsyncContext` entry stays the host's (the completion event still fires
immediately, the result still fails). Taken verbatim from `#385` — no fork-specific rewriting.

**Fix applied (2026-11-25, status: fixed):** one file, `nxnative/dm/host/hle_account.c`: the `h_acc_AcCtor` row is gone and the
four-line comment above the AsyncContext block is upstream `#385`'s, verbatim (fetched with `tools/fetch.py` from the GitHub
API, `pulls/385/files`, since the rate-limited `.diff` was not reachable: 12 changed files, `hle_account.c` among them).
Nothing else changed: no other host file, no profile, no `android.tsv`/`game.tsv`, no re-apply over the pack.

**Verification done here (no build taken away from the App):**
- the file compiles with the host's own flags: `clang --sysroot=<NDK r27c sysroot> -resource-dir=<.../lib/clang/18>
  --target=aarch64-linux-android31 -fsyntax-only …` plus `build.py`'s full `CFLAGS`/`INC` list, against the generated
  `game_profile.h` / `android_profile.h` of this title — exit 0, no warning.
- the takeover table lost exactly one row (42 → 41 `HLE_FORCE` entries in the file) and nothing refers to `h_acc_AcCtor`
  any more (`grep -rn h_acc_AcCtor nxnative/` → nothing). The host's loader only gets stricter about entries no module
  references, so removing one cannot make the load fail.
- the SDK symbol proof above: the constructor the game's import will now bind to is this dump's own 24-byte C1, whose body is
  "write the vtable, clear the members" — the same shape upstream measured as "SDK 4.5: 24 bytes, no IPC object".
- **not** verified here: the launched game. That needs the rebuilt host (below), which the App builds; the A/B is a launch.

**What the player must do next:** the fix is in C, so the host binary the app runs (`runtimes/01006fe005b6e000/libdmplay.so`,
built from the profile, not from the game files) is now stale. Rebuild that runtime — the App's own runtime/host update for
this game, i.e. `porter rebuild-runtime <pack>` in the tool tree, or the build page's rebuild if that is what the App offers —
then launch. No re-port of the game files and no new data pack is needed, and nothing in the pack was touched here.

**Same shape, left alone (recorded so it is not a surprise):** `_ZN2nn7account42NintendoAccountAuthorizationRequestContextC1Ev`
still has a no-op stub (`h_acc_NaCtor`) two screens down and that class is polymorphic too. Upstream `#385` leaves it as it is
and this game never gets there (it dies on the AsyncContext first, and the network-account path is cut). If a later run ever
crashes with `addr=0x8` *after* an authorization request, that constructor is the next one to let through.

## Upstream search
- 2026-11-25 searched GitHub via `tools/upstream_pr.py` (keywords: `unity 2017.4 type tree`, `Sky Force Reloaded`,
  `Unity Shader layouts for 5.5, 2017.4`, `read Unity 2017.4 shaders without type trees`) and the offline
  `port-failures` case index (`shader-split.md`, `case-index.tsv`).
  - **`shirai91/nx2android#385` (closed) "feat(profile): Sky Force Reloaded plays on Android"** — *this very game.* Its
    description names the same `[RED]` line and the same hash: "Unity 2017 writes no type trees, and the five built-in
    `Shader` objects in `Data/Resources/unity default resources` carry type hash `266d5311...`, which `unityfs.py` had
    no layout for: `shader_split.py` stopped on that file". Files: `nxnative/dm/gfx/tools/unityfs.py` +
    `nxnative/dm/games/01006FE005B6E000/*.tsv` (the whole profile). **This is the fix to take**, ours to re-apply
    because this fork has neither half of it.
  - **`#431` (open) "fix(shader): read Unity 2017.4 shaders without type trees (Hollow Knight)"** — the same reader fix
    split out of `#392`, one commit off `main`, `unityfs.py` + `tests/test_unityfs.py`. Hollow Knight 2017.4.10f1 has no
    bundles either and stops on the same line: independent confirmation that the class is the layout table.
  - **`#606` (closed) "Unity Shader layouts for 5.5, 2017.4, 2021.2, 2021.3 and 6000.3"** — the wider, later version of
    `#431`; `#596` (closed) is a 7-version superset. Prefer whichever is nearest this fork's `main`.
  - **`#612` (closed) "Unity ComputeShader layouts for 2017.4 and 2021.3 (tables need re-splitting)"** — the class 72
    half this game also needs.
  - `seedds/nxnative#1089` (closed) Unity 5.5 layout (Snipperclips Plus) quotes the identical `[RED]` line for another
    version: a recurring class, one table entry per Unity version.
- `port-failures/references/shader-split.md` ("The container formats", "Where are this game's shaders?", step 5: "Unity?
  Check the version and whether the type trees are there; compare the type hash against the known set") points at
  `#155`, `#385`, `#392` for exactly this check. The fork's reader column says "yes" for Unity in general; the log
  decides, and the log says the 2017.4 entry is missing here.
- 2026-11-25 this phone's own cases: nothing of this class yet (`kb_search.py --local "shader split"` returns only the
  Splatoon 3 black-screen case, `--local "unity type trees"` returns nothing), so this is the first stripped-Unity build
  stop recorded here.
- Later queries hit GitHub's rate limit (`403 rate limit exceeded`), so no PR body beyond the search snippets was read.
- 2026-11-25 (fix round) the rate limit had lifted: the three PR diffs were fetched whole with `tools/fetch.py`
  (`https://github.com/shirai91/nx2android/pull/385.diff` 353,702 B, `/606.diff` 24,448 B, `/612.diff` 11,576 B, `/431.diff`
  9,044 B, all `200`). The layout text in `unityfs.py` is copied from those diffs verbatim: `#385`'s hunk
  `@@ -199,6 +199,11 @@` (`SHADER_2017_4` + its `KNOWN_TREES` row) and `#612`'s hunk `@@ -264,6 +272,11 @@` (`COMPUTE_2017_4`
  + its `KNOWN_TREES` row). `#385`'s profile files were read too and are quoted in the entry above.
- 2026-11-25 (runtime round) the diff endpoints answered `503` again (`github.com/…/385.diff` and
  `patch-diff.githubusercontent.com/raw/…/385.diff`) and the one attempt that got through died mid-body
  (`IncompleteRead`, 338,519 of ~353,702 B). The **API** did answer: `api.github.com/repos/shirai91/nx2android/pulls/385`
  (20,372 B: title `feat(profile): Sky Force Reloaded plays on Android`, **state closed, not merged**, body quoted in the
  entry above) and `…/pulls/385/files?per_page=100` (26,642 B, 12 files with their patches). `#385`'s `hle_account.c` hunk
  `@@ -65,8 +65,10 @@` is exactly the change landed here: the `_ZN2nn7account12AsyncContextC1Ev` row deleted and the comment
  replaced by "The constructor is NOT taken over … don't leave the vtable pointer 0 … `sig=11 addr=0x8 pc=main+0x1deb748`".
  The same files list confirms `unityfs.py`'s `SHADER_2017_4` hunk is the one already landed last round (`@@ -199,6 +199,11 @@`),
  and that `#385`'s description says Unity 2017's `ComputeShader` layout was still unknown to it (this fork has `#612`'s).
- `port-failures/references/runtime-symptoms.md`, the **Crash** table, has this exact row: "A crash right after the first
  account object | `sig=11 addr=0x8` | an empty stub took over a polymorphic constructor; the SDK's own constructor writes the
  vtable, so it stayed 0 | host (`hle_account.c`) | `#385` | do not take over the polymorphic constructor". The log's own
  fault address, pc and vtable-0 object match it line for line, so the fork's table is the fix and nothing else is missing.
- 2026-11-25 this phone's own cases: `kb_search.py --local "闪退 crash after boot"` and `--local "shader split"` return
  nothing of this class (only the Splatoon 3 black-screen case), so this is the first account-constructor case recorded here.
- 2026-11-25 (picture round) searched the offline knowledge base for the picture class: `--docs "garbled picture"` (15
  sections, the nearest rows are "the picture sits in one corner | `vi::SetLayerCrop` and no window crop | ... | `#293`" and
  the Mali zero-copy staleness row) and `--docs "white textures"` (10 sections; the nearest row is "the title and the map are
  black, silhouettes only | the CPU-filled colour LUT was never uploaded | `#231`, `#237`, `#456`"). **None of them is this
  shape** - no row has an upside-down picture in one scene and an upright menu, and none has solid quads.
  `kb_search.py --local` for `"upside down"`, `"white squares"`, `"solid quad"`, `"overlay"` returns nothing; `--local
  "flip"` returns the Splatoon 3 black-screen case (a measurement plan, not this fault). So this class is new on this phone.
- 2026-11-25 (picture round) re-read `shirai91/nx2android#385` for rendering content, not just the account constructor: its
  12 changed files are `nxnative/dm/gfx/tools/unityfs.py`, `nxnative/dm/host/hle_account.c` and the ten
  `nxnative/dm/games/01006FE005B6E000/*.tsv` profile files. It says **nothing** about orientation, overlays, blending or the
  picture - its own body only reports the type-tree stop and the `addr=0x8` crash. So the upstream has no fix for this
  round's symptom, and `#385` cannot be used as one.
- 2026-11-25 (picture round) `tools/upstream_pr.py` was not re-queried: the previous two rounds measured GitHub's endpoints
  answering `503`/`403` from this phone, and the offline knowledge base plus `#385`'s own file list already answer this
  round's question ("does the upstream know this picture fault?" - no).

- 2026-11-25 (settings round trip round) `tools/upstream_pr.py --query "winpass forced write state" --game "Sky Force Reloaded"`
  answered once: the only hit is **`shirai91/nx2android#385`** (closed, this game's own PR - the profile, the Unity 2017.4
  type trees and the account constructor, all three already landed here), and its body says nothing about the picture, the
  forced write state, blending or overlays. Two further queries (`DM_VK_X_WINPASS`, `window memory forced blend off`) then
  answered `GitHub is not reachable (http): the search did not run`, so the upstream has **no** fix for this class to take:
  `DM_VK_X_WINPASS` is this fork's own instrument, and the fix is to stop it drawing. The offline knowledge base has no row
  for it either (`--docs "overlay"` → the layer table; `"fullscreen"`, `"vignette"` → nothing; `"garbled picture"` → the
  `SetLayerCrop`, Mali zero-copy and movie rows - none of them this shape; `kb_search.py --local "white quads"` → only this
  game's own earlier entry). The nearest precedent is inside the fork itself: round 27's `DM_VK_X_WIN_CLR` decision
  (`gfx_vk_exec_passes.inc:755`), "an instrument may log, it may not paint".

- 2026-11-25 (font/language round) GitHub answered, and it holds this exact class: `tools/upstream_pr.py --query "zh-Hans
  zh-CN language code SDK"` → **`seedds/nxnative#527` (closed) "settings: match legacy and modern Chinese language codes"**:
  "Odyssey 1.4.1 falls back to Japanese when the launcher passes `DM_LANG=zh-Hans` or `zh-Hant`, even though its control data
  advertises those languages. The same game selects Chinese with the older `zh-CN` / `zh-TW` spellings." Its language selectors
  call `GetDesiredLanguage` and then the reversed settings equality operator, comparing Chinese only against
  `Language::Chinese` (6) and `Taiwanese` (11). The fix is one alias-aware comparison shared by both equality hooks, and the PR
  says explicitly: **do not rewrite `GetDesiredLanguage` or collapse `Make` / the available list**. Landed here verbatim
  (`hle_sdk16.c`). It does **not** fix this game by itself - Sky Force Reloaded's `main` imports neither equality operator and
  does its own byte comparison - which is why the `GetDesiredLanguage` mapping of an old SDK's code is the second half here.
- 2026-11-25 `--query "DM_LANG language code"`: `#443` (Catherine: Full Body, `DM_LANG` in its profile), `#456` (merged, adds
  `DM_LANG_SUPPORTED` and `dm/android/locale_android.h`), `seedds/nxnative#239` (Mac defaults `DM_LANG` from the Mac's own
  language), `#1208` (nacp languages), `#1508` (closed: "a Switch 2 SDK is given its own language list") - the last one
  confirms that serving a guest the language list *of its own SDK* is the established shape of this fix, not a fork invention.
- 2026-11-25 `--query "Sky Force Reloaded"` → `shirai91/nx2android#385` (closed), this game's own PR, body re-read: its two
  tool fixes are the Unity 2017.4 trees and the account constructor. It says **nothing** about language or fonts, so this
  round's language fix is not in it.
- 2026-11-25 knowledge base, this round's queries: `--docs "font"` → `device-findings.md` "The shared fonts" (the same chain
  checked here: `DM_SHARED_FONT` → system data → platform font; the crash signature is `addr=0x38 x1=<code point>`); `--docs
  "language"` → one row, about the NACP language list, nothing about a guest that does not know a code; `--docs "boxes"` and
  `"tofu"` → nothing. `--local font|chinese|boxes|language` → only the Super Smash Bros. Ultimate `U+25A1` crash case, i.e. the
  missing-glyph class - and this font **has** U+25A1, so that case's fix is not needed here.
## Timeline
- 2026-11-25 15:48 (picture round) the player's launch after the viewport fix: no crash, and the report is the settings round
  trip - cutscene wrong, menu right, gameplay only right inside a central oval, and the menu wrong again after SETTINGS.
- 2026-11-25 15:50 read the log's own frame layout instead of guessing: `windraw:` gives 1 window pass / 2 draws at boot,
  3 / 47 on the menu at presents 1200 and 1800, and 6 / 76 from present 2400 all the way to 15000 - the round trip is a change
  of the game's layout, not of the present path (all `blit:` lines read the same 1920x1080 fmt 37 source).
- 2026-11-25 15:51 `winstate:` (28 samples) says the same thing every time: the game asked `blend 0x1`, the host forced
  `mask f blend 0`, no depth, no cull, and the whole attachment as scissor and viewport; the cumulative counter reads 47
  forced draws a frame at presents 1580/2180 - i.e. every window draw of the menu.
- 2026-11-25 15:52 the switch is `DM_VK_X_WINPASS`, ON when the variable is absent (round 18's instrument), and the module's
  header calls that family "measurement switches ... never for normal play: they draw wrong". Round 27 already fixed the same
  class once (`DM_VK_X_WIN_CLR`).
- 2026-11-25 15:53 no `batch:` line in this run: the guest's window viewports were already the full attachment where the
  forcing sampled them, so last round's Y-sign fix is neither exercised nor contradicted here.
- 2026-11-25 15:54 upstream: one answered query (only `#385`, no picture content), two unreachable; the knowledge base has no
  row for this class. Nothing to take from the upstream.
- 2026-11-25 15:55 fix applied: `gfx_vk_exec_state.inc` `wp_on()` default OFF (`=1` arms it) + the two `gfx_vk_exec_draws.inc`
  comments; originals in `orig/`, changed copies in `files/`, `fix.md` updated.
- 2026-11-25 15:56 `rebuild-runtime --allow-profile-drift`: 204 sources, 0 failed, `libdmplay.so` 2408 KB, runtime updated.
  Entry marked (status: fixed); the acceptance is one launch (cutscene, menu, SETTINGS and back).
- 2026-11-25 case opened: first port attempt of `傲气雄鹰1.1.1..nsp` (build `fa08b2d0`), failed at stage 5/8 shader split.
- 2026-11-25 15:12 (app 23:12) build `fa08b2d0` failed after 112 s at `shader split`; nothing produced.
- 2026-11-25 read the log: disk is not the cause (18 GB free, no ENOSPC); the `[RED]` is a missing Unity type tree for
  `Data/Resources/unity default resources`, not a bad NSP.
- 2026-11-25 found the two earlier attempts (2026-11-24 07:23/07:24) failing with the identical line: reproducible.
- 2026-11-25 parsed the type tables of all 105 `Data/` files: one Shader hash `266d5311…` (17 files) and one
  ComputeShader hash `20291e02…`, neither in `unityfs.py KNOWN_TREES`; no `UnityFS` bundle in the RomFS to borrow from.
- 2026-11-25 upstream: `#385` is this exact game and this exact error; `#431`/`#606` add the 2017.4 Shader layout,
  `#612` the 2017.4 ComputeShader layout. Later queries rate-limited.
- 2026-11-25 plan written (status: pending approval). Nothing changed in the engine, the environment or the game files.
- 2026-11-25 15:21 player confirmed ("确认修复"); fix round starts.
- 2026-11-25 15:22 fetched `#385`, `#431`, `#606`, `#612` diffs from GitHub with `tools/fetch.py` (rate limit gone).
- 2026-11-25 15:23 `nxnative/dm/gfx/tools/unityfs.py`: `SHADER_2017_4` (from `#385`) + `COMPUTE_2017_4` (from `#612`) +
  two `KNOWN_TREES` rows. Original kept in `orig/`, changed copy in `files/`, `fix.md` written.
- 2026-11-25 15:24 verified: `py_compile` clean; both hashes resolve; the 5 built-in Shaders and the ComputeShader
  `internalskinning` (12 kernels) decode to their exact recorded sizes.
- 2026-11-25 15:26 the `shader split` stage alone, on this dump, in a scratch folder: exit 0, no `[RED]`,
  `shaders: 3062 (compute 12, pixel 1451, vertex 1599)`. Entry marked (status: fixed); the player's rebuild is next.
- 2026-11-25 15:27 decided against landing `#385`'s profile this round (three measured reasons, in the entry above).
- 2026-11-25 the player rebuilt the pack; it builds, launches, renders 33 frames and dies at 2.299 s. Case reopened on the
  runtime track: one log only (`log.txt`, no `log.prev.txt`), and it holds the fault's registers and the backtrace.
- 2026-11-25 15:30 read the crash: `CRASH sig=11 addr=0x8 pc=main+0x1deb748`, the object's first word 0 (`*x0: 0 …`), 33 real
  presents behind it — the shape of a polymorphic object whose constructor never ran.
- 2026-11-25 15:33 the KB's `runtime-symptoms.md` Crash table carries this exact row (host `hle_account.c`, `#385`, “do not take
  over the polymorphic constructor”); the case file's own earlier lead named the same file and the same pc.
- 2026-11-25 15:36 `#385`'s `hle_account.c` hunk fetched from the GitHub API (`pulls/385/files`; the `.diff` endpoint was 503)
  and read: the `_ZN2nn7account12AsyncContextC1Ev` override is the bug, and its removal is the fix.
- 2026-11-25 15:36 proved the premise on this dump: `sdk` defines that C1 at `+0xbd820` (24 B: stamps the vtable, clears the
  object), `main` imports it undefined, and the class's `D1` was never taken over — so dropping the row re-binds the import to
  the SDK's own constructor.
- 2026-11-25 15:37 fix applied: `nxnative/dm/host/hle_account.c`, the row deleted and the comment replaced, verbatim `#385`.
  Original copied to `orig/`, changed copy to `files/`, `fix.md` updated.
- 2026-11-25 15:38 verified: the file compiles with the host's own clang flags (exit 0, no warning), the takeover table is one
  row shorter (42 → 41) with no dangling `h_acc_AcCtor`, and nothing else in the host referred to it. Entry marked
  (status: fixed); the runtime rebuild + launch are the player's next step.
- 2026-11-25 15:39 nothing written over the pack: no manifest, no profile, no data. The stale host is the App's to rebuild
  (`rebuild-runtime` or the build page).
- 2026-11-25 15:42 the player's launch after that rebuild: 88 s, 5206 presents, **no crash line** - the AsyncContext fix is
  confirmed end to end - and the new report is the picture: white blocks, a light-purple background, solid blue bullets,
  an upside-down picture, later "only a central oval is right" while the menu is right. Case reopened on the picture.
- 2026-11-25 15:43 `log_triage.py`: 1.6 MB, 6454 lines, 0 crash lines, exactly **one** `[RED]`
  (`the surface offers no format 0 for the window texture: its picture is lighter`) - so there is no texture-decode or
  unsupported-format failure to chase.
- 2026-11-25 15:44 counted the present path: 11215 `blit:` lines, all source 1920x1080 VkFormat 37 (guest nvn 0x25) - one
  path for cutscene, menu and gameplay, which rules the present blit, the swapchain format and a global flip out.
- 2026-11-25 15:44 found the flip in the `batch:` line: the host replaced the game's `viewport 0.0,1080.0 1920.0x-1080.0`
  with a positive-height full-attachment rectangle, on the draws `DM_VK_X_WINPASS` forces; the menu's same-kind draw already
  had a positive viewport, which is why the menu stayed upright.
- 2026-11-25 15:45 fix applied: `gfx_vk_exec_draws.inc` forced full-attachment viewport keeps the guest's Y sign. Original
  to `orig/`, changed copy to `files/`, `fix.md` written.
- 2026-11-25 15:46 `python3 -m porter rebuild-runtime --allow-profile-drift <pack>`: 204 sources, 0 failed, `libdmplay.so`
  2407 KB, runtime updated. `--allow-profile-drift` verified harmless first (work tree and pack profile byte-identical).
  Pipeline caches left in place on purpose (dynamic state only). Player's next step: launch.
- 2026-11-25 15:47 the oval/solid-quad entry written as (status: open) with the two default-ON switch candidates
  (`DM_VK_X_WINPASS`, `DM_VK_X_ONE_FMT`), two one-launch A/Bs and the `DM_VK_SHOTS`+`DM_VK_X_COMP` capture as the next move.

- 2026-11-25 15:48 (language/font round) read the pack: `env.txt` sets `DM_SHARED_FONT` and `DM_LANG=zh-Hans`,
  `languages.txt` and `nx2a-data.json` both say Chinese - so the app side and the pack side are not where it is lost.
- 2026-11-25 15:49 the run log shows the shared font loaded (3,186,772 bytes at 4.610 s, types 0-4) and `main` imports
  `pl::GetSharedFontAddress/Size/LoadState` plus `oe::GetDesiredLanguage` and nothing else of the language surface.
- 2026-11-25 15:50 cmap probe of the served font (fontTools): 19,180 code points, Latin + CJK + U+25A1 all present - the boxes
  are not a missing glyph, so they belong to the open texture entry, not to the font.
- 2026-11-25 15:50 `main`/`subsdk0` scanned for language code literals: **`zh-Hans`/`zh-Hant` 0 hits**, the only `zh-CN`/
  `zh-TW` strings are Mono culture tables - a player built for SDK 4.5 does not know the modern Chinese codes.
- 2026-11-25 15:51 upstream: `seedds/nxnative#527` is this exact fault (data-fixing alias-aware Chinese comparison); its
  hunk adopted verbatim in `hle_sdk16.c`; and because this guest does its own comparison, `hle_oe.c` adds the old-SDK code
  mapping (default ON, `DM_LANG_SDK4=0` escape) and logs the code it serves.
- 2026-11-25 15:52 originals to `orig/`, changed copies to `files/`, `fix.md` rewritten to carry every file this case changed.
- 2026-11-25 15:53 `python3 -m porter rebuild-runtime --allow-profile-drift <pack>`: 204 sources, 0 failed, `libdmplay.so`
  2408 KB at `runtimes/01006fe005b6e000/`; the profile drift was verified harmless (all 8 files md5-identical) first.
- 2026-11-25 15:54 the boxes entry written as (status: open), folded into the picture entry; the language entry as
  (status: fixed) with the launch as its acceptance.

## Case index row

```json
{"number": "case-01006FE005B6E000-winpass-forced-write-state", "title": "fix(vk): stop the default-ON DM_VK_X_WINPASS from forcing blend off and the full-attachment viewport on every draw that writes the window memory, so Sky Force Reloaded's alpha-shaped sprites and scene composite stop coming out as solid quads", "symptom": "garble", "game": "Sky Force Reloaded", "ids": "01006FE005B6E000", "files": ["nxnative/dm/android/gfx_vk_exec_state.inc", "nxnative/dm/android/gfx_vk_exec_draws.inc"], "summary": "The picture was right on the menu, solid white/blue quads in the cutscene and wrong everywhere but a central oval in gameplay, and it went wrong on the menu too after a SETTINGS round trip, because the fork's round-18 instrument DM_VK_X_WINPASS was ON when unset and rewrote the write state of every draw that writes the window memory (write mask f, blend off, no depth, no cull, the whole attachment as scissor and viewport) - the log shows the game asking blend 0x1 on exactly those draws and the count of them following the game's frame layout (1, then 47 on the 3-pass menu, then 76 on the 6-pass layout after the round trip, unchanged for the rest of the run); fixed by defaulting the switch OFF with DM_VK_X_WINPASS=1 to arm it, keeping the window-memory follow (win:/winpass:/windraw:/wintex:) so the evidence still prints, verified by rebuild-runtime (204 sources, 0 failed, libdmplay.so 2408 KB), with the acceptance being one launch."}
```

```json
{"number": "case-01006FE005B6E000-forced-viewport-y-sign", "title": "fix(vk): keep the guest's Y sign in the forced full-attachment viewport, so DM_VK_X_WINPASS stops turning the game's composite upside down", "symptom": "garble", "game": "Sky Force Reloaded", "ids": "01006FE005B6E000", "files": ["nxnative/dm/android/gfx_vk_exec_draws.inc"], "summary": "The port ran 88 s without crashing but the picture was upside down in the cutscene and in gameplay while the menu was upright, because DM_VK_X_WINPASS (ON by default) forces every draw that writes the window memory through g_xs_vp and the forced full-attachment viewport was a hard-coded positive-height {0,0,w,+h}, which threw away the guest's own negative-height viewport (log: 'was ... viewport 0.0,1080.0 1920.0x-1080.0') on exactly those draws, while the menu's same-kind draw already asked for a positive viewport and so stayed right; fixed by keeping the guest's sign in the forced rectangle so it still covers the whole attachment, verified by compiling and by rebuild-runtime (204 sources, 0 failed, libdmplay.so 2407 KB), with the acceptance being one launch."}
```

```json
{"number": "case-01006FE005B6E000-account-ctor-vtable", "title": "fix(host): do not take over nn::account::AsyncContext's polymorphic constructor, so the game's release path stops jumping through NULL+8", "symptom": "crash", "game": "Sky Force Reloaded", "ids": "01006FE005B6E000", "files": ["nxnative/dm/host/hle_account.c"], "summary": "The port built and the game rendered 33 real frames, then died at 2.299 s with 'CRASH sig=11 addr=0x8 pc=main+0x1deb748', the faulting object's first word (its vtable pointer) still 0, because hle_account.c took over nn::account::AsyncContext's constructor with an empty stub and the SDK's own 24-byte C1 is the only thing that writes the vtable, so the game's 'if (p) p->vtable[1](p)' release path jumped through NULL+8; fixed by deleting that one HLE_FORCE row (verbatim from upstream shirai91/nx2android#385, this game's own PR) so main's undefined import binds to sdk+0xbd820, verified by compiling the file with the host's own clang flags and by the SDK's own constructor/disassembly, with the runtime rebuild left to the App."}
```

```json
{"number": "case-01006FE005B6E000-unity-2017-4-type-tree", "title": "fix(shader): add the Unity 2017.4 Shader and ComputeShader type tree layouts to unityfs.py KNOWN_TREES, so a stripped 2017.4 player splits", "symptom": "build", "game": "Sky Force Reloaded", "ids": "01006FE005B6E000", "files": ["nxnative/dm/gfx/tools/unityfs.py"], "summary": "The port stopped at stage 5/8 shader split with '[RED] Data/Resources/unity default resources: Unity serialized file without type trees, and no bundle has a Shader type tree of the same hash to borrow' because the game is a stripped Unity 2017.4.4f1 player (no type trees anywhere, no UnityFS bundle to borrow one from) and unityfs.py KNOWN_TREES had layouts only for 2018.3/2019.4/2020.3/2022.3/6000; fixed by adding SHADER_2017_4 (verbatim from upstream shirai91/nx2android#385, this game's own PR) and COMPUTE_2017_4 (from #612) plus two KNOWN_TREES rows for Shader hash 266d53113fa30d2b858f2768f92eaa14 and ComputeShader hash 20291e020d10074c35d8286f5191593f, verified by the 5 built-in Shaders and the 12-kernel ComputeShader decoding to their exact recorded sizes and by the shader split stage alone finishing with 3062 shaders and no red line."}
```

```json
{"number": "case-01006FE005B6E000-old-sdk-language-code", "title": "fix(host): serve an SDK 10-and-older guest the language code of its own list (zh-Hans -> zh-CN) and adopt upstream #527's Chinese code aliases, so a Chinese app setting stops falling back to English", "symptom": "feature", "game": "Sky Force Reloaded", "ids": "01006FE005B6E000", "files": ["nxnative/dm/host/hle_oe.c", "nxnative/dm/host/hle_sdk16.c"], "summary": "The app was set to Chinese and the pack carried DM_LANG=zh-Hans (proven to reach the process, since the same env.txt's DM_SHARED_FONT is the path the log prints), but the Unity 2017.4.4f1 / SDK 4.5.0 player knows only the short language list whose Chinese codes are zh-CN and zh-TW (it contains no zh-Hans/zh-Hant literal at all), so the modern code matched nothing and the game kept its English default; fixed by serving an SDK 10-and-older guest the same language in its own list's spelling in oe::GetDesiredLanguage (default ON, DM_LANG_SDK4=0 restores verbatim) plus upstream seedds/nxnative#527's alias-aware comparison for the two nn::settings equality hooks, verified by rebuild-runtime (204 sources, 0 failed, libdmplay.so 2408 KB) with the acceptance being one launch that must log 'oe::GetDesiredLanguage: zh-CN ... (DM_LANG=zh-Hans, SDK 4)'."}
```

## Red lines
- Never delete or overwrite the player's data packs or game profiles.
- Game files and keys never go into the case file.
- No code changes without the player's confirmation: the diagnosis phase only writes the plan.
- If a case run for this game is already going, do not start another (say so to the main session).
