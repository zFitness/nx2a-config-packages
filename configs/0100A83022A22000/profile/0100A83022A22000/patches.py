# Absolum (0100A83022A22000): the rewriter's patches of this game's own builds. dm/tools/patch_nso.py loads every profile's patches.py and applies those of a module's NSO build ID;
# CUTS, OBS and FRAME_STEP as described there ("Registered patches"). Patches of Nintendo SDK module builds are in dm/tools/sdk_patches.py
CUTS = {
  # Absolum 1.1.1 (v393216) main: nninitStartup (main+0x1b54d0) initializes malloc's StandardAllocator with virtual address memory over 40 GB of address space (main+0x28bff4, then
  # main+0x7562d0). Its largest block is FNA3D's GPU heap, 1.75 GB allocated at FNA3D_CreateDevice (main+0xc03660 → main+0x563370); measured into the first level, the allocator's blocks reach
  # 332 MB from the region's start and 1.82 GB from its end, 2.19 GB in all and no more after the title. 2.5 GB holds that with 300 MB to spare
  '916f5b8d61baa16d0939404ea047e129': [
    (0x28bff4, '4001c0d2', '0000b4d2', 'malloc region size: mov x0,#0xa00000000 → mov x0,#0xa0000000 (40 GB → 2.5 GB of address space)'),
  ],
  # Absolum 1.23 (v327680) main: the same allocator initialisation, but the 40 GB is no longer an inline constant at the nninitStartup site — it moved into the helper at
  # main+0xd7984, which returns the default address-space size to every user (the malloc init at main+0x14d8, then main+0xcbd74 and main+0xcbd94). The instruction bytes are the
  # 1.1.1 ones, so the cut carries over unchanged. The largest block is still FNA3D's 1.75 GB GPU heap (main+0xc08→…): 2.5 GB holds it with 300 MB to spare
  '43d8ffa7d13d95539ca21b040bfdce9e': [
    (0xd7984, '4001c0d2', '0000b4d2', 'malloc region size: mov x0,#0xa00000000 → mov x0,#0xa0000000 (40 GB → 2.5 GB of address space)'),
  ],
  # Absolum 1.23 (v393216) sdk (SDK 23.5.0): the AddressRegionManager node area 0x3fe00000 (about 1 GB) -> 0x3e00000 (62 MB), as in dm/tools/sdk_patches.py for the other builds.
  # Without it the 1 GB node area sits at the start of the alias region and pushes every region after it: nninitStartup's malloc region (2.5 GB, the cut above) took +1.00..+3.50 GB of
  # the 4.38 GB alias region, and the .NET GC's region range (DOTNET_GCRegionRange=60000000, 1.5 GB, main+0x149c) was refused by VammManager::AllocateAddressRegion (result 0x1803),
  # where nn::os aborted the game (sdk+0x1447f4, log of the first device run 2026-12-03 17:11). The constructor is at sdk+0x145cfc (limit = alias start + 0x3fe00000 at +0x28, a unit heap
  # of 0x30-byte nodes, the area then registered as an occupied region at +0x145d78); VammManager::AllocateAddressRegion (sdk+0x145df0) aligns a region down to 64 KB under 2 MB and to
  # 2 MB from there up - this build has no 1 GB alignment class, so no alignment cut is needed. Both movs are the only occurrence of either encoding in the module
  'a5813da32d12ef17099152ca79c9b24d': [
    (0x145d0c, '08fca752', '087ca052', 'AddressRegionManager constructor: node area limit mov w8,#0x3fe00000 -> mov w8,#0x3e00000'),
    (0x145d78, '09fca752', '097ca052', 'AddressRegionManager constructor: length of the node area registered as an occupied region mov w9,#0x3fe00000 -> mov w9,#0x3e00000'),
  ],
}
