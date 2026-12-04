/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* GRAIN: a granular engine over the SAMPLE material. Felucca's own design.
 *
 * Source: the SAMPLE sets (built in, IMA ADPCM in flash) and the user slots USR1..3 (XIP), the
 * same zones across the keyboard as SAMPLE: a note picks its zone, its pitch sets the grain
 * playback rate against the zone's root. Needs eng_sample.c (zones, ADPCM tables, pow2_q16).
 *
 * Decoding: no RAM copy of the source. Grains decode the ADPCM on demand from a seek index: the
 * decoder state (predictor, step index) every GR_SEG = 256 source samples of every zone of the
 * part's SRC, 3 bytes an entry (GR_NIDX entries a part: the retired PERC set needed 1001, the longest
 * factory zone (SYNTH, 275098 samples) needs 1075; zones past the capacity stay silent). A zone always starts at the
 * state (0, 0), so zones index independently. The index is built in the block hook, one entry
 * (256 decodes) per part and block, the zones of the sounding voices first: a 1 s zone is ready
 * in ~60 ms, a set of 24 zones in ~0.7 s. A grain starts at its exact sample: the state of the
 * entry below, then up to 255 decodes skipped. A forward grain then decodes as it plays (one
 * decode per source sample); a reverse grain reads a 128-sample window that it refills from the
 * index as it moves down (about two decodes per source sample). A SRC change or a new upload into
 * the slot (smp_user_gen) rebuilds the index. A source with no data (an empty user slot, a set this build lacks)
 * plays a plain sine voice instead (eng_sample.c smp_sine): no grains, clearly a fallback.
 *
 * Grains: a pool of GR_NG per part, shared by its voices (each voice may hold its share of the
 * pool: GR_NG / sounding voices, at least 2), at most GR_POLY voices. A grain: position, length
 * (SIZE, 10..390 ms), rate (note, PITCH, a random detune), direction, a Hann window (table, linear
 * interpolation) and a level 1 / sqrt(overlap). A voice starts its grains DENS times a second
 * (1..98 /s; SPRD also jitters the interval); POS (0..100 % of the zone, + the track's SHP
 * modulation: an LFO scans, ENV -> SHP sweeps) is the centre, SPRD the random spread around it
 * (SPRD 0: a frozen position). RAND: the random detune (quadratic, up to +-1 octave) and the
 * share of reversed grains (up to 50 %). TONE: an independent, smoothed one-pole low-pass
 * before CUTOFF/RESON. TONE 127 is transparent; FLT modulation retains its existing
 * routing. A grain is fitted into its zone (shortened if the zone is short).
 *
 * Cost bound: the grain rate is capped at 2 source samples per output sample (max 2 decodes, 4
 * for a reverse grain); a grain only starts while the part's grains decode at most GR_LOAD_MAX
 * (8) source samples per output sample in all (a reverse grain counts twice); at most one grain
 * start per voice and block (<= 255 skipped decodes), one index entry per block. Host count, one
 * part, worst settings: ~1050 instructions / sample (~1170 while a 24-zone index builds), against
 * PHASE WIRE 1510, TRIO CHIP CHOIR 1455, WHEEL FULL ORGAN 1413 (8 keys, no sends). State: per part the grain pool, the reverse windows and the index
 * (gr_part_t, in the part's engine memory: engines.c eng_mem), the random numbers outside it (gr_rng: they run on
 * over notes and engine switches); per voice s[0] the zone, s[1] the countdown to the next grain,
 * s[2] filter output, s[3..4] resonant filter state, s[5] TONE sample state,
 * s[6] TONE coefficient Q14; s[7] packed filter fade/last cutoff (-1 fresh). ph[0] is fallback sine phase, ph[1] STUTTER phase. */
/* Production WIN uses the validated tables/morph and original endpoint ramp.
 * Test selectors/fidelity remain separate opt-in experiments. */
#include "grain_tukey.h"
#include "grain_gauss.h"
#if defined(FELUCCA_GRAIN_HYBRID_EXPERIMENT) && FELUCCA_GRAIN_HYBRID_EXPERIMENT && !FELUCCA_GRAIN_FIDELITY_EXPERIMENT
#error "GRAIN hybrid experiment requires fidelity experiment"
#endif
#if defined(FELUCCA_GRAIN_MORPH_EXPERIMENT) && FELUCCA_GRAIN_MORPH_EXPERIMENT && !FELUCCA_GRAIN_WINDOW_EXPERIMENT
#error "GRAIN morph experiment requires the window experiment"
#endif
#if defined(FELUCCA_GRAIN_WINDOW_EXPERIMENT) && FELUCCA_GRAIN_WINDOW_EXPERIMENT
static uint8_t gr_test_window; /* tests set 0=legacy Hann, 1=Tukey, 2=Gaussian before spawning */
#if defined(FELUCCA_GRAIN_MORPH_EXPERIMENT) && FELUCCA_GRAIN_MORPH_EXPERIMENT
static uint8_t gr_test_morph_mode[NPART]; /* 0 off, 1 morph; invalid modes select Hann */
static uint8_t gr_test_morph[NPART] = {64,64,64,64}; /* test controls, never persisted */
#endif
#endif
#define GR_POLY 3                /* voices per part */
#define GR_NG 12                 /* grains per part */
#define GR_SEG_LOG2 8
#define GR_SEG (1u << GR_SEG_LOG2)   /* seek index interval, source samples */
#define GR_NIDX 1075             /* ceil(275098 / 256): full-length SYNTH; fits existing ENG_MEM_PART */
#define GR_MAXZ 32               /* zones per set (a user slot <= 16; the retired PERC had 24) */
#define GR_RB 128                /* reverse window, source samples */
#define GR_STEP_MAX (2u << 16)   /* grain rate cap: 2 source samples per output sample */
#define GR_LOAD_MAX (8u << 16)   /* decodes per output sample of all a part's grains (a reverse grain counts twice) */

/* sin^2(pi i / 256), Q15: the grain window */
static const int16_t GR_HANN[257] = {
    0, 5, 20, 44, 79, 123, 177, 241, 315, 398, 491, 593, 705, 827, 958, 1098,
    1247, 1406, 1573, 1749, 1935, 2128, 2331, 2542, 2761, 2989, 3224, 3468, 3719, 3978, 4244, 4518,
    4799, 5086, 5381, 5682, 5990, 6304, 6624, 6950, 7281, 7618, 7961, 8308, 8660, 9017, 9379, 9744,
    10114, 10487, 10864, 11244, 11628, 12014, 12403, 12794, 13187, 13583, 13980, 14378, 14778, 15178, 15580, 15981,
    16383, 16786, 17187, 17589, 17989, 18389, 18787, 19184, 19580, 19973, 20364, 20753, 21139, 21523, 21903, 22280,
    22653, 23023, 23388, 23750, 24107, 24459, 24806, 25149, 25486, 25817, 26143, 26463, 26777, 27085, 27386, 27681,
    27968, 28249, 28523, 28789, 29048, 29299, 29543, 29778, 30006, 30225, 30436, 30639, 30832, 31018, 31194, 31361,
    31520, 31669, 31809, 31940, 32062, 32174, 32276, 32369, 32452, 32526, 32590, 32644, 32688, 32723, 32747, 32762,
    32767, 32762, 32747, 32723, 32688, 32644, 32590, 32526, 32452, 32369, 32276, 32174, 32062, 31940, 31809, 31669,
    31520, 31361, 31194, 31018, 30832, 30639, 30436, 30225, 30006, 29778, 29543, 29299, 29048, 28789, 28523, 28249,
    27968, 27681, 27386, 27085, 26777, 26463, 26143, 25817, 25486, 25149, 24806, 24459, 24107, 23750, 23388, 23023,
    22653, 22280, 21903, 21523, 21139, 20753, 20364, 19973, 19580, 19184, 18787, 18389, 17989, 17589, 17187, 16786,
    16384, 15981, 15580, 15178, 14778, 14378, 13980, 13583, 13187, 12794, 12403, 12014, 11628, 11244, 10864, 10487,
    10114, 9744, 9379, 9017, 8660, 8308, 7961, 7618, 7281, 6950, 6624, 6304, 5990, 5682, 5381, 5086,
    4799, 4518, 4244, 3978, 3719, 3468, 3224, 2989, 2761, 2542, 2331, 2128, 1935, 1749, 1573, 1406,
    1247, 1098, 958, 827, 705, 593, 491, 398, 315, 241, 177, 123, 79, 44, 20, 5,
    0,
};
/* grain level by overlap (grains sounding at once on average): 1 / sqrt(n), Q15 */
static const int16_t GR_NORM[GR_NG + 1] = {32767, 32767, 23170, 18918, 16384, 14654, 13377,
                                           12385, 11585, 10922, 10362, 9880, 9459};

/* Isolated host prototype only: not enabled by any shipping build profile. */
#ifndef FELUCCA_GRAIN_STEREO_PROTOTYPE
#define FELUCCA_GRAIN_STEREO_PROTOTYPE 0
#endif
#ifndef FELUCCA_GRAIN_STEREO_INTEGRATION
#define FELUCCA_GRAIN_STEREO_INTEGRATION 0
#endif
#ifndef FELUCCA_GRAIN_CLOUD_WIDTH
#define FELUCCA_GRAIN_CLOUD_WIDTH (!FELUCCA_GRAIN_STEREO_INTEGRATION)
#endif
#if FELUCCA_GRAIN_CLOUD_WIDTH && FELUCCA_GRAIN_STEREO_INTEGRATION
#error "CLOUD decorrelation and experimental per-grain stereo are exclusive"
#endif
#if FELUCCA_GRAIN_CLOUD_WIDTH
#include "cloud_width.h"
#define GR_CLOUD_WIDTH_BYTES (sizeof(void*)==8u?584u:580u)
#else
#define GR_CLOUD_WIDTH_BYTES 0u
#endif
#if FELUCCA_GRAIN_STEREO_INTEGRATION
#if !FELUCCA_GRAIN_STEREO_PROTOTYPE
#error "Stereo integration requires the isolated placement prototype"
#endif
#if defined(FELUCCA_GRAIN_FIDELITY_EXPERIMENT) && FELUCCA_GRAIN_FIDELITY_EXPERIMENT
#error "Stereo integration and experimental fidelity are independently qualified"
#endif
typedef struct { int32_t tone_y, last, ic1, ic2; } gr_lr_lane_t;
typedef struct { gr_lr_lane_t lane[2]; uint16_t mix; uint8_t on, reserved; } gr_lr_voice_t;
_Static_assert(sizeof(gr_lr_voice_t)==36,"explicit GRAIN-owned LR history");
#define GR_INTEGRATION_BYTES 880u
#else
#define GR_INTEGRATION_BYTES 0u
#endif
#if FELUCCA_GRAIN_STEREO_PROTOTYPE
#define GR_STEREO_STATE_BYTES 16u
#if defined(FELUCCA_GRAIN_STEREO_ACCOUNTING) && FELUCCA_GRAIN_STEREO_ACCOUNTING
static uint32_t gr_test_decode_calls, gr_test_invalid_reads;
#endif
static uint8_t gr_test_spread[NPART]; /* explicit test selector; not parameter C */
#else
#define GR_STEREO_STATE_BYTES 0u
#endif

typedef struct {
    const smp_zone_t *z;
    uint32_t pos;                /* forward: the next sample to decode; reverse: the index of a */
    int32_t frac;                /* Q16 between a and b */
    uint32_t step;               /* Q16 source samples per output sample */
    uint32_t wph, winc;          /* window phase: one turn = the grain */
    uint32_t left;               /* output samples to go */
    int32_t a, b;                /* the two source samples around the read position */
    int32_t pred, idx;           /* ADPCM state (forward) */
    uint32_t rlo;                /* reverse: the source index of rb[0] */
    int32_t gain;                /* Q15 */
    uint8_t owner;               /* voice index + 1, 0 = free */
    uint8_t rev;
    uint8_t zl;                  /* its zone in the set */
    uint8_t window;              /* spawn-latched 128+WIN, in existing padding */
} gr_grain_t;

/* A bounded sample index and Q16 fraction, not a 16-bit integer packed into Q16. */
#define GR_HEAD_FRAC_BITS 16
#define GR_POS_MAX (127u << 8)
typedef struct {
    uint32_t sample;
    uint16_t frac, target;       /* last admitted POS + SHP, Q8 in 0..127 */
} gr_head_t;

/* Audio-owned DRIFT: Q32 timebase and slewed signed Q24 fraction of zone length. */
typedef struct { uint32_t phase; int32_t displacement; } gr_drift_t;
_Static_assert(sizeof(gr_drift_t) == 8u, "DRIFT owns two 32-bit words per voice");
#define GR_DRIFT_PHASE_STEP 4869u /* per output frame: approximately 20 seconds/turn */
#define GR_DRIFT_LIMIT (1 << 21)  /* displacement bound: +/-1/8 zone */
static void gr_drift_reset(gr_drift_t *d) { d->phase = 0; d->displacement = 0; }
static void gr_drift_tick(gr_drift_t *d, uint32_t n) { d->phase += GR_DRIFT_PHASE_STEP * n; }
#define GR_DRIFT_SLEW 96u /* Q24 units/frame: full-depth return to zero <=0.496 s */
static void gr_drift_update(gr_drift_t *d, int32_t control, uint32_t n)
{
    if (n > CTL) n = CTL;
    uint32_t c = (uint32_t)clamp(control, 0, 100);
    if (c) gr_drift_tick(d, n); /* preserve the foundation's C0 pause */
    uint32_t depth = c * c * 32768u / 10000u;
    int32_t target = sine_i(d->phase) * (int32_t)depth / 512;
    int32_t current = clamp(d->displacement, -GR_DRIFT_LIMIT, GR_DRIFT_LIMIT);
    int32_t step = (int32_t)(GR_DRIFT_SLEW * n);
    d->displacement = current + clamp(target - current, -step, step);
}
/* Relative to zone length, further bounded by the grain's available start domain.
 * Clamp before signed conversion/multiplication, including corrupt INT32_MIN. */
static int32_t gr_drift_offset(const gr_drift_t *d, uint32_t n, uint32_t span)
{
    int32_t q = clamp(d->displacement, -GR_DRIFT_LIMIT, GR_DRIFT_LIMIT);
    int32_t offset = (int32_t)(((int64_t)q * n) / 16777216);
    int32_t bound = (int32_t)((n > 3u && span < n - 3u ? n - 3u - span : 0u) / 8u);
    return clamp(offset, -bound, bound);
}

typedef struct {
    gr_grain_t g[GR_NG];
    int16_t rb[GR_NG][GR_RB];    /* reverse windows */
    int16_t ipred[GR_NIDX];      /* seek index: the state before sample k * GR_SEG of a zone */
    uint8_t iidx[GR_NIDX];
    uint16_t zbase[GR_MAXZ], zcnt[GR_MAXZ], zdone[GR_MAXZ];   /* entries of a zone: first, all, built */
    uint32_t stamp;              /* what the index was built for (user slots: smp_user_gen) */
    uint8_t src;                 /* SRC + 1 the index holds, 0 = none */
    uint8_t nz;
    gr_head_t head[GR_POLY];     /* shared source position per voice */
    uint8_t head_zl[GR_POLY];    /* zone associated with each source head */
    uint8_t win_snapshot;        /* audio-owned block snapshot; existing tail padding */
    gr_drift_t drift[GR_POLY];    /* separate from scanning head, RNG and voice ph/s */
    int32_t stereo_side[2][CTL]; /* audio-owned intrinsic side, separate V-SPRD voice groups */
#if FELUCCA_GRAIN_STEREO_PROTOTYPE
    int8_t pan[GR_NG], pan_pending;
    uint8_t pan_pair_pending, pan_reserved[2]; /* explicit 16-byte target/host layout */
#endif
#if FELUCCA_GRAIN_STEREO_INTEGRATION
    gr_lr_voice_t lr[GR_POLY];
    uint32_t lr_block;
    int32_t lr_work[3][CTL], lr_out[3][CTL]; /* owning core, reused serially per voice */
#endif
#if FELUCCA_GRAIN_CLOUD_WIDTH
    cloud_width_t cloud;
#endif
} gr_part_t;
_Static_assert(sizeof(gr_grain_t) == (sizeof(void *) == 8u ? 64u : 56u), "GRAIN latch must not grow record");
_Static_assert(sizeof(gr_part_t) == (sizeof(void *) == 8u ? 7576u : 7480u) + GR_STEREO_STATE_BYTES + GR_INTEGRATION_BYTES + GR_CLOUD_WIDTH_BYTES, "GRAIN stereo layout within reserved engine region");
ENG_MEM_FITS("GRAIN", sizeof(gr_part_t));
/* No producer is enabled in 244B. Clear full capacity, including short-block tails.
 * Only the owning part's render core may write these buffers. Never share V-SPRD. */
static void gr_stereo_clear(gr_part_t *P)
{
    uint32_t group, i;
    for (group = 0; group < 2; group++)
        for (i = 0; i < CTL; i++) P->stereo_side[group][i] = 0;
}

static int32_t gr_rng[NPART];

static uint32_t gr_part(const track_t *t) { return (uint32_t)(t - trk) % NPART; }
static gr_part_t *gr_of(const track_t *t) { return (gr_part_t *)ENG_MEM(gr_part(t)); }
static uint32_t gr_nz(uint32_t src)
{
    uint32_t f = smp_factory_from_source(src), k = smp_user_from_source(src);
    return f < SMP_NFACTORY ? SMP_SETS[f].nz : k < SMP_USER_SLOTS ? usr_nz[k] : 0;
}
static const smp_zone_t *gr_zone(uint32_t src, uint32_t zl)
{
    uint32_t f = smp_factory_from_source(src), k = smp_user_from_source(src);
    return f < SMP_NFACTORY ? &SMP_ZONES[SMP_SETS[f].z0 + zl] : k < SMP_USER_SLOTS ? &usr_zone[k][zl & 15u] : &SMP_ZONES[0];
}
static uint32_t gr_stamp(uint32_t src)
{
    uint32_t k = smp_user_from_source(src);
    return k >= SMP_USER_SLOTS ? 0u : usr_nz[k] ? smp_user_gen : 0xFFFFFFFFu;
}
static inline uint32_t gr_rnd(const track_t *t) { return noise32(&gr_rng[gr_part(t)]); }
static inline uint32_t gr_scale(uint32_t n, uint32_t f16) { return (n >> 16) * f16 + (((n & 0xFFFFu) * f16) >> 16); }

/* Keep the legacy interior POS mapping; bound its endpoint to the usable domain. */
static uint32_t gr_head_anchor(uint32_t n, uint32_t target)
{
    if (n <= 3u) return 0;
    uint32_t c = gr_scale(n - 1u, target * 65535u / GR_POS_MAX);
    return c < n - 3u ? c : n - 4u;
}
static uint32_t gr_head_target(const track_t *t, const vmod_t *m)
{
    return (uint32_t)clamp((t->p[P_E1] << 8) + m->shape - (64 << 8), 0, GR_POS_MAX);
}
/* Seed once. Apply target deltas only to an admitted grain's candidate head.
 * Saturating control changes retain scan phase/fraction and existing grains. */
static void gr_head_retarget(gr_head_t *h, int fresh, uint32_t n, uint32_t target)
{
    if (n <= 3u) return;
    if (fresh) {
        h->sample = gr_head_anchor(n, target);
        h->frac = 0;
    } else if (h->target != target) {
        uint32_t a = gr_head_anchor(n, target), old = gr_head_anchor(n, h->target);
        if (a >= old) {
            uint32_t d = a - old, room = n - 4u - h->sample;
            h->sample += d < room ? d : room;
        } else {
            uint32_t d = old - a;
            h->sample = d < h->sample ? h->sample - d : 0;
        }
    }
    h->target = (uint16_t)target;
}
/* One advance per voice/block. Avoid adding an overflowing full Q16 position;
 * division is needed only when crossing the end, never in the sample loop. */
static void gr_head_advance(gr_head_t *h, uint32_t domain, uint32_t move)
{
    if (!domain) return;
    uint32_t frac = h->frac + (move & 65535u);
    uint32_t whole = (move >> GR_HEAD_FRAC_BITS) + (frac >> GR_HEAD_FRAC_BITS);
    h->frac = (uint16_t)frac;
    uint32_t room = domain - h->sample;
    h->sample = whole < room ? h->sample + whole : (whole - room) % domain;
}

/* one IMA ADPCM sample of zone z at index pos */
static inline int32_t gr_dec(const smp_zone_t *z, uint32_t pos, int32_t *pred, int32_t *idx)
{
#if FELUCCA_GRAIN_STEREO_PROTOTYPE && defined(FELUCCA_GRAIN_STEREO_ACCOUNTING) && FELUCCA_GRAIN_STEREO_ACCOUNTING
    gr_test_decode_calls++;
    gr_test_invalid_reads += pos >= z->n;
#endif
    uint32_t b = SMP_DATA[z->off + (pos >> 1)], code = (pos & 1u) ? (b >> 4) : (b & 15u);
    int32_t step = IMA_STEP[*idx], vd = step >> 3;
    if (code & 4u)
        vd += step;
    if (code & 2u)
        vd += step >> 1;
    if (code & 1u)
        vd += step >> 2;
    *pred = clamp(*pred + ((code & 8u) ? -vd : vd), -32768, 32767);
    *idx = clamp(*idx + IMA_IDX[code & 7u], 0, 88);
    return *pred;
}

/* the zone of a note (as SAMPLE: the last zone that holds it; a built-in set falls back to its
 * first zone, a user slot stays silent), -1 = none, GR_SINE = the source has no data (smp_sine) */
#define GR_SINE (-2)
static int32_t gr_find(uint32_t src, uint32_t note)
{
    uint32_t i, nz = gr_nz(src);
    int32_t zl = smp_factory_from_source(src) < SMP_NFACTORY ? 0 : -1;
    if (smp_set_missing(src))
        return GR_SINE;
    for (i = 0; i < nz && i < GR_MAXZ; i++) {
        const smp_zone_t *z = gr_zone(src, i);
        if (note >= z->lo && note <= z->hi)
            zl = (int32_t)i;
    }
    return zl;
}

static void gr_reset(gr_part_t *P, uint32_t src, uint32_t stamp)
{
    uint32_t i, tot = 0, nz = gr_nz(src);
    gr_stereo_clear(P);
#if FELUCCA_GRAIN_STEREO_PROTOTYPE
    memset(P->pan, 0, sizeof P->pan);
    P->pan_pending = 0;
    P->pan_pair_pending = 0;
#endif
    P->src = (uint8_t)(src + 1u);
    P->stamp = stamp;
    P->nz = (uint8_t)(nz < GR_MAXZ ? nz : GR_MAXZ);
    for (i = 0; i < GR_NG; i++)
        P->g[i].owner = 0;
    for (i = 0; i < GR_POLY; i++) {
        P->head[i] = (gr_head_t){0};
        P->head_zl[i] = 0xFFu;
        gr_drift_reset(&P->drift[i]);
    }
    for (i = 0; i < P->nz; i++) {
        uint32_t c = (gr_zone(src, i)->n + GR_SEG - 1u) >> GR_SEG_LOG2;
        if (tot + c > GR_NIDX)
            c = 0;                                  /* past the capacity: silent */
        P->zbase[i] = (uint16_t)tot;
        P->zcnt[i] = (uint16_t)c;
        P->zdone[i] = c ? 1u : 0u;
        if (c) {
            P->ipred[tot] = 0;                      /* a zone starts at the state (0, 0) */
            P->iidx[tot] = 0;
        }
        tot += c;
    }
}

/* one index entry: the zone of a sounding voice first, else the first one not done */
static void gr_build(gr_part_t *P, const track_t *t)
{
    uint32_t i, zl = GR_MAXZ, k, e, pos;
    int32_t pred, idx;
    const smp_zone_t *z;
    for (i = 0; i < GR_POLY && zl == GR_MAXZ; i++) {
        int32_t vz = t->v[i].s[0];
        if (t->v[i].active && vz >= 0 && vz < P->nz && P->zdone[vz] < P->zcnt[vz])
            zl = (uint32_t)vz;
    }
    for (i = 0; i < P->nz && zl == GR_MAXZ; i++)
        if (P->zdone[i] < P->zcnt[i])
            zl = i;
    if (zl == GR_MAXZ)
        return;
    z = gr_zone(P->src - 1u, zl);
    k = P->zdone[zl];
    e = P->zbase[zl] + k - 1u;
    pred = P->ipred[e];
    idx = P->iidx[e];
    pos = (k - 1u) << GR_SEG_LOG2;
    for (i = 0; i < GR_SEG; i++)
        gr_dec(z, pos + i, &pred, &idx);
    P->ipred[e + 1u] = (int16_t)pred;
    P->iidx[e + 1u] = (uint8_t)idx;
    P->zdone[zl] = (uint16_t)(k + 1u);
}

/* the decoder at sample p of zone zl (p's entry must be built) */
static void gr_seek(const gr_part_t *P, const smp_zone_t *z, uint32_t zl, uint32_t p, int32_t *pred, int32_t *idx)
{
    uint32_t e = P->zbase[zl] + (p >> GR_SEG_LOG2), q;
    *pred = P->ipred[e];
    *idx = P->iidx[e];
    for (q = p & ~(GR_SEG - 1u); q < p; q++)
        gr_dec(z, q, pred, idx);
}

/* reverse: decode [hi - GR_RB + 1, hi] into the grain's window */
static void gr_fill(const gr_part_t *P, gr_grain_t *g, int16_t *rb, uint32_t zl, uint32_t hi)
{
    uint32_t lo = hi >= GR_RB - 1u ? hi - (GR_RB - 1u) : 0u, q;
    int32_t pred, idx;
    gr_seek(P, g->z, zl, lo, &pred, &idx);
    for (q = lo; q <= hi; q++)
        rb[q - lo] = (int16_t)gr_dec(g->z, q, &pred, &idx);
    g->rlo = lo;
}

/* start a grain of voice vi (zone zl) */
static void gr_spawn_one(gr_part_t *P, const track_t *t, uint32_t vi, uint32_t zl, uint32_t iv, const vmod_t *m, int32_t pitch_offset, int32_t gain_scale)
{
    const int16_t *p = t->p;
    const smp_zone_t *z = gr_zone(P->src - 1u, zl);
    gr_grain_t *g = 0;
    uint32_t i, n = z->n, len, step, span, c, sp, r1 = gr_rnd(t), r2 = gr_rnd(t), ov, rev;
    int32_t d16, amt, pos;
    for (i = 0; i < GR_NG && !g; i++)
        if (!P->g[i].owner)
            g = &P->g[i];
    if (!g || n < 8u || !P->zcnt[zl])
        return;
    /* Personality-specific grain length. */
    len = (441u * pow2_q16(p[P_E2] * 8)) >> 16;
    if ((uint32_t)p[P_GTYPE] == 1u) {
        uint32_t hold = (uint32_t)p[P_GA];
        len = (len * (128u + hold * 3u)) / 128u;
    }
    /* rate: the note against the zone's root, PITCH, the random detune (RAND^2, up to +-1 oct) */
    amt = p[P_E6] * p[P_E6] * 192 / (127 * 127);
    d16 = m->pitch16 - z->root16 + p[P_E4] * 16 + pitch_offset + (((int32_t)(r1 & 0xFFFFu) - 32768) * amt >> 15);
    /* SPARKLE: replace occasional base grains with an octave accent, never
     * add a grain or boost gain. Reuse r2's unused high bits (position uses low
     * bits), so C0 and other personalities retain the exact RNG stream.
     * Probability C/200: 0..50%; the existing harmony interval is untouched.
     * Captured in step at spawn; live edits cannot retune active grains. */
    if ((uint32_t)p[P_GTYPE] == 3u && !pitch_offset && p[P_GRC] > 0) {
        uint32_t sparkle = p[P_GRC] > 100 ? 100u : (uint32_t)p[P_GRC];
        if ((r2 >> 16) * 200u < sparkle * 65536u) d16 += 12 * 16;
    }
    step = (pow2_q16(clamp(d16, -1536, 576)) >> 8) * (z->rate >> 8);
    /* Allocator UNISON fine is a rate factor in 1/4096, not a semitone offset.
     * Use only its voice term: m->fine also includes unrelated TUNE/bend residuals.
     * Wide multiplication retains low-rate precision; apply before the existing cap. */
    if (t->v[vi].fine)
        step = (uint32_t)(((uint64_t)step * (uint32_t)(4096 + t->v[vi].fine)) >> 12);
    step = step > GR_STEP_MAX ? GR_STEP_MAX : step < 256u ? 256u : step;
    rev = ((r1 >> 16) & 255u) < (uint32_t)p[P_E6];  /* RAND 127: half of them */
    /* Reverse's negative fractional accumulator advances by ceil, forward by floor. */
    span = (uint32_t)(((uint64_t)len * step + (rev ? 65535u : 0u)) >> 16);
    if (span > n - 3u) {                            /* a short zone: shorter grain */
        span = n - 3u;
        /* Aligned steps keep the exact old 32-bit divide; other rates need all bits. */
        len = (step & 255u) ? (uint32_t)(((uint64_t)span << 16) / step)
                           : (span << 8) / (step >> 8);
    }
    if (len < 16u)
        return;
    /* position: POS (+ the SHP modulation) is the centre, SPRD the random spread */
    gr_head_t head = P->head[vi];
    gr_head_retarget(&head, P->head_zl[vi] != zl, n, gr_head_target(t, m));
    c = head.sample;
    sp = gr_scale(n, (uint32_t)p[P_E5] * 516u);
    if ((uint32_t)p[P_GTYPE] == 0u)
        sp = gr_scale(n, (uint32_t)p[P_GB] * 516u);
    else if ((uint32_t)p[P_GTYPE] == 1u)
        sp = gr_scale(n, (uint32_t)p[P_GB] * (uint32_t)p[P_GB] * 4u);
    pos = (int32_t)c + (int32_t)gr_scale(sp, r2 & 0xFFFFu) - (int32_t)(sp >> 1);
    /* CHAOS: bounded, quadratic source fragmentation, never timing or pitch.
     * Reuse r2's high bits; legacy SPRD uses its low bits. Existing forward/
     * reverse fitting below owns the final bounds. C0 is the exact old path. */
    if ((uint32_t)p[P_GTYPE] == 2u && p[P_GRC] > 0) {
        uint32_t chaos = p[P_GRC] > 100 ? 100u : (uint32_t)p[P_GRC];
        uint32_t width = gr_scale(n, chaos * chaos * 32768u / 10000u);
        pos += (int32_t)gr_scale(width, r2 >> 16) - (int32_t)(width >> 1);
    }
    /* DRIFT changes only future FROZEN grain starts, never head or playback rate.
     * A C0 release tail is applied until the owned displacement reaches zero. */
    if ((uint32_t)p[P_GTYPE] == 1u && vi < GR_POLY && P->drift[vi].displacement)
        pos += gr_drift_offset(&P->drift[vi], n, span);
    if (rev)
        pos = clamp(pos, (int32_t)span, (int32_t)n - 2);
    else
        pos = clamp(pos, 0, (int32_t)(n - 3u - span));
    if ((uint32_t)pos >> GR_SEG_LOG2 >= P->zdone[zl])
        return;                                     /* not indexed yet */
    for (i = 0, c = step << rev; i < GR_NG; i++)    /* the part's decode load: a cap on the cost */
        if (P->g[i].owner)
            c += P->g[i].step << P->g[i].rev;
    if (c > GR_LOAD_MAX)
        return;
#if FELUCCA_GRAIN_STEREO_PROTOTYPE
    /* Commit placement only after all admission checks. The next admitted
     * CLOUD grain mirrors the first; rejection never consumes a pair. */
    {
        uint32_t width = gr_test_spread[gr_part(t)];
        int32_t pan = 0;
        if ((uint32_t)p[P_GTYPE] == 0u && width && width <= 100u) {
            if (P->pan_pair_pending) {
                pan = P->pan_pending;
                P->pan_pending = 0;
                P->pan_pair_pending = 0;
            } else {
                pan = (int32_t)(((r2 >> 16) & 63u) + 1u) * (int32_t)width / 100;
                if (r2 & 0x80000000u) pan = -pan;
                P->pan_pending = (int8_t)-pan;
                P->pan_pair_pending = 1;
            }
        } else { P->pan_pending = 0; P->pan_pair_pending = 0; }
        P->pan[g - P->g] = (int8_t)pan; /* always replace stale slot placement */
    }
#endif
    P->head[vi] = head;
    P->head_zl[vi] = (uint8_t)zl;
    g->z = z;
    g->step = step;
    g->frac = 0;
    g->wph = 0;
    g->window = (uint8_t)(128u + (P->win_snapshot <= 127u ? P->win_snapshot : 64u));
#if defined(FELUCCA_GRAIN_WINDOW_EXPERIMENT) && FELUCCA_GRAIN_WINDOW_EXPERIMENT
    g->window = gr_test_window <= 2u ? gr_test_window : 0u;
#if defined(FELUCCA_GRAIN_MORPH_EXPERIMENT) && FELUCCA_GRAIN_MORPH_EXPERIMENT
    uint32_t part = gr_part(t);
    if (gr_test_morph_mode[part])
        g->window = gr_test_morph_mode[part] == 1u && gr_test_morph[part] <= 127u
                  ? (uint8_t)(128u + gr_test_morph[part]) : 0u;
#endif
#endif
    g->winc = 0xFFFFFFFFu / len;
    g->left = len;
    g->rev = (uint8_t)rev;
    g->zl = (uint8_t)zl;
    ov = len / (iv ? iv : 1u);
    g->gain = GR_NORM[ov < 1u ? 1u : ov > GR_NG ? GR_NG : ov];
    g->gain = mulq15(g->gain, gain_scale);
    g->owner = (uint8_t)(vi + 1u);
    if (rev) {
        int16_t *rb = P->rb[g - P->g];
        g->pos = (uint32_t)pos;
        gr_fill(P, g, rb, zl, (uint32_t)pos + 1u);
        g->a = rb[g->pos - g->rlo];
        g->b = rb[g->pos + 1u - g->rlo];
    } else {
        gr_seek(P, z, zl, (uint32_t)pos, &g->pred, &g->idx);
        g->a = gr_dec(z, (uint32_t)pos, &g->pred, &g->idx);
        g->b = gr_dec(z, (uint32_t)pos + 1u, &g->pred, &g->idx);
        g->pos = (uint32_t)pos + 2u;
    }
}

static void gr_spawn(gr_part_t *P, const track_t *t, uint32_t vi, uint32_t zl, uint32_t iv, const vmod_t *m)
{
    const int16_t *p = t->p;
    gr_spawn_one(P, t, vi, zl, iv, m, 0, 32767);
    if ((uint32_t)p[P_GTYPE] == 3u && p[P_GB] > 0) {
        int32_t interval = (7 + ((int32_t)p[P_GA] * 12 / 127)) * 16;
        gr_spawn_one(P, t, vi, zl, iv, m, interval, (int32_t)p[P_GB] * 258);
    }
}

static inline int32_t gr_win(uint32_t wph)         /* the Hann window, Q15 */
{
    uint32_t wi = wph >> 24;
    return GR_HANN[wi] + (((GR_HANN[wi + 1u] - GR_HANN[wi]) * (int32_t)((wph >> 9) & 0x7FFFu)) >> 15);
}

#include "grain_morph.h"
static inline int32_t gr_morph_win(uint32_t morph, uint32_t phase)
{
    if (morph > 127u || morph == 64u) return gr_win(phase);
    if (!morph) return gr_gauss_win(phase);
    if (morph == 127u) return gr_tukey_win(phase);
    return morph < 64u ? gr_morph_mix(morph, gr_gauss_win(phase), gr_win(phase))
                       : gr_morph_mix(morph, gr_win(phase), gr_tukey_win(phase));
}
/* Shared production evaluator; retain the historical helper name for probes.
 * Low tags 0/1/2 also preserve the existing explicit experimental selectors. */
static inline int32_t gr_experiment_win(const gr_grain_t *g, uint32_t phase)
{
    if (g->window & 128u) return gr_morph_win(g->window & 127u, phase);
    return g->window == 1u ? gr_tukey_win(phase) : g->window == 2u ? gr_gauss_win(phase) : gr_win(phase);
}
#define GR_RENDER_WIN(g, phase) gr_experiment_win((g), (phase))

/* one grain into acc; returns 0 when it ended. The window (times the grain's level) is a
 * linear ramp over the block between its exact values at the block's ends. */
static int gr_run_block(gr_part_t *P, gr_grain_t *g, int32_t *acc, uint32_t n)
{
    uint32_t i, m = n < g->left ? n : g->left, step = g->step, pos = g->pos;
    int32_t a = g->a, b = g->b, frac = g->frac, w0, w1, wq, dq;
    const smp_zone_t *z = g->z;
    w0 = mulq15(GR_RENDER_WIN(g, g->wph), g->gain);
    g->wph += g->winc * m;
    g->left -= m;
    w1 = g->left ? mulq15(GR_RENDER_WIN(g, g->wph), g->gain) : 0;
    wq = w0 * 1024;
    /* Exact division by four, including negative slopes, without a runtime
     * divide in the common short-grain fragment. */
    dq = m == CTL ? ((w1 - w0) * 1024) >> CTL_LOG2
       : m == 4u ? (w1 - w0) * 256
       : m ? (w1 - w0) * 1024 / (int32_t)m : 0;
    if (!g->rev) {
        int32_t pred = g->pred, idx = g->idx;
        for (i = 0; i < m; i++) {
            int32_t s = a + (((b - a) * (frac >> 1)) >> 15);
            acc[i] += (s * (wq >> 10)) >> 15;
            wq += dq;
            frac += (int32_t)step;
            while (frac >= 65536) {
                frac -= 65536;
                a = b;
                b = pos < z->n ? gr_dec(z, pos++, &pred, &idx) : a;
            }
        }
        g->pred = pred;
        g->idx = idx;
    } else {
        int16_t *rb = P->rb[g - P->g];
        for (i = 0; i < m; i++) {
            int32_t s = a + (((b - a) * (frac >> 1)) >> 15);
            acc[i] += (s * (wq >> 10)) >> 15;
            wq += dq;
            frac -= (int32_t)step;
            while (frac < 0) {
                frac += 65536;
                b = a;
                if (pos) {                          /* (fitted: always) */
                    pos--;
                    if (pos < g->rlo)
                        gr_fill(P, g, rb, g->zl, pos);
                }
                a = rb[pos - g->rlo];
            }
        }
    }
    g->pos = pos;
    g->a = a;
    g->b = b;
    g->frac = frac;
    if (!g->left)
        g->owner = 0;
    return g->left != 0;
}

/* A whole <=32-frame grain can fit between two zero window endpoints. Only
 * those grains use <=4-frame ramps, sampling the window interior. winc is
 * immutable: a long grain's short tail keeps the exact legacy path. Reuse the
 * decoder unchanged; at most eight fragments for the normal CTL=32 call. */
static int gr_run(gr_part_t *P, gr_grain_t *g, int32_t *acc, uint32_t n)
{
    if (g->winc < UINT32_MAX / 32u || !g->left || !n)
        return gr_run_block(P, g, acc, n);
    uint32_t done = 0;
    while (done < n && g->left) {
        uint32_t fragment = n - done;
        if (fragment > 4u) fragment = 4u;
        gr_run_block(P, g, acc + done, fragment);
        done += fragment;
    }
    return g->left != 0;
}

#if FELUCCA_GRAIN_STEREO_PROTOTYPE && !FELUCCA_GRAIN_STEREO_INTEGRATION
/* One decoder traversal into bounded scratch; no filter/effect or scheduler.
 * Doubled components M2=L+R, S2=L-R preserve exact integer reconstruction.
 * Signed attenuation truncates toward zero, so neither channel exceeds x. */
static int gr_run_stereo_probe(gr_part_t *P, gr_grain_t *g, int32_t *mid2,
                               int32_t *side2, uint32_t n)
{
    int32_t sample[CTL] = {0};
    uint32_t i;
    if (n > CTL) return 0;
    int32_t pan = clamp(P->pan[g - P->g], -64, 64);
    int alive = gr_run(P, g, sample, n);
    for (i = 0; i < n; i++) {
        int32_t x = sample[i], q = x * (pan < 0 ? -pan : pan);
        int32_t attenuation = q < 0 ? -((-q) >> 6) : q >> 6;
        int32_t l = x - (pan > 0 ? attenuation : 0);
        int32_t r = x - (pan < 0 ? attenuation : 0);
        mid2[i] += l + r;
        side2[i] += l - r;
    }
    return alive;
}
#endif

#if defined(FELUCCA_GRAIN_FIDELITY_EXPERIMENT) && FELUCCA_GRAIN_FIDELITY_EXPERIMENT
#include "grain_fidelity.h"
#if defined(FELUCCA_GRAIN_HYBRID_EXPERIMENT) && FELUCCA_GRAIN_HYBRID_EXPERIMENT
#include "grain_hybrid.h"
#endif
#endif

/* Q14 one-pole: ~72 Hz at 0, ~760 Hz at 64, unity/exact bypass at 127.
 * Coefficients are computed once per block, independently of FLT/CUTOFF/RESON. */
#define GR_TONE_UNITY 16384
static int32_t gr_tone_coef(int32_t tone)
{
    return tone == 127 ? GR_TONE_UNITY : (int32_t)(pow2_q16(-(127 - tone) * 10) >> 2);
}
static void gr_tone(voice_t *v, int32_t *acc, uint32_t n, int32_t target)
{
    int32_t a = v->s[6], y = v->s[5];
    if (!n) return;
    if (a == GR_TONE_UNITY && target == GR_TONE_UNITY) {
        /* Track the input for click-free re-entry, without touching bypass audio. */
        v->s[5] = clamp(acc[n - 1u], -65535, 65535);
        return;
    }
    for (uint32_t i = 0; i < n; i++) {
        int32_t d = target - a;
        /* ~5.8 ms time constant; minimum step converges exactly, including bypass. */
        if (d) {
            int32_t step = (d < 0 ? -d : d) >> 8;
            if (!step) step = 1;
            a += d < 0 ? -step : step;
        }
        int32_t x = clamp(acc[i], -65535, 65535);
        /* |x-y| <= 131070, a <= 16384: product fits signed int32. Division
         * truncates symmetrically (no negative-shift bias). Convex update is stable. */
        y += ((x - y) * a) / GR_TONE_UNITY;
        if (a != GR_TONE_UNITY) acc[i] = y;
    }
    v->s[5] = y;
    v->s[6] = a;
}

static void grain_note_on(track_t *t, voice_t *v)
{
    gr_part_t *P = gr_of(t);
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE, i;
    int32_t old_zone = v->s[0];
    v->s[0] = gr_find((uint32_t)t->p[P_E0] % SMP_NALL, v->note);
    if (vi < GR_POLY && (!v->env || old_zone != v->s[0])) gr_drift_reset(&P->drift[vi]);
    P->head[vi] = (gr_head_t){0};
    P->head_zl[vi] = 0xFFu;
    v->s[1] = 0;                                    /* the first grain at once */
    v->ph[0] = 0;                                   /* (the sine's phase: no data) */
#if FELUCCA_GRAIN_STEREO_INTEGRATION
    if (!v->env && vi<GR_POLY) memset(&P->lr[vi],0,sizeof P->lr[vi]);
#endif
    if (!v->env) {                                  /* a fresh voice: no grains left from before */
        for (i = 0; i < GR_NG; i++)
            if (P->g[i].owner == vi + 1u)
                P->g[i].owner = 0;
        v->s[2] = 0;
        v->s[3] = 0;  /* reset SVF integrators for a fresh voice */
        v->s[4] = 0;
        v->s[5] = 0;
        v->s[6] = gr_tone_coef(t->p[P_E7]);
        v->s[7] = -1; /* first render may start fully wet; no preceding dry audio */
    }
}

/* per part and block: the index follows SRC (and a new upload), grains of ended voices go,
 * one index entry is built */
static void grain_block(track_t *t)
{
    gr_part_t *P = gr_of(t);
    uint32_t src = (uint32_t)t->p[P_E0] % SMP_NALL, st = gr_stamp(src), i;
    if (!gr_rng[gr_part(t)])
        gr_rng[gr_part(t)] = 0x2545F491;
    if (P->src != src + 1u || P->stamp != st) {
        gr_reset(P, src, st);
        for (i = 0; i < NVOICE; i++)
            if (t->v[i].active)
                t->v[i].s[0] = gr_find(src, t->v[i].note);
    }
    for (i = 0; i < GR_NG; i++)
        if (P->g[i].owner && !t->v[(P->g[i].owner - 1u) % NVOICE].active)
            P->g[i].owner = 0;
    for (i = 0; i < GR_POLY; i++)
        if ((P->drift[i].phase || P->drift[i].displacement) &&
            (!t->v[i].active || t->v[i].s[0] < 0 || t->v[i].s[0] >= P->nz ||
             (uint32_t)t->p[P_GTYPE] != 1u)) gr_drift_reset(&P->drift[i]);
#if FELUCCA_GRAIN_STEREO_INTEGRATION
    for (i=0;i<GR_POLY;i++) if (!t->v[i].active) memset(&P->lr[i],0,sizeof P->lr[i]);
#endif
    gr_build(P, t);
    /* track_render calls this once after mod_begin, before all voices. Main
     * control writers cannot run during the audio ISR/C1 job; TIMER5 defers
     * MIDI/USB polling while in_audio. C1 job barriers publish track parameters.
     * No writer touches this snapshot or grain latches except the owning part.
     * Read one aligned int16, then use the same sanitized byte for every spawn
     * in this block (including both SHIMMER grains). No volatile-as-lock. */
    uint32_t win = (uint32_t)t->p[P_GWIN];
    P->win_snapshot = (uint8_t)(t->eng_req % NENGINES == ENGI_GRAIN && win <= 127u ? win : 64u);
}

/* Preserve voice_amp's two Q15 roundings without resonant signed overflow.
 * Saturate only an unrepresentable final buffer sum, never the filter signal. */
static int32_t gr_output(int32_t previous, int32_t sample, const vmod_t *m, uint32_t i)
{
    int64_t gained = ((int64_t)sample * amp_at(m, i)) >> 15;
    int64_t sum = (int64_t)previous + ((gained * VOICE_FS) >> 15) * 2;
    return sum > INT32_MAX ? INT32_MAX : sum < INT32_MIN ? INT32_MIN : (int32_t)sum;
}

/* A 256-sample (~5.8 ms) linear dry/wet fade. s[7] owns a 9-bit
 * weight plus the last nonzero cutoff+50. A polarity reversal goes through
 * dry before starting the other filter. Keep integrators until fully dry;
 * only then reset, so re-entry never exposes a reset at full wet gain.
 * No voice/part growth and no changes to steady nonzero coefficients. */
#define GR_FILTER_FADE 256u
static void gr_filter(voice_t *v, const int32_t *acc, int32_t *out, uint32_t n,
                      const vmod_t *m, int32_t cutoff, int32_t resonance)
{
    uint32_t state = (uint32_t)v->s[7];
    uint32_t wet = state & 511u;
    int32_t running = (int32_t)(state >> 9) - 50;
    if (v->s[7] < 0 || wet > GR_FILTER_FADE || running < -50 || running > 50 || !running) {
        running = cutoff;
        wet = v->s[7] < 0 && cutoff ? GR_FILTER_FADE : 0u;
    }
    if (!wet) {
        v->s[2] = v->s[3] = v->s[4] = 0;
        running = cutoff;
    }
    if (!running) { /* settled exact dry path, including the amplitude ramp */
        for (uint32_t i = 0; i < n; i++)
            out[i] = gr_output(out[i], clamp(acc[i], -65535, 65535), m, i);
        v->s[7] = 0;
        return;
    }
    int toward = cutoff && ((cutoff < 0) == (running < 0));
    if (toward) running = cutoff;
    /* Keep the established frequency bounds: increasing magnitude lowers
     * the LP cutoff and raises the HP cutoff. Zero retains exact dry bypass. */
    int32_t cut = running < 0
        ? (46 << 8) + ((50 + running) * (54 << 8) / 50)
        : (40 << 8) + (running * (60 << 8) / 50);
    int32_t ic1 = v->s[3], ic2 = v->s[4], y = v->s[2];
    int32_t k = 8192 - resonance * 7600 / 127;
    tsvf_t fc;
    tsvf_coef(&fc, cut, resonance);
    for (uint32_t i = 0; i < n; i++) {
        int32_t x = clamp(acc[i], -65535, 65535);
        int32_t old_ic1 = ic1;
        int32_t lp = tsvf_lp(&fc, x, &ic1, &ic2);
        int32_t bp = (ic1 + old_ic1) >> 1;
        int32_t hp = x - ((k * bp) >> 12) - lp;
        y = running < 0 ? lp : hp; /* negative LP, positive HP; no cascaded LP in HP mode */
        /* Wide intermediate: filter excursions may exceed the dry accumulator.
         * Division by constant preserves exact dry/wet endpoints and bounds. */
        int32_t mixed = wet == GR_FILTER_FADE ? y :
            x + (int32_t)(((int64_t)y - x) * wet / GR_FILTER_FADE);
        out[i] = gr_output(out[i], mixed, m, i);
        if (toward) { if (wet < GR_FILTER_FADE) wet++; }
        else if (wet) wet--;
    }
    if (!wet) { v->s[2] = v->s[3] = v->s[4] = 0; }
    else { v->s[2] = y; v->s[3] = ic1; v->s[4] = ic2; }
    v->s[7] = (int32_t)(wet | (uint32_t)(running + 50) << 9);
}

/* Symmetric edges wholly inside the original opening. Up to 64 samples
 * (~1.45 ms at 44.1 kHz); narrow openings form a bounded triangle instead.
 * A short closed interval caps the ramps too, preserving near-full duty.
 * One-/two-sample pulses retain half gain, not an all-zero envelope. */
static void gr_stutter_gate(int32_t *acc, uint32_t n, uint32_t start,
                            uint32_t period, uint32_t on)
{
    if (on == period) return;                   /* GATE 127: exact continuous output */
    if (!on) { memset(acc, 0, n * sizeof *acc); return; }
    uint32_t fade = (on + 1u) / 2u;
    if (fade > period - on) fade = period - on;
    if (fade > 64u) fade = 64u;
    if (fade < 2u) fade = 2u;
    uint32_t step = (65536u + fade - 1u) / fade; /* reciprocal once per block */
    for (uint32_t i = 0; i < n; i++) {
        uint32_t phase = (start + i) % period;
        if (phase >= on) acc[i] = 0;
        else {
            uint32_t edge = phase + 1u;
            if (edge > on - phase) edge = on - phase;
            if (edge < fade) {
                /* Wide product and signed-symmetric nearest rounding. Tiny
                 * one-/two-sample pulses do not round entirely to zero. */
                int64_t scaled = (int64_t)acc[i] * (edge * step);
                scaled += scaled < 0 ? -32768 : 32768;
                acc[i] = (int32_t)(scaled / 65536);
            }
        }
    }
}

#if FELUCCA_GRAIN_STEREO_INTEGRATION
#include "grain_stereo_integrated.h"
#endif

/* Matrix-owned runtime slew, defined in mod.c after the engines. No ABI change. */
static void gr_matrix_filter_targets(track_t*,voice_t*,int32_t*,int32_t*);
static void grain_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    gr_part_t *P = gr_of(t);
    const int16_t *p = t->p;
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE, i, mine = 0, nact = 0, iv;
    int32_t zl = v->s[0], acc[CTL];
    /* Combine the saved/step-locked bipolar cutoff with per-voice
     * LFO, envelope and modulation-matrix filter destinations. */
    int32_t cutoff = clamp((int32_t)p[P_GCUT] + m->cutoff / 256, -50, 50);
    uint32_t fallback = (zl == GR_SINE);

    if (n > CTL)
        n = CTL;

#if FELUCCA_GRAIN_STEREO_INTEGRATION
    uint32_t stereo=gr_lr_begin(t,v,vi);
    if(stereo) memset(P->lr_work,0,sizeof P->lr_work);
#endif
    for (i = 0; i < n; i++)
        acc[i] = 0;

    if (fallback) {
        uint32_t ph = v->ph[0];
        uint32_t inc = pitch_inc((uint32_t)clamp(m->pitch16 + p[P_E4] * 16, 0, 2047));
        for (i = 0; i < n; i++) {
            acc[i] = sine_i(ph) >> 1;
            ph += inc;
        }
        v->ph[0] = ph;
    } else {
        if (zl < 0 || zl >= P->nz || P->src != (uint32_t)p[P_E0] % SMP_NALL + 1u) {
            if (zl < 0)
                v->active = 0;
#if FELUCCA_GRAIN_STEREO_INTEGRATION
            if(vi<GR_POLY) memset(&P->lr[vi],0,sizeof P->lr[vi]);
#endif
            return;
        }

        if (vi < GR_POLY && (uint32_t)p[P_GTYPE] == 1u &&
            (p[P_GRC] > 0 || P->drift[vi].displacement))
            gr_drift_update(&P->drift[vi], p[P_GRC], n);

        for (i = 0; i < GR_POLY; i++)
            nact += t->v[i].active;
        for (i = 0; i < GR_NG; i++)
            if (P->g[i].owner == vi + 1u)
#if FELUCCA_GRAIN_STEREO_INTEGRATION
                if(stereo) mine+=gr_run_lr(P,&P->g[i],acc,n);
                else mine+=gr_run(P,&P->g[i],acc,n);
#elif defined(FELUCCA_GRAIN_FIDELITY_EXPERIMENT) && FELUCCA_GRAIN_FIDELITY_EXPERIMENT
#if defined(FELUCCA_GRAIN_HYBRID_EXPERIMENT) && FELUCCA_GRAIN_HYBRID_EXPERIMENT
                mine += gr_run_envelope(P,&P->g[i],acc,n,gr_test_fidelity[gr_part(t)],gr_test_fidelity[gr_part(t)]==3u?gr_test_hybrid_cap[gr_part(t)]:gr_test_fidelity_cap[gr_part(t)],gr_test_hybrid_threshold[gr_part(t)],gr_test_hybrid_opt[gr_part(t)]);
#else
                mine += gr_run_fidelity(P, &P->g[i], acc, n, gr_test_fidelity[gr_part(t)], gr_test_fidelity_cap[gr_part(t)]);
#endif
#else
                mine += gr_run(P, &P->g[i], acc, n);
#endif

        /* STRETCH sets base scanning; CLOUD DRIFT scales it, never grain pitch. */
        if (P->head_zl[vi] == (uint8_t)zl) {
            const smp_zone_t *hz = gr_zone(P->src - 1u, (uint32_t)zl);
            int32_t hd16 = m->pitch16 - hz->root16 + p[P_E4] * 16;
            uint32_t hs = (pow2_q16(clamp(hd16, -1536, 576)) >> 8) * (hz->rate >> 8);
            uint32_t factor = pow2_q16(-(int32_t)p[P_GFILTER_RSVD1] * 10);
            uint32_t move;
            if (hs > 65535u) hs = 65535u;
            move = ((hs >> 8) * (factor >> 8)) * n;
            /* DRIFT/64: exact stop at 0, neutral at 64, 1.984375x at 127.
             * move <= 255*256*CTL; with CTL=32, move*127 < 2^28. */
            if ((uint32_t)p[P_GTYPE] == 0u)
                move = (move * (uint32_t)p[P_GA]) >> 6;
            gr_head_advance(&P->head[vi], hz->n > 3u ? hz->n - 3u : 0u, move);
        }

        v->s[1] -= (int32_t)n;
        if (v->s[1] <= 0) {
            /* The next grain: DENS a second, 1..98 /s (SPRD jitters the interval). */
            iv = (44100u * pow2_q16(-p[P_E3] * 10)) >> 16;
            if ((uint32_t)p[P_GTYPE] == 2u) {
                uint32_t rate = (uint32_t)p[P_GA];
                iv = (iv * (256u - rate * 3u / 2u)) / 256u;
                if (iv < 64u) iv = 64u;
            }
            uint32_t r = gr_rnd(t);
            int32_t j = (((int32_t)(r & 0xFFFFu) - 32768) * p[P_E5]) / 254;
            v->s[1] += (int32_t)iv + mulq15((int32_t)iv, j);
            if (v->s[1] < 0)
                v->s[1] = 0;
            if (mine < (nact > 1u ? (GR_NG / nact > 2u ? GR_NG / nact : 2u) : GR_NG))
                gr_spawn(P, t, vi, (uint32_t)zl, iv, m);
        }

        /* STUTTER gate. */
        if ((uint32_t)p[P_GTYPE] == 2u) {
            uint32_t gate = (uint32_t)p[P_GB];
            uint32_t period = 128u + (127u - (uint32_t)p[P_GA]) * 12u;
            uint32_t on = (period * gate) / 127u;
            gr_stutter_gate(acc, n, v->ph[1], period, on);
            v->ph[1] += n;
        }
    }

#if FELUCCA_GRAIN_STEREO_INTEGRATION
    if(stereo) {
        if(fallback) for(i=0;i<n;i++)P->lr_work[0][i]=P->lr_work[1][i]=acc[i];
        if((uint32_t)p[P_GTYPE]==2u) {
            uint32_t period=128u+(127u-(uint32_t)p[P_GA])*12u,on=period*(uint32_t)p[P_GB]/127u;
            gr_stutter_gate(P->lr_work[0],n,v->ph[1]-n,period,on);
            gr_stutter_gate(P->lr_work[1],n,v->ph[1]-n,period,on);
        }
        gr_lr_finish(t,v,out,acc,n,m,cutoff);
        return;
    }
#endif
    gr_tone(v, acc, n, gr_tone_coef(p[P_E7]));

    int32_t resonance=p[P_GRES];
#if !FELUCCA_GRAIN_STEREO_INTEGRATION
    gr_matrix_filter_targets(t,v,&cutoff,&resonance);
#endif
    gr_filter(v, acc, out, n, m, cutoff, resonance);
}

static const preset_t GRAIN_PRESETS[] = {
    /* name, {SRC, POS, SIZE, DENS, PTCH, SPRD, RAND, TONE}, {A D S R}, fenv, mono */
    {"CLOUD PAD", {0, 50, 92, 88, 0, 40, 14, 100}, {70, 90, 120, 90}, 0, 0, FX(0, 40, 25, 85), PAT(5)},
    {"GLITCH", {2, 64, 24, 112, 0, 100, 90, 127}, {0, 70, 100, 30}, 0, 0, FX(10, 0, 50, 25), PAT(4)},
    {"FROZEN", {14, 40, 108, 72, 0, 0, 10, 92}, {50, 100, 127, 100}, 0, 0, FX(0, 30, 20, 95), PAT(5)},
    {"SHIMMER", {13, 30, 70, 100, 12, 30, 24, 110}, {30, 90, 110, 90}, 0, 0, FX(0, 50, 40, 90), PAT(7)},
};

/* Private adapter: mono adds n frames; group selects the future intrinsic-side
 * lane (not L/R interleaving). Invalid lengths/groups are rejected without writes.
 * All controls, including positive C, still use the original mono renderer. */
static void grain_render_transport(track_t *t, voice_t *v, int32_t *mono,
                                   uint32_t n, const vmod_t *m, uint32_t group)
{
    if (n > CTL || group > 1u) return;
    grain_render(t, v, mono, n, m);
}

#if FELUCCA_GRAIN_STEREO_PROTOTYPE && !FELUCCA_GRAIN_STEREO_INTEGRATION
/* Isolated dry test entry, never called by track_render or a shipping callback.
 * Caller clears mid2; side lane is additive after gr_stereo_clear. Only this
 * part's render owner may call; transport views have their usual lifetime. */
static void grain_stereo_probe_transport(track_t *t, uint32_t owner,
                                         int32_t *mid2, uint32_t n, uint32_t group)
{
    if (n > CTL || group > 1u || owner < 1u || owner > GR_POLY ||
        t->engine != ENGI_GRAIN || eng_mem_owner[gr_part(t)] != ENGI_GRAIN + 1u) return;
    gr_part_t *P = gr_of(t);
    for (uint32_t i = 0; i < GR_NG; i++)
        if (P->g[i].owner == owner)
            gr_run_stereo_probe(P, &P->g[i], mid2, P->stereo_side[group], n);
}
#endif

static const engine_t ENG_GRAIN = {
    .name = "GRAIN",
    .page_title = {"GRAN", "SPRY"},
    .edit = {
        {"SRC", F_ENUM, 0, SMP_NALL - 1, 0, SMP_ALL_NAMES, 0},
        {"POS", F_PCT, 0, 127, 32, 0, 0},
        {"SIZE", F_PCT, 0, 127, 80, 0, 0},
        {"DENS", F_PCT, 0, 127, 80, 0, 0},
        {"PTCH", F_SEMI, -24, 24, 0, 0, 0},
        {"SPRD", F_PCT, 0, 127, 30, 0, 0},
        {"RAND", F_PCT, 0, 127, 10, 0, 0},
        {"TONE", F_PCT, 0, 127, 127, 0, 0},
    },
    .presets = GRAIN_PRESETS,
    .npresets = NELEM(GRAIN_PRESETS),
    .note_on = grain_note_on,
    .render = grain_render,
    .knob = {P_E1, P_E2, P_GFILTER_RSVD1, P_E5},
    .poly = GR_POLY,
    .block = grain_block,
    .mem = sizeof(gr_part_t),
};
