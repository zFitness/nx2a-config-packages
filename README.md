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

## For maintainers: the release gate

Before every app release, run the gate over the whole repository (`devtools/config_packages_gate.py` in the main repo): each config is classified against the release tree; green ones go into the release assets, red ones get an AI re-run ticket. Merges only happen on the maintainer side (fork-own files such as porter/front get three-way merges; results pass the gate + human review); the player import path never merges.

## Game list

<!-- GAMES:BEGIN -->
| title ID | Game | Source | Base version | Status | Profile/overlay | Feedback |
|---|---|---|---|---|---|---|
| `01002C9022770000` | Trails in the Sky 1st Chapter / 英雄传说 空之轨迹 the 1st | [nx2arm#240 casefile: the player's v2 profile set for update 1.0.8 (nx2arm-profiles-trails1st-1.0.8-v2.zip); the overlay is unchanged from upstream PR #411](https://github.com/zFitness/nx2arm/issues/240) | 0.4.1@99c66f25 | verified | 10/16 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01002C9022770000) |
| `01002EF01A316000` | Brotato / 土豆兄弟 | AI fix session 2026-12-03: .hvp reader + raw neighbour rule in shader_split, touch history in hle_touch/hle_hid, window-origin present flip; tables regenerated from the player's 1.1.15.4 files | 0.4.1@7f7871ab | verified | 8/10 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01002EF01A316000) |
| `01006FE005B6E000` | Sky Force Reloaded / 傲气雄鹰 | #385 + on-device fix session 2026-12-02 (overlay re-based, rewriter cut for the deferred-callback SIGSEGV; 60 fps reported by the player) | 0.4.1@9838a1a8 | verified | 8/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01006FE005B6E000) |
| `0100B3F000BE2000` | Pokkén Tournament DX / 宝可梦铁拳DX | [nx2arm#241 casefile (app 0.4.1-alpha06), AI fix session 2026-12-03: the overlay rewriter lookback cap 64->128 lets the port build all 8 stages; the env/driver/font repointing and the 14 captured shaders stay pack-local (no config change).](https://github.com/zFitness/nx2arm/issues/241) | 0.4.1@7f7871ab | verified | 0/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100B3F000BE2000) |
| `0100BDC00A664000` | KAMEN RIDER CLIMAX SCRAMBLE / 假面骑士巅峰乱斗 | [nx2arm#242 casefile (app 0.4.1-alpha06), AI fix session 2026-12-03: null-check cut in the IL2CPP boot asset-loader completion step via the profile patches.py (3 rewriter cuts, verified in-game by the player), plus the run-time-captured GPU-skinning compute shader merged into the bundle. Supersedes the engine-file approach of nx2arm#230.](https://github.com/zFitness/nx2arm/issues/242) | 0.4.1@7f7871ab | verified | 9/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100BDC00A664000) |
| `0100FB701C48C000` | Tale of Immortal / 鬼谷八荒 | on-device fix session 2026-12-02 (config_write, serial lock) | 0.4.1@9838a1a8 | verified | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100FB701C48C000) |
| `01002A000CD48000` | Resident Evil 6 / 生化危机6 | Downloads build pack 生化危机6.zip, AI fix session 2026-12-02: jump-table window fix in the rewriter; compile-verified only | 0.4.1@9838a1a8 | compile-verified | 10/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01002A000CD48000) |
| `01000F1021FB0000` | DRAGON QUEST MONSTERS: The Withered World / 勇者斗恶龙怪兽篇4 | Downloads build pack 勇者斗恶龙怪兽仙境4-config.zip (2026-12-03): the 0xe15/audren:u SIGABRT and the nntimeStartup clock fixes, offline-verified only | 0.4.1@7f7871ab | pending | 0/3 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01000F1021FB0000) |
| `010018E011D92000` | Pokémon Shining Pearl / 宝可梦 明亮珍珠 | #680 | 0.4.1@99c66f25 | pending | 10/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010018E011D92000) |
| `0100199023B2E000` | Atelier Ryza: Ever Darkness & the Secret Hideout DX | #421 | 0.4.1@99c66f25 | pending | 8/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100199023B2E000) |
| `01001C500E72E000` | Dragon Quest Builders 2 / 创世小玩家2 | zFitness/nx2androidX issue 附件（01001C500E72E000-gamespec.zip） | 0.4.1@c66455cb | pending | 2/7 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01001C500E72E000) |
| `01001F5010DFA000` | Pokémon Legends: Arceus / 宝可梦传说 阿尔宙斯 | #681 | 0.4.1@99c66f25 | pending | 3/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01001F5010DFA000) |
| `010024B00F9D0000` | Terraria / 泰拉瑞亚 | 泰拉瑞亚010024B00F9D0000-gamespec | 0.4.1@c66455cb | pending | 0/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010024B00F9D0000) |
| `0100276009872000` | ŌKAMI HD | #495 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100276009872000) |
| `010029B018432000` | Ghost Trick: Phantom Detective | #496 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010029B018432000) |
| `01002CD00A51C000` | Baba Is You | #497 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01002CD00A51C000) |
| `0100361007268000` | MotoGP 18 | #571 | 0.4.1@99c66f25 | pending | 10/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100361007268000) |
| `01003E601E324000` | DRAGON QUEST III HD-2D Remake / 勇者斗恶龙3 HD-2D 重制版 | #690 | 0.4.1@99c66f25 | pending | 9/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01003E601E324000) |
| `010045C014650000` | 13 Sentinels: Aegis Rim | #498 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010045C014650000) |
| `01004A4010FEA000` | Bayonetta 3 / 猎天使魔女3 | 猎天使魔女3-gamespec | 0.4.1@c66455cb | pending | 0/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01004A4010FEA000) |
| `01004B10157F2000` | Persona 5 Royal / 女神异闻录5 皇家版 | 女神异闻录5r_1.0.2修复构建闪退部分黑屏贴图错误01004B10157F2000-gamespec | 0.4.1@c66455cb | pending | 0/6 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01004B10157F2000) |
| `01004BE012954000` | Shadowverse: Champion's Battle / 影之诗巅峰对决 | zFitness/nx2androidX issue 附件（01004BE012954000-gamespec.zip） | 0.4.1@c66455cb | pending | 0/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01004BE012954000) |
| `010055D009F78000` | Fire Emblem: Three Houses | #365 | 0.4.1@99c66f25 | pending | 2/5 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010055D009F78000) |
| `010056B015FE8000` | NieR:Automata US 1.0.1/1.0.3 with 60 fps cuts | #706 | 0.4.1@99c66f25 | pending | 4/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010056B015FE8000) |
| `010061D00DB74000` | Ori and the Blind Forest | #499 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010061D00DB74000) |
| `0100633007D48000` | Hollow Knight | #502 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100633007D48000) |
| `01006BB00C6F0000` | The Legend of Zelda: Link's Awakening | #422 | 0.4.1@99c66f25 | pending | 1/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01006BB00C6F0000) |
| `01006C100EC08000` | Minecraft Dungeons / 我的世界：地下城 | zFitness/nx2androidX issue 附件（01006C100EC08000-gamespec.zip） | 0.4.1@c66455cb | pending | 2/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01006C100EC08000) |
| `010076F0049A2000` | Bayonetta / 猎天使魔女 | 猎天使魔女1-010076F0049A2000-gamespec | 0.4.1@c66455cb | pending | 0/5 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010076F0049A2000) |
| `01007EF00011E000` | The Legend of Zelda: Breath of the Wild / 塞尔达传说：旷野之息 | zFitness/nx2androidX#15 |  | pending | 1/10 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01007EF00011E000) |
| `0100842014E72000` | Webbed playable on the base game 1.0.0 | #718 | 0.4.1@99c66f25 | pending | 9/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100842014E72000) |
| `01008C8012920000` | Dying Light: Platinum Edition playable on update 1.0.5 | #719 | 0.4.1@99c66f25 | pending | 9/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01008C8012920000) |
| `01008D9022462000` | The Rogue Prince of Persia | #503 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01008D9022462000) |
| `01008DD013200000` | Ori and the Will of the Wisps | #518 | 0.4.1@99c66f25 | pending | 8/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01008DD013200000) |
| `010092A0172E4000` | It Takes Two / 双人成行 | zFitness/nx2androidX#44 |  | pending | 9/12 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010092A0172E4000) |
| `0100A3501946E000` | OCTOPATH TRAVELER II / 歧路旅人2 | #484 | 0.4.1@99c66f25 | pending | 12/6 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100A3501946E000) |
| `0100A83022A22000` | Absolum / 绝对魔权 | #500 | 0.4.1@99c66f25 | pending | 4/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100A83022A22000) |
| `0100ABD01785C000` | Portal 2 | #483 | 0.4.1@99c66f25 | pending | 9/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100ABD01785C000) |
| `0100B8A026F14000` | final fantasy resonance | #359 | 0.4.1@99c66f25 | pending | 10/8 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100B8A026F14000) |
| `0100BB8017F24000` | Teenage Mutant Ninja Turtles: Shredder's Revenge / 忍者神龟：施莱德的复仇 | #586 | 0.4.1@99c66f25 | pending | 10/5 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100BB8017F24000) |
| `0100BC4010896000` | Catherine: Full Body | #443 | 0.4.1@99c66f25 | pending | 9/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100BC4010896000) |
| `0100C2500FC20000` | Splatoon 3 / 喷射战士3 | 喷射战士3v12.0.0修复黑屏0100C2500FC20000-gamespec | 0.4.1@c66455cb | pending | 0/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100C2500FC20000) |
| `0100C5601A2E2000` | STAR OCEAN THE SECOND STORY R / 星之海洋 第二个故事R | 星之海洋第二个故事R修复存档界面字体丢失-gamespec | 0.4.1@c66455cb | pending | 1/3 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100C5601A2E2000) |
| `0100DA801624E000` | TUNIC | #504 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100DA801624E000) |
| `0100DE501433A000` | Tetris Effect: Connected | #430 | 0.4.1@99c66f25 | pending | 8/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100DE501433A000) |
| `0100E2D00FE90000` | Trials of Mana | #692 | 0.4.1@99c66f25 | pending | 9/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100E2D00FE90000) |
| `0100E63013E60000` | ASTRONEER playable on update 1.45.1 | #720 | 0.4.1@99c66f25 | pending | 9/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100E63013E60000) |
| `0100E8B028B54000` | Trails in the Sky the 2nd / 英雄传说 空之轨迹 the 2nd | #649 | 0.4.1@99c66f25 | pending | 11/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100E8B028B54000) |
| `0100E95004038000` | Trails in the Sky 1st Chapter | #411 | 0.4.1@99c66f25 | pending | 11/16 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100E95004038000) |
| `0100ED7012DB2000` | Romance of the Three Kingdoms XIV | #501 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100ED7012DB2000) |
| `0100F3E024DFC000` | Another Eden Begins | #418 | 0.4.1@99c66f25 | pending | 8/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100F3E024DFC000) |
| `0100F9F00C696000` | Crash Team Racing Nitro-Fueled | #486 | 0.4.1@99c66f25 | pending | 9/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100F9F00C696000) |
<!-- GAMES:END -->

Sources: unmerged upstream PRs (`shirai91/nx2android`), community gamespec fix packs, and this fork's open PRs. Merge records and TODOs for colliding title IDs live in `porting-notes/`.
