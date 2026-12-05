# Kirby's Dream Buffet (0100A8E016236000) case file

Game: Kirby's Dream Buffet 1.0.0 (SDK 13.3.0, HAL Laboratory's engine with Basil scripts on
NintendoWare/NVN; modules `main`, `subsdk0` (NintendoSDK_movie), `sdk`; RomFS 2495 files /
1.17 GB; 4503 shaders in the split).

## Symptom

The intro WebM (VP9 + Vorbis, 1920x1080) plays, the game stops it, both decoders are destroyed —
and 5.86 s after `nnMain`, 25 ms after the last decoder release, the guest dies before the title
screen:

```
[dm] CRASH sig=11 addr=0x8 pc=main+0x7f23ec lr=main+0x7f14d8 sp=0x791050ab50 thread 0xd57b 'com.nx.arm:play'
```

Two runs, byte-identical fault: same `pc`, same `lr`, same `addr=0x8`, same spot. The log holds
no `[RED]` line — nothing was refused, no file was missing.

## Root cause

`main+0x7f23ec` is `ldr w10, [x10, x11]` over the pack's own module (capstone; `main`'s text is
9.1 MB, module offset = file offset): the script interpreter reads a type/member table entry,
takes member slot 4 of a context object — and that slot still holds **null**, so the next load
dereferences `0x8`.

The pause manager is cached **before the job that creates it**: the game queues
`Scn.Step.Modules.InitializeBaseSystem`, `InitializeInfo` and `Decor` into one
`Parallel.Manager` batch, and the caller reads the manager's slots before
`InitializeBaseSystem`'s `ExecuteAndWait` has filled them. It is a genuine game-code race that
the Switch's own timing always wins — on the port the scheduler boundary lands differently and
the read wins instead.

## Fix (upstream's, mechanism backported)

This is the same crash upstream fixed for the same game build: `seedds/nxnative#1569`
(commit `2925d7af`) wraps the native `Parallel.Manager.Add` binding (`main+0x76b2f0`, 248 bytes)
so that, after the original `Add` returns and **only** for the task whose class is
`Scn.Step.Modules` and method `InitializeBaseSystem`, it calls the game's own `ExecuteAndWait`
(`main+0x76b3e8`) with the original call context; the caller then queues Info and Decor into its
existing parallel batch. Names are compared whole (NUL included); null names, other classes and
similarly named methods keep their original behaviour. No sleep, no skipped movie, no null guard.

Upstream's `patches.py` is written against its `MATCH_STUBS` rewriter, which this fork's
`patch_nso.py` did not know (it had only `CUTS`, `OBS`, `FRAME_STEP`). The player chose the
backport route at approval, so the config lands the **mechanism** upstream's file was written
against and then holds upstream's patch **unchanged** — the game's patch survives a different
build of the game:

- `overlay/nxnative/dm/tools/nso_match.py` — upstream's matcher as it is (427 lines):
  per-function fingerprints over the whole function plus direct callees and imports,
  `fde_ranges` over the module's unwind tables, relocation addresses normalized so an address
  change does not matter, `locate_stub` refusing an ambiguous match.
- `overlay/nxnative/dm/tools/patch_nso.py` — the `MATCH_STUBS` table in `load_patches`, keyed by
  the profile folder and the module (only the profile `DM_GAME` name participates, so one game's
  patch stays in that game's profile), profile patch files from `DM_GAMES_DIR` as well as the
  tree's `dm/games`, and the stub block: locate the rule's one function, then run its `stub(ctx)`
  with `ctx.site` (asserts the original word, refuses a rewrite site), `ctx.emit`, `ctx.put`,
  `ctx.others` (an unfound companion is `None` + a `[RED]` line) and `ctx.address`. A rule that
  does not match prints `[RED]` and leaves the module alone.
- `overlay/nxnative/scripts/build_ipa_from_nsp.py` — the same stop's second half: the rewrite's
  reuse key (`patch_files`) now takes every profile patch file it loads (a fingerprint-placed
  patch carries no build ID and would otherwise be dropped from the key — a later re-port would
  reuse a rewrite made without it).
- `profile/0100A8E016236000/patches.py` — upstream's `patches.py` as fetched (the wrapper, the
  three rules, `BINDING`), plus this pack's own profile tables (`game.tsv`, `android.tsv`,
  `shader_map.tsv`, `shader_pairs.tsv`, `shader_facts.tsv`, `pso_manifest.tsv`, `bf_want.tsv`,
  `shader_map.tsv.conflicts.tsv`), so the config alone reproduces the pack.

Overlay bases are pinned `0.4.1@7f7871ab` (both `exact` base_refs digests match the frozen
trunk; `nso_match.py` is new to the tree). The fix is **rewriter-side, not host-side**: it
changes the ported module, so verification requires the port's rewrite stage to run again
(a re-port with the config), not just a host runtime rebuild.

## Verification

- Re-port from the config: `main.patched.bin` rewritten with the branch at `main+0x76b2f0` into
  the wrapper in the patch area; the wrapper disassembles to exactly upstream's shape.
- Player run (2026-12-05, Redmi 23117RK66C, SM8650 / Adreno 750, Turnip Gen8 V39): boot reaches
  `[movie] Stop` at the **exact point where both pre-fix runs died** and sails through it;
  0 crash lines, 0 `[RED]` lines in the whole run; frames presented past frame 3500; saves
  commit (`file` + `system`, 128 KB each); after ~128 s of play the player exits through the
  game menu (`[menu] exit game`) — a manual exit, not a failure.
- Known remaining (next project, not a crash): steady state runs ~30 fps — `frame time p50
  33.4 ms`, frame work p50 33.2 ms against the 16.67 ms budget, GPU p50 16-20 ms, the adaptive
  governor settled at 30 fps with correct pacing; occasional long frames at scene transitions
  (max 2.5 s during loads); footprint peaks ~1445 MiB.
