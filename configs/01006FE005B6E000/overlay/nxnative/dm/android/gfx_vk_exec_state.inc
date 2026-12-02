// ---------------- NVN state shadow ----------------
static struct {
    const prog_t *prog; vkshader_t *sh[6]; int prog_ok;
    p_bind_buf ubo[6][16], ssbo[6][16];
    uint64_t tex[6][256], samp[6][128], img[6][32], tex_sseq[6][256], samp_sseq[6][128];   // *_sseq: the sampler registrations made before the bind (gfx_vk_tex.c vk_samp_at)
    blend_st blend[8]; color_st color; chmask_st chmask; ms_st ms; poly_st poly; ds_st ds;
    uint32_t vattr[16]; vs_st vstream[16]; NVNbufferRange vbuf[16];
    float vp[16][4]; float dnear, dfar; p_scissor sc; int sc_set; uint8_t vp_sw[16][4];   // vp_sw: viewport swizzles XOR the identity (p_vp_swizzle)
    int sref[2], smask[2], swmask[2];
    p_poly_offset pofs; float blendc[4]; int depth_clamp, rast_discard, prim_restart;
    tex_t rt_col[8], rt_dep; view_t rt_cview[8], rt_dview; uint8_t rt_has_col[8], rt_has_cview[8], rt_has_dep, rt_has_dview; int rt_n; uint32_t rt_bad[8];   // rt_bad: the first word of a colour slot that is not a texture object (traces)
    int64_t row_stride, image_stride;
    // the open render pass
    int pass_open; uint32_t pass_w, pass_h; VkFormat cfmt[8], dfmt; VkImageAspectFlags daspect; uint32_t samples; int ncol;
    VkPipeline bound_pipe; int rp_pass;   // rp_pass: the open pass began with vkCmdBeginRenderPass
} S;
static p_tf_bind g_tf[4]; static uint64_t g_tf_off[4]; static int g_tf_on, g_tf_in_pass; static uint32_t g_tf_verts;   // transform feedback: buffers, bytes written into each, capture on, a capture in the open pass (xfb_begin), vertices captured since Begin
static int g_depth_zero = 1, g_lower_left;
void mtl_set_depth_zero(int on) { g_depth_zero = on; }
void mtl_set_origin_lower_left(int on) { g_lower_left = on; }
// NVN's upper-left mode has clip space y up (as Metal and D3D): it is drawn with a flipped viewport over the same top-left rectangle, lower-left mode without
// one; the scissor is then never flipped and the winding follows nvn_mtl.m's. Drawn the other way, every blit flipped the picture (NEO docked: upside down)
// and the winding had to be inverted. DM_VK_FLIPY=0 brings the old way back
#include <dlfcn.h>
static int g_flipy;
static int g_x_depth_clear_color;
// Lower-left mode then stores the window image bottom-up (GL's rows), so the present flips it as nvn_mtl.m does (Celeste's MonoGame keeps NVN's default lower-left origin)
int vk_window_bottom_up(void) { return g_lower_left && g_flipy; }
static void state_reset(void) {
    memset(&S, 0, sizeof S);
    S.dnear = 0; S.dfar = 1;
    S.chmask.mask = 0xffffffffu;
    S.color.logic_op = 3;
    S.poly.front = 1; S.poly.mode = 2;
    S.ds.dw = 1; S.ds.df = 2; S.ds.sf_f = S.ds.sf_b = 8; S.ds.fail_f = S.ds.zfail_f = S.ds.zpass_f = S.ds.fail_b = S.ds.zfail_b = S.ds.zpass_b = 1;
    S.smask[0] = S.smask[1] = S.swmask[0] = S.swmask[1] = 0xff;
    for (int i = 0; i < 8; i++) { S.blend[i].target = i; S.blend[i].src_rgb = S.blend[i].src_a = 2; S.blend[i].dst_rgb = S.blend[i].dst_a = 1; S.blend[i].eq_rgb = S.blend[i].eq_a = 1; }
}
static void prewarm_start(void); static void compute_warm_start(void); static void build_dump(void);
static uint64_t g_set_epoch = 1;   // the submission the descriptor set cache belongs to (stage_set)
static int32_t g_pass_bb[4];   // bounding box of the scissors the open pass's draws used (x0 y0 x1 y1)
static int g_cb_draws;   // draws in the command buffer being recorded (vk_cmd_split after DM_VK_CB_DRAWS draws, 0 = never)
static int g_psplit, g_psplit_depth, g_psplit_now, g_ord_parts, g_setsplit;   // DM_VK_PASS_SPLIT / _DEPTH (prepare_draw); g_psplit_now: the pass being begun goes on with the one just ended (begin_pass cuts before it);
                                                                    // g_ord_parts: ordinary DM_VK_CB_DRAWS cuts in this submission, kept to the old 15 (MAIN_CBS was 16): the extra parts are for pass splits
static int g_var_now;   // the bisection's change for the draw being recorded (see g_bis_var)
static int g_tracing;   // the draw being recorded is the one the bisection found (its descriptors are logged)
// replay counters, printed by gfx_vk_present.c every 600 presents (draws done and skipped by reason, passes, clears folded into load ops, dispatches)
struct { uint64_t draws, skip_prog, skip_rt, skip_pipe, passes, folded, dispatches, pipes_built, rt_kept, ns_exec, ns_desc, ns_pipe, max_pass_draws; } g_vkst; static uint64_t g_pass_draws;   // ns_*: time in the replay, its descriptor sets, its pipeline keys and lookups
static inline uint64_t tnow(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec; }
// The per-draw timers (about 10 a draw, ~3,000 draws a frame): the arm64 counter register read directly, a few ns against clock_gettime's ~20-40, in ns
static inline uint64_t tick(void) {
#if defined(__aarch64__)
    static uint64_t q; if (!q) { uint64_t f; __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(f)); q = (1000000000ull << 32) / f; }
    uint64_t c; __asm__ volatile("mrs %0, cntvct_el0" : "=r"(c)); return (uint64_t)(((unsigned __int128)c * q) >> 32);
#else
    return tnow();
#endif
}
// Measurement switches, read again at every submission so DM_CTL "env" lines change them while the game runs (never for normal play: they draw wrong):
// DM_VK_X_NOBAR=1 no barrier before a pass, DM_VK_X_DEPTH=1 depth neither loaded nor stored, DM_VK_X_COLOR=1 colour not loaded unless cleared
static int g_x_nobar, g_x_depth, g_x_color, g_x_cbdraws, g_x_tracepass = -1, g_sub_pass;
extern int g_sy_prec_frm, g_sy_prec_frm_last, g_sy_psub_frm_last; extern long long g_sy_prec_all, g_sy_psub_all;   // DM_VK_X_SYNC: render passes recorded / submitted (gfx_vk_core.c)
int g_sy_on;   // DM_VK_X_SYNC=<bits>: the visibility class (its block, counters and lines are in gfx_vk_exec_passes.inc); 0: inert   // DM_VK_TRACE_PASS=n: log every draw of the submission's pass n (once)
static int g_x_listpasses;
static int g_c2fast = 1;   // DM_VK_C2_FAST (x_read; drv_shared)
// c2 by its slots (DM_VK_C2_FAST, live, default on): a c2 segment (bank != 0, not the slot-index form) is S.tex / S.img / S.samp of its stage and nothing else,
// and only bind_handles_rec changes those, so it keeps g_c2h[st], an order-free hash of every non-zero slot (O(1) a bind). drv_shared then finds an equal
// segment by that hash instead of building 4 KB and hashing 2.4 KB of it for every draw whose bindings changed (Sifu's bindless pool shaders all read c2:
// the driver segments went from 4 to 12 ms a frame), and builds a new one straight into the scratch memory
static uint64_t g_c2h[6];
static int g_c2_check; static uint64_t g_c2_checked, g_c2_bad;   // DM_VK_X_SETVERIFY: c2 segments found by g_c2h built again and compared (drv_shared)
static uint64_t g_sseqh[6], g_ssboh[6];   // the same for the slots' sampler registration counts (S.tex_sseq, S.samp_sseq) and the storage buffers (S.ssbo): with g_c2h, a stage's bindings (rmemo_key)
static inline uint64_t c2mix(uint64_t k, uint64_t v) {
    if (!v) return 0;
    uint64_t x = (k + 1) * 0x9E3779B97F4A7C15ull ^ v; x ^= x >> 31; x *= 0xBF58476D1CE4E5B9ull; x ^= x >> 29; x *= 0x94D049BB133111EBull; return x ^ (x >> 32);
}
uint64_t vk_replay_ns(void) { return g_vkst.ns_exec; }   // the replay time so far (gfx_vk_present.c: a frame's cost for the adaptive rate)
// flicker experiments (DM_CTL env lines, read every submission): DM_VK_X_NOSETC no descriptor set reuse, DM_VK_X_NODRVC no driver segment reuse, DM_VK_X_LANDCUT deferred
// uniform updates land at each cut, DM_VK_X_NOKEEP no pass kept for the same targets, DM_VK_X_NOSHC no shadow reuse
int g_ubd_heap = 1;   // DM_VK_UBD_HEAP=0 (live): a deferred uniform update keeps no copy in ordinary memory, and the shadows read it back from scratch, as before (gfx_vk_core.c vk_sub_update)
int g_pool_slots = 1;   // DM_VK_POOL_SLOTS=0 (live): gfx_vk_core.c vk_pool_of looks in the last four pools it found alone, without its 512 page slots (as before them)
int g_x_inflkeep;   // DM_VK_UBD_KEEP=1 (live): every landed uniform update stays listed until its submission completes, as before (gfx_vk_core.c vk_ubd_land), for A/B runs
static int g_fdz = 1;  // DM_VK_FDZ (live): fragment-depth variants for draws on depth written by fragment shaders (pipeline key fdz)
static int g_gs_split_mode; // 1: discarded, single-output memory pass; 2: pure rasterization
static int g_gs_split;      // DM_VK_GS_SPLIT=1 (a profile env row; live, read in x_read): the split below on Adreno; off by default
enum { LRZ_READ = 2, LRZ_SWITCH = 4, LRZ_CUT = 8, LRZ_ALL = 14, LRZ_CUT_RD = 16, LRZ_CORNER = 32 };   /* LRZ_CUT_RD: only read at a cut; LRZ_CORNER: the last texel, not the first (tests) */   // DM_VK_LRZ_TOUCH bits: the read before a load pass, the write-back on a depth switch, the write-back at a cut
static int g_x_nosetc, g_x_nodrvc, g_x_landcut, g_x_nokeep, g_x_nobc, g_x_cutany, g_lrz_touch, g_xfb_on = 1, g_x_nogs, g_spv_alt, g_x_nodispbar; int g_x_noshc;   // g_xfb_on: DM_VK_XFB=0 captures no transform feedback (A/B)
static int g_x_nosetmemo, g_x_setverify;   // DM_VK_X_NOSETMEMO=1 (live, A/B): no per-stage set memo; DM_VK_X_SETVERIFY=1 (live): one memo hit in 64 checked (see stage_set)
static int g_vbound = 1;   // DM_VK_VBOUND (see vbuf_bound)
// DM_VK_PROF_SLOW=1 (live): a submission whose replay took over 40 ms logs where it went: pipelines built on the replay thread, textures (vk_tex: images made and
// packaged uploads, the latter also apart), the copied pools' sync before it, shader modules, and the rest
int g_prof_on; uint64_t g_prof_ns[8]; static uint64_t g_prof_t0, g_prof_pkg0, g_prof_npkg0, g_prof_pipes0;
static int g_async_pipe = 1;   // DM_VK_ASYNC_PIPE (see async_pipe)
static int g_lin_back = 1;   // DM_VK_LIN_BACK (see lin_back)
static int g_samp_snap = 1;   // DM_NVN_SAMP_SNAP=0 (live): samplers as registered now, not as the bind saw them (gfx_vk_tex.c vk_samp_at)
static uint64_t g_x_flat[8]; static int g_x_flat_mode[8], g_x_nflat;   // DM_VK_X_FLAT_VS=<vertex shader key>[:mode][,...] (debugging; pipelines made after it is set): mode bits 1 solid magenta pixel shader, 2 no depth test, 4 no blending (7 when left out)
static void fin_samp_str(char *d, size_t n);   // DM_VK_X_FIN (below, after vk_watch)
void vk_x_fin_use(const vkimg_t *im, const char *what);
static int g_x_big_w, g_x_big_mode;   // DM_VK_X_FLAT_VS=big[<width>][:mode]: the same substitution chosen by the target, not the shader key: every draw into a colour target 0 of at least <width> (1000 when left out) that is an HDR scene format (B10G11R11, RGBA16F). Depth-only and window/composite draws stay as they are (no colour target 0, a window format)
// Additional diagnostic bits: 8 no alpha coverage, 16 no depth bias, 32 no depth test/write, 64 no stencil. The mode is part of the pipeline key so live changes take effect.
// DM_VK_X_FIN=<format>[:<min width>[:<mode>]] (unset: g_fin_fmt stays -1 and none of this runs): the path to the image the present blits from, named rather than
// found. The present reads a plain RGBA8 1920x1080 image (the game's window texture) and a clear of it shows on the screen, so that image is written by the frame
// somewhere; nothing in the log yet says where. <format> is its image format (finatt: / finpass: lines name every draw and pass that writes one), <min width>
// defaults to 1000 (the 960x540 post passes that sample the scene are not targets of it), and <mode>, when given, substitutes those draws the way
// DM_VK_X_FLAT_VS does (bit 1 the flat magenta pixel shader, 2 no depth test, 4 no blending and write mask 0xf): a screen that stays black while a magenta
// witness paints says the draw runs and its state is not what stops it.
static int g_fin_fmt = -1, g_fin_minw = 1000, g_fin_mode;
int g_fin_coll;   // 1 while prepare_draw collects the sampled images of a fin draw (vk_watch, below)
static struct { const vkimg_t *im; VkFormat vfmt; } g_fin_samp[8]; static int g_fin_nsamp;
static VkImage g_fin_pres[8]; static int g_fin_npres_img;   // the images the present has blitted from (they rotate: 3 here)
static uint64_t g_fin_natt, g_fin_lines, g_fin_npres; static unsigned g_fin_npass, g_fin_nuse;   // counters (finatt: first 8 then every 600th, finpass: 60 lines a run)
static uint64_t g_fin_frm_pass, g_fin_frm_draws, g_fin_frm_pspass, g_fin_frm_psdraws;   // since the previous present: passes and draws into such an image, and into the very image blitted
static uint64_t g_x_logfs;   // DM_VK_LOG_FS=<fragment shader key> (live): one line per draw with it, with its samplers as the draw sees them
// an image of the kind the present blits from (DM_VK_X_FIN)
static int fin_img(const vkimg_t *im) { return g_fin_fmt >= 0 && im && (int)im->fmt == g_fin_fmt && im->w >= (uint32_t)g_fin_minw; }
// DM_VK_X_SRC=<pool>:<offset>[:<min width>] (hex), or <offset> / *:<offset> for that offset in any pool (unset: g_src_on stays 0 and none of this runs):
// the memory the screen is composed from, followed as *memory* - pool + offset, not as a VkImage (several images over one memory are the same texels, and the
// image object the game binds changes between frames). It answers the one question the finatt: lines leave open: who writes that memory.
//   srcpass:   every pass of the frame that binds it as colour 0 (or as the depth), with load / store op, render area, view and the pass's draw count;
//   srcsample: every draw whose descriptor set is built with it bound as a texture (a memoized set is not collected again, so the lines name the draws, not
//              their repetition);
//   srcuse:    a copy, buffer copy or clear of it - the other way such a memory is filled, and the one route a draw census cannot see;
//   srccensus: once a frame, every image at least <min width> (1000) wide the frame binds as a colour target, by memory, with its pass and draw count - so
//              "the image the screen is composed from is drawn into" and "nothing in this frame ever writes it" read off one log instead of a guess.
static int g_src_on, g_src_anypool; static uint64_t g_src_pool; static int64_t g_src_off = -1; static uint32_t g_src_minw = 1000;
static uint64_t g_src_nsamp, g_src_nuse, g_src_npass; static uint32_t g_src_frm_pass, g_src_frm_draws;
typedef struct { uint64_t pool; int64_t off; uint32_t w, h, passes, draws; int fmt, depth; } src_cen_t;
static src_cen_t g_src_cen[24]; static int g_src_ncen;
// Round 18: the forced write state on the draws that write the window memory at full width. Round 28 turned its DEFAULT OFF: DM_VK_X_WINPASS=1 arms it, unset or
// 0 does not. It is the one part of this round-18 follow that DRAWS - it rewrites every such draw's write mask (0xf), blending (off), depth/stencil test (off),
// culling (none) and its scissor and viewport (the whole attachment). Sky Force Reloaded asks blend 0x1 on all of them (log: "the game asked mask 0xf blend 0x1"),
// and the count of draws it covers is not the game's constant: 1 a frame at boot, 47 on its menu (3 window passes), 76 after its settings screen (6 window passes,
// of which the scene composite and its 2D sprites) - so the same forcing that is a no-op on the menu's opaque full-attachment draws paints the scene's alpha-shaped
// ones solid and stretches them over the attachment, which is the solid white/blue quads and the mostly-wrong picture this game reported. Round 27 learned the same
// lesson about DM_VK_X_WIN_CLR ("the blue flash the player saw was THIS instrument, not the game"): an instrument may log, it may not paint. The window-memory
// follow itself (win:, winpass:, windraw:, wintex:, winmem:) is win_on()'s and stays on, so the evidence is still there with the forcing off.
// g_wp_frm / g_wp_all: how many draws of the frame the forcing was applied to (reset once a game frame by vk_x_src_present).
static uint64_t g_wp_frm, g_wp_all; static int g_wp_on = -1;
static int wp_on(void) { if (g_wp_on < 0) { const char *e = getenv("DM_VK_X_WINPASS"); g_wp_on = e && *e && atoi(e) ? 1 : 0; } return g_wp_on; }
// Round 21: DM_VK_X_VFETCH and DM_VK_X_VIN, both DEFAULT ON, "=0" turns one off (the same idiom as DM_VK_X_WINPASS). VFETCH: the bytes the GPU fetches for a
// vertex stream (and for an index buffer) come from a staging copy of guest memory read back through the page table when the pool's own copy cannot be what
// the guest wrote. VIN: a draw whose fragment shader declares colour outputs but whose scanned out_locs says colour 0 is missing keeps its colour 0 write.
// Their counters are what the case file reads: staged streams/index buffers, and VIN's changes.
static int g_vf_on = -1, g_vin_on = -1;
static uint64_t g_vf_stage_n, g_vf_stage_b, g_vin_fix_n;
static int vf_on(void) { if (g_vf_on < 0) { const char *e = getenv("DM_VK_X_VFETCH"); g_vf_on = e && *e && !atoi(e) ? 0 : 1; } return g_vf_on; }
static int vin_on(void) { if (g_vin_on < 0) { const char *e = getenv("DM_VK_X_VIN"); g_vin_on = e && *e && !atoi(e) ? 0 : 1; } return g_vin_on; }
static int g_vsel_draw, g_vlog_draw;   // round 21: the current draw's selector and log budget, set by prepare_draw (the index buffer is bound in draw_idx)
static int src_mem(const vkimg_t *im) { return g_src_on && im && im->off == g_src_off && (g_src_anypool || im->pool == g_src_pool); }
// Round 21's selector: which of the two memories a draw writes, as gfx_vk_exec_draws.inc reads it for the vfetch:/gdraw: lines. 1: an HDR scene target
// (half or 10-11-11 float, not the tiny mips), 2: the memory DM_VK_X_SRC names (the image the composite samples), 0: neither.
static int vf_sel(const vkimg_t *a0) {
    if (!a0) return 0;
    if (src_mem(a0)) return 2;
    if (a0->w >= 256 && a0->h >= 256 && (a0->fmt == VK_FORMAT_R16G16B16A16_SFLOAT || a0->fmt == VK_FORMAT_B10G11R11_UFLOAT_PACK32)) return 1;
    return 0;
}
void vk_x_src_use(const vkimg_t *im, const char *what);
// DM_VK_X_SRC_RB (gfx_vk_present.c reads it back before its blit): the largest image the watched memory was seen through, kept as values and not as a pointer
// (an image record can be swept; its VkImage outlives the sweep). Only an image in GENERAL is reported - the layout the present's copy names.
static VkImage g_src_im_img; static uint32_t g_src_im_w, g_src_im_h; static int g_src_im_fmt = -1, g_src_im_lay; static uint64_t g_src_im_pool; static int64_t g_src_im_off;
int vk_x_src_image(VkImage *img, uint32_t *w, uint32_t *h, int *fmt, uint64_t *pool, int64_t *off) {
    if (!g_src_im_img || g_src_im_lay != (int)VK_IMAGE_LAYOUT_GENERAL) return 0;
    *img = g_src_im_img; *w = g_src_im_w; *h = g_src_im_h; *fmt = g_src_im_fmt; *pool = g_src_im_pool; *off = g_src_im_off; return 1;
}
// the same image with the layout it was last seen in - what a clear of it needs (DM_VK_X_SRC_CLR), where the readback above needs the layout its copy names
int vk_x_src_image_lay(VkImage *img, uint32_t *w, uint32_t *h, int *fmt, int *lay, uint64_t *pool, int64_t *off) {
    if (!g_src_im_img) return 0;
    *img = g_src_im_img; *w = g_src_im_w; *h = g_src_im_h; *fmt = g_src_im_fmt; *lay = g_src_im_lay; *pool = g_src_im_pool; *off = g_src_im_off; return 1;
}
// DM_VK_X_SRC_RB round 12 (gfx_vk_present.c copies both out separately, once, after the frame's submissions and before its blit): the TWO paths over the watched
// guest address, each kept as values and not as a pointer (an image record can be swept; its VkImage and the allocation under it outlive the sweep) - the colour
// attachment the watched draws write (mi_att_note, from the pass's end) and the image the composite's descriptor resolves to over that memory (vk_x_src_use).
// Two different VkImages, or one VkImage in two allocations, is the round-6 hypothesis B; one image in one allocation closes it with identity.
extern uint64_t g_tex_frame;   // presents so far (declared here: the record below is filled from the pass code above its own declaration)
typedef struct { VkImage img; VkDeviceMemory mem; uint32_t w, h; int fmt, nvn, lay, pass; uint64_t pool; int64_t off; uint64_t frame, n; } xpath_t;
static xpath_t g_att_path, g_smp_path;
void mi_att_note(const vkimg_t *a) {   // the pass that draws into the watched memory set its colour 0 to this image
    static uint64_t n;
    if (!a || !a->img) return;
    g_att_path = (xpath_t){a->img, a->mem, a->w, a->h, (int)a->fmt, a->nvn_format, (int)a->layout, g_sub_pass - 1, a->pool, a->off, g_tex_frame, ++n};
}
int vk_x_path_att(VkImage *img, VkDeviceMemory *mem, uint32_t *w, uint32_t *h, int *fmt, int *lay, int *pass, uint64_t *pool, int64_t *off, uint64_t *frame) {
    if (!g_att_path.img) return 0;
    if (img) *img = g_att_path.img; if (mem) *mem = g_att_path.mem; if (w) *w = g_att_path.w; if (h) *h = g_att_path.h;
    if (fmt) *fmt = g_att_path.fmt; if (lay) *lay = g_att_path.lay; if (pass) *pass = g_att_path.pass;
    if (pool) *pool = g_att_path.pool; if (off) *off = g_att_path.off; if (frame) *frame = g_att_path.frame; return 1;
}
int vk_x_path_smp(VkImage *img, VkDeviceMemory *mem, uint32_t *w, uint32_t *h, int *fmt, int *lay, int *pass, uint64_t *pool, int64_t *off, uint64_t *frame) {
    if (!g_smp_path.img) return 0;
    if (img) *img = g_smp_path.img; if (mem) *mem = g_smp_path.mem; if (w) *w = g_smp_path.w; if (h) *h = g_smp_path.h;
    if (fmt) *fmt = g_smp_path.fmt; if (lay) *lay = g_smp_path.lay; if (pass) *pass = g_smp_path.pass;
    if (pool) *pool = g_smp_path.pool; if (off) *off = g_smp_path.off; if (frame) *frame = g_smp_path.frame; return 1;
}
// DM_VK_X_SRC_RB round 14: which image is which, asked by the `memid:` line (gfx_vk_tex.c). Round 13's reading of its own handles was ambiguous - "srcpclr clears
// 0x7aba442d40 while srcp: reports 0x7b2a463ef0" is one object seen twice (a vkimg_t and the VkImage it holds), not two images - so the memory dump names each
// image's role in the same line as its handles: 0 the colour attachment the watched draws write (mi_att_note), 1 the image the composite samples (vk_x_src_use),
// 2 the image the present's blit reads (present_one)
static VkImage g_xr_blit;
void vk_x_role_blit(VkImage i) { if (i) g_xr_blit = i; }
VkImage vk_x_role_img(int w) { return w == 0 ? g_att_path.img : w == 1 ? g_smp_path.img : g_xr_blit; }
// DM_VK_X_SRC_BATCH=<bits> (debugging; unset: 0 and nothing below ever runs): one switch for a batch of "benign state" candidates, all applied to the draws
// whose colour target 0 is the memory DM_VK_X_SRC names - the memory round 7 measured being written 41 times a frame (passes 55, 56 and 60) and round 8
// measured black. Each bit is one way a colour write can be lost that is not the shader's own output:
//   1  colour write mask 0xf and blending off             (the channel-mask state / decode: hle_nvn.c SetChannelMask, the wmask of gfx_vk_exec_draws.inc)
//   2  depth test, depth write and stencil test off       (nothing can be rejected by depth or stencil)
//   4  rasterizerDiscardEnable off                        (a conditional kill cannot remove every fragment)
//   8  scissor and viewport forced to the full attachment (no pixel outside the game's own rectangle)
//   16 the pass's colour store op forced to STORE         (the pass cannot throw the colour away: begin_pass, gfx_vk_exec_passes.inc)
//   32 the rule ignored that a fragment shader without a declared output 0 writes no colour (outputs -> wmask, gfx_vk_exec_draws.inc)
// Every bit is counted on its own and reports (a) the first draw on which it really changed a value (batch: <what> changed X -> Y at draw ...), and (b) once
// a second, how many draws of the frame each bit touched and how many it changed since the run began - a bit that never changed a value says so in those words,
// because a candidate that never fired must not read like a candidate that was tested.
static int g_xs_batch = -1;
static int g_xs_vp, g_xs_vp_pass, g_xs_vp_draw;   // set per draw by prepare_draw: this draw is into the watched memory and bit 8 is armed
static uint32_t g_xs_frm, g_xs_all_frm, g_xs_frm_touch[6], g_xs_frm_chg[6], g_xs_all_chg[6];
static uint64_t g_xg_all_frm;
static int xs_batch(void) {
    const char *e;
    if (g_xs_batch >= 0) return g_xs_batch;
    e = getenv("DM_VK_X_SRC_BATCH"); g_xs_batch = e ? atoi(e) : 0;
    if (g_xs_batch) VKLOG("DM_VK_X_SRC_BATCH=%d: the draws whose colour target 0 is the memory DM_VK_X_SRC names (%s%#llx+%#llx) get the benign-state batch: mask+blend %d, depth %d, rdisc %d, scissor/viewport %d, store %d, outputs %d",
        g_xs_batch, g_src_anypool ? "any+" : "", (unsigned long long)g_src_pool, (unsigned long long)g_src_off,
        !!(g_xs_batch & 1), !!(g_xs_batch & 2), !!(g_xs_batch & 4), !!(g_xs_batch & 8), !!(g_xs_batch & 16), !!(g_xs_batch & 32));
    return g_xs_batch;
}
// DM_VK_X_GEOM=<bits> (unset: every block below is inert, one branch per draw): the geometry class - what the draw hands the GPU.
// Round 8 measured the memory of the watched image black and round 9 exhausted the state class on the 110 draws a frame that write it (mask+blend 109/110,
// scissor/viewport 110/110, depth/stencil, rasterizer discard, store op and declared outputs never changed a value), so the remaining class is the draw
// itself: whether the command reaches the GPU at all, and whether the vertices the game supplies cover a pixel.
//   1  the draw replaced by OUR OWN command: vkCmdDraw(<the game's count, at least 3>, the game's instances) over a full-screen-quad vertex shader
//      (dm/android/shaders/maskclear.vert: gl_VertexIndex only, no vertex buffer, no guest data) and flatdbg.frag (magenta), every other state benign
//      (mask 0xf, no blend, no depth/stencil, no cull, fill, triangle list, a quarter-attachment viewport);
//      magenta in the watched memory then says the pass, the attachment, the pipeline bind and the colour write path all work
//   2  the same vertex/fragment substitution but on the game's own draw command (its indices and offsets drive gl_VertexIndex) - the honest variant
//   8  the same witness line on the draws DM_VK_X_FIN names (the image the present blits from, which a raw clear proves reaches the screen): the reference
// The witness (geom:) is printed for the first 8 draws of each kind and then every 600th, and the once-a-second geom: summary says whether the probe ran
// at all - so a substituted draw that paints nothing is told from a probe that never fired.
static int g_xg_geom = -1, g_xg_quad;   // g_xg_quad: 1 or 2 on a draw whose command prepare_draw replaced (read by draw/draw_idx), 0 otherwise
static uint32_t g_xg_frm, g_xg_quad_frm; static uint64_t g_xg_nw, g_xg_nr, g_xg_nq;   // this present: matched draws, substituted; all run: witness lines, substitutions
static uint32_t g_ab_frm; static int g_ab_draw = -1;   // round 26 (DM_VK_X_AB): substituted draws this present, and which half the last one was (-1 none, 0 A vertex, 1 B fragment)
// ---------------- round 27 --------------
// atrb (DM_VK_X_ATRB, DEFAULT ON, =0 turns it off): the attachment the LAST substituted or synthetic draw of the open pass was bound to, and the
// guest image behind it (the one the copy-back writes), captured at that draw and read back once at the pass end by gfx_vk_exec_passes.inc atrb_record.
// A shadrb: window is the first three presents (the boot, before any substitution exists); this one fires on the first substituted A draw, the first
// substituted B draw and the first synthetic draw of the run, whatever present they land in - which is the only moment the answer exists.
// tag: -1 none, 0 A, 1 B, 2 the synthetic triangle. g_at_store: the pass's colour 0 store op at that draw (DONT_CARE may discard the tiles).
static vkimg_t *g_at_att, *g_at_guest; static int g_at_tag = -1, g_at_store;
// The write-mask rule (DM_VK_X_WMASK, DEFAULT ON, =0 restores the old behaviour exactly): a draw whose fragment shader declares colour output 0, whose pass
// binds colour 0, and whose DECODED channel mask for slot 0 is 0 - nothing at all - writes neither a fragment nor a depth value. The fork's own masklog:
// comment names chmask 0 as the second of the three ways to lose every colour write (gfx_vk_exec_draws.inc); round 21's DM_VK_X_VIN rule already lets the
// declared outputs win, but only for a mask that is not 0, so exactly that case is left. g_wm_frm/g_wm_all count the draws it restored a mask for.
static uint64_t g_wm_frm, g_wm_all; static int g_wm_lines;
static int wm_on(void) { static int v; if (v == 0) { const char *e = getenv("DM_VK_X_WMASK"); v = !(e && *e && !atoi(e)) ? 1 : 2; }
    return v == 1; }
static uint32_t g_xg_ctrl_frm; static uint64_t g_xg_nc;   // bit 16 (the positive control): the same substitution on the REFERENCE draws (the ones round 6 painted the screen magenta on), and how many this present / this run
static int xg_geom(void) {
    const char *e;
    if (g_xg_geom >= 0) return g_xg_geom;
    e = getenv("DM_VK_X_GEOM"); g_xg_geom = e ? atoi(e) : 0;
    if (g_xg_geom) VKLOG("DM_VK_X_GEOM=%d: the geometry probe on the draws whose colour target 0 is the memory DM_VK_X_SRC names (%s%#llx+%#llx): quad substitution %d, on the game's own command %d, witness on the reference %d",
        g_xg_geom, g_src_anypool ? "any+" : "", (unsigned long long)g_src_pool, (unsigned long long)g_src_off,
        !!(g_xg_geom & 1), !!(g_xg_geom & 2), !!(g_xg_geom & 8));
    return g_xg_geom;
}
static void xs_touch(int i, int changed) {   // i: the bit index 0..5; "changed": this bit really replaced the game's value on this draw (or pass)
    if (i < 0 || i > 5) return;
    g_xs_frm_touch[i]++;
    if (changed) { g_xs_frm_chg[i]++; g_xs_all_chg[i]++; }
}
static int g_rd_touch = 1, g_x_rdkeep, g_x_nskipvs; static uint64_t g_x_skipvs[8];   // DM_VK_RD_TOUCH, DM_VK_X_RDKEEP, DM_VK_X_SKIPVS (see prepare_draw)
static int g_x_nskipfs; static uint64_t g_x_skipfs[16];   // DM_VK_X_SKIPFS: bounded live fragment-shader bisection
static uint64_t g_x_cutfs, g_prev_fs;   // DM_VK_X_CUTFS: isolate a fragment shader between pass dumps
static uint64_t g_list_vs, g_list_fs;
static char g_x_tracesize[40], g_x_traceframe[40]; static int g_x_traceframe_on;
// DM_VK_WATCH=<pool offset, hex>[#n] (live): log the next n (20) uses of images at that offset of their pool (attachment, sampled, copy), with the pass and present
// numbers, to find what fills a texture a pass reads
static long long g_watch_off = -1; static int g_watch_n; extern uint64_t g_tex_frame;
// DM_VK_UBO_LOG=<shader key, hex>[#n] (live): log the next n (40) uniform buffers that shader reads (present, stage, register, address, a hash and the first 16 words)
static uint64_t g_ubolog_key; static int g_ubolog_n;
static void ubo_log(const vkshader_t *s, int st, int reg, uint64_t a, uint64_t n) {
    if (!g_ubolog_key || s->key != g_ubolog_key || g_ubolog_n <= 0) return;
    g_ubolog_n--; uint8_t buf[4096]; if (n > sizeof buf) n = sizeof buf; void vk_ubd_read(uint64_t a, uint64_t n, uint8_t *dst); vk_ubd_read(a, n, buf);
    uint64_t h = 1469598103934665603ull; for (uint64_t i = 0; i < n; i++) h = (h ^ buf[i]) * 1099511628211ull; float f[16] = {0}; memcpy(f, buf, n < 64 ? n : 64);
    // every word of 512 bytes, as floats: from byte 0, or from DM_VK_UBO_LOG_FROM=<byte offset> (live, a multiple of 16) for fields further in
    const char *fe = getenv("DM_VK_UBO_LOG_FROM"); uint32_t from = fe ? (uint32_t)atoi(fe) & ~15u : 0; if (from >= n) from = 0;
    char t[4096]; int k = from ? snprintf(t, sizeof t, "(from +%u) ", from) : 0; uint32_t nw = (uint32_t)(n - from < 512 ? n - from : 512) / 4; (void)f;
    for (uint32_t i = 0; i < nw && k < (int)sizeof t - 24; i++) { float v; memcpy(&v, buf + from + 4 * i, 4); k += snprintf(t + k, sizeof t - k, "%s%g", i ? (i % 4 ? " " : " | ") : "", v); }
    if (st == 0 && reg == 0 && S.vbuf[0].address) {   // the vertex stream 0 the draw reads, hashed the same way (CPU view at replay)
        uint64_t vn = S.vbuf[0].size > sizeof buf ? sizeof buf : S.vbuf[0].size, vh = 1469598103934665603ull; memcpy(buf, (const void *)(uintptr_t)S.vbuf[0].address, vn);
        for (uint64_t i = 0; i < vn; i++) vh = (vh ^ buf[i]) * 1099511628211ull;
        float v[6] = {0}; memcpy(v, buf, vn < 24 ? vn : 24);
        if (S.rt_has_dep) VKLOG("ubo: present %llu pass %d depth target pool %#llx+%#llx serial %llu; depth test %d func %d", (unsigned long long)g_tex_frame, g_sub_pass - 1,
                                (unsigned long long)(uintptr_t)S.rt_dep.pool, (unsigned long long)S.rt_dep.off, (unsigned long long)S.rt_dep.serial, S.ds.dt, S.ds.df);
        VKLOG("ubo: present %llu vertex stream 0 %#llx +%llu hash %016llx: %g %g %g %g %g %g", (unsigned long long)g_tex_frame, (unsigned long long)S.vbuf[0].address, (unsigned long long)S.vbuf[0].size,
              (unsigned long long)vh, v[0], v[1], v[2], v[3], v[4], v[5]);
        void vk_ubd_read(uint64_t a, uint64_t n, uint8_t *dst); vk_ubd_read(a, n, buf); }
    VKLOG("ubo: present %llu pass %d stage %d c%d %#llx +%llu hash %016llx: %s", (unsigned long long)g_tex_frame, g_sub_pass - 1, st, reg, (unsigned long long)a, (unsigned long long)n, (unsigned long long)h, t);
}
// DM_VK_TEXDUMP=<pool hex>+<offset hex> (read when a pass dump starts; the trace prints both): during the dump, the first sampled image there is blitted (level 0, up to 6 layers)
// into RGBA16F images and dumped with the passes, so a compressed texture (BC6H cube maps...) can be looked at decoded by the GPU
static long long g_td_off = -1; static unsigned long long g_td_pool; static vkimg_t *g_td_im; static int g_td_done;
void vk_texdump_note(vkimg_t *im) { if (g_td_off >= 0 && !g_td_done && !g_td_im && im && im->off == g_td_off && im->pool == g_td_pool) g_td_im = im; }
// the pass list (DM_VK_TRACE_PASS=-2, DM_VK_LIST_AT): the images each pass or dispatch reads, by pool offset, printed at its end
static uint64_t g_lst_rd[48]; static int g_lst_nrd;
// the images each stage's set was last collected with (prepare_draw: a memoized set keeps its last collection's), for the order barrier check below
typedef struct { uint64_t pool; int64_t off, size; } stimg_t;
static stimg_t g_stimg[3][32]; static const vkimg_t *g_stimg_im[3][32]; static int g_stn[3], g_coll_st = -1;
// Order-only barriers inside a pass (profile key order_keep; DM_VK_ORDER_KEEP=0/1, live, overrides it). Every barrier ends the pass (OP_BARRIER), and on a tiled GPU each
// pass begun again on the same attachments stores and loads all of them: Monster Hunter Rise orders its fragments (NVN barrier 0x2, sometimes 0x1) between almost every
// draw of its decal, transparent and effect passes on the 960x540 scene (B10G11R11 + R8 + D24S8), 98 of its 182 passes a frame begun again that way. With the key a barrier
// of only ORDER_PRIMITIVES / ORDER_FRAGMENTS / ORDER_FRAGMENTS_TILED leaves the pass open and is decided at the next draw (prepare_draw): the pass ends there, with the
// barrier, when that draw samples one of the pass's attachments, or a shader of it or of an earlier draw of the pass writes memory (shader_wmem). Attachment writes
// themselves keep their order inside a pass (primitive order). Off by default: Xenoblade Chronicles 3's characters tore with such barriers kept
static int g_order_keep, g_order_pending, g_order_check, g_pass_wmem; uint64_t g_order_kept, g_order_ended;   // (kept / ended: gfx_vk_present.c reports them)
static void list_reads(const char *what) {
    if (!g_lst_nrd) return;
    char t[1024]; int k = 0; for (int i = 0; i < g_lst_nrd && k < (int)sizeof t - 24; i++) k += snprintf(t + k, sizeof t - k, " %llx", (unsigned long long)g_lst_rd[i]);
    VKLOG("    %s reads%s", what, t); g_lst_nrd = 0;
}
void vk_watch(const vkimg_t *im, const char *what) {
    if (g_x_listpasses && im && what[0] == 's') { uint64_t o = (uint64_t)im->off; int i = 0; while (i < g_lst_nrd && g_lst_rd[i] != o) i++; if (i == g_lst_nrd && i < 48) g_lst_rd[g_lst_nrd++] = o; }
    if (g_coll_st >= 0 && im && what[0] == 's') { if (g_stn[g_coll_st] < 32) { g_stimg_im[g_coll_st][g_stn[g_coll_st]] = im; g_stimg[g_coll_st][g_stn[g_coll_st]++] = (stimg_t){im->pool, im->off, im->size}; } else g_stn[g_coll_st] = 33; }   // 33: too many to keep
    if (im && g_fin_fmt >= 0) vk_x_fin_use(im, what);   // DM_VK_X_FIN: the sampled images of a finatt: draw, and any non-attachment use of the presented image's kind
    if (im && g_src_on) vk_x_src_use(im, what);   // DM_VK_X_SRC: every use of the memory the screen is composed from (see its doc above)
    if (g_watch_off < 0 || !im || im->off != g_watch_off || g_watch_n <= 0) return;
    g_watch_n--; VKLOG("watch: present %llu pass %d (%ux%u): %s %ux%u fmt %d pool %#llx+%#llx (image %p, nvn flags %#x, %d overlapping)", (unsigned long long)g_tex_frame, g_sub_pass - 1, S.pass_w, S.pass_h, what, im->w, im->h, im->fmt,
                       (unsigned long long)im->pool, (unsigned long long)im->off, (const void *)im, im->flags, im->novl);
}
// DM_VK_X_FIN: the images a finatt: draw samples (collected by prepare_draw with g_fin_coll, this is the hook that sees them), and every use of an image of the
// present's own kind that is not an attachment (a copy's source or destination, a clear, a storage use): if no draw writes the presented image, this is where it
// is filled instead.
static void fin_samp_note(const vkimg_t *im) {
    for (int i = 0; i < g_fin_nsamp; i++) if (g_fin_samp[i].im == im) return;
    if (g_fin_nsamp >= 8) return;
    // The format of the view this image is bound through is NOT vk_view_fmt here: vk_watch runs inside vk_tex_view (gfx_vk_tex.c), before that call writes
    // vk_view_fmt, so it read the format of the previous view the thread made - another texture's. Splatoon 3 printed "image fmt 64 view fmt 43" for a
    // 1920x1080 A2B10G10R10 image no view of which was ever made in format 43 (the DM_VK_VIEW_FMT guard in vk_tex_view_as stayed silent over whole runs, and
    // so did the UBWC fixed-format one). vk_bind_fmt fills the real one in once the binding is resolved (-1: no view was resolved for it).
    g_fin_samp[g_fin_nsamp].im = im; g_fin_samp[g_fin_nsamp].vfmt = (VkFormat)-1; g_fin_nsamp++;
}
// DM_VK_X_FIN / DM_VK_X_SRC: the format of the view a sampled image is really bound through, from the call that made or found that view (gfx_vk_exec_descriptors.inc
// tex_desc_for reads vk_view_fmt right after vk_tex_view). This is the only place that knows it: vk_watch, where both census lines used to read vk_view_fmt, runs
// before the value exists. Every other binding returns at the two tests below, so a normal run pays nothing for it.
static int g_src_pend;   // a srcsample: line waiting for the format of the view its binding resolved to
void vk_bind_fmt(vkimg_t *im, int fmt) {
    if (!im) return;
    if (g_fin_coll) {
        for (int i = 0; i < g_fin_nsamp; i++) if (g_fin_samp[i].im == im) { g_fin_samp[i].vfmt = (VkFormat)fmt; goto srcpend; }
        if (g_fin_nsamp < 8) { g_fin_samp[g_fin_nsamp].im = im; g_fin_samp[g_fin_nsamp].vfmt = (VkFormat)fmt; g_fin_nsamp++; }   // a memoized view: vk_watch never saw it, so the list learns it here
    }
srcpend:
    if (g_src_pend && src_mem(im)) { g_src_pend = 0;   // (the binding this pend was held for: a dummy view leaves it for the next watched sample)
        VKLOG("srcsample: present %llu pass %d: the memory pool %#llx+%#llx (%ux%u image fmt %d, bound through a view in fmt %d) is sampled (use %llu; the set was built for this draw)",
             (unsigned long long)g_tex_frame, g_sub_pass - 1, (unsigned long long)im->pool, (unsigned long long)im->off, (unsigned)im->w, (unsigned)im->h, (int)im->fmt, fmt,
             (unsigned long long)g_src_nsamp); }
}
void vk_x_fin_use(const vkimg_t *im, const char *what) {   // called by vk_watch (any use of an image, not only a sampled one)
    if (g_fin_coll && what[0] == 's') { fin_samp_note(im); return; }
    if (!fin_img(im) || what[0] == 's' || what[0] == 'a') return;   // ('a': an attachment use - finatt:/finpass: name those)
    if (g_fin_nuse++ < 8) VKLOG("finuse: present %llu pass %d: %s of image %p %ux%u fmt %d pool %#llx+%#llx (%d overlapping images)", (unsigned long long)g_tex_frame, g_sub_pass - 1,
        what, (const void *)im, (unsigned)im->w, (unsigned)im->h, (int)im->fmt, (unsigned long long)im->pool, (unsigned long long)im->off, im->novl);
}
// DM_VK_X_FIN (gfx_vk_present.c present_one hands over the image the blit reads, once a game frame): what the frame that was just replayed did to it, so a black
// screen says whether the passes into the window texture run at all, how many draws they carry, and whether that is the very image being blitted.
void vk_x_fin_present(VkImage img) {
    if (g_fin_fmt < 0) { g_fin_frm_pass = g_fin_frm_draws = g_fin_frm_pspass = g_fin_frm_psdraws = 0; return; }
    int known = 0; for (int i = 0; i < g_fin_npres_img; i++) if (g_fin_pres[i] == img) known = 1;
    if (!known && g_fin_npres_img < 8) { g_fin_pres[g_fin_npres_img++] = img; }
    uint64_t n = ++g_fin_npres;
    if (n <= 8 || n % 600 == 0) VKLOG("finpresent: present %llu: the blit reads image %p (%s, %d of up to 8 images seen presented); since the previous present %llu passes and %llu draws wrote a fmt %d image at least %u wide as a colour target, %llu of those passes and %llu draws wrote this very image",
        (unsigned long long)g_tex_frame, (void *)img, known ? "seen presented before" : "not presented before", g_fin_npres_img,
        (unsigned long long)g_fin_frm_pass, (unsigned long long)g_fin_frm_draws, g_fin_fmt, (unsigned)g_fin_minw, (unsigned long long)g_fin_frm_pspass, (unsigned long long)g_fin_frm_psdraws);
    g_fin_frm_pass = g_fin_frm_draws = g_fin_frm_pspass = g_fin_frm_psdraws = 0; g_fin_npass = 0;
}
// DM_VK_X_SRC: one use of the watched memory. A sampled use is the composite reading it (the draws that consume the scene); an attachment use is counted by
// srcpass: / srccensus: instead; everything else (a copy's source or destination, a buffer copy, a clear) is the route by which such a memory can be filled
// without ever being a colour target. srcsample: lines are printed for the first 16 sampled uses and then every 2000th, srcuse: for the first 8 others.
void vk_x_src_use(const vkimg_t *im, const char *what) {
    // vk_watch calls this for every image of every draw; only the watched memory is this switch's business (before this test the switch logged a line for
    // the first 16 sampled bindings of every frame, watched memory or not, which is what made the 17:31 log unreadable)
    if (!im || !src_mem(im)) return;
    if ((uint64_t)im->w * im->h > (uint64_t)g_src_im_w * g_src_im_h) {   // DM_VK_X_SRC_RB: the widest image over that memory, for the present's readback
        g_src_im_img = im->img; g_src_im_w = im->w; g_src_im_h = im->h; g_src_im_fmt = (int)im->fmt; g_src_im_lay = (int)im->layout; g_src_im_pool = im->pool; g_src_im_off = im->off; }
    if (what[0] == 'a') return;   // an attachment use: srcpass: / srccensus: name those (with the pass's draw count)
    if (what[0] == 's') { if (g_src_nsamp++ < 16 || g_src_nsamp % 2000 == 0) g_src_pend = 1;   // the line itself comes from vk_bind_fmt, with the view's real format
        // DM_VK_X_SRC_RB round 12: the image the composite's descriptor resolved this memory to, this frame (the last sampled use of the frame wins: it is the
        // present's composite). Kept with its allocation, so the present can compare identity and not handles
        if (g_smp_path.frame != g_tex_frame || !g_smp_path.img || (uint64_t)im->w * im->h >= (uint64_t)g_smp_path.w * g_smp_path.h) {
            static uint64_t n2;
            g_smp_path = (xpath_t){im->img, im->mem, im->w, im->h, (int)im->fmt, im->nvn_format, (int)im->layout, g_sub_pass - 1, im->pool, im->off, g_tex_frame, ++n2};
        }
        return; }
    if (g_src_nuse++ < 8) VKLOG("srcuse: present %llu pass %d: %s of image %p %ux%u fmt %d pool %#llx+%#llx (use %llu)", (unsigned long long)g_tex_frame, g_sub_pass - 1,
        what, (const void *)im, (unsigned)im->w, (unsigned)im->h, (int)im->fmt, (unsigned long long)im->pool, (unsigned long long)im->off, (unsigned long long)g_src_nuse);
}
// DM_VK_X_SRC (gfx_vk_present.c calls this once a game frame, next to vk_x_fin_present): the frame's census of wide colour targets by memory. The watched
// memory is marked when it was bound as a target, so a frame in which it is not in the list at all says no pass of this replay ever writes it.
void vk_x_src_present(void) {
    static uint64_t npres;
    g_wp_frm = 0;   // Round 18: the forced-write-state counter is a per-frame one, and this runs once a game frame whatever DM_VK_X_SRC says
    if (!g_src_on) { g_src_ncen = 0; return; }
    uint64_t n = ++npres;
    if (n <= 8 || n % 600 == 0) {
        char t[1400]; int k = 0; t[0] = 0;
        for (int i = 0; i < g_src_ncen && k < (int)sizeof t - 96; i++) { const src_cen_t *c = &g_src_cen[i]; int r = snprintf(t + k, sizeof t - (size_t)k, "%s%#llx+%#llx %ux%u fmt %d %s: %u passes %u draws", i ? " | " : "",
            (unsigned long long)c->pool, (unsigned long long)c->off, c->w, c->h, c->fmt, c->depth ? "depth" : "colour", c->passes, c->draws);
            if (r < 0 || (size_t)r >= sizeof t - (size_t)k) break; k += r; }
        VKLOG("srccensus: present %llu: %d images at least %u wide bound as a target this frame; the watched memory pool %s%#llx was a target in %u passes and %u draws%s%s",
            (unsigned long long)g_tex_frame, g_src_ncen, (unsigned)g_src_minw, g_src_anypool ? "any+" : "", (unsigned long long)g_src_off, g_src_frm_pass, g_src_frm_draws,
            g_src_ncen ? ": " : " (none at all)", t);
    }
    if (g_xs_batch > 0) {   // DM_VK_X_SRC_BATCH: once a second, what each candidate of the batch was applied to - and which of them never changed a value
        uint64_t n2 = ++g_xs_all_frm;
        if (n2 <= 8 || n2 % 60 == 0) {
            static const char *nm[6] = {"mask 0xf + blend off", "depth/stencil off", "rdisc off", "scissor/viewport full", "colour store STORE", "outputs ignored"};
            char t[960]; int k = 0; t[0] = 0;
            for (int i = 0; i < 6 && k < (int)sizeof t - 150; i++) {
                if (!(g_xs_batch & (1 << i))) { k += snprintf(t + k, sizeof t - (size_t)k, "%sbit %d (%s): not armed", i ? " | " : "", i + 1, nm[i]); continue; }
                k += snprintf(t + k, sizeof t - (size_t)k, "%sbit %d (%s): %u this frame (%u changed), %u changed in %llu frames%s", i ? " | " : "", i + 1, nm[i],
                              g_xs_frm_touch[i], g_xs_frm_chg[i], g_xs_all_chg[i], (unsigned long long)n2, g_xs_all_chg[i] ? "" : " - NEVER CHANGED A VALUE");
            }
            VKLOG("batch: present %llu: %u draws this frame had colour target 0 on the watched memory; DM_VK_X_SRC_BATCH=%d: %s", (unsigned long long)g_tex_frame, g_xs_frm, g_xs_batch, t);
        }
    }
    { int xgg = g_src_on ? xg_geom() : 0;
    if (xgg > 0) {   // DM_VK_X_GEOM: did the probe run, and on how many draws - the substitute for a witness line nothing else can give
        uint64_t n2 = ++g_xg_all_frm;
        if (n2 <= 8 || n2 % 60 == 0)
            VKLOG("geom: present %llu: %u draws this frame had colour target 0 on the watched memory, %u of them substituted; %u of the reference draws substituted (the positive control); %llu witness lines (watched) and %llu (reference), %llu substitutions so far (%llu of them on the reference), DM_VK_X_GEOM=%d",
                  (unsigned long long)g_tex_frame, g_xg_frm, g_xg_quad_frm, g_xg_ctrl_frm, (unsigned long long)g_xg_nw, (unsigned long long)g_xg_nr, (unsigned long long)g_xg_nq, (unsigned long long)g_xg_nc, xgg);
    } }
    g_xg_frm = 0; g_xg_quad_frm = 0; g_xg_ctrl_frm = 0;
    memset(g_xs_frm_touch, 0, sizeof g_xs_frm_touch); memset(g_xs_frm_chg, 0, sizeof g_xs_frm_chg); g_xs_frm = 0;
    g_src_ncen = 0; g_src_frm_pass = g_src_frm_draws = 0; g_src_npass = 0;
}
// ---------------- round 17: the window (swap chain) memory - who writes the image the present blits ----------------
// DM_VK_X_WIN=<pool hex>[:<colour>] | 1[:<colour>] (debugging; unset: none of this runs). The present's blit reads the NVN window texture - the swap chain's
// three 1920x1080 images over one pool (nvnWindowInitialize's "swap chain 3 textures"). Everything before this round followed the SCENE memory (DM_VK_X_SRC) and
// the scene image is written by the frame's passes, yet the screen stays black: the last unexplained step is whether anything ever writes the images the blit
// reads, and who. This switch follows that pool as memory, the way DM_VK_X_SRC follows the scene:
//   win:       once, the pool (from the first image the blit reads, when the value is 1) and every image the registry holds over it, with its allocation;
//   winpass:   every pass of a frame that binds one of those images as a colour attachment - pass, render area, slot, load/store, the pass's draw count;
//   windraw:   once a frame: how many such passes and draws it had, the first and the last one before the blit, and whether the image the blit reads is one of
//              them (identity, not handles) - a frame with none at all says nothing in the replayed frame draws into the screen's source;
//   winc:      a raw vkCmdClearColorImage of every colour image over that pool at the start of a frame (4-frame bursts every 5 s, a colour of its own so it is
//              never mistaken for DM_VK_X_FRAME_CLR's green): if the screen shows that colour, the window texture IS what reaches the panel and a clear of it lands,
//              so the black is the absence of writes in memory; if it does not, the blit's source is not what is on screen.
static int g_win_on = -1, g_win_auto = 1; static uint64_t g_win_pool; static uint64_t g_win_frames, g_win_all_pass, g_win_all_draws, g_win_nlines;
static uint32_t g_win_frm_pass; static uint64_t g_win_frm_draws;
// Round 18: the HDR scene target - the image the frame's 399 3D draws write (fmt 122 B10G11R11 / fmt 16 RGBA16F, 1920 wide) and the one memory of the chain the
// readback has never looked at. Kept as its widest binding of the run so the present can copy it out beside the two watched images (DM_VK_X_HDR_RB).
static VkImage g_hdr_img = VK_NULL_HANDLE; static uint32_t g_hdr_w, g_hdr_h; static int g_hdr_fmt = -1, g_hdr_lay = 0; static int g_hdr_on = -1;
static int hdr_on(void) { if (g_hdr_on < 0) { const char *e = getenv("DM_VK_X_HDR_RB"); g_hdr_on = e && *e && atoi(e) ? 1 : 0; } return g_hdr_on; }
int vk_x_hdr_target_get(VkImage *img, uint32_t *w, uint32_t *h, int *fmt, int *lay) {
    if (!hdr_on() || g_hdr_img == VK_NULL_HANDLE) return 0;
    *img = g_hdr_img; *w = g_hdr_w; *h = g_hdr_h; *fmt = g_hdr_fmt; *lay = g_hdr_lay; return 1;
}
// Round 19: the DEPTH attachment of that same pass (the one the frame's 3D draws write through), kept for the readback beside the HDR target. It decides between the
// two shapes of "nothing paints": if the game's depth buffer is bit-clear everywhere too, nothing inside a game pass writes at all - colour and depth alike - and
// the pass / attachment configuration is the fault; if the depth buffer HAS content, the pass writes and colour attachment 0 specifically fails.
static VkImage g_dep_img = VK_NULL_HANDLE; static uint32_t g_dep_w, g_dep_h; static int g_dep_fmt = -1, g_dep_lay = 0, g_dep_aspect = 0;
void vk_x_depth_note(const vkimg_t *im) {
    if (!im || !(im->aspect & VK_IMAGE_ASPECT_DEPTH_BIT) || im->samples > 1) return;
    g_dep_img = im->img; g_dep_w = im->w; g_dep_h = im->h; g_dep_fmt = (int)im->fmt; g_dep_lay = (int)im->layout; g_dep_aspect = (int)im->aspect;
}
int vk_x_depth_target_get(VkImage *img, uint32_t *w, uint32_t *h, int *fmt, int *lay, int *aspect) {
    if (g_dep_img == VK_NULL_HANDLE) return 0;
    *img = g_dep_img; *w = g_dep_w; *h = g_dep_h; *fmt = g_dep_fmt; *lay = g_dep_lay; *aspect = g_dep_aspect; return 1;
}
typedef struct { int pass, slot, fmt, load, store, ncol; VkImage img; uint32_t w, h, rw, rh; uint64_t draws; int64_t off; } winps_t;
static winps_t g_win_first, g_win_last;   // this frame's first and last pass over the window memory
static int win_on(void) {
    if (g_win_on >= 0) return g_win_on;
    const char *e = getenv("DM_VK_X_WIN"); g_win_on = 0; g_win_auto = 1; g_win_pool = 0;
    if (!e || !*e) {
        // Round 18: DM_VK_X_WINPASS (default on) has to know which memory the panel's picture is blitted from before it can fix the pass that is supposed to
        // write it, so the same follow - the pool of the first image the present's blit reads - is armed by it. DM_VK_X_WINPASS=0 leaves this off.
        const char *p = getenv("DM_VK_X_WINPASS");
        g_win_on = !(p && !atoi(p)) ? 1 : 0;
        if (g_win_on) VKLOG("DM_VK_X_WINPASS (no DM_VK_X_WIN): the window memory is followed as memory anyway - the pool of the first image the present's blit reads, named once as win:, then winpass: / windraw: as in round 17; the forced-write-state fix below needs it");
        return g_win_on;
    }
    g_win_on = 1; uint64_t v = strtoull(e, NULL, 16);
    if (v > 1) { g_win_pool = v; g_win_auto = 0; }
    VKLOG("DM_VK_X_WIN=%s: the memory the present's blit reads is followed as memory - %s; winpass: names every pass of a frame that binds an image over it as a colour\n"
          "    attachment with the pass's draw count, windraw: once a frame counts them and names the first and the last before the blit, winc: clears every colour image over\n"
          "    the pool with a raw vkCmdClearColorImage in 4-frame bursts every 5 s (one colour of its own, not DM_VK_X_FRAME_CLR's green)",
          e, g_win_pool ? "the pool it names" : "the pool is taken from the first image the blit reads and named once as win:");
    return g_win_on;
}
int vk_x_win_mem(const vkimg_t *im) { if (!win_on() || !g_win_pool) return 0; return im && im->pool == g_win_pool; }
int vk_x_win_pool(uint64_t *pool) { if (!win_on() || !g_win_pool) return 0; *pool = g_win_pool; return 1; }
// once a game frame, from the present path (gfx_vk_present.c present_one after vk_x_src_present): the pool discovered, then the frame's counts and the identity of
// the image the blit is about to read against the last image written over that pool
void vk_x_win_present(const vkimg_t *im) {
    if (!win_on()) return;
    int vk_tex_pool_census(uint64_t pool, char *out, size_t n);
    if (!g_win_pool) {   // DM_VK_X_WIN=1: the first blit names the memory
        if (!im || !im->pool) { static int w1; if (!w1) { w1 = 1; VKLOG("win: DM_VK_X_WIN=1, but the present's blit has no game image behind it yet: the window pool is not named this present"); } return; }
        g_win_pool = im->pool;
        char t[1200]; int nc = vk_tex_pool_census(g_win_pool, t, sizeof t);
        VKLOG("win: the screen's source is pool %#llx - the first image the present's blit reads (image %p, VkImage %p, %ux%u VkFormat %d, guest nvn format %#x, pool+%#llx); the registry holds %d image(s) over that pool%s%s",
              (unsigned long long)g_win_pool, (const void *)im, (const void *)im->img, (unsigned)im->w, (unsigned)im->h, (int)im->fmt, im->nvn_format,
              (unsigned long long)im->off, nc, nc > 0 ? ": " : " (none: this present's blit reads an image the registry does not hold over it)", t);
    }
    uint64_t f = ++g_win_frames;
    if (f <= 8 || f % 600 == 0) {
        const char *bl = !im ? "none (no game image behind this present's blit)" : im->img == g_win_last.img && g_win_frm_pass ? "THE LAST IMAGE THE FRAME WROTE over the window memory"
                         : im->img == g_win_first.img && g_win_frm_pass ? "the image of the frame's FIRST pass over the window memory" : "NOT an image any pass of this frame bound over the window memory";
        if (!g_win_frm_pass)
            VKLOG("windraw: present %llu (frame %llu): pool %#llx: NO pass of this frame bound an image over the window memory as a colour attachment - nothing in the replayed frame draws into the screen's source; the blit reads image %p (VkImage %p, %ux%u fmt %d); %llu passes and %llu draws over that pool so far",
                  (unsigned long long)g_tex_frame, (unsigned long long)f, (unsigned long long)g_win_pool, (const void *)im, (const void *)(im ? im->img : VK_NULL_HANDLE),
                  im ? (unsigned)im->w : 0u, im ? (unsigned)im->h : 0u, im ? (int)im->fmt : -1, (unsigned long long)g_win_all_pass, (unsigned long long)g_win_all_draws);
        else
            VKLOG("windraw: present %llu (frame %llu): pool %#llx: %u pass(es) and %llu draw(s) bind an image over the window memory this frame - first: pass %d slot %d image %p (pool+%#llx, %ux%u fmt %d, load %d store %d, %d colour slots, %llu draws, render area %ux%u); last before the blit: pass %d slot %d image %p (pool+%#llx, %llu draws); the blit reads image %p (VkImage %p, %ux%u fmt %d): %s; %llu passes and %llu draws over that pool so far",
                  (unsigned long long)g_tex_frame, (unsigned long long)f, (unsigned long long)g_win_pool, g_win_frm_pass, (unsigned long long)g_win_frm_draws,
                  g_win_first.pass, g_win_first.slot, (const void *)g_win_first.img, (unsigned long long)g_win_first.off, g_win_first.w, g_win_first.h, g_win_first.fmt,
                  g_win_first.load, g_win_first.store, g_win_first.ncol, (unsigned long long)g_win_first.draws, g_win_first.rw, g_win_first.rh,
                  g_win_last.pass, g_win_last.slot, (const void *)g_win_last.img, (unsigned long long)g_win_last.off, (unsigned long long)g_win_last.draws,
                  (const void *)im, (const void *)(im ? im->img : VK_NULL_HANDLE), im ? (unsigned)im->w : 0u, im ? (unsigned)im->h : 0u, im ? (int)im->fmt : -1, bl,
                  (unsigned long long)g_win_all_pass, (unsigned long long)g_win_all_draws);
    }
    g_win_frm_pass = 0; g_win_frm_draws = 0; memset(&g_win_first, 0, sizeof g_win_first); memset(&g_win_last, 0, sizeof g_win_last);
}
// DM_VK_X_FIN: the sampled bindings of a finatt: draw as one string - image, the view's format (a view made in another format than the image reads it differently),
// size, pool offset (two images over the same memory are the same texels) and the overlapping siblings a composite could be reading instead.
static void fin_samp_str(char *d, size_t n) {
    int k = 0; if (n) d[0] = 0;
    for (int i = 0; i < g_fin_nsamp; i++) { const vkimg_t *si = g_fin_samp[i].im; int r; char vf[12];
        if ((int)g_fin_samp[i].vfmt < 0) snprintf(vf, sizeof vf, "?"); else snprintf(vf, sizeof vf, "%d", (int)g_fin_samp[i].vfmt);   // vk_bind_fmt: the view's real format
        r = snprintf(d + k, n - (size_t)k, "%s%d:%p/%p %ux%u image fmt %d view fmt %s pool %#llx+%#llx ovl %d", i ? " " : "", i, (const void *)si, (const void *)si->full,
            (unsigned)si->w, (unsigned)si->h, (int)si->fmt, vf, (unsigned long long)si->pool, (unsigned long long)si->off, si->novl);
        if (r < 0 || (size_t)r >= n - (size_t)k) break; k += r;
        if (si->novl <= 0) continue;
        r = snprintf(d + k, n - (size_t)k, " (siblings"); if (r < 0 || (size_t)r >= n - (size_t)k) break; k += r;
        for (int j = 0; j < si->novl && j < 2 && si->ovl[j]; j++) { r = snprintf(d + k, n - (size_t)k, " %p pool %#llx+%#llx", (const void *)si->ovl[j],
                (unsigned long long)si->ovl[j]->pool, (unsigned long long)si->ovl[j]->off); if (r < 0 || (size_t)r >= n - (size_t)k) break; k += r; }
        r = snprintf(d + k, n - (size_t)k, ")"); if (r < 0 || (size_t)r >= n - (size_t)k) break; k += r; }
}
static void cpu_ready_config(void) {
    const char *e = getenv("DM_VK_CPU_READY");
    g_vk_cpu_ready = !(e && !atoi(e));   // live A/B: =0 leaves CPU reads unsynchronized
}
static int g_dbg_draw_live; static uint64_t g_skip_ops_live;   // DM_VK_DBG_DRAW, DM_VK_SKIP_OPS: read with the other live switches, once a submission (bisection at a chosen moment)
static void x_read(void) { cpu_ready_config(); { const char *e = getenv("DM_VK_DBG_DRAW"); g_dbg_draw_live = e ? atoi(e) : 0; } { uint64_t s = 0; const char *e = getenv("DM_VK_SKIP_OPS"); for (const char *q = e; q && *q;) { char *n; long v = strtol(q, &n, 10); if (n == q) break; if (v > 0 && v < 64) s |= 1ull << v; q = *n ? n + 1 : n; } g_skip_ops_live = s; } const char *c = getenv("DM_VK_CB_DRAWS"); g_x_cbdraws = c ? atoi(c) : 128; g_sub_pass = 0;
    const char *fy = getenv("DM_VK_FLIPY"); g_flipy = !(fy && !atoi(fy));   // on unless DM_VK_FLIPY=0
    { const char *e = getenv("DM_VK_C2_FAST"); g_c2fast = !(e && !atoi(e)); }   // c2 segments found by their slots' hash (drv_shared); on unless DM_VK_C2_FAST=0
    if (g_x_listpasses) { g_x_listpasses = 0; setenv("DM_VK_TRACE_PASS", "-1", 1); }
    const char *tp = getenv("DM_VK_TRACE_PASS"); g_x_tracepass = tp ? atoi(tp) : -1;
    { const char *e = getenv("DM_VK_ORDER_KEEP"); g_order_keep = e ? atoi(e) != 0 : DM_GAME_ORDER_KEEP; g_order_pending = g_order_check = 0; }
    { static uint64_t until; static int done; const char *la = getenv("DM_VK_LIST_AT");   // DM_VK_LIST_AT=<present>[#n]: the pass list of every submission over n (2) presents from there; now[#n] from the current one
      if (la && !done && (!strncmp(la, "now", 3) || g_tex_frame >= (uint64_t)atoll(la))) { const char *h = strchr(la, '#'); done = 1; until = g_tex_frame + (h && atoi(h + 1) > 0 ? (uint64_t)atoi(h + 1) : 2); }
      if (until && g_tex_frame < until) { g_x_tracepass = -2; g_x_listpasses = 1; g_lst_nrd = 0; VKLOG("--- submission at present %llu", (unsigned long long)g_tex_frame); } }
    { const char *w = getenv("DM_VK_WATCH"); static char last[40]; if (!w || !*w || !strcmp(w, "0")) g_watch_off = -1;
      else if (strcmp(w, last)) { g_watch_off = strtoll(w, NULL, 16); const char *h = strchr(w, '#'); g_watch_n = h ? atoi(h + 1) : 20; }
      snprintf(last, sizeof last, "%s", w ? w : ""); }
    { const char *w = getenv("DM_VK_UBO_LOG"); static char last[40]; if (!w || !*w || !strcmp(w, "0")) g_ubolog_key = 0;
      else if (strcmp(w, last)) { g_ubolog_key = strtoull(w, NULL, 16); const char *h = strchr(w, '#'); g_ubolog_n = h ? atoi(h + 1) : 40; }
      snprintf(last, sizeof last, "%s", w ? w : ""); }
    if (g_x_traceframe_on) { g_x_traceframe_on = 0; setenv("DM_VK_TRACE_FRAME", "", 1); }   // one submission traced
    { const char *tf = getenv("DM_VK_TRACE_FRAME"); snprintf(g_x_traceframe, sizeof g_x_traceframe, "%s", tf && strcmp(tf, "0") ? tf : ""); }
    { const char *tz = getenv("DM_VK_TRACE_SIZE"); snprintf(g_x_tracesize, sizeof g_x_tracesize, "%s", tz ? tz : ""); } const char *e; g_x_nobar = (e = getenv("DM_VK_X_NOBAR")) && atoi(e); g_x_depth = (e = getenv("DM_VK_X_DEPTH")) && atoi(e); g_x_color = (e = getenv("DM_VK_X_COLOR")) && atoi(e);
    g_x_nosetc = (e = getenv("DM_VK_X_NOSETC")) && atoi(e); g_x_nodrvc = (e = getenv("DM_VK_X_NODRVC")) && atoi(e); g_x_landcut = (e = getenv("DM_VK_X_LANDCUT")) && atoi(e);
    g_x_nodispbar = (e = getenv("DM_VK_X_NODISPBAR")) && atoi(e);
    g_x_depth_clear_color = (e = getenv("DM_VK_X_DEPTH_CLEAR_COLOR")) && atoi(e);
    g_x_nokeep = (e = getenv("DM_VK_X_NOKEEP")) && atoi(e); g_x_nobc = (e = getenv("DM_VK_X_NOBC")) && atoi(e); g_x_noshc = (e = getenv("DM_VK_X_NOSHC")) && atoi(e); g_x_cutany = (e = getenv("DM_VK_X_CUTANY")) && atoi(e); g_x_nogs = (e = getenv("DM_VK_X_NOGS")) && atoi(e); g_spv_alt = (e = getenv("DM_VK_SPV_ALT")) && atoi(e); g_rd_touch = !((e = getenv("DM_VK_RD_TOUCH")) && !atoi(e));
    g_lrz_touch = (e = getenv("DM_VK_LRZ_TOUCH")) ? atoi(e) : vk_quirk(VQ_LRZ_TOUCH); if (g_lrz_touch == 1) g_lrz_touch = LRZ_ALL;   /* 0 none, 1 all, else LRZ_* bits */ g_fdz = !((e = getenv("DM_VK_FDZ")) && !atoi(e)); g_xfb_on = !((e = getenv("DM_VK_XFB")) && !atoi(e));
    { const char *s = getenv("DM_VK_X_SRC"); g_src_on = 0; g_src_anypool = 0; g_src_minw = 1000;   // DM_VK_X_SRC (see the switch's doc above)
      if (s && *s) { char *n = (char *)s; if (*s == '*') { g_src_anypool = 1; n = (char *)s + 1; } else g_src_pool = strtoull(s, &n, 16);
        if (*n == ':') { g_src_off = (int64_t)strtoull(n + 1, &n, 16); g_src_on = 1; int w = *n == ':' ? atoi(n + 1) : 0; if (w > 0) g_src_minw = (uint32_t)w; }
        else if (!g_src_anypool) { g_src_anypool = 1; g_src_off = (int64_t)g_src_pool; g_src_pool = 0; g_src_on = 1; } }   // a bare offset: that offset in any pool
      static int said; if (g_src_on && !said) { said = 1; VKLOG("DM_VK_X_SRC=%s: the memory %s%#llx is followed as memory (srcpass:, srcsample:, srcuse:, srccensus: at every present)",
          s, g_src_anypool ? "<any pool>+$" : "pool ", (unsigned long long)g_src_off); } }
    { const char *fx = getenv("DM_VK_X_FIN"); g_fin_fmt = -1; g_fin_minw = 1000; g_fin_mode = 0;   // DM_VK_X_FIN (see the switch's doc above)
      if (fx && *fx) { char *n; int f = (int)strtol(fx, &n, 10); if (f > 0) { g_fin_fmt = f; if (*n == ':') { int w = (int)strtol(n + 1, &n, 10); if (w > 0) g_fin_minw = w; if (*n == ':') g_fin_mode = (int)strtol(n + 1, NULL, 10); } } } }
    { static int sy_said; int v = (e = getenv("DM_VK_X_SYNC")) ? atoi(e) : 0;
      if (v != g_sy_on && !sy_said++) VKLOG("DM_VK_X_SYNC=%d: the visibility class - 1 pass-end barriers %d, 2 the present blit's barrier %d, 3 write->sample barriers %d, 4 pass-begin attachment barriers %d, 5 a queue wait before the present %d, 6 the double readback %d",
          v, !!(v & 1), !!(v & 2), !!(v & 4), !!(v & 8), !!(v & 16), !!(v & 32));
      g_sy_on = v; }
    g_psplit = (e = getenv("DM_VK_PASS_SPLIT")) ? atoi(e) : 0; g_setsplit = (e = getenv("DM_VK_SETSPLIT")) && atoi(e); g_x_inflkeep = (e = getenv("DM_VK_UBD_KEEP")) && atoi(e); g_ubd_heap = !((e = getenv("DM_VK_UBD_HEAP")) && !atoi(e)); g_pool_slots = !((e = getenv("DM_VK_POOL_SLOTS")) && !atoi(e)); g_psplit_depth = (e = getenv("DM_VK_PASS_SPLIT_DEPTH")) && atoi(e);
    g_x_rdkeep = (e = getenv("DM_VK_X_RDKEEP")) && atoi(e); g_vbound = !((e = getenv("DM_VK_VBOUND")) && !atoi(e)); g_x_logfs = (e = getenv("DM_VK_LOG_FS")) ? strtoull(e, NULL, 16) : 0; g_x_nflat = 0; g_x_big_w = g_x_big_mode = 0; if ((e = getenv("DM_VK_X_FLAT_VS"))) for (char *q = (char *)e; *q; ) { char *nx; if (!strncmp(q, "big", 3)) { int w = (int)strtol(q + 3, &nx, 10); if (nx == q + 3) w = 1000; int bm = 7; if (*nx == ':') bm = (int)strtol(nx + 1, &nx, 10); g_x_big_w = w > 0 ? w : 1000; g_x_big_mode = bm; q = *nx ? nx + 1 : nx; continue; } if (g_x_nflat >= 8) break; uint64_t v = strtoull(q, &nx, 16); if (nx == q) break; int m = 7; if (*nx == ':') m = (int)strtol(nx + 1, &nx, 10); g_x_flat_mode[g_x_nflat] = m; g_x_flat[g_x_nflat++] = v; q = *nx ? nx + 1 : nx; } g_samp_snap = !((e = getenv("DM_NVN_SAMP_SNAP")) && !atoi(e)); g_lin_back = !((e = getenv("DM_VK_LIN_BACK")) && !atoi(e)); g_async_pipe = !((e = getenv("DM_VK_ASYNC_PIPE")) && !atoi(e)); g_prof_on = (e = getenv("DM_VK_PROF_SLOW")) && atoi(e); { extern volatile int g_vk_samp_log, g_vk_samp_log_boot; static int first = 1;   // the first read sees the start-up value, which mtl_reg_samp (game threads, no setenv there) may have taken already: not armed twice
      if ((e = getenv("DM_VK_SAMP_LOG")) && atoi(e) > 0) { if (!(first && atoi(e) == g_vk_samp_log_boot)) g_vk_samp_log = atoi(e); setenv("DM_VK_SAMP_LOG", "0", 1); } first = 0; } g_x_nosetmemo = (e = getenv("DM_VK_X_NOSETMEMO")) && atoi(e); g_x_setverify = (e = getenv("DM_VK_X_SETVERIFY")) && atoi(e); g_gs_split = (e = getenv("DM_VK_GS_SPLIT")) && atoi(e);
    g_x_nskipvs = 0; for (const char *q = getenv("DM_VK_X_SKIPVS"); q && *q && g_x_nskipvs < 8;) { char *n; uint64_t v = strtoull(q, &n, 16); if (n == q) break; if (v) g_x_skipvs[g_x_nskipvs++] = v; q = *n ? n + 1 : n;  }
    g_x_nskipfs = 0; for (const char *q = getenv("DM_VK_X_SKIPFS"); q && *q && g_x_nskipfs < 16;) { char *n; uint64_t v = strtoull(q, &n, 16); if (n == q) break; if (v) g_x_skipfs[g_x_nskipfs++] = v; q = *n ? n + 1 : n; }
    g_x_cutfs = (e = getenv("DM_VK_X_CUTFS")) ? strtoull(e, NULL, 16) : 0; }
