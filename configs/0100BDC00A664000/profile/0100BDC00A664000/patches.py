# KAMEN RIDER CLIMAX SCRAMBLE (0100BDC00A664000) v1.2.0, Unity 2017 IL2CPP, main build 1ead461aba0f154a9041a41d9f0a2624.
# Crash on launch ~2.1 s in: CRASH sig=11 addr=0 pc=main+0xd3cc lr=main+0x8ec230, x2=0.
# The boot asset-load state machine (main+0x8ec100) completes an AssetBundle.LoadFromMemoryAsync:
# after AsyncOperation.get_isDone returns true it calls interface slot 3 on the provider field
# object+0x38 (ldr x2,[x19,#0x38] at +0x8ec21c, bl 0xd3ac at +0x8ec22c) and then clears the field
# (+0x8ec230). On Android the completion step runs with the field already null - the guest's own
# missing null check. The cut makes it explicit: when the field is null, branch to the state
# machine's existing exit main+0x8ec494 (the same join the isDone/state checks use) instead of
# calling through the null. The non-null path executes exactly the original instructions.
# In-place cbz does not fit (6 words, 7 operations) and cbz cannot reach the exit from a far
# cave, so the check lives in two 12-byte alignment caves (zero padding after a ret, asserted):
#   +0x8ec21c: ldr x2,[x19,#0x38]        -> b 0xfa9aa4
#   0xfa9aa4 (cave A): ldr x2,[x19,#0x38]; cbz x2,0xfa9b24; b 0x8ec220
#   0xfa9b24 (cave B): b 0x8ec494
# Method precedent: fork case 9ff357ad4209 (TMNT), porting-method.md "Writing a cut into the game's own code".
CUTS = {
  '1ead461aba0f154a9041a41d9f0a2624': [
    (0x8ec21c, '621e40f9', '22f61a14', 'boot asset-loader completion: ldr x2,[x19,#0x38] -> b 0xfa9aa4 (null-check trampoline)'),
    (0xfa9aa4, '000000000000000000000000', '621e40f9e20300b4dd09e517', 'cave A: ldr x2,[x19,#0x38]; cbz x2,0xfa9b24; b 0x8ec220 (non-null path unchanged)'),
    (0xfa9b24, '00000000', '5c0ae517', 'cave B: b 0x8ec494 (null provider -> the state machine exit, skip the interface call and the field clear)'),
  ],
}
