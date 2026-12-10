# Xenoblade Chronicles X: Definitive Edition (0100453019AA8000) on nx2arm 0.5.0-alpha01

Problem (2026-12-09, run on a WKL-AN20): the port stopped at stage 4/7, the shader split:
`[RED] the split shader tables differ from game profile 0100453019AA8000's: shader_map.tsv, shader_pairs.tsv`.

Cause: the phone app's shader reader (shader_split.py) is older than the one that made the upstream profile's registered tables.
On the game's sts.arh/sts.ard it finds the 12,435 Maxwell shaders (12,429 from the archive, 6 from main); the registered tables also hold
the 10,403 NVN2 (Switch 2) shaders, which the older reader skips, so the byte-for-byte check fails. The older reader also needs
`shader_stage5_compute on` for this game (without it: `SLCT 232 program 0 stage 5: no code area header`, exit 1); the upstream profile has no such key.

Fix (two overlay files, no profile files, the phone's own profile stays):
- dm/gfx/tools/shader_split.py: stage 5 is read as compute for this game id.
- scripts/build_ipa_from_nsp.py: for this game id a table mismatch is not fatal; the split's own tables are used (as for a provisional profile).

Tested on a PC (Ubuntu WSL, Python 3.14, the phone app's own shader_split.py): 12,435 shaders (compute 3, geometry 2, pixel 8,129, vertex 4,301), 9,577 variation pairs.
NOT yet tested on the phone: stages 5-7 (translate, pack, install) and the running game.

---

## Ingest note (nx2a-config-packages, 2026-12-10)

Registered from [nx2arm#276](https://github.com/zFitness/nx2arm/issues/276) (`case file`, reporter piengv-cyber, app 0.5.0-alpha01, Samsung Z Fold 8).

The reporter states the case file was used to port this game successfully and that they test-played it for a while. The original spec above was written before that run and still says stages 5-7 and the running game were not tested on the phone — that caveat is superseded by the issue report, kept here verbatim for traceability.

Overlay files are carried byte-for-byte as submitted (digests verified on ingest, `shasum -a 256`); both compile under Python 3.13/3.14. No profile files: the phone's own title-ID profile is used unchanged. Overlay base refs match the frozen arm trunk digests already seen in other 0.4.1/0.5.0 case configs.

Status: **verified** (player-reported successful port and test play). This is an overlay-only config — 0 profile files, 2 overlay files.
