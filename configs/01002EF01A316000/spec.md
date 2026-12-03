# Brotato (01002EF01A316000) case file
(Chinese release name: 土豆兄弟)

## Symptoms

Update 1.1.15.4 (v851968) built and launched to a **black screen with sound**: the game logic
ran (Godot 3.6.1 initialized, the menu code executed, saves were written), audio played and
frames presented at a steady 60 fps — but only ~2 draws per frame, 0.1 ms of GPU time and zero
texture uploads. After the shader fix the picture appeared but was **vertically flipped**
(the engine logos were the right way up, the menus upside down).

## Root causes (three)

1. **Almost no shaders were split** (3 of the 144 the game needs). Two gaps in the split:
   - `boot.hvp` — Blobfish's SERZ material packages (LZO1X entries) — had no reader;
   - the 112 offline programs in `main` all failed with "no code area … left out": the code
     builds no address for them, and `raw_shaders` had no neighbour-rule fallback.
2. **Touch history gap**: `GetTouchScreenStates` filled only entry 0 (or `DM_TOUCH_STATES`
   entries). Brotato (`main+0x1ed38`) walks all 16 requested entries whatever the count,
   and entries 1–15 were stale stack bytes with touch counts in the hundreds of thousands —
   the main thread spun (black screen, sound on).
3. **Flipped picture**: Brotato creates its window under NVN's default lower-left origin,
   then switches the device to upper-left. Godot's projection follows the origin it reads
   (logos drawn lower-left, menus upper-left); on hardware the raster follows the device's
   **current** origin while the present follows the **window's** origin captured at
   `nvnWindowInitialize`. This line had draw and present both follow the device's current
   origin, so the present missed a flip. (A first attempt that also moved the draws to a
   queue-captured origin fixed the logos but not the menus — the draws must follow the
   device's current origin; only the present flips by the window's.)

## What the config carries

- `profile/01002EF01A316000/`: the full tables for 1.1.15.4, regenerated on the Mac from the
  game's RomFS + main with the fixed split: **144 shaders (115 from main, 29 from boot.hvp's
  ZFX packages), 0 left out**, 112 variation pairs.
- `overlay/nxnative/dm/gfx/tools/hvp.py` (new): .hvp entry tables + LZO1X + SERZ/ZFX records,
  vertex variant i paired with pixel variant i.
- `overlay/nxnative/dm/gfx/tools/shader_split.py`: the hvp reader wired in; `raw_shaders`
  gains the neighbour-rule fallback (when the code builds no address, take the one neighbour
  that passes the stage and length checks), the unaligned control-section scan and the
  Tomodachi record format.
- `overlay/nxnative/dm/host/hle_touch.c` + `hle_hid.c`: `touch_history` — the last 16 reads
  kept, every entry asked for filled newest-first; `DM_TOUCH_STATES` becomes a cap (default:
  no cap). Okami HD (the only profile setting it, =16) is unaffected.
- `overlay/nxnative/dm/gfx/nvn/hle_nvn.c` + `nvn_obj.h` + `nvn_mtl.h`: the window captures
  the device origin in `nvnWindowInitialize`; `nvnQueuePresentTexture` hands it to the
  present (`mtl_set_present_origin_lower_left`).
- `overlay/nxnative/dm/android/gfx_vk.h` + `gfx_vk_exec_state.inc` + `gfx_null.c`: backend
  `g_present_ll` (-1 falls back to the device origin, so nothing changes before the first
  present); `vk_window_bottom_up()` flips by the window's captured origin.

Impact on other games: titles that set the origin before creating their window (almost all)
capture the value the device already has — no change. Only a game that switches the origin
after window creation gets the extra present flip (the fix's target). The draw path is
untouched.

## Verification

- Mac: split regenerated the tables (numbers above); `test_split_hvp` 6/6,
  `test_shader_readers` 3/3, `t_touch_hist` 10/10, `t_touch` 13/13, `t_gesture` 43/43.
- Phone (payload clang + NDK sysroot, the real build flags): `hle_nvn.c`, `gfx_vk_exec.c`
  (with the changed .inc), `gfx_null.c` all pass syntax checks.
- Device (Xiaomi 23117RK66C, Turnip): black screen gone, logos and menus the right way up,
  60 fps, no missing shaders; played without problems (player report, 2026-12-03).

## Provenance

AI fix session, 2026-12-03 (`ai-fix`): diagnosis from the on-device build log and pack,
fixes written and syntax-checked against the phone's payload toolchain, tables regenerated
from the player's own 1.1.15.4 files.
