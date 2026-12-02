# DRAGON QUEST III HD-2D Remake (01003E601E324000): the rewriter's patches of this game's own builds. dm/tools/patch_nso.py loads every profile's patches.py and applies those of a module's NSO build ID;
# CUTS, OBS and FRAME_STEP as described there ("Registered patches"). Patches of Nintendo SDK module builds are in dm/tools/sdk_patches.py
CUTS = {
  # DRAGON QUEST III HD-2D Remake 1.1.2 (v262144) main: Unreal Engine 4.27's FMallocBinned3 cuts its pools out of the engine's address region (nninitStartup reserves 62 GB at main+0xf5c9fc
  # unless -SwitchVirtualAddressSpaceSize= caps it; the allocator's pools come out of that region, so a capped region would starve them). The allocator is made on the first allocation, during
  # nninitStartup: GCreateMalloc (main+0xf5cf8c) mallocs 0x1c38 bytes, calls the constructor (main+0xf5cfa4 → main+0xfb7980, which stores vtable main+0x4fd5040 into the object) and returns the
  # object. The constructor call is cut, and observation gate OBS_UE_MALLOC (OBS below) puts the host allocator's vtable into the new object, which is still in x19 (dm/host/hle_uemalloc.c).
  # Measured on this build: the constructor at main+0xfb7980 stores 0x4fd5040 into its object, and that table's 21 slots are the UE4_27 FMalloc interface in order — slot 3 tests a
  # request against 0x20 << 12, the 512 MB pool threshold, slot 19 reads the static wide string L"Binned3" (main+0x46c79d0) — while the only caller of main+0xf5cf8c is main+0xfc6e10, which
  # stores the returned object into GMalloc; the object size 0x1c38 is the one DRAGON QUEST VII Reimagined and Octopath Traveler 0 have on the same engine
  'a6bd61cfb142e663f59f4d92b4ed0474': [
    (0xf5cfa4, '776a0194', '1f2003d5', 'GCreateMalloc: bl 0xfb7980 (FMallocBinned3 constructor, cuts its pools out of the engine region) → nop; the host allocator\'s vtable is put in at the gate after it (hle_uemalloc.c)'),
  ],
}
OBS = {
  # DRAGON QUEST III HD-2D Remake 1.1.2 main: right after the cut FMallocBinned3 constructor call (CUTS above), the new allocator object is in x19 before the code moves it to x0 and returns it; the
  # host writes its vtable there (hle_uemalloc.c). The gate sits on a mov x0, x19 that is no longer preceded by a bl (the cut took it), which is what dm/tools/patch_nso.py's obs_calls covers
  'a6bd61cfb142e663f59f4d92b4ed0474': [
    (0xf5cfa8, 21, 'aa1303e0','GCreateMalloc: the allocator object is in x19, before it is used: the host puts its vtable in; orig mov x0, x19'),
  ],
}
