// ---------------- draws ----------------
// What the draws of the command buffer being recorded set last: a draw that would set the same again records nothing. Vulkan keeps dynamic state and
// bindings for the whole command buffer, across render passes and across pipelines that declare the same dynamic state (every one of ours, build_pipeline);
// a new command buffer (g_cmd_gen, gfx_vk_core.c) starts empty. Xenoblade Chronicles 3 docked: ~1,900 draws a frame, each with 10 dynamic-state calls and
// its binds, most the same as the draw before; the driver's time grows with what is recorded (vkEndCommandBuffer too). DM_VK_X_NOBC=1: everything every draw
extern uint64_t g_cmd_gen;
static struct { uint64_t gen; VkViewport vp; VkRect2D sc; float bc[4]; int sm[2], sw[2], sr[2], line, stencil; p_poly_offset po; VkPipelineLayout lay; uint32_t nsets, ndofs;
                VkDescriptorSet sets[5]; uint32_t dofs[3 * 96]; VkBuffer vb[17]; VkDeviceSize vo[17]; VkBuffer ib; VkDeviceSize io; VkIndexType it; } g_bc;
// The draw's own arguments, recorded just before prepare_draw (draw() and draw_idx() in gfx_vk_exec_xfb.inc, which calls it), so the bigatt:
// line prints what the draw would submit: a zero vertex or instance count, or an indirect count the GPU wrote as 0, draws nothing while every
// pipeline key, write mask and attachment in the pass still read correct. Set for every draw (four stores); read only by a substituted one.
static int32_t g_dc_count; static uint32_t g_dc_inst, g_dc_kind; static uint64_t g_dc_ind;   // kind: 0 arrays, 1 quads, 2 indexed
// ROUND 29: DM_VK_X_VZERO (default ON, =0 = the old behaviour) - a vertex attribute the shader reads, whose host format could not be named while the guest
// really bound its stream, is not replaced by a constant-zero stream any more (that makes every vertex identical: a degenerate triangle, no fragment, no error).
static int vz_on(void) { static int v = -1; if (v < 0) { const char *e = getenv("DM_VK_X_VZERO"); v = !(e && !atoi(e)); } return v; }
static int32_t g_dc_first, g_dc_bvert, g_dc_itype = -1; static uint64_t g_dc_ibuf;   // DM_VK_X_GEOM's geom: line: the rest of the draw's arguments (first vertex, base vertex, index type and buffer)
static void xg_note(const pkey *k, uint32_t in_mask, int ref);   // DM_VK_X_GEOM: defined below prepare_draw (a draw's geometry, for the draws that are in question)

static int bc_fresh(void) { if (g_bc.gen != g_cmd_gen || g_x_nobc || g_bc_stale) { g_bc_stale = 0; memset(&g_bc, 0, sizeof g_bc); g_bc.gen = g_cmd_gen; g_bc.it = (VkIndexType)-1; return 1; } return 0; }
#define BC_SAME(field, val) (!fresh && !memcmp(&g_bc.field, &(val), sizeof g_bc.field))
static void bc_index(VkCommandBuffer cb, VkBuffer b, VkDeviceSize o, VkIndexType t) {
    int fresh = bc_fresh(); if (!fresh && g_bc.ib == b && g_bc.io == o && g_bc.it == t) return;
    vkCmdBindIndexBuffer(cb, b, o, t); g_bc.ib = b; g_bc.io = o; g_bc.it = t;
}
static void set_dynamic(VkCommandBuffer cb) {
    int fresh = bc_fresh();
    float x = S.vp[0][0], y = S.vp[0][1], w = S.vp[0][2], h = S.vp[0][3];
    if (w == 0 && h == 0) { w = (float)S.pass_w; h = (float)S.pass_h; }
    VkViewport vp = {x, y, w, h, S.dnear, S.dfar};
    if (g_lower_left && !g_flipy) { vp.y = (float)S.pass_h - y; vp.height = -h; }   // lower-left viewports count y from the bottom
    else if (!g_lower_left && g_flipy) { vp.y = y + h; vp.height = -h; }        // clip space y up over the same top-left rectangle
    if (!g_depth_zero && !V.has_depth_clip_ctl) { /* GL depth convention without clip control: left as is (rare) */ }
    // Viewport swizzle (Absolum's FNA3D sets NEGATIVE_Y every frame; Advance Wars 1+2's Unity sets it too): NEGATIVE_Y negates clip y, the same as the viewport flipped about
    // its centre; facing is decided after the viewport transform in Vulkan as on NVN, so the winding stays. Other swizzles are drawn unswizzled (nvn_mtl.m does the same)
    { uint32_t sw; memcpy(&sw, S.vp_sw[0], 4);
      if (sw == 0x100) { vp.y += vp.height; vp.height = -vp.height; }
      else if (sw) VKRED_ONCE(81, "viewport swizzle %d,%d,%d,%d not implemented (drawn unswizzled)", S.vp_sw[0][0], S.vp_sw[0][1] ^ 2, S.vp_sw[0][2] ^ 4, S.vp_sw[0][3] ^ 6); }
    if (vp.minDepth < 0) vp.minDepth = 0; if (vp.maxDepth > 1) vp.maxDepth = 1;
    VkRect2D sc = scissor_rect();
    if (g_xs_vp) {   // DM_VK_X_SRC_BATCH bit 8: the whole attachment, whatever the game's own viewport and scissor say
        // Covering the whole attachment must not turn the picture over: a viewport with a NEGATIVE height is how the guest says its Y origin is the
        // bottom (Unity's NVN backend draws every one of its composites like that - Sky Force Reloaded's window pass asked 0.0,1080.0 1920.0x-1080.0),
        // and forcing the plain {0,0,w,+h} rectangle drew that composite upside down while the very same rectangle matched the menu's own viewport and
        // left it right. The forced rectangle keeps the guest's sign, so it still covers the whole attachment and still changes nothing for a guest
        // whose viewport was already positive.
        VkViewport fv = {0, 0, (float)S.pass_w, (float)S.pass_h, 0, 1};
        if (vp.height < 0) { fv.y = (float)S.pass_h; fv.height = -(float)S.pass_h; }
        VkRect2D fs = {{0, 0}, {S.pass_w, S.pass_h}};
        int ch = memcmp(&vp, &fv, sizeof vp) || memcmp(&sc, &fs, sizeof sc); static int said;
        if (ch && said++ < 4) VKLOG("batch: scissor/viewport changed to the full attachment %ux%u at present %llu pass %d draw %d (was scissor %d,%d %ux%u, viewport %.1f,%.1f %.1fx%.1f; forced viewport %.1f,%.1f %.1fx%.1f, the guest's y sign kept)",
            S.pass_w, S.pass_h, (unsigned long long)g_tex_frame, g_xs_vp_pass, g_xs_vp_draw, sc.offset.x, sc.offset.y, sc.extent.width, sc.extent.height, vp.x, vp.y, vp.width, vp.height, fv.x, fv.y, fv.width, fv.height);
        xs_touch(3, ch); vp = fv; sc = fs;
    }
    if (g_xg_quad) {   // DM_VK_X_GEOM: the substituted quad paints one quarter of the attachment in each direction (480x270 of a 1920x1080), the whole attachment as its
        // scissor - a sixteenth of the fragments of a full-screen quad, and still far more than the srcrb: line needs to call the memory painted. The viewport is
        // ours, not the game's, for the same reason every other state is: nothing of the draw that paints nothing may stay in the way of this one.
        VkViewport fv = {0, 0, (float)(S.pass_w / 4 ? S.pass_w / 4 : 1), (float)(S.pass_h / 4 ? S.pass_h / 4 : 1), 0, 1};
        VkRect2D fs = {{0, 0}, {S.pass_w, S.pass_h}}; vp = fv; sc = fs; }
    if (!BC_SAME(vp, vp)) { vkCmdSetViewport(cb, 0, 1, &vp); g_bc.vp = vp; }
    if (!BC_SAME(sc, sc)) { vkCmdSetScissor(cb, 0, 1, &sc); g_bc.sc = sc; }
    { int32_t vx0 = (int32_t)fmaxf(vp.x, 0), vy0 = (int32_t)fmaxf(fminf(vp.y, vp.y + vp.height), 0), vx1 = (int32_t)(vp.x + vp.width), vy1 = (int32_t)fmaxf(vp.y, vp.y + vp.height);   // what this draw can touch
      int32_t x0 = sc.offset.x > vx0 ? sc.offset.x : vx0, y0 = sc.offset.y > vy0 ? sc.offset.y : vy0, x1 = sc.offset.x + (int32_t)sc.extent.width < vx1 ? sc.offset.x + (int32_t)sc.extent.width : vx1, y1 = sc.offset.y + (int32_t)sc.extent.height < vy1 ? sc.offset.y + (int32_t)sc.extent.height : vy1;
      if (x0 < g_pass_bb[0]) g_pass_bb[0] = x0; if (y0 < g_pass_bb[1]) g_pass_bb[1] = y0; if (x1 > g_pass_bb[2]) g_pass_bb[2] = x1; if (y1 > g_pass_bb[3]) g_pass_bb[3] = y1; }
    if (!BC_SAME(bc, S.blendc)) { vkCmdSetBlendConstants(cb, S.blendc); memcpy(g_bc.bc, S.blendc, sizeof g_bc.bc); }
    if (S.rast_discard) g_bc.stencil = 0; // Ignored stencil state is static in discarded pipelines; re-emit on the next raster draw.
    else {
        if (!g_bc.stencil || !BC_SAME(sm, S.smask)) { vkCmdSetStencilCompareMask(cb, VK_STENCIL_FACE_FRONT_BIT, (uint32_t)S.smask[0]); vkCmdSetStencilCompareMask(cb, VK_STENCIL_FACE_BACK_BIT, (uint32_t)S.smask[1]); memcpy(g_bc.sm, S.smask, sizeof g_bc.sm); }
        if (!g_bc.stencil || !BC_SAME(sw, S.swmask)) { vkCmdSetStencilWriteMask(cb, VK_STENCIL_FACE_FRONT_BIT, (uint32_t)S.swmask[0]); vkCmdSetStencilWriteMask(cb, VK_STENCIL_FACE_BACK_BIT, (uint32_t)S.swmask[1]); memcpy(g_bc.sw, S.swmask, sizeof g_bc.sw); }
        if (!g_bc.stencil || !BC_SAME(sr, S.sref)) { vkCmdSetStencilReference(cb, VK_STENCIL_FACE_FRONT_BIT, (uint32_t)S.sref[0]); vkCmdSetStencilReference(cb, VK_STENCIL_FACE_BACK_BIT, (uint32_t)S.sref[1]); memcpy(g_bc.sr, S.sref, sizeof g_bc.sr); }
        g_bc.stencil = 1;
    }
    if (!BC_SAME(po, S.pofs)) { vkCmdSetDepthBias(cb, S.pofs.units, S.pofs.clamp, S.pofs.factor); g_bc.po = S.pofs; }
    if (fresh || !g_bc.line) { vkCmdSetLineWidth(cb, 1.0f); g_bc.line = 1; }
}
static int g_no_cull = -1, g_front_ovr = -2;   // DM_VK_FRONT=0|1 forces the Vulkan front face for every draw (0 = clockwise, 1 = counter-clockwise: k.front, build_pipeline); =2 inverts the rule below for every draw (Criterion's games: Burnout
// Paradise culled its ground and showed cars' back faces, NFS Hot Pursuit drew its cars black; the rule suits NEO). -2: not read
// When the driver refuses a submission (vkEndCommandBuffer), the next ones find the draw it refuses: only draws below a limit are recorded, the limit
// bisected between a submission that passed and one that failed; the draw found is logged with its whole state (vk_bisect_result, gfx_vk_core.c)
int g_bis_on, g_bis_lo, g_bis_hi, g_bis_trace = -1, g_bis_var; static int g_draw_i;   // g_bis_var: the change tried on the found draw (1 depth bias values 0, 2 no depth bias, 3 dummy textures, 4 vertex offset 0, 5 zero vertex buffer, 6 a new pass)
// ---- round 22: what the two memories ARE, side by side (DM_VK_X_MEMPAIR, ON unless =0) ----
// Round 19 left one contradiction open: a magenta triangle bound over the scene memory wrote 2,073,600/2,073,600 texels into the WINDOW texture but 0/2,073,600 into
// the scene image, and every image in this engine has memory of its own (winmem:, memid:). This prints, for one pass into each memory, the image's own allocation
// next to the pool record that holds the same guest bytes, and the verdict they earn: an image bound INTO the pool's allocation (its stores are the guest's bytes)
// or a separate allocation (its stores are not, and only a copy-back would put them there). The scene pass and the window pass are printed as the pair, once each.
#define MP_NAN(x) ((x) != (x))
static int mp_on(void) { static int v = -1; if (v < 0) { const char *e = getenv("DM_VK_X_MEMPAIR"); v = !(e && !atoi(e)); } return v; }
static void mem_pair(const char *what, vkimg_t *im) {
    if (!im || !mp_on()) return;
    uint64_t ga = (uint64_t)(uintptr_t)im->pool + im->off;
    vkpool_t *p = im->pool ? vk_pool_of(ga, 1) : NULL;
    uint32_t ai = 0; VkDeviceSize asz = 0; int aslab = 0;
    int known = vk_image_alloc_info(im->mem, &ai, &asz, &aslab);
    VKLOG("mempair: %s: image %p (VkImage %p, %ux%u fmt %d, guest pool %#llx+%#llx, gpu_w %d) | THE IMAGE'S MEMORY: %p = %s #%u of %llu B, bound at +%#llx | "
          "THE POOL'S MEMORY for the same guest bytes: %s, flags %#x, zero-copy %d, a pool inside it %d, its buffer's slot at +%#llx | VERDICT: %s",
          what, (const void *)im, (const void *)im->img, (unsigned)im->w, (unsigned)im->h, (int)im->fmt,
          (unsigned long long)(uint64_t)(uintptr_t)im->pool, (unsigned long long)im->off, im->gpu_w,
          (const void *)im->mem, known ? (aslab ? "a slot of a shared block" : "an allocation of its own") : "an allocation this registry does not know",
          ai, (unsigned long long)asz, (unsigned long long)im->mem_off,
          p ? "a pool record was found" : "NO POOL RECORD for those bytes", p ? p->flags : 0, p ? p->zero_copy : -1,
          p ? __atomic_load_n(&p->has_inner, __ATOMIC_ACQUIRE) : -1, (unsigned long long)(p ? p->boff : 0),
          p && im->mem == p->mem ? "SAME MEMORY - the image is bound into the pool's own allocation, so its stores ARE the guest's bytes"
                                 : "DIFFERENT MEMORY - the image's stores land in its own allocation and the pool's bytes never receive them (only a copy-back would)");
    if (p) VKLOG("mempair:   the pool behind the same bytes: vkpool %p VkBuffer %p VkDeviceMemory %p over guest [%#llx,%#llx) of [%#llx,%#llx); the address sits at "
                 "+%#llx of that buffer, left %llu B, serial %llu",
                 (const void *)p, (const void *)p->buf, (const void *)p->mem, (unsigned long long)p->lo, (unsigned long long)p->hi,
                 (unsigned long long)p->base, (unsigned long long)p->end, (unsigned long long)(p->boff + (ga - p->lo)),
                 (unsigned long long)p->left, (unsigned long long)p->serial);
}
// ---- round 22: the constant buffers the game's own draw hands its vertex stage (DM_VK_X_CONSTPAIR, ON unless =0) ----
// Round 21 proved the vertex STREAMS carry the guest's bytes; nothing had yet measured the constants the vertex shader reads, and a matrix that is zero or NaN
// there puts every vertex outside the attachment: no fragments, no colour write, no error, at a state that reads correct and with vertices that read correct.
// Round 25 widens it to the whole first 64 bytes (a full 4x4 matrix, so a good m00..m22 with a dead translation column cannot pass for a good matrix), prints
// the buffer's offset AND the bytes the binding really covers, adds whether the VkBuffer the engine binds IS the pool record's own buffer (the same allocation
// behind the guest's bytes) or another one, and marks an all-zero matrix - the exact signature of "the bytes are fine, the vertices are degenerate".
static int cp_on(void) { static int v = -1; if (v < 0) { const char *e = getenv("DM_VK_X_CONSTPAIR"); v = !(e && !atoi(e)); } return v; }
static void const_pair(int vsel) {
    if (!cp_on()) return;
    if (!vk_x_fr_ok(5, 2)) return;                        // hard cap: 2 lines a present, whatever the draws are (round 21 printed per draw)
    for (int r = 0; r < 16; r++) {
        const p_bind_buf *u = &S.ubo[0][r];
        if (!u->addr || !u->size) continue;
        if (!vk_x_wit_ok(5, 24)) return;                  // 24 lines a run
        vkpool_t *p = vk_pool_of(u->addr, 1);
        VkBuffer b = VK_NULL_HANDLE; VkDeviceSize o = 0; int at = vk_buf_at(u->addr, 1, &b, &o);
        // 16 floats, read back the way the GPU would read them (memory, then the deferred uniform updates in order) and never past the binding's own size
        uint8_t raw[64]; memset(raw, 0, sizeof raw);
        unsigned long nread = (unsigned long)(u->size < sizeof raw ? u->size : sizeof raw);
        vk_ubd_read(u->addr, (uint64_t)nread, raw);
        float f[16]; memcpy(f, raw, sizeof f);
        int bad = 0, nz = 0;
        for (int i = 0; i < 16; i++) { bad |= MP_NAN(f[i]); nz |= f[i] != 0.0f; }
        // Round 22 repair (still in force): the line used to hand its eight floats and the NaN marker to one 21-conversion format with `o` (the bind offset) passed
        // and never consumed, so the final `%s` took a number as a string pointer - the 20:33 run died in strlen at 0x20000, its own offset, 8.2 s in. Round 25
        // closes the class rather than the instance: the whole message is formatted into a local buffer with bounded arguments and VKLOG sees one literal `%s`.
        char num[384];
        snprintf(num, sizeof num, "%.6g %.6g %.6g %.6g | %.6g %.6g %.6g %.6g | %.6g %.6g %.6g %.6g | %.6g %.6g %.6g %.6g",
                 f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], f[8], f[9], f[10], f[11], f[12], f[13], f[14], f[15]);
        const char *mem = vsel == 1 ? "HDR-scene" : "scene-mem";
        const char *pos = p ? "found" : "NONE, a zero buffer is bound and the shader reads zeros";
        const char *bs = at ? "a buffer" : "NO buffer";
        const char *same = (!p || !at) ? "has no pool record to be compared with"
                         : b == p->buf ? "IS the pool record's own VkBuffer, so the shader's constants ARE the guest's bytes"
                         : "is ANOTHER VkBuffer than the pool record's, so the shader's constants do NOT come from the pool the guest wrote";
        char msg[1024];
        snprintf(msg, sizeof msg, "constpair: present %llu pass %d (%s) vertex constant buffer %d: guest %#llx +%llu, %lu of its %llu B read back from GUEST MEMORY; "
                 "the pool is %s (flags %#x, zero-copy %d, a pool inside it %d); the engine binds %s VkBuffer %p at +%#llx, which %s; the bytes as 16 floats: %s%s%s",
                 (unsigned long long)g_tex_frame, g_sub_pass - 1, mem, r, (unsigned long long)u->addr, (unsigned long long)u->size, nread, (unsigned long long)u->size,
                 pos, p ? (unsigned)p->flags : 0u, p ? p->zero_copy : -1, p ? __atomic_load_n(&p->has_inner, __ATOMIC_ACQUIRE) : -1,
                 bs, (const void *)b, (unsigned long long)o, same, num,
                 bad ? "  <- NaN IN THE VERTEX SHADER'S CONSTANTS" : "",
                 nz ? "" : "  <- ALL SIXTEEN FLOATS ARE ZERO: degenerate vertices, no fragment and no error, which is this case's symptom");
        VKLOG("%s", msg);
        return;                                            // one line a call: the two memories are the two lines a present
    }
}
// ---- round 22: `pair:` - the colour attachment's VkImage and VkDeviceMemory next to the pool page buffer's VkDeviceMemory, once a frame for the 2 deciding passes ----
// The next read has to tell "the draw never reaches that image" from "the image is a different allocation": this line prints both D3D-style answers side by side -
// the image the pass was begun with (its VkImage, its VkDeviceMemory, the allocation behind it, and whether it was created with COLOR_ATTACHMENT usage at all) and
// the VkDeviceMemory of the pool record that holds the same guest bytes (the buffer the guest's own draws bound), then the verdict.
static int pair_on(void) { static int v = -1; if (v < 0) { const char *e = getenv("DM_VK_X_PAIR"); v = !(e && !atoi(e)); } return v; }
static void pair_line(int vsel) {
    if (!pair_on()) return;
    vkimg_t *im = P_att[0].im; if (!im) return;
    if (!vk_x_fr_ok(8, 2) || !vk_x_wit_ok(8, 60)) return;
    uint64_t ga = (uint64_t)(uintptr_t)im->pool + im->off;
    vkpool_t *p = im->pool ? vk_pool_of(ga, 1) : NULL;
    uint32_t ai = 0; VkDeviceSize asz = 0; int aslab = 0; int known = vk_image_alloc_info(im->mem, &ai, &asz, &aslab);
    int att = (im->usage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) != 0;
    VKLOG("pair: present %llu pass %d (%s) colour 0: VkImage %p VkDeviceMemory %p (%s #%u of %llu B, bound at +%#llx) usage %#x COLOR_ATTACHMENT %s format feature bit %s | "
          "the pool page buffer for the same guest bytes (%#llx+%#llx): %s VkDeviceMemory %p | VERDICT: %s",
          (unsigned long long)g_tex_frame, g_sub_pass - 1, vsel == 1 ? "HDR-scene" : "scene-mem",
          (const void *)im->img, (const void *)im->mem, known ? (aslab ? "a shared block" : "an allocation of its own") : "an allocation this registry does not know",
          ai, (unsigned long long)asz, (unsigned long long)im->mem_off, (unsigned)im->usage, att ? "yes" : "NO",
          att ? "present" : "MISSING", (unsigned long long)(uint64_t)(uintptr_t)im->pool, (unsigned long long)im->off,
          p ? "" : "NO POOL RECORD", (const void *)(p ? p->mem : VK_NULL_HANDLE),
          (!p || !att) ? "the draw cannot reach this image with these handles - the fetch of the fragment side is the next measurement"
                       : (p->mem == im->mem ? "SAME MEMORY: the image the pass writes is bound into the pool's own allocation"
                                            : "DIFFERENT MEMORY: the pass writes an allocation of its own; the pool's bytes only receive a copy-back (mempair: named it)"));
}
static int draw_allowed(void) { int i = g_draw_i++; if (i == g_bis_trace) return g_bis_var == 7 ? 0 : 2;
    return !g_bis_on || i < (g_bis_lo + g_bis_hi) / 2; }
void vk_bisect_reset_count(void) { g_draw_i = 0; }
static int dbg_draw(void) { return g_dbg_draw_live; }   // debugging: 1 no draw calls, 2 no vertex buffers, 4 no descriptor sets
// a transfer read of 4 bytes of each buffer the addresses are in (outside a render pass, between barriers): see prepare_draw's runs of rasterizer discard
static void rd_read(const uint64_t *a, int n) {
    VkCommandBuffer cb = vk_cmd(); VkBuffer seen[16]; int ns = 0;
    for (int i = 0; i < n; i++) { VkBuffer b, db; VkDeviceSize o, dof; if (!vk_buf_at(a[i], 4, &b, &o)) continue;
        int dup = 0; for (int j = 0; j < ns; j++) dup |= seen[j] == b; if (dup) continue; seen[ns++] = b;
        vk_scratch(4, 4, &db, &dof); VkBufferCopy r = {o, dof, 4}; vk_img_barrier_all(cb); vkCmdCopyBuffer(cb, b, db, 1, &r); vk_img_barrier_all(cb); }
}
// everything a draw needs bound; 0 when the draw cannot be done (logged once per reason)
// A shader that writes memory: a store through a pointer into a storage buffer, a uniform block (only BufferBlock storage can be written) or an image, an image write, an
// atomic other than a load, a memory copy into such a pointer (SPIR-V scanned once). Without its SPIR-V: assumed to write
static int spv_wmem(const uint32_t *w, uint32_t n) {
    if (!w || n < 5 || w[0] != 0x07230203) return 1;
    uint32_t bound = w[3]; uint8_t *mp = calloc(bound ? bound : 1, 1); if (!mp) return 1;   // 1: a pointer type into memory, 2: a pointer into memory
    int wr = 0;
    for (uint32_t i = 5; i < n && !wr;) {
        uint32_t op = w[i] & 0xffff, wc = w[i] >> 16; if (!wc || i + wc > n) break;
        const uint32_t *o = w + i;
        if (op == 32 && wc >= 4 && o[1] < bound && (o[2] == 2 || o[2] == 11 || o[2] == 12 || o[2] == 5349)) mp[o[1]] = 1;   // OpTypePointer: Uniform, Image, StorageBuffer, PhysicalStorageBuffer
        else if ((op == 59 || op == 65 || op == 66 || op == 67 || op == 60) && wc >= 3 && o[1] < bound && o[2] < bound && mp[o[1]] == 1) mp[o[2]] = 2;   // OpVariable, access chains, OpImageTexelPointer
        else if (op == 62 && wc >= 3 && o[1] < bound && mp[o[1]] == 2) wr = 1;   // OpStore
        else if (op == 63 && wc >= 3 && o[1] < bound && mp[o[1]] == 2) wr = 1;   // OpCopyMemory
        else if (op == 99) wr = 1;   // OpImageWrite
        else if ((op >= 228 && op <= 242) || op == 5614 || op == 5615 || op == 6035) wr = 1;   // atomics but OpAtomicLoad (227)
        i += wc;
    }
    free(mp); return wr;
}
static int shader_wmem(vkshader_t *s) { if (!s) return 0; if (!s->wmem) s->wmem = spv_wmem(s->spv, s->nspv) ? 1 : 2; return s->wmem == 1; }
static int order_feedback(int nst) {   // a stage of the draw samples one of the open pass's attachments (its images by their storage)
    for (int st = 0; st < nst; st++) {
        if (!S.sh[st]) continue;
        if (g_stn[st] > 32) return 1;
        for (int j = 0; j < g_stn[st]; j++) for (int a = 0; a < 9; a++) { const vkimg_t *im = P_att[a].im;
            if (im && im->pool == g_stimg[st][j].pool && g_stimg[st][j].off < im->off + im->size && im->off < g_stimg[st][j].off + g_stimg[st][j].size) return 1; }
    }
    return 0;
}
// DM_VK_TEXBIND=<shader key>[,<key>...]: once per matching pipeline, every texture the draw has bound, with the memory it lives in. vk_tex_by_id answers
// whether a texture is registered and fills the descriptor; the image itself is not made here (making one would upload it): the pool and offset in the
// descriptor are what DM_VK_TEXDUMP=<pool>+<off> takes to write the texture's content out.
static void texbind(const pkey *k) {
    // DM_VK_TEXBIND=<shader key>[,<key>...]  or  DM_VK_TEXBIND=all (every draw that samples something, one group per pixel shader).
    // The handles in the slots are what the draw bound; vk_tex_by_id answers whether a texture is registered and fills its descriptor, without making the
    // image (making one would upload it). The descriptor's pool and offset are what DM_VK_TEXDUMP=<pool>+<off> takes to write the texture's content out.
    static int on = -1, all, nk, nd; static uint64_t keys[8], done[48];
    if (on < 0) {
        on = 0; const char *e = getenv("DM_VK_TEXBIND");
        if (e && (!strcmp(e, "all") || !strcmp(e, "ALL"))) all = on = 1;
        else if (e) { for (char *q = (char *)e; *q && nk < 8; ) { char *nx; uint64_t v = strtoull(q, &nx, 16); if (nx == q) break; keys[nk++] = v; q = *nx == ',' ? nx + 1 : nx; } on = nk > 0; }
        if (on) VKLOG("texbind: %s, first draw's shaders %016llx %016llx", all ? "every draw with textures" : "the named shaders", (unsigned long long)k->key[0], (unsigned long long)k->key[1]);
    }
    if (!on) return;
    if (!all) {
        int hit = 0; for (int i = 0; i < nk; i++) if (keys[i] == k->key[0] || keys[i] == k->key[1]) hit = 1; if (!hit) return;
    } else {   // a draw that samples nothing, or only single-level render targets, is post-process or UI, not a material: skip it, so the groups are the game's textures
        int mipped = 0;
        for (int st = 0; st < 3 && !mipped; st++) for (int slot = 0; slot < 256 && !mipped; slot++) {
            uint64_t h = vk_tex_slot_handle(S.tex[st], S.img[st], (unsigned)slot); if (!h) continue;
            int tid = (int)(h & 0xfffff); const view_t *v = NULL; const tex_t *t = NULL;
            if (tid && vk_tex_by_id(tid, &v, &t) && t && t->d.levels > 1) mipped = 1;
        }
        if (!mipped) return;
    }
    uint64_t sig = k->key[1] ? k->key[1] : k->key[0];   // one group per pixel shader (per vertex shader for a depth-only draw)
    for (int i = 0; i < nd; i++) if (done[i] == sig) return;
    if (nd >= 48) return; done[nd++] = sig;
    // DM_VK_TEXBIND_DUMP=<group>: write that group's first mipmapped texture's storage, block-linear as the GPU has it. The pool pointer changes every launch, so
    // DM_VK_TEXDUMP=<pool>+<off> cannot be aimed at a texture seen in an earlier run; this and the descriptor in the log let it be deswizzled offline
    const char *de = getenv("DM_VK_TEXBIND_DUMP"); int dump_group = de && *de ? atoi(de) : -1, dumped = 0;
    for (int st = 0; st < 3; st++) for (int slot = 0; slot < 256; slot++) {
        uint64_t h = vk_tex_slot_handle(S.tex[st], S.img[st], (unsigned)slot); if (!h) continue;
        int tid = (int)(h & 0xfffff); const view_t *v = NULL; const tex_t *t = NULL;
        if (!tid || !vk_tex_by_id(tid, &v, &t) || !t) { VKLOG("texbind %016llx/%016llx stage %d slot %d: handle %#llx, not registered", (unsigned long long)k->key[0], (unsigned long long)k->key[1], st, slot, (unsigned long long)h); continue; }
        VKLOG("texbind %016llx/%016llx stage %d slot %d id %d: %ux%u nvn format %#x target %d levels %u flags %#x stride %u serial %llu pool %p+%#llx size %#llx",
              (unsigned long long)k->key[0], (unsigned long long)k->key[1], st, slot, tid, t->d.width, t->d.height, t->d.format, t->d.target,
              t->d.levels, t->d.flags, t->d.stride, (unsigned long long)t->serial, t->pool, (unsigned long long)t->off, (unsigned long long)t->L.size);
        int dump_this = de && (!strcmp(de, "all") ? (slot < 6) : ((int)nd - 1 == dump_group && t->d.levels > 1));
        if (dump_this && t->mem && t->L.size && !(de && strcmp(de, "all") && dumped)) {
            const char *root = getenv("DM_ROOT"); char path[1024];
            snprintf(path, sizeof path, "%s/texbind_%016llx_%016llx_s%d.bin", root ? root : ".", (unsigned long long)k->key[0], (unsigned long long)k->key[1], slot);
            FILE *df = fopen(path, "wb");
            if (df) { fwrite(t->mem, 1, t->L.size, df); fclose(df);
                VKLOG("texbind dump: %s: %llu bytes, %ux%u nvn format %#x levels %u flags %#x (deswizzle block-linear with these)", path, (unsigned long long)t->L.size, t->d.width, t->d.height, t->d.format, t->d.levels, t->d.flags); }
            else VKLOG("texbind dump: cannot write %s", path);
            dumped = 1;   // (single-texture mode: one per group)
        }
    }
}
// DM_VK_X_MASKLOG (debugging): how many outputs a fragment shader's SPIR-V really declares (OpVariable, storage class
// Output), next to the locations spv_io_locs found (vkshader_t out_locs). The two differ when the scan's filter (a
// Location decoration on a vec4) does not match how the shader declares its outputs, which is the one case where
// out_locs == 0 does not mean "this shader writes no colour". Read only while the switch is on (see prepare_draw).
static uint32_t spv_nout(const vkshader_t *s) {
    uint32_t n = 0;
    if (!s) return 0;
    for (uint32_t i = 5; s->spv && i + 3 < s->nspv;) { uint32_t w = s->spv[i], sz = w >> 16; if (!sz) break;
        if ((w & 0xffff) == 59 && s->spv[i + 3] == 3) n++;   // OpVariable with storage class 3 (Output)
        i += sz; }
    return n;
}
// ---------------- Round 21, DM_VK_X_VFETCH: the bytes the GPU really fetches ----------------
// The case is down to one sentence: our own synthetic triangle paints magenta into the scene memory (synthrb 2073600/2073600) and the game's own draws
// leave zero texels there, every frame, at 60 fps with a thousand draws a frame. Every state candidate has been measured and ruled out (rounds 8-20: write
// mask, blend, depth/stencil, cull, front face, topology, scissor/viewport, store op, format, view, render area, memory type, barriers, driver). Never
// measured: what the GPU FETCHES - the vertex and index bytes behind the guest addresses the draw names. A draw whose vertex input is zeros draws nothing,
// whatever its state says, and no earlier line in this case read a byte of it (the binding, the stride and the stream count are what was checked).
//
// These helpers read one stream's bytes TWICE and print both columns:
//  guest: vk_ubd_read, the engine's own readback of guest memory (page-table aware: for a sparse VIRTUAL pool it copies through nvn_sparse_address_copy,
//         the page table, which is what the guest really wrote wherever it wrote it) - the bytes the game put there;
//  gpu:   what the pool's own VkBuffer holds at that address - a zero_copy pool IS guest memory (same bytes), a COPIED pool holds its shadow, which is what
//         mdi_group reads an indirect count back from, and a pool whose resolve failed gets vk_zero_buffer(), so the draw reads zeros.
// Two columns that differ, or a staging fix that changes them, say the GPU is fed bytes the guest never wrote - the fault is the fetch (DM_VK_X_VFETCH).
// Identical columns move the fault to the attribute-to-shader mapping (DM_VK_X_VIN) and the gdraw: line below says which of the two gates closed.
static const char *vf_pool_desc(uint64_t ga, uint64_t gs) {   // the pool behind a vertex/index address, as the GPU's buffer is made from it
    static char r[6][112]; static int n;
    char *o = r[n = (n + 1) % 6]; vkpool_t *p = vk_pool_of(ga, gs ? gs : 1);
    int sp = gs && nvn_sparse_address_pool(ga, gs) != NULL;
    if (!p) snprintf(o, 112, "no pool at all (vk_zero_buffer is bound)");
    else snprintf(o, 112, "%s%s%s [%#llx,%#llx) +%#llx", sp ? "sparse VIRTUAL run, " : "pool, ", p->zero_copy ? "zero-copy (the buffer is guest memory)" :
                  p->shadow ? "COPIED (a shadow copy)" : "copied, no shadow yet", p->lazy ? ", LAZY/unbacked" : "", (unsigned long long)p->lo, (unsigned long long)p->hi, (unsigned long long)(ga - p->lo));
    return o;
}
static int vf_gpu_bytes(uint64_t ga, uint32_t n, uint8_t *dst) {   // what the pool's own copy holds at a guest address (0: no buffer of ours holds it)
    vkpool_t *p = vk_pool_of(ga, n ? n : 1); if (!p) return 0;
    if (p->zero_copy) { memcpy(dst, (const void *)(uintptr_t)ga, n); return 1; }   // the GPU buffer IS this memory
    if (!p->shadow || ga < p->lo || ga + n > p->hi) return 0;
    memcpy(dst, p->shadow + (ga - p->lo), n); return 1;
}
// The fix half of VFETCH: a staging copy of the guest's bytes, read back through the page table and written into this submission's scratch memory - the idiom
// vbuf_bound() and the deferred uniform updates already use. It is bound instead of the pool's buffer for a stream whose pool cannot deliver what the guest
// wrote (a sparse VIRTUAL run, whose physical pages the pool's own buffer is a copy of, or a pool whose resolve failed and would be fed the zero buffer).
// Cached per submission (vk_sub_seq): a thousand draws read the same streams, and the scratch is valid until the submission completes.
static int vf_stage(uint64_t ga, uint64_t want, VkBuffer *ob, VkDeviceSize *oo, uint32_t *on) {
    if (!want) return 0;
    if (want > (16ull << 20)) want = 16ull << 20;
    static struct { uint64_t seq, a, n; VkBuffer b; VkDeviceSize o; uint32_t n32; } c[24]; static int nc;
    uint64_t seq = vk_sub_seq();
    for (int i = 0; i < nc; i++) if (c[i].seq == seq && c[i].a == ga && c[i].n >= want) { *ob = c[i].b; *oo = c[i].o; *on = c[i].n32; return 1; }
    VkBuffer b; VkDeviceSize o; uint8_t *p = vk_scratch(want, 16, &b, &o); if (!p) return 0;
    vk_ubd_read(ga, want, p);
    if (nc == 24) { memmove(c, c + 1, 23 * sizeof c[0]); nc = 23; }
    c[nc].seq = seq; c[nc].a = ga; c[nc].n = want; c[nc].b = b; c[nc].o = o; c[nc].n32 = (uint32_t)want; nc++;
    g_vf_stage_n++; g_vf_stage_b += want;
    *ob = b; *oo = o; *on = (uint32_t)want;
    return 1;
}
// The witness line: the first `nv` vertices of a stream, first `min(stride,16)` bytes each, as the guest has them and as the GPU's buffer has them.
static void vf_dump(int sel, int str, uint64_t base, uint32_t stride, uint32_t nv) {
    if (!nv) return;
    char g[8 * 33 + 4], q[8 * 33 + 4]; size_t kg = 0, kq = 0; g[0] = 0; q[0] = 0; int ndiff = 0, nnone = 0;
    uint32_t w = stride && stride < 16 ? stride : 16; if (!w) w = 16;
    for (uint32_t i = 0; i < nv; i++) {
        uint8_t a[16] = {0}, d[16] = {0}; uint64_t at = base + (uint64_t)i * stride;
        vk_ubd_read(at, w, a); int have = vf_gpu_bytes(at, w, d);
        for (uint32_t j = 0; j < w; j++) { kg += (size_t)snprintf(g + kg, sizeof g - kg, "%02x", a[j]); kq += (size_t)snprintf(q + kq, sizeof q - kq, "%02x", have ? d[j] : 0); }
        if (!have) nnone++; else if (memcmp(a, d, w)) ndiff++;
    }
    VKLOG("vfetch: present %llu pass %d draw %d %s stream %d: guest %#llx stride %u, %u vertices' first %u bytes | GUEST %s", (unsigned long long)g_tex_frame, g_sub_pass - 1,
          g_draw_i, sel == 1 ? "HDR-scene" : "scene-mem", str, (unsigned long long)base, stride, nv, w, g);
    VKLOG("vfetch: present %llu pass %d draw %d %s stream %d: GPU-BUFFER %s | %s", (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i, sel == 1 ? "HDR-scene" : "scene-mem",
          str, q, nnone == (int)nv ? "READS ZEROS (no pool buffer holds this address)" : ndiff ? "DIFFERS from guest memory" : "identical to guest memory");
}

static int prepare_draw(int prim, int indexed) {
    // DM_VK_CB_DRAWS (read every submission, default 128, 0 = never): the replay is cut every that many draws and what is recorded goes to the GPU at once
    // (vk_cmd_split), so the GPU works on the frame while the rest is replayed instead of after all of it: NEO's Scramble Crossing 36.7 → 15.7 ms a frame
    g_cb_draws++;   // the cut itself happens between passes (begin_pass); inside one only with DM_VK_PASS_SPLIT (below): a pass cut in two stores and reloads its attachments
    g_tracing = g_draw_i == g_bis_trace && g_bis_trace >= 0;
    // the change being tried applies to the found draw and every later one (the later draws are refused too: changing one draw alone proves nothing)
    int var = g_bis_trace >= 0 && g_draw_i >= g_bis_trace ? g_bis_var : 0; if (g_bis_var) g_tracing = 0;   // full logs only the first time
    g_var_now = 0;
    if (var == 6) vk_end_pass();   // a new pass for this draw
    // A program may have no fragment stage (a depth-only draw: NVN binds by stage mask, and Metroid Dread draws about nine a frame so in its intro; nvn_mtl.m makes them vertex-only pipelines):
    // drawn with no fragment shader and no colour written (Vulkan leaves colour outputs undefined without one), as before only rasterizer-discard draws were
    if (!S.sh[0]) { g_vkst.skip_prog++; VKRED_ONCE(50, "draw with a program whose shaders are not in the bundle: skipped"); return 0; }
    if (g_x_nogs && S.sh[2]) return 0;   // DM_VK_X_NOGS=1 (live, A/B): draws with a geometry shader are left out
    for (int i = 0; i < g_x_nskipvs; i++) if (S.sh[0]->key == g_x_skipvs[i]) return 0;   // DM_VK_X_SKIPVS=<key>[,<key>...] (live, up to 8): draws with these vertex shaders are left out
    for (int i = 0; i < g_x_nskipfs; i++) if (S.sh[1] && S.sh[1]->key == g_x_skipfs[i]) return 0;
    // A run of draws with rasterizer discard gets a pass of its own: the pass ends where such a run begins and where it ends (and begin_pass puts a barrier
    // before the next). They are vertex shaders that write memory the later draws read: Xenoblade Chronicles 3 transforms its meshes with point draws
    // (724ddce6 then 37d04447, cf66cef4), which share passes with its G-buffer draws. NVN's GPU runs draws in order; Adreno, a tiled GPU, runs the vertex
    // shaders of a pass's draws in its binning pass, and draws read vertices not yet written: thin black slivers over the cliffs and grass in 17-20 of
    // 361 frames, 0 with this (0 also with the draws of 37d04447 and cf66cef4 left out). A pass for each such draw instead, splitting the runs, lost
    // Noah's hair (724ddce6's draws come in pairs in one pass); the run kept together draws it. About +1 ms of replay, +0.1 ms of GPU a frame, 33.2 ms
    // frames held. DM_VK_X_RDKEEP=1 (live, A/B): they stay in the pass
    // Where a run ends, the memory its shaders wrote is read by a transfer (rd_read): with barriers alone, the draws of the next passes still met vertices the
    // run had not written yet. Xenoblade Chronicles 3 sways its grass with point draws (5f6491f9 for its depth pre-pass, c0882609 for its G-buffer) whose records
    // the grass cards draw from, the G-buffer's with depth EQUAL against the pre-pass: whole blades failed the test and stayed black, a different few each frame
    // (the grass flicker, stable on the Switch). Grass blades the G-buffer never wrote: 900-2,300 a frame, 0 with this (8 dumps); flicker on screen 4.2-7.7
    // spiking blocks a frame, 0.0-0.5. Everything the two passes read matched (records over 60 frames, instances, index data, shader code: the G-buffer's
    // vertex shader drawing the pre-pass too changed nothing), and a full GPU wait after each submission, explicit barrier bits or a barrier to vertex input
    // did not help; drawing from a copy of the records did, as did a command buffer cut or a transfer read of the written buffer at either end of the run.
    // About +0.45 ms of GPU a frame, 33.2 ms frames held. DM_VK_RD_TOUCH=0 (live, A/B): no read
    { static int prev; static uint64_t wa[16]; static int nwa; int rd = S.rast_discard; if (!g_x_rdkeep && rd != prev && S.pass_open) vk_end_pass();
      if (rd) { if (!prev) nwa = 0; for (int r = 0; r < 16 && nwa < 16; r++) { uint64_t x = S.ssbo[0][r].addr; int have = 0; for (int i = 0; i < nwa; i++) have |= wa[i] == x; if (x && !have) wa[nwa++] = x; } }
      else if (prev && g_rd_touch && !S.pass_open) rd_read(wa, nwa);
      prev = rd; }
    // DM_VK_PASS_SPLIT=n (live, 0 = off): a pass is ended after every n of its draws and begun again on the same attachments (every load op LOAD: clears folded into
    // the first part's load ops are not run again), with a cut before it (begin_pass, g_psplit_now), so its first parts reach the GPU while the replay records the rest:
    // DM_VK_CB_DRAWS cuts only between passes, and Unicorn Overlord's battle map draws ~2,030 of its ~3,546 draws in one 1280x720 pass (13.3 ms of GPU, all after its
    // replay: the 15.5 ms GPU tail). Not inside a run of rasterizer discard (it stays in one pass, see above), and only a pass without depth: a pass that goes on with a
    // depth buffer begun in an earlier command buffer meets Adreno's stale LRZ (begin_pass). DM_VK_PASS_SPLIT_DEPTH=1 (live, A/B) splits those too, with begin_pass's
    // write-back of a depth texel (lrz_touch) before the second part. The pipeline, dynamic state, sets and buffers are bound again (vk_end_pass, g_cmd_gen); deferred
    // uniform updates stay deferred (the draws read their shadows), as at any cut. Only while vk_cmd_split can still begin a part: otherwise the pass would be cut for nothing
    if (g_psplit > 0 && g_x_cbdraws > 0 && S.pass_open == 1 && g_pass_draws >= (uint64_t)g_psplit && !S.rast_discard && (!S.daspect || g_psplit_depth)) {
        int vk_cmd_parts_left(void); if (vk_cmd_parts_left() > 0) { { static int n; if (n++ < 3) VKLOG("pass split: pass %d (%ux%u) after %llu draws, depth %d", g_sub_pass - 1, S.pass_w, S.pass_h, (unsigned long long)g_pass_draws, S.dfmt); }
            vk_end_pass(); g_psplit_now = 1; } }
    else if (g_psplit > 0 && S.pass_open == 1 && g_pass_draws == (uint64_t)g_psplit && S.daspect && !g_psplit_depth) { static int n; if (n++ < 3) VKLOG("pass split: pass %d (%ux%u) has depth (format %d): not split", g_sub_pass - 1, S.pass_w, S.pass_h, S.dfmt); }
    { uint64_t fs = S.sh[1] ? S.sh[1]->key : 0; if (g_x_cutfs && S.pass_open == 1 && (fs == g_x_cutfs || g_prev_fs == g_x_cutfs)) vk_end_pass(); g_prev_fs = fs; }
    if (g_order_pending) { g_order_pending = 0; g_order_check = S.pass_open == 1; }   // an order-only barrier kept the pass open: decided below, once the draw's images are known
    if (!begin_pass() || !pass_commit()) { g_vkst.skip_rt++; return 0; }
    if (g_x_tracepass >= 0 && g_sub_pass - 1 == g_x_tracepass) g_tracing = 1;
    uint64_t t0 = tick();
    VkCommandBuffer cb = vk_cmd();
    if (g_no_cull < 0) g_no_cull = getenv("DM_VK_NOCULL") != NULL;
    pkey k; memset(&k, 0, sizeof k);
    for (int i = 0; i < 3; i++) k.key[i] = S.sh[i] ? S.sh[i]->key : 0;
    if (g_x_listpasses && (g_list_vs != k.key[0] || g_list_fs != k.key[1])) {
        VKLOG("    shaders at draw %llu: vs %016llx fs %016llx", (unsigned long long)g_pass_draws, (unsigned long long)k.key[0], (unsigned long long)k.key[1]); g_list_vs = k.key[0]; g_list_fs = k.key[1];
    }
    for (int i = 0; i < g_x_nflat; i++) if (k.key[0] == g_x_flat[i]) k.debug_mode = (uint32_t)g_x_flat_mode[i];
    // DM_VK_X_FLAT_VS=big[<width>][:mode] (unset: this never runs): the same substitution chosen by the draw's target instead of its shader key, because the
    // draws that lose this game's colour are the ones into the wide HDR scene images, whoever their program is. Only a bound colour target 0 counts (a
    // depth-only pass has none), and only the two HDR scene formats: the window/composite draws write a window format, and a magenta screen that came from
    // them would say nothing about the scene. It runs after the key list, so where both match the size selector's mode is the one that is built.
    int big_hit = 0;
    if (g_x_big_w > 0 && S.rt_has_col[0] && P_att[0].im && P_att[0].im->w >= (uint32_t)g_x_big_w &&
        (P_att[0].fmt == VK_FORMAT_B10G11R11_UFLOAT_PACK32 || P_att[0].fmt == VK_FORMAT_R16G16B16A16_SFLOAT)) { k.debug_mode = (uint32_t)g_x_big_mode; big_hit = 1; }
    // DM_VK_X_FIN=<format>[:<min width>[:<mode>]] (unset: this never runs): a draw into an image of the kind the present blits from (the game's window texture),
    // so the frame's own composite is named by its target and not by a shader key. It is logged with every image it samples (finatt:, gfx_vk_exec_state.inc) and
    // substituted on request, which says whether it runs and can paint at all.
    int fin_hit = 0;
    if (fin_img(S.rt_has_col[0] ? P_att[0].im : NULL)) { fin_hit = 1; if (g_fin_mode) k.debug_mode = (uint32_t)g_fin_mode; }
    // DM_VK_X_SRC_BATCH (unset: xsb stays 0 and nothing below changes): the batch of benign-state candidates, all on the draws whose colour target 0 is the
    // memory DM_VK_X_SRC names - round 7 measured that these are the draws that write the image the composite samples (passes 55, 56 and 60, 41 draws a frame),
    // round 8 that the memory is black. The bits and their counters are in gfx_vk_exec_state.inc (xs_batch, xs_touch); each bit names itself on the first draw
    // it really changes a value on, and the batch: line says once a second what each bit touched - and which of them never changed a value anywhere.
    int xsb = 0, xs_hit = 0;
    if (g_src_on && S.rt_has_col[0] && P_att[0].im && src_mem(P_att[0].im)) { xsb = xs_batch(); if (xsb) { xs_hit = 1; g_xs_frm++; } }
    // DM_VK_X_GEOM=<bits> (unset: xg 0, nothing below changes): the geometry class, on the same draws - round 9 exhausted every state candidate on them
    // (mask+blend changed 109 of 110, scissor/viewport 110 of 110, depth/stencil, rasterizer discard, store op and the declared outputs never changed a value),
    // so what is left is the draw itself. Bit 1 replaces the draw with our own vkCmdDraw over a full-screen quad and a magenta fragment shader, bit 2 the same
    // vertex/fragment substitution on the game's own command, bit 8 arms the witness on the draws DM_VK_X_FIN names (the proven-working reference).
    int xg = g_src_on ? xg_geom() : 0, xg_hit = 0, xg_ref = 0, xg_ctrl = 0;
    g_xg_quad = 0;
    if (xg && S.rt_has_col[0] && P_att[0].im) {
        if (src_mem(P_att[0].im)) { xg_hit = 1; g_xg_frm++; }
        else if ((xg & 8) && fin_img(P_att[0].im)) xg_ref = 1;   // the reference selector is DM_VK_X_FIN's: one definition of "the image the present blits from"
        // bit 16 is the PROBE'S OWN CONTROL: the identical substitution, on the reference draws - the draws round 6 painted the whole screen magenta
        // with (mode 5). "The watched draws paint nothing" only means something if the same quad paints somewhere; without this bit the round cannot
        // tell "the write never lands" from "our substituted quad never paints at all".
        if ((xg & 16) && fin_img(P_att[0].im)) { xg_ctrl = 1; if (!xg_hit) g_xg_ctrl_frm++; }
    }
    if ((xg_hit || xg_ctrl) && (xg & 3) && S.sh[1]) {   // both bits armed: bit 1 wins (the substituted command is the stronger witness)
        k.debug_mode |= 1u | 1024u;   // 1: flatdbg.frag (magenta) and every declared colour output; 1024: the quad vertex shader (build_pipeline)
        g_xg_quad = (xg & 1) ? 1 : 2; g_xg_quad_frm++; g_xg_nq++; if (xg_ctrl && !xg_hit) g_xg_nc++;
    }
    // ---------------- round 26: DM_VK_X_AB - the vertex stage against the fragment stage, both measured in ONE run ----------------
    // 25 rounds leave two answers to "the game's draws hold not one texel while our own pipeline paints a whole screen": A the vertex stage loses the
    // triangles, or B the fragment stage loses the fragments. This switch substitutes ONE stage at a time on the game's own draws into the memory
    // DM_VK_X_SRC names (the memory shadrb: reads back, the one the strip census names), and the substitution pipeline differs from the game's only in
    // that stage, so the readback answers the question instead of correlating two runs:
    //   DM_VK_X_AB=1  A on the even presents, B on the odd ones (both halves land inside shadrb:'s window of presents)
    //   DM_VK_X_AB=2  A only     DM_VK_X_AB=3  B only
    // A: maskclear.vert (a full-screen triangle out of gl_VertexIndex, no vertex buffer, no guest data at all) + THE GAME'S OWN fragment shader.
    // B: the game's own vertex stage + flatdbg.frag (magenta). Both also carry mode bit 4 (colour write mask 0xf, blending off) and bit 2 (no depth or
    // stencil test), so no write state of the draw can hide the answer; the mode is part of the pipeline key, so a substituted draw builds its own pipeline.
    int ab_hit = 0, ab_which = -1;
    { static int abm = -2; if (abm == -2) { const char *e = getenv("DM_VK_X_AB"); abm = e ? atoi(e) : 0;
        if (abm > 0) VKLOG("ab: DM_VK_X_AB=%d: %s, on the draws whose colour slot 0 is the memory DM_VK_X_SRC names; A = maskclear.vert + the game's fragment shader, B = the game's vertex stage + flatdbg.frag; both with write mask 0xf, no blending, no depth",
            abm, abm == 2 ? "A only" : abm == 3 ? "B only" : "A on the even presents and B on the odd ones"); }
      if (abm > 0 && !k.debug_mode && S.sh[0] && S.sh[1] && S.rt_has_col[0] && P_att[0].im && src_mem(P_att[0].im)) {
        static uint64_t abf = ~0ull; static int abn[2];
        if (abf != g_tex_frame) { abf = g_tex_frame; abn[0] = abn[1] = 0; }
        int w = abm == 2 ? 0 : abm == 3 ? 1 : (int)(g_tex_frame & 1);
        if (abn[w] < 4) {   // at most 4 substituted draws of each kind a present: the rest of the pass stays the game's own
            abn[w]++; ab_hit = 1; ab_which = w;
            k.debug_mode = w ? (1u | 4u | 2u) : (1024u | 4u | 2u);
            if (vk_x_wit_ok(15, 40)) { char b[400]; int n = snprintf(b, sizeof b,
                "ab: present %llu pass %d draw %d -> %s: %s. colour 0 image %p %ux%u fmt %u pool %#llx+%#llx, primitive %d, viewport %ux%u; write mask 0xf, no blending, no depth; %d draw(s) of this kind substituted in this present",
                (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i, w ? "B (the fragment stage substituted)" : "A (the vertex stage substituted)",
                w ? "the game's own vertex stage + flatdbg.frag (magenta)" : "maskclear.vert (gl_VertexIndex only, no vertex buffer) + the game's own fragment shader",
                (const void *)P_att[0].im, (unsigned)P_att[0].im->w, (unsigned)P_att[0].im->h, (unsigned)P_att[0].fmt,
                (unsigned long long)P_att[0].im->pool, (unsigned long long)P_att[0].im->off, (int)prim, (unsigned)S.pass_w, (unsigned)S.pass_h, abn[w]);
                if (n > 0) VKLOG("%s", b); }
        } } }
    g_ab_frm += ab_hit;
    g_ab_draw = ab_which;
    // round 27 (DM_VK_X_ATRB): hand the attachment this substituted draw is bound to to the pass end, which reads it back. P_att[0].im is the SHADOW when
    // the pass rendered into one (DM_VK_X_SHADOW), P_shim[0] the guest image the copy-back writes - so the line says whether the image the draw wrote and
    // the image the readback reads are the same one (lead c of this round).
    if (ab_hit) { g_at_tag = ab_which; g_at_att = P_att[0].im; g_at_guest = P_shim[0]; g_at_store = (int)P_ca[0].storeOp; }
    // DM_VK_X_WINPASS (round 28: DEFAULT OFF, DM_VK_X_WINPASS=1 arms it - see gfx_vk_exec_state.inc wp_on for why this game's picture needs it off): the two last steps of the chain the census measured - the 8-bit image the composite SAMPLES
    // (the memory DM_VK_X_SRC names, 53 draws a frame write it) and the image the present BLITS (the window pool, 1 draw a frame writes it) - are the two images
    // that read back all-zero in memory, while the same frame's 399 HDR scene draws into fmt 122 were never read back at all. Rounds 8-13 forced every state
    // candidate on the FIRST of the two and rounds 7-9 on the second, each one behind a batch bit that only named the value it changed. This switch does not
    // ask again: for a draw whose colour slot 0 is one of those two memories at full width it FORCES the write state a correct Vulkan colour render must have
    // (colour write mask 0xf on every slot, blending off, no depth or stencil test, no culling, no rasterizer discard, no alpha-to-coverage, the whole attachment
    // as scissor and viewport), and one winstate: line a frame says what the game asked for, what was forced, and what the created pipeline really carries. The
    // pipeline's colour format is NOT touched: it is the render pass's attachment format, which is the attachment view's format, and changing it would break the
    // rule that ties the two together (bigatt: already prints image fmt, view fmt and the framebuffer's declared format side by side).
    int wp_hit = 0;
    if (wp_on() && S.rt_has_col[0] && P_att[0].im && !k.debug_mode && !g_xg_quad) {
        vkimg_t *a0 = P_att[0].im;
        if ((src_mem(a0) || vk_x_win_mem(a0)) && a0->w >= (uint32_t)g_src_minw) wp_hit = 1;
    }
    g_xs_vp = xs_hit && (xsb & 8) ? 1 : 0; g_xs_vp_pass = g_sub_pass - 1; g_xs_vp_draw = g_draw_i;
    // Round 21 (DM_VK_X_VFETCH / DM_VK_X_VIN): which of the two memories this draw writes - 1 an HDR scene target, 2 the memory DM_VK_X_SRC names - and
    // whether it is one of the 3 draws a frame each of them gets measured on (then 1 every 600). A frame has a thousand draws: the lines are bounded.
    int vsel = (S.rt_has_col[0] && P_att[0].im) ? vf_sel(P_att[0].im) : 0, vlog = 0;
    if (vsel) { static uint64_t vlf = ~0ull; static uint64_t vnl[3]; if (vlf != g_tex_frame) { vlf = g_tex_frame; vnl[1] = vnl[2] = 0; }
        vnl[vsel]++; if (vnl[vsel] <= 3 || vnl[vsel] % 600 == 0) vlog = 1; }
    g_vsel_draw = vsel; g_vlog_draw = vlog;   // the index-buffer half of the same witness (gfx_vk_exec_xfb.inc draw_idx runs after this)
    k.topo = topo(prim); k.restart = S.prim_restart && (k.topo == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP || k.topo == VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP || k.topo == VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN) && indexed;
    if (g_front_ovr < -1) { const char *e = getenv("DM_VK_FRONT"); g_front_ovr = e ? (atoi(e) == 2 ? 2 : atoi(e) ? 1 : 0) : -1; }   // =2: the rule's answer inverted (a game that uses both windings)
    k.raster_discard = S.rast_discard; k.alt = (uint32_t)g_spv_alt; k.gs_split = (uint32_t)g_gs_split_mode; k.cull = g_no_cull ? 0 : S.poly.cull;
    if (xs_hit && (xsb & 4)) { static int said; int was = k.raster_discard;   // DM_VK_X_SRC_BATCH bit 4: a conditional kill cannot remove every fragment
        if (was && said++ < 4) VKLOG("batch: rasterizer discard changed %d -> 0 at present %llu pass %d draw %d", was, (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i);
        xs_touch(2, was); k.raster_discard = 0; }
    // counter-clockwise front faces in Vulkan's framebuffer: Vulkan's clip space has y down, Metal's up (nvn_mtl.m: CCW when (front == CCW) != lower left), and the
    // lower-left origin mode flips the viewport again, so CCW when (front == CCW) == lower left. Taken as given, upper-left games (NEO) culled their ground and walls
    k.front = g_front_ovr == 0 || g_front_ovr == 1 ? (uint32_t)g_front_ovr : (((S.poly.front == NVN_FRONT_FACE_CCW) == (g_lower_left != 0)) != (g_flipy != 0)) ^ (g_front_ovr == 2);
    static int plog = -1; if (plog < 0) plog = getenv("DM_VK_PIPE_LOG") ? atoi(getenv("DM_VK_PIPE_LOG")) > 0 : 0;   // the polygon-state lines come with DM_VK_PIPE_LOG: unset costs one branch per draw
    if (plog) { static int n; if (n < 16) { static int seen[16]; int b = (S.poly.cull & 3) << 2 | (S.poly.front & 1) << 1 | (g_lower_left != 0); if (!seen[b]) { seen[b] = 1; n++;
        VKLOG("polygon state: cull %d, front %d, lower-left origin %d, flipy %d → Vulkan cull %u front %u (DM_VK_FRONT=%d, DM_VK_NOCULL=%d)",
              (int)S.poly.cull, (int)S.poly.front, g_lower_left != 0, g_flipy != 0, k.cull, k.front, g_front_ovr, g_no_cull); } } }
    k.mode = S.poly.mode; k.depth_clamp = S.depth_clamp;
    // DM_VK_X_FLAT_VS mode bits that are not the fragment stage, in the same additive, env-gated style (each is part of the pipeline key, so the draw gets its
    // own pipeline and nothing at all changes while the switch is unset). They are the escape from the one mapping an audit can only argue about - the guest's
    // polygon state to VkPipelineRasterizationStateCreateInfo (gfx_vk_exec_pipelines.inc, rs): 128 cull mode off, 256 the front face flipped, 512 triangle list
    // whatever the guest topology decoded to. A valid pipeline can rasterize nothing in exactly those three ways, and no debug line can tell them apart.
    if (k.debug_mode & 128) k.cull = 0;
    if (k.debug_mode & 256) k.front ^= 1u;
    if (k.debug_mode & 512) { k.topo = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; k.restart = 0; }
    k.bias_en = (S.poly.offset_en & (S.poly.mode == 0 ? 1 : S.poly.mode == 1 ? 2 : 4)) != 0;
    if (var == 2) k.bias_en = 0;
    if (var == 8) k.raster_discard = 1;   // no fragment shader in the pipeline
    int has_depth = (S.daspect & VK_IMAGE_ASPECT_DEPTH_BIT) != 0, has_stencil = (S.daspect & VK_IMAGE_ASPECT_STENCIL_BIT) != 0;
    k.dt = has_depth && S.ds.dt; k.dw = S.ds.dw; k.df = S.ds.df; k.st = has_stencil && S.ds.st;
    if (xs_hit && (xsb & 2)) { static int said; int was = (k.dt ? 1 : 0) | (k.dw ? 2 : 0) | (k.st ? 4 : 0);   // DM_VK_X_SRC_BATCH bit 2
        if (was && said++ < 4) VKLOG("batch: depth test/write and stencil test changed %d -> 0 at present %llu pass %d draw %d", was, (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i);
        xs_touch(1, was); k.dt = k.dw = k.st = 0; }
    static int npl; if (g_x_logfs && S.sh[1] && S.sh[1]->key == g_x_logfs && npl++ < 60) VKLOG("logfs: present %llu pass %d (%ux%u, %llu draws before): depth attachment %d test %d (state %d) func %u write %u; depth range %.9g %.9g; viewport %.1f %.1f %.1f %.1f",
        (unsigned long long)g_tex_frame, g_sub_pass - 1, S.pass_w, S.pass_h, (unsigned long long)g_pass_draws, has_depth, k.dt, S.ds.dt, k.df, k.dw, S.dnear, S.dfar, S.vp[0][0], S.vp[0][1], S.vp[0][2], S.vp[0][3]);
    // A depth buffer that a fragment shader wrote through gl_FragDepth: Adreno's early culling (LRZ) then rejects whole triangles of later draws that test it, in some frames
    // and not others, with the same draws, state and depth contents. Hades II downsamples its scene depth into a 640x360 D24S8 with such a shader (Blit2DDepth), then
    // draws its lights into it with the depth test on and no depth write: the lights went out in turn every 24-48 frames (whole halves of light quads missing in pass dumps),
    // and Xenoblade Chronicles 3's cloud dome (its depth downsampled the same way) lost whole triangles. The light shader rewritten to write gl_FragDepth = gl_FragCoord.z
    // (the same depth, tested after the shader) brought the pulses to 0 in 5 recordings, against 8-21; neither writing the depth image back by transfer (one texel or the
    // whole image) nor waiting for the GPU after each submission changed them. So draws that test such a buffer (written in the last two presents) use that variant.
    // Not with a depth bias (gl_FragCoord.z need not carry it). DM_VK_FDZ=0 (live): never
    { vkimg_t *dim = has_depth ? P_att[8].im : NULL; vkshader_t *fsh = k.raster_discard ? NULL : S.sh[1];
      if (dim && fsh && fsh->depth_repl && k.dt && k.dw) dim->fdz_frame = g_tex_frame + 1;
      k.fdz = g_fdz && dim && fsh && !fsh->depth_repl && k.dt && !k.bias_en && dim->fdz_frame && g_tex_frame + 1 - dim->fdz_frame <= 2; }
    k.sf[0] = S.ds.sf_f; k.sf[1] = S.ds.sf_b; k.sfail[0] = S.ds.fail_f; k.szfail[0] = S.ds.zfail_f; k.szpass[0] = S.ds.zpass_f; k.sfail[1] = S.ds.fail_b; k.szfail[1] = S.ds.zfail_b; k.szpass[1] = S.ds.zpass_b;
    // ROUND 29: the switch and the counters of DM_VK_X_VZERO (see the attribute loop below for what it does)
    static unsigned long long g_vz_all; static int g_vz_lines, g_vz_nobuf;
    // vertex input: every location the vertex shader reads
    vkshader_t *vsh = S.sh[0]; uint32_t in_mask = vsh ? vsh->local[0] : 0, int_mask = vsh ? vsh->local[1] | vsh->local[2] : 0, sint_mask = vsh ? vsh->local[1] : 0;
    uint32_t used_streams = 0; int need_zero = 0;
    { static int vl_read, done; static uint64_t vl_key;   // DM_VK_VATTR_LOG=<vertex shader key>: once, the vertex inputs the draw really has. Read once (start-up): one branch per draw when unset
      if (!vl_read) { const char *vl = getenv("DM_VK_VATTR_LOG"); vl_key = vl && *vl ? strtoull(vl, NULL, 16) : 0; vl_read = 1; }
      if (vl_key && !done && S.sh[0] && S.sh[0]->key == vl_key) { done = 1;
          VKLOG("vattr: VS %016llx reads locations %#x", (unsigned long long)S.sh[0]->key, in_mask);
          for (int loc = 0; loc < 16; loc++) { if (!(in_mask >> loc & 1)) continue; va_st a; memcpy(&a, &S.vattr[loc], 4);
              VKLOG("vattr: loc %d fmt %#x stream %d offset %u | stream stride %u divisor %u | buffer %p", loc, a.fmt, a.stream, a.offset,
                    S.vstream[a.stream].stride, S.vstream[a.stream].divisor, (void *)(uintptr_t)S.vbuf[a.stream].address); } } }
    for (int loc = 0; loc < 16; loc++) {
        if (!(in_mask >> loc & 1)) continue;
        va_st a; memcpy(&a, &S.vattr[loc], 4);
        VkFormat f = a.fmt ? vertex_format(a.fmt, int_mask >> loc & 1, sint_mask >> loc & 1) : VK_FORMAT_UNDEFINED;
        // ROUND 29 - DM_VK_X_VZERO (default ON, =0 = exactly the old behaviour). The zero fallback below replaced a vertex the shader really reads with a
        // CONSTANT stream (all four words zero, stride 0): every vertex of the draw then lies at the same point, the triangles are degenerate and the draw
        // rasterizes nothing at all - no colour, no depth, no error, every other printed field of the draw sane. That is the signature of this case, and the
        // guest's bytes for that stream were measured to be a real full-screen quad (round 21). When the guest bound the stream (there ARE bytes) and only the
        // guest's attribute FORMAT has no host name, the fix declares the guest's own 32-bit words as far as the stream's stride reaches, so the shader reads
        // the guest's numbers instead of a constant. The no-buffer case keeps the fallback (there is nothing to read) and says so. One vzero: line names each
        // changed declaration (12 a run + one count a present, tag 5's budget shared with constpair: whose question this is).
        if (f == VK_FORMAT_UNDEFINED || !S.vbuf[a.stream].address) {
            int avail = S.vbuf[a.stream].address != 0;   // the guest bound real bytes for this stream
            if (vz_on() && avail) {
                int room = (int)S.vstream[a.stream].stride - (int)a.offset; if (room < 4) room = 4;   // how much of one vertex the stream leaves past the attribute's offset
                VkFormat wf = room >= 16 ? VK_FORMAT_R32G32B32A32_SFLOAT : room >= 12 ? VK_FORMAT_R32G32B32_SFLOAT : room >= 8 ? VK_FORMAT_R32G32_SFLOAT : VK_FORMAT_R32_SFLOAT;
                k.attr[k.nattr++] = (typeof(k.attr[0])){(uint32_t)loc, a.stream, wf, a.offset};
                used_streams |= 1u << a.stream; g_vz_all++;
                if (g_vz_lines < 12 && vk_x_wit_ok(5, 24)) { g_vz_lines++;
                    char zb[420]; int nz = snprintf(zb, sizeof zb,
                        "vzero: present %llu pass %d draw %d: vertex location %d would have been fed a CONSTANT ZERO stream (the guest's attribute format %#x has no host name) although the guest bound %u B for stream %d at %#llx offset %u stride %u; declared VkFormat %d over the guest's own words instead - %llu declaration(s) changed so far, DM_VK_X_VZERO=%d",
                        (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i, loc, a.fmt, S.vbuf[a.stream].size, (int)a.stream,
                        (unsigned long long)S.vbuf[a.stream].address, a.offset, (int)wf, (unsigned long long)g_vz_all, vz_on());
                    if (nz > 0) VKLOG("%s", zb); }
                continue;
            }
            if (vz_on() && !avail && g_vz_nobuf < 6) { g_vz_nobuf++;
                char zb[420]; int nz = snprintf(zb, sizeof zb,
                    "vzero: present %llu pass %d draw %d: vertex location %d (guest format %#x, stream %d) is read by the vertex shader but the guest bound NO buffer for that stream - the constant-zero fallback stays (there are no bytes to read); if the game's geometry is missing, THIS is where it is lost",
                    (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i, loc, a.fmt, (int)a.stream);
                if (nz > 0) VKLOG("%s", zb); }
            k.attr[k.nattr++] = (typeof(k.attr[0])){(uint32_t)loc, 16, int_mask >> loc & 1 ? (sint_mask >> loc & 1 ? VK_FORMAT_R32G32B32A32_SINT : VK_FORMAT_R32G32B32A32_UINT) : VK_FORMAT_R32G32B32A32_SFLOAT, a.fmt ? 16u : 0u}; need_zero = 1; continue; }   // disabled format: (0,0,0,1); invalid/unbacked enabled input: zero fallback in the next 16 bytes
        k.attr[k.nattr++] = (typeof(k.attr[0])){(uint32_t)loc, a.stream, f, a.offset};
        used_streams |= 1u << a.stream;
    }
    for (int s = 0; s < 16; s++) if (used_streams >> s & 1) k.bind[k.nbind++] = (typeof(k.bind[0])){(uint32_t)s, S.vstream[s].stride, S.vstream[s].divisor ? 1u : 0u, S.vstream[s].divisor};
    if (need_zero) k.bind[k.nbind++] = (typeof(k.bind[0])){16, 0, 0, 0};
    // attachments and blending
    k.ncol = (uint32_t)S.ncol; k.dfmt = S.dfmt; k.samples = S.samples ? S.samples : 1; k.a2c = S.ms.a2c;
    k.logic_en = S.color.logic_op != 3 && S.color.logic_op != 0 && 0;   // logic ops: not on mobile render targets in version 1
    k.logic_op = S.color.logic_op;
    uint32_t outputs = S.sh[1] ? ((k.debug_mode & 1) ? 0xffu : S.sh[1]->out_locs) : 0;
    if (xs_hit && (xsb & 32)) { static int said; int was = (outputs & 1) == 0 && S.ncol > 0;   // DM_VK_X_SRC_BATCH bit 32: a colour 0 attachment, no declared colour output 0
        if (was && said++ < 4) VKLOG("batch: declared colour outputs changed %#x -> %#x (output 0 missing, %u colour attachments) at present %llu pass %d draw %d", outputs, 0xffu,
            (unsigned)S.ncol, (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i);
        xs_touch(5, was); if (was) outputs = 0xffu; }
    for (int i = 0; i < S.ncol; i++) {
        k.cfmt[i] = S.cfmt[i];
        k.wmask[i] = S.cfmt[i] && S.sh[1] ? (S.chmask.mask >> (4 * i)) & 0xf : 0;   // no fragment shader: no colour written
        // Upstream seedds/nxnative 742318ae color_operations: Maxwell leaves
        // absent outputs untouched, as nvn_mtl.m does for Metal colour attachments.
        if (!(outputs & (1u << i))) { k.wmask[i] = 0; continue; }
        const vkfmt_t *f = S.rt_has_col[i] ? vk_fmt(S.rt_col[i].d.format) : NULL;
        if (((S.color.blend_en >> i) & 1) && f && !f->is_int) {
            k.blend_en |= 1u << i;
            k.bl[i].src = S.blend[i].src_rgb; k.bl[i].dst = S.blend[i].dst_rgb; k.bl[i].srca = S.blend[i].src_a; k.bl[i].dsta = S.blend[i].dst_a; k.bl[i].eq = S.blend[i].eq_rgb; k.bl[i].eqa = S.blend[i].eq_a;
        }
    }
    // DM_VK_X_SRC_BATCH bit 1 (unset: xs_hit 0, this never runs): what the draw asked to write becomes what it can write - mask 0xf, blending off, on every
    // colour slot of the draw (the chmask decode and the colour-state state are the candidates this bit stands for)
    if (xs_hit && (xsb & 1)) {
        static int said; uint32_t was = k.wmask[0], wb = k.blend_en; int ch = (was != 0xf) || wb;
        if (ch && said++ < 4) VKLOG("batch: colour write mask/blend changed %#x/%#x -> f/0 (slot 0 of %u, chmask %#x, outputs %#x, fs %016llx) at present %llu pass %d draw %d",
            was, wb, (unsigned)k.ncol, (unsigned)S.chmask.mask, outputs, (unsigned long long)(S.sh[1] ? S.sh[1]->key : 0), (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i);
        xs_touch(0, ch);
        for (uint32_t i = 0; i < k.ncol && i < 8; i++) k.wmask[i] = 0xf;
        k.blend_en = 0;
    }
    // DM_VK_X_GEOM bits 1/2: the substituted draw carries none of the game's state, only its command (bit 1) or its command and its vertex indices (bit 2).
    // A full-screen triangle is a triangle list, filled, unculled, with no depth or stencil test to fail it and no alpha-to-coverage to thin it, and only pixels
    // inside the pass's viewport and scissor are rasterized - so all of it is replaced, and no vertex input is declared at all (the quad reads none).
    if (g_xg_quad) {
        k.topo = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; k.restart = 0; k.cull = VK_CULL_MODE_NONE; k.front = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        k.mode = VK_POLYGON_MODE_FILL; k.raster_discard = 0; k.dt = k.dw = k.st = 0; k.bias_en = 0; k.a2c = 0; k.fdz = 0; k.dual = 0; k.logic_en = 0;
        k.nattr = 0; k.nbind = 0;
        for (uint32_t i = 0; i < k.ncol && i < 8; i++) k.wmask[i] = 0xf;
        k.blend_en = 0;
    }
    // DM_VK_X_MASKLOG=1 (start-up, or a DM_CTL env line): for the first 40 pipeline keys, one line with the four values
    // the colour write mask is decided from just above - the fragment shader's declared output locations (spv_io_locs),
    // the outputs its SPIR-V really declares, the channel-mask state and the resulting per-attachment write mask. It
    // tells the three ways to lose every colour write apart: out_locs 0 with outputs declared (the scan missed them),
    // chmask 0 (the game's SetChannelMask decoded wrong), or a correct mask (the shader's own values are 0).
    // Off: one getenv per present until it is set; with it unset nothing else runs, no log line is written.
    { static int mlog, nlog; static uint64_t mchk; static uint64_t seen[40]; static uint32_t seen_ch[40];
      if (!mlog && !nlog && mchk != g_tex_frame + 1) { mchk = g_tex_frame + 1; const char *e = getenv("DM_VK_X_MASKLOG"); mlog = e && atoi(e) ? 1 : 0; }
      if (mlog && nlog < 40) { uint64_t fk = S.sh[1] ? S.sh[1]->key : 0; uint32_t cm = (uint32_t)S.chmask.mask; int dup = 0;
        for (int q = 0; q < nlog; q++) if (seen[q] == fk && seen_ch[q] == cm) { dup = 1; break; }
        if (!dup) { char wm[25]; uint32_t at = 0; wm[0] = 0;   // at most 8 targets of one hex digit each: 15 characters and the terminator
            for (uint32_t i = 0; i < k.ncol && i < 8; i++) at += (uint32_t)snprintf(wm + at, sizeof wm - at, "%s%x", i ? "," : "", k.wmask[i] & 0xf);
            seen[nlog] = fk; seen_ch[nlog] = cm; nlog++;
            VKLOG("masklog: present %llu pass %d draw %d: VS %016llx FS %016llx, out_locs %#x, fs outputs %u declared, chmask %#x, outputs %#x, ncol %u, wmask[%s]",
                  (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i, (unsigned long long)k.key[0], (unsigned long long)fk,
                  S.sh[1] ? S.sh[1]->out_locs : 0, spv_nout(S.sh[1]), (unsigned)cm, outputs, (unsigned)k.ncol, wm); } } }
    if (S.ncol > 1 && P_att[0].im == &g_s0_image) { k.wmask[0] = 0; k.blend_en &= ~1u; }   // slot 0's scratch (DM_VK_SLOT0_FILL): nothing written there
    // Dual-source blending: NVN blends colour target 0 with the shader's output 1 as its second source (factors SRC1_*, 0x10-0x13), the translator declares that output at
    // location 1, and Vulkan takes the second source only from location 0, index 1 (with location 1 the blend reads undefined values: Pokémon Legends: Arceus's post effects,
    // shader ha_post_effects variation 4, washed the whole picture out; the validation layer named it). Such a pipeline takes the fragment shader's dual-source variant
    #define SRC1F(x) ((x) >= 0x10 && (x) <= 0x13)
    k.dual = (k.blend_en & 1) && S.sh[1] && !k.raster_discard && (SRC1F(k.bl[0].src) || SRC1F(k.bl[0].dst) || SRC1F(k.bl[0].srca) || SRC1F(k.bl[0].dsta));
    #undef SRC1F
    k.clip_neg1 = !g_depth_zero;
    // layout and pipeline
    VkDescriptorSetLayout dsl[5] = {0}; int nsets = 0;
    for (int st = 0; st < 3; st++) if (S.sh[st] && !(st == 1 && k.raster_discard)) { dsl[S.sh[st]->set] = S.sh[st]->dsl; if (S.sh[st]->set + 1 > nsets) nsets = S.sh[st]->set + 1; }
    // the last draw's set layouts and what vk_pipeline_layout made of them (it fills absent stages with the empty layout): its lock and hash took ~10% of the
    // replay thread on Unicorn Overlord's battle map. Pipeline layouts are never destroyed
    static VkDescriptorSetLayout l_in[5], l_out[5]; static int l_n = -1; static VkPipelineLayout l_lay; VkPipelineLayout layout;
    if (nsets == l_n && !memcmp(dsl, l_in, sizeof l_in)) { memcpy(dsl, l_out, sizeof l_out); layout = l_lay; }
    else { memcpy(l_in, dsl, sizeof l_in); l_n = nsets; layout = l_lay = vk_pipeline_layout(dsl, nsets); memcpy(l_out, dsl, sizeof l_out); }
    // descriptor sets first: the views they are given decide which shader variants the pipeline takes (integer texels, vk_shader_module)
    g_var_now = var;
    // DM_VK_X_FIN: the first finatt: draws collect their sampled images themselves - a memoized set would keep the last collection's images, which is another draw's
    int fin_nomemo = 0;   // DM_VK_X_FIN: this draw forced the set collection (the memo is put back after the stage loop)
    if (fin_hit && g_fin_natt < 8) { g_fin_nsamp = 0; g_fin_coll = 1; if (!g_x_nosetmemo) { g_x_nosetmemo = 1; fin_nomemo = 1; } }
    VkDescriptorSet sets[5] = {0};
    uint32_t dofs[5][96], ndofs = 0, dall[3 * 96];
    uint64_t t1d = tick();
    for (int st = 0; st < 3; st++) if (S.sh[st] && !(st == 1 && k.raster_discard)) {
        uint64_t m0 = g_set_memo; int n0 = g_stn[st]; g_stn[st] = 0; g_coll_st = st;   // the images it is collected with (vk_watch); a memoized set keeps the last ones
        sets[S.sh[st]->set] = stage_set(st, S.sh[st], dofs[S.sh[st]->set], NULL); k.um[st] = g_num_um; k.im[st] = g_num_im;
        g_coll_st = -1; if (g_set_memo != m0) g_stn[st] = n0; }
    g_fin_coll = 0;
    if (fin_nomemo) g_x_nosetmemo = 0;
    vk_x_comp_draw();   // DM_VK_X_COMP (round 14): this draw's sampled images, against the memory DM_VK_X_SRC names - the composite pass marks itself here
    // DM_VK_X_SYNC bit 3 (gfx_vk_exec_passes.inc vk_sy_write_sample): this draw samples memory an earlier pass of this frame wrote as an attachment - a full
    // barrier before the draw, once per pass and image, and the counters say how many such edges a frame has
    if (g_sy_on & 4) vk_sy_write_sample(3);
    if (g_order_check) {   // the order-only barrier before this draw (see g_order_keep): kept, or the pass ends here with it
        g_order_check = 0; vkshader_t *fs = k.raster_discard ? NULL : S.sh[1];
        if (g_pass_wmem || shader_wmem(S.sh[0]) || shader_wmem(fs) || shader_wmem(S.sh[2]) || order_feedback(3)) {
            g_order_ended++; vk_end_pass(); vk_img_barrier_all(vk_cmd());
            if (!begin_pass() || !pass_commit()) { g_vkst.skip_rt++; return 0; }
            cb = vk_cmd();
        } else g_order_kept++;
    }
    g_pass_wmem |= shader_wmem(S.sh[0]) | shader_wmem(k.raster_discard ? NULL : S.sh[1]) | shader_wmem(S.sh[2]);
    uint64_t tdesc = tick() - t1d; g_vkst.ns_desc += tdesc; if (g_prof_on) g_prof_ns[5] += tdesc;
    if (g_tracing) {
        VKLOG("  pipeline: topology %u restart %u discard %u cull %u front %u mode %u clamp %u bias %u; depth test %u write %u func %u stencil %u; attributes %u bindings %u; colour %u (format %u) samples %u a2c %u; blend enable %#x logic %u/%u; fragment depth variant %u (depth written by a shader at present %llu, now %llu)",
              k.topo, k.restart, k.raster_discard, k.cull, k.front, k.mode, k.depth_clamp, k.bias_en, k.dt, k.dw, k.df, k.st, k.nattr, k.nbind, k.ncol, k.cfmt[0], k.samples, k.a2c, k.blend_en, k.logic_en, k.logic_op,
              k.fdz, has_depth && P_att[8].im ? (unsigned long long)P_att[8].im->fdz_frame : 0ull, (unsigned long long)g_tex_frame + 1);
        if (k.st) VKLOG("  stencil: func %u/%u fail %u/%u zfail %u/%u pass %u/%u; compare mask %#x/%#x write mask %#x/%#x reference %#x/%#x", k.sf[0], k.sf[1], k.sfail[0], k.sfail[1], k.szfail[0], k.szfail[1], k.szpass[0], k.szpass[1],
                        (unsigned)S.smask[0], (unsigned)S.smask[1], (unsigned)S.swmask[0], (unsigned)S.swmask[1], (unsigned)S.sref[0], (unsigned)S.sref[1]);
        for (uint32_t i = 0; i < k.ncol; i++) VKLOG("  blend %u: src %#x dst %#x eq %u, alpha src %#x dst %#x eq %u, write mask %#x", i, k.bl[i].src, k.bl[i].dst, k.bl[i].eq, k.bl[i].srca, k.bl[i].dsta, k.bl[i].eqa, k.wmask[i]);
        for (uint32_t i = 0; i < k.nattr; i++) VKLOG("  attribute location %u binding %u format %u offset %u", k.attr[i].loc, k.attr[i].binding, k.attr[i].fmt, k.attr[i].off);
        for (uint32_t i = 0; i < k.nbind; i++) VKLOG("  binding %u stride %u rate %u divisor %u", k.bind[i].binding, k.bind[i].stride, k.bind[i].rate, k.bind[i].divisor);
    }
    // DM_VK_X_VIN: the scan's out_locs is the gate every colour write passes (k.wmask[i] = 0 when the fragment shader's declared outputs lack slot i). A shader
    // that DECLARES colour outputs while the scan says colour 0 is missing is the one way a correct draw loses every colour write without changing a value:
    // the scan's answer is wrong, not the game's state. For the two memories this round measures - and only while the game itself asked to write something
    // (chmask) - the declared outputs win, the write mask the game asked for is restored, and the line says so. Nothing else is touched, and with the scan
    // right (out_locs bit 0 set) the block never runs; DM_VK_X_VIN=0 turns it off.
    if (vin_on() && vsel && S.sh[1] && k.ncol && !(outputs & 1u) && ((S.chmask.mask >> 0) & 0xf) && spv_nout(S.sh[1]) > 0) {
        static int said; uint32_t was = k.wmask[0], nout = spv_nout(S.sh[1]);
        outputs = 0xffu;
        for (uint32_t i = 0; i < k.ncol && i < 8; i++) if (!k.wmask[i]) { uint32_t m = S.cfmt[i] ? (S.chmask.mask >> (4 * i)) & 0xf : 0; if (m) k.wmask[i] = m; }
        g_vin_fix_n++;
        if (said++ < 4) VKLOG("vinfix: present %llu pass %d draw %d (%s): the fragment shader %016llx declares %u colour outputs, the scan's out_locs %#x says colour 0 is missing, "
              "chmask %#x - declared outputs win: write mask %#x -> %#x, outputs %#x -> ff (DM_VK_X_VIN=%d, %llu draws so far)",
              (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i, vsel == 1 ? "HDR-scene" : "scene-mem", (unsigned long long)S.sh[1]->key, nout,
              S.sh[1]->out_locs, (unsigned)S.chmask.mask, was, k.wmask[0], outputs & 0xffu, vin_on(), (unsigned long long)g_vin_fix_n);
    }
    // ---------------- round 27: DM_VK_X_WMASK (DEFAULT ON; DM_VK_X_WMASK=0 = today's behaviour exactly) ----------------
    // The gdraw: lines of this run's log show the frame's 3D draws (the ones into the 1920x1080 fmt 122 HDR scene target, 399 a frame, 6789 indices each)
    // carrying wmask[0] 0 with chmask 0 - and depthrb: shows the very same pass's depth buffer holding nothing but its clear value: those draws wrote no colour
    // and no depth at all while every other field of theirs is sane. A fragment shader that declares colour outputs, a pass that binds colour 0, and a decoded
    // channel mask of 0 for slot 0 is a self-contradiction: the shader's declared outputs win, exactly as round 21's DM_VK_X_VIN rule already takes them when the
    // scan's out_locs is wrong. Nothing else is touched (blend, logic op, channels stay as decoded), a draw that really wanted to write nothing keeps a mask of 0
    // for every slot it did not declare, and DM_VK_X_WMASK=0 turns the whole block off.
    if (wm_on() && S.sh[1] && k.ncol && S.rt_has_col[0] && P_att[0].im && !(k.wmask[0] & 0xf) && !(S.chmask.mask & 0xf) && spv_nout(S.sh[1]) > 0) {
        uint32_t nout = spv_nout(S.sh[1]); k.wmask[0] = 0xf; g_wm_frm++; g_wm_all++;
        if (g_wm_lines < 12) { g_wm_lines++; char b[400]; int n = snprintf(b, sizeof b,
            "wmask: present %llu pass %d draw %d (%ux%u fmt %d): the decoded colour mask for slot 0 is 0 (chmask %#x) while the fragment shader %016llx declares %u colour output(s) and the pass binds colour 0 - write mask 0 -> f; %llu draw(s) this frame, %llu since the run began, DM_VK_X_WMASK=%d",
            (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i, (unsigned)P_att[0].im->w, (unsigned)P_att[0].im->h, (int)P_att[0].im->fmt,
            (unsigned)S.chmask.mask, (unsigned long long)S.sh[1]->key, nout, (unsigned long long)g_wm_frm, (unsigned long long)g_wm_all, wm_on());
            if (n > 0) VKLOG("%s", b); }
    }
    // DM_VK_X_VFETCH / DM_VK_X_VIN, round 21: what the game's OWN draw into these memories asks for, in the same fields round 18's winstate: line prints for the
    // two composite memories (colour write mask per slot, blending, depth test/write/func, stencil, cull and front face, topology and restart, polygon mode, the
    // fragment shader's declared output locations, the shader keys, scissor and viewport, and the draw's own count/instances/indices) - so a draw that fetches
    // real vertices and still paints nothing can be read against one that paints (synth: and maskclear: are the two references).
    if (vlog && vk_x_fr_ok(0, 3) && vk_x_wit_ok(0, 240)) { vkimg_t *a0 = P_att[0].im; VkRect2D sc = scissor_rect(); char wm[40]; uint32_t at = 0; wm[0] = 0;
        for (uint32_t i = 0; i < k.ncol && i < 8; i++) { int w = snprintf(wm + at, sizeof wm - at, "%s%x", i ? "," : "", k.wmask[i] & 0xf); if (w < 0) break; at += (uint32_t)w; if (at >= sizeof wm - 1) { at = sizeof wm - 1; wm[at] = 0; break; } }
        VKLOG("gdraw: present %llu pass %d draw %d (%s %ux%u fmt %d pool %#llx+%#llx at %d,%d, %llu draws recorded in this pass before this one): wmask[%s] blend_en %#x (%x>%x eq %x) depth test %d write %d func %u "
              "stencil %d/%d raster_discard %d cull %u front %u topo %u restart %d mode %u | VS %016llx FS %016llx out_locs %#x fs declares %u outputs (outputs %#x) chmask %#x | "
              "scissor %d,%d %ux%u vp %.1f,%.1f %.1fx%.1f lower_left %d flipy %d | count %d first %d bvert %d inst %u indirect %#llx kind %u indexed %d; forced %d | attrs %u streams %u zero-fallback %d vz %llu",
              (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i, vsel == 1 ? "HDR-scene" : "scene-mem", (unsigned)a0->w, (unsigned)a0->h, (int)a0->fmt,
              (unsigned long long)a0->pool, (unsigned long long)a0->off, (int)P_ri.renderArea.offset.x, (int)P_ri.renderArea.offset.y, (unsigned long long)g_pass_draws,
              wm, k.blend_en, k.bl[0].src, k.bl[0].dst, k.bl[0].eq, k.dt, k.dw, k.df, k.st, (int)S.ds.st, k.raster_discard, k.cull, k.front, k.topo, k.restart, k.mode,
              (unsigned long long)k.key[0], (unsigned long long)k.key[1], S.sh[1] ? S.sh[1]->out_locs : 0, S.sh[1] ? spv_nout(S.sh[1]) : 0u, outputs, (unsigned)S.chmask.mask,
              (int)sc.offset.x, (int)sc.offset.y, (unsigned)sc.extent.width, (unsigned)sc.extent.height, S.vp[0][0], S.vp[0][1], S.vp[0][2], S.vp[0][3],
              g_lower_left != 0, g_flipy != 0, (int)g_dc_count, (int)g_dc_first, (int)g_dc_bvert, (unsigned)g_dc_inst, (unsigned long long)g_dc_ind, (unsigned)g_dc_kind,
              g_dc_kind == 2u, wp_hit, (unsigned)k.nattr, (unsigned)k.nbind, need_zero, g_vz_all); }
    // round 22: the memory pair for the two memories of this round's contradiction, and the vertex stage's constants
    if (vsel == 2) { static uint64_t s1; if (s1 != g_tex_frame && vk_x_wit_ok(2, 6)) { s1 = g_tex_frame; mem_pair("the SCENE memory, this pass's colour 0", P_att[0].im); } }
    if (vsel) { static uint64_t s2[2], s4[2]; int ci = vsel == 1; if (s2[ci] != g_tex_frame) { s2[ci] = g_tex_frame; const_pair(vsel); }
                if (s4[ci] != g_tex_frame) { s4[ci] = g_tex_frame; pair_line(vsel); } }
    // DM_VK_X_WINPASS: the forced write state, only when DM_VK_X_WINPASS=1 armed it (the values the game asked for are kept for the winstate: line below, which prints both)
    uint32_t wp_wm = k.wmask[0], wp_bl = k.blend_en; int wp_dt = k.dt, wp_dw = k.dw, wp_st = k.st, wp_cull = (int)k.cull, wp_rd = k.raster_discard, wp_a2c = k.a2c;
    if (wp_hit) {
        { static uint64_t s3; if (s3 != g_tex_frame && vk_x_wit_ok(3, 6)) { s3 = g_tex_frame; mem_pair("the WINDOW texture, this pass's colour 0 (the control)", P_att[0].im); } }
        for (uint32_t i = 0; i < k.ncol && i < 8; i++) k.wmask[i] = 0xf;
        k.blend_en = 0; k.dual = 0; k.logic_en = 0;
        k.dt = k.dw = k.st = 0; k.cull = VK_CULL_MODE_NONE; k.raster_discard = 0; k.a2c = 0;
        g_xs_vp = 1; g_xs_vp_pass = g_sub_pass - 1; g_xs_vp_draw = g_draw_i;   // the whole attachment as viewport and scissor (bit 8's own path)
        g_wp_frm++; g_wp_all++;
    }
    gm_pipe(&k);   // round 26, DM_VK_X_GFXMATCH (default ON): the pipeline's colour and depth formats are the ones the pass really bound (gfx_vk_exec_pipelines.inc)
    crumb_draw(k.key[0], k.key[1], k.key[2]);
    VkPipeline p = graphics_pipeline(&k, layout);
    // DM_VK_X_FLAT_VS on this draw (unset: this never runs): the pipeline the draw really bound and the image its colour target 0 is, and from then on
    // every use of that memory (attachment, sampled, copy), so a substituted colour that never shows can be told from a pass that wrote an image other
    // than the one the composite reads
    if (wp_hit) {   // DM_VK_X_WINPASS: one line a frame - what the game asked, what was forced, and what the created pipeline carries
        static uint64_t n, nlf; static uint64_t lastf;
        n++; int ann = lastf != g_tex_frame + 1; if (ann) { lastf = g_tex_frame + 1; if (nlf < 24 || n % 600 == 0) { nlf++;
            vkimg_t *a0 = P_att[0].im; VkRect2D sc = scissor_rect(); char pw[32] = "-";
            for (int q = 0; q < 8; q++) if (p && g_cwp[q].p == p) { snprintf(pw, sizeof pw, "mask %x blend %x", g_cwp[q].mask[0], g_cwp[q].blend); break; }
            VKLOG("winstate: present %llu pass %d (%ux%u at %d,%d, %llu draws): colour 0 image %p pool %#llx+%#llx %ux%u fmt %d (fixed_fmt %d fmt2 %d cls %d/%d), "
                  "view fmt %d, framebuffer declares fmt %d, render pass fmt %d, pipeline built for fmt %d; the game asked mask %#x blend %#x depth test %u write %u stencil %u cull %u rdisc %u a2c %u; "
                  "FORCED mask f blend 0 no depth no cull no rdisc, scissor+viewport the whole attachment (was scissor %d,%d %ux%u vp %.1f,%.1f %.1fx%.1f); created pipeline %p carries %s; "
                  "draw %d instances %u indirect %#llx kind %u (a vkCmdDraw is recorded: this draw reached the command buffer with a non-zero count); DM_VK_X_WINPASS=%d, %llu draws forced this frame, %llu so far",
                (unsigned long long)g_tex_frame, g_sub_pass - 1, S.pass_w, S.pass_h, (int)P_ri.renderArea.offset.x, (int)P_ri.renderArea.offset.y, (unsigned long long)g_pass_draws,
                (const void *)a0, (unsigned long long)a0->pool, (unsigned long long)a0->off, (unsigned)a0->w, (unsigned)a0->h, (int)a0->fmt, a0->fixed_fmt, (int)a0->fmt2,
                (int)a0->fmt_cls[0], (int)a0->fmt_cls[1], (int)P_att[0].fmt, (int)g_pp_ffmt[0], (int)S.cfmt[0], (int)k.cfmt[0],
                wp_wm, wp_bl, wp_dt, wp_dw, wp_st, wp_cull, wp_rd, wp_a2c,
                (int)sc.offset.x, (int)sc.offset.y, (unsigned)sc.extent.width, (unsigned)sc.extent.height, S.vp[0][0], S.vp[0][1], S.vp[0][2], S.vp[0][3],
                (const void *)p, pw, (int)g_dc_count, (unsigned)g_dc_inst, (unsigned long long)g_dc_ind, (unsigned)g_dc_kind, wp_on(), (unsigned long long)g_wp_frm,
                (unsigned long long)g_wp_all); } } }
    if (k.debug_mode) { static int n; vkimg_t *c0 = S.rt_has_col[0] ? P_att[0].im : NULL; if (n < 8) { n++;
        VKLOG("flatdraw: present %llu vs %016llx fs %016llx mode %u ncol %u -> pipeline %p; colour 0 %ux%u fmt %u pool %#llx+%#llx", (unsigned long long)g_tex_frame,
              (unsigned long long)k.key[0], (unsigned long long)k.key[1], k.debug_mode, k.ncol, (const void *)p, c0 ? c0->w : 0, c0 ? c0->h : 0, S.rt_has_col[0] ? P_att[0].fmt : 0,
              (unsigned long long)(c0 ? c0->pool : 0), (unsigned long long)(c0 ? c0->off : 0)); }
        if (c0) { g_watch_off = c0->off; if (g_watch_n < 40) g_watch_n = 40; } }
    // the size selector's own witness, so a run whose 8 flatdraw lines are gone still says whether it fired: the first one and then every 240th substituted draw
    // DM_VK_X_FIN: the draw that writes the image the present blits from, with everything it reads - if the scene's image (the fmt 122 1920x1080 one) is among them,
    // the composite reads it and the loss is downstream; if not, the composite reads another image or a sibling of it (the ovl list says which)
    if (fin_hit) {
        vkimg_t *f0 = P_att[0].im; uint64_t nf = ++g_fin_natt;
        if (nf <= 8 || nf % 600 == 0) { char smp[1024]; fin_samp_str(smp, sizeof smp);
            VKLOG("finatt: present %llu #%llu pass %d (%ux%u): colour 0 image %p view %p %ux%u fmt %d load %d store %d; %llu draws in the pass, outputs %#x nout %u; vs %016llx fs %016llx substituted %u; %d sampled images:%s",
                (unsigned long long)g_tex_frame, (unsigned long long)nf, g_sub_pass - 1, S.pass_w, S.pass_h, (const void *)f0, (const void *)P_ca[0].imageView,
                (unsigned)f0->w, (unsigned)f0->h, (int)f0->fmt, (int)P_ca[0].loadOp, (int)P_ca[0].storeOp, (unsigned long long)g_pass_draws,
                (unsigned)outputs, S.sh[1] ? spv_nout(S.sh[1]) : 0u, (unsigned long long)k.key[0], (unsigned long long)k.key[1], k.debug_mode, g_fin_nsamp, smp); } }
    if (big_hit) { static uint64_t nbig; vkimg_t *b0 = S.rt_has_col[0] ? P_att[0].im : NULL; uint64_t nb = ++nbig;
        if (xc_on()) g_xc_pass = g_sub_pass - 1;   // DM_VK_X_CLEAR_PASS: this pass's colour 0 is cleared at its end, after its draws (vk_end_pass)
        // the state of the attachment a substituted draw writes: does its store happen (store / load op), and is the view the pass renders through the image's
        // own format (a view in another format writes the image's memory in another layout), with the format list (DM_VK_UBWC bit 1) and the image itself named
        if (nb <= 8) {   // the draw can reach the target and be dropped anyway: scissor, viewport, rasterizer discard, a2c, the count it submits, and
            // the colour write mask the created pipeline really carries (the key's wmask above is what the mask *was decided* from)
            VkRect2D sc = scissor_rect(); uint32_t aw[2] = {0, 0}; if (g_dc_ind) vk_ubd_read(g_dc_ind, sizeof aw, (uint8_t *)aw);   // indirect: the arguments in GPU memory now
            char pw[24] = "-"; for (int q = 0; q < 8; q++) if (p && g_cwp[q].p == p) { snprintf(pw, sizeof pw, "%x/%u", g_cwp[q].mask[0], g_cwp[q].blend); break; }
        VKLOG("bigatt: present %llu #%llu pass %d: colour 0 store %d load %d, view fmt %d image fmt %d (%s, fixed_fmt %d fmt2 %d cls %d/%d), image %p %ux%u; ncol %u blend %#x wmask %#x depth test %u stencil %u; pass %ux%u pool %#llx+%#llx; mask from cfmt %d chmask %#x outputs %#x out_locs %#x nout %u alias %u fs %016llx; scissor %d,%d %ux%u vp %.1f,%.1f %.1fx%.1f rdisc %u a2c %u; draw %d inst %u ind %#llx arg %u,%u kind %u; pipe wmask/blend %s; view %p %ux%u layers %u rp %d; cull %u topo %u dt %u dw %u df %u sf %u",
            (unsigned long long)g_tex_frame, (unsigned long long)nb, g_sub_pass - 1, (int)P_ca[0].storeOp, (int)P_ca[0].loadOp, (int)P_att[0].fmt, b0 ? (int)b0->fmt : -1,
            (S.rt_has_cview[0] && S.rt_cview[0].set_format) ? "the game's own view format" : "the texture's own format", b0 ? b0->fixed_fmt : 0, b0 ? (int)b0->fmt2 : 0,
            b0 ? (int)b0->fmt_cls[0] : 0, b0 ? (int)b0->fmt_cls[1] : 0, (const void *)b0, b0 ? b0->w : 0, b0 ? b0->h : 0,
            k.ncol, k.blend_en, k.wmask[0], k.dt, k.st, S.pass_w, S.pass_h, (unsigned long long)(b0 ? b0->pool : 0), (unsigned long long)(b0 ? b0->off : 0),
            (int)S.cfmt[0], (unsigned)S.chmask.mask, (unsigned)outputs, S.sh[1] ? (unsigned)S.sh[1]->out_locs : 0u, S.sh[1] ? spv_nout(S.sh[1]) : 0u, (unsigned)P_alias[0],
            (unsigned long long)(S.sh[1] ? S.sh[1]->key : 0),
            (int)sc.offset.x, (int)sc.offset.y, (unsigned)sc.extent.width, (unsigned)sc.extent.height, S.vp[0][0], S.vp[0][1], S.vp[0][2], S.vp[0][3],
            (unsigned)k.raster_discard, (unsigned)k.a2c, (int)g_dc_count, (unsigned)g_dc_inst, (unsigned long long)g_dc_ind, aw[0], aw[1], (unsigned)g_dc_kind, pw,
            (const void *)P_ca[0].imageView, (unsigned)P_att[0].w, (unsigned)P_att[0].h, (unsigned)P_att[0].layers, rp_on(), (unsigned)k.cull, (unsigned)k.topo,
            (unsigned)k.dt, (unsigned)k.dw, (unsigned)k.df, (unsigned)k.sf[0]); }
        if (nb % 240 == 1) VKLOG("flatbig: %llu draws substituted by size so far (present %llu, pass %d %ux%u, colour 0 %ux%u fmt %u pool %#llx+%#llx)",
        (unsigned long long)nbig, (unsigned long long)g_tex_frame, g_sub_pass - 1, S.pass_w, S.pass_h, b0 ? b0->w : 0, b0 ? b0->h : 0, P_att[0].fmt,
        (unsigned long long)(b0 ? b0->pool : 0), (unsigned long long)(b0 ? b0->off : 0)); }
    uint64_t t1 = tick(); g_vkst.ns_pipe += t1 - t0 - tdesc;
    if (!p) { g_vkst.skip_pipe++; return 0; }
    texbind(&k);
    if (g_ubolog_key && g_ubolog_n > 0 && S.sh[0] && S.sh[0]->key == g_ubolog_key) {   // DM_VK_UBO_LOG: the pipeline the draw got, and its key's hash
        uint64_t kh = fnv(1469598103934665603ull, &k, sizeof k); VKLOG("ubo: present %llu pipeline %p key %016llx um %llx/%llx im %llx/%llx", (unsigned long long)g_tex_frame, (void *)p, (unsigned long long)kh,
              (unsigned long long)k.um[0], (unsigned long long)k.um[1], (unsigned long long)k.im[0], (unsigned long long)k.im[1]); }
    g_vkst.draws++; if (++g_pass_draws > g_vkst.max_pass_draws) g_vkst.max_pass_draws = g_pass_draws;
    if (p != S.bound_pipe) { uint64_t tb = g_prof_on ? tick() : 0; vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p); S.bound_pipe = p; if (g_prof_on) g_prof_ns[4] += tick() - tb; }
    set_dynamic(cb);
    if (var == 1) { vkCmdSetDepthBias(cb, 0, 0, 0); memset(&g_bc.po, 0xff, sizeof g_bc.po); }
    uint32_t at[6] = {0};   // where each set's dynamic offsets start in dall
    for (int i = 0; i < nsets; i++) { at[i] = ndofs; for (int st = 0; st < 3; st++)   // the dynamic offsets: by set, then binding
        if (S.sh[st] && !(st == 1 && k.raster_discard) && S.sh[st]->set == i) { memcpy(dall + ndofs, dofs[i], sizeof(uint32_t) * (size_t)S.sh[st]->ndyn); ndofs += (uint32_t)S.sh[st]->ndyn; } }
    at[nsets] = ndofs;
    for (int i = 0; i < nsets; i++) if (!sets[i]) sets[i] = vk_alloc_set(dsl[i]);   // an absent stage's set: from the empty layout vk_pipeline_layout filled in
    // DM_VK_SETSPLIT=1 (live): under the same layout, only the run of sets whose handle or dynamic offsets changed is bound again. Adreno's vkCmdBindDescriptorSets
    // took ~22% of the replay thread on Unicorn Overlord's battle map (one load in it), and a draw that moves only its vertex stage's offsets sent the fragment set too
    if (!(dbg_draw() & 4) && g_setsplit && !bc_fresh() && g_bc.lay == layout && g_bc.nsets == (uint32_t)nsets && g_bc.ndofs == ndofs) {
        int lo = -1, hi = -1;
        for (int i = 0; i < nsets; i++) if (g_bc.sets[i] != sets[i] || memcmp(g_bc.dofs + at[i], dall + at[i], sizeof *dall * (at[i + 1] - at[i]))) { if (lo < 0) lo = i; hi = i; }
        if (lo >= 0) { vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, (uint32_t)lo, (uint32_t)(hi - lo + 1), sets + lo, at[hi + 1] - at[lo], dall + at[lo]);
            memcpy(g_bc.sets + lo, sets + lo, sizeof *sets * (size_t)(hi - lo + 1)); memcpy(g_bc.dofs + at[lo], dall + at[lo], sizeof *dall * (at[hi + 1] - at[lo])); } }
    else if (!(dbg_draw() & 4)) { int fresh = bc_fresh();
        if (fresh || g_bc.lay != layout || g_bc.nsets != (uint32_t)nsets || g_bc.ndofs != ndofs || memcmp(g_bc.sets, sets, sizeof *sets * (size_t)nsets) || memcmp(g_bc.dofs, dall, sizeof *dall * ndofs)) {
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, (uint32_t)nsets, sets, ndofs, dall);
            g_bc.lay = layout; g_bc.nsets = (uint32_t)nsets; g_bc.ndofs = ndofs; memcpy(g_bc.sets, sets, sizeof *sets * (size_t)nsets); memcpy(g_bc.dofs, dall, sizeof *dall * ndofs); } }
    // vertex buffers
    for (uint32_t i = 0; i < k.nbind; i++) {
        uint32_t b = k.bind[i].binding; VkBuffer buf; VkDeviceSize off;
        uint64_t ga = b < 16 ? S.vbuf[b].address : 0, gsz = b < 16 ? S.vbuf[b].size : 0;
        uint64_t vlookup = b < 16 && gsz && nvn_sparse_address_pool(ga, 1) ? gsz : 1;
        int unres = 0, spar = b < 16 && ga && gsz && nvn_sparse_address_pool(ga, gsz) != NULL;
        if (b == 16) { buf = vk_default_attribute_buffer(); off = 0; }
        else if (!vk_buf_at(ga, vlookup, &buf, &off)) { unres = 1; buf = vk_zero_buffer(); off = 0; VKRED_ONCE(51, "vertex buffer outside the memory pools"); }
        else if (gsz) { vkpool_t *vp = vk_pool_of(ga, 1); if (vp && ga + gsz > vp->hi && vp->hi < vp->end) vk_cross(2, ga, gsz, vp); }
        if (g_var_now == 5) { buf = vk_zero_buffer(); off = 0; unres = 1; }
        // Round 21, DM_VK_X_VFETCH (default ON, =0 off): the GPU must read the bytes the guest wrote. For a sparse VIRTUAL pool the pool's own buffer is a copy of
        // pages the guest writes through other addresses (the page table is the only faithful reader - nvn_sparse_address_copy, the path textures already take),
        // and for a resolve that fails the engine binds vk_zero_buffer: the draw then fetches zeros and draws nothing, at any state. Both cases bind a staging copy
        // of the guest's bytes instead, and the line says what it replaced (vfix:) and what the fetch then reads (vfetch:).
        uint32_t sbytes = 0;
        if (vf_on() && b < 16 && ga && gsz && (spar || unres)) {
            uint64_t need = gsz;
            // as much of the stream as this draw can address: the direct draws' first..first+count range plus the attributes' own reach, an indexed draw's upper bound
            uint64_t rng = 0;
            if (g_dc_count > 0) rng = g_dc_kind == 2u ? (uint64_t)((uint32_t)g_dc_count * (k.bind[i].stride ? k.bind[i].stride : 16u)) : ((uint64_t)((int64_t)g_dc_first + (int64_t)g_dc_count) * (k.bind[i].stride ? k.bind[i].stride : 16u));
            if (rng && rng < need) need = rng; if (need < 4096) need = 4096; if (need > gsz) need = gsz;
            VkBuffer sb; VkDeviceSize so;
            if (need && vf_stage(ga, need, &sb, &so, &sbytes)) {
                if ((vlog && vk_x_fr_ok(1, 3)) || g_vf_stage_n <= 6) VKLOG("vfix: present %llu pass %d draw %d %s stream %u: the GPU buffer for guest %#llx (size %llu, %s%s) %s - bound a staged copy of %u bytes read back through the guest page table "
                      "(vn %p buffer %p +%#llx); %llu staged, %llu bytes, this submission",
                      (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i, vsel == 1 ? "HDR-scene" : vsel == 2 ? "scene-mem" : "other", b,
                      (unsigned long long)ga, (unsigned long long)gsz, vf_pool_desc(ga, gsz), unres ? " AND could not be resolved" : "", spar ? "cannot hold what the guest wrote" : "is the zero buffer",
                      sbytes, (const void *)buf, (const void *)sb, (unsigned long long)so, (unsigned long long)g_vf_stage_n, (unsigned long long)g_vf_stage_b);
                buf = sb; off = so; unres = 0;
            }
        }
        if (vlog && vk_x_fr_ok(1, 3) && vk_x_wit_ok(1, 400)) {   // DM_VK_X_VFETCH (3 streams a present at most: round 21 printed 1.07 M lines): the witness - the stream, the pool behind it, both copies of the first 8 vertices, and the attributes that read it
            VKLOG("vfetch: present %llu pass %d draw %d %s stream %u: guest %#llx size %llu stride %u divisor %u rate %u | GPU buffer %p +%#llx | %s%s",
                  (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i, vsel == 1 ? "HDR-scene" : "scene-mem", b, (unsigned long long)ga, (unsigned long long)gsz,
                  k.bind[i].stride, k.bind[i].divisor, k.bind[i].rate, (const void *)buf, (unsigned long long)off, vf_pool_desc(ga, gsz), sbytes ? " (STAGED, see vfix:)" : "");
            if (ga && gsz) { uint32_t st = k.bind[i].stride ? k.bind[i].stride : 16; uint64_t v0 = 0; uint32_t ix0 = ~0u;
                if (g_dc_kind == 2u && g_dc_ibuf && g_dc_count > 0) { uint8_t ix[4] = {0}; int isz = g_dc_itype == 0 ? 1 : g_dc_itype == 1 ? 2 : 4;   // the first index the GPU is told to read
                    vk_ubd_read(g_dc_ibuf, (uint64_t)isz, ix); ix0 = isz == 1 ? ix[0] : isz == 2 ? (uint32_t)(ix[0] | ix[1] << 8) : (uint32_t)(ix[0] | ix[1] << 8 | ix[2] << 16 | (uint32_t)ix[3] << 24);
                    v0 = (uint64_t)((int64_t)ix0 + (int64_t)g_dc_bvert); }
                else if (g_dc_first > 0) v0 = (uint64_t)g_dc_first;
                uint32_t nv = 8; if (v0 && (v0 + nv) * st > gsz) nv = gsz > v0 * st ? (uint32_t)((gsz - v0 * st) / st) : 0; if (nv > 8) nv = 8;
                if (ix0 != ~0u) VKLOG("vfetch: present %llu pass %d draw %d %s: the first index is %u (base vertex %d) -> vertex %llu of this stream",
                    (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i, vsel == 1 ? "HDR-scene" : "scene-mem", ix0, (int)g_dc_bvert, (unsigned long long)v0);
                vf_dump(vsel, (int)b, ga + v0 * st, st, nv); } }
        if (!(dbg_draw() & 2) && b < 17) { int fresh = bc_fresh(); if (fresh || g_bc.vb[b] != buf || g_bc.vo[b] != off) { vkCmdBindVertexBuffers(cb, b, 1, &buf, &off); g_bc.vb[b] = buf; g_bc.vo[b] = off; } }
    }
    (void)indexed;
    if (xg && (xg_hit || xg_ref)) xg_note(&k, in_mask, xg_hit ? 0 : 1);   // DM_VK_X_GEOM: what this draw handed the GPU (the witness, below)
    return 1;
}
// DM_VK_X_GEOM: the geometry witness - what the draw hands the GPU, next to what the pipeline made of it. Printed for the first 8 draws of each kind and then
// every 600th, never for any draw while the switch is unset. The state that decides whether a valid draw rasterizes nothing is exactly the shape of the
// geometry, so the line prints the arguments the draw submits (count, instances, first vertex, kind, indirect pointer, base vertex, index buffer and type), the
// vertices the vertex shader really reads (every location it declares: stream, format, offset, and that stream's stride, divisor, address and size), the first
// indices, and the first vertices' / first words as floats - all of it beside the benign state of the substituted pipeline. That separates a draw that never
// runs from one whose count is 0 or 1, whose indices are outside the buffer, whose stream is unbound or wrongly strided, or whose positions are all zero,
// identical, NaN/Inf or w 0: the five ways a correct pipeline paints nothing.
static void xg_note(const pkey *k, uint32_t in_mask, int ref) {
    uint64_t n = ref ? ++g_xg_nr : ++g_xg_nw; if (n > 8 && n % 600) return;
    vkimg_t *c0 = S.rt_has_col[0] ? P_att[0].im : NULL;
    char t[1400]; int q = 0;
    q += snprintf(t + q, sizeof t - (size_t)q, "geom: present %llu pass %d draw %d %s #%llu: colour 0 %s %ux%u fmt %d pool %#llx+%#llx ncol %u; vs %016llx fs %016llx; args count %d inst %u first %d kind %u indirect %#llx bvert %d itype %d ibuf %#llx; topo %u restart %u cull %u front %u mode %u rdisc %u dt %u dw %u st %u a2c %u; wmask %#x blend %#x; attrs %u binds %u",
        (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i, ref ? "REFERENCE" : "watched", (unsigned long long)n,
        c0 ? "image" : "none", c0 ? c0->w : 0u, c0 ? c0->h : 0u, c0 ? (int)c0->fmt : -1, (unsigned long long)(c0 ? c0->pool : 0), (unsigned long long)(c0 ? c0->off : 0), (unsigned)k->ncol,
        (unsigned long long)k->key[0], (unsigned long long)k->key[1], (int)g_dc_count, (unsigned)g_dc_inst, g_dc_first, (unsigned)g_dc_kind, (unsigned long long)g_dc_ind,
        g_dc_bvert, g_dc_itype, (unsigned long long)g_dc_ibuf,
        (unsigned)k->topo, (unsigned)k->restart, (unsigned)k->cull, (unsigned)k->front, (unsigned)k->mode, (unsigned)k->raster_discard, (unsigned)k->dt, (unsigned)k->dw, (unsigned)k->st, (unsigned)k->a2c,
        (unsigned)k->wmask[0], (unsigned)k->blend_en, (unsigned)k->nattr, (unsigned)k->nbind);
    int lowest = -1;   // the vertex stream to read: the lowest location the vertex shader declares (NVN games put position first)
    for (int loc = 0; loc < 16; loc++) { if (!(in_mask >> loc & 1)) continue; va_st a; memcpy(&a, &S.vattr[loc], 4);
        if (q < (int)sizeof t - 130) q += snprintf(t + q, sizeof t - (size_t)q, " | loc %d stream %d fmt %#x off %u: stride %u divisor %u buf %#llx size %llu", loc, a.stream,
            (unsigned)a.fmt, a.offset, S.vstream[a.stream].stride, S.vstream[a.stream].divisor, (unsigned long long)S.vbuf[a.stream].address, (unsigned long long)S.vbuf[a.stream].size);
        if (lowest < 0 && a.fmt) lowest = loc; }
    VKLOG("%s", t);
    if (!ref && g_dc_kind == 2 && g_dc_ibuf && g_dc_itype >= 0) {   // the first indices: an index outside the vertex buffer is a draw that reads nothing
        uint32_t isz = g_dc_itype == 0 ? 1u : g_dc_itype == 1 ? 2u : 4u, nv = (uint32_t)(g_dc_count > 0 ? g_dc_count : 0), mn = ~0u, mx = 0; q = 0;
        for (uint32_t i = 0; i < nv && i < 8192; i++) { uint8_t ix[4] = {0}; vk_ubd_read(g_dc_ibuf + (uint64_t)i * isz, isz, ix);
            uint32_t v = isz == 1 ? ix[0] : isz == 2 ? (uint32_t)(ix[0] | ix[1] << 8) : (ix[0] | ix[1] << 8 | ix[2] << 16 | (uint32_t)ix[3] << 24);
            if (v < mn) mn = v; if (v > mx) mx = v; if (i < 6 && q < (int)sizeof t - 16) q += snprintf(t + q, sizeof t - (size_t)q, " %u", v); }
        VKLOG("geom: present %llu pass %d draw %d %s: indices (itype %d, %u of them from %#llx), first 6:%s | range %u..%u, base vertex %d → vertices %lld..%lld", (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i,
            ref ? "REFERENCE" : "watched", g_dc_itype, nv, (unsigned long long)g_dc_ibuf, t, mn, mx, g_dc_bvert, g_dc_bvert + (long long)mn, g_dc_bvert + (long long)mx); }
    if (lowest >= 0) {   // the first vertices, read as the stream holds them: every word as a float (NaN/Inf and w 0 show here), and the raw bytes
        va_st a; memcpy(&a, &S.vattr[lowest], 4); uint32_t st = S.vstream[a.stream].stride, isz = g_dc_itype == 0 ? 1u : g_dc_itype == 1 ? 2u : 4u; q = 0;
        if (st && S.vbuf[a.stream].address) { uint32_t nw = st / 4 < 8 ? st / 4 : 8;
            for (uint32_t i = 0; i < 3; i++) { int64_t o = (int64_t)g_dc_first + (int64_t)i;
                if (g_dc_kind == 2 && g_dc_ibuf) { uint8_t ix[4] = {0}; vk_ubd_read(g_dc_ibuf + (uint64_t)i * isz, isz, ix);
                    uint32_t v = isz == 1 ? ix[0] : isz == 2 ? (uint32_t)(ix[0] | ix[1] << 8) : (ix[0] | ix[1] << 8 | ix[2] << 16 | (uint32_t)ix[3] << 24);
                    o = (int64_t)g_dc_bvert + (int64_t)v; }
                int64_t m = o * (int64_t)st;
                if (o < 0 || (S.vbuf[a.stream].size && (uint64_t)(m + (int64_t)nw * 4) > S.vbuf[a.stream].size)) { q += snprintf(t + q, sizeof t - (size_t)q, " | v%u outside the buffer (vertex %lld)", i, (long long)o); break; }
                float w[8]; uint8_t raw[32]; int r;
                vk_ubd_read(S.vbuf[a.stream].address + (uint64_t)m + a.offset, (uint64_t)nw * 4, (uint8_t *)w); vk_ubd_read(S.vbuf[a.stream].address + (uint64_t)m, nw * 4, raw);
                r = snprintf(t + q, sizeof t - (size_t)q, " | v%u(%lld) =", i, (long long)o); q += r > 0 ? r : 0;
                for (uint32_t j = 0; j < nw; j++) { r = snprintf(t + q, sizeof t - (size_t)q, " %g", w[j]); q += r > 0 ? r : 0; }
                char hx[80]; int h = 0; for (uint32_t j = 0; j < nw * 4 && h < 76; j++) h += snprintf(hx + h, sizeof hx - (size_t)h, "%02x", raw[j]);
                r = snprintf(t + q, sizeof t - (size_t)q, " [%s]", hx); q += r > 0 ? r : 0;
                if (q > (int)sizeof t - 120) break; }
            VKLOG("geom: present %llu pass %d draw %d %s: stream %d of location %d (stride %u, offset %u, fmt %#x), first vertices:%s", (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i,
                ref ? "REFERENCE" : "watched", a.stream, lowest, st, a.offset, (unsigned)a.fmt, t); }
        else VKLOG("geom: present %llu pass %d draw %d %s: location %d has no stride or no buffer (stride %u, buffer %#llx)", (unsigned long long)g_tex_frame, g_sub_pass - 1, g_draw_i,
                ref ? "REFERENCE" : "watched", lowest, st, (unsigned long long)S.vbuf[a.stream].address); }
}
// quads without an index buffer: one buffer of 0 1 2 0 2 3, 4 5 6 4 6 7, ... for up to QUAD_MAX quads (more are drawn as the first QUAD_MAX)
#define QUAD_MAX 65536u
static VkBuffer quad_index_buffer(uint32_t *nq) {
    static VkBuffer b; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
    if (*nq > QUAD_MAX) { VKRED_ONCE(58, "quad draw of %u quads: the first %u drawn", *nq, QUAD_MAX); *nq = QUAD_MAX; }
    pthread_mutex_lock(&mu);
    if (!b) {
        VkBufferCreateInfo bi = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, NULL, 0, QUAD_MAX * 6 * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VK_SHARING_MODE_EXCLUSIVE};
        VKCHK(vkCreateBuffer(V.dev, &bi, NULL, &b)); VkMemoryRequirements req; vkGetBufferMemoryRequirements(V.dev, b, &req);
        VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, NULL, req.size, vk_mem_type(req.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, 0)};
        VkDeviceMemory m; VKCHK(vkAllocateMemory(V.dev, &ai, NULL, &m)); VKCHK(vkBindBufferMemory(V.dev, b, m, 0));
        uint32_t *p; VKCHK(vkMapMemory(V.dev, m, 0, VK_WHOLE_SIZE, 0, (void **)&p));
        static const uint32_t pat[6] = {0, 1, 2, 0, 2, 3};
        for (uint32_t q = 0; q < QUAD_MAX; q++) for (int k = 0; k < 6; k++) p[q * 6 + k] = q * 4 + pat[k];
    }
    pthread_mutex_unlock(&mu);
    return b;
}
// quads: a triangle list of indices made on the CPU (from the game's index buffer for indexed draws)
static int quad_indices(uint32_t count, const uint8_t *src, int itype, int32_t first, VkBuffer *buf, VkDeviceSize *off) {
    uint32_t nq = count / 4; if (!nq) return 0;
    uint32_t *d = vk_scratch((VkDeviceSize)nq * 6 * 4, 4, buf, off);
    for (uint32_t q = 0; q < nq; q++) for (int k = 0; k < 6; k++) {
        static const int pat[6] = {0, 1, 2, 0, 2, 3}; uint32_t i = q * 4 + (uint32_t)pat[k];
        d[q * 6 + k] = !src ? (uint32_t)first + i : itype == 0 ? src[i] : itype == 1 ? ((const uint16_t *)src)[i] : ((const uint32_t *)src)[i];
    }
    return (int)(nq * 6);
}
