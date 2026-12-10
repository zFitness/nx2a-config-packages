# Player game reports

**English** | [简体中文](#玩家游戏报告)

Compatibility reports from the [nx2arm issue tracker](https://github.com/zFitness/nx2arm/issues) with the `game report` label: players reporting how a game runs on their device, in their own words. Collected here so the community can see what plays before building. Newest first. This file is maintained by hand — add one row per issue, cite the issue, never the reporter's name.

Status: ✅ plays through · ⚠️ plays, with issues · ❌ does not get into the game

A title ID linking to `configs/` means a build config exists for that game (see the [game list](README.md#game-list)); the others run with a freshly built runtime, no config.

| Date | Report | Game | Title ID | Device | App | Status | Notes |
|---|---|---|---|---|---|---|---|
| 2026-12-09 | [#280](https://github.com/zFitness/nx2arm/issues/280) | The Knight Witch (1.0.5) | `0100E8501816E000` | Retroid Pocket Duo (Adreno 722) | 0.5.0-alpha01 | ❌ | Title screen works; crashes after a save slot is selected and the game starts loading; log attached |
| 2026-12-09 | [#279](https://github.com/zFitness/nx2arm/issues/279) | Zero Gunner 2 (1.0.3) | `0100A6A00894C000` | Retroid Pocket Duo (Adreno 722) | 0.5.0-alpha01 | ✅ | Plays from the title all the way through at a steady 60 fps; screenshot and log attached |
| 2026-12-07 | [#258](https://github.com/zFitness/nx2arm/issues/258) | The Legend of Zelda: Tears of the Kingdom 塞尔达王国之泪 (1.4.3) | `0100F2C0115B6000` | Redmi Note 12 Turbo (Adreno 7xx) | (unstated) | ✅ | Screenshots attached; frame rate unstable — complex scenes drop to ~20 fps, 60 not held |
| 2026-12-06 | [#253](https://github.com/zFitness/nx2arm/issues/253) | DRAGON QUEST MONSTERS: The Withered World 勇者斗恶龙怪兽篇4 (1.0.0 + update 1.0.1) | [`01000F1021FB0000`](configs/01000F1021FB0000) | Galaxy S24 Ultra (Turnip 27.0.0) | 0.4.1-alpha07 | ✅ | Play-verified over multiple sessions; 30-60 fps with or without LSFG, 50-60 °C docked; in-game version still reads 1.0.0 with the update applied |
| 2026-12-06 | [#249](https://github.com/zFitness/nx2arm/issues/249) | Manifold Garden (1.04) | `0100361009B1A000` | Retroid Pocket 6 (SD 8 Gen 2) | 0.4.1-alpha07 | ✅ | Steady 30 fps; frame generation gives a smooth 60 fps with minor visual glitches; log attached |
| 2026-12-06 | [#250](https://github.com/zFitness/nx2arm/issues/250) | COCOON (1.0.0) | `01002E700C366000` | Moto X40 (SD 8 Gen 2, Turnip Gen8 V39) | 0.4.1-alpha07 | ❌ | Crashes at start; log attached (reporter notes it runs in another emulator) |
| 2026-12-03 | [#239](https://github.com/zFitness/nx2arm/issues/239) | Into the Breach (1.2.27) | `010057D00B612000` | Retroid Pocket Duo (Adreno 722) | 0.4.1-alpha06 | ✅ | Steady 60 fps; screenshot and log attached |
| 2026-12-03 | [#237](https://github.com/zFitness/nx2arm/issues/237) | Apollo Justice: Ace Attorney Trilogy (1.0.1) | `010020D01B890000` | Galaxy S26 Ultra | 0.4.0 | ⚠️ | AA5/AA6 (3D, RE Engine-era backgrounds) lose 3D assets and backgrounds; AA4 (2D) unaffected; screenshot attached |
| 2026-12-03 | [#235](https://github.com/zFitness/nx2arm/issues/235) | Shepherd's Crossing (1.0.0) | `010055D01B67C000` | POCO F1 | 0.4.1-alpha06 | ⚠️ | Runs smoothly at 30 fps but freezes after the Redfox fight and again after the credits |
| 2026-12-03 | [#234](https://github.com/zFitness/nx2arm/issues/234) | Xenoblade X: Definitive Edition (2.0.0) | `0100453019AA8000` | vivo V30 5G | (unstated) | ❌ | Reporter: not booting; asks for an updated port |
| 2026-12-01 | [#217](https://github.com/zFitness/nx2arm/issues/217) | Captain Toad: Treasure Tracker (1.4.2) | `01009BF0072D4000` | (SD 7 Gen 4) | 0.4.1-alpha04 | ⚠️ | 60 fps, plays through; tilt/gyroscope motion stopped working (worked on 0.4.0-alpha03) |
| 2026-11-30 | [#200](https://github.com/zFitness/nx2arm/issues/200) | High On Life (1.0.5) | `0100C1101EE5A000` | Retroid Pocket 6 (SD 8 Gen 2) | 0.4.1-alpha02 | ✅ | 30 fps stable, rare dips to 25; seconds-long freeze when entering a new zone |
| 2026-11-30 | [#196](https://github.com/zFitness/nx2arm/issues/196) | Kirby and the Forgotten Land 星之卡比 探索发现 (1.1.0) | `01004D300C5AE000` | Redmi K80 | 0.4.1-alpha03 | ⚠️ | Plays for days but crashes abruptly now and then; log attached |
| 2026-11-28 | [#187](https://github.com/zFitness/nx2arm/issues/187) | Duel Princess (1.0.0) | `0100EDD016562000` | Realme GT Neo5 (SD 8+ Gen 1) | 0.4.1-alpha02 | ✅ | 60 fps stable, flawless per the reporter; screenshot and log attached |
| 2026-11-28 | [#186](https://github.com/zFitness/nx2arm/issues/186) | Chrono Ark Deluxe Edition (1.0.7) | `010048F0251E6000` | Realme GT Neo5 (SD 8+ Gen 1) | 0.4.1-alpha02 | ⚠️ | 60 fps smooth, no black/screen corruption, but missing textures, NPCs vanish or misplace in the main city, no character portraits in battle; log attached |
| 2026-11-27 | [#175](https://github.com/zFitness/nx2arm/issues/175) | Rune Factory 5 (1.0.0) | `010014D01216E000` | Redmi 15 | 0.4.1-alpha02 | ❌ | Force close at start; log attached |
| 2026-11-16 | [#22](https://github.com/zFitness/nx2arm/issues/22) | FINAL FANTASY RESONANCE (1.0.1) | `0100606026F12000` | LG V60 (SD 865, Adreno 650) | 0.3.0-alpha14 | ⚠️ | Boots and runs (PC + ADB hybrid port; the app-only port crashed at the shader split back then); 30 fps or less, VFX render wrong in places |
| 2026-11-16 | [#21](https://github.com/zFitness/nx2arm/issues/21) | One Piece: Pirate Warriors 4 海贼无双4 (experimental build) | `010089C00DA6A000` | Honor Magic6 Pro | 0.3.0-alpha14 | ✅ | Playable; black shadows on alpha12, correct after rebuilding on alpha14; log attached |

---

# 玩家游戏报告

**English** | [简体中文](#player-game-reports)

来自 [nx2arm issue 区](https://github.com/zFitness/nx2arm/issues) `game report` 标签的兼容性报告：玩家按自己的实机情况汇报游戏运行状况，原样收录，供社区在构建前参考。新的在前，手工维护——一个 issue 一行，只引用 issue，不点名报告人。

状态：✅ 通关可玩 · ⚠️ 可玩但有缺陷 · ❌ 进不了游戏

title ID 链接到 `configs/` 表示该游戏已有构建配置（见[游戏列表](README.zh-CN.md#游戏列表)）；其余为现场构建运行时直接跑，无需配置。

| 日期 | 报告 | 游戏 | Title ID | 设备 | 应用版本 | 状态 | 备注 |
|---|---|---|---|---|---|---|---|
| 2026-12-09 | [#280](https://github.com/zFitness/nx2arm/issues/280) | The Knight Witch（1.0.5） | `0100E8501816E000` | Retroid Pocket Duo（Adreno 722） | 0.5.0-alpha01 | ❌ | 标题画面正常，选存档后进入实际游戏时崩溃；附日志 |
| 2026-12-09 | [#279](https://github.com/zFitness/nx2arm/issues/279) | Zero Gunner 2（1.0.3） | `0100A6A00894C000` | Retroid Pocket Duo（Adreno 722） | 0.5.0-alpha01 | ✅ | 从标题到通关全程可玩，稳定 60 帧；附截图与日志 |
| 2026-12-07 | [#258](https://github.com/zFitness/nx2arm/issues/258) | 塞尔达王国之泪 (1.4.3) | `0100F2C0115B6000` | Redmi Note 12 Turbo（Adreno 7xx） | 未填 | ✅ | 附截图；帧率不稳定——复杂场景掉到约 20 帧，锁不住 60 |
| 2026-12-06 | [#253](https://github.com/zFitness/nx2arm/issues/253) | 勇者斗恶龙怪兽篇4（1.0.0 + 补丁 1.0.1） | [`01000F1021FB0000`](configs/01000F1021FB0000) | 三星 S24 Ultra（Turnip 27.0.0） | 0.4.1-alpha07 | ✅ | 多次长时间游玩稳定；带不带 LSFG 都是 30-60 帧，底座模式 50-60 °C；打了补丁游戏内仍显示 1.0.0 |
| 2026-12-06 | [#249](https://github.com/zFitness/nx2arm/issues/249) | Manifold Garden（1.04） | `0100361009B1A000` | Retroid Pocket 6（骁龙 8 Gen 2） | 0.4.1-alpha07 | ✅ | 稳定 30 帧；开帧生成顺滑 60 帧，仅有轻微画面瑕疵；附日志 |
| 2026-12-06 | [#250](https://github.com/zFitness/nx2arm/issues/250) | COCOON（1.0.0） | `01002E700C366000` | Moto X40（骁龙 8 Gen 2，Turnip Gen8 V39） | 0.4.1-alpha07 | ❌ | 开局崩溃；附日志（报告人称在另一模拟器可正常游玩） |
| 2026-12-03 | [#239](https://github.com/zFitness/nx2arm/issues/239) | Into the Breach（1.2.27） | `010057D00B612000` | Retroid Pocket Duo（Adreno 722） | 0.4.1-alpha06 | ✅ | 稳定 60 帧；附截图与日志 |
| 2026-12-03 | [#237](https://github.com/zFitness/nx2arm/issues/237) | 逆转裁判 4/5/6 合集（1.0.1） | `010020D01B890000` | 三星 S26 Ultra | 0.4.0 | ⚠️ | 5/6 代（3D 场景、RE Engine 时代背景）丢失 3D 素材与背景；4 代（2D）不受影响；附截图 |
| 2026-12-03 | [#235](https://github.com/zFitness/nx2arm/issues/235) | 牧场之十字路 / Shepherd's Crossing（1.0.0） | `010055D01B67C000` | POCO F1 | 0.4.1-alpha06 | ⚠️ | 30 帧流畅，但打完 Redfox 后卡死，通关制作名单后再卡死 |
| 2026-12-03 | [#234](https://github.com/zFitness/nx2arm/issues/234) | 异度神剑 X 决定版（2.0.0） | `0100453019AA8000` | vivo V30 5G | 未填 | ❌ | 报告人称无法启动，请求更新移植 |
| 2026-12-01 | [#217](https://github.com/zFitness/nx2arm/issues/217) | 马力欧奇诺比奥队长（1.4.2） | `01009BF0072D4000` | （骁龙 7 Gen 4） | 0.4.1-alpha04 | ⚠️ | 60 帧通关可玩；陀螺仪/体感失灵（0.4.0-alpha03 上正常） |
| 2026-11-30 | [#200](https://github.com/zFitness/nx2arm/issues/200) | High On Life（1.0.5） | `0100C1101EE5A000` | Retroid Pocket 6（骁龙 8 Gen 2） | 0.4.1-alpha02 | ✅ | 稳定 30 帧，偶尔掉到 25；进新区域时卡顿数秒 |
| 2026-11-30 | [#196](https://github.com/zFitness/nx2arm/issues/196) | 星之卡比 探索发现（1.1.0） | `01004D300C5AE000` | Redmi K80 | 0.4.1-alpha03 | ⚠️ | 玩了几天，时不时突然崩溃；附日志 |
| 2026-11-28 | [#187](https://github.com/zFitness/nx2arm/issues/187) | Duel Princess（1.0.0） | `0100EDD016562000` | 真我 GT Neo5（骁龙 8+ Gen 1） | 0.4.1-alpha02 | ✅ | 60 帧稳定，报告人称完美无问题；附截图与日志 |
| 2026-11-28 | [#186](https://github.com/zFitness/nx2arm/issues/186) | 克罗诺阿克 豪华版 / Chrono Ark（1.0.7） | `010048F0251E6000` | 真我 GT Neo5（骁龙 8+ Gen 1） | 0.4.1-alpha02 | ⚠️ | 60 帧流畅、无黑屏花屏，但有贴图丢失，主城 NPC 消失错位，战斗中不显示角色立绘；附日志 |
| 2026-11-27 | [#175](https://github.com/zFitness/nx2arm/issues/175) | 符文工厂 5（1.0.0） | `010014D01216E000` | Redmi 15 | 0.4.1-alpha02 | ❌ | 开局强制退出；附日志 |
| 2026-11-16 | [#22](https://github.com/zFitness/nx2arm/issues/22) | FINAL FANTASY RESONANCE（1.0.1） | `0100606026F12000` | LG V60（骁龙 865，Adreno 650） | 0.3.0-alpha14 | ⚠️ | 可启动可游玩（当年用 PC+ADB 混合管线；仅用 app 移植在 shader split 崩溃）；30 帧或更低，部分特效渲染异常 |
| 2026-11-16 | [#21](https://github.com/zFitness/nx2arm/issues/21) | 海贼无双4（实验型编译） | `010089C00DA6A000` | 荣耀 Magic6 Pro | 0.3.0-alpha14 | ✅ | 可游玩；alpha12 阴影全黑，alpha14 重建后正常；附日志 |
