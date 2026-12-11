/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef SAMPLE_STORAGE_RENDEZVOUS_H
#define SAMPLE_STORAGE_RENDEZVOUS_H
/* CPU0 foreground nesting, observed only by its serialized audio interrupt.
 * NOT a cross-core lock or sample-flash permission. No caller may perform a
 * conflicting mutation before successful enter or after leave. */
#if FELUCCA_OWNERSHIP_LIFECYCLE_TEST
enum {FSR_OPEN,FSR_CLOSING,FSR_RESERVED};
static struct {volatile uint8_t depth,mode,fault,armed,pins;} fsr;
_Static_assert(sizeof fsr==5,"foreground rendezvous budget");
#ifndef FSR_ENTRY_OBSERVE
#define FSR_ENTRY_OBSERVE() ((void)0)
#endif
static int fsr_enter(void)
{
 if(fsr.depth){
  if(fsr.depth==255){fsr.fault=1;return 0;}
  ++fsr.depth;return 1; /* nested work belongs to the existing outer operation */
 }
 if(fsr.mode!=FSR_OPEN)return 0;
 FSR_ENTRY_OBSERVE(); /* host-only deterministic preemption injection, normally empty */
 fsr.depth=1;RING_PUBLISH();
 /* IRQ may have reserved after the first OPEN test but before depth=1.
  * Recheck BEFORE the operation's first read/mutation. */
 if(fsr.mode!=FSR_OPEN){fsr.depth=0;RING_PUBLISH();return 0;}
 return 1;
}
static void fsr_leave(unsigned uncertain)
{
 if(uncertain)fsr.fault=1;
 RING_PUBLISH();
 if(!fsr.depth){fsr.fault=1;return;}
 --fsr.depth;RING_PUBLISH();
}
/* Startup is not an acquisition domain. Arm only after foreground boot work
 * completes, before the first enveloped main-loop iteration. */
static void fsr_arm(void){if(!fsr.depth&&!fsr.mode){RING_PUBLISH();fsr.armed=1;}}
/* C0 interrupt only. Closing admission precedes observing depth. A preempted
 * entrant either already owns depth or fails its post-publication recheck. */
/* 0 pending outer completion, 1 reserved, 2 unarmed, 3 uncertain,
 * 4 multipart transaction busy. pins are published before outer leave. */
static unsigned fsr_reserve(void)
{
 if(!fsr.armed)return 2;
 if(fsr.fault)return 3;
 if(fsr.pins){if(fsr.mode==FSR_CLOSING)fsr.mode=FSR_OPEN;return 4;}
 fsr.mode=FSR_CLOSING;RING_PUBLISH();
 if(fsr.depth)return 0;
 fsr.mode=FSR_RESERVED;RING_PUBLISH();return 1;
}
static int fsr_release(void)
{
 if(fsr.depth||fsr.fault||fsr.pins)return 0;
 RING_PUBLISH();fsr.mode=FSR_OPEN;return 1;
}
static void fsr_pin(unsigned bit,unsigned active)
{if(active)fsr.pins|=(uint8_t)bit;else fsr.pins&=(uint8_t)~bit;RING_PUBLISH();}
#define FSR_PIN(bit,active) fsr_pin(bit,active)
#define FSR_UNCERTAIN() (fsr.fault=1)
#define FSR_ENTER() fsr_enter()
#define FSR_LEAVE(uncertain) fsr_leave(uncertain)
#define FSR_ARM() fsr_arm()
#else
#define FSR_PIN(bit,active) ((void)0)
#define FSR_UNCERTAIN() ((void)0)
#define FSR_ENTER() 1
#define FSR_LEAVE(uncertain) ((void)0)
#define FSR_ARM() ((void)0)
#endif
#endif
