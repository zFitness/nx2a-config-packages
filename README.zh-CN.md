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

玩家的实机兼容性报告（nx2arm issue 区的 `game report`）收录在 [game-reports.md](game-reports.md)。

## 维护者：发版门禁

每次 app 发版前，对全仓库跑门禁（`devtools/config_packages_gate.py`，主仓库）：每个配置对发版树分类，绿的进发版资产，红的出 AI 重跑任务单。合并只发生在维护者侧（porter/front 等本线自有文件可三方合并，产物过门禁 + 人审）；玩家导入端永远不合并。

## 游戏列表

<!-- GAMES:BEGIN -->
| title ID | 游戏 | 来源 | 适配版本 | 验证 | 档案/overlay | 反馈 |
|---|---|---|---|---|---|---|
| `01000AE025452000` | 赛马大亨10 2026 / Winning Post 10 2026 | [nx2arm#262 case file (app 0.4.1-alpha07): playable on a Legion Y700 (SD 8 Gen 3 / Adreno 750, Turnip v27.0.0-R3) - a 327 s / 9,600-frame session with the full 3D title screen and a VS Race at a steady 30 fps, 0 dropped frames, 0 crashes, clean audio. Five fixes: the CPU-filled 3D colour-grading LUTs (format 0x29, NVN_TEXTURE_FLAGS_IMAGE) that cpu_content_tex() rejected and left Pass 19 tonemapping exact black (DM_NVN_CPU_TEX3D_FIRST_USE in gfx_vk_tex.c, registered in settings.tsv, set in android.tsv); the auto-exposure r32ui view of an R32_SFLOAT image plus the Turnip fence path (DM_VK_UBWC=7, DM_VK_X_FENCES=1); the fetch1d / 2D-row shader facts (android_fetch1d buffer, android_tbuf_2d_row on, shader_facts_manual.tsv); the KTGL audio catch-up cap (DM_AUDREN_CATCHUP_FRAMES=200, 10 catch-up renders across 9,600 frames, 0 real underruns); and 3 s progress heartbeats in shader_vk.py / forkpool.py so ~80k-shader builds do not look hung for ~20 minutes. Overlays are written against the frozen arm trunk 7f7871ab the alpha07 payload ships.](https://github.com/zFitness/nx2arm/issues/262) | 0.4.1@7f7871ab | verified | 6/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01000AE025452000) |
| `01001E9023920000` | 英雄传说 空之轨迹 the 1st（亚洲版 1.0.7） / Trails in the Sky 1st Chapter (Asian release, v1.0.7) | Downloads build pack 空之轨迹1.zip, AI fix session 2026-12-04: the three-part instance-culling SPIR-V patch adapted to this build's shader 43c2b838b11bc19c; no overlay change | 0.4.1@7f7871ab | verified | 10/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01001E9023920000) |
| `0100277011F1A000` | 超级马里奥35 / Super Mario Bros. 35 | AI fix session (source ai-fix): the nn::time::ClaimPeriodicBenefitWithUserSystemClock boot abort. Device-verified: the player's pack was built from this exact config (digest 5667ac6c, folder 0100277011F1A000--20261204-153150) and reached gameplay with saves on 2026-12-05; carried in the community bundle 构建包直接可以导入使用 (2026-12-05) | 0.4.1@7f7871ab | verified | 8/52 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100277011F1A000) |
| `01002C9022770000` | 英雄传说 空之轨迹 the 1st / Trails in the Sky 1st Chapter | [nx2arm#240 casefile: the player's v2 profile set for update 1.0.8 (nx2arm-profiles-trails1st-1.0.8-v2.zip); the overlay is unchanged from upstream PR #411](https://github.com/zFitness/nx2arm/issues/240) | 0.4.1@99c66f25 | verified | 10/16 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01002C9022770000) |
| `01002EF01A316000` | 土豆兄弟 / Brotato | AI fix session 2026-12-03: .hvp reader + raw neighbour rule in shader_split, touch history in hle_touch/hle_hid, window-origin present flip; tables regenerated from the player's 1.1.15.4 files | 0.4.1@7f7871ab | verified | 8/10 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01002EF01A316000) |
| `01003EF007ABA000` | 我的世界:故事模式 第二季 / Minecraft: Story Mode - Season Two | [nx2arm#264 case file (app 0.4.1-alpha07): the stage 4/7 shader split found no shaders in main or the RomFS - like Season One (010059C002AC2000), all shaders sit in a Telltale .ttarch2 archive (MC2_nx_Shaders_mem.ttarch2: NCTT/ZCTT raw-deflate 64 KB pages, inner 4ATT index, nested MC2_nx_Shaders_mem.t3fxpack). shader_split.py carries the same ttarch_open/ttarch_members/tt_shaders/ttarch_shaders reader gated by the ZCTT/NCTT magic (with a shader-magic prefilter for large audio banks and a b"".join for ZCTT page assembly); it extracts 102,136 shaders (2,300 vertex, 99,836 pixel) with exit 0, and the full 7-stage port builds and runs at 60 fps on Adreno 750 / Turnip with 0 RED lines and no extra runtime or profile workarounds (SDK 4.5.0). Overlays are written against the frozen arm trunk 7f7871ab the alpha07 payload ships.](https://github.com/zFitness/nx2arm/issues/264) | 0.4.1@7f7871ab | verified | 0/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01003EF007ABA000) |
| `0100453019AA8000` | 异度神剑 X 决定版 / Xenoblade Chronicles X: Definitive Edition | [nx2arm#276 case file (app 0.5.0-alpha01): shader_split.py reads stage 5 as compute for this title ID, and build_ipa_from_nsp.py treats the split-table mismatch as non-fatal for this title ID (the older phone reader skips the 10,403 registered NVN2 tables while finding the 12,435 Maxwell shaders). Overlay-only; the phone profile is unchanged. Split test on PC: 12,435 shaders, 9,577 variation pairs. Reporter ported and test-played the game successfully on a Samsung Z Fold 8.](https://github.com/zFitness/nx2arm/issues/276) | 0.5.0-alpha01 | verified | 0/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100453019AA8000) |
| `010059C002AC2000` | 我的世界:故事模式 完整版 / Minecraft: Story Mode - The Complete Adventure | [nx2arm#263 case file (app 0.4.1-alpha07): three blockers fixed and verified on a Legion Y700 (SD 8 Gen 3 / Adreno 750, Turnip) - steady 60 fps, 0 dropped frames, 0 audio underruns. The shader split found 0 shaders (stage 4/7): the 2,755 raw NVN shaders sit in Telltale .ttarch2 archives (NCTT/ZCTT raw-deflate 64 KB pages, inner 4ATT index) around a nested .t3fxpack; shader_split.py gains the ttarch_open/ttarch_members/tt_shaders/ttarch_shaders reader gated by the ZCTT/NCTT magic (2,695 unique shaders: 246 vs, 2,449 ps). The boot abort at 0.490 s (Break#1 in CreateAliasStackUnsafe): the pre-release nnSdk-0_12_17-Release hardcodes Horizon 1.0 AddressSpaceAllocator bounds instead of querying svcGetInfo - hle_svc.c / hle_os.c export svc_stack_range / svc_as_front_range and remap the C1/C2 calls by HLE_FORCE hooks, and dm_sdk_major() / DM_SDK_OLD now distinguish -1 (missing) from major 0 (SDK 0.x). The boot abort at 0.474 s (RenderDevice_NX::InitDevice, "NVN SDK not supported by current driver"): the game enforces NVN major 52 minor > 31 while DM_SDK_OLD defaulted to 53.313 - the profile pins device_api 52.32. Overlays are written against the frozen arm trunk 7f7871ab the alpha07 payload ships.](https://github.com/zFitness/nx2arm/issues/263) | 0.4.1@7f7871ab | verified | 5/6 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010059C002AC2000) |
| `01006DC010326000` | 勇气默示录II / BRAVELY DEFAULT II | [nx2arm#257 case file (app 0.4.1-alpha07): uepak.py gains a Zstd decoder and the inline layout for version-8 paks without a .ushaderbytecode library, shader_split.py stops treating every v8 file as a UE 4.22 shader library, build_ipa_from_nsp.py takes the tables as they come when the profile ships none. game.tsv sets the Unreal heap keys (mem_reserve/mem_alias/mem_stack/app_pool) and the tex_flush/tex_dirty uploads (same as OCTOPATH TRAVELER). 33,335 shaders split; play-verified on a Galaxy Z Fold 8 (Adreno 840) by the reporter, built with both the PC tool and the phone app. Overlays are written against the frozen arm trunk 7f7871ab the alpha07 payload ships.](https://github.com/zFitness/nx2arm/issues/257) | 0.4.1@7f7871ab | verified | 4/3 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01006DC010326000) |
| `01006FE005B6E000` | 傲气雄鹰重载 / Sky Force Reloaded | #475 | 0.4.1 | verified | 8/25 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01006FE005B6E000) |
| `0100A8E016236000` | 卡比的美食节 / Kirby's Dream Buffet | AI fix session 2026-12-05 (device app, in-game agent; player chose the backport route at approval): upstream seedds/nxnative#1569 (commit 2925d7af) fixes this same crash on the same build; the config lands upstream's patches.py unchanged plus the MATCH_STUBS mechanism it requires (nso_match.py / patch_nso.py / build_ipa_from_nsp.py backport) | 0.4.1@7f7871ab | verified | 9/3 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100A8E016236000) |
| `0100B3F000BE2000` | 宝可梦铁拳DX / Pokkén Tournament DX | [nx2arm#241 casefile (app 0.4.1-alpha06), AI fix session 2026-12-03: the overlay rewriter lookback cap 64->128 lets the port build all 8 stages; the env/driver/font repointing and the 14 captured shaders stay pack-local (no config change). nx2arm#255 casefile (app 0.4.1-alpha07): re-port durability landed 2026-12-05 - the config now carries the 25 run-time capture bins, a 29-entry shader supplement (shaders.dmsv) and phone_port.py overrides (pull_captures seeding without adb, shaders() supplement merge, data() env repair with the full-path Turnip Gen8 V39 row, MT-replay forcing) so every re-port reproduces the verified-good 183-key bundle; three config re-ports proved it, the player interim runs booted and rendered, the confirming battle run is the last gate.](https://github.com/zFitness/nx2arm/issues/241) | 0.4.1@7f7871ab | verified | 0/28 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100B3F000BE2000) |
| `0100B9C012706000` | 跳绳挑战 / Jump Rope Challenge | AI fix session 2026-12-05 (device app, in-game agent): the pdm play-statistics query reached the SDK's own implementation because only the other overload was hooked; one added HLE_FORCE overload hook in hle_offline.c closes it | 0.4.1@7f7871ab | verified | 0/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100B9C012706000) |
| `0100BDC00A664000` | 假面骑士巅峰乱斗 / KAMEN RIDER CLIMAX SCRAMBLE | [nx2arm#242 casefile (app 0.4.1-alpha06), AI fix session 2026-12-03: null-check cut in the IL2CPP boot asset-loader completion step via the profile patches.py (3 rewriter cuts, verified in-game by the player), plus the run-time-captured GPU-skinning compute shader merged into the bundle. Supersedes the engine-file approach of nx2arm#230. nx2arm#254 casefile (app 0.4.1-alpha07): re-port-wipe regression closed 2026-12-05 - datapack.build rebuilds the pack whole and on the phone pull_captures is a no-op (no adb on ARM64 Linux), so a fresh work folder lost the GPU-skinning compute shader 279a6ee684fe9120 and characters went invisible again. The config now carries the capture bin and a phone_port.py pull_captures override that seeds the work folder from the config-carried captures; the player's re-port with the build pack regenerated the launch-crash cut byte-identical and the restored 4395-shader bundle awaits one battle run to re-confirm (both fixes were in-game verified 2026-12-03).](https://github.com/zFitness/nx2arm/issues/242) | 0.4.1@7f7871ab | verified | 9/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100BDC00A664000) |
| `0100FB701C48C000` | 鬼谷八荒 / Tale of Immortal | on-device fix session 2026-12-02 (config_write, serial lock) | 0.4.1@9838a1a8 | verified | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100FB701C48C000) |
| `01002A000CD48000` | 生化危机6 / Resident Evil 6 | Downloads build pack 生化危机6.zip, AI fix session 2026-12-02: jump-table window fix in the rewriter; compile-verified only | 0.4.1@9838a1a8 | compile-verified | 10/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01002A000CD48000) |
| `0100FD401AB0E000` | 真女神转生V 复仇 / SHIN MEGAMI TENSEI V: VENGEANCE | [nx2arm#256 case file (app 0.4.1-alpha07): the pipeline saw no shader sources for this shape (ue_decode, oodle_packs and legacy_decoder_paks all empty), so the split ran without a decoder and 8 forked children red-stopped on the first Oodle block. uepak.oodle_inline_paks detects the shape; phone_port builds dmhost as a tool (the phone app's porter IS the device) and hands DM_OODLE_HOST / DM_OODLE_MODULES to the split; pipeline.py stops a PC port with the word of it. Re-run green: 19,746 shaders in 18:30, Vulkan shaders 19,942 in 3:52, data pack 43 files 0.4 GB, full build ~27 min (config 0100FD401AB0E000--20261206-205341). Stage 1 only: the profile is provisional and the first player run (stage 2) is pending; seedds #1034/#2345 (tutorial-battle softlock) may apply. Overlays are written against the frozen arm trunk 7f7871ab the alpha07 payload ships.](https://github.com/zFitness/nx2arm/issues/256) | 0.4.1@7f7871ab | compile-verified | 0/3 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100FD401AB0E000) |
| `01000F1021FB0000` | 勇者斗恶龙怪兽篇4 / DRAGON QUEST MONSTERS: The Withered World | Downloads build pack 勇者斗恶龙怪兽仙境4-config.zip (2026-12-03): the 0xe15/audren:u SIGABRT and the nntimeStartup clock fixes, offline-verified only | 0.4.1@7f7871ab | pending | 0/3 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01000F1021FB0000) |
| `01001B300B9BE000` | 暗黑破坏神3 / Diablo III: Eternal Collection | Community gamespec pack (source gamespec, title 导入 2026-12-02): d3cpk.py (new file, base state unknown) and a shader_split.py overlay whose base digest matches none of this repo's pinned trees - the overlay set is carried as it is; carried in the community bundle 构建包直接可以导入使用 (2026-12-05) | 0.4.1 | pending | 2/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01001B300B9BE000) |
| `01001C500E72E000` | 创世小玩家2 / Dragon Quest Builders 2 | zFitness/nx2androidX issue 附件（01001C500E72E000-gamespec.zip） | 0.4.1@c66455cb | pending | 2/7 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01001C500E72E000) |
| `010024B00F9D0000` | 泰拉瑞亚 / Terraria | 泰拉瑞亚010024B00F9D0000-gamespec | 0.4.1@c66455cb | pending | 0/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010024B00F9D0000) |
| `010029B018432000` | Ghost Trick: Phantom Detective | #496 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010029B018432000) |
| `01002CD00A51C000` | Baba Is You | #497 | 0.4.1@99c66f25 | pending | 8/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01002CD00A51C000) |
| `01004B10157F2000` | 女神异闻录5 皇家版 / Persona 5 Royal | 女神异闻录5r_1.0.2修复构建闪退部分黑屏贴图错误01004B10157F2000-gamespec | 0.4.1@c66455cb | pending | 0/6 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01004B10157F2000) |
| `01004BE012954000` | 影之诗巅峰对决 / Shadowverse: Champion's Battle | zFitness/nx2androidX issue 附件（01004BE012954000-gamespec.zip） | 0.4.1@c66455cb | pending | 0/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01004BE012954000) |
| `01006C100EC08000` | 我的世界：地下城 / Minecraft Dungeons | zFitness/nx2androidX issue 附件（01006C100EC08000-gamespec.zip） | 0.4.1@c66455cb | pending | 2/4 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01006C100EC08000) |
| `01006C300E9F0000` | 勇者斗恶龙11S / Dragon Quest XI S | Migrated from the player's previous app installation (source migrate, title 迁移 2026-12-02): two porter overlays whose base digests match none of this repo's pinned trees - carried as it is; carried in the community bundle 构建包直接可以导入使用 (2026-12-05) | 0.4.1 | pending | 0/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01006C300E9F0000) |
| `01007300020FA000` | 异界锁链 / Astral Chain | Migrated from the player's previous app installation (source migrate, title 迁移 2026-12-02): a patch_nso.py overlay only, base_refs exact against the frozen trunk 7f7871ab; carried in the community bundle 构建包直接可以导入使用 (2026-12-05) | 0.4.1@7f7871ab | pending | 0/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01007300020FA000) |
| `01007B5017A12000` | 师父 / Sifu | AI fix session (source ai-fix): the Sifu build stopped at the rewrite stage - an adr/adrp inside an exclusive window is materialised instead of copied; carried in the community bundle 构建包直接可以导入使用 (2026-12-05) | 0.4.1@7f7871ab | pending | 0/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=01007B5017A12000) |
| `010092A0172E4000` | 双人成行 / It Takes Two | zFitness/nx2androidX#44 |  | pending | 9/12 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=010092A0172E4000) |
| `0100A83022A22000` | 绝对魔权 / Absolum | AI fix session (source ai-fix): build-ID verification for Absolum v1.0.0+update 1.23 (v393216); carried in the community bundle 构建包直接可以导入使用 (2026-12-05) | 0.4.1@7f7871ab | pending | 2/1 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100A83022A22000) |
| `0100C2500FC20000` | 喷射战士3 / Splatoon 3 | 喷射战士3v12.0.0修复黑屏0100C2500FC20000-gamespec | 0.4.1@c66455cb | pending | 0/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100C2500FC20000) |
| `0100C5601A2E2000` | 星之海洋 第二个故事R / STAR OCEAN THE SECOND STORY R | 星之海洋第二个故事R修复存档界面字体丢失-gamespec | 0.4.1@c66455cb | pending | 1/3 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100C5601A2E2000) |
| `0100E8B028B54000` | 空之轨迹 the 2nd / Trails in the Sky the 2nd | Profile-table config from the working archive (source import): the ten tables are byte-identical to the working archive except shader_facts.tsv, rebuilt to 9224 rows (split compute rows + manual fragment-output rows); PR #649 and the case's engine changes are already in the tree at 0.4.1@99c66f25, so the config carries no overlay (overlay copies are archived separately); title 空之轨迹 the 2nd：PR #649 与档案表重建（合并） | 0.4.1@99c66f25 | pending | 11/0 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100E8B028B54000) |
| `0100F3E024DFC000` | Another Eden Begins | #418 | 0.4.1@99c66f25 | pending | 8/2 | [issue](https://github.com/zFitness/nx2a-config-packages/issues?q=0100F3E024DFC000) |
<!-- GAMES:END -->

来源：上游未合并 PR（`shirai91/nx2android`）、社区 gamespec 修复包、本 fork 的 OPEN PR。撞 tid 的合并记录与待办见 `porting-notes/`。
