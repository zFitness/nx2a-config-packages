# nx2a-config-packages

**English** | [简体中文](README.zh-CN.md)

[![games](https://img.shields.io/endpoint?url=https://zfitness.github.io/nx2a-config-packages/badge.json)](https://zfitness.github.io/nx2a-config-packages/)
[![site](https://github.com/zFitness/nx2a-config-packages/actions/workflows/site.yml/badge.svg)](https://github.com/zFitness/nx2a-config-packages/actions/workflows/site.yml)
[![package](https://github.com/zFitness/nx2a-config-packages/actions/workflows/package.yml/badge.svg)](https://github.com/zFitness/nx2a-config-packages/actions/workflows/package.yml)
[![downloads](https://img.shields.io/github/downloads/zFitness/nx2a-config-packages/snapshot/total)](https://github.com/zFitness/nx2a-config-packages/releases/tag/snapshot)

**[Game list website → zfitness.github.io/nx2a-config-packages](https://zfitness.github.io/nx2a-config-packages/)** (bilingual, searchable, per-config downloads)

A curated repository of per-game build configs for nx2Arm (the Android Switch emulator): one title ID, one directory. Players import a config from the release assets or this repository and build — no AI required.

## What's here

```
configs/<title ID>/
├── manifest.json      # nx2a.config.v2: bilingual names, provenance chain, per-file digests, three-state baseline
├── profile/<tid>/     # game profile tables (game.tsv / android.tsv / shader_map.tsv ...)
├── overlay/           # full copies of shared engine/porter files (under nxnative/, porter/)
└── spec.md            # porting write-up (when available)
index.md               # auto-generated index (tools/build_index.py)
```

Three kinds of provenance (recorded in the manifest): unmerged upstream PRs (`upstream-pr#N`), community gamespec fix packs (`gamespec`), and AI fix-run output (`ai-fix`).

## For players

1. Find your game on the [game list website](https://zfitness.github.io/nx2a-config-packages/) and download its config zip (direct or through a proxy mirror)
2. Import it on the game's detail page in the app (or `python3 tools/config_unpack.py <pack.zip>` from the command line)
3. Pick it in the build page dropdown and rebuild the runtime

Each config is tagged with the **app version it was adapted to** (`base_code_version`) and its **verification status** (`compile-verified` = builds clean / `play-verified` = reached the title screen on device). The app warns when versions differ; the config still works, but prefer waiting for an update or re-running the fix yourself.

## For contributors

**At most one config per title ID.** If you fixed a game that already has a config, improve the existing directory — never add a parallel one.

1. Fork this repository
2. Edit the existing `configs/<tid>/` (or merge your own gamespec pack:
   `python3 tools/ingest.py --update <your-pack.zip>` — the ingest tool ships with the nx2android main repository, see below)
3. Self-check: `python3 tools/config_unpack.py --dry-run <your-pack.zip>` and paste the report into your PR
4. Open a PR — the template carries the checklist (schema validation, red lines, dry-run report)

The ingest / dry-run toolchain lives in the nx2android main repository (`phone_tools/gamespec_migrate.py`, `phone_tools/config_unpack.py`); this repository's `tools/` only holds repo-own scripts such as the index generator.

**Red lines** (enforced at ingest and by the gate; any hit is rejected): keys (prod.keys etc.), game files (NSP/XCI/NSO etc.), out-of-tree paths. Patched main binaries are not source fixes and are not accepted.

## Feedback

A config that does not work, a new game request, version-adaptation issues: open an [Issue](../../issues) — the template walks you through title ID, app version, config base version, symptoms and log excerpts. Every row in `index.md` links to that game's issue search.

Player compatibility reports (`game report` issues on the nx2arm tracker) are collected in [game-reports.md](game-reports.md).

## For maintainers: the release gate

Before every app release, run the gate over the whole repository (`devtools/config_packages_gate.py` in the main repo): each config is classified against the release tree; green ones go into the release assets, red ones get an AI re-run ticket. Merges only happen on the maintainer side (fork-own files such as porter/front get three-way merges; results pass the gate + human review); the player import path never merges.

## Game list

<!-- GAMES:BEGIN -->
| title ID | Game | Source | Base version | Status | Profile/overlay | Feedback |
|---|---|---|---|---|---|---|
| `01001E9023920000` | Trails in the Sky 1st Chapter (Asian release, v1.0.7) / 英雄传说 空之轨迹 the 1st（亚洲版 1.0.7） | Downloads build pack 空之轨迹1.zip, AI fix session 2026-12-04: the three-part instance-culling SPIR-V patch adapted to this build's shader 43c2b838b11bc19c; no overlay change | 0.4.1@7f7871ab | verified | 10/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01001E9023920000) |
| `0100277011F1A000` | Super Mario Bros. 35 / 超级马里奥35 | AI fix session (source ai-fix): the nn::time::ClaimPeriodicBenefitWithUserSystemClock boot abort. Device-verified: the player's pack was built from this exact config (digest 5667ac6c, folder 0100277011F1A000--20261204-153150) and reached gameplay with saves on 2026-12-05; carried in the community bundle 构建包直接可以导入使用 (2026-12-05) | 0.4.1@7f7871ab | verified | 8/52 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100277011F1A000) |
| `01002C9022770000` | Trails in the Sky 1st Chapter / 英雄传说 空之轨迹 the 1st | [nx2arm#240 casefile: the player's v2 profile set for update 1.0.8 (nx2arm-profiles-trails1st-1.0.8-v2.zip); the overlay is unchanged from upstream PR #411](https://github.com/zFitness/nx2arm/issues/240) | 0.4.1@99c66f25 | verified | 10/16 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01002C9022770000) |
| `01002EF01A316000` | Brotato / 土豆兄弟 | AI fix session 2026-12-03: .hvp reader + raw neighbour rule in shader_split, touch history in hle_touch/hle_hid, window-origin present flip; tables regenerated from the player's 1.1.15.4 files | 0.4.1@7f7871ab | verified | 8/10 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01002EF01A316000) |
| `01006DC010326000` | BRAVELY DEFAULT II / 勇气默示录II | [nx2arm#257 case file (app 0.4.1-alpha07): uepak.py gains a Zstd decoder and the inline layout for version-8 paks without a .ushaderbytecode library, shader_split.py stops treating every v8 file as a UE 4.22 shader library, build_ipa_from_nsp.py takes the tables as they come when the profile ships none. game.tsv sets the Unreal heap keys (mem_reserve/mem_alias/mem_stack/app_pool) and the tex_flush/tex_dirty uploads (same as OCTOPATH TRAVELER). 33,335 shaders split; play-verified on a Galaxy Z Fold 8 (Adreno 840) by the reporter, built with both the PC tool and the phone app. Overlays are written against the frozen arm trunk 7f7871ab the alpha07 payload ships.](https://github.com/zFitness/nx2arm/issues/257) | 0.4.1@7f7871ab | verified | 4/3 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01006DC010326000) |
| `01006FE005B6E000` | Sky Force Reloaded / 傲气雄鹰重载 | #385 + on-device fix session 2026-12-02 (overlay re-based, rewriter cut for the deferred-callback SIGSEGV; 60 fps reported by the player) nx2arm deliverable 2026-12-06 (cheats config pack 傲气雄鹰重载带金手指解锁全部): the pause menu gains a Cheats tab (the sixth) on top of upstream PR #475's hle_cheats.c engine (Atmosphere format, dmnt semantics): an Enable cheats master switch that is off at every launch plus one toggle row per cheats/<build ID>.txt entry, state remembered per game+build in the data pack. Carries every upstream-pr385 fix byte-identical (profile tables, patches.py SIGSEGV cut, hle_account/hle_oe/unityfs), plus a skyforce on-screen-gamepad theme (fire/bomb/laser/shield only) and a 2x bitmap menu font (Source Han Sans SC Medium, SIL OFL 1.1) regenerated into pixel_font_latin1.h. Overlay based on the 0.4.1 device tool tree (base_refs exact). Verified: hle_cheats host tests 162/162, compile clean on Mac NDK and the device payload toolchain (203 sources), live on a Legion Y700 2026-12-06 - rebuild-runtime zero drift, the tab and all 6 cheats working in game. The cheats list (switch-cheats-db, build f35d3df7cc780649) and the ui font ship beside the config under extras/01006FE005B6E000/ (player places them in the data pack; see that folder's README). | 0.4.1 | verified | 8/25 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01006FE005B6E000) |
| `0100A8E016236000` | Kirby's Dream Buffet / 卡比的美食节 | AI fix session 2026-12-05 (device app, in-game agent; player chose the backport route at approval): upstream seedds/nxnative#1569 (commit 2925d7af) fixes this same crash on the same build; the config lands upstream's patches.py unchanged plus the MATCH_STUBS mechanism it requires (nso_match.py / patch_nso.py / build_ipa_from_nsp.py backport) | 0.4.1@7f7871ab | verified | 9/3 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100A8E016236000) |
| `0100B3F000BE2000` | Pokkén Tournament DX / 宝可梦铁拳DX | [nx2arm#241 casefile (app 0.4.1-alpha06), AI fix session 2026-12-03: the overlay rewriter lookback cap 64->128 lets the port build all 8 stages; the env/driver/font repointing and the 14 captured shaders stay pack-local (no config change). nx2arm#255 casefile (app 0.4.1-alpha07): re-port durability landed 2026-12-05 - the config now carries the 25 run-time capture bins, a 29-entry shader supplement (shaders.dmsv) and phone_port.py overrides (pull_captures seeding without adb, shaders() supplement merge, data() env repair with the full-path Turnip Gen8 V39 row, MT-replay forcing) so every re-port reproduces the verified-good 183-key bundle; three config re-ports proved it, the player interim runs booted and rendered, the confirming battle run is the last gate.](https://github.com/zFitness/nx2arm/issues/241) | 0.4.1@7f7871ab | verified | 0/28 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100B3F000BE2000) |
| `0100B9C012706000` | Jump Rope Challenge / 跳绳挑战 | AI fix session 2026-12-05 (device app, in-game agent): the pdm play-statistics query reached the SDK's own implementation because only the other overload was hooked; one added HLE_FORCE overload hook in hle_offline.c closes it | 0.4.1@7f7871ab | verified | 0/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100B9C012706000) |
| `0100BDC00A664000` | KAMEN RIDER CLIMAX SCRAMBLE / 假面骑士巅峰乱斗 | [nx2arm#242 casefile (app 0.4.1-alpha06), AI fix session 2026-12-03: null-check cut in the IL2CPP boot asset-loader completion step via the profile patches.py (3 rewriter cuts, verified in-game by the player), plus the run-time-captured GPU-skinning compute shader merged into the bundle. Supersedes the engine-file approach of nx2arm#230. nx2arm#254 casefile (app 0.4.1-alpha07): re-port-wipe regression closed 2026-12-05 - datapack.build rebuilds the pack whole and on the phone pull_captures is a no-op (no adb on ARM64 Linux), so a fresh work folder lost the GPU-skinning compute shader 279a6ee684fe9120 and characters went invisible again. The config now carries the capture bin and a phone_port.py pull_captures override that seeds the work folder from the config-carried captures; the player's re-port with the build pack regenerated the launch-crash cut byte-identical and the restored 4395-shader bundle awaits one battle run to re-confirm (both fixes were in-game verified 2026-12-03).](https://github.com/zFitness/nx2arm/issues/242) | 0.4.1@7f7871ab | verified | 9/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100BDC00A664000) |
| `0100FB701C48C000` | Tale of Immortal / 鬼谷八荒 | on-device fix session 2026-12-02 (config_write, serial lock) | 0.4.1@9838a1a8 | verified | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100FB701C48C000) |
| `01002A000CD48000` | Resident Evil 6 / 生化危机6 | Downloads build pack 生化危机6.zip, AI fix session 2026-12-02: jump-table window fix in the rewriter; compile-verified only | 0.4.1@9838a1a8 | compile-verified | 10/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01002A000CD48000) |
| `0100FD401AB0E000` | SHIN MEGAMI TENSEI V: VENGEANCE / 真女神转生V 复仇 | [nx2arm#256 case file (app 0.4.1-alpha07): the pipeline saw no shader sources for this shape (ue_decode, oodle_packs and legacy_decoder_paks all empty), so the split ran without a decoder and 8 forked children red-stopped on the first Oodle block. uepak.oodle_inline_paks detects the shape; phone_port builds dmhost as a tool (the phone app's porter IS the device) and hands DM_OODLE_HOST / DM_OODLE_MODULES to the split; pipeline.py stops a PC port with the word of it. Re-run green: 19,746 shaders in 18:30, Vulkan shaders 19,942 in 3:52, data pack 43 files 0.4 GB, full build ~27 min (config 0100FD401AB0E000--20261206-205341). Stage 1 only: the profile is provisional and the first player run (stage 2) is pending; seedds #1034/#2345 (tutorial-battle softlock) may apply. Overlays are written against the frozen arm trunk 7f7871ab the alpha07 payload ships.](https://github.com/zFitness/nx2arm/issues/256) | 0.4.1@7f7871ab | compile-verified | 0/3 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100FD401AB0E000) |
| `01000F1021FB0000` | DRAGON QUEST MONSTERS: The Withered World / 勇者斗恶龙怪兽篇4 | Downloads build pack 勇者斗恶龙怪兽仙境4-config.zip (2026-12-03): the 0xe15/audren:u SIGABRT and the nntimeStartup clock fixes, offline-verified only | 0.4.1@7f7871ab | pending | 0/3 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01000F1021FB0000) |
| `01001B300B9BE000` | Diablo III: Eternal Collection / 暗黑破坏神3 | Community gamespec pack (source gamespec, title 导入 2026-12-02): d3cpk.py (new file, base state unknown) and a shader_split.py overlay whose base digest matches none of this repo's pinned trees - the overlay set is carried as it is; carried in the community bundle 构建包直接可以导入使用 (2026-12-05) | 0.4.1 | pending | 2/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01001B300B9BE000) |
| `01001C500E72E000` | Dragon Quest Builders 2 / 创世小玩家2 | zFitness/nx2androidX issue 附件（01001C500E72E000-gamespec.zip） | 0.4.1@c66455cb | pending | 2/7 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01001C500E72E000) |
| `010024B00F9D0000` | Terraria / 泰拉瑞亚 | 泰拉瑞亚010024B00F9D0000-gamespec | 0.4.1@c66455cb | pending | 0/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010024B00F9D0000) |
| `010029B018432000` | Ghost Trick: Phantom Detective | #496 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010029B018432000) |
| `01002CD00A51C000` | Baba Is You | #497 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01002CD00A51C000) |
| `01004B10157F2000` | Persona 5 Royal / 女神异闻录5 皇家版 | 女神异闻录5r_1.0.2修复构建闪退部分黑屏贴图错误01004B10157F2000-gamespec | 0.4.1@c66455cb | pending | 0/6 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01004B10157F2000) |
| `01004BE012954000` | Shadowverse: Champion's Battle / 影之诗巅峰对决 | zFitness/nx2androidX issue 附件（01004BE012954000-gamespec.zip） | 0.4.1@c66455cb | pending | 0/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01004BE012954000) |
| `01006C100EC08000` | Minecraft Dungeons / 我的世界：地下城 | zFitness/nx2androidX issue 附件（01006C100EC08000-gamespec.zip） | 0.4.1@c66455cb | pending | 2/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01006C100EC08000) |
| `01006C300E9F0000` | Dragon Quest XI S / 勇者斗恶龙11S | Migrated from the player's previous app installation (source migrate, title 迁移 2026-12-02): two porter overlays whose base digests match none of this repo's pinned trees - carried as it is; carried in the community bundle 构建包直接可以导入使用 (2026-12-05) | 0.4.1 | pending | 0/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01006C300E9F0000) |
| `01007300020FA000` | Astral Chain / 异界锁链 | Migrated from the player's previous app installation (source migrate, title 迁移 2026-12-02): a patch_nso.py overlay only, base_refs exact against the frozen trunk 7f7871ab; carried in the community bundle 构建包直接可以导入使用 (2026-12-05) | 0.4.1@7f7871ab | pending | 0/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01007300020FA000) |
| `01007B5017A12000` | Sifu / 师父 | AI fix session (source ai-fix): the Sifu build stopped at the rewrite stage - an adr/adrp inside an exclusive window is materialised instead of copied; carried in the community bundle 构建包直接可以导入使用 (2026-12-05) | 0.4.1@7f7871ab | pending | 0/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01007B5017A12000) |
| `010092A0172E4000` | It Takes Two / 双人成行 | zFitness/nx2androidX#44 |  | pending | 9/12 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010092A0172E4000) |
| `0100A83022A22000` | Absolum / 绝对魔权 | AI fix session (source ai-fix): build-ID verification for Absolum v1.0.0+update 1.23 (v393216); carried in the community bundle 构建包直接可以导入使用 (2026-12-05) | 0.4.1@7f7871ab | pending | 2/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100A83022A22000) |
| `0100C2500FC20000` | Splatoon 3 / 喷射战士3 | 喷射战士3v12.0.0修复黑屏0100C2500FC20000-gamespec | 0.4.1@c66455cb | pending | 0/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100C2500FC20000) |
| `0100C5601A2E2000` | STAR OCEAN THE SECOND STORY R / 星之海洋 第二个故事R | 星之海洋第二个故事R修复存档界面字体丢失-gamespec | 0.4.1@c66455cb | pending | 1/3 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100C5601A2E2000) |
| `0100E8B028B54000` | Trails in the Sky the 2nd / 空之轨迹 the 2nd | Profile-table config from the working archive (source import): the ten tables are byte-identical to the working archive except shader_facts.tsv, rebuilt to 9224 rows (split compute rows + manual fragment-output rows); PR #649 and the case's engine changes are already in the tree at 0.4.1@99c66f25, so the config carries no overlay (overlay copies are archived separately); title 空之轨迹 the 2nd：PR #649 与档案表重建（合并） | 0.4.1@99c66f25 | pending | 11/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100E8B028B54000) |
| `0100F3E024DFC000` | Another Eden Begins | #418 | 0.4.1@99c66f25 | pending | 8/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100F3E024DFC000) |
<!-- GAMES:END -->

Sources: unmerged upstream PRs (`shirai91/nx2android`), community gamespec fix packs, and this fork's open PRs. Merge records and TODOs for colliding title IDs live in `porting-notes/`.
