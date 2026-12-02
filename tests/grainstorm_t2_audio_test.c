/* SPDX-License-Identifier: GPL-3.0-only */
/* Actual audio.c IRQ with deterministic MMIO/mixer stubs. No target cycles. */
#define FELUCCA_T2_HELPER_TEST 1
#include "../firmware/hal/fm1_t2.h"
#include <assert.h>
#include <stdio.h>
#define HALF_FRAMES 128u
#define CTL 32u
#define FS 44100u
#define FM1_TICKS_PER_US 24u
#define FM1_AUDIO_HALF 1u
#define FELUCCA_UAC 0
#define SCOPE_N 32u
#define NPART 4u
#define NVOICE 4u
#define V_POLY 0u
static uint32_t now, perblock=137, nested=37, killed, pending=1, acked;
static uint32_t fm1_ticks(void) {uint32_t t=now;now+=5;return t;}
static uint8_t fm1_audio_pending(void) {return (uint8_t)pending;}
static uint32_t fm1_audio_free_half(void) {return 0;}
static void fm1_audio_ack_aux(uint8_t p) {(void)p;}
static void fm1_audio_ack_half(void) {++acked;}
static void fm1_audio_init(int32_t *p,uint32_t n,void(*fn)(void),unsigned pri)
{(void)p;(void)n;(void)fn;(void)pri;}
void isr_alnk0(void) {}
static struct {uint32_t cpu_q8;} song;
typedef struct {uint32_t active,gate,stage,env,age;} voice_t;
typedef struct {voice_t v[NVOICE];} track_t;
static track_t trk[NPART];
static uint32_t trk_vmode(const track_t *p) {(void)p;return 0;}
static uint32_t lowest_held(const track_t *p) {(void)p;return 0;}
static void voice_kill(voice_t *p) {p->active=0;++killed;}
static uint32_t fx_usb_fixed,scope_mix=1,scope_w;
static int16_t scope_buf[SCOPE_N];
static void usb_fixed_dac(int32_t *p,uint32_t n) {(void)p;(void)n;}
static void click_render(int32_t *p,uint32_t n) {(void)p;(void)n;}
static void mix_block(int32_t *,uint32_t);
#ifndef T2_AUDIO_SOURCE
#define T2_AUDIO_SOURCE "../firmware/src/audio.c"
#endif
#include T2_AUDIO_SOURCE
static void mix_block(int32_t *p,uint32_t n)
{
    now+=perblock;t5_nested_ticks+=nested;
    for(uint32_t i=0;i<2*n;i++)p[i]=(int32_t)i-32;
}
int main(void)
{
    now=UINT32_MAX-40;fm1_alnk0_irq();
    /* Four blocks * (137-37) + 5 ticks = 405 ticks => 16 us.
     * Additional T2 timestamps before/after do not change exclusive metrics. */
    assert(felucca_dbg.last_us==16 && audio_max_us==16 && audio_halves==1);
#if FELUCCA_TARGET_T2
    assert(fm1_t2.inclusive_last==563 && fm1_t2.nested_max==148);
    assert(fm1_t2.unqualified==1 && !fm1_t2.measured_overruns);
    assert(!fm1_t2.calibration_valid && !fm1_t2.lateness_available);
#endif
    perblock=20000;nested=0;fm1_alnk0_irq();fm1_alnk0_irq();
    assert(shed_req && !shed_count);
    trk[0].v[1]=(voice_t){1,1,1,100,1};fm1_alnk0_irq();
    assert(shed_count==1 && killed==1 && !trk[0].v[1].active);
#if FELUCCA_TARGET_T2
    assert(fm1_t2.measured_overruns==3 && fm1_t2.shed_observations>=2);
    assert(!fm1_t2.pass && fm1_t2.unqualified==1);
#endif
    assert(acked==4);
    uint32_t hash=0;for(uint32_t i=0;i<HALF_WORDS;i++)hash=hash*33+(uint32_t)abuf[i];
    printf("actual IRQ exclusive=%u max=%u halves=%u shed=%u PCM=%08x\n",felucca_dbg.last_us,audio_max_us,audio_halves,shed_count,hash);
#if FELUCCA_TARGET_T2
    /* Foreground-owned scans never run in this handler. */
    assert(!fm1_t2_c0_user.cursor && !fm1_t2_c0_super.cursor);
#endif
}
