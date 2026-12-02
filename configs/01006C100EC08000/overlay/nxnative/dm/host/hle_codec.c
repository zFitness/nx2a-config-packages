// nn::codec::HardwareOpusDecoder: the real device decodes in hardware via the hwopus service (the game's audio and cutscene tracks are all Opus; this is not an online feature).
// Host: the constructor instead constructs the SDK's software OpusDecoder in the same memory (the sdk bundles libopus, native ARM).
// Basis: both are implementations of nn::codec::IOpusDecoder, with the 10 vtable slots identical one by one in order and signature (destructor×2, GetWorkBufferSize, IsInitialized,
// Initialize, Finalize, GetSampleRate, GetChannelCount, Reset, DecodeInterleaved); the game allocates 0x40 bytes and the software object is 0x30 bytes.
#include "hle.h"
#include <mach/mach.h>   // vm_read_overwrite: a read of guest memory that fails instead of faulting (the vtable wrap below)
#include <errno.h>       // DM_CODEC_DUMP's open failure, named

// Diagnostic switch DM_CODEC_LOG=1: two lines per decoder the game opens - the class on the constructor, then the arguments the GUEST asks for on
// Initialize (rate, channels, streams, option) plus the rate the software decoder reports afterwards - capped at 20 lines a run. The host does not
// choose the decode rate: it only substitutes the SDK's software OpusDecoder for nn::codec::HardwareOpusDecoder, so this line is the only place the
// requested rate is written down. It exists because a band-limited (muddy) voice can only come from a decoder opened at a rate below the mixer's,
// and nothing else in the log says which rate the game asked for (Minecraft Dungeons: renderer #1 is 32 kHz; a decode at 8 kHz would cut at 4 kHz).
static int codec_log_on(void) { static int on = -1; if (on < 0) { const char *e = getenv("DM_CODEC_LOG"); on = e && atoi(e) != 0; } return on; }
static int codec_log_n;   // the cap is a run's, not a decoder's (40: two lines an open plus two lines a decoder's own production rate)
#define CODEC_LOG(...) do { if (codec_log_on() && codec_log_n < 40) { codec_log_n++; LOG(__VA_ARGS__); } } while (0)

// P1d, its own switch DM_CODEC_DUMP=<prefix>: the SAMPLES a decoder PRODUCES, written per object, so the decode output of one stream can be measured
// against the same second of the mix dump. Defined with the dump itself, below the vtable wrap (it needs vt_read); both are declared here because the
// wrap itself must be built for a dump to exist at all: codec_probe_on() is the wrap's gate, and it is 0 unless DM_CODEC_LOG or DM_CODEC_DUMP is set
static int codec_dump_on(void);
static int codec_probe_on(void);

// P1b, the same switch: what the decoder actually PRODUCES, measured over wall time. Two lines a decoder - at its 100th decode and at Finalize - with the
// samples delivered and the seconds elapsed between the first and the last call: a stream decoder runs in real time, so samples/second IS the rate the
// guest's mixer receives. This is the number that separates "the game asks for 32 kHz" (harmless: 16 kHz Nyquist) from "the decoder hands the mixer 8 kHz"
// (a 4 kHz wall - the measured shape: nothing above 3.5 kHz). Channel count and out_size come along because a multi-channel stream at a wrong rate looks
// the same from the mix side.
typedef struct { const void *hw; uint64_t calls, samples, bytes, ns0, ns; } dec_rate_t;
static dec_rate_t g_dec[24]; static int g_dec_n;
static uint64_t dec_now_ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec; }
static dec_rate_t *dec_slot(const void *hw, int samples, size_t bytes) {
    if (!codec_log_on()) return NULL;
    dec_rate_t *d = NULL;
    for (int i = 0; i < g_dec_n; i++) if (g_dec[i].hw == hw) { d = &g_dec[i]; break; }
    if (!d) { if (g_dec_n >= (int)(sizeof g_dec / sizeof g_dec[0])) return NULL; d = &g_dec[g_dec_n++]; memset(d, 0, sizeof *d); d->hw = hw; d->ns0 = dec_now_ns(); }
    d->calls++; d->samples += (uint64_t)(samples > 0 ? samples : 0); d->bytes += bytes; uint64_t n = dec_now_ns(); d->ns = n - d->ns0;
    if (d->calls == 100 && d->ns) CODEC_LOG("codec: decoder %p decode rate: %llu calls, %llu samples, %llu B in %.2f s -> %.0f Hz produced (first call; it is the rate the mixer receives)",
                                            hw, (unsigned long long)d->calls, (unsigned long long)d->samples, (unsigned long long)d->bytes, (double)d->ns / 1e9, (double)d->samples * 1e9 / (double)d->ns);
    return d;
}
static void dec_final(const void *hw, const char *cls) {
    if (!codec_log_on()) return;
    for (int i = 0; i < g_dec_n; i++) if (g_dec[i].hw == hw) {
        dec_rate_t *d = &g_dec[i];
        if (d->calls && d->ns) CODEC_LOG("codec: %s %p closed: %llu calls, %llu samples, %llu B over %.2f s -> %.0f Hz produced (whole life)",
                                        cls, hw, (unsigned long long)d->calls, (unsigned long long)d->samples, (unsigned long long)d->bytes, (double)d->ns / 1e9, (double)d->samples * 1e9 / (double)d->ns);
        d->hw = NULL; return;
    }
}

// P1c, the same switch: THE VTABLE WRAP. The C interface above is never called by this title - the constructor hook substitutes the SDK's software OpusDecoder IN GUEST
// MEMORY, so the guest drives that object through its own vtable and no virtual Initialize / DecodeInterleaved ever enters a host function (the 18th round's run: 8 ctor
// lines, 0 Initialize lines, 0 produced-rate lines, 8 of the 40-line cap used). This wraps the table instead: after soft_ctor() the object's vptr is read, the table it
// points at is copied into HOST memory (static: it must live as long as the guest objects, they point into it), and only the Initialize / Finalize / DecodeInterleaved
// slots are replaced. Every other slot keeps its original function pointer, and each wrapper logs and then calls the slot's own original pointer with the caller's own
// arguments (an 8-integer-argument shape, which carries any of these signatures unchanged on AAPCS64). Not one slot index is assumed: the slot is identified by the
// MANGLED NAME resolved from its address through the module's own symbol table (the reverse of loader.c's guest_sym; crash.c prints module+off the same way), and the
// table is bounded by the size of the SDK's `_ZTVN2nn5codec11OpusDecoderE` symbol. Guest memory is read with vm_read_overwrite, so a wrong guess fails to read instead of
// taking the game with it (the whole file is behind DM_CODEC_LOG, default off: with the switch off no table is copied and no vptr is touched).
#define VT_MAX 24
static void *g_vt[2 + VT_MAX];        // the host's copy: [0] offset-to-top, [1] typeinfo, [2+n] slot n (the vptr points at &g_vt[2], as Itanium requires)
static void *g_vt_orig[VT_MAX];       // each slot's original function pointer, what the wrappers call after logging
static int g_vt_state;                // 0 = not built yet, 1 = built, -1 = refused (logged once)
static int g_vt_init = -1, g_vt_fini = -1, g_vt_dec = -1;
static int g_vt_dump_n;               // the dump's own cap: 12 lines once, beside (not inside) the 40-line cap of the recurring lines
#define VT_LOG(...) do { if (codec_log_on() && g_vt_dump_n < 12) { g_vt_dump_n++; LOG(__VA_ARGS__); } } while (0)
static void cd_note_init(uint64_t self, int rate, int ch);
static void cd_close(uint64_t self);
static void cd_write(uint64_t self, uint64_t out_ptr, int samples, int ok);
static uint64_t h_vt_Init(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
static uint64_t h_vt_Fini(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
static uint64_t h_vt_Decode(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
static int vt_read(const void *p, void *out, size_t n) {   // guest memory, or nothing: never a fault (hle_fpslock.c / hle_movie.c use the same call)
    uintptr_t a = (uintptr_t)p; vm_size_t got = 0;
    return a >= 0x10000 && vm_read_overwrite(mach_task_self(), (vm_address_t)a, (vm_size_t)n, (vm_address_t)out, &got) == KERN_SUCCESS && got == n;
}
// One pass over the module's symbol table for all slot addresses: the names each one resolves to (up to 2 aliases) and the size of the table's own symbol, which bounds it
static void vt_name_slots(void *const *slots, int nslots, char names[][160], unsigned long *vt_size) {
    module_t *m = module_of(slots[0]); int hit[VT_MAX] = {0};
    *vt_size = 0; for (int i = 0; i < nslots; i++) names[i][0] = 0;
    if (!m) return;
    const uint8_t *vtsym = (const uint8_t *)slots[0] - 16;   // the address point is 2 words into the table: offset-to-top and typeinfo precede it
    for (unsigned i = 1; i < m->nsym; i++) {
        const Elf64_Sym *s = &m->symtab[i]; if (!s->st_shndx) continue;
        const uint8_t *a = m->base + s->st_value;
        if (a == vtsym) *vt_size = (unsigned long)s->st_size;
        for (int k = 0; k < nslots; k++) if (a == (const uint8_t *)slots[k] && hit[k] < 2) {
            const char *nm = m->strtab + s->st_name; if (!*nm) continue;
            size_t u = strlen(names[k]);
            snprintf(names[k] + u, sizeof names[k] - u, hit[k] ? "|%s" : "%s", nm);
            hit[k]++;
        }
    }
}
// Build the host table from a substituted object's vptr. Returns 1 when the object may be pointed at it
static int vt_build(void **vptr) {
    uint64_t hdr[2];
    if (!vt_read((const void *)(vptr - 2), hdr, sizeof hdr)) { g_vt_state = -1; VT_LOG("[RED] codec: the vtable at %p is not readable from the host; no wrap (no behaviour change)", (void *)vptr); return 0; }
    void *slots[VT_MAX]; char names[VT_MAX][160]; int n = 0;
    for (; n < VT_MAX; n++) { void *s = NULL; if (!vt_read((const void *)(vptr + n), &s, sizeof s) || !s) break; slots[n] = s; }
    if (n < 3) { g_vt_state = -1; VT_LOG("[RED] codec: %d readable vtable slots at %p; no wrap", n, (void *)vptr); return 0; }
    unsigned long vt_size = 0; vt_name_slots(slots, n, names, &vt_size);
    // The table ends where its own symbol says (or, without a size, after DecodeInterleaved: it is the class's last virtual, so anything read past it belongs to a neighbour)
    int nuse = n;
    if (vt_size >= 8 * 3 && vt_size / 8 <= (unsigned long)n) nuse = (int)(vt_size / 8) - 2;
    for (int i = 0; i < nuse; i++) if (strstr(names[i], "DecodeInterleavedE")) { nuse = i + 1; break; }
    // By name, never by index. The token includes the mangled name's terminating E: without it "IsInitialized" would match "Initialize" (it is Initialize+d) and the probe would
    // log the wrong slot's arguments - the one mistake this probe must not make
    for (int i = 0; i < nuse; i++) {
        if (g_vt_init < 0 && strstr(names[i], "InitializeE")) g_vt_init = i;
        else if (g_vt_fini < 0 && strstr(names[i], "FinalizeE")) g_vt_fini = i;
        else if (g_vt_dec < 0 && strstr(names[i], "DecodeInterleavedE")) g_vt_dec = i;
    }
    g_vt[0] = (void *)(uintptr_t)hdr[0]; g_vt[1] = (void *)(uintptr_t)hdr[1];   // offset-to-top and typeinfo, copied: std::type_info paths must keep working
    for (int i = 0; i < nuse; i++) { g_vt_orig[i] = slots[i]; g_vt[2 + i] = slots[i]; }
    if (g_vt_init >= 0) g_vt[2 + g_vt_init] = (void *)h_vt_Init;   // the three wrapped slots; every other slot keeps its own original pointer
    if (g_vt_fini >= 0) g_vt[2 + g_vt_fini] = (void *)h_vt_Fini;
    if (g_vt_dec >= 0) g_vt[2 + g_vt_dec] = (void *)h_vt_Decode;
    void *sdkvt = guest_sym("_ZTVN2nn5codec11OpusDecoderE");   // the class the object claims to be: its table symbol (0 = this SDK does not export it)
    VT_LOG("codec: vtable wrapped (%d slots, the table's symbol is %lu B, the object's vptr %s the SDK's _ZTVN2nn5codec11OpusDecoderE+0x10 at %p): Initialize slot %d, Finalize slot %d, DecodeInterleaved slot %d",
           nuse, vt_size, !sdkvt ? "cannot be compared with" : (void **)((uint8_t *)sdkvt + 0x10) == vptr ? "IS" : "is NOT",
           sdkvt ? (void *)((uint8_t *)sdkvt + 0x10) : NULL, g_vt_init, g_vt_fini, g_vt_dec);
    for (int i = 0; i < nuse; i++)
        VT_LOG("codec: vtable slot %d = %#llx (%s)", i, (unsigned long long)(uintptr_t)slots[i], names[i][0] ? names[i] : "no symbol at this address");
    if (g_vt_dec < 0) VT_LOG("[RED] codec: no slot among the %d resolved to a DecodeInterleaved symbol; nothing is wrapped and the guest keeps its own table (no behaviour change)", nuse);
    g_vt_state = 1;
    return 1;
}
// Point a substituted object's vptr at the host table (the first call builds it; later decoders reuse it)
static void codec_vt_wrap(void *self) {
    if (!codec_probe_on() || !self) return;   // both switches off: no vptr read, no table copy, no vptr write (the file's discipline, DM_CODEC_DUMP included)
    void **vptr = *(void ***)self;
    if (!vptr) { if (g_vt_state >= 0) { g_vt_state = -1; VT_LOG("[RED] codec: the substituted object at %p has no vtable pointer; no wrap", self); } return; }
    if (g_vt_state == 0 && !vt_build(vptr)) return;
    if (g_vt_state < 0) return;
    *(void ***)self = &g_vt[2];
}
// The wrappers: log, then call the slot's original pointer with the caller's own arguments. An 8-integer-argument shape carries every signature here unchanged
// (AAPCS64 puts the first 8 integer/pointer arguments in x0..x7, and a callee that takes fewer simply ignores the rest); the return value is x0 either way.
typedef uint64_t opslot8(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
static uint64_t vt_orig_call(int slot, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6, uint64_t a7) {
    opslot8 *f = (opslot8 *)(uintptr_t)g_vt_orig[slot];
    return f(a0, a1, a2, a3, a4, a5, a6, a7);
}
// The object's vptr is our table: the guest may rewrite it (or reconstruct the object) - log that rather than crash on a stale assumption
static void vt_check_vptr(uint64_t self, const char *where) {
    static int said; void **v = self ? *(void ***)(uintptr_t)self : NULL;
    if (v != &g_vt[2] && said++ < 2) VT_LOG("codec: the object at %p no longer points at the host table (vptr now %p) at %s - the guest rewrote it", (void *)(uintptr_t)self, (void *)v, where);
}
// P1d, its own switch, DM_CODEC_DUMP=<prefix>: the SAMPLES one decoder PRODUCES, sample for sample, to <prefix>.<object address> - the address is the %p the
// constructor line prints and changes every run, so it is never hardcoded; the analysis picks the object by the open/close times the log already carries, then
// compares that file's spectrum with the same second of DM_AUDREN_RAW's mix dump. Nothing is written unless the object's own Initialize arguments named 48000 Hz
// and 2 channels (the two numbers h_vt_Init prints), so the files are always 48 kHz stereo int16 interleaved and directly comparable. DM_CODEC_DUMP_MAX bounds each
// object's file in bytes (default 8 MiB = 43 s at 48000/2, 64 MiB the hard ceiling: above it the dump is refused and the reason printed). The file is closed at its
// cap and at the object's Finalize. With DM_CODEC_DUMP unset or empty not one byte is written and no dump file is opened
#define CD_MAX_DEF (8u * 1024u * 1024u)
#define CD_MAX_HARD (64u * 1024u * 1024u)
#define CD_OBJ 24
typedef struct { uint64_t self; int rate, ch, opened, capped, said; FILE *f; unsigned long long written; char path[384]; } cd_obj_t;
static cd_obj_t g_cd[CD_OBJ]; static int g_cd_n, g_cd_said_n;
static int cd_on = -1;                       // -1 = not read yet, 0 = off (or refused), 1 = armed
static const char *cd_prefix;
static unsigned long cd_max;
static int codec_dump_on(void) {
    if (cd_on < 0) {
        const char *e = getenv("DM_CODEC_DUMP");
        cd_prefix = e; cd_on = e && *e ? 1 : 0;
        if (cd_on) {
            const char *m = getenv("DM_CODEC_DUMP_MAX");
            unsigned long v = m && *m ? strtoul(m, NULL, 0) : 0;
            if (!v) v = CD_MAX_DEF;
            if (v > CD_MAX_HARD) { LOG("[RED] codec: DM_CODEC_DUMP_MAX=%lu B is above the hard cap of %lu B per object: the decode dump is refused, no bytes are written", v, (unsigned long)CD_MAX_HARD); cd_on = 0; }
            else cd_max = v;
        }
    }
    return cd_on;
}
// The wrap's gate: the dump cannot exist without the wrapped DecodeInterleaved slot, so either switch arms it; both unset keeps the file's "no table copied, no vptr written" rule
static int codec_probe_on(void) { return codec_log_on() || codec_dump_on(); }
static cd_obj_t *cd_obj_of(uint64_t self) {
    for (int i = 0; i < g_cd_n; i++) if (g_cd[i].self == self) return &g_cd[i];
    return NULL;
}
static void cd_note_init(uint64_t self, int rate, int ch) {   // the object's own Initialize arguments: the only source the dump's 48000/2 filter uses
    if (!codec_dump_on() || !self) return;
    cd_obj_t *o = cd_obj_of(self);
    if (!o) { if (g_cd_n >= CD_OBJ) return; o = &g_cd[g_cd_n++]; memset(o, 0, sizeof *o); o->self = self; }
    o->rate = rate; o->ch = ch;
}
static void cd_close(uint64_t self) {
    if (!codec_dump_on() || !self) return;
    cd_obj_t *o = cd_obj_of(self); if (!o) return;
    if (o->f) { fflush(o->f); fclose(o->f); o->f = NULL;
        LOG("codec: dump %s closed: %llu B (%.2f s at 48000/2), object %p", o->path, o->written, (double)o->written / (48000.0 * (double)(o->ch * 2)), (void *)(uintptr_t)self); }
    o->self = 0;   // the address is only useful while it names this object; the next decoder gets a row of its own
}
static void cd_write(uint64_t self, uint64_t out_ptr, int samples, int ok) {
    if (!codec_dump_on() || !self) return;
    cd_obj_t *o = cd_obj_of(self);
    if (!o) return;   // never seen on Initialize: its rate is unknown, so nothing is written
    if (o->rate != 48000 || o->ch != 2) {   // only a stream comparable with ab32.pcm.1 is dumped
        if (!o->said) { o->said = 1; LOG("[RED] codec: dump: the object %p was initialized for %d Hz / %d channel(s), not 48000/2; nothing is written for it", (void *)(uintptr_t)self, o->rate, o->ch); }
        return;
    }
    unsigned framebytes = (unsigned)o->ch * 2u;
    if (!o->opened) {
        o->opened = 1;
        snprintf(o->path, sizeof o->path, "%s.%p", cd_prefix, (void *)(uintptr_t)self);
        if (!(o->f = fopen(o->path, "wb"))) { o->capped = 1; LOG("[RED] codec: DM_CODEC_DUMP cannot open %s (%s); object %p is not dumped", o->path, strerror(errno), (void *)(uintptr_t)self); return; }
        if (g_cd_said_n < CD_OBJ) { g_cd_said_n++; LOG("codec: dump %s, object %p, %d/%d (DM_CODEC_DUMP_MAX %lu B)", o->path, (void *)(uintptr_t)self, o->rate, o->ch, cd_max); }
    }
    if (!o->f || o->capped) return;
    if (!ok) {
        if (!o->said) { o->said = 1; LOG("[RED] codec: dump %s: the produced sample count is not readable/plausible at the object %p; those frames are not written", o->path, (void *)(uintptr_t)self); }
        return;
    }
    if (o->written >= (unsigned long long)cd_max) {   // the cap: the file is finished, later frames are dropped (said once, as hle_audren.c's dumps do)
        if (!o->said) { o->said = 1; LOG("codec: dump %s reached DM_CODEC_DUMP_MAX %lu B after %llu B (%.2f s at 48000/2): the file is closed and no more bytes are written", o->path, cd_max, o->written, (double)o->written / (48000.0 * (double)framebytes)); }
        fflush(o->f); fclose(o->f); o->f = NULL; o->capped = 1; return;
    }
    unsigned long long need = (unsigned long long)samples * framebytes;   // samples <= 16384 above, so need <= 65536: one frame at a time, no truncation
    if (o->written + need > (unsigned long long)cd_max) need = (unsigned long long)cd_max - o->written;
    need -= need % framebytes;   // whole frames only: a half frame would shift every later sample of the file
    if (!need) return;
    unsigned char *buf = malloc((size_t)need);   // one call at a time per object, but not necessarily one object at a time: no shared scratch
    if (!buf) return;
    if (vt_read((const void *)(uintptr_t)out_ptr, buf, (size_t)need)) o->written += (unsigned long long)fwrite(buf, 1, (size_t)need, o->f);
    else if (!o->said) { o->said = 1; LOG("[RED] codec: dump %s: the %llu produced sample bytes at %#llx are not readable; those frames are not written", o->path, need, (unsigned long long)out_ptr); }
    free(buf);
}
static uint64_t h_vt_Init(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6, uint64_t a7) {
    vt_check_vptr(a0, "Initialize");
    // The signature is NOT assumed: the two small arguments among the raw ones are named as rate-like / channels-like (a pointer is 48 bits here, so a
    // plausible rate or channel count stands out). The same two numbers are recorded per object for DM_CODEC_DUMP, which writes nothing unless they are
    // exactly 48000/2 - so the dump's filter uses the object's own Initialize arguments, the one source the log already prints
    uint64_t v[6] = {a1, a2, a3, a4, a5, a6}; int rate = -1, rarg = -1, ch = -1, carg = -1;
    for (int i = 0; i < 6; i++) if (rate < 0 && v[i] >= 8000 && v[i] <= 192000) { rate = (int)v[i]; rarg = i + 1; }
    for (int i = 0; i < 6; i++) if (ch < 0 && i + 1 != rarg && v[i] >= 1 && v[i] <= 8) { ch = (int)v[i]; carg = i + 1; }
    cd_note_init(a0, rate, ch);
    if (codec_log_on()) {
        CODEC_LOG("codec: %p virtual Initialize (vtable slot %d) called from the guest: args %#llx %#llx %#llx %#llx %#llx %#llx %#llx %#llx -> rate-like %d Hz at arg %d, channels-like %d at arg %d (raw values first: no signature is assumed)",
                  (void *)(uintptr_t)a0, g_vt_init, (unsigned long long)a0, (unsigned long long)a1, (unsigned long long)a2, (unsigned long long)a3,
                  (unsigned long long)a4, (unsigned long long)a5, (unsigned long long)a6, (unsigned long long)a7, rate, rarg, ch, carg);
    }
    uint64_t rc = vt_orig_call(g_vt_init, a0, a1, a2, a3, a4, a5, a6, a7);
    return rc;
}
static uint64_t h_vt_Fini(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6, uint64_t a7) {
    vt_check_vptr(a0, "Finalize");
    dec_final((const void *)(uintptr_t)a0, "HardwareOpusDecoder");   // the whole-life line of the accounting below (the C interface's Finalize hook is never reached here)
    uint64_t rc = vt_orig_call(g_vt_fini, a0, a1, a2, a3, a4, a5, a6, a7);
    cd_close(a0);   // the dump's file belongs to this object: close it (and say how much was written) with the object's life
    return rc;
}
static uint64_t h_vt_Decode(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6, uint64_t a7) {
    uint64_t rc = vt_orig_call(g_vt_dec, a0, a1, a2, a3, a4, a5, a6, a7);
    if (!codec_probe_on()) return rc;   // nothing is read or written unless the probe is armed
    // The produced sample count is read from the argument the C interface's own order puts it in ((size_t *consumed, int *samples, int16_t *out, size_t out_size, ...)):
    // the wrapper's a0 is `this`, so the count pointer lands in a2 and the produced samples in a3 - the same reading the 20th round measured (960 a call, one 20 ms
    // frame at 48 kHz, a2), which is why the samples are taken from a3. Every guest read is a vm_read_overwrite: a wrong guess fails to read instead of faulting
    int samples = 0, ok = vt_read((const void *)(uintptr_t)a2, &samples, sizeof samples) && samples > 0 && samples <= 16384;
    dec_slot((const void *)(uintptr_t)a0, ok ? samples : 0, ok ? (size_t)a4 : 0);
    cd_write(a0, a3, ok ? samples : 0, ok);
    if (!ok) VT_LOG("codec: %p DecodeInterleaved: the samples argument is not readable/plausible at %#llx, so the produced rate is not measurable from this call", (void *)(uintptr_t)a0, (unsigned long long)a2);
    return rc;
}

HLE_FORCE("_ZN2nn5codec19HardwareOpusDecoderC1Ei", "hwopus service; replaced by the SDK software OpusDecoder (same IOpusDecoder virtual interface)",
          void, h_codec_HwOpusCtor, void *self, int option) {
    (void)option;
    static void (*soft_ctor)(void *);
    if (!soft_ctor && !(soft_ctor = guest_sym("_ZN2nn5codec11OpusDecoderC1Ev"))) die("missing the OpusDecoder constructor");
    CODEC_LOG("codec: HardwareOpusDecoder constructed at %p (single stream, option %d): the host substitutes the SDK's software OpusDecoder", self, option);
    soft_ctor(self);
    codec_vt_wrap(self);   // the guest drives the substituted object through its vtable: point it at the host copy (built by the first decoder, DM_CODEC_LOG only)
}

// The C interface to the same hardware decoder (Tears of the Kingdom, SDK 20.5.22: GetHardwareOpusDecoderWorkBufferSize opens hwopus and aborts in sm::Initialize).
// Each call goes to the sdk's software C interface instead. The software decoder state lives in a host block kept per game decoder object (objmap), so the size of the
// game's HardwareOpusDecoderType does not matter; the game's work buffer is sized by GetOpusDecoderWorkBufferSize and handed to the software decoder as is.
#define SOFT_OPUS_STATE 0x200   // bytes for the software OpusDecoderType (larger than the SDK's)
static void *opus_fn(const char *name) { void *f = guest_sym(name); if (!f) die("sdk lacks %s", name); return f; }
static void *opus_soft(const void *hw) { void *s = objmap_get(hw); if (!s) die("Opus decoder %p was not initialized by the host", hw); return s; }
HLE_FORCE("_ZN2nn5codec36GetHardwareOpusDecoderWorkBufferSizeEiii", "hwopus service; work buffer computed for the software decoder", size_t, h_codec_HwOpusWorkSize, int rate, int ch, int option) {
    (void)option; size_t (*f)(int, int) = opus_fn("_ZN2nn5codec28GetOpusDecoderWorkBufferSizeEii"); return f(rate, ch);
}
// SDK 11's form without the option (Big Brain Academy: Brain vs. Brain sizes its decoders with it early in nnMain, main+0x31f8e8; the SDK's own opens hwopus and aborts resolving the service)
HLE_FORCE("_ZN2nn5codec36GetHardwareOpusDecoderWorkBufferSizeEii", "hwopus service; work buffer computed for the software decoder (SDK 11 two-argument version)", size_t, h_codec_HwOpusWorkSize2,
          int rate, int ch) {
    size_t (*f)(int, int) = opus_fn("_ZN2nn5codec28GetOpusDecoderWorkBufferSizeEii"); return f(rate, ch);
}
HLE_FORCE("_ZN2nn5codec29InitializeHardwareOpusDecoderEPNS0_23HardwareOpusDecoderTypeEiiPvmi", "hwopus service; replaced by the software OpusDecoder", int, h_codec_HwOpusInit,
          void *hw, int rate, int ch, void *buf, size_t size, int option) {
    (void)option; int (*f)(void *, int, int, void *, size_t) = opus_fn("_ZN2nn5codec21InitializeOpusDecoderEPNS0_15OpusDecoderTypeEiiPvm");
    void *s = objmap_get(hw); if (!s) { s = calloc(1, SOFT_OPUS_STATE); objmap_put(hw, s); }
    int rc = f(s, rate, ch, buf, size);
    if (codec_log_on() && codec_log_n < 40) {   // the second line of an open: what the guest asked for, and what it will be told the decoder's rate is
        char seen[48] = "";
        if (rc == 0) { int (*g)(const void *) = guest_sym("_ZN2nn5codec24GetOpusDecoderSampleRateEPKNS0_15OpusDecoderTypeE");
                       if (g) snprintf(seen, sizeof seen, ", it reports %d Hz", g(s)); }
        CODEC_LOG("codec: HardwareOpusDecoder Initialize %p: the guest asks for %d Hz, %d channel(s), option %d, work buffer %zu B -> software decoder rc %d%s",
                  hw, rate, ch, option, size, rc, seen);
    }
    return rc;
}
HLE_FORCE("_ZN2nn5codec27FinalizeHardwareOpusDecoderEPNS0_23HardwareOpusDecoderTypeE", "hwopus service; software OpusDecoder", void, h_codec_HwOpusFini, void *hw) {
    void (*f)(void *) = opus_fn("_ZN2nn5codec19FinalizeOpusDecoderEPNS0_15OpusDecoderTypeE");
    dec_final(hw, "HardwareOpusDecoder");
    void *s = objmap_del(hw); if (s) { f(s); free(s); }
}
HLE_FORCE("_ZN2nn5codec32GetHardwareOpusDecoderSampleRateEPKNS0_23HardwareOpusDecoderTypeE", "hwopus service; software OpusDecoder", int, h_codec_HwOpusRate, const void *hw) {
    int (*f)(const void *) = opus_fn("_ZN2nn5codec24GetOpusDecoderSampleRateEPKNS0_15OpusDecoderTypeE"); return f(opus_soft(hw));
}
HLE_FORCE("_ZN2nn5codec34GetHardwareOpusDecoderChannelCountEPKNS0_23HardwareOpusDecoderTypeE", "hwopus service; software OpusDecoder", int, h_codec_HwOpusCh, const void *hw) {
    int (*f)(const void *) = opus_fn("_ZN2nn5codec26GetOpusDecoderChannelCountEPKNS0_15OpusDecoderTypeE"); return f(opus_soft(hw));
}
HLE_FORCE("_ZN2nn5codec24ResetHardwareOpusDecoderEPNS0_23HardwareOpusDecoderTypeE", "hwopus service; software OpusDecoder", void, h_codec_HwOpusReset, void *hw) {
    void (*f)(void *) = opus_fn("_ZN2nn5codec16ResetOpusDecoderEPNS0_15OpusDecoderTypeE"); f(opus_soft(hw));
}
HLE_FORCE("_ZN2nn5codec33DecodeOpusInterleavedWithHardwareEPNS0_23HardwareOpusDecoderTypeEPmPiPsmPKvm", "hwopus service; software OpusDecoder", int, h_codec_HwOpusDecode,
          void *hw, size_t *consumed, int *samples, int16_t *out, size_t out_size, const void *in, size_t in_size) {
    int (*f)(void *, size_t *, int *, int16_t *, size_t, const void *, size_t) = opus_fn("_ZN2nn5codec21DecodeOpusInterleavedEPNS0_15OpusDecoderTypeEPmPiPsmPKvm");
    int rc = f(opus_soft(hw), consumed, samples, out, out_size, in, in_size);
    if (rc == 0) dec_slot(hw, samples ? *samples : 0, out_size);
    return rc;
}

// nn::codec::HardwareOpusMultiStreamDecoder (Hyrule Warriors: Age of Calamity, SDK 9.6.0: its sound streams are multi-stream Opus): the same swap as HardwareOpusDecoder above.
// Both classes implement one interface: their 12 vtable slots match one by one (destructor×2, GetWorkBufferSize, IsInitialized, Initialize, Finalize, GetSampleRate, GetChannelCount,
// GetTotalStreamCount, GetStereoStreamCount, Reset, DecodeInterleaved); the hardware object is 0x48 bytes, the software one 0x38. Both destructors are a bare ret.
// Without it the game's KIDS resource loader never finished the first sound stream (asset/data/0x272c6efb.file) and the main thread waited for it forever (main+0x8d9bc8)
HLE_FORCE("_ZN2nn5codec30HardwareOpusMultiStreamDecoderC1Ei", "hwopus service; replaced by the SDK software OpusMultiStreamDecoder (same virtual interface)",
          void, h_codec_HwOpusMsCtor, void *self, int option) {
    (void)option;
    CODEC_LOG("codec: HardwareOpusMultiStreamDecoder constructed at %p (option %d): the host substitutes the SDK's software OpusMultiStreamDecoder", self, option);
    void (*f)(void *) = opus_fn("_ZN2nn5codec22OpusMultiStreamDecoderC1Ev"); f(self);
}
HLE_FORCE("_ZN2nn5codec47GetHardwareOpusMultiStreamDecoderWorkBufferSizeEiiii", "hwopus service; work buffer computed for the software decoder", size_t, h_codec_HwOpusMsWorkSize,
          int rate, int ch, int streams, int stereo) {
    size_t (*f)(int, int, int, int) = opus_fn("_ZN2nn5codec39GetOpusMultiStreamDecoderWorkBufferSizeEiiii"); return f(rate, ch, streams, stereo);
}

// The C interface to the hardware multi-stream decoder (Unicorn Overlord, SDK 16.2.4: CRI's Opus streams; GetHardwareOpusMultiStreamDecoderWorkBufferSize opened hwopus and the
// game aborted in sm::Initialize at nnMain). The same swap as the single-stream C interface above: software state per game decoder object, the work buffer sized for the software decoder.
// The software OpusMultiStreamDecoderType is 0x28 bytes (InitializeOpusMultiStreamDecoder writes up to +0x24), well inside SOFT_OPUS_STATE.
HLE_FORCE("_ZN2nn5codec47GetHardwareOpusMultiStreamDecoderWorkBufferSizeEiiiii", "hwopus service; work buffer computed for the software decoder", size_t, h_codec_HwOpusMsWorkSize5,
          int rate, int ch, int streams, int stereo, int option) {
    (void)option; size_t (*f)(int, int, int, int) = opus_fn("_ZN2nn5codec39GetOpusMultiStreamDecoderWorkBufferSizeEiiii"); return f(rate, ch, streams, stereo);
}
HLE_FORCE("_ZN2nn5codec40InitializeHardwareOpusMultiStreamDecoderEPNS0_34HardwareOpusMultiStreamDecoderTypeEiiiiPKhPvmi", "hwopus service; replaced by the software OpusMultiStreamDecoder",
          int, h_codec_HwOpusMsInit, void *hw, int rate, int ch, int streams, int stereo, const uint8_t *mapping, void *buf, size_t size, int option) {
    (void)option; int (*f)(void *, int, int, int, int, const uint8_t *, void *, size_t) = opus_fn("_ZN2nn5codec32InitializeOpusMultiStreamDecoderEPNS0_26OpusMultiStreamDecoderTypeEiiiiPKhPvm");
    void *s = objmap_get(hw); if (!s) { s = calloc(1, SOFT_OPUS_STATE); objmap_put(hw, s); }
    int rc = f(s, rate, ch, streams, stereo, mapping, buf, size);
    if (codec_log_on() && codec_log_n < 40) {
        char seen[48] = "";
        if (rc == 0) { int (*g)(const void *) = guest_sym("_ZN2nn5codec35GetOpusMultiStreamDecoderSampleRateEPKNS0_26OpusMultiStreamDecoderTypeE");
                       if (g) snprintf(seen, sizeof seen, ", it reports %d Hz", g(s)); }
        CODEC_LOG("codec: HardwareOpusMultiStreamDecoder Initialize %p: the guest asks for %d Hz, %d channel(s), %d stream(s), %d stereo, option %d, work buffer %zu B -> software decoder rc %d%s",
                  hw, rate, ch, streams, stereo, option, size, rc, seen);
    }
    return rc;
}
HLE_FORCE("_ZN2nn5codec38FinalizeHardwareOpusMultiStreamDecoderEPNS0_34HardwareOpusMultiStreamDecoderTypeE", "hwopus service; software OpusMultiStreamDecoder", void, h_codec_HwOpusMsFini, void *hw) {
    void (*f)(void *) = opus_fn("_ZN2nn5codec30FinalizeOpusMultiStreamDecoderEPNS0_26OpusMultiStreamDecoderTypeE");
    dec_final(hw, "HardwareOpusMultiStreamDecoder");
    void *s = objmap_del(hw); if (s) { f(s); free(s); }
}
HLE_FORCE("_ZN2nn5codec43GetHardwareOpusMultiStreamDecoderSampleRateEPKNS0_34HardwareOpusMultiStreamDecoderTypeE", "hwopus service; software OpusMultiStreamDecoder", int, h_codec_HwOpusMsRate, const void *hw) {
    int (*f)(const void *) = opus_fn("_ZN2nn5codec35GetOpusMultiStreamDecoderSampleRateEPKNS0_26OpusMultiStreamDecoderTypeE"); return f(opus_soft(hw));
}
HLE_FORCE("_ZN2nn5codec45GetHardwareOpusMultiStreamDecoderChannelCountEPKNS0_34HardwareOpusMultiStreamDecoderTypeE", "hwopus service; software OpusMultiStreamDecoder", int, h_codec_HwOpusMsCh, const void *hw) {
    int (*f)(const void *) = opus_fn("_ZN2nn5codec37GetOpusMultiStreamDecoderChannelCountEPKNS0_26OpusMultiStreamDecoderTypeE"); return f(opus_soft(hw));
}
HLE_FORCE("_ZN2nn5codec49GetHardwareOpusMultiStreamDecoderTotalStreamCountEPKNS0_34HardwareOpusMultiStreamDecoderTypeE", "hwopus service; software OpusMultiStreamDecoder", int, h_codec_HwOpusMsTotal, const void *hw) {
    int (*f)(const void *) = opus_fn("_ZN2nn5codec41GetOpusMultiStreamDecoderTotalStreamCountEPKNS0_26OpusMultiStreamDecoderTypeE"); return f(opus_soft(hw));
}
HLE_FORCE("_ZN2nn5codec50GetHardwareOpusMultiStreamDecoderStereoStreamCountEPKNS0_34HardwareOpusMultiStreamDecoderTypeE", "hwopus service; software OpusMultiStreamDecoder", int, h_codec_HwOpusMsStereo, const void *hw) {
    int (*f)(const void *) = opus_fn("_ZN2nn5codec42GetOpusMultiStreamDecoderStereoStreamCountEPKNS0_26OpusMultiStreamDecoderTypeE"); return f(opus_soft(hw));
}
HLE_FORCE("_ZN2nn5codec35ResetHardwareOpusMultiStreamDecoderEPNS0_34HardwareOpusMultiStreamDecoderTypeE", "hwopus service; software OpusMultiStreamDecoder", void, h_codec_HwOpusMsReset, void *hw) {
    void (*f)(void *) = opus_fn("_ZN2nn5codec27ResetOpusMultiStreamDecoderEPNS0_26OpusMultiStreamDecoderTypeE"); f(opus_soft(hw));
}
HLE_FORCE("_ZN2nn5codec44DecodeOpusMultiStreamInterleavedWithHardwareEPNS0_34HardwareOpusMultiStreamDecoderTypeEPmPiPsmPKvm", "hwopus service; software OpusMultiStreamDecoder", int, h_codec_HwOpusMsDecode,
          void *hw, size_t *consumed, int *samples, int16_t *out, size_t out_size, const void *in, size_t in_size) {
    int (*f)(void *, size_t *, int *, int16_t *, size_t, const void *, size_t) = opus_fn("_ZN2nn5codec32DecodeOpusMultiStreamInterleavedEPNS0_26OpusMultiStreamDecoderTypeEPmPiPsmPKvm");
    int rc = f(opus_soft(hw), consumed, samples, out, out_size, in, in_size);
    if (rc == 0) dec_slot(hw, samples ? *samples : 0, out_size);
    return rc;
}
// The hardware's decode time of the last frame (nn::TimeSpan); the software decoder runs inline on the caller's thread, so none is reported
HLE_FORCE("_ZN2nn5codec47GetHardwareOpusMultiStreamDecoderProcessingTimeEPKNS0_34HardwareOpusMultiStreamDecoderTypeE", "hwopus service; no hardware decode time", int64_t, h_codec_HwOpusMsTime, const void *hw) {
    (void)hw; return 0;
}
