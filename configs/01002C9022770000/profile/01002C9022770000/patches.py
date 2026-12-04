# Trails in the Sky 1st Chapter update 1.0.8 (v458752), main build 4cabd528adbc28e8f35ec047c0abc4cd. Adapted from shirai91/nx2android PR #411 (update 1.0.7, by G0zsilva); MIT licensed project.
# The render-size stub, and (since v2) the instance culling compute shader's fix as a binary SPIR-V patch, below.
from nso_asm import ADRP, B

# Render size. The game keeps its sizes in a structure at main+0x7261b0, filled once by main+0x8540: +0x1b4 the scene's reference size, 1600x900 in both modes, from
# which it allocates its scene targets and by which it multiplies its dynamic resolution's factor (+0x210 / +0x200, 1.0 down to 0.5); +0x1cc the window, 1920x1080
# docked. The stub replaces the reference size's store (main+0x8688, str x9,[x8]) by the state page's render scale (+0x10, the host's DM_RENDER_SCALE, which the
# Android pause menu's Resolution row sets by android.tsv's DM_MENU_RES: Low 0.5, Auto 1.0, High 0.9): 1.0 or unset keeps 1600x900, a value from 0.75 up to 1.0 gives 1920x1080 (the docked
# window's own size: no upscale), a smaller one 1280x720. Read once, when the game starts: a change in the menu takes effect at the next start.
# Found on the AYN Odin 3 (2026-11-15) by writing the reference size in memory before the targets were made: 1920x1080 and 2560x1440 both drew a correct picture
# (2560x1440: GPU 19 ms a frame there, 40 fps), and a size written after the targets were made drew the scene cropped.
def render_size(ctx):
    here, emit = ctx.here, ctx.emit
    ctx.site(0x8688, '090100f9')
    start = here(); emit(ADRP(16, here(), ctx.state))
    for w in (0xb9401211,   # ldr w17,[x16,#0x10]        the render scale's bits (positive floats order as integers)
              0x34000171,   # cbz w17,store (+44)        unset
              0x52a7f010,   # mov w16,#0x3f800000        1.0
              0x6b10023f,   # cmp w17,w16
              0x5400010a,   # b.ge store (+32)
              0xd280f009,   # mov x9,#1920
              0xf2c08709,   # movk x9,#1080,lsl #32
              0x52a7e810,   # mov w16,#0x3f400000        0.75
              0x6b10023f,   # cmp w17,w16
              0x5400006a,   # b.ge store (+12)
              0xd280a009,   # mov x9,#1280
              0xf2c05a09,   # movk x9,#720,lsl #32
              0xf9000109):  # store: str x9,[x8]         (original)
        emit(w)
    emit(B(here(), 0x868c))
    ctx.put(0x8688, [B(0x8688, start)], 'scene reference size by the host render scale (1.0 = the game\'s 1600x900, High 1920x1080, Low 1280x720)'); ctx.render_scale = 1

FRAME_STEP = {'4cabd528adbc28e8f35ec047c0abc4cd': render_size}

# ---- The instance culling compute shader, 43c2b838b11bc19c, as a BINARY SPIR-V patch (nx2androidX applies these on the phone without spirv-dis/as) ----
# The same three changes as shirai91/nx2android PR #411's text patch (cull_visibility, cull_private_memory, cull_pyramid_read; the reasons are in
# that PR's patches.py), written on the module's words so that the phone needs no external tool. The detail-distance part is left out (it needs a
# host change nx2androidX does not have). Written 2026-12-03 for nx2androidX's translation, whose ids are 2 lower than nx2android 0.4.0's in this
# shader (the visibility variables are found by their role: the unique "texel found" flag gives the offset, the other two are checked by role).
# Each part raises ValueError when the module is not the one it was written for; the shader then stays as translated (a [RED] line in the port log).

def _op(i): return i[0] & 0xffff
def _ins(op, *a): return [(len(a) + 1) << 16 | op, *a]

def _str_words(s):
    b = s.encode() + b'\0'; b += b'\0' * (-len(b) % 4)
    return list(__import__('struct').unpack('<%dI' % (len(b) // 4), b))

class _Ids:
    def __init__(self, code):
        self.code = code
    def ty(self, op, *a):
        for i in self.code:
            if _op(i) == op and tuple(i[2:]) == a: return i[1]
        return None
    def ptr(self, storage, pointee):
        for i in self.code:
            if _op(i) == 32 and i[2] == storage and i[3] == pointee: return i[1]
        return None
    def const(self, ty, value):
        for i in self.code:
            if _op(i) == 43 and len(i) == 4 and i[1] == ty and i[3] == value: return i[2]
        return None
    def false(self, tbool):
        for i in self.code:
            if _op(i) == 42 and i[1] == tbool: return i[2]
        return None

def _need(*ids):
    if any(x is None for x in ids): raise ValueError('a type or constant the patch needs is missing')

def cull_visibility_bin(m):
    c = m.code; I = _Ids(c)
    t_int, t_bool = I.ty(21, 32, 1), I.ty(20)
    _need(t_int, t_bool)
    p_fint, p_fbool = I.ptr(7, t_int), I.ptr(7, t_bool)
    k0, k1, k2, kn1, kf = I.const(t_int, 0), I.const(t_int, 1), I.const(t_int, 2), I.const(t_int, 0xffffffff), I.false(t_bool)
    _need(p_fint, p_fbool, k0, k1, k2, kn1, kf)
    if not any(333 <= _op(i) <= 366 for i in c): raise ValueError('cull_visibility: no subgroup operations (not the expected shader)')
    fvar = {i[2]: i[1] for i in c if _op(i) == 59 and i[3] == 7}
    st = [(k, i[1], i[2]) for k, i in enumerate(c) if _op(i) == 62]
    cnt = lambda v, val: sum(1 for _, p, o in st if p == v and o == val)
    found_vars = [v for v, t in fvar.items() if t == p_fint and cnt(v, kn1) == 1 and cnt(v, k0) >= 1]
    if len(found_vars) != 1: raise ValueError(f'cull_visibility: {len(found_vars)} candidates for the texel-found flag')
    F = found_vars[0]; off = F - 552; V, B = 94 + off, 242 + off
    if fvar.get(V) != p_fint or cnt(V, k0) != 1 or fvar.get(B) != p_fbool or cnt(B, kf) < 1:
        raise ValueError('cull_visibility: the visibility / init variables are not where the offset puts them')
    s_v = next(k for k, p, o in st if p == V and o == k0)
    s_found = next(k for k, p, o in st if p == F and o == kn1)
    entries = [k for k, p, o in st if p == F and o == k0 and k < s_found]
    inits = [k for k, p, o in st if p == B and o == kf]
    if not entries or not inits: raise ValueError('cull_visibility: no outer-loop entry or init store')
    s_entry, s_init = min(entries), inits[0]
    lastvar = max((k for k, i in enumerate(c[:s_init]) if _op(i) == 59 and i[3] == 7), default=-1)
    if not (0 <= lastvar < s_init < s_entry < s_found < s_v): raise ValueError('cull_visibility: unexpected order of the stores')
    fixv = m.ident()
    a, b, cc, d = m.ident(), m.ident(), m.ident(), m.ident()
    c[s_v:s_v + 1] = [_ins(61, t_int, a, fixv), _ins(170, t_bool, b, a, k2), _ins(61, t_int, cc, V), _ins(169, t_int, d, b, k0, cc), _ins(62, V, d)]
    c[s_found + 1:s_found + 1] = [_ins(62, fixv, k1)]
    e1, e2, e3 = m.ident(), m.ident(), m.ident()
    c[s_entry + 1:s_entry + 1] = [_ins(61, t_int, e1, fixv), _ins(170, t_bool, e2, e1, k1), _ins(169, t_int, e3, e2, k1, k2), _ins(62, fixv, e3)]
    c[s_init + 1:s_init + 1] = [_ins(62, fixv, k0)]
    c[lastvar + 1:lastvar + 1] = [_ins(59, p_fint, fixv, 7)]
    return m

def cull_private_memory_bin(m):
    c = m.code; I = _Ids(c)
    t_int, t_uint = I.ty(21, 32, 1), I.ty(21, 32, 0)
    _need(t_int, t_uint)
    var_k = next((k for k, i in enumerate(c) if _op(i) == 59 and i[3] == 4), None)
    if var_k is None: raise ValueError('cull_private_memory: no workgroup-shared array')
    W = c[var_k][2]; p_wg_uint = I.ptr(4, t_uint)
    acc = [k for k, i in enumerate(c) if _op(i) == 65 and len(i) == 5 and i[1] == p_wg_uint and i[3] == W]
    other = [k for k, i in enumerate(c) if k not in acc and k != var_k and _op(i) not in (5, 6, 15, 43, 71, 72) and W in i[1:]]
    if not acc or other: raise ValueError('cull_private_memory: the shared array is used in a way this patch does not cover')
    pm_11, pm_n, pm_arrt, pm_parr, pm_ptr_uint, pm_arr = (m.ident() for _ in range(6))
    for k in sorted(acc, reverse=True):   # from the last access back, so an insertion never moves one still to do
        mk = m.ident(); idx = c[k][4]
        c[k] = _ins(65, pm_ptr_uint, c[k][2], pm_arr, mk)
        c[k:k] = [_ins(139, t_int, mk, idx, pm_11)]
    c[var_k + 1:var_k + 1] = [_ins(43, t_int, pm_11, 11), _ins(43, t_uint, pm_n, 16), _ins(28, pm_arrt, t_uint, pm_n), _ins(32, pm_parr, 6, pm_arrt),
                              _ins(32, pm_ptr_uint, 6, t_uint), _ins(59, pm_parr, pm_arr, 6)]
    return m

def cull_pyramid_read_bin(m):
    c = m.code; I = _Ids(c)
    t_int, t_bool, t_float = I.ty(21, 32, 1), I.ty(20), I.ty(22, 32)
    _need(t_int, t_bool, t_float)
    v2int, v4float = I.ty(23, t_int, 2), I.ty(23, t_float, 4)
    k0, k1, f0 = I.const(t_int, 0), I.const(t_int, 1), I.const(t_float, 0)
    _need(v2int, v4float, k0, k1, f0)
    f = [k for k, i in enumerate(c) if _op(i) == 95 and i[1] == v4float and len(i) == 7 and i[5] == 2]
    if len(f) != 1: raise ValueError('cull_pyramid_read: expected one level fetch')
    f = f[0]; _, _, res, img, coord, _, lod = c[f]
    x = c[f + 1]
    if not (_op(x) == 81 and x[1] == t_float and x[3] == res and tuple(x[4:]) == (0,)): raise ValueError('cull_pyramid_read: the fetch is not followed by its component')
    cmp = c[f + 2]
    if not (_op(cmp) == 190 and x[2] in cmp[3:]): raise ValueError('cull_pyramid_read: the comparison after the fetch is not the expected one')
    glsl = next((i[1] for i in c if _op(i) == 11 and i[2:] == _str_words('GLSL.std.450')), None)
    if glsl is None: raise ValueError('cull_pyramid_read: no GLSL.std.450 import')
    if not any(_op(i) == 17 and i[1] == 50 for i in c): raise ValueError('cull_pyramid_read: no ImageQuery capability')
    tv = max(k for k, i in enumerate(c) if _op(i) == 43)
    v2bool = I.ty(23, t_bool, 2)
    decl = []
    if v2bool is None: v2bool = m.ident(); decl.append(_ins(23, v2bool, t_bool, 2))
    zero2, one2 = m.ident(), m.ident()
    decl += [_ins(44, v2int, zero2, k0, k0), _ins(44, v2int, one2, k1, k1)]
    hzsz, hzlt, hzge, in1, in2, hzin, hzmax, hzcl, hzr = (m.ident() for _ in range(9))
    body = [_ins(103, v2int, hzsz, img, lod), _ins(177, v2bool, hzlt, coord, hzsz), _ins(175, v2bool, hzge, coord, zero2),
            _ins(155, t_bool, in1, hzlt), _ins(155, t_bool, in2, hzge), _ins(167, t_bool, hzin, in1, in2), _ins(130, v2int, hzmax, hzsz, one2),
            _ins(12, v2int, hzcl, glsl, 45, coord, zero2, hzmax), _ins(95, v4float, res, img, hzcl, 2, lod), _ins(81, t_float, hzr, res, 0),
            _ins(169, t_float, x[2], hzin, hzr, f0), [cmp[0] & 0xffff0000 | 191, *cmp[1:]]]
    c[f:f + 3] = body
    for k, i in enumerate(c):
        if _op(i) == 12 and i[3] == glsl and i[4] in (37, 40): c[k] = [*i[:4], 79 if i[4] == 37 else 80, *i[5:]]
    c[tv + 1:tv + 1] = decl
    return m

def cull_shader_bin(m):
    return cull_pyramid_read_bin(cull_private_memory_bin(cull_visibility_bin(m)))
cull_shader_bin.spv_binary = True   # nx2androidX's spv_post.binary marker: run on the module's words, no spirv tools needed

SPIRV = {'43c2b838b11bc19c': cull_shader_bin}
