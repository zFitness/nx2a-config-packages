# nx2a-config-packages

nx2Arm（Android Switch 模拟器）的**按游戏适配构建配置仓库**：一个 title ID 一个目录，玩家从发版资产或本仓库取包导入即用，不需要 AI。

A curated repository of per-game build configs for nx2Arm. One title ID, one config. Players import and build — no AI required.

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

1. 从 [Releases](../../releases) 或 `index.md` 找到你的游戏，取配置 zip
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

## 来源与现状

**首批入库（2026-12-02）**：46 个配置 = 上游未合并 PR 35 个 + 社区 gamespec 9 个 + 本 fork OPEN PR 2 个。

- **上游源**：`shirai91/nx2android`，报表覆盖 PR #359–#722（2026-12-01 生成，见主仓库 `my-docs/upstream-feat-profile-pr-files.md`）。2026-12-02 复查：**无新 PR**（最新仍是 #722），报表内 17 个 OPEN feat(profile) PR 状态无一变化。下次发版门禁时复查。
- **本 fork 源**：`zFitness/nx2androidX` 的 OPEN 游戏 PR——#44 双人成行、#15 塞尔达旷野之息已入库；#44 的 `porter/pipeline.py` 冲突已判定**被本线 unreal-inline-chain 实现取代，无需移植**（证据见 `porting-notes/fork-pr44-pipeline.md`）。
- **撞 tid 已合并（2026-12-02，`ingest --update` 三方合并）**：傲气雄鹰、勇者斗恶龙3、歧路旅人2、P5R 60帧版、fork PR #105/#101/#131——重叠文件干净合并 8 项，profile 取设备验证版，其余 5 个冲突是平行实现（保留设备验证版，待门禁真机对比，见 `porting-notes/`）。
- **拒收 2 个**：宝可梦传说 阿尔宙斯（二进制 main 补丁，非源码修复）、任天堂全明星大乱斗（整包只有一个 iOS 构建脚本，无可用构建输入）。
- **双名待补**：29 个上游游戏缺中文名（`python3 tools/build_index.py` 会列出），欢迎 PR 补。
