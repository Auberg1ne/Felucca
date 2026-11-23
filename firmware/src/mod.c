/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Modulation matrix: per track four slots, each SRC -> DST by AMT (-64..63), added to the fixed
 * routings (ENV DEST, LFO DEST). Runs in the audio ISR (fx.c mix_part, voice.c track_render).
 *
 * Sources, Q15:
 *   LFO   the track LFO with its FADE (as LFO DEST), bipolar; with LFO 2 POL UNI 0..1 (1.2)
 *   ENV   the amp envelope of the voice (after the engine's own amp curve, as ENV DEST), 0..1
 *   VEL   the note-on velocity (before UNISON's level scaling), 0..1
 *   KEY   the note relative to C4, bipolar: +-64 semitones = +-1 (an octave = 0.19)
 *   RAND  a new random value per note-on (its own generator: the shared rng is not touched), bipolar
 *   MODW  MIDI CC1, AT channel aftertouch, EXPR CC11 of the track's channel (seq.c), 0..1; until a
 *         controller arrives (and after CC121 RESET ALL CONTROLLERS) MODW and AT are 0, EXPR 1
 *   S&H   (#132) a random value held for one cycle of the track LFO: the value LFO WAVE S&H steps through
 *         (voice.c lfo_rand, drawn as each cycle starts, whatever the WAVE), without the LFO's FADE, POL or
 *         DEPTH; bipolar, 0 until the LFO's first cycle ends. It follows RATE and SYNC (a step per note value)
 *   SLEW  (#132) S&H slewed: it glides linearly from the cycle before's value to this cycle's over the cycle
 *         (a smooth random line, one cycle behind S&H, continuous where S&H steps); bipolar
 *   Both are per track (one value for every voice) and cost no state but the one value kept per cycle.
 * Destinations:
 *   per voice (vmod_t, like the fixed routings):
 *     PITCH  AMT 63 at a full source = +-11.8 semitones (as LFO DEST PIT)
 *     CUT    m->cutoff, SHP m->shape: AMT 63 = +-63 steps (as ENV DEST); the sums are clamped to what
 *            the fixed routings can reach, so the engines see no new range
 *     AMP    a gain <= 1: AMT > 0 the source opens it (AMT 64: silent at 0, full at 1), AMT < 0 closes it
 *            (bipolar sources as 0..1, as LFO DEST AMP); several AMP slots multiply
 *   per track, once per block: PAN, DIST CHO DLY REV (the sends), RATE (LFO rate), VIB (LFO DEST PIT, the
 *     vibrato depth), E1..E8 (the engine's parameters P_E0..P_E7, named by the engine): AMT 64 at a full
 *     source = the parameter's whole range; the sum is clamped to its range
 *   appended GRAIN-only per-block destinations: personality A/B (hardware B/C),
 *     effect118 (hardware D), RESON, STRETCH, WIN and V-SPRD. Descriptor ranges
 *     scale signed depths; TYPE/voice allocation stay unmodulated. WIN latches
 *     at spawn; the existing per-personality smoothing/latching stays authoritative.
 *   DEPTH (#132, per track): the depth of the track LFO, a gain <= 1 on it as AMP is on the voice (AMT > 0 the source
 *     opens it, AMT 64: none at 0, full at 1; AMT < 0 closes it; several DEPTH slots multiply): it scales the LFO
 *     wherever it goes, the four LFO DEST routings and the matrix's LFO source (not S&H / SLEW). With RATE (the LFO's
 *     rate) the matrix modulates the modulator: MODW -> DEPTH is a mod-wheel LFO, ENV -> DEPTH an LFO that
 *     follows the note's envelope. A DEPTH slot whose source is the LFO takes it unscaled
 * A per-voice source on a per-block destination takes the latest note-on's value (VEL, KEY, RAND), ENV the
 * envelope of the latest note-on's voice (one block late, 0 when it has ended).
 *   at a note (1.5.6, Discussion #213, humanizing; read once per note-on / step, never per block or sample):
 *   VEL   the note-on velocity: AMT 64 at a full source = +-127 (the sum clamped to 1..127), before the note
 *         starts, so the voice, the engine and the matrix's own VEL source all take the new one. Every note-on
 *         (keys, MIDI, the sequencer, the arp); RAND is the note's own (a chord's notes each their own)
 *   TIME  a sequencer step plays late: 0 .. 30 ms at AMT 64 of a full source (and never past 7/16 of the step, as
 *         NUDGE). Bipolar sources as 0..1, AMT < 0 the other way round (as AMP reads them); a step's VEL and KEY
 *         are its own (its first note), RAND a new value per step. Late only (early would need the step before
 *         to know). A step plays on time with a ratchet, as a NUDGE does; the step's own NUDGE adds to it
 *   Both cost nothing while no slot has them; mod_begin skips them
 *
 * Per-block destinations are modulated in place: mod_begin writes the modulated values into t->p for the
 * part's block (its render and its mix in fx.c mix_part) and mod_end puts the stored values back. Both run
 * in the audio ISR, so nothing outside it ever sees a modulated value (the UI, the editor, projects and
 * presets read and write t->p from the main loop, which the ISR preempts; TIMER5 only fills the MIDI rings),
 * and the engines read t->p as before. An engine reads its parameters in note_on (events_block) unmodulated.
 * Nothing active (every slot with SRC, DST or AMT at 0): no work, and the sound is bit-identical. */
enum { MS_OFF, MS_LFO, MS_ENV, MS_VEL, MS_KEY, MS_RAND, MS_MODW, MS_AT, MS_EXPR, MS_SH, MS_SLEW, MS_N };
enum { MD_OFF, MD_PITCH, MD_CUT, MD_SHP, MD_AMP, MD_PAN, MD_DIST, MD_CHO, MD_DLY, MD_REV, MD_RATE, MD_VIB, MD_E1,
       MD_DEPTH = MD_E1 + 8, MD_VEL, MD_TIME, MD_GA, MD_GB, MD_GRC, MD_GRES, MD_STRETCH, MD_WIN, MD_SPRD, MD_N };   /* (append-only: the stored values keep their meaning) */
_Static_assert(MD_TIME==22 && MD_GA==23 && MD_N==30 && P_GRC<256, "append-only destinations and byte parameter IDs");
_Static_assert(NELEM(N_MSRC) == MS_N && NELEM(N_MDST) == MD_N, "N_MSRC / N_MDST == MS_* / MD_*");
_Static_assert(P_M2SRC == P_M1SRC + 3 && P_M4AMT == P_M1SRC + 11 && P_M4AMT + 1 == P_FM1_ATK, "matrix slots: 3 ids each");
#define NMSLOT 4u
#define MS_VOICE(s) ((s) >= MS_ENV && (s) <= MS_RAND)             /* a value per voice */
#define MS_BIPOLAR(s) ((s) == MS_LFO || (s) == MS_KEY || (s) == MS_RAND || (s) >= MS_SH)
#define MD_ENGINE(d) ((d) >= MD_E1 && (d) < MD_E1 + 8)           /* E1..E8: P_E0..P_E7 */

/* the track parameter of a per-block destination */
static uint32_t mod_param(uint32_t d)
{
    static const uint8_t ID[MD_E1] = {[MD_PAN] = P_PAN, [MD_DIST] = P_DIST, [MD_CHO] = P_CHOR, [MD_DLY] = P_DLY,
                                      [MD_REV] = P_REV, [MD_RATE] = P_LRATE, [MD_VIB] = P_LD_PIT};
    static const uint8_t grain[] = {P_GA,P_GB,P_GRC,P_GRES,P_GFILTER_RSVD1,P_GWIN,P_SPRD};
    if(d>=MD_GA && d<MD_N)return grain[d-MD_GA];
    return MD_ENGINE(d) ? P_E0 + d - MD_E1 : d<MD_E1?ID[d]:0;
}
/* Appended destinations are GRAIN-only. Old IDs and their scaling stay exact. */
static int mod_grain_dst(const track_t*t,uint32_t d)
{
    return d>=MD_GA && d<MD_N && t->engine==ENGI_GRAIN && eng_idx(t->eng_req)==ENGI_GRAIN;
}
static const param_desc_t *mod_block_desc(const track_t*t,uint32_t id)
{
    if(id==P_GRC || id==P_GWIN || id==P_GFILTER_RSVD1)return param_desc_of(ENGI_GRAIN,id);
    return id>=P_E0 && id<=P_E7?&ENGINES[t->engine]->edit[id-P_E0]:&TP[id];
}

enum {MOD_ACTIVE=1u,MOD_FILTER_CUT=2u,MOD_FILTER_RES=4u,MOD_PAN=8u};
/* Audio-owned only; per GRAIN voice, keyed by allocator age. Q8 control
 * targets, not filter signal histories. No source, RNG or decoder state. */
typedef struct {int32_t cut,res,tc,tr;uint32_t age;uint8_t lc,lr,active,pad;} mod_filter_slew_t;
_Static_assert(sizeof(mod_filter_slew_t)==24,"bounded filter target state");
typedef struct {                 /* a part's, while mix_part renders it (one per part: two cores render at once, fx.c mix_block) */
    uint8_t on;                  /* MOD_ACTIVE / filter-request flags; nonzero calls mod_voice */
    uint8_t amp;                 /* an AMP slot: the voice gain applies */
    uint8_t nv, nk;              /* voice terms, per-block parameters held */
    int32_t pit, cut, shp, gain; /* per voice, from the per-track sources (gain Q15) */
    int32_t ldep;                /* DEPTH: the track LFO's gain (Q15; 32767 = none, track_render leaves it alone) */
    uint8_t vsrc[NMSLOT], vdst[NMSLOT];
    int8_t vamt[NMSLOT];
    uint8_t kid[NMSLOT];         /* per-block: the parameter, its stored value */
    int16_t keep[NMSLOT];
} modw_t;
#if FELUCCA_CPU2
static modw_t mod_w[NTRK];
#define MOD(t) (mod_w[C1_PI(t)])
#else
static modw_t mod;               /* (one core: the one of 1.6, the same code) */
#define MOD(t) mod
#endif
/* Histories must stay per-track even when one scratch modw_t is reused by
 * the single-core profile. */
static mod_filter_slew_t mod_filter[NTRK][GR_POLY];
typedef struct {int32_t value,target;int16_t raw;uint8_t left,active,overridden,pad[3];uint32_t epoch;} mod_pan_slew_t;
_Static_assert(sizeof(mod_pan_slew_t)==20,"owned block-rate PAN slew");
static mod_pan_slew_t mod_pan[NTRK];
static uint32_t mod_reset_epoch[NTRK];
static void mod_request_reset(const track_t*t)
{
    uintptr_t p=(uintptr_t)t,base=(uintptr_t)trk;
    if(p>=base&&p<base+sizeof trk&&(p-base)%sizeof(track_t)==0)mod_reset_epoch[(p-base)/sizeof(track_t)]++;
}
#define MOD_FILTER(t) (mod_filter[(uint32_t)((t)-trk)%NTRK])
#define MOD_W_CLEAR() do { memset(&MOD(&trk[0]),0,C1_NP*sizeof(modw_t));memset(mod_filter,0,sizeof mod_filter);memset(mod_pan,0,sizeof mod_pan); } while(0)   /* (the host tests: every part's) */

static uint32_t mod_seed = 0x2545F491u;
static int16_t mod_rand(void)    /* RAND of a note-on: xorshift32, bipolar */
{
    mod_seed ^= mod_seed << 13;
    mod_seed ^= mod_seed >> 17;
    mod_seed ^= mod_seed << 5;
    return (int16_t)(mod_seed >> 16);
}

static int32_t mod_key(uint32_t note) { return clamp(((int32_t)note - 60) * 512, -32767, 32767); }

/* S&H: the value of the LFO's cycle (voice.c lfo_rand; 0 before its first one ends), bipolar */
static int32_t mod_sh(const track_t *t) { return t->lfo_rnd ? (int32_t)(t->lfo_rnd >> 16) - 32768 : 0; }

/* source s of the track: the per-track ones, the per-voice ones of the latest note-on */
static int32_t mod_tsrc(const track_t *t, uint32_t s, int32_t lfo)
{
    switch (s) {
    case MS_SH:
        return mod_sh(t);
    case MS_SLEW:                                       /* the cycle before's value .. this one's, by the phase */
        return t->lfo_prev + (((mod_sh(t) - t->lfo_prev) * (int32_t)(t->lfo_ph >> 17)) >> 15);
    case MS_LFO:
        return lfo;
    case MS_ENV:
        return t->m_env;
    case MS_VEL:
        return t->m_vel * 258;
    case MS_KEY:
        return mod_key(t->m_key);
    case MS_RAND:
        return t->m_rnd;
    case MS_MODW:
        return t->mw * 258;
    case MS_AT:
        return t->at * 258;
    default:
        return (127 - t->ex_off) * 258;
    }
}

/* AMP: the gain (Q15, 0..32767) of source x (bipolar: as 0..1) at amount a */
static int32_t mod_gain(uint32_t s, int32_t x, int32_t a)
{
    int32_t u = MS_BIPOLAR(s) ? (x + 32768) >> 1 : x;
    return clamp(32767 - (a > 0 ? ((32767 - u) * a) >> 6 : (u * -a) >> 6), 0, 32767);
}

/* a per-voice destination d by source value x, amount a */
static void mod_voice_add(uint32_t s, uint32_t d, int32_t x, int32_t a, int32_t *pit, int32_t *cut, int32_t *shp,
                          int32_t *gain)
{
    if (d == MD_PITCH)
        *pit += (x * a * 3) >> 15;
    else if (d == MD_CUT)
        *cut += (x * a) >> 7;
    else if (d == MD_SHP)
        *shp += (x * a) >> 7;
    else
        *gain = mulq15(*gain, mod_gain(s, x, a));
}

/* DEPTH: the track LFO's gain (Q15) from the DEPTH slots, 32767 = none (lfo: the LFO unscaled; a per-voice source
 * takes the latest note's value, as on the other per-block destinations). Its own function: mod_begin's loop stays
 * what it was */
static __attribute__((noinline)) int32_t mod_depth(const track_t *t, int32_t lfo)
{
    const int16_t *p = t->p;
    int32_t g = 32767;
    uint32_t k;
    for (k = 0; k < NMSLOT; k++) {
        uint32_t s = (uint32_t)p[P_M1SRC + 3u * k];
        if (p[P_M1DST + 3u * k] == MD_DEPTH && p[P_M1AMT + 3u * k] && s && s < MS_N)
            g = mulq15(g, mod_gain(s == MS_LFO && p[P_LPOL] ? MS_ENV : s, mod_tsrc(t, s, lfo), p[P_M1AMT + 3u * k]));
    }
    return g;
}

/* Retire dead voices/engine ownership before the normal no-route fast path. */
static int mod_filter_pending(track_t*t)
{
    unsigned part=(unsigned)(t-trk)%NTRK;
    if(mod_pan[part].epoch!=mod_reset_epoch[part]){
        memset(MOD_FILTER(t),0,sizeof mod_filter[0]);memset(&mod_pan[part],0,sizeof mod_pan[part]);mod_pan[part].epoch=mod_reset_epoch[part];
    }
    int pending=0;
    for(unsigned i=0;i<GR_POLY;i++)if(MOD_FILTER(t)[i].active){
        if(t->engine!=ENGI_GRAIN || eng_idx(t->eng_req)!=ENGI_GRAIN || !t->v[i].active || MOD_FILTER(t)[i].age!=t->v[i].age)
            memset(&MOD_FILTER(t)[i],0,sizeof MOD_FILTER(t)[i]);
        else pending=1;
    }
    return pending;
}
/* before a part's block (fx.c mix_part): the per-track offsets, the per-block destinations into t->p.
 * 0 = no slot active (then nothing changed) */
static __attribute__((noinline)) int mod_begin(track_t *t)
{
    const int16_t *p = t->p;
    int32_t lfo, off[NMSLOT];
    uint32_t k, j;
    modw_t *mw = &MOD(t);
    mw->on = 0;
    int drain=mod_filter_pending(t);
    for (k = 0; k < NMSLOT; k++)                        /* (VEL and TIME: at the notes, not here) */
        if (p[P_M1SRC + 3u * k] && p[P_M1DST + 3u * k] && p[P_M1AMT + 3u * k] && (p[P_M1DST + 3u * k] < MD_VEL || mod_grain_dst(t,p[P_M1DST + 3u * k])))
            break;
    if (k == NMSLOT) { if(!drain)return 0;k=0; }
    lfo = mulq15(t->lfo_val, t->lfo_fade);              /* (the LFO of the block before: track_render ticks it) */
    mw->on = MOD_ACTIVE;
    mw->amp = 0;
    mw->nv = mw->nk = 0;
    mw->pit = mw->cut = mw->shp = 0;
    mw->gain = 32767;
    mw->ldep = mod_depth(t, lfo);                       /* DEPTH first: the other slots see the LFO it leaves */
    if (mw->ldep < 32767)
        lfo = mulq15(lfo, mw->ldep);
    for (; k < NMSLOT; k++) {
        uint32_t s = (uint32_t)p[P_M1SRC + 3u * k], d = (uint32_t)p[P_M1DST + 3u * k];
        int32_t a = p[P_M1AMT + 3u * k], x;
        if (!s || !d || !a || s >= MS_N || (d >= MD_DEPTH && !mod_grain_dst(t,d)))
            continue;
        if(d==MD_PAN)mw->on|=MOD_PAN;
        if(d==MD_CUT)mw->on|=MOD_FILTER_CUT;
        if(d==MD_GRES)mw->on|=MOD_FILTER_RES;
        if (d <= MD_AMP) {                              /* per voice */
            mw->amp |= d == MD_AMP;
            if (MS_VOICE(s)) {
                mw->vsrc[mw->nv] = (uint8_t)s;
                mw->vdst[mw->nv] = (uint8_t)d;
                mw->vamt[mw->nv++] = (int8_t)a;
            } else {                                    /* (a UNI LFO, 0..1, takes AMP as ENV does) */
                mod_voice_add(s == MS_LFO && p[P_LPOL] ? MS_ENV : s, d, mod_tsrc(t, s, lfo), a, &mw->pit, &mw->cut,
                              &mw->shp, &mw->gain);
            }
            continue;
        }
        {                                               /* per block: AMT 64 = the whole range */
            uint32_t id = mod_param(d);
            const param_desc_t *pd = mod_block_desc(t,id);
            x = mod_tsrc(t, s, lfo);
            for (j = 0; j < mw->nk && mw->kid[j] != id; j++)
                ;
            if (j == mw->nk) {
                mw->kid[j] = (uint8_t)id;
                mw->keep[j] = p[id];
                off[j] = 0;
                mw->nk++;
            }
            off[j] += (((x * a) >> 6) * (pd->max - pd->min)) >> 15;
        }
    }
    for (j = 0; j < mw->nk; j++) {
        uint32_t id = mw->kid[j];
        const param_desc_t *pd = mod_block_desc(t,id);
        t->p[id] = (int16_t)clamp(mw->keep[j] + off[j], pd->min, pd->max);
    }
    return 1;
}

/* after the part's block (when mw->on): the stored values back */
static __attribute__((noinline)) void mod_end(track_t *t)
{
    uint32_t j;
    modw_t *mw = &MOD(t);
    for (j = 0; j < mw->nk; j++)
        t->p[mw->kid[j]] = mw->keep[j];
    mw->on = 0;
}

/* a voice's modulation (voice.c track_render, when mw->on), onto its vmod_t m as track_render made it:
 * pitch (the increment again, with the fine factor fine as there), cutoff and shape (clamped to what the
 * fixed routings can reach), the amplitude (and v->env_out, the next block's start). env: its envelope */
static __attribute__((noinline)) void mod_voice(track_t *t, voice_t *v, vmod_t *m, int32_t fine)
{
    const modw_t *mw = &MOD(t);
    int32_t pit = mw->pit, cut = mw->cut, shp = mw->shp, gain = mw->gain, env = m->envq15;
    uint32_t k;
    if (v == &t->v[t->m_vi])
        t->m_env = env;                                 /* ENV of the latest note, for per-block destinations */
    for (k = 0; k < mw->nv; k++) {
        uint32_t s = mw->vsrc[k];
        int32_t x = s == MS_ENV ? env : s == MS_VEL ? v->mvel * 258 : s == MS_KEY ? mod_key(v->note) : v->mrnd;
        mod_voice_add(s, mw->vdst[k], x, mw->vamt[k], &pit, &cut, &shp, &gain);
    }
    if (pit) {
        m->pitch16 = clamp(m->pitch16 + pit, 0, 2047);
        m->inc = pitch_inc(m->pitch16);
        if (fine)
            m->inc += (uint32_t)((int32_t)(m->inc >> 12) * fine);
    }
    m->cutoff = clamp(m->cutoff + cut, -150 * 256, 150 * 256);
    m->shape = clamp(m->shape + shp, -62 * 256, 190 * 256);
    if (mw->amp) {
        m->amp1 = mulq15(m->amp1, gain);
        v->env_out = m->amp1;
    }
}

/* 1.5.6 (#213): a slot on destination d (VEL, TIME) is active (not inlined: its loop stays off the ISRs' own) */
static __attribute__((noinline)) int mod_has(const track_t *t, uint32_t d)
{
    const int16_t *p = t->p;
    uint32_t k;
    for (k = 0; k < NMSLOT; k++)
        if (p[P_M1DST + 3u * k] == (int16_t)d && p[P_M1AMT + 3u * k] && p[P_M1SRC + 3u * k] > 0 &&
            p[P_M1SRC + 3u * k] < MS_N)
            return 1;
    return 0;
}

/* Eight control ticks (~5.8 ms), exact landing. Division is once per
 * controlled target/block, never per output sample. Retarget from current. */
static void mod_filter_tick(int32_t *value,int32_t *last,uint8_t *left,int32_t target)
{
    target*=256;
    if(target!=*last){*last=target;*left=8;}
    if(*left){*value+=(*last-*value)/(int32_t)*left;if(!--*left)*value=*last;}
}
/* One common effective PAN feeds the established mono, V-SPRD and CLOUD
 * side laws. No duplicated pan implementation and no extra per-sample work. */
static void mod_pan_begin(track_t*t)
{
#if !FELUCCA_GRAIN_STEREO_INTEGRATION
    mod_pan_slew_t*s=&mod_pan[(unsigned)(t-trk)%NTRK];modw_t*mw=&MOD(t);
    if(t->engine!=ENGI_GRAIN||eng_idx(t->eng_req)!=ENGI_GRAIN){s->active=s->overridden=s->left=0;return;}
    int requested=mw->on&MOD_PAN;if(!requested&&!s->active)return;
    int target=clamp(t->p[P_PAN],-64,63);
    if(!s->active){int base=target;for(unsigned j=0;j<mw->nk;j++)if(mw->kid[j]==P_PAN)base=mw->keep[j];s->value=s->target=clamp(base,-64,63)*256;s->left=0;s->active=1;}
    s->raw=t->p[P_PAN];s->overridden=1;
    mod_filter_tick(&s->value,&s->target,&s->left,target);t->p[P_PAN]=(int16_t)(s->value/256);
    if(!requested&&!s->left)s->active=0;
#else
    (void)t;
#endif
}
static void mod_pan_end(track_t*t)
{
    mod_pan_slew_t*s=&mod_pan[(unsigned)(t-trk)%NTRK];
    if(s->overridden){t->p[P_PAN]=s->raw;s->overridden=0;}
}
static void gr_matrix_filter_targets(track_t*t,voice_t*v,int32_t*cut,int32_t*res)
{
    unsigned vi=(unsigned)(v-t->v);if(vi>=GR_POLY || t->engine!=ENGI_GRAIN || eng_idx(t->eng_req)!=ENGI_GRAIN)return;
    modw_t*mw=&MOD(t);mod_filter_slew_t*s=&MOD_FILTER(t)[vi];
    if(!mw->on&&!s->active)return;
    int hascut=mw->on&MOD_FILTER_CUT,hasres=mw->on&MOD_FILTER_RES;
    if(v->s[7]<0) {
        memset(s,0,sizeof *s); /* fresh engine note also covers reset/age wrap */
        if(!hascut&&!hasres)return;
    }
    if(!hascut&&!hasres&&!s->active)return;
    *cut=clamp(*cut,-50,50);*res=clamp(*res,0,127);
    if(!s->active || s->age!=v->age){
        memset(s,0,sizeof *s);s->age=v->age;s->active=(uint8_t)(hascut|hasres);
        int base=*res;for(unsigned j=0;j<mw->nk;j++)if(mw->kid[j]==P_GRES)base=mw->keep[j];
        /* New notes retain their existing initialization. Held notes start
         * from the audible running cutoff and current unmodulated resonance. */
        int prior=v->s[7]>0?clamp((int)((uint32_t)v->s[7]>>9)-50,-50,50):0;
        base=clamp(base,0,127);
        s->cut=s->tc=(v->s[7]<0?*cut:prior)*256;
        s->res=s->tr=(v->s[7]<0?*res:base)*256;
    }
    s->active|=(uint8_t)(hascut|hasres);
    if(s->active&MOD_FILTER_CUT){
        /* Bypass/polarity already own the exact256-frame bridge. */
        if(!*cut || !s->cut || ((*cut<0)!=(s->cut<0))){s->cut=s->tc=*cut*256;s->lc=0;}
        else mod_filter_tick(&s->cut,&s->tc,&s->lc,*cut);
        *cut=s->cut/256;
        if(!hascut&&!s->lc)s->active&=(uint8_t)~MOD_FILTER_CUT;
    }else{s->cut=s->tc=*cut*256;s->lc=0;}
    if(s->active&MOD_FILTER_RES){
        mod_filter_tick(&s->res,&s->tr,&s->lr,*res);*res=s->res/256;
        if(!hasres&&!s->lr)s->active&=(uint8_t)~MOD_FILTER_RES;
    }else{s->res=s->tr=*res*256;s->lr=0;}
    if(!s->active)memset(s,0,sizeof *s);
}

/* 1.5.6 (#213): the slots on destination d (VEL, TIME) at a note of velocity vel, RAND rnd: VEL its offset (AMT 64 at
 * a full source = 127), TIME its share of the longest delay (Q15, 0..; bipolar sources as 0..1, AMT < 0 inverted, as
 * AMP). The per-track sources as now (the LFO with its FADE and DEPTH), ENV the latest note's. Not inlined: once a
 * note-on / step, and only with such a slot */
static __attribute__((noinline)) int32_t mod_at_note(const track_t *t, uint32_t d, uint32_t note, uint32_t vel,
                                                     int32_t rnd)
{
    const int16_t *p = t->p;
    int32_t sum = 0, lfo = mulq15(t->lfo_val, t->lfo_fade), g = mod_depth(t, lfo);
    uint32_t k;
    if (g < 32767)
        lfo = mulq15(lfo, g);
    for (k = 0; k < NMSLOT; k++) {
        uint32_t s = (uint32_t)p[P_M1SRC + 3u * k];
        int32_t a = p[P_M1AMT + 3u * k], x;
        if (p[P_M1DST + 3u * k] != (int16_t)d || !a || !s || s >= MS_N)
            continue;
        x = s == MS_VEL ? (int32_t)vel * 258 : s == MS_KEY ? mod_key(note) : s == MS_RAND ? rnd : mod_tsrc(t, s, lfo);
        if (d == MD_VEL) {
            sum += (((x * a) >> 6) * 127) >> 15;
        } else {
            int32_t u = MS_BIPOLAR(s) && !(s == MS_LFO && p[P_LPOL]) ? (x + 32768) >> 1 : x;
            u = clamp(u, 0, 32767);
            sum += a > 0 ? (u * a) >> 6 : ((32767 - u) * -a) >> 6;
        }
    }
    return sum;
}

/* a note-on of track t (voice.c trk_note_on): the per-voice sources of the latest note; the velocity it plays at
 * (1.5.6: the matrix's VEL, when a slot has it) */
static uint32_t mod_note(track_t *t, uint32_t note, uint32_t vel)
{
    int16_t r = mod_rand();
    if (mod_has(t, MD_VEL))
        vel = (uint32_t)clamp((int32_t)vel + mod_at_note(t, MD_VEL, note, vel, r), 1, 127);
    t->m_vel = (uint8_t)vel;
    t->m_key = (uint8_t)note;
    t->m_rnd = r;
    return vel;
}

/* 1.5.6 (#213): TIME on a step of velocity vel, its first note: how late it plays, in samples (0: on time). At most
 * 30 ms, and 7/16 of the step (period: the step's samples), as the longest NUDGE */
#define MOD_TIME_MAX ((uint32_t)FS * 30u / 1000u)
static __attribute__((noinline)) uint32_t mod_time(track_t *t, uint32_t note, uint32_t vel, uint32_t period)
{
    uint32_t mx = period * 7u / NUDGE_DIV, d;
    int32_t q;
    if (!mod_has(t, MD_TIME))
        return 0;
    q = clamp(mod_at_note(t, MD_TIME, note, vel, mod_rand()), 0, 32767);
    d = ((uint32_t)q * MOD_TIME_MAX) >> 15;
    return d < mx ? d : mx;
}

/* a MIDI controller for track t (seq.c events_block): CC1 / CC11 / channel aftertouch; CC121 resets them */
static __attribute__((noinline)) void mod_midi(track_t *t, uint32_t st, uint32_t d1, uint32_t d2)
{
    if (st == 0xD0u) {
        t->at = (uint8_t)d1;
    } else if (st == 0xB0u) {
        if (d1 == 1u)
            t->mw = (uint8_t)d2;
        else if (d1 == 11u)
            t->ex_off = (uint8_t)(127u - d2);
        else if (d1 == 121u)
            t->mw = t->at = t->ex_off = 0;
    }
}

/* the name of destination value v for track t (UI, <= 5 characters): E1..E8 by the engine's labels (of the
 * engine the UI shows), "E5" for a parameter the engine does not use */
static const char *mod_dst_name(const track_t *t, int32_t v)
{
    v = clamp(v, 0, MD_N - 1);
    if(v==MD_CUT && t->eng_req%NENGINES==ENGI_GRAIN)return "CUTOFF";
    if(v==MD_SPRD && t->eng_req%NENGINES==ENGI_GRAIN)return "V-SPRD";
    if(v>=MD_GA) {
        if(t->eng_req%NENGINES!=ENGI_GRAIN)return "-";
        return v==MD_GRC?grain_effect_label(t):track_desc(t,mod_param(v))->label;
    }
    if (MD_ENGINE(v)) {
        const char *l = track_desc(t, P_E0 + (uint32_t)(v - MD_E1))->label;
        if (l && l[0] && l[0] != '-')
            return l;
    }
    return N_MDST[v];
}
