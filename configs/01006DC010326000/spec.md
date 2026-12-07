# BRAVELY DEFAULT II (US v0, 01006DC010326000): port from an NSP on the phone

Status: fixed and play-verified — the reporter ran it with correct graphics on a Galaxy Z Fold 8 (Adreno 840), built with both the PC tool and the phone app (nx2arm 0.4.1-alpha07); case file nx2arm#257.

## Problems and fixes
1. Shader split found no shaders. The pak (Sunrise-E-Switch.pak) is version 8 with Zstd and Zlib blocks and keeps its shaders inline in the cooked .uexp files and Engine/GlobalShaderCache-GLSL_SWITCH.bin (no .ushaderbytecode library). The 0.4.1 tool read version 8 paks only as shader libraries and had no Zstd decoder. uepak.py gets a Zstd decoder and an inline layout for version 8 paks without a library; shader_split.py scans those files like a version 4 pak. Checked on the extracted game: 33,335 shaders (pixel 24,566, vertex 8,257, compute 478, geometry 34).
2. Start-up crash (SetHeapSize OOM, cap 0) and missing polygons: game.tsv sets mem_reserve 0x1038000000, mem_alias 0x1008000000, mem_stack 0x10000000, app_pool 0xCD500000, small_vpool_sparse on.
3. UI images (dialogue strip, save-screen panel, button glyphs) came out as noise, black stripes or nothing: Unreal writes them from the CPU after creating them. Same fix as OCTOPATH TRAVELER: tex_flush_upload on and tex_dirty_upload on.

## Case index row
{"ids": "01006DC010326000", "title": "BRAVELY DEFAULT II", "status": "fixed"}

4. The phone port then stopped at the shader table check: a profile that ships no shader_map/facts/pairs tables is compared with the split output and fails. build_ipa_from_nsp.py takes the tables as they come when the profile has none, like a provisional profile.
