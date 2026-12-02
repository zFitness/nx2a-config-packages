# The rewriter's patches of Sky Force Reloaded's own module (main), keyed by its NSO build ID.
# CUTS as described in dm/tools/patch_nso.py ("Registered patches"): each original is asserted, a mismatch aborts the rewrite.
CUTS = {
  # 1.1.1 (v196608): the game's own deferred-callback thunk calls through a vtable that is 0.
  #
  # The thunk at main+0x1deb740 is reached by `bl` from four places, all of the shape
  #   if (cond) { invoke the callback at [x19+0x10]; [x19+0x10] = 0; }
  # (a queue drain at main+0x59acb8/0x59ad7c/0x59ade0, and a tail call at main+0x59ae08). Its body is
  #   0x1deb740 cbz x0, 0x1deb750      the game checks the OBJECT for null
  #   0x1deb744 ldr x8, [x0]
  #   0x1deb748 ldr x1, [x8, #8]       <- faults with addr=0x8: the object exists, its vtable word is 0
  #   0x1deb74c br x1
  #   0x1deb750 ret
  # The object at x0 is the game's own (a guest-heap pointer handed in by the game's own code, no host
  # frame in the chain), and its [x0] is 0 while its other words are still filled in, so the game
  # allocated it and never stamped a class onto it. The game checks x0 for null but not the vtable, so
  # the one missing check is added: the same check, on x8, before the dereference - the game's own
  # failure path (return, which every call site ignores) instead of the crash. The good path stays
  # bit-for-bit the same three operations, in the same order.
  #
  # The null paths target the bare `ret` at main+0x1deb6e8 because 0x1deb750 now carries `br x1`:
  # main+0x1deb740..0x1deb750 is 5 words and the checked sequence needs 6, so the shared ret lives
  # just outside it. Every call site discards x0 at once (mov x20, xzr / str xzr, [x19,#0x10] /
  # mov x0, xzr), so the value returned on the null path is never read.
  # Crash it answers: SIGSEGV addr=0x8 pc=main+0x1deb748 (case 01006FE005B6E000, 2026-12-01).
  'f35d3df7cc780649936627e857327153': [
    (0x1deb740, '800000b4', '40fdffb4', 'deferred-callback thunk: null path cbz x0,#0x1deb750 -> #0x1deb6e8 (the bare ret, now that +0x1deb750 is br x1)'),
    (0x1deb748, '010540f9', '08fdffb4', 'deferred-callback thunk: ldr x1,[x8,#8] -> cbz x8,#0x1deb6e8 - the null vtable check the game is missing'),
    (0x1deb74c, '20001fd6', '010540f9', 'deferred-callback thunk: br x1 -> ldr x1,[x8,#8] (the dereference moved behind the check)'),
    (0x1deb750, 'c0035fd6', '20001fd6', 'deferred-callback thunk: ret -> br x1 (the call, now that the null paths leave at +0x1deb6e8)'),
  ],
}
