# nx2a-config-packages

[English](README.md) | **简体中文**

[![games](https://img.shields.io/endpoint?url=https://zfitness.github.io/nx2a-config-packages/badge.json)](https://zfitness.github.io/nx2a-config-packages/)
[![site](https://github.com/zFitness/nx2a-config-packages/actions/workflows/site.yml/badge.svg)](https://github.com/zFitness/nx2a-config-packages/actions/workflows/site.yml)
[![package](https://github.com/zFitness/nx2a-config-packages/actions/workflows/package.yml/badge.svg)](https://github.com/zFitness/nx2a-config-packages/actions/workflows/package.yml)
[![downloads](https://img.shields.io/github/downloads/zFitness/nx2a-config-packages/snapshot/total)](https://github.com/zFitness/nx2a-config-packages/releases/tag/snapshot)

**[游戏列表网站 / Game list → zfitness.github.io/nx2a-config-packages](https://zfitness.github.io/nx2a-config-packages/)**（中英双语，可搜索、直接下载单配置包）

nx2Arm（Android Switch 模拟器）的**按游戏适配构建配置仓库**：一个 title ID 一个目录，玩家从发版资产或本仓库取包导入即用，不需要 AI。

## 这里有什么

```
configs/<title ID>/
├── manifest.json      # nx2a.config.v2：双名、来源链、逐文件摘要、三态基线
├── profile/<tid>/     # 游戏档案表（game.tsv / android.tsv / shader_map.tsv ...）
├── overlay/           # 共享引擎/移植器文件的完整副本（nxnative/、porter/ 下）
└── spec.md            # 攻关文档（有则带）
index.md               # 自动生成的总表（tools/build_index.py）
```

配置的来源有三类（manifest 的 provenance 记录）：上游未合并 PR（`upstream-pr#N`）、社区 gamespec 修复包（`gamespec`）、AI 修复流产出（`ai-fix`）。

## 玩家：怎么用

1. 在[游戏列表网站](https://zfitness.github.io/nx2a-config-packages/)找到你的游戏，下载配置 zip（可直连或走代理加速）
2. 在 App 的游戏详情页导入（或命令行 `python3 tools/config_unpack.py <包.zip>`）
3. 构建页下拉选中它，重建运行库

每个配置标注了**适配的 app 版本**（`base_code_version`）与**验证状态**（`compile-verified` 编译通过 / `play-verified` 实机进过标题画面）。版本不一致时 App 会提示，能用但建议等适配或自己重跑修复。

## 贡献者：怎么提交修复

**一个 title ID 在仓库里至多一个配置。** 修好了一个已有配置的游戏，基于现有目录改进，不并立第二个目录。

1. Fork 本仓库
2. 改动现有 `configs/<tid>/`（或把你自己的 gamespec 包合并进来：
   `python3 tools/ingest.py --update <你的包.zip>`——ingest 工具随 nx2android 主仓库发布，见下）
3. 自检：`python3 tools/config_unpack.py --dry-run <你的包.zip>`，把报告贴进 PR
4. 提 PR，模板里有检查单（schema 校验、红线、dry-run 报告）

ingest / dry-run 工具链在 nx2android 主仓库（`phone_tools/gamespec_migrate.py`、`phone_tools/config_unpack.py`），本仓库 `tools/` 只放索引生成等仓库自有的脚本。

**红线**（入库与门禁双重强制，命中即拒）：密钥（prod.keys 等）、游戏文件（NSP/XCI/NSO 等）、越界路径。二进制 main 补丁不是源码修复，本体系不收。

## 反馈

游戏配置不工作、要新游戏、版本适配问题：开 [Issue](../../issues)，模板会引导你填 title ID、app 版本、配置适配版本、症状与日志摘要。`index.md` 每行有该游戏的 issue 检索链接。

## 维护者：发版门禁

每次 app 发版前，对全仓库跑门禁（`devtools/config_packages_gate.py`，主仓库）：每个配置对发版树分类，绿的进发版资产，红的出 AI 重跑任务单。合并只发生在维护者侧（porter/front 等本线自有文件可三方合并，产物过门禁 + 人审）；玩家导入端永远不合并。

## 游戏列表

<!-- GAMES:BEGIN -->
| title ID | 游戏 | 来源 | 适配版本 | 验证 | 档案/overlay | 反馈 |
|---|---|---|---|---|---|---|
| `01002C9022770000` | 英雄传说 空之轨迹 the 1st / Trails in the Sky 1st Chapter | [nx2arm#240 casefile: the player's v2 profile set for update 1.0.8 (nx2arm-profiles-trails1st-1.0.8-v2.zip); the overlay is unchanged from upstream PR #411](https://github.com/zFitness/nx2arm/issues/240) | 0.4.1@99c66f25 | verified | 10/16 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01002C9022770000) |
| `01002EF01A316000` | 土豆兄弟 / Brotato | AI fix session 2026-12-03: .hvp reader + raw neighbour rule in shader_split, touch history in hle_touch/hle_hid, window-origin present flip; tables regenerated from the player's 1.1.15.4 files | 0.4.1@7f7871ab | verified | 8/10 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01002EF01A316000) |
| `01006FE005B6E000` | 傲气雄鹰 / Sky Force Reloaded | #385 + on-device fix session 2026-12-02 (overlay re-based, rewriter cut for the deferred-callback SIGSEGV; 60 fps reported by the player) | 0.4.1@9838a1a8 | verified | 8/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01006FE005B6E000) |
| `0100B3F000BE2000` | 宝可梦铁拳DX / Pokkén Tournament DX | [nx2arm#241 casefile (app 0.4.1-alpha06), AI fix session 2026-12-03: the overlay rewriter lookback cap 64->128 lets the port build all 8 stages; the env/driver/font repointing and the 14 captured shaders stay pack-local (no config change).](https://github.com/zFitness/nx2arm/issues/241) | 0.4.1@7f7871ab | verified | 0/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100B3F000BE2000) |
| `0100BDC00A664000` | 假面骑士巅峰乱斗 / KAMEN RIDER CLIMAX SCRAMBLE | [nx2arm#242 casefile (app 0.4.1-alpha06), AI fix session 2026-12-03: null-check cut in the IL2CPP boot asset-loader completion step via the profile patches.py (3 rewriter cuts, verified in-game by the player), plus the run-time-captured GPU-skinning compute shader merged into the bundle. Supersedes the engine-file approach of nx2arm#230.](https://github.com/zFitness/nx2arm/issues/242) | 0.4.1@7f7871ab | verified | 9/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100BDC00A664000) |
| `0100FB701C48C000` | 鬼谷八荒 / Tale of Immortal | on-device fix session 2026-12-02 (config_write, serial lock) | 0.4.1@9838a1a8 | verified | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100FB701C48C000) |
| `01002A000CD48000` | 生化危机6 / Resident Evil 6 | Downloads build pack 生化危机6.zip, AI fix session 2026-12-02: jump-table window fix in the rewriter; compile-verified only | 0.4.1@9838a1a8 | compile-verified | 10/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01002A000CD48000) |
| `01000F1021FB0000` | 勇者斗恶龙怪兽篇4 / DRAGON QUEST MONSTERS: The Withered World | Downloads build pack 勇者斗恶龙怪兽仙境4-config.zip (2026-12-03): the 0xe15/audren:u SIGABRT and the nntimeStartup clock fixes, offline-verified only | 0.4.1@7f7871ab | pending | 0/3 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01000F1021FB0000) |
| `010018E011D92000` | 宝可梦 明亮珍珠 / Pokémon Shining Pearl | #680 | 0.4.1@99c66f25 | pending | 10/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010018E011D92000) |
| `0100199023B2E000` | Atelier Ryza: Ever Darkness & the Secret Hideout DX | #421 | 0.4.1@99c66f25 | pending | 8/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100199023B2E000) |
| `01001C500E72E000` | 创世小玩家2 / Dragon Quest Builders 2 | zFitness/nx2androidX issue 附件（01001C500E72E000-gamespec.zip） | 0.4.1@c66455cb | pending | 2/7 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01001C500E72E000) |
| `01001F5010DFA000` | 宝可梦传说 阿尔宙斯 / Pokémon Legends: Arceus | #681 | 0.4.1@99c66f25 | pending | 3/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01001F5010DFA000) |
| `010024B00F9D0000` | 泰拉瑞亚 / Terraria | 泰拉瑞亚010024B00F9D0000-gamespec | 0.4.1@c66455cb | pending | 0/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010024B00F9D0000) |
| `0100276009872000` | ŌKAMI HD | #495 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100276009872000) |
| `010029B018432000` | Ghost Trick: Phantom Detective | #496 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010029B018432000) |
| `01002CD00A51C000` | Baba Is You | #497 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01002CD00A51C000) |
| `0100361007268000` | MotoGP 18 | #571 | 0.4.1@99c66f25 | pending | 10/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100361007268000) |
| `01003E601E324000` | 勇者斗恶龙3 HD-2D 重制版 / DRAGON QUEST III HD-2D Remake | #690 | 0.4.1@99c66f25 | pending | 9/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01003E601E324000) |
| `010045C014650000` | 13 Sentinels: Aegis Rim | #498 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010045C014650000) |
| `01004A4010FEA000` | 猎天使魔女3 / Bayonetta 3 | 猎天使魔女3-gamespec | 0.4.1@c66455cb | pending | 0/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01004A4010FEA000) |
| `01004B10157F2000` | 女神异闻录5 皇家版 / Persona 5 Royal | 女神异闻录5r_1.0.2修复构建闪退部分黑屏贴图错误01004B10157F2000-gamespec | 0.4.1@c66455cb | pending | 0/6 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01004B10157F2000) |
| `01004BE012954000` | 影之诗巅峰对决 / Shadowverse: Champion's Battle | zFitness/nx2androidX issue 附件（01004BE012954000-gamespec.zip） | 0.4.1@c66455cb | pending | 0/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01004BE012954000) |
| `010055D009F78000` | Fire Emblem: Three Houses | #365 | 0.4.1@99c66f25 | pending | 2/5 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010055D009F78000) |
| `010056B015FE8000` | NieR:Automata US 1.0.1/1.0.3 with 60 fps cuts | #706 | 0.4.1@99c66f25 | pending | 4/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010056B015FE8000) |
| `010061D00DB74000` | Ori and the Blind Forest | #499 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010061D00DB74000) |
| `0100633007D48000` | Hollow Knight | #502 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100633007D48000) |
| `01006BB00C6F0000` | The Legend of Zelda: Link's Awakening | #422 | 0.4.1@99c66f25 | pending | 1/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01006BB00C6F0000) |
| `01006C100EC08000` | 我的世界：地下城 / Minecraft Dungeons | zFitness/nx2androidX issue 附件（01006C100EC08000-gamespec.zip） | 0.4.1@c66455cb | pending | 2/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01006C100EC08000) |
| `010076F0049A2000` | 猎天使魔女 / Bayonetta | 猎天使魔女1-010076F0049A2000-gamespec | 0.4.1@c66455cb | pending | 0/5 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010076F0049A2000) |
| `01007EF00011E000` | 塞尔达传说：旷野之息 / The Legend of Zelda: Breath of the Wild | zFitness/nx2androidX#15 |  | pending | 1/10 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01007EF00011E000) |
| `0100842014E72000` | Webbed playable on the base game 1.0.0 | #718 | 0.4.1@99c66f25 | pending | 9/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100842014E72000) |
| `01008C8012920000` | Dying Light: Platinum Edition playable on update 1.0.5 | #719 | 0.4.1@99c66f25 | pending | 9/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01008C8012920000) |
| `01008D9022462000` | The Rogue Prince of Persia | #503 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01008D9022462000) |
| `01008DD013200000` | Ori and the Will of the Wisps | #518 | 0.4.1@99c66f25 | pending | 8/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01008DD013200000) |
| `010092A0172E4000` | 双人成行 / It Takes Two | zFitness/nx2androidX#44 |  | pending | 9/12 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010092A0172E4000) |
| `0100A3501946E000` | 歧路旅人2 / OCTOPATH TRAVELER II | #484 | 0.4.1@99c66f25 | pending | 12/6 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100A3501946E000) |
| `0100A83022A22000` | 绝对魔权 / Absolum | #500 | 0.4.1@99c66f25 | pending | 4/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100A83022A22000) |
| `0100ABD01785C000` | Portal 2 | #483 | 0.4.1@99c66f25 | pending | 9/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100ABD01785C000) |
| `0100B8A026F14000` | final fantasy resonance | #359 | 0.4.1@99c66f25 | pending | 10/8 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100B8A026F14000) |
| `0100BB8017F24000` | 忍者神龟：施莱德的复仇 / Teenage Mutant Ninja Turtles: Shredder's Revenge | #586 | 0.4.1@99c66f25 | pending | 10/5 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100BB8017F24000) |
| `0100BC4010896000` | Catherine: Full Body | #443 | 0.4.1@99c66f25 | pending | 9/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100BC4010896000) |
| `0100C2500FC20000` | 喷射战士3 / Splatoon 3 | 喷射战士3v12.0.0修复黑屏0100C2500FC20000-gamespec | 0.4.1@c66455cb | pending | 0/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100C2500FC20000) |
| `0100C5601A2E2000` | 星之海洋 第二个故事R / STAR OCEAN THE SECOND STORY R | 星之海洋第二个故事R修复存档界面字体丢失-gamespec | 0.4.1@c66455cb | pending | 1/3 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100C5601A2E2000) |
| `0100DA801624E000` | TUNIC | #504 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100DA801624E000) |
| `0100DE501433A000` | Tetris Effect: Connected | #430 | 0.4.1@99c66f25 | pending | 8/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100DE501433A000) |
| `0100E2D00FE90000` | Trials of Mana | #692 | 0.4.1@99c66f25 | pending | 9/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100E2D00FE90000) |
| `0100E63013E60000` | ASTRONEER playable on update 1.45.1 | #720 | 0.4.1@99c66f25 | pending | 9/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100E63013E60000) |
| `0100E8B028B54000` | 英雄传说 空之轨迹 the 2nd / Trails in the Sky the 2nd | #649 | 0.4.1@99c66f25 | pending | 11/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100E8B028B54000) |
| `0100E95004038000` | Trails in the Sky 1st Chapter | #411 | 0.4.1@99c66f25 | pending | 11/16 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100E95004038000) |
| `0100ED7012DB2000` | Romance of the Three Kingdoms XIV | #501 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100ED7012DB2000) |
| `0100F3E024DFC000` | Another Eden Begins | #418 | 0.4.1@99c66f25 | pending | 8/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100F3E024DFC000) |
| `0100F9F00C696000` | Crash Team Racing Nitro-Fueled | #486 | 0.4.1@99c66f25 | pending | 9/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100F9F00C696000) |
<!-- GAMES:END -->

来源：上游未合并 PR（`shirai91/nx2android`）、社区 gamespec 修复包、本 fork 的 OPEN PR。撞 tid 的合并记录与待办见 `porting-notes/`。
