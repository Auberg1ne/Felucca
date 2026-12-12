/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef SAMPLE_PRODUCER_FENCE_H
#define SAMPLE_PRODUCER_FENCE_H
#if FELUCCA_OWNERSHIP_LIFECYCLE_TEST
/* C0 event owner only. Fixed mask, no per-note or cross-core state. After
 * reopening each physical key must be observed UP before a fresh DOWN. */
static uint32_t sm_key_quarantine;
static volatile uint8_t sm_producer_fenced;
_Static_assert(sizeof sm_key_quarantine+sizeof sm_producer_fenced==5,"producer fence state budget");
#define SM_BLOCKED() sm_producer_fenced
#define SM_REARM_KEYS() (sm_key_quarantine=0x07ffffffu)
static int sm_midi_reject(unsigned status,unsigned d1,unsigned d2)
{
 if(!SM_BLOCKED())return 0;
 /* Required OFF/zero-velocity ON, pedal UP and channel cleanup survive.
  * Other controllers (including Program Change) cannot seed latent work. */
 unsigned st=status&0xf0u;
 if(st==0x80u||(st==0x90u&&!d2))return 0;
 if(st==0xb0u&&((d1==64&&d2<64)||d1==120||d1==121||d1==123))return 0;
 if(status==0xfcu||status==0xf8u||status==0xfeu||status==0xffu)return 0;
 return 1;
}
#define SM_MIDI_REJECT(st,a,b) sm_midi_reject(st,a,b)
#else
#define SM_BLOCKED() 0
#define SM_REARM_KEYS() ((void)0)
#define SM_MIDI_REJECT(st,a,b) 0
#endif
#endif
