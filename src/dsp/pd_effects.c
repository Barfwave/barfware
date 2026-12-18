/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* More effects for the rack (pd_effects.h). Q15, no floating point, no 64-bit multiplies; every product is kept
 * below 2^31 by clamping what goes into it (the notes give the bounds). */
#include "pd_effects.h"
#include "pd_osc.h"

#define LIM 65535                       /* what a stage takes in: +-2.0 */

static inline int32_t lim(int32_t x) { return pd_clamp(x, -LIM, LIM); }

/* tanh-like: unity slope at 0, 1.0 from 1.5 on (t - 4/27 t^3), |x| any */
static int32_t soft(int32_t x)
{
    int32_t t = pd_clamp(x, -49152, 49152), h = t >> 1;
    int32_t t3 = ((((h * h) >> 13) * h) >> 14);          /* h^2 < 2^30; (t^2 >> 15) * h < 2^31 */
    return t - ((t3 * 4855) >> 15);
}

static uint32_t rng_next(uint32_t *s)
{
    uint32_t x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return *s = x;
}

/* a delay line of int16, size a power of two; read d (Q8 samples) behind the write index w, interpolated */
static inline int32_t tap(const int16_t *b, uint32_t mask, uint32_t w, uint32_t d_q8)
{
    uint32_t r = (w << 8) - d_q8, i = (r >> 8) & mask;
    int32_t a = b[i], c = b[(i + 1u) & mask];
    return a + (((c - a) * (int32_t)(r & 255u)) >> 8);
}

/* a rate parameter as a phase increment a sample (pd_effects.h) */
static uint32_t rate_inc(int32_t v) { return pd_lut32(PD_LFO_INC, pd_clamp(v, 0, PD_PARAM_MAX)); }

/* ----------------------------------------------------------------- fuzz --- */

static const char *const FUZZ_NAMES[PD_FUZZ_PARAMS] = { "Fuzz", "Bias" };

typedef struct {
    int32_t gain, xmax;         /* Q8: 4x .. 1024x; the input that still fits gain * x in 32 bits */
    int32_t bias, neg;          /* Q15 */
    int32_t x1, y1;             /* the DC blocker */
} fuzz_t;

static void fuzz_set(void *st, unsigned id, int32_t v)
{
    fuzz_t *f = st;
    v = pd_clamp(v, 0, PD_PARAM_MAX);
    if (id == PD_FUZZ_FUZZ) {                               /* 4x * 2^(8 v): +12 .. +60 dB */
        uint32_t e = (uint32_t)v * 8u, oct = e / 32767u, fr = e % 32767u * 2u, base = (4u << 8) << oct;
        f->gain = (int32_t)(base + (((base >> 8) * fr) >> 8));   /* 2^frac ~ 1 + frac (fr Q16) */
        f->xmax = 0x7FFFFFFF / f->gain;
    } else if (id == PD_FUZZ_BIAS) {
        f->bias = (v * 19661) >> 15;                        /* 0 .. 0.6 */
        f->neg = 32767 - ((f->bias * 26214) >> 15);         /* the negative limit: 1 .. 0.52 */
    }
}

static void fuzz_reset(void *st) { ((fuzz_t *)st)->x1 = ((fuzz_t *)st)->y1 = 0; }

static void fuzz_init(void *st, void *mem, uint32_t sr)
{
    (void)mem;
    (void)sr;
    fuzz_set(st, PD_FUZZ_FUZZ, 16000);
    fuzz_set(st, PD_FUZZ_BIAS, 6000);
}

static void fuzz_process(void *st, const pd_sample *in, pd_sample *out, unsigned frames)
{
    fuzz_t *f = st;
    int32_t x1 = f->x1, y1 = f->y1, g = f->gain, b = f->bias, neg = -f->neg, xm = f->xmax;
    for (unsigned i = 0; i < frames; i++) {
        int32_t y = pd_clamp(((pd_clamp(in[i], -xm, xm) * g) >> 8) + b, neg, 32767);
        int32_t o = y - x1 + ((y1 * 32735) >> 15);          /* DC blocker, 0.999 */
        x1 = y;
        y1 = lim(o);
        out[i] = (y1 * 3277) >> 15;                         /* 0.1: about level with the dry at -8 dBFS peaks */
    }
    f->x1 = x1;
    f->y1 = y1;
}

const PendelDSP PD_FX_FUZZ = {
    "Fuzz", sizeof(fuzz_t), NULL, PD_FUZZ_PARAMS, FUZZ_NAMES,
    fuzz_init, fuzz_process, fuzz_reset, fuzz_set,
};

/* ------------------------------------------------------------- auto-wah --- */

static const char *const WAH_NAMES[PD_WAH_PARAMS] = { "Sensitivity", "Resonance" };

typedef struct {
    int32_t sens, damp;         /* Q15 */
    int32_t env, low, band;
} wah_t;

static void wah_set(void *st, unsigned id, int32_t v)
{
    wah_t *w = st;
    v = pd_clamp(v, 0, PD_PARAM_MAX);
    if (id == PD_WAH_SENS)
        w->sens = v;
    else if (id == PD_WAH_RESO)
        w->damp = 32767 - ((v * 29491) >> 15);              /* damping 1.0 .. 0.1 */
}

static void wah_reset(void *st)
{
    wah_t *w = st;
    w->env = w->low = w->band = 0;
}

static void wah_init(void *st, void *mem, uint32_t sr)
{
    (void)mem;
    (void)sr;
    wah_set(st, PD_WAH_SENS, 20000);
    wah_set(st, PD_WAH_RESO, 20000);
}

static void wah_process(void *st, const pd_sample *in, pd_sample *out, unsigned frames)
{
    wah_t *w = st;
    int32_t env = w->env, low = w->low, band = w->band, sens = w->sens, q = w->damp;
    for (unsigned i = 0; i < frames; i++) {
        int32_t x = lim(in[i]), a = pd_clamp(x < 0 ? -x : x, 0, 32767);
        env += a > env ? (a - env) >> 7 : (a - env) >> 12;  /* ~3 ms up, ~90 ms down */
        /* 2 sin(pi fc / fs) ~ 2 pi fc / fs, Q15: 200 Hz + env * sens * 12 kHz, held at 3.5 kHz */
        int32_t f = 933 + ((((env * sens) >> 15) * 1750) >> 10);
        f = f > 16334 ? 16334 : f;
        low = lim(low + ((f * band) >> 15));
        int32_t high = lim(x - low - ((q * band) >> 15));
        band = lim(band + ((f * high) >> 15));
        out[i] = ((band * 26214) >> 14) + (x >> 2);         /* 1.6 x the band, a quarter of the dry */
    }
    w->env = env;
    w->low = low;
    w->band = band;
}

const PendelDSP PD_FX_WAH = {
    "Auto Wah", sizeof(wah_t), NULL, PD_WAH_PARAMS, WAH_NAMES,
    wah_init, wah_process, wah_reset, wah_set,
};

/* ---------------------------------------------------------------- crush --- */

static const char *const CRUSH_NAMES[PD_CRUSH_PARAMS] = { "Bits", "Downsample" };

typedef struct {
    uint32_t shift;             /* bits taken off a 16-bit sample: 0 .. 14 */
    uint32_t inc, ph;           /* the hold's clock, Q16 */
    int32_t hold;
} crush_t;

static void crush_set(void *st, unsigned id, int32_t v)
{
    crush_t *c = st;
    v = pd_clamp(v, 0, PD_PARAM_MAX);
    if (id == PD_CRUSH_BITS)
        c->shift = (uint32_t)(v * 14 + 16383) >> 15;
    else if (id == PD_CRUSH_DOWN)                           /* one sample in 1 .. 50 */
        c->inc = 65536u * 32767u / (32767u + (uint32_t)v * 49u);
}

static void crush_reset(void *st) { ((crush_t *)st)->ph = 65536u; }

static void crush_init(void *st, void *mem, uint32_t sr)
{
    (void)mem;
    (void)sr;
    crush_set(st, PD_CRUSH_BITS, 16384);
    crush_set(st, PD_CRUSH_DOWN, 6000);
    crush_reset(st);
}

static void crush_process(void *st, const pd_sample *in, pd_sample *out, unsigned frames)
{
    crush_t *c = st;
    uint32_t ph = c->ph, inc = c->inc, s = c->shift;
    int32_t h = c->hold, half = s ? 1 << (s - 1u) : 0;
    for (unsigned i = 0; i < frames; i++) {
        ph += inc;
        if (ph >= 65536u) {
            ph -= 65536u;
            h = pd_sat16(in[i]);
            h = (int32_t)((uint32_t)(h + half + 32768) >> s << s) - 32768;   /* rounded to the step */
        }
        out[i] = h;
    }
    c->ph = ph;
    c->hold = h;
}

const PendelDSP PD_FX_CRUSH = {
    "Crush", sizeof(crush_t), NULL, PD_CRUSH_PARAMS, CRUSH_NAMES,
    crush_init, crush_process, crush_reset, crush_set,
};

/* -------------------------------------------------------------- flanger --- */

static const char *const FLG_NAMES[PD_FLG_PARAMS] = { "Rate", "Feedback" };

#define FLG_LEN 512u            /* 11.6 ms: the sweep reaches 6.6 */

typedef struct {
    int16_t *buf;
    uint32_t w, ph, inc;
    int32_t fb;                 /* Q15, at most 0.85 */
} flanger_t;

static size_t flg_mem(uint32_t sr) { (void)sr; return FLG_LEN * sizeof(int16_t); }

static void flg_set(void *st, unsigned id, int32_t v)
{
    flanger_t *f = st;
    if (id == PD_FLG_RATE)
        f->inc = rate_inc(v);
    else if (id == PD_FLG_FEEDBACK)
        f->fb = (pd_clamp(v, 0, PD_PARAM_MAX) * 27853) >> 15;
}

static void flg_reset(void *st)
{
    flanger_t *f = st;
    for (uint32_t i = 0; i < FLG_LEN; i++)
        f->buf[i] = 0;
}

static void flg_init(void *st, void *mem, uint32_t sr)
{
    flanger_t *f = st;
    (void)sr;
    f->buf = mem;
    flg_set(f, PD_FLG_RATE, 9000);
    flg_set(f, PD_FLG_FEEDBACK, 16000);
}

static void flg_process(void *st, const pd_sample *in, pd_sample *out, unsigned frames)
{
    flanger_t *f = st;
    uint32_t w = f->w, ph = f->ph, inc = f->inc;
    int32_t fb = f->fb;
    for (unsigned i = 0; i < frames; i++) {
        /* 0.6 ms + 6 ms * (0.5 + 0.5 sin), in Q8 samples: 26.5 .. 291 */
        uint32_t d = 6777u + (uint32_t)((pd_sine(ph) + 32768) * 1059 >> 10);
        int32_t x = lim(in[i]), wet = tap(f->buf, FLG_LEN - 1u, w, d);
        f->buf[w] = (int16_t)pd_sat16(x + ((wet * fb) >> 15));
        out[i] = ((x + wet) * 21299) >> 15;                 /* 0.65 */
        w = (w + 1u) & (FLG_LEN - 1u);
        ph += inc;
    }
    f->w = w;
    f->ph = ph;
}

const PendelDSP PD_FX_FLANGER = {
    "Flanger", sizeof(flanger_t), flg_mem, PD_FLG_PARAMS, FLG_NAMES,
    flg_init, flg_process, flg_reset, flg_set,
};

/* ------------------------------------------------------------------ sync --- */

uint32_t pd_fx_spb = 20000;

/* the SYNC choice (0 OFF, 1 1 BAR, 2 2 BEATS, 3 1 BEAT, 4 1/2 BEAT) as a phase step a sample, or 0 for free-running */
static uint32_t sync_inc(unsigned idx)
{
    static const uint8_t Q[5] = { 0, 16, 8, 4, 2 };     /* quarter beats a sweep */
    uint32_t per = (pd_fx_spb * Q[idx > 4u ? 0u : idx]) >> 2;
    return per ? 0xFFFFFFFFu / per : 0u;
}

/* a soft clip (1.5 x - 0.5 x^3) of a Q15 value: the grit */
static int32_t soft16(int32_t v)
{
    int32_t x2;
    v = pd_clamp(v, -32767, 32767);
    x2 = (v * v) >> 15;
    return (3 * v - ((x2 * v) >> 15)) >> 1;
}

/* GRIT 0 .. 32767 as a drive (1x .. 6x, Q12), 0 for none */
static int32_t grit_drive(int32_t v) { return v > 0 ? 4096 + ((v * 20480) >> 15) : 0; }

/* --------------------------------------------------------------- phaser --- */

static const char *const PHS_NAMES[PD_PHS_PARAMS] = { "Rate", "Depth", "Sync", "Grit" };

/* the stages' centres on the cutoff scale (20 Hz * 2^(10 v / 32767)): 260, 480, 880, 1600 Hz */
static const int32_t PHS_CENTRE[4] = { 12126, 15025, 17890, 20717 };

typedef struct {
    uint32_t ph, inc;
    uint32_t sync;
    int32_t gdrv, gfb, gmk;
    int32_t span;               /* the sweep, +- octaves on the cutoff scale (3277 an octave): 0.2 .. 1.55 */
    int32_t z[4], fb;
} phaser_t;

static void phs_set(void *st, unsigned id, int32_t v)
{
    phaser_t *p = st;
    if (id == PD_PHS_RATE)
        p->inc = rate_inc(v);
    else if (id == PD_PHS_GRIT) {
        v = pd_clamp(v, 0, PD_PARAM_MAX);
        p->gdrv = grit_drive(v);
        p->gmk = 32767 - ((v * 23000) >> 15);               /* grit is loud: make-up down */
        p->gfb = 11141 + ((v * 14000) >> 15);              /* 0.34 .. 0.77 of the last output back in */
    } else if (id == PD_PHS_SYNC)
        p->sync = (uint32_t)(pd_clamp(v, 0, PD_PARAM_MAX) * 5) >> 15;
    else if (id == PD_PHS_DEPTH)
        p->span = 655 + ((pd_clamp(v, 0, PD_PARAM_MAX) * 4424) >> 15);
}

static void phs_reset(void *st)
{
    phaser_t *p = st;
    p->z[0] = p->z[1] = p->z[2] = p->z[3] = p->fb = 0;
}

static void phs_init(void *st, void *mem, uint32_t sr)
{
    (void)mem;
    (void)sr;
    phs_set(st, PD_PHS_RATE, 9000);
    phs_set(st, PD_PHS_DEPTH, 20000);
    phs_set(st, PD_PHS_GRIT, 0);
}

static void phs_process(void *st, const pd_sample *in, pd_sample *out, unsigned frames)
{
    phaser_t *p = st;
    int32_t gd = p->gdrv, gfb = p->gfb;
    int32_t a[4], z0 = p->z[0], z1 = p->z[1], z2 = p->z[2], z3 = p->z[3], fb = p->fb;
    int32_t off = (pd_sine(p->ph) * p->span) >> 15;         /* the coefficients once a block (<= 0.7 ms) */
    for (unsigned s = 0; s < 4u; s++)
        a[s] = pd_lut16(PD_AP_A, pd_clamp(PHS_CENTRE[s] + off, 0, PD_PARAM_MAX));
    for (unsigned i = 0; i < frames; i++) {
        int32_t x = lim(in[i]), y;
        if (gd)
            x = soft16((x * gd) >> 12);                     /* driven in front */
        /* first-order all-pass: y = -a x + z, z = x + a y; |a| < 1, |x| <= 2 */
        y = lim(x + ((fb * gfb) >> 15));                    /* 0.34 of the last output back in (more with grit) */
        if (gd)
            y = soft16(y);
#define AP(z, k) { int32_t o = lim(z - ((a[k] * y) >> 15)); z = lim(y + ((a[k] * o) >> 15)); y = o; }
        AP(z0, 0) AP(z1, 1) AP(z2, 2) AP(z3, 3)
#undef AP
        fb = y;
        out[i] = (((x + y) >> 1) * 13107) >> 14;            /* 0.4: the notches' peaks about level with the dry */
        if (gd)
            out[i] = (pd_sample)((out[i] * p->gmk) >> 15);
    }
    p->z[0] = z0;
    p->z[1] = z1;
    p->z[2] = z2;
    p->z[3] = z3;
    p->fb = fb;
    {
        uint32_t inc = p->sync ? sync_inc(p->sync) : 0u;
        p->ph += (inc ? inc : p->inc) * frames;
    }
}

const PendelDSP PD_FX_PHASER = {
    "Phaser", sizeof(phaser_t), NULL, PD_PHS_PARAMS, PHS_NAMES,
    phs_init, phs_process, phs_reset, phs_set,
};

/* -------------------------------------------------------------- tremolo --- */

static const char *const TRM_NAMES[PD_TRM_PARAMS] = { "Rate", "Depth" };

typedef struct {
    uint32_t ph, inc;
    int32_t depth;              /* Q15 */
} tremolo_t;

static void trm_set(void *st, unsigned id, int32_t v)
{
    tremolo_t *t = st;
    if (id == PD_TRM_RATE)
        t->inc = rate_inc(v);
    else if (id == PD_TRM_DEPTH)
        t->depth = pd_clamp(v, 0, PD_PARAM_MAX);
}

static void trm_reset(void *st) { (void)st; }

static void trm_init(void *st, void *mem, uint32_t sr)
{
    (void)mem;
    (void)sr;
    trm_set(st, PD_TRM_RATE, 19000);
    trm_set(st, PD_TRM_DEPTH, 20000);
}

static void trm_process(void *st, const pd_sample *in, pd_sample *out, unsigned frames)
{
    tremolo_t *t = st;
    uint32_t ph = t->ph, inc = t->inc;
    for (unsigned i = 0; i < frames; i++) {
        int32_t g = 32767 - ((t->depth * ((pd_sine(ph) + 32768) >> 1)) >> 15);   /* 1 - depth (0.5 + 0.5 sin) */
        out[i] = (lim(in[i]) * g) >> 15;
        ph += inc;
    }
    t->ph = ph;
}

const PendelDSP PD_FX_TREMOLO = {
    "Tremolo", sizeof(tremolo_t), NULL, PD_TRM_PARAMS, TRM_NAMES,
    trm_init, trm_process, trm_reset, trm_set,
};

/* --------------------------------------------------------------- wobble --- */

static const char *const WOB_NAMES[PD_WOB_PARAMS] = { "Rate", "Depth" };

#define WOB_LEN 1024u           /* 23 ms: 12 ms + 8 ms * 1.33 at most */

typedef struct {
    int16_t *buf;
    uint32_t w, ph, ph2, inc;
    int32_t depth;              /* Q8 samples: 0 .. 8 ms */
} wobble_t;

static size_t wob_mem(uint32_t sr) { (void)sr; return WOB_LEN * sizeof(int16_t); }

static void wob_set(void *st, unsigned id, int32_t v)
{
    wobble_t *o = st;
    if (id == PD_WOB_RATE)
        o->inc = rate_inc(v);
    else if (id == PD_WOB_DEPTH)
        o->depth = (pd_clamp(v, 0, PD_PARAM_MAX) * 22) >> 3;   /* 8 ms = 353 samples = 90368 Q8 */
}

static void wob_reset(void *st)
{
    wobble_t *o = st;
    for (uint32_t i = 0; i < WOB_LEN; i++)
        o->buf[i] = 0;
}

static void wob_init(void *st, void *mem, uint32_t sr)
{
    wobble_t *o = st;
    (void)sr;
    o->buf = mem;
    wob_set(o, PD_WOB_RATE, 12000);
    wob_set(o, PD_WOB_DEPTH, 8000);
}

static void wob_process(void *st, const pd_sample *in, pd_sample *out, unsigned frames)
{
    wobble_t *o = st;
    uint32_t w = o->w, ph = o->ph, ph2 = o->ph2, inc = o->inc, inc2 = (inc >> 3) * 58u;   /* flutter: 7.25x */
    int32_t depth = o->depth;
    for (unsigned i = 0; i < frames; i++) {
        int32_t m = pd_sine(ph) + ((pd_sine(ph2) * 10813) >> 15);   /* wow + 0.33 flutter: +-1.33 */
        o->buf[w] = (int16_t)pd_sat16(in[i]);
        out[i] = tap(o->buf, WOB_LEN - 1u, w, (uint32_t)(135518 + ((m * (depth >> 2)) >> 13)));   /* 12 ms base */
        w = (w + 1u) & (WOB_LEN - 1u);
        ph += inc;
        ph2 += inc2;
    }
    o->w = w;
    o->ph = ph;
    o->ph2 = ph2;
}

const PendelDSP PD_FX_WOBBLE = {
    "Wobble", sizeof(wobble_t), wob_mem, PD_WOB_PARAMS, WOB_NAMES,
    wob_init, wob_process, wob_reset, wob_set,
};

/* ---------------------------------------------------------------- noise --- */

static const char *const NOISE_NAMES[PD_NOISE_PARAMS] = { "Hiss", "Crackle" };

typedef struct {
    uint32_t rng, thr;          /* a click's chance a sample, of 2^32 */
    int32_t hiss, amp, click;   /* Q15 */
} noise_t;

static void noise_set(void *st, unsigned id, int32_t v)
{
    noise_t *n = st;
    v = pd_clamp(v, 0, PD_PARAM_MAX);
    if (id == PD_NOISE_HISS) {
        n->hiss = (((v * v) >> 15) * 1638) >> 15;           /* v^2 * 0.05: -26 dBFS at the top */
    } else if (id == PD_NOISE_CRACKLE) {
        uint32_t d2 = (uint32_t)((v * v) >> 15);
        n->thr = d2 * 524u;                                 /* d^2 * 0.004 */
        n->amp = 8192 + ((v * 14746) >> 15);                /* 0.25 .. 0.7 */
    }
}

static void noise_reset(void *st) { ((noise_t *)st)->click = 0; }

static void noise_init(void *st, void *mem, uint32_t sr)
{
    noise_t *n = st;
    (void)mem;
    (void)sr;
    n->rng = 0x1234567u;
    noise_set(n, PD_NOISE_HISS, 12000);
    noise_set(n, PD_NOISE_CRACKLE, 12000);
}

static void noise_process(void *st, const pd_sample *in, pd_sample *out, unsigned frames)
{
    noise_t *n = st;
    uint32_t rng = n->rng, thr = n->thr;
    int32_t c = n->click, hiss = n->hiss, amp = n->amp;
    for (unsigned i = 0; i < frames; i++) {
        if (rng_next(&rng) < thr)
            c = ((int32_t)(rng_next(&rng) >> 16) - 32768) * amp >> 15;
        c = (c * 23593) >> 15;                              /* 0.72 a sample: a tick, not one sample */
        out[i] = in[i] + ((((int32_t)(rng_next(&rng) >> 16) - 32768) * hiss) >> 15) + c;
    }
    n->rng = rng;
    n->click = c;
}

const PendelDSP PD_FX_NOISE = {
    "Noise", sizeof(noise_t), NULL, PD_NOISE_PARAMS, NOISE_NAMES,
    noise_init, noise_process, noise_reset, noise_set,
};

/* ---------------------------------------------------------------- pitch --- */

static const char *const PIT_NAMES[PD_PIT_PARAMS] = { "Semitones", "Feedback" };

#define PIT_LEN 4096u           /* the window (2048) and the base (128) behind the write index */

/* 2^(s / 12) for s = -12 .. 12, Q16 */
static const uint32_t PIT_RATIO[25] = {
    32768, 34716, 36781, 38968, 41285, 43740, 46341, 49097, 52016, 55109, 58386, 61858, 65536,
    69433, 73562, 77936, 82570, 87480, 92682, 98193, 104032, 110218, 116772, 123715, 131072,
};

typedef struct {
    int16_t *buf;
    uint32_t w, ph;             /* ph: the first tap's place in the window, 2^32 = 2048 samples */
    int32_t step;               /* (1 - ratio) a sample, in that scale */
    int32_t fb;                 /* Q15, at most 0.82 */
} pitch_t;

static size_t pit_mem(uint32_t sr) { (void)sr; return PIT_LEN * sizeof(int16_t); }

static void pit_set(void *st, unsigned id, int32_t v)
{
    pitch_t *p = st;
    if (id == PD_PIT_SEMI)
        p->step = (int32_t)(65536u - PIT_RATIO[pd_pitch_semis(v) + 12]) * 32;   /* 2^32 / 2048 = 2^21 = 2^16 * 32 */
    else if (id == PD_PIT_FEEDBACK)
        p->fb = (pd_clamp(v, 0, PD_PARAM_MAX) * 26870) >> 15;
}

static void pit_reset(void *st)
{
    pitch_t *p = st;
    for (uint32_t i = 0; i < PIT_LEN; i++)
        p->buf[i] = 0;
}

static void pit_init(void *st, void *mem, uint32_t sr)
{
    pitch_t *p = st;
    (void)sr;
    p->buf = mem;
    pit_set(p, PD_PIT_SEMI, 24576);                         /* +6 .. (the middle is 0: no shift) */
    pit_set(p, PD_PIT_FEEDBACK, 0);
}

static void pit_process(void *st, const pd_sample *in, pd_sample *out, unsigned frames)
{
    pitch_t *p = st;
    uint32_t w = p->w, ph = p->ph, step = (uint32_t)p->step;
    int32_t fb = p->fb;
    for (unsigned i = 0; i < frames; i++) {
        uint32_t pb = ph + 0x80000000u;
        int32_t wa = (32768 - pd_sine(ph + 0x40000000u)) >> 1;   /* 0.5 - 0.5 cos: the taps fade at the window's ends */
        int32_t a = tap(p->buf, PIT_LEN - 1u, w, (128u << 8) + (ph >> 13));
        int32_t b = tap(p->buf, PIT_LEN - 1u, w, (128u << 8) + (pb >> 13));
        int32_t sh = (a * wa + b * (32768 - wa)) >> 15;     /* |a| < 2^15 */
        int32_t x = lim(in[i]);
        p->buf[w] = (int16_t)pd_sat16((soft(x + ((sh * fb) >> 15)) * 39322) >> 15);   /* 1.2 */
        out[i] = ((x * 18022) >> 15) + ((sh * 22938) >> 15);   /* 0.55 dry, 0.7 shifted */
        w = (w + 1u) & (PIT_LEN - 1u);
        ph += step;
    }
    p->w = w;
    p->ph = ph;
}

const PendelDSP PD_FX_PITCH = {
    "Pitch", sizeof(pitch_t), pit_mem, PD_PIT_PARAMS, PIT_NAMES,
    pit_init, pit_process, pit_reset, pit_set,
};

/* ----------------------------------------------------------------- room --- */

static const char *const ROOM_NAMES[PD_ROOM_PARAMS] = { "Size", "Decay" };

#define ROOM_LEN 4096u          /* 93 ms: the tail reads 60 at most */

typedef struct {
    int16_t *buf;
    uint32_t w, tail, early;    /* samples */
    int32_t fb, damp;           /* Q15 at most 0.72; the darkening low-pass */
} room_t;

static size_t room_mem(uint32_t sr) { (void)sr; return ROOM_LEN * sizeof(int16_t); }

static void room_set(void *st, unsigned id, int32_t v)
{
    room_t *r = st;
    v = pd_clamp(v, 0, PD_PARAM_MAX);
    if (id == PD_ROOM_SIZE) {                               /* 15 .. 60 ms */
        r->tail = (15000u + (uint32_t)v * 45000u / 32767u) * PD_FS / 1000000u;
        r->early = r->tail / 2u + 173u;                     /* a short reflection, off the tail's harmonics */
    } else if (id == PD_ROOM_DECAY) {
        r->fb = (v * 23593) >> 15;
    }
}

static void room_reset(void *st)
{
    room_t *r = st;
    for (uint32_t i = 0; i < ROOM_LEN; i++)
        r->buf[i] = 0;
    r->damp = 0;
}

static void room_init(void *st, void *mem, uint32_t sr)
{
    room_t *r = st;
    (void)sr;
    r->buf = mem;
    room_set(r, PD_ROOM_SIZE, 16384);
    room_set(r, PD_ROOM_DECAY, 18000);
}

static void room_process(void *st, const pd_sample *in, pd_sample *out, unsigned frames)
{
    room_t *r = st;
    uint32_t w = r->w, m = ROOM_LEN - 1u, tl = r->tail, er = r->early;
    int32_t damp = r->damp, fb = r->fb;
    for (unsigned i = 0; i < frames; i++) {
        int32_t tail = r->buf[(w - tl) & m], early = r->buf[(w - er) & m], x = lim(in[i]);
        damp += ((tail - damp) * 5898) >> 15;              /* 0.18: the repeats recede instead of ringing */
        r->buf[w] = (int16_t)pd_sat16(soft(x + ((damp * fb) >> 15)));
        out[i] = ((x * 25559) >> 15) + ((early * 5243) >> 15) + ((damp * 17039) >> 15);   /* 0.78, 0.16, 0.52 */
        w = (w + 1u) & m;
    }
    r->w = w;
    r->damp = damp;
}

const PendelDSP PD_FX_ROOM = {
    "Room", sizeof(room_t), room_mem, PD_ROOM_PARAMS, ROOM_NAMES,
    room_init, room_process, room_reset, room_set,
};

/* --------------------------------------------------------------- octave --- */

static const char *const OCT_NAMES[PD_OCT_PARAMS] = { "Sub", "Tone" };

/* an octave down the old way: a flip-flop that changes state on every rising crossing of the low-passed note (so it
 * runs at half the pitch), a square, shaped by the note's level and rounded by a low-pass; added to the dry */
typedef struct {
    int32_t lp, env, tone, sub, sq, lo;     /* Q15 states; the sub's level; the sub's own low-pass */
    int32_t neg, flip, level, fc;
} oct_t;

static void oct_set(void *st, unsigned id, int32_t v)
{
    oct_t *o = st;
    v = pd_clamp(v, 0, PD_PARAM_MAX);
    if (id == PD_OCT_SUB)
        o->level = (v * 40000) >> 15;                       /* 0 .. 1.2 */
    else if (id == PD_OCT_TONE)
        o->fc = 700 + ((v * v >> 15) * 5600 >> 15);         /* the sub's low-pass: ~ 40 Hz .. 400 Hz */
}

static void oct_reset(void *st)
{
    oct_t *o = st;
    o->lp = o->env = o->sq = o->lo = 0;
    o->neg = 1;
    o->flip = 1;
}

static void oct_init(void *st, void *mem, uint32_t sr)
{
    (void)mem;
    (void)sr;
    oct_set(st, PD_OCT_SUB, 20000);
    oct_set(st, PD_OCT_TONE, 12000);
    oct_reset(st);
}

static void oct_process(void *st, const pd_sample *in, pd_sample *out, unsigned frames)
{
    oct_t *o = st;
    int32_t lp = o->lp, env = o->env, neg = o->neg, flip = o->flip, lo = o->lo, fc = o->fc, lvl = o->level;
    for (unsigned i = 0; i < frames; i++) {
        int32_t x = lim(in[i]), a;
        lp += ((x - lp) * 6000) >> 15;                      /* ~ 1.2 kHz: the note without the grit */
        a = lp < 0 ? -lp : lp;
        env += a > env ? (a - env) >> 5 : (a - env) >> 11;
        if (neg && lp > (env >> 3) + 200) {                 /* a rising crossing, with a little hysteresis */
            neg = 0;
            flip = -flip;
        } else if (!neg && lp < -((env >> 3) + 200)) {
            neg = 1;
        }
        lo += (((flip * (env > 1500 ? 20000 : 0)) - lo) * fc) >> 15;   /* the square, rounded */
        out[i] = x + (((lo >> 1) * ((lvl * 7) >> 3)) >> 14);
    }
    o->lp = lp;
    o->env = env;
    o->neg = neg;
    o->flip = flip;
    o->lo = lo;
}

const PendelDSP PD_FX_OCTAVE = {
    "Octave", sizeof(oct_t), NULL, PD_OCT_PARAMS, OCT_NAMES,
    oct_init, oct_process, oct_reset, oct_set,
};

/* ----------------------------------------------------------------- comp --- */

static const char *const COMP_NAMES[PD_COMP_PARAMS] = { "Squash", "Level" };

typedef struct {
    int32_t env, thr, amt, make;
} comp_t;

static void comp_set(void *st, unsigned id, int32_t v)
{
    comp_t *c = st;
    v = pd_clamp(v, 0, PD_PARAM_MAX);
    if (id == PD_COMP_SQUASH) {
        c->amt = v;
        c->thr = 12000 - ((v * 9000) >> 15);                /* more squash: a lower threshold, and a harder ratio */
    } else if (id == PD_COMP_LEVEL) {
        c->make = v;                                        /* 16384 is unity, up to 2x */
    }
}

static void comp_reset(void *st) { ((comp_t *)st)->env = 0; }

static void comp_init(void *st, void *mem, uint32_t sr)
{
    (void)mem;
    (void)sr;
    comp_set(st, PD_COMP_SQUASH, 18000);
    comp_set(st, PD_COMP_LEVEL, 22000);
    comp_reset(st);
}

static void comp_process(void *st, const pd_sample *in, pd_sample *out, unsigned frames)
{
    comp_t *c = st;
    int32_t env = c->env, thr = c->thr, amt = c->amt, mk = c->make;
    for (unsigned i = 0; i < frames; i++) {
        int32_t x = lim(in[i]), a = x < 0 ? -x : x, g = 32767, y;
        env += a > env ? (a - env) >> 6 : (a - env) >> 13;  /* ~ 1.5 ms up, ~ 190 ms down */
        if (env > thr) {
            int32_t gl = (int32_t)(((uint32_t)thr << 15) / (uint32_t)env);   /* the gain that holds the threshold */
            g = 32767 - (((32767 - gl) * (16384 + (amt >> 1))) >> 15);
        }
        y = ((x >> 2) * g) >> 13;                           /* x < 2^16: (x >> 2) * g < 2^29 */
        out[i] = (pd_clamp(y, -0x7FFF, 0x7FFF) * mk) >> 14;
    }
    c->env = env;
}

const PendelDSP PD_FX_COMP = {
    "Comp", sizeof(comp_t), NULL, PD_COMP_PARAMS, COMP_NAMES,
    comp_init, comp_process, comp_reset, comp_set,
};

/* -------------------------------------------------------------- stutter --- */

static const char *const STUT_NAMES[PD_STUT_PARAMS] = { "Chance", "Rate", "Size", "Level" };

#define STUT_LEN 512u           /* 11.6 ms: the longest grain (1 KiB: the memory left is small) */

typedef struct {
    int16_t *buf;
    uint32_t rng, w, rd, start, glen, cnt, hold;
    uint32_t chance;            /* of 2^16 */
    uint32_t tick;              /* samples between decisions: 62 ms .. 500 ms */
    int32_t level;              /* the repeats' level, Q14: 16384 is as played, up to 2x */
} stut_t;

static size_t stut_mem(uint32_t sr) { (void)sr; return STUT_LEN * sizeof(int16_t); }

static void stut_set(void *st, unsigned id, int32_t v)
{
    stut_t *s = st;
    v = pd_clamp(v, 0, PD_PARAM_MAX);
    if (id == PD_STUT_CHANCE)
        s->chance = (uint32_t)v * 2u;
    else if (id == PD_STUT_RATE)
        s->tick = 22050u - ((uint32_t)v * 19294u >> 15);
    else if (id == PD_STUT_SIZE)                            /* 48 .. 512 samples: a buzz from 920 Hz down to 86 Hz */
        s->glen = 48u + ((uint32_t)v * 464u >> 15);
    else if (id == PD_STUT_LEVEL)
        s->level = v;
}

static void stut_reset(void *st)
{
    stut_t *s = st;
    for (uint32_t i = 0; i < STUT_LEN; i++)
        s->buf[i] = 0;
    s->hold = 0;
    s->cnt = 0;
}

static void stut_init(void *st, void *mem, uint32_t sr)
{
    stut_t *s = st;
    (void)sr;
    s->buf = mem;
    s->rng = 0x2545F491u;
    stut_set(s, PD_STUT_CHANCE, 14000);
    stut_set(s, PD_STUT_RATE, 28000);
    stut_set(s, PD_STUT_SIZE, 12000);
    stut_set(s, PD_STUT_LEVEL, 16384);
    stut_reset(s);
}

static void stut_process(void *st, const pd_sample *in, pd_sample *out, unsigned frames)
{
    stut_t *s = st;
    uint32_t m = STUT_LEN - 1u;
    for (unsigned i = 0; i < frames; i++) {
        int32_t x = lim(in[i]);
        if (++s->cnt >= s->tick) {                        /* decide: a grain of what just played, held for 1 or 2 ticks */
            uint32_t r = rng_next(&s->rng);
            s->cnt = 0;
            if (s->hold) {
                s->hold--;
            } else if ((r & 0xFFFFu) < s->chance) {
                s->hold = 1u + ((r >> 16) & 1u);
                s->start = (s->w - s->glen) & m;
                s->rd = 0;
            }
        }
        if (s->hold) {
            out[i] = (s->buf[(s->start + s->rd) & m] * s->level) >> 14;
            if (++s->rd >= s->glen)
                s->rd = 0;
        } else {
            s->buf[s->w] = (int16_t)pd_sat16(soft(x));
            s->w = (s->w + 1u) & m;
            out[i] = x;
        }
    }
}

const PendelDSP PD_FX_STUTTER = {
    "Stutter", sizeof(stut_t), stut_mem, PD_STUT_PARAMS, STUT_NAMES,
    stut_init, stut_process, stut_reset, stut_set,
};

/* ------------------------------------------------------------------ amp --- */

static const char *const AMP_NAMES[PD_AMP_PARAMS] = { "Model", "Gain", "Bass", "Mid", "Treble", "Level", "Cab" };

/* per model: the first stage's gain (Q8, low .. high), the second's (0 = none), the input's high-pass
 * (one-pole, 2 pi fc / fs Q15: tighter for more gain), the plate's low-pass (Miller, 1 - e^-w Q15), the tone stack's
 * centre (the cutoff scale), the power stage's drive (Q8) */
static const struct {
    int32_t g_lo, g_hi, g2, hp, miller, tone, power, trim;   /* trim, Q8: the models about level */
} AMP_MODEL[PD_AMP_MODELS] = {
    { 0, 0, 0, 0, 0, 0, 0, 256 },
    { 256, 2560, 0, 187, 20680, 14162, 256, 820 },             /* CLEAN: 1 .. 10x, one stage, 40 Hz, 7 kHz, 400 Hz */
    { 512, 10240, 1536, 327, 17790, 16454, 384, 128 },         /* CRUNCH: 2 .. 40x then 6x, 70 Hz, 5.5 kHz, 650 Hz */
    { 1024, 20480, 3072, 560, 17790, 17134, 512, 100 },        /* LEAD: 4 .. 80x then 12x, 120 Hz, 5.5 kHz, 750 Hz */
    { 768, 7168, 0, 140, 20680, 13400, 384, 264 },             /* BASS: 3 .. 28x, one stage, 30 Hz, 7 kHz, ~ 330 Hz (Ampeg-ish) */
};

typedef struct {
    int32_t g, xm;              /* Q8; the input that keeps x * g in 32 bits */
    int32_t lp, dx, dy;         /* the plate's low-pass, the coupling capacitor (a DC blocker) */
} tube_stage;

typedef struct {
    uint8_t model, cab;
    int32_t gain_v;
    int32_t hp_c, hp_lp;        /* the input's high-pass */
    tube_stage st[2];
    int32_t tf, tlow, tband;    /* the tone stack: SVF coefficient, states */
    int32_t wb, wm, wt;         /* its bands' weights, Q15 */
    pd_svf cab_hp, cab_lp1, cab_lp2;
    int32_t level, cur;         /* Q16: 0 .. 0.5x (the power stage's full swing to -6 dBFS) */
} amp_t;

#define TONE_Q 39322            /* the stack's damping, 1.2 (Q15): broad bands */

/* lo .. hi along v^2: most of the knob in the low gains, as an audio taper */
static int32_t gain_q8(int32_t lo, int32_t hi, int32_t v) { return lo + (((hi - lo) * ((v * v) >> 15)) >> 15); }

static void amp_stage_gain(amp_t *a)
{
    const int32_t *m = &AMP_MODEL[a->model].g_lo;
    a->st[0].g = gain_q8(m[0], m[1], a->gain_v);
    a->st[1].g = AMP_MODEL[a->model].g2;
    for (unsigned i = 0; i < 2u; i++)
        a->st[i].xm = a->st[i].g ? 0x7FFFFFFF / a->st[i].g : 0;
}

static void amp_set(void *st, unsigned id, int32_t v)
{
    amp_t *a = st;
    v = pd_clamp(v, 0, PD_PARAM_MAX);
    switch (id) {
    case PD_AMP_MODEL:
        a->model = (uint8_t)((v * PD_AMP_MODELS) >> 15);
        a->hp_c = AMP_MODEL[a->model].hp;
        a->tf = pd_lut16(PD_SVF_F, AMP_MODEL[a->model].tone);
        if (a->model == PD_AMP_BASSAMP) {                      /* an 8x10 bass cabinet: 40 Hz .. 5 kHz */
            pd_svf_set(&a->cab_hp, 3277, 22420);
            pd_svf_set(&a->cab_lp1, 26214, 10103);
            pd_svf_set(&a->cab_lp2, 26214, 10103);
        } else {                                            /* a guitar cabinet */
            pd_svf_set(&a->cab_hp, 6553, 22420);
            pd_svf_set(&a->cab_lp1, 25602, 10103);
            pd_svf_set(&a->cab_lp2, 25602, 10103);
        }
        amp_stage_gain(a);
        break;
    case PD_AMP_GAIN:
        a->gain_v = v;
        amp_stage_gain(a);
        break;
    case PD_AMP_BASS: a->wb = v; break;
    case PD_AMP_MID: a->wm = v; break;
    case PD_AMP_TREBLE: a->wt = v; break;
    case PD_AMP_LEVEL: a->level = v; break;
    case PD_AMP_CAB: a->cab = (uint8_t)(v >= 16384); break;
    default: break;
    }
}

static void amp_reset(void *st)
{
    amp_t *a = st;
    a->hp_lp = a->tlow = a->tband = 0;
    for (unsigned i = 0; i < 2u; i++)
        a->st[i].lp = a->st[i].dx = a->st[i].dy = 0;
    a->cab_hp.low = a->cab_hp.band = a->cab_lp1.low = a->cab_lp1.band = a->cab_lp2.low = a->cab_lp2.band = 0;
    a->cur = a->level;
}

static void amp_init(void *st, void *mem, uint32_t sr)
{
    amp_t *a = st;
    (void)mem;
    (void)sr;
    a->cab_hp.mode = PD_SVF_HP;
    a->cab_lp1.mode = a->cab_lp2.mode = PD_SVF_LP;
    pd_svf_set(&a->cab_hp, 6553, 22420);                   /* 80 Hz, damping 0.7: the cabinet's low bump */
    pd_svf_set(&a->cab_lp1, 25602, 10103);                 /* 4.5 kHz, damping 1.41, twice: the speaker's top */
    pd_svf_set(&a->cab_lp2, 25602, 10103);
    amp_set(a, PD_AMP_MODEL, 16384 + 4096);                 /* CRUNCH */
    amp_set(a, PD_AMP_GAIN, 16384);
    amp_set(a, PD_AMP_BASS, 16384);
    amp_set(a, PD_AMP_MID, 16384);
    amp_set(a, PD_AMP_TREBLE, 16384);
    amp_set(a, PD_AMP_LEVEL, 16384);
    amp_set(a, PD_AMP_CAB, 32767);
    amp_reset(a);
}

/* a 12AX7 stage: gain, the curve (PD_TUBE: -2 .. 2 in, halved), the plate's low-pass, the coupling capacitor */
static inline int32_t tube(tube_stage *t, int32_t x, int32_t miller)
{
    int32_t v = pd_clamp((pd_clamp(x, -t->xm, t->xm) * t->g) >> 8, -65535, 65535) + 65536;
    int32_t i = v >> 9, a = PD_TUBE[i], y = (a + (((PD_TUBE[i + 1] - a) * (v & 511)) >> 9)) * 2;
    int32_t o;
    t->lp += ((y - t->lp) * miller) >> 15;                  /* |y - lp| < 2^17, miller < 2^15 */
    o = t->lp - t->dx + ((t->dy * 32604) >> 15);           /* 0.995: ~35 Hz */
    t->dx = t->lp;
    t->dy = lim(o);
    return t->dy;
}

static void amp_process(void *st, const pd_sample *in, pd_sample *out, unsigned frames)
{
    amp_t *a = st;
    int32_t hp = a->hp_lp, hc = a->hp_c, mil = AMP_MODEL[a->model].miller, pw = AMP_MODEL[a->model].power;
    int32_t low = a->tlow, band = a->tband, f = a->tf, wb = a->wb, wm = a->wm, wt = a->wt;
    if (a->model == PD_AMP_OFF) {
        for (unsigned i = 0; i < frames; i++)
            out[i] = in[i];
        return;
    }
    for (unsigned i = 0; i < frames; i++) {
        int32_t x = lim(in[i]), y, high;
        hp += ((x - hp) * hc) >> 15;                        /* the input's coupling: lows out before the gain */
        y = tube(&a->st[0], x - hp, mil);
        if (a->st[1].g)
            y = tube(&a->st[1], y, mil);
        /* the tone stack: low, band and high of one SVF, weighted (all at full: the input back) */
        low = lim(low + ((f * band) >> 15));
        high = lim(y - low - ((TONE_Q * (band >> 1)) >> 14));
        band = lim(band + ((f * high) >> 15));
        y = ((low * wb) >> 15) + ((high * wt) >> 15) + ((((TONE_Q * (band >> 1)) >> 14) * wm) >> 15);
        out[i] = soft((pd_clamp(y, -0x7FFFFF, 0x7FFFFF) * pw) >> 8);   /* the power stage */
    }
    a->hp_lp = hp;
    a->tlow = low;
    a->tband = band;
    if (a->cab) {
        pd_svf_process(&a->cab_hp, out, out, frames);
        pd_svf_process(&a->cab_lp1, out, out, frames);
        pd_svf_process(&a->cab_lp2, out, out, frames);
    }
    {   /* the level, 0 .. 0.5x, ramped across the block */
        int32_t g = a->cur, step = (a->level - g) / (int32_t)frames, tr = AMP_MODEL[a->model].trim;
        for (unsigned i = 0; i < frames; i++, g += step)
            out[i] = lim((((lim(out[i]) * g) >> 16) * tr) >> 8);   /* < 2^15 * 2^10: in 32 bits */
        a->cur = a->level;
    }
}

const PendelDSP PD_FX_AMP = {
    "Amp", sizeof(amp_t), NULL, PD_AMP_PARAMS, AMP_NAMES,
    amp_init, amp_process, amp_reset, amp_set,
};


/* --------------------------------------------------------------- chorus --- */

static const char *const CHO_NAMES[PD_CHO_PARAMS] = { "Mode", "Rate", "Depth", "Sync", "Grit" };

#define CHO_LEN 1024u           /* 23 ms (2 KiB): the whole of the memory that is left */
#define CHO_MASK (CHO_LEN - 1u)

typedef struct {
    int16_t *buf;
    uint32_t w, ph, inc, hzinc;
    int32_t amp_q8, ens;
    uint32_t sync;
    int32_t gdrv, mask, gmk;
} cho_t;

static void cho_set(void *st, unsigned id, int32_t v)
{
    cho_t *c = st;
    v = pd_clamp(v, 0, PD_PARAM_MAX);
    if (id == PD_CHO_MODE)
        c->ens = v >= 16384;                                /* the app sets the middle of the choice's range */
    else if (id == PD_CHO_RATE)
        c->inc = (c->hzinc * (uint32_t)(15 + ((v * 285) >> 15))) / 100u;      /* 0.15 .. 3 Hz */
    else if (id == PD_CHO_GRIT) {
        v = pd_clamp(v, 0, PD_PARAM_MAX);
        c->gdrv = grit_drive(v);
        c->gmk = 32767 - ((v * 20000) >> 15);
        c->mask = ~((1 << (v >> 12)) - 1);                  /* the low bits of what is written go: 16 down to 9 */
    } else if (id == PD_CHO_SYNC)
        c->sync = (uint32_t)v * 5u >> 15;
    else if (id == PD_CHO_DEPTH)
        c->amp_q8 = (((int32_t)(265 << 4)) * v) >> 11;                        /* up to 265 samples (6 ms) either side */
}

static void cho_reset(void *st)
{
    cho_t *c = st;
    if (c->buf)
        for (unsigned i = 0; i < CHO_LEN; i++)
            c->buf[i] = 0;
    c->w = 0;
    c->ph = 0;
}

static size_t cho_mem(uint32_t sr) { (void)sr; return CHO_LEN * sizeof(int16_t); }

static void cho_init(void *st, void *mem, uint32_t sr)
{
    cho_t *c = st;
    c->buf = mem;
    c->hzinc = 0xFFFFFFFFu / sr;                            /* phase steps a second at 1 Hz */
    cho_set(st, PD_CHO_MODE, 8192);
    cho_set(st, PD_CHO_RATE, 9000);
    cho_set(st, PD_CHO_DEPTH, 14000);
    cho_set(st, PD_CHO_GRIT, 0);
    cho_reset(st);
}

static int32_t cho_grit(const cho_t *c, int32_t t)
{
    return c->gdrv ? soft16((pd_clamp(t, -65535, 65535) * c->gdrv) >> 12) : t;
}

static int32_t cho_tap(const cho_t *c, uint32_t w, uint32_t ph, int32_t centre_q8)
{
    int32_t s = pd_sine(ph);
    int32_t d = centre_q8 + (((s * (c->amp_q8 >> 2)) >> 13));
    uint32_t pos = (w << 8) - (uint32_t)d;
    uint32_t i = (pos >> 8) & CHO_MASK, f = pos & 255u;
    int32_t a = c->buf[i], b = c->buf[(i + 1u) & CHO_MASK];
    return a + (((b - a) * (int32_t)f) >> 8);
}

static void cho_process(void *st, const pd_sample *in, pd_sample *out, unsigned frames)
{
    cho_t *c = st;
    uint32_t w = c->w, ph = c->ph, inc = c->sync ? sync_inc(c->sync) : 0u;
    if (!inc)
        inc = c->inc;
    for (unsigned i = 0; i < frames; i++) {
        int32_t x = lim(in[i]), y;
        c->buf[w] = (int16_t)(pd_clamp(x, -32768, 32767) & c->mask);
        w = (w + 1u) & CHO_MASK;
        if (c->ens) {                                       /* three voices, a third of a turn apart, 14 ms round */
            int32_t t = cho_tap(c, w, ph, 617 << 8) + cho_tap(c, w, ph + 0x55555555u, 617 << 8) +
                        cho_tap(c, w, ph + 0xAAAAAAAAu, 617 << 8);
            y = ((x * 20000) >> 15) + ((cho_grit(c, t) * 13000) >> 15);
        } else {                                            /* one voice, 12 ms round */
            int32_t t = cho_tap(c, w, ph, 529 << 8);
            y = ((x * 22000) >> 15) + ((cho_grit(c, t) * 22000) >> 15);
        }
        out[i] = pd_clamp(y, -0x7FFF, 0x7FFF);
        if (c->gdrv)
            out[i] = (pd_sample)((out[i] * c->gmk) >> 15);
        ph += inc;
    }
    c->w = w;
    c->ph = ph;
}

const PendelDSP PD_FX_CHORUS = {
    "Chorus", sizeof(cho_t), cho_mem, PD_CHO_PARAMS, CHO_NAMES,
    cho_init, cho_process, cho_reset, cho_set,
};
