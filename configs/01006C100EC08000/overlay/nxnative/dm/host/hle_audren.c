// nn::audio AudioRenderer (audren) -- in-process rendering: use the complete renderer the game's SDK ships with, no mixer of our own.
// Newer SDKs link the renderer server side (nn::audio::server: InfoUpdater / CommandGenerator ...) and the CPU version of the DSP command processing (nn::audio::dsp::CommandListProcessor:
// ADPCM / PCM decoding, resampling, mixing, reverb / delay / biquad / limiter / compressor ...) into the application, for the "CPU rendering + manual execution" mode (AudioRendererParameter
// +0x2c renderingDevice = 1 CPU, +0x30 executionMode = 1 manual). In this mode OpenAudioRenderer goes through the in-process DFC manager (CreateAudioRendererManagerByDfc),
// RequestUpdate is parsed in-process, and rendering happens on the CPU of whichever thread calls nn::audio::ExecuteAudioRendererRendering, which then signals the game's renderer event.
// The host does three things:
//   1. Takes over GetAudioRendererWorkBufferSize / OpenAudioRenderer: switches the parameter to CPU + manual and calls the SDK original (the work buffer size follows the modified parameter);
//   2. A render thread (a guest thread started by the host): renders one frame whenever the output hands back a 5 ms buffer, so pacing follows the sound card clock;
//   3. Takes over AudioRendererImpl::ExecuteAudioRendererRendering (reached through the PLT): generates commands and runs CommandListProcessor like the original,
//      then finds the DeviceSink command in the command list (a no-op for the CPU processor) and clamps its input mix buffers (int32 holding 16-bit range) to int16 stereo for AudioOut (hle_audio.c).
// Command list format (SDK 16): header +0x04 command count, +0x08 mix buffer address, +0x10 buffer count, +0x14 samples per frame, +0x18 sample rate, commands from +0x20;
//   each command +0x00 magic 0xcafebabe, +0x04 enabled, +0x05 command ID (DeviceSink = 0x13), +0x06 size; DeviceSink +0x128 upsampler buffer, +0x130 input count, +0x134 input indices (s16).
#include "hle.h"
#include <math.h>
#include <stdatomic.h>
#include <time.h>
#include <unistd.h>

void *dm_guest_thread_spawn(void (*fn)(void *), void *arg, int prio, size_t stack_size);
void dm_guest_thread_join(void *tt);
void *dm_pcmout_open(int ch);
void dm_pcmout_close(void *k);
void dm_pcmout_start(void *k);
int dm_pcmout_append(void *k, void *b);
void *dm_pcmout_released(void *k);
void dm_pcmout_wait(void *k, int ms);

// P_SIZE: bytes of the game's AudioRendererParameter copied before the two fields are changed. SDK 16's struct is 0x38 bytes; SDK 8's (Link's Awakening) has one more word,
// its revision at +0x38: copying only 0x38 left the revision uninitialized and the SDK rejected it (CheckValidRevision, Result 0x499). The SDK reads only its own size of the copy
// P_RATE / P_SPF: the parameter's first two words, the sample rate and the samples per frame - the same offsets ar_open's geometry line reads below
// ("rate %d samples per frame %d": *(int32_t *)param, *(int32_t *)(param + 4)) and the ones capture() takes from the command list header (+0x18 / +0x14)
enum { P_RATE = 0, P_SPF = 4, P_DEVICE = 0x2c, P_MODE = 0x30, P_SIZE = 0x40, WORK_PAGE = 0x1000, FRAME_MAX = 1024, NBUF = 4, RS_T = 16, RMAX = 4, CQ = 4 };
static void *gsym(const char *n) { void *p = guest_sym(n); if (!p) die("audren: missing SDK symbol %s", n); return p; }
// Diagnostic switch DM_AUDREN_RATE=1: run a renderer whose parameter asks for less than 48 kHz at 48 kHz / 240 samples a frame (the same 5 ms block), so the
// guest's own mixer stops rate-converting its 48 kHz sources down to 32000 before it mixes them. Read once and cached, like the other switches. The test is on
// the parameter and not on the renderer index: renderer #0 (this title's 48 kHz movie path) asks 48000 already and is therefore never rewritten, and every
// renderer the switch does not rewrite keeps its own numbers. Unset, no field is touched and nothing is logged
static int rate_override(void) { static int on = -1; if (on < 0) { const char *v = getenv("DM_AUDREN_RATE"); on = v && *v && *v != '0'; } return on; }
static void cpu_manual(uint8_t *dst, const uint8_t *src) {
    memcpy(dst, src, P_SIZE); *(int32_t *)(dst + P_DEVICE) = 1; *(int32_t *)(dst + P_MODE) = 1;
    if (rate_override() && *(const int32_t *)(src + P_RATE) > 0 && *(const int32_t *)(src + P_RATE) < 48000) {
        *(int32_t *)(dst + P_RATE) = 48000; *(int32_t *)(dst + P_SPF) = 240; }
}

static size_t ar_align(size_t n, size_t a) { return (n + a - 1) & ~(a - 1); }
// The renderer service's work-buffer requirement for a parameter, through renderer revision 15: the audren:u server's own formula, recovered from the service's
// sizing code and its revision gates and checked by running that code in isolation (no firmware code runs here; an unknown revision falls back to the SDK's size).
// It is not an emulator's copy: the service's command representation is independent of the client SDK's, and the SDK's local server instead sizes its own CPU
// structures, which is what inflates the requirement when its answer is forwarded. The game sizes its allocation by this, so it has to be the service's number
static size_t ar_service_work_size(const uint8_t *p) {
    uint32_t revision = *(const uint32_t *)(p + 0x34);
    if ((revision & 0xffffff) != 0x564552) revision = *(const uint32_t *)(p + 0x38);
    if ((revision & 0xffffff) != 0x564552 || revision < 0x31564552 || revision > 0x3f564552) return 0;
    unsigned r = (revision >> 24) - 0x30;
    size_t n[11];
    for (int i = 0; i < 11; i++) {
        if (i == 8) { n[i] = p[0x20]; continue; }   // voice-drop is a byte; the following public-struct padding is not initialized
        int32_t v = ((const int32_t *)p)[i];
        if (v < 0 || v > 0x100000) return 0;   // bound arithmetic even if the caller supplied an invalid parameter
        n[i] = (size_t)v;
    }
    size_t mix = n[2], sub = n[3], voices = n[4], sinks = n[5], effects = n[6], perf = n[7], splitters = n[9], dest = n[10], mixes = sub + 1;
    size_t size = ar_align(((sinks + sub) * 0x3c0 + n[1] * 4) * (mix + 6), 64);
    size += ar_align(mix * 4, 64) + sub * 0x400 + mixes * 0x940 + ar_align(mixes * 8, 16);
    size += voices * 0x1d0 + ar_align(voices * (r >= 15 ? 0x238 : 0x220), 16) + ar_align(voices * 8, 16);
    if (r >= 2) {
        size_t graph = mixes * mixes * 4 + mixes * 12 + 2 * ar_align(mixes, 64) / 8 + ar_align(mixes * mixes, 64) / 8;
        size += ar_align(graph, 16);
        size += splitters * 0x20 + ar_align(dest * (r >= 12 ? (r >= 15 ? 0x130 : 8) : 0xe0), 16);
        if (r < 5) size += ar_align(dest * 4, 16);
    }
    size += (effects + voices * 4) * 0x20 + 0x50;
    if (r >= 12 && splitters && dest) size += ar_align(dest * (r >= 14 ? 0xe0 : 0x80), 64);
    size = ar_align(size + (r >= 9 ? effects * 0x80 : 0), 64);
    size += (sinks + sub) * 0x280 + effects * (r >= 9 ? 0x530 : 0x4b0) + sinks * 0x170 + voices * 0x100 + 0x40;
    if (perf) {
        size_t frame = (sub + voices + sinks + effects + 1) * (r >= 5 ? 0x18 : 0x10) + (r >= 5 ? 0x990 : 0x658);
        size += ar_align(frame * (perf + 1), 64) + 0xc0;
    }
    size_t commands = 0x18000;
    if (r >= 5) commands = effects * 0x540 + sub * 0x3f24 + sinks * 0x130 + dest * 0x360
        + voices * (splitters * 0x50 + (r >= 8 ? 0x284 : 0x250)) + (voices + sub + effects + sinks + 0x65) * 0x28 + 0x2c4;
    return ar_align(size + commands + 0x7e, WORK_PAGE);
}
// The game sizes its allocation by the DSP service's budget (Eden #387: RTK14's own pools were only a few hundred bytes from full, and the extra CPU-sized
// allocation this port used to ask for pushed another one out — boot returned -51 and exited). The larger CPU representation the local SDK runs is
// backend storage the host supplies at open (ar_open)
HLE_FORCE("_ZN2nn5audio30GetAudioRendererWorkBufferSizeERKNS0_22AudioRendererParameterE", "renderer work buffer: DSP service budget, with extra local CPU backend storage supplied by the host",
          size_t, h_ar_WorkSize, const uint8_t *param) {
    static size_t (*orig)(const uint8_t *); if (!orig) orig = gsym("_ZN2nn5audio30GetAudioRendererWorkBufferSizeERKNS0_22AudioRendererParameterE");
    uint8_t p[P_SIZE]; cpu_manual(p, param); size_t n = orig(p);
    size_t service = *(int32_t *)(param + P_DEVICE) == 0 ? ar_service_work_size(p) : 0;
    size_t guest_n = service ? service : n;
    { static int once; if (!once++) LOG("audren: work buffer guest %#zx, local CPU/manual renderer %#zx", guest_n, n); }
    return guest_n;
}
// ---------- rendering and output: one entry per open audio renderer ----------
// A game opens more than one renderer (Minecraft Dungeons: renderer #0, the 48 kHz / 4-voice path the host plays the intro movie through, and
// renderer #1, the game's own 64-voice mixer with a submix and three effects at 32 kHz). Each renderer is a complete one - its own SDK handle
// pair, its own host-backed work buffer, its own render thread, its own audio output and its own event - so each entry of the table carries all
// of that. The host used to drive one renderer and refuse the next one with success, which left the game's own mixer unmixed: the movie's
// renderer had sound and the game proper (music, sound effects) had none.
typedef struct { float h[3][RS_T]; int32_t buf[2 * (RS_T - 1 + FRAME_MAX)]; uint32_t pos; int ready; } resamp_t;   // a renderer's 32 kHz -> 48 kHz resampler history
typedef struct rend {
    void *h[2];                  // this renderer's AudioRendererHandle (renderer object, client state); h[0] is the AudioRendererImpl the exec takeovers receive
    void *tt;                    // this renderer's render thread (ThreadType from dm_guest_thread_spawn): Close joins it before the SDK tears the renderer down
    void *out;                   // this renderer's own host output (dm_pcmout: its own audio #N)
    _Atomic int open;            // open: its render thread loops on it; Close clears it before joining
    int ev_layout;               // the event's state byte read 1 or 2 when this renderer opened (ev_check; otherwise the check stays off)
    int logged, hist_logged;     // capture's one-time lines, once per renderer
    _Atomic uint64_t renders, frames, nonsilent;   // this renderer's own render / output counters (catch-up and the logs read them per renderer)
    uint64_t last_r;             // its render counter at its last update (catch-up: has a frame of THIS renderer been rendered since)
    uint64_t rt_sum, rt_max, rt_cnt;               // render time per frame, per renderer
    // output queue of this renderer's catch-up frames: the update thread renders one and this renderer's thread plays it in place of its next render
    int16_t cq[CQ][FRAME_MAX * 2]; int cq_n[CQ];
    _Atomic uint32_t cq_head, cq_tail;
    pthread_mutex_t cq_mu, order_mu; pthread_cond_t cq_cv;   // cq_cv: the thread signals each frame it takes off the queue (catch-up pacing); order_mu: "queued frame or a new render" against "render and queue" (frame order)
    uint64_t own_ev[32]; int own_ev_made;          // the auto-clear event the host substitutes when this renderer's own one is no longer an event
    resamp_t up;
    int dump_on; FILE *df; uint64_t dnb, dnzero, dnq;   // DM_AUDREN_DUMP, per renderer: 0 = not looked at yet, 1 = file open, -1 = off
    int raw_on; FILE *rf; uint64_t rnb, rbytes, rmax;   // DM_AUDREN_RAW (capture): the sink's input blocks before the downmix and the resample, same on/off states; rmax = its effective cap in bytes (DM_AUDREN_RAW_MAX)
    uint32_t p_rate, p_spf, p_mix, p_sub, p_voices, p_effects, p_sinks;   // the parameter this renderer was opened with (the mix dump's geometry line prints it: what the GUEST asked its DSP for)
    int inited;
} rend_t;
static rend_t g_r[RMAX];
static _Atomic int g_nr;                  // entries of the table in index order (a closed entry is reused, so a log's renderer #N does not move)
static pthread_mutex_t g_r_mu = PTHREAD_MUTEX_INITIALIZER;   // the table itself: open takes a free entry, close empties one
static int rend_of(rend_t *e) { return (int)(e - g_r); }
static void rend_init(rend_t *e) { if (e->inited) return; e->inited = 1; pthread_mutex_init(&e->cq_mu, NULL); pthread_mutex_init(&e->order_mu, NULL); pthread_cond_init(&e->cq_cv, NULL); }
// The table entry of an SDK object: AudioRendererImpl is the handle's first word (the exec takeovers receive it, or the AudioRenderSystem at +0x60 of it)
static int rend_index(void *impl) {
    int n = atomic_load(&g_nr);
    for (int k = 0; k < n; k++) if (g_r[k].h[0] == impl && atomic_load(&g_r[k].open)) return k;
    return -1;
}
// A render attributed to a renderer: by its handle; with a single renderer open, to that one (so a title whose SDK hands over another object still gets its log line)
static rend_t *rend_at(void *impl) {
    int k = rend_index(impl);
    if (k < 0) { int n = 0, only = -1; for (int j = 0; j < atomic_load(&g_nr); j++) if (atomic_load(&g_r[j].open)) { n++; only = j; } if (n == 1) k = only; }
    return k >= 0 ? &g_r[k] : NULL;
}
// The entry an SDK object belongs to, whichever of the two objects the caller hands over (AudioRendererImpl, or its AudioRenderSystem 0x60 bytes inside): with two renderers
// open the single-renderer fallback no longer answers, and the SDK's own rendering call comes through both forms depending on the SDK's version
static rend_t *rend_find(void *p) {
    rend_t *e = rend_at(p);
    if (!e) e = rend_at((uint8_t *)p + 0x60);
    if (!e) e = rend_at((uint8_t *)p - 0x60);
    return e;
}
// Diagnostic switch DM_AUDREN_RAW=<file>: the DeviceSink's input blocks as the guest's mixer produced them - BEFORE the 6 -> 2 downmix, BEFORE
// the int16 clamp and BEFORE the 32 kHz -> 48 kHz resample - as int16, interleaved, at the renderer's own rate (the first line names it).
// DM_AUDREN_DUMP records the host's finished 48 kHz blocks; read the two at the same second and a defect that is already in the guest's mix looks
// the same in both, while one the host adds (resampler, downmix, clamp) appears in the finished file only. Bounded per renderer: DM_AUDREN_RAW_MAX bytes,
// default 32 MiB (32 kHz stereo int16 = 128 KB/s, so ~256 s of sink blocks - a dialogue scene that starts late in a level fits), refused above 64 MiB
// so no run can fill the disk; then the file is closed and a line says so, which names the effective cap. A second renderer writes <file>.<N>.
// Unset, this costs one cached int per sink block
enum { RAW_MAX_DEF = 32u << 20, RAW_MAX_CAP = 64u << 20 };
static void raw_out(rend_t *e, int ri, const int32_t *const *ch, uint32_t nch, uint32_t samples, uint32_t rate) {
    if (!e || e->raw_on < 0) return;
    if (!e->raw_on) { e->raw_on = -1; const char *f = getenv("DM_AUDREN_RAW");
        if (!f || !*f) return;
        { const char *m = getenv("DM_AUDREN_RAW_MAX"); long long v = m && *m ? atoll(m) : (long long)RAW_MAX_DEF;
          if (v <= 0) v = (long long)RAW_MAX_DEF; else if (v > (long long)RAW_MAX_CAP) v = (long long)RAW_MAX_CAP; e->rmax = (uint64_t)v; }
        char path[512]; snprintf(path, sizeof path, ri > 0 ? "%s.%d" : "%s", f, ri);
        if (!(e->rf = fopen(path, "wb"))) { LOG("[RED] DM_AUDREN_RAW cannot open %s", path); return; }
        e->raw_on = 1;
        LOG("audren raw dump (renderer #%d): %s gets the sink's input blocks before the downmix, the clamp and the resample: %u channel(s) int16 interleaved, %u samples per block at %u Hz (cap %llu bytes)",
            ri, path, nch, samples, rate, (unsigned long long)e->rmax); }
    static int16_t scratch[6 * FRAME_MAX];   // one sink block at a time: capture runs under g_render_mu
    uint32_t n = 0;
    for (uint32_t s = 0; s < samples; s++) for (uint32_t j = 0; j < nch && j < 6; j++) {
        int32_t v = ch[j][s]; scratch[n++] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }
    uint64_t bytes = (uint64_t)n * 2;
    if (e->rbytes + bytes > e->rmax) { fflush(e->rf); fclose(e->rf); e->rf = NULL; e->raw_on = -1;
        LOG("audren raw dump (renderer #%d): %llu bytes reached the cap (%llu bytes): the file is closed", ri, (unsigned long long)e->rbytes, (unsigned long long)e->rmax); return; }
    fwrite(scratch, 1, (size_t)bytes, e->rf); e->rbytes += bytes;
    if (++e->rnb % 1000 == 0) { fflush(e->rf);
        LOG("audren raw dump (renderer #%d): %llu blocks, %llu bytes (%.1f s at %u Hz, %u channel(s))", ri, (unsigned long long)e->rnb, (unsigned long long)e->rbytes,
            (double)e->rbytes / ((double)nch * 2.0 * (double)rate), rate, nch); }
}
// Diagnostic switch DM_AUDREN_MIX=<prefix>: the renderer's OWN mix buffers 0..3 at the sink block DM_AUDREN_RAW records, as int32 (the mixer's int32
// holding 16-bit range), one file per buffer - <prefix>.<renderer>.b0 .. b3 - bounded by DM_AUDREN_MIX_MAX bytes each (default 8 MiB = 64 s a buffer at
// 32 kHz, refused above 64 MiB), the file closed at its cap with a line that names it. Why it exists: the sink's input blocks are already downmixed and
// clamped, so a band limit (a voice that is muddy: Minecraft Dungeons, a 32 kHz mixer whose voice carries nothing above 3.5 kHz) cannot be told apart
// between "the decode was narrowband", "an effect or a submix filtered it" and "a mix buffer the sink never reads". The buffers are indexed the way the
// DeviceSink's input indices index them (hle_audren capture: mix + index * samples), so buffer b here is the same samples at the same block number as
// the same second of the raw dump; the geometry line prints the block frames, the rate, how many mix buffers the command list declares and which of them
// the DeviceSink reads - a voice in a buffer above 3 is not covered and says so in that line
enum { MIX_MAX_DEF = 8u << 20, MIX_MAX_CAP = 64u << 20, MIX_B = 4 };
typedef struct { int on; FILE *f[MIX_B]; uint64_t bytes, cap, nb; } mixdump_t;
static mixdump_t g_mixd[RMAX + 1];   // capture() runs under g_render_mu, so one entry per renderer index is enough; the last entry is a command list of no renderer in the table
static void mix_out(int ri, const int32_t *mix, uint32_t nbuf, uint32_t samples, uint32_t rate, uint32_t nin, const int16_t *in) {
    mixdump_t *d = &g_mixd[ri >= 0 && ri < RMAX ? ri : RMAX];
    if (d->on < 0 || !mix) return;
    if (!d->on) {
        d->on = -1; const char *f = getenv("DM_AUDREN_MIX");
        if (!f || !*f) return;
        { const char *m = getenv("DM_AUDREN_MIX_MAX"); long long v = m && *m ? atoll(m) : (long long)MIX_MAX_DEF;
          if (v <= 0) v = (long long)MIX_MAX_DEF; else if (v > (long long)MIX_MAX_CAP) v = (long long)MIX_MAX_CAP; d->cap = (uint64_t)v; }
        // nbuf comes from the command list header of whichever layout was detected; an implausible one is not a reason to read past the block
        int sane = nbuf >= 1 && nbuf <= 64;
        uint32_t nb = sane && nbuf < MIX_B ? nbuf : (sane ? MIX_B : 1u);
        if (!nb) return;
        char path[512]; int opened = 0;
        for (uint32_t b = 0; b < nb; b++) {
            snprintf(path, sizeof path, "%s.%d.b%u", f, ri, b);
            if (!(d->f[b] = fopen(path, "wb"))) { LOG("[RED] audren mix dump (renderer #%d): cannot open %s", ri, path); return; }
            opened++;
        }
        if (!opened) return;
        d->on = 1; d->nb = nb;
        char ins[64]; size_t o = 0; ins[0] = 0;
        for (uint32_t j = 0; j < nin && j < 6 && o + 8 < sizeof ins; j++) o += snprintf(ins + o, sizeof ins - o, "%s%d", j ? "," : "", in[j]);
        rend_t *e = ri >= 0 && ri < RMAX ? &g_r[ri] : NULL;
        LOG("audren mix dump (renderer #%d): %s.<N>.b0..b%u gets mix buffers 0..%u of %u declared%s, int32 %u samples a block at %u Hz (%u blocks/s), int32 holding 16-bit range, cap %llu bytes a buffer; the DeviceSink reads %u input(s) [%s]",
            ri, f, nb - 1, nb - 1, nbuf, sane ? "" : " (implausible: buffer 0 only)", samples, rate, samples ? rate / samples : 0, (unsigned long long)d->cap, nin, ins[0] ? ins : "-");
        if (e && e->p_rate)
            LOG("audren mix dump (renderer #%d): the parameter the guest opened it with - %u Hz, %u samples a frame, %u mix buffer(s), %u submix(es), %u voices, %u effect(s), %u sink(s): the submix and effect counts are what this game's program path runs through",
                ri, e->p_rate, e->p_spf, e->p_mix, e->p_sub, e->p_voices, e->p_effects, e->p_sinks);
    }
    uint64_t bytes = (uint64_t)samples * 4;
    for (uint32_t b = 0; b < d->nb && b < MIX_B; b++) {
        if (!d->f[b]) continue;
        if (d->bytes + bytes > d->cap) { fflush(d->f[b]); fclose(d->f[b]); d->f[b] = NULL;
            LOG("audren mix dump (renderer #%d): buffer %u reached the cap (%llu bytes): the file is closed", ri, b, (unsigned long long)d->bytes); continue; }
        fwrite(mix + (size_t)b * samples, 4, samples, d->f[b]);
    }
    d->bytes += bytes;
}
static void cq_popped(rend_t *e) { pthread_mutex_lock(&e->cq_mu); pthread_cond_broadcast(&e->cq_cv); pthread_mutex_unlock(&e->cq_mu); }
static __thread int16_t t_frame[FRAME_MAX * 2]; static __thread int t_frame_n;   // this thread's latest frame (stereo int16): the exec takeover fills it, the render thread that called exec copies it out
static __thread rend_t *t_rend;   // the renderer whose own render thread this is: the exec takeover renders for it (the object it is handed is the SDK's, and with two renderers open only the thread knows)

typedef struct { void *ptr; uint64_t cap, size; } gbuf;       // same as the front of hle_audio.c's AudioOutBuffer
// The event ExecuteAudioRendererRendering signals after each render (the SystemEventType the game gave OpenAudioRenderer, kept at the handle's second word): FM24 Touch's was
// valid when the renderer opened (state 1) and no longer by the first render, which the host runs in manual mode, so SignalSystemEvent (state at +0x28 neither 1 nor 2) aborted
// (sdk+0x1e1390 → sdk+0x12bc10). On the Switch the service signals the game's event through its kernel handle and the game does not call ExecuteAudioRendererRendering. Such an
// event is replaced with one the host owns (auto-clear), which nothing waits on, per renderer: each entry keeps its own substitute event
// Not on SDK 10 and older (DM_SDK_OLD): OCTOPATH TRAVELER (SDK 3.5.1) passes the event at open too, but at the first render its state read 0, the host's event went over the slot, and
// the next read faulted on what the game had put there (SIGSEGV here, before the title, on every driver). FM24 Touch, which needs the check, is on SDK 16
static void ev_check(rend_t *e) {
    void **slot = (void **)e->h[1]; if (!e->ev_layout || !slot || !*slot) return;
    uint8_t st = ((const uint8_t *)*slot)[0x28]; if (st == 1 || st == 2) return;
    if (!e->own_ev_made) { Result (*cse)(void *, int, int) = gsym("_ZN2nn2os17CreateSystemEventEPNS0_15SystemEventTypeENS0_14EventClearModeEb"); Result rc = cse ? cse(e->own_ev, 1, 0) : RES_FAIL; e->own_ev_made = 1;
                 LOG("audren: renderer #%d: the renderer's event %p is no longer an event (state %d): the SDK signals one of the host's instead (%#x)", rend_of(e), *slot, st, rc); }
    *slot = e->own_ev;
}
static void render_main(void *arg) {   // one thread per renderer: arg is that renderer's entry
    rend_t *e = arg; int ri = rend_of(e);
    void (*exec)(void *, void *) = gsym("_ZN2nn5audio29ExecuteAudioRendererRenderingENS0_19AudioRendererHandleE");
    void *out = e->out = dm_pcmout_open(2);   // its own output (audio #N): its own sound-card clock, its own release signal
    int16_t (*data)[FRAME_MAX * 2] = malloc((size_t)NBUF * FRAME_MAX * 2 * sizeof(int16_t));   // this thread's own blocks (they used to be static: two threads over one set)
    if (!data) { LOG("[RED] audren: renderer #%d: cannot allocate its %d output blocks: no sound from this renderer", ri, NBUF); dm_pcmout_close(out); e->out = NULL; return; }
    gbuf bufs[NBUF]; gbuf *free_list[NBUF]; int nfree = NBUF;
    for (int i = 0; i < NBUF; i++) { bufs[i] = (gbuf){data[i], sizeof data[i], 0}; free_list[i] = &bufs[i]; }
    dm_pcmout_start(out);
    LOG("audren: renderer #%d render thread started (its own output, %d buffers in flight, paced by the output)", ri, NBUF);
    while (atomic_load(&e->open)) {
        while (!nfree) {   // wait for the output to hand a block back (silent sink / sound card, one every 5 ms); it signals each release, so the thread sleeps until then (it used to poll every 1 ms)
            gbuf *b = dm_pcmout_released(out);
            if (b) { free_list[nfree++] = b; break; }
            dm_pcmout_wait(out, 10);
            if (!atomic_load(&e->open)) break;
        }
        if (!nfree) break;
        // Queued catch-up output first, else a render of our own: decided and done under this renderer's order_mu, which its catch-up path holds while it renders and queues. Checked without it,
        // the queue looked empty while an update was rendering a catch-up frame; this thread's render then waited for that one, came out a frame later and was played first, the
        // queued frame after it: two 5 ms frames swapped. Animal Crossing: New Horizons' voices clicked at frame boundaries (all 253 jumps in 5 minutes on a 240-sample edge)
        gbuf *b = free_list[--nfree]; int got, popped = 0;
        pthread_mutex_lock(&e->order_mu);
        uint32_t h = atomic_load(&e->cq_head);
        if (h != atomic_load(&e->cq_tail)) {
            got = e->cq_n[h % CQ]; if (got) memcpy(b->ptr, e->cq[h % CQ], (size_t)got * 4);   // (copied before the slot is handed back)
            atomic_store(&e->cq_head, h + 1); popped = 1;
        } else {   // SDK: generate commands → CPU processing (output taken in the host takeover) → signal the game's renderer event
            ev_check(e); t_frame_n = 0; t_rend = e; exec(e->h[0], e->h[1]); t_rend = NULL; got = t_frame_n; if (got) memcpy(b->ptr, t_frame, (size_t)got * 4);
        }
        pthread_mutex_unlock(&e->order_mu);
        if (popped) cq_popped(e);
        int n = got ? got : 240;
        if (!got) memset(b->ptr, 0, (size_t)n * 4);
        b->size = (uint64_t)n * 4;
        // Diagnostic switch DM_AUDREN_DUMP=<file>: every block this renderer hands to its output, in play order (stereo int16, 48 kHz), with the frames that rendered
        // nothing (zero-filled here) and the queued catch-up frames counted in the log; judge clicks, gaps and clipping offline (devtools/pcm_glitches.py). A second
        // renderer writes <file>.<N>, so two renderers' blocks are never mixed in one file
        if (!e->dump_on) { const char *f = getenv("DM_AUDREN_DUMP"); e->dump_on = -1;
            if (f && *f) { char path[512]; snprintf(path, sizeof path, ri ? "%s.%d" : "%s", f, ri);
                if (!(e->df = fopen(path, "wb"))) LOG("[RED] DM_AUDREN_DUMP cannot open %s", path); else e->dump_on = 1; } }
        if (e->df) { fwrite(b->ptr, 1, (size_t)b->size, e->df); e->dnb++; e->dnzero += !got; e->dnq += popped;
                    if (e->dnb % 12000 == 0) { fflush(e->df); LOG("audren dump (renderer #%d): %llu blocks, %llu rendered nothing (zero-filled), %llu from the catch-up queue", ri, (unsigned long long)e->dnb, (unsigned long long)e->dnzero, (unsigned long long)e->dnq); } }
        if (!dm_pcmout_append(out, b)) free_list[nfree++] = b;
    }
    dm_pcmout_close(out);   // the output would otherwise keep its sound card callback or silent sink running and hold one of the AudioOut slots after the renderer closes
    e->out = NULL;
    if (e->df) { fclose(e->df); e->df = NULL; }
    free(data);
    cq_popped(e);   // an update waiting for queue space (catch-up pacing) sees this renderer's open cleared
}

// Both OpenAudioRenderer forms: CPU rendering + manual execution, then the host's render thread. With the event the game waits on it, which each render signals; without it the
// game paces its updates itself (Balatro: LÖVE's OpenAL Soft) and still needs the renderer to run every 5 ms: the form without an event used to start no render thread, so only the
// game's updates rendered (catch-up frames, which nothing played) and the game was silent.
// SDK 17.5.3's event form opens the renderer by calling the form without one through the PLT (sdk+0x1e489c, ROMANCE OF THE THREE KINGDOMS 8 REMAKE), which the loader binds to the
// hook below since that form has one (Balatro): the inner call started the render thread before the event form had created its event, and the outer call then logged a second
// renderer. The inner call (t_in_open) goes straight to the SDK with the host's copy of the parameter, as it did before the form without an event was hooked
static __thread int t_in_open;
static Result ar_open(void **handle, void *ev, const uint8_t *param, void *work, size_t sz) {
    static Result (*orig_ev)(void **, void *, const uint8_t *, void *, size_t), (*orig)(void **, const uint8_t *, void *, size_t);
    if (!orig_ev) orig_ev = gsym("_ZN2nn5audio17OpenAudioRendererEPNS0_19AudioRendererHandleEPNS_2os11SystemEventERKNS0_22AudioRendererParameterEPvm");
    if (!orig) orig = gsym("_ZN2nn5audio17OpenAudioRendererEPNS0_19AudioRendererHandleERKNS0_22AudioRendererParameterEPvm");
    if (t_in_open) return orig(handle, param, work, sz);
    uint8_t p[P_SIZE]; cpu_manual(p, param);
    LOG("audren: OpenAudioRenderer%s rate %d samples per frame %d mix buffers %d submixes %d voices %d sinks %d effects %d splitters %d (original device %d mode %d → CPU / manual) work buffer %p+%#zx",
        ev ? "" : " (no event)", *(int32_t *)param, *(int32_t *)(param + 4), *(int32_t *)(param + 8), *(int32_t *)(param + 0xc), *(int32_t *)(param + 0x10), *(int32_t *)(param + 0x14),
        *(int32_t *)(param + 0x18), *(int32_t *)(param + 0x24), *(int32_t *)(param + P_DEVICE), *(int32_t *)(param + P_MODE), work, sz);
    // The application's buffer follows the DSP service contract; the local server's larger CPU command representation is a backend cost. Keep a full-size caller buffer
    // when it fits the backend, otherwise supply the backend storage here. The nested no-event open receives this same buffer and starts no second thread.
    void *owned = NULL;
    if (*(int32_t *)(param + P_DEVICE) == 0 && work && !((uintptr_t)work & (WORK_PAGE - 1)) && sz >= WORK_PAGE && !(sz & (WORK_PAGE - 1))) {
        size_t (*size)(const uint8_t *) = gsym("_ZN2nn5audio30GetAudioRendererWorkBufferSizeERKNS0_22AudioRendererParameterE");
        size_t need = size(p);
        size_t service = ar_service_work_size(p), guest_need = service ? service : need;
        // Smaller than what the service would ask: the host supplies the difference below, so the game's buffer is simply not used
        if (sz < guest_need) LOG("[RED] audren: the game's work buffer %#zx is below the service requirement %#zx: the host backs the renderer itself", sz, guest_need);
        if (need > sz) {
            if (posix_memalign(&owned, WORK_PAGE, need)) { LOG("[RED] audren: cannot allocate local renderer work buffer %#zx", need); return RES_FAIL; }
            memset(owned, 0, need); work = owned; sz = need;
            LOG("audren: host backs local renderer work buffer %p+%#zx", work, sz);
        }
    }
    t_in_open = 1; Result r = ev ? orig_ev(handle, ev, p, work, sz) : orig(handle, p, work, sz); t_in_open = 0;
    if (r) { free(owned); LOG("[RED] audren: SDK OpenAudioRenderer failed %#x", r); return r; }
    if (owned) objmap_put(handle[0], owned);   // Close releases it only after the render thread and the SDK have finished with it
    // Append this renderer to the host's table and give it its own render thread: a game's own mixer (the second renderer) is mixed and played by the same
    // host path as the first one. A closed entry is reused, so the index in the log stays stable while the game holds the renderer
    pthread_mutex_lock(&g_r_mu);
    int ri = -1;
    for (int k = 0; k < RMAX; k++) { rend_init(&g_r[k]); if (!atomic_load(&g_r[k].open)) { ri = k; break; } }
    if (ri < 0) { pthread_mutex_unlock(&g_r_mu); LOG("[RED] audren: %d renderers are open already (the host's table): this one (%p) stays unmixed", RMAX, handle[0]); return r; }
    rend_t *e = &g_r[ri];
    e->h[0] = handle[0]; e->h[1] = handle[1];
    e->p_rate = (uint32_t)*(int32_t *)param; e->p_spf = (uint32_t)*(int32_t *)(param + 4); e->p_mix = (uint32_t)*(int32_t *)(param + 8);
    e->p_sub = (uint32_t)*(int32_t *)(param + 0xc); e->p_voices = (uint32_t)*(int32_t *)(param + 0x10);
    e->p_effects = (uint32_t)*(int32_t *)(param + 0x24); e->p_sinks = (uint32_t)*(int32_t *)(param + 0x18);
    e->logged = 0; e->hist_logged = 0; e->last_r = ~0ull; e->rt_sum = e->rt_max = e->rt_cnt = 0; e->own_ev_made = 0;
    e->dump_on = 0; e->df = NULL; e->dnb = e->dnzero = e->dnq = 0;
    if (e->rf) { fclose(e->rf); e->rf = NULL; }   // a reused entry: the renderer before it was closed and joined, so nothing writes it now
    e->raw_on = 0; e->rnb = e->rbytes = 0;
    atomic_store(&e->renders, 0); atomic_store(&e->frames, 0); atomic_store(&e->nonsilent, 0);
    atomic_store(&e->cq_head, 0); atomic_store(&e->cq_tail, 0); for (int q = 0; q < CQ; q++) e->cq_n[q] = 0;
    memset(&e->up, 0, sizeof e->up);
    { void **slot = (void **)handle[1]; uint8_t st = slot && *slot ? ((const uint8_t *)*slot)[0x28] : 0; e->ev_layout = (st == 1 || st == 2) && ev && *slot == ev && !DM_SDK_OLD(dm_sdk_major()); }
    atomic_store(&e->open, 1);
    if (ri >= atomic_load(&g_nr)) atomic_store(&g_nr, ri + 1);
    { int nuse = 0; for (int k = 0; k < RMAX; k++) nuse += atomic_load(&g_r[k].open);
      LOG("audren: renderer #%d opened in the host's table (%d open): its own work buffer, render thread, audio output and event", ri, nuse); }
    // DM_AUDREN_RATE proof, one line per renderer: what the override did to this renderer's parameter block with the guest's own numbers beside it, so a run
    // says whether the switch fired, on which renderer, and what the guest had asked for (renderer #0's line is the "kept" one)
    if (rate_override()) {
        int gr = *(const int32_t *)(param + P_RATE), hr = *(const int32_t *)(p + P_RATE);
        int gs = *(const int32_t *)(param + P_SPF);
        if (hr != gr) LOG("[dm] audren: DM_AUDREN_RATE override - renderer #%d parameter rate %d -> %d Hz, samples/frame %d -> %d (the guest asked %d Hz / %d samples a frame; the SDK is opened with the host's block)",
                          ri, gr, hr, gs, *(const int32_t *)(p + P_SPF), gr, gs);
        else LOG("[dm] audren: DM_AUDREN_RATE override - renderer #%d keeps its own parameter (rate %d Hz, samples/frame %d): only a parameter below 48000 Hz is rewritten", ri, gr, gs);
    }
    if (ri) LOG("audren: second renderer driven by a host thread and its own audio output (renderer #%d)", ri);
    e->tt = dm_guest_thread_spawn(render_main, e, 9, 0x10000);
    pthread_mutex_unlock(&g_r_mu);
    return r;
}
HLE_FORCE("_ZN2nn5audio17OpenAudioRendererEPNS0_19AudioRendererHandleEPNS_2os11SystemEventERKNS0_22AudioRendererParameterEPvm", "open the renderer (with event): CPU rendering + manual execution, the host starts a render thread",
          Result, h_ar_Open, void **handle, void *ev, const uint8_t *param, void *work, size_t sz) { return ar_open(handle, ev, param, work, sz); }
HLE_FORCE("_ZN2nn5audio17OpenAudioRendererEPNS0_19AudioRendererHandleERKNS0_22AudioRendererParameterEPvm", "open the renderer (no event): CPU rendering + manual execution, the host starts a render thread",
          Result, h_ar_Open0, void **handle, const uint8_t *param, void *work, size_t sz) { return ar_open(handle, NULL, param, work, sz); }
HLE_FORCE("_ZN2nn5audio18CloseAudioRendererENS0_19AudioRendererHandleE", "close the renderer: stop this renderer's host render thread only, then hand over to the SDK", void, h_ar_Close, void *obj, void *state) {
    static void (*orig)(void *, void *); if (!orig) orig = gsym("_ZN2nn5audio18CloseAudioRendererENS0_19AudioRendererHandleE");
    // Join the matched entry's render thread first (it checks its open flag every round and at most every 10 ms while waiting for the output): it may be inside
    // exec(), which uses the renderer the SDK is about to free. A fixed 20 ms sleep used to stand in for this, and a renderer reopened inside that window ran a
    // second thread over the first one's static buffers. A renderer the table does not hold (never opened, or refused) closes without a host thread
    pthread_mutex_lock(&g_r_mu);
    rend_t *e = NULL;
    for (int k = 0; k < atomic_load(&g_nr); k++) if (g_r[k].h[0] == obj && atomic_load(&g_r[k].open)) { e = &g_r[k]; break; }
    void *tt = NULL;
    if (e) { atomic_store(&e->open, 0); tt = e->tt; e->tt = NULL; }
    pthread_mutex_unlock(&g_r_mu);
    if (e && tt) { dm_guest_thread_join(tt); e->h[0] = NULL; e->h[1] = NULL; cq_popped(e); LOG("audren: renderer #%d closed: its render thread stopped, its output closed", rend_of(e)); }
    void *owned = objmap_del(obj);
    orig(obj, state);
    free(owned);   // the host-backed CPU work buffer (ar_open), after the render thread has joined and the SDK is done
}

// DeviceSink input mix buffers → int16 stereo. The command ID is 0x13 in SDK 16; SDK 20 inserted a command before it, making it 0x14 (written at sdk+0x233f44); SDK 8 (Link's Awakening)
//   has four fewer commands before it, making it 0x10. The layout is the same in all three: 0x148 bytes, +0x20 device name ("MainAudioOut"), +0x128 upsample buffer, +0x130 input count,
//   +0x134 input indices. render_once sets the ID by layout; when the first full command list has no command with that ID, its one 0x148-byte command with 1 to 6 inputs is the sink
//   (without this, Link's Awakening rendered every frame and played silence: the music and sound effects never reached the output, only the movies' own AudioOut did)
// SDK 6 (Fire Emblem: Three Houses, CommandListProcessor::Process at sdk+0xaaa00) lays out the command header differently: +0x04 size (s16), +0x06 command ID (s16), +0x10 enabled (u8),
//   where SDK 8–20 have +0x04 enabled (u8), +0x05 ID (u8), +0x06 size (s16); DeviceSink is ID 16 there (its case in Process is a no-op). Walked with the newer header, the first command's ID
//   was taken as its size, the second "command" had no magic and the game was silent. The first full command list decides the layout: the one whose walk finds the magic on every command
// SDK 21 (Rhythm Heaven Groove, CommandListProcessor::Process at sdk+0x24fd50) has no magic: +0x00 enabled (bit 0), +0x01 command ID (u8), +0x02 size (s16), +0x04 estimated time, +0x08 node ID,
//   and every command body sits 8 bytes earlier. DeviceSink is still ID 0x14 but 0x140 bytes (written at sdk+0x23a7b0): +0x18 device name, +0x120 upsample buffer, +0x128 input count, +0x12c input
//   indices. Walked as SDK 20, the first command's enabled / ID / size bytes read as a magic of 0x181901 and the game was silent. With no magic, that walk must stay inside the generated list
// SDK 4.4.0 (Mario Kart 8 Deluxe, GenerateDeviceSinkCommand at sdk+0x19e690) has the SDK 6 header, and its DeviceSink is ID 0xf and 0x130 bytes: +0x14 device name, +0x118 upsample buffer,
//   +0x120 input count, +0x124 input indices as bytes (s8). No 0x148-byte command, so the first full command list's one 0x130-byte command with 1 to 6 inputs is the sink (g_sink4)
static int g_sink_id = 0x13, g_hdr6, g_hdr21, g_sink4;
static int cmd_size(const uint8_t *q) { return g_hdr21 ? *(const int16_t *)(q + 2) : g_hdr6 ? *(const int16_t *)(q + 4) : *(const int16_t *)(q + 6); }
static int cmd_id(const uint8_t *q) { return g_hdr21 ? q[1] : g_hdr6 ? *(const int16_t *)(q + 6) : q[5]; }
static int cmd_on(const uint8_t *q) { return g_hdr21 ? q[0] & 1 : g_hdr6 ? q[0x10] : q[4]; }
static int cmd_ok(const uint8_t *q, const uint8_t *end) { int n = cmd_size(q); return g_hdr21 ? n >= 0x10 && q + n <= end : *(const uint32_t *)q == 0xcafebabeu && n > 0; }
static int sink_body(void) { return g_hdr21 ? -8 : 0; }   // where DeviceSink's fields sit relative to SDK 8–20
static int cmd_walks(const uint8_t *cl, uint32_t ncmd, const uint8_t *end) {
    const uint8_t *q = cl + 0x20;
    for (uint32_t i = 0; i < ncmd; i++) { if (!cmd_ok(q, end)) return 0; q += cmd_size(q); }
    return 1;
}
// A renderer at 32 kHz (DRAGON QUEST VII Reimagined: 160 samples per 5 ms frame) has its DeviceSink upsampled to the output's 48 kHz by the SDK's upsampler, which AudioRenderSystem::
//   SetUpRenderResourceSet allocates only for the DSP (SDK 19: sdk+0x21eb6c, sample rate 0x7d00 and rendering device +0x48 == 0). With the host's CPU rendering there is no
//   UpsamplerManager, and the sink's command generation (GenerateSinkCommands, sdk+0x225a80) called Allocate on null and crashed in its mutex. The takeover below answers "no upsampler"
//   for a null manager (the generator then skips the upsample command, sdk+0x225b40), and the host upsamples the stereo downmix 3:2 itself: a windowed sinc (Blackman, 16 taps, cutoff 0.9 of
//   the input's Nyquist) in three phases, evaluated 8 input samples late so every tap is known, with the last 15 samples kept across frames
HLE_FORCE("_ZN2nn5audio6server16UpsamplerManager8AllocateEv", "upsampler for a DeviceSink below 48 kHz: none with CPU rendering (no manager), the host resamples its output",
          void *, h_up_Allocate, void *mgr) {
    static void *(*orig)(void *); if (!orig) orig = gsym("_ZN2nn5audio6server16UpsamplerManager8AllocateEv");
    return mgr ? orig(mgr) : NULL;
}
static uint32_t up_3_2(resamp_t *u, const int32_t *in, uint32_t n, int32_t *out) {   // u: the history of the renderer this frame belongs to
    if (!u->ready) {
        u->ready = 1;
        for (int p = 0; p < 3; p++) {
            double sum = 0, w[RS_T];
            for (int k = 0; k < RS_T; k++) {
                double x = p / 3.0 + RS_T / 2 - 1 - k, fc = 0.9, s = x == 0 ? fc : sin(M_PI * fc * x) / (M_PI * x);
                double t = (x + RS_T / 2) / RS_T, win = 0.42 - 0.5 * cos(2 * M_PI * t) + 0.08 * cos(4 * M_PI * t);
                w[k] = s * win; sum += w[k];
            }
            for (int k = 0; k < RS_T; k++) u->h[p][k] = (float)(w[k] / sum);
        }
    }
    memcpy(u->buf + 2 * (RS_T - 1), in, (size_t)n * 8);   // the frame after the last RS_T - 1 samples of the one before (copied first: out may be in)
    uint32_t m = 0;
    for (; u->pos < 3 * n; u->pos += 2, m++) {   // pos: the next output's position in thirds of an input sample, from the frame start
        const int32_t *x = u->buf + 2 * (u->pos / 3); const float *c = u->h[u->pos % 3]; float l = 0, r = 0;
        for (int k = 0; k < RS_T; k++) { l += c[k] * (float)x[2 * k]; r += c[k] * (float)x[2 * k + 1]; }
        out[2 * m] = (int32_t)lrintf(l); out[2 * m + 1] = (int32_t)lrintf(r);
    }
    u->pos -= 3 * n;
    memmove(u->buf, u->buf + 2 * n, (RS_T - 1) * 8);
    return m;
}
static int capture(const uint8_t *cl, size_t len, int16_t *dst, rend_t *e) {   // e: the renderer this command list belongs to (NULL: not in the table)
    int ri = e ? rend_of(e) : -1;
    static int logged0, hist0; static _Atomic uint64_t frames0, nonsilent0; static resamp_t up0;   // the fallback for a renderer the table does not know
    int *plogged = e ? &e->logged : &logged0, *phist = e ? &e->hist_logged : &hist0;
    _Atomic uint64_t *pframes = e ? &e->frames : &frames0, *pnonsilent = e ? &e->nonsilent : &nonsilent0;
    resamp_t *pup = e ? &e->up : &up0;
    uint32_t ncmd = *(const uint32_t *)(cl + 4), samples = *(const uint32_t *)(cl + 0x14), rate = *(const uint32_t *)(cl + 0x18), nbuf = *(const uint32_t *)(cl + 0x10);
    const int32_t *mix = *(const int32_t *const *)(cl + 8); const uint8_t *cend = cl + len;
    static int layout_done;   // the command header layout is the SDK's, not a renderer's: the first full command list decides it for all of them
    if (!layout_done && ncmd) {   // first command list: the header layout (SDK 21's first lists have 4 commands or fewer, which the old layout would report as malformed)
        layout_done = 1;
        if (!cmd_walks(cl, ncmd, cend)) { g_hdr6 = 1; if (cmd_walks(cl, ncmd, cend)) { g_sink_id = 0x10; LOG("audren: command headers in the SDK 6 layout (+4 size, +6 command ID, +0x10 enabled), DeviceSink is ID 0x10"); } else g_hdr6 = 0; }
        if (!g_hdr6 && !cmd_walks(cl, ncmd, cend)) { g_hdr21 = 1; if (cmd_walks(cl, ncmd, cend)) LOG("audren: command headers in the SDK 21 layout (no magic: +0 enabled, +1 command ID, +2 size), DeviceSink 0x140 bytes"); else g_hdr21 = 0; }
    }
    if (!*phist && ncmd > 4) {   // first full command list of this renderer: command ID histogram and the sink ID check
        *phist = 1;
        int hist[64] = {0}, cand = -1, ncand = 0, cand4 = -1, ncand4 = 0, sink_sz = 0x148 + sink_body(); const uint8_t *q = cl + 0x20; char line[512]; size_t o = 0;
        for (uint32_t i = 0; i < ncmd && cmd_ok(q, cend); i++) {
            int sz = cmd_size(q); hist[cmd_id(q) & 63]++;
            if (sz == sink_sz && *(const uint32_t *)(q + 0x130 + sink_body()) - 1 < 6) { cand = cmd_id(q); ncand++; }
            if (g_hdr6 && sz == 0x130 && *(const uint32_t *)(q + 0x120) - 1 < 6) { cand4 = cmd_id(q); ncand4++; }
            q += sz;
        }
        for (int k = 0; k < 64; k++) if (hist[k]) o += snprintf(line + o, sizeof line - o, " %d×%d", k, hist[k]);
        LOG("audren: renderer #%d: first-frame commands %u, by command ID: %s", ri, ncmd, line);
        if (!hist[g_sink_id & 63] && ncand == 1) { LOG("audren: renderer #%d: no command with ID %#x in the command list; the only 0x148-byte command is ID %#x, taking it as DeviceSink", ri, g_sink_id, cand); g_sink_id = cand; }
        else if (!hist[g_sink_id & 63] && !ncand && ncand4 == 1) { LOG("audren: renderer #%d: no command with ID %#x in the command list; the only 0x130-byte command is ID %#x, taking it as the SDK 4 DeviceSink", ri, g_sink_id, cand4); g_sink_id = cand4; g_sink4 = 1; }
        else if (!hist[g_sink_id & 63]) LOG("[RED] audren: renderer #%d: no DeviceSink (ID %#x) in the command list, %d commands of %#x bytes: this renderer has no sound", ri, g_sink_id, ncand, sink_sz);
    }
    const uint8_t *c = cl + 0x20;
    for (uint32_t i = 0; i < ncmd; i++) {
        int size = cmd_size(c);
        if (!cmd_ok(c, cend)) { if (!(*plogged)++) LOG("[RED] audren: renderer #%d: command %u in the command list is malformed (first word %#x size %d)", ri, i, *(const uint32_t *)c, size); return 0; }
        if (cmd_id(c) == g_sink_id && cmd_on(c)) {
            const uint8_t *b = c + sink_body();
            uint32_t nin = *(const uint32_t *)(b + (g_sink4 ? 0x120 : 0x130)); int16_t in[6];
            for (uint32_t j = 0; j < 6; j++) in[j] = g_sink4 ? ((const int8_t *)(b + 0x124))[j] : ((const int16_t *)(b + 0x134))[j];
            const int32_t *up = *(const int32_t *const *)(b + (g_sink4 ? 0x118 : 0x128));
            if (!(*plogged)++) LOG("audren: renderer #%d: DeviceSink inputs %u (%d %d …) rate %u samples per frame %u mix buffer %p upsample buffer %p%s", ri, nin, nin ? in[0] : -1, nin > 1 ? in[1] : -1, rate, samples, (void *)mix, (void *)up,
                               rate == 32000 ? " (32 kHz: resampled to 48 kHz on the host)" : "");
            if (!nin || samples > (rate == 48000 ? FRAME_MAX : FRAME_MAX * 2 / 3 - 1)) return 0;
            if (rate != 48000 && rate != 32000) { static int once; if (!once++) LOG("[RED] audren: renderer sample rate %u (the SDK takes 32000 or 48000): no sound", rate); return 0; }
            // Input buffers: the mix buffers the DeviceSink inputs name, at the renderer's rate (with CPU rendering the SDK makes no upsampler, below)
            const int32_t *ch[6]; uint32_t k = nin > 6 ? 6 : nin;
            for (uint32_t j = 0; j < k; j++) ch[j] = mix + (size_t)in[j] * samples;
            raw_out(e, ri, ch, k, samples, rate);   // DM_AUDREN_RAW: the guest's own block, before anything the host does to it
            mix_out(ri, mix, nbuf, samples, rate, nin, in);   // DM_AUDREN_MIX: the renderer's own mix buffers 0..3, same block, before the sink reads them
            // Channel order front-left front-right center LFE back-left back-right; 6 → 2 with the system default downmix coefficients (front 1.0, center 0.707, LFE 0.251, back 0.707, Q15)
            enum { CF = 32768, CC = 23167, CL = 8224, CB = 23167 };
            static int32_t st[FRAME_MAX * 2];   // the stereo downmix before clamping (capture runs under g_render_mu)
            for (uint32_t s = 0; s < samples; s++) {
                int32_t l, r;
                if (k >= 6) { int64_t c = (int64_t)ch[2][s] * CC + (int64_t)ch[3][s] * CL;
                              l = (int32_t)(((int64_t)ch[0][s] * CF + c + (int64_t)ch[4][s] * CB) >> 15); r = (int32_t)(((int64_t)ch[1][s] * CF + c + (int64_t)ch[5][s] * CB) >> 15); }
                else { l = ch[0][s]; r = k > 1 ? ch[1][s] : l; }
                st[2 * s] = l; st[2 * s + 1] = r;
            }
            uint32_t nout = rate == 48000 ? samples : up_3_2(pup, st, samples, st);
            uint64_t loud = 0;
            for (uint32_t s = 0; s < 2 * nout; s++) {
                int32_t v = st[s]; v = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
                dst[s] = (int16_t)v; loud |= (uint64_t)v;
            }
            atomic_fetch_add(pframes, 1); if (loud) atomic_fetch_add(pnonsilent, 1);
            uint64_t f = atomic_load(pframes); if (f == 200 || f % 12000 == 0) LOG("audren: renderer #%d rendered %llu frames, %llu of them not silent", ri, (unsigned long long)f, (unsigned long long)atomic_load(pnonsilent));
            return (int)nout;
        }
        c += size;
    }
    return 0;
}
// Render one frame (generate commands + CPU processing); dst = output (stereo int16, *nout samples). The two callers (render thread, catch-up) are serialized by a host lock: they share one command buffer
static pthread_mutex_t g_render_mu = PTHREAD_MUTEX_INITIALIZER;
static _Atomic uint64_t g_updates, g_renders, g_catchups;
// SDK 20's AudioRenderSystem (The Legend of Zelda: Breath of the Wild 1.9.0) has another layout: the member functions for mode / device / command buffer are inlined (sdk+0x22a70c ExecuteAudioRendererRendering:
//   +0x48 rendering device and +0x4c execution mode, both must be 1; +0xf8 / +0x100 command buffer start / length), GenerateCommand takes a Span<std::byte> and returns a Span (x0 start, x1 length: the generated command list),
//   and the mutex UpdateImpl holds is at +0x2d0 (+0x1f0 in SDK 16). The layout is recognized by the presence of the Span version of GenerateCommand
typedef struct { uint8_t *p; size_t n; } span_t;
// The update lock before SDK 19 is the one AudioRenderSystem::Update takes at its start, read off the SDK's own code: nn::os::LockMutex(MutexType*) at +0x1f8 in SDK 3.5.1 (OCTOPATH TRAVELER), +0x1d0 in SDK 4.4.0 (Mario Kart 8 Deluxe)
//   and at +0x1d8 in SDK 6.4–8.2, SdkMutexType::Lock at +0x1d8 in SDK 10.4–11.4, +0x1f0 in 13.3–16.2, +0x1f8 in 17.5 (the sdk builds of 24 games on hand; 19 and 20 inline it).
//   The SDK 16 layout (SdkMutexType at +0x1f0) taken for all of them wrote a lock word into another field and excluded nothing. The prologue copies `this`, adds the offset into a register
//   and moves it to x0 before the first bl, a PLT stub whose GOT slot the loader bound to one of the two functions; anything else keeps the SDK 16 layout
static void *plt_target(const uint32_t *pc) {   // adrp x16, page; ldr x17, [x16, #off]; …; br x17 → the function the GOT slot holds; else the address itself
    uint32_t a = pc[0], l = pc[1];
    if ((a & 0x9f00001fu) != 0x90000010u || (l & 0xffc003ffu) != 0xf9400211u) return (void *)pc;
    int64_t imm = (int64_t)((uint64_t)((((a >> 5) & 0x7ffff) << 2) | ((a >> 29) & 3)) << 43) >> 31;   // immhi:immlo, sign-extended, × 4 KB
    uint64_t page = ((uint64_t)pc & ~0xfffull) + (uint64_t)imm;
    return *(void **)(page + ((l >> 10) & 0xfff) * 8);
}
static int update_lock(size_t *off, int *os_mutex) {
    const uint32_t *f = guest_sym("_ZN2nn5audio6server17AudioRenderSystem6UpdateEPvmS3_mPKvm");
    void *lock_mutex = guest_sym("_ZN2nn2os9LockMutexEPNS0_9MutexTypeE"), *sdk_lock = guest_sym("_ZN2nn2os12SdkMutexType4LockEv");
    if (!f) return 0;
    uint32_t self = 1u << 0; int64_t add[32]; for (int r = 0; r < 32; r++) add[r] = -1;
    int64_t x0 = -1;
    for (int i = 0; i < 24; i++) {
        uint32_t w = f[i]; int rd = w & 31, rn = (w >> 5) & 31, rm = (w >> 16) & 31;
        if ((w & 0xffe0ffe0u) == 0xaa0003e0u) {   // mov xd, xm
            if (self >> rm & 1) self |= 1u << rd;
            if (rd == 0) x0 = add[rm];
            else add[rd] = add[rm];
        } else if ((w & 0xffc00000u) == 0x91000000u && rn != 31 && (self >> rn & 1)) {   // add xd, x<this>, #imm12
            add[rd] = (w >> 10) & 0xfff; if (rd == 0) x0 = add[rd];
        } else if ((w & 0xfc000000u) == 0x94000000u) {   // the first bl
            void *t = plt_target(f + i + (int32_t)(w << 6) / 64);
            if (x0 < 0 || !t || (t != lock_mutex && t != sdk_lock)) return 0;
            *off = (size_t)x0; *os_mutex = t == lock_mutex; return 1;
        }
    }
    return 0;
}
static Result render_once(uint8_t *sys, int16_t *dst, int *nout, rend_t *e) {   // e: the renderer this AudioRenderSystem belongs to (NULL: not in the table)
    int ri = e ? rend_of(e) : -1;
    static int (*mode)(void *), (*device)(void *); static uint8_t *(*cbuf)(void *); static size_t (*cbsz)(void *), (*gen)(void *, void *, size_t);
    static span_t (*gen20)(void *, void *, size_t); static size_t mu_off;
    static void (*tmax)(void *, uint32_t), (*setup)(void *, const void *, size_t), (*process)(void *), (*lock)(void *), (*unlock)(void *);
    if (!process) {
        gen20 = guest_sym("_ZN2nn5audio6server17AudioRenderSystem15GenerateCommandENS_4SpanISt4byteEE");
        if (!gen20) {
            mode = gsym("_ZNK2nn5audio6server17AudioRenderSystem16GetExecutionModeEv"); device = gsym("_ZNK2nn5audio6server17AudioRenderSystem18GetRenderingDeviceEv");
            cbuf = gsym("_ZNK2nn5audio6server17AudioRenderSystem26GetCommandBufferWorkBufferEv"); cbsz = gsym("_ZNK2nn5audio6server17AudioRenderSystem30GetCommandBufferWorkBufferSizeEv");
            gen = gsym("_ZN2nn5audio6server17AudioRenderSystem15GenerateCommandEPvm");
        }
        mu_off = gen20 ? 0x2d0 : 0x1f0; g_sink_id = gen20 ? 0x14 : 0x13;
        int os_mutex = 0;
        // SdkMutexType is looked up only when the SDK uses it: SDK 3.5.1 has none (OCTOPATH TRAVELER: LockMutex at +0x1f8)
        if (!gen20 && update_lock(&mu_off, &os_mutex) && os_mutex) { lock = gsym("_ZN2nn2os9LockMutexEPNS0_9MutexTypeE"); unlock = gsym("_ZN2nn2os11UnlockMutexEPNS0_9MutexTypeE"); }
        else { lock = gsym("_ZN2nn2os12SdkMutexType4LockEv"); unlock = gsym("_ZN2nn2os12SdkMutexType6UnlockEv"); }
        LOG("audren: AudioRenderSystem in the SDK %s layout (update lock %s at +%#zx)", gen20 ? "20" : "16", os_mutex ? "nn::os::MutexType" : "SdkMutexType", mu_off);
        tmax = gsym("_ZN2nn5audio3dsp20CommandListProcessor17SetProcessTimeMaxEj"); setup = gsym("_ZN2nn5audio3dsp20CommandListProcessor5SetupEPKvm");
        process = gsym("_ZN2nn5audio3dsp20CommandListProcessor7ProcessEv");
    }
    int md = gen20 ? *(int32_t *)(sys + 0x4c) : mode(sys), dv = gen20 ? *(int32_t *)(sys + 0x48) : device(sys);
    if (md != 1 || dv != 1) return 0x40299;   // same as the original: manual rendering needs CPU + manual mode
    pthread_mutex_lock(&g_render_mu);
    uint64_t t0 = now_ns();
    // Command generation must exclude the game thread's RequestUpdate (AudioRenderSystem::Update, which holds the mutex at mu_off): the original system thread (SendCommandToDsp) generates under the same lock. Processing (the CPU DSP) stays outside the lock, as in the original.
    uint8_t *cl; size_t n;
    lock(sys + mu_off);
    if (gen20) { span_t sp = gen20(sys, *(uint8_t **)(sys + 0xf8), *(size_t *)(sys + 0x100)); cl = sp.p; n = sp.n; }
    else { cl = cbuf(sys); n = gen(sys, cl, cbsz(sys)); }
    unlock(sys + mu_off);
    atomic_fetch_add(&g_renders, 1); if (e) atomic_fetch_add(&e->renders, 1);
    uint64_t proc[16] __attribute__((aligned(16))) = {0};   // CommandListProcessor (0x58 bytes; 0x60 in SDK 21, whose Process reads +0x58)
    tmax(proc, 0xffffffffu); setup(proc, cl, n); process(proc);
    if (dst) *nout = capture(cl, n, dst, e);
    // render time per frame (budget: 5 ms per frame), per renderer: mean / max every 2000 frames
    uint64_t d = now_ns() - t0;
    if (e) {
        e->rt_sum += d; if (d > e->rt_max) e->rt_max = d;
        if (++e->rt_cnt == 2000) { LOG("audren: renderer #%d render time mean %.2f ms / max %.2f ms (5 ms budget per frame, last 2000 frames); catch-up renders so far %llu", ri, e->rt_sum / 2000 / 1e6, e->rt_max / 1e6, (unsigned long long)atomic_load(&g_catchups)); e->rt_sum = e->rt_max = e->rt_cnt = 0; }
    }
    pthread_mutex_unlock(&g_render_mu);
    return RES_OK;
}
HLE_FORCE("_ZN2nn5audio6server24AudioRendererManagerImpl17AudioRendererImpl29ExecuteAudioRendererRenderingEv", "render one frame manually: SDK generates commands + CPU processing, the host takes the DeviceSink output",
          Result, h_ar_ImplExec, uint8_t *impl) { return render_once(impl + 0x60, t_frame, &t_frame_n, t_rend ? t_rend : rend_find(impl)); }   // the AudioRenderSystem sits at +0x60 inside AudioRendererImpl; t_frame: this thread's own frame
// SDK 20 (The Legend of Zelda: Breath of the Wild 1.9.0): the public ExecuteAudioRendererRendering (sdk+0x221e90) calls the AudioRendererImpl version through the vtable (sdk+0x22ca88, just x0 += 0x60 and a jump through the PLT to here),
// so the takeover above is never reached. The original generates commands here without the update lock; with the render thread on the original and the game thread's RequestUpdate rendering catch-up frames ("nothing rendered since the last update"),
// both sides wrote the same command buffer at once and CommandListProcessor::Process sometimes read a half-written command list and crashed (once at 60 s and once at 134 s in the shrine). Taken over here, so rendering goes through the host's locked render as well
HLE_FORCE("_ZN2nn5audio6server17AudioRenderSystem29ExecuteAudioRendererRenderingEv", "render one frame manually (SDK 20, reached through the PLT): same as above, through the host's locked rendering",
          Result, h_ars_Exec, uint8_t *sys) { return render_once(sys, t_frame, &t_frame_n, t_rend ? t_rend : rend_find(sys)); }

// At least one rendered frame between two RequestUpdates. An effect's "needs initialization" is set only by the update in which the game flags it as new (e.g. LightLimiterInfo::Update: isNew → parameter status 0);
// the next update overwrites it with the game's value; if no commands were generated in between, the DSP never receives the initialization and ApplyLightLimiterEffect later reads a null pointer. The real renderer produces a frame every 5 ms on its own
// and the game waits on the renderer event, so normally it is one update per frame; but at start-up the game updates twice in a row (0.04 ms apart), and with real audio output the sound card opens slowly and the first frame comes late, leaving no frame in between.
// Here, when nothing has been rendered since the last update, one catch-up frame is rendered on the current thread first; its output is queued and played by the render thread in place of its next render.
// Catch-up frames keep real time: when the queue is full the update waits for the render thread to play one (at most 50 ms). Square Enix's sound driver (DRAGON QUEST XI S,
// SQEX::Sd::Driver::Core::CoreAudioOut, main+0x442c5c0) refills its voices in a loop: append a wave buffer, RequestUpdate, take the next released buffer, and it waits on the renderer
// event only when none is released. Every update there renders a catch-up frame, which releases the buffer just appended, so the loop never waits: discarding catch-up output when the
// queue was full ran it at 11,000 updates a second on one core, the game's sound about 50 times faster than the output. Waiting keeps the queue full instead: the render thread then
// only plays queued frames, and the driver's own updates render every frame. A queued frame does not signal the renderer event: the SDK signals it in each render, and a game woken by a
// queued frame updated with nothing rendered since, which rendered the next catch-up frame, and so on (Big Brain Academy: Brain vs. Brain, one catch-up per update instead of 37 a run)
HLE_FORCE("_ZN2nn5audio6server17AudioRenderSystem6UpdateEPvmS3_mPKvm", "renderer update: if nothing was rendered since the last update, render a catch-up frame first (so effects get initialized), then hand over to the SDK",
          Result, h_ars_Update, uint8_t *sys, void *o, size_t on, void *p, size_t pn, const void *in, size_t inn) {
    static Result (*orig)(void *, void *, size_t, void *, size_t, const void *, size_t); if (!orig) orig = gsym("_ZN2nn5audio6server17AudioRenderSystem6UpdateEPvmS3_mPKvm");
    rend_t *re = rend_find(sys); int ri = re ? rend_of(re) : -1;   // the renderer whose update this is: its own queue, counters and render thread
    uint64_t last_r = re ? re->last_r : ~0ull;
    static _Atomic uint64_t last_u_ns; static _Atomic int ntr;
    const char *tre = getenv("DM_AUDREN_TRACE"); int tr = tre != NULL;   // (live: a DM_CTL env line)
    uint64_t un = now_ns(), gap = un - atomic_exchange(&last_u_ns, un);
    uint64_t u = atomic_fetch_add(&g_updates, 1) + 1, r = re ? atomic_load(&re->renders) : 0;
    // DM_AUDREN_CATCHUP_FRAMES=n (profile): catch-up frames only while fewer than n frames have been rendered (the start-up case above), none after. Fire Emblem: Three Houses
    // (KTGL) updates twice per renderer event, 0.05-0.4 ms apart, so every second update rendered a catch-up frame (55 a second): its voices stream from looping buffers
    // that the game refills once per renderer event, which a catch-up frame does not signal, so the extra frames ran the play position past the refill and replayed the
    // buffer's previous 20 ms: 45% of the output blocks were copies of the block 4 frames earlier, heard as a buzz or stutter in music and voices
    static long long cu_max = -2; if (cu_max == -2) { const char *e = getenv("DM_AUDREN_CATCHUP_FRAMES"); cu_max = e && *e ? atoll(e) : -1; if (cu_max >= 0) LOG("audren: catch-up frames only in the first %lld rendered frames (DM_AUDREN_CATCHUP_FRAMES)", cu_max); }
    if (re && last_r != ~0ull && r == last_r && (cu_max < 0 || r < (uint64_t)cu_max)) {
        uint64_t c = atomic_fetch_add(&g_catchups, 1) + 1;
        if (c <= 3) LOG("audren: renderer #%d: no frame rendered before update %llu, rendering a catch-up frame first (%llu so far)", ri, (unsigned long long)u, (unsigned long long)c);
        // DM_AUDREN_TRACE: the next 300 catch-ups with the calling thread, the time since the previous update and the frames queued ahead: a late sound thread that then updates
        // twice in a burst (gap above 5 ms, then under 1 ms) is a scheduling problem; updates evenly about 6-7 ms apart are the game's own pace
        if (tr && atomic_fetch_add(&ntr, 1) < 300) LOG("audren: renderer #%d catch-up at update %llu on thread %#lx, %.2f ms after the previous update, %u frames queued", ri, (unsigned long long)u,
            (unsigned long)pthread_self(), gap / 1e6, atomic_load(&re->cq_tail) - atomic_load(&re->cq_head));
        uint32_t t = atomic_load(&re->cq_tail);
        if (t - atomic_load(&re->cq_head) >= CQ) {   // queue full: wait for this renderer's thread to play one (every 5 ms), so catch-up frames keep real time; at most 50 ms (an output that stopped)
            struct timespec dl; clock_gettime(CLOCK_REALTIME, &dl); dl.tv_nsec += 50000000; if (dl.tv_nsec >= 1000000000) { dl.tv_sec++; dl.tv_nsec -= 1000000000; }
            pthread_mutex_lock(&re->cq_mu);
            while (atomic_load(&re->open) && t - atomic_load(&re->cq_head) >= CQ && !pthread_cond_timedwait(&re->cq_cv, &re->cq_mu, &dl)) {}
            pthread_mutex_unlock(&re->cq_mu);
        }
        pthread_mutex_lock(&re->order_mu);   // render and queue as one step against the render thread's choice (render_main); a frame the render thread finished meanwhile counts
        if (atomic_load(&re->renders) == last_r) {
            if (t - atomic_load(&re->cq_head) < CQ) { render_once(sys, re->cq[t % CQ], &re->cq_n[t % CQ], re); atomic_store(&re->cq_tail, t + 1); }
            else render_once(sys, NULL, NULL, re);   // still full (the output stopped): render anyway, output discarded
        }
        pthread_mutex_unlock(&re->order_mu);
    }
    if (tr && u < 200) LOG("audren update #%llu (renderer #%d) t=%.3f ms, %llu frames rendered since the last update", (unsigned long long)u, ri, now_ns() / 1e6, (unsigned long long)((re ? atomic_load(&re->renders) : 0) - (last_r == ~0ull ? 0 : last_r)));
    Result res = orig(sys, o, on, p, pn, in, inn);
    if (re) re->last_r = atomic_load(&re->renders);
    return res;
}

// Output device: one built-in speaker, stereo (the audio device service still goes through IPC; the host answers directly)
enum { DEVNAME = 0x100 };
static void out_devname(char *out) { memset(out, 0, DEVNAME); strlcpy(out, "AudioBuiltInSpeakerOutput", DEVNAME); }
HLE_FORCE("_ZN2nn5audio25ListAudioOutputDeviceNameEPNS0_15AudioDeviceNameEi", "output device list: 1 built-in speaker", int, h_ad_List, char *names, int n) { if (n <= 0 || !names) return 0; out_devname(names); return 1; }
HLE_FORCE("_ZN2nn5audio30GetActiveAudioOutputDeviceNameEPNS0_15AudioDeviceNameE", "active output device: built-in speaker", void, h_ad_Active, char *name) { out_devname(name); }
// The SDK 12 names (Engage): the same service, the same answers
HLE_FORCE("_ZN2nn5audio19ListAudioDeviceNameEPNS0_15AudioDeviceNameEi", "output device list (SDK 12 name): 1 built-in speaker", int, h_ad_List12, char *names, int n) { return h_ad_List(names, n); }
HLE_FORCE("_ZN2nn5audio24GetActiveAudioDeviceNameEPNS0_15AudioDeviceNameE", "active output device (SDK 12 name): built-in speaker", void, h_ad_Active12, char *name) { out_devname(name); }
HLE_FORCE("_ZN2nn5audio41GetActiveAudioDeviceChannelCountForOutputEv", "output channel count: 2", int, h_ad_Channels, void) { return 2; }
// Device volume: kept and read back (DRAGON QUEST VII Reimagined reads it at boot, main+0xee8edc), not applied: the host's output has the system's own volume
static _Atomic float g_dev_vol = 1.0f;
HLE_FORCE("_ZN2nn5audio26SetAudioDeviceOutputVolumeEPKNS0_15AudioDeviceNameEf", "device volume; kept for the getter, not applied by the host", void, h_ad_SetVol, const char *name, float v) { (void)name; atomic_store(&g_dev_vol, v); }
HLE_FORCE("_ZN2nn5audio26GetAudioDeviceOutputVolumeEPKNS0_15AudioDeviceNameE", "device volume: what the game last set (1.0 at start)", float, h_ad_GetVol, const char *name) { (void)name; return atomic_load(&g_dev_vol); }
HLE_FORCE("_ZN2nn5audio39AcquireAudioDeviceNotificationForOutputEPNS_2os11SystemEventE", "output device change notification: bound, never signaled", void, h_ad_Notify, void *ev) { hle_bind_system_event(ev, 0); }
// SDK 7 names of the two above (Super Mario Odyssey): the device-switch event and the active channel count
HLE_FORCE("_ZN2nn5audio36AcquireAudioDeviceSwitchNotificationEPNS_2os11SystemEventE", "output device switch notification (SDK 7 name): bound, never signaled", void, h_ad_Notify7, void *ev) { hle_bind_system_event(ev, 0); }
HLE_FORCE("_ZN2nn5audio21GetActiveChannelCountEv", "output channel count (SDK 7 name): 2", int, h_ad_Channels7, void) { return 2; }
