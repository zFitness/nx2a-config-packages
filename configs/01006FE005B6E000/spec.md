# Sky Force Reloaded（傲气雄鹰重载）金手指配置包

01006FE005B6E000 · v1.1.1（v196608，build `f35d3df7cc780649936627e857327153`）· 基线 0.4.1 工具树

## 这个配置是什么

原生暂停菜单新增第 6 个页签「金手指 / Cheats」：

- **Enable cheats 总开关**——每次启动游戏默认关（坏代码集不会锁死下次启动）；打开后本run应用保存的逐条开关
- **每个条目一行**，逐条开关，状态按 游戏+build 记忆在数据包 `cheats/<build 16 位>.enabled`
- 引擎是上游 shirai91/nx2android **PR #475** 的 hle_cheats.c（Atmosphère 格式，dmnt 语义），移植适配本线的 5 签菜单 → 6 签
- 同时继承了 `01006FE005B6E000--upstream-pr385` 的全部修复（profile 表 + patches.py 的 SIGSEGV cut + hle_account/hle_oe/unityfs 修复）——出问题随时切回那个配置

## 怎么构建

无需原始游戏文件，原地重建运行库：

```
python3 -m porter rebuild-runtime files/ports/SkyForceReloaded-data --config 01006FE005B6E000--skyforce-arcade
```

App 的「更新运行库」入口走同一通道（选这个配置）。

## 金手指文件（玩家自备）

引擎按 **build ID 前 16 位** 找文件：数据包的 `cheats/f35d3df7cc780649.txt`。

- 社区库 switch-cheats-db 有这个 build 的 6 条；仓库在本配置旁附了一份拷贝：[`extras/01006FE005B6E000/cheats-f35d3df7cc780649.txt`](../../extras/01006FE005B6E000/cheats-f35d3df7cc780649.txt)，放到数据包的 `cheats/` 文件夹即可（该目录还附带 2x 字库 `ui.bin` 与其 OFL 许可证，见那里的 README）
- 条目：P1/P2 无敌、无限星星（游戏货币，买断机库升级的关键）、无限激光、无限超级炸弹、无限护盾——**全部是数据写**（指针链 + 内存写入）
- 放好文件后进游戏 → 暂停菜单 → 金手指页签 → Enable cheats → 逐条开

## overlay 清单

| 文件 | 职责 |
|---|---|
| `dm/host/hle_cheats.c` | 金手指引擎（新增文件；每帧应用 + ~60Hz 线程 + 状态文件） |
| `dm/host/dm.h` / `dm_input.h` | 引擎 API 声明 |
| `dm/host/hle_svc.c` | 堆的免洞读写（g_map_lock 下）+ SetHeapSize 加锁 |
| `dm/host/hle_hid.c` | 按键掩码（dm_cheats_keys，条件类金手指用） |
| `dm/host/main.c` / `hle_lifecycle.c` | init / 退出挂点（各一行） |
| `dm/host/loader.c` | dm_module_dir（引擎读 main.changed.tsv 用） |
| `dm/gfx/nvn/hle_nvn.c` | 每帧挂点一行 |
| `dm/android/overlay_layout.h` | 第 6 签：OVM_TABS 6、金手指条目行 |
| `dm/android/front_android.c` | 菜单动作、总开关节、状态位复用（bit 28） |
| `dm/android/gfx_vk_present.c` | 金手指行的绘制（开关/标签/禁用态） |
| `dm/games/01006FE005B6E000/patches.py` 等 4 项 | 继承自 upstream-pr385 的工程修复 |

## 验证记录

- 宿主单元测试：hle_cheats 162/162 通过（PR #475 的 t_cheats，含 on/off 对、状态记忆、changed.tsv 拒写）
- 编译：Mac（NDK r30）与设备（payload 工具链）各 203 源 0 失败，libdmhost.so 链接通过
- 真机（Legion Y700，2026-12-06）：rebuild-runtime 零漂移，运行库原子替换，第 6 签与 6 条金手指实机可用

## 按键美化（skyforce 主题包）

随本配置分发（overlay 内 `themes/skyforce/` + `themes.tsv` 行）：

- **弹幕专用**：只保留 大移动摇杆、A/B/X/Y 四键（火力 + 三个道具）、菜单按钮；右摇杆、L3/R3、L/ZL/R/ZR、±、十字键全部**不渲染也不可触**（主题不含其 sprite，加载主题后无轮廓回退）
- 配色：军灰底 + 信号橙（#ff8a3c），按住时橙色辉光；摇杆虚线光环 + 暖色摇杆帽
- **按键标注游戏动作**（实机逐键验证：A=开火，B=巨型炸弹，X=激光，Y=护盾；Switch 按位置映射，与 Xbox 版交错）：A→火，B→弹，X→激，Y→盾
- 布局位置沿用 ergo（摇杆左下、按键簇右下）；玩家仍可在 菜单 → 手柄 → 编辑布局 里微调位置与浓淡
- 已移植的包：主题三件套（theme.tsv + tablet.png + phone.png）放进数据包 `overlay/` 即生效（重启游戏）；新移植由 themes.tsv 行自动带入

## 菜单字体（2x 高清位图字库）

原生菜单文字从 12px 像素字（3-4 倍放大的"像素味"）换成**思源黑体 SC Medium**（SIL OFL 1.1，可随包分发）烘制的 2 倍分辨率位图字库：

- 38,131 字形（33,308 汉字，覆盖集与原字库完全一致，零回退）；em 24px、大写字高 18 行；3.1 MB
- overlay 改动：`pixel_font.h` 的 PF_CAP 9→18（全部菜单字号由它推导，视觉尺寸不变、锐度翻倍）、`pixel_font_latin1.h` 按新字库重生成、`overlay_theme.c` 字库**数据包优先**（数据包 `font/ui.bin` 先读，APK 兜底）
- 交付：`ui.bin`（随包附带）放进数据包的 `font/` 文件夹；重建运行库后重启游戏生效
- 已知：DM_VK_TESTCARD 调试测试卡的字号会随之变大（仅调试用）；宿主回退字体（无 ui.bin 时）与 fallback 一致（同一字库切 Latin-1）

## 已知边界

- `main.changed.tsv`（rewriter 禁写清单，PR #475 的代码写安全网）**未移植**：指向游戏代码的金手指会被引擎整体拒绝；本游戏 6 条全是数据写，不受影响。要跑代码写类金手指需先补 patch_nso.py 的 changed.tsv 发射
- 「按键美化」：见上方 skyforce 主题包一节
- 宽屏：游戏自带 Widescreen 选项（设置菜单），行为是拉伸铺满；真原生宽屏（更宽渲染）未做
- overlay 基线是对 0.4.1 工具树的（base_refs exact）；工具树更新后 rebuild 会提示漂移，届时 rebase
