# fork PR #44 (It Takes Two): porter/pipeline.py —— 已判定取代，无需移植

**结论（2026-12-02）：不移植。** PR 的 pipeline.py 增量（`device_ue_inline` + `device_ue_programs`
运行时程序抓取）与本线 `unreal-inline-chain` 变更是同一工作的两个迭代，本线实现更新且已验证：

| PR #44 的做法 | 本线的实现（已落地） |
|---|---|
| `device_ue_programs`：DM_NVN_SHDUMP 抓运行时程序 | `unreal-inline-chain` 任务 9.4 [x]：同一机制（`nvnProgramSetShaders` + `DM_NVN_SHDUMP`），抓到 **1,567 个程序（820 像素 / 77 顶点 / 670 计算）**——与 PR 描述的数字完全一致 |
| `device_ue_inline`：内联 cooked 包解码 | `uepak.form() == 'inline'` + `device_ue_legacy`（DQ XI S 已走通）+ 切分器直读内联记录 |
| `ue_done` 三目录 stamp | 本线 stamp 语义已在 unreal-inline-chain 内实现 |

三方合并冲突的根本原因：PR 基于 5824b8f6（2026-11-19），本线 pipeline.py 此后经
unreal-inline-shaders / unreal-inline-chain 两个变更重写同一区域——**合并它反而会回退本线已验证的实现**。

PR 的独特价值（档案表 9 项 + gfx overlay 12 项）已正常入包 `configs/010092A0172E4000/`，不受影响。

---以下为原始记录---

PR 基于 5824b8f6，其 pipeline.py 增量（+126/-9）与本线冲突时的原始 diff 曾记录于此（已删除，
需要时从 fork 的 `refs/pull/44/head` 重新取：`git diff $(git merge-base arm pr-fork-44) pr-fork-44 -- porter/pipeline.py`）。
