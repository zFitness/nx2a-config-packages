# fork PR #101（Bayonetta 3，PKZ Oodle）→ configs/01004A4010FEA000 的合并冲突

**状态（2026-12-02）：保留条目现有版本（社区 #171，设备验证过），PR 增量待门禁评估。**

- `porter/cli.py` 的 `--skip-oodle` 诊断开关（+4 行，跳过 Oodle 解码的 shakeout 构建）是本线没有的独特功能，
  值得移植到**主仓库**（不是配置仓库）——冲突只因 arm 的 cli.py 已移动。
- `porter/pipeline.py`（+44/-15）与 `shader_split.py`：条目版（社区）与 PR 版是同一 PKZ Oodle 支持的
  两个平行实现，需要真机对比才能取舍——进门禁的 AI 重跑/验证流程。
- 已入库：profile_guess.py（无冲突新增）。
