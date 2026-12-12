/* SPDX-License-Identifier: GPL-3.0-only */
#include "c1_host.h"
static unsigned idle_fail;
static volatile uint8_t fm1_c1_on=1,fm1_c1_gave_up;
static struct {volatile uint32_t job,done,alive,bad;} fm1_c1_mb={0,0,1,0};
static int host_maintenance_idle(uint32_t *job)
{
 int ok;pthread_mutex_lock(&c1h_mu);ok=c1h_up&&!c1h_off&&c1h_done==c1h_job&&!idle_fail&&fm1_c1_on&&fm1_c1_mb.alive&&!fm1_c1_gave_up&&!fm1_c1_mb.bad;*job=c1h_job;pthread_mutex_unlock(&c1h_mu);return ok;
}
#define C1_MAINTENANCE_IDLE(p) host_maintenance_idle(p)
#define EDITOR_TEST_NO_MAIN 1
#include "editor_test.c"
/* Instantiate the actual no-I/O HAL probe with host IRQ/RAM primitives.
 * This does not emulate SPI, cache, real halt, or physical XIP removal. */
static unsigned irq_mask,irq_errors;
static uint32_t irq_save(void){if(irq_mask)++irq_errors;irq_mask=1;return 0;}
static void irq_restore(uint32_t f){(void)f;if(!irq_mask)++irq_errors;irq_mask=0;}
#undef __attribute__
#define RAMFN __attribute__((noinline))
#define FL_FAR(f) (f)
#define FM1_C1_SYNC() RING_PUBLISH()
#undef FELUCCA_FLASH
#define FELUCCA_FLASH 1
#include "../firmware/hal/fm1_sample_maintenance.h"
#undef FELUCCA_FLASH
#define FELUCCA_FLASH 0
static unsigned checks;
#define Q(x) do{++checks;if(!(x)){fprintf(stderr,"U43b2a4 line%u %s\n",__LINE__,#x);return 2;}}while(0)
static int take(unsigned want){unsigned r=0;Q(sm_take_result(&sm_mail,&r));if(r!=want)fprintf(stderr,"result%u expected%u phase%u\n",r,want,sm_lease.phase);Q(r==want);return 0;}
static void block(void){int32_t b[CTL*2];mix_block(b,CTL);}
static void mirror(void){uint32_t j=0;host_maintenance_idle(&j);fm1_c1_mb.job=fm1_c1_mb.done=j;fm1_c1_mb.alive=1;fm1_c1_mb.bad=0;}
int main(int argc,char **argv)
{
 reset();const char *mask=argc>1?argv[1]:"1";setenv("C1_MASK",mask,1);
 for(unsigned t=0;t<4;t++){set_engine_of(&trk[t],ENGI_GRAIN);trk[t].engine=ENGI_GRAIN;trk[t].p[P_VOICE]=V_POLY;trk[t].p[P_AMODE]=trk[t].p[P_AHOLD]=0;}
 block();Q(c1h_taken&&host_maintenance_idle(&sm_lease.job));Q(sizeof sm_mail+sizeof fsr+sizeof sm_key_quarantine+sizeof sm_producer_fenced+sizeof sm_lease==21);
 Q(sm_xip_probe()&&!irq_mask&&!irq_errors);
 fsr_arm();Q(sm_submit(&sm_mail,SM_LEASE_ACQUIRE));block();Q(!take(SM_MUSIC_BUSY));Q(!SM_C1_BLOCKED());
 Q(sm_submit(&sm_mail,SM_PRODUCER_ACQUIRE));block();Q(!take(SM_PRODUCER_RESERVED));Q(SM_BLOCKED());
 idle_fail=1;Q(sm_submit(&sm_mail,SM_LEASE_ACQUIRE));block();Q(!take(SM_CPU2_UNAVAILABLE));Q(!SM_C1_BLOCKED());idle_fail=0;
 c1h_off=1;Q(sm_submit(&sm_mail,SM_LEASE_ACQUIRE));block();Q(!take(SM_CPU2_UNAVAILABLE));Q(!SM_C1_BLOCKED());c1h_off=0;
 /* Model a completed history at MAX under the existing host mailbox lock;
  * the next REAL host job wraps to zero. Zero is not an unset lease token. */
 pthread_mutex_lock(&c1h_mu);c1h_job=c1h_done=UINT32_MAX;pthread_mutex_unlock(&c1h_mu);
 Q(sm_submit(&sm_mail,SM_LEASE_ACQUIRE));block();Q(sm_mail.phase==SM_REQUEST&&sm_lease.phase==SML_CLOSING);if(strcmp(mask,"rot"))Q(sm_lease.job==0);unsigned jobs=c1h_taken;
 Q(!sm_submit(&sm_mail,SM_RELEASE));sm_joined_poll(1);Q(sm_mail.phase==SM_REQUEST); /* publication is not ack */
 block();Q(!take(SM_LEASE_READY));Q(sm_lease.phase==SML_READY&&c1h_taken==jobs);
 for(unsigned i=0;i<1000;i++){block();Q(c1h_taken==jobs&&sm_lease.phase==SML_READY);}
 /* Independent actual HAL-probe guard vectors. Test setup restores only
  * mock observations/phase between vectors, not a production recovery path. */
 for(unsigned v=0;v<6;v++){
  mirror();fm1_c1_on=1;fm1_c1_gave_up=0;sm_lease.phase=SML_READY;
  if(v==0)fm1_c1_on=0;if(v==1)fm1_c1_gave_up=1;if(v==2)fm1_c1_mb.alive=0;
  if(v==3)fm1_c1_mb.bad=1;if(v==4)fm1_c1_mb.job++;if(v==5)fm1_c1_mb.done++;
  Q(sm_xip_probe());Q(sm_lease.phase==SML_FAULT&&!sm_lease.window&&!irq_mask);
 }
 fm1_c1_on=1;fm1_c1_gave_up=0;mirror();sm_lease.phase=SML_READY;
 mirror();Q(!sm_xip_probe());Q(!sm_lease.window&&!irq_mask&&!irq_errors);Q(!host_writes&&!host_erases&&!ed_smp_maintenance_permitted());
 Q(sm_submit(&sm_mail,SM_RELEASE));block();Q(!take(SM_STORAGE_RELEASED));Q(!SM_C1_BLOCKED()&&!SM_BLOCKED());block();Q(c1h_taken>jobs);
 /* Same-job software observation fault can recover only via explicit
  * request + a fresh suppressed frame. Unexpected job identity cannot. */
 Q(sm_submit(&sm_mail,SM_PRODUCER_ACQUIRE));block();Q(!take(SM_PRODUCER_RESERVED));
 Q(sm_submit(&sm_mail,SM_LEASE_ACQUIRE));block();block();Q(!take(SM_LEASE_READY));jobs=c1h_taken;
 idle_fail=1;block();Q(sm_lease.phase==SML_FAULT&&c1h_taken==jobs);Q(sm_submit(&sm_mail,SM_RELEASE));block();Q(!take(SM_RESET_REQUIRED));
 ol_state.fault=1; /* renderer/owner inspection would report MUSIC_BUSY; idle must refuse first */
 Q(sm_submit(&sm_mail,SM_LEASE_RECOVER));block();Q(!take(SM_RESET_REQUIRED));Q(ol_state.fault);ol_state.fault=0;idle_fail=0;
 Q(sm_submit(&sm_mail,SM_LEASE_RECOVER));block();Q(sm_mail.phase==SM_REQUEST&&sm_lease.phase==SML_CLOSING);block();Q(!take(SM_LEASE_READY));
 sm_lease_boundary(1,0);Q(sm_lease.phase==SML_FAULT);Q(sm_submit(&sm_mail,SM_LEASE_RECOVER));block();block();Q(!take(SM_LEASE_READY));
 /* No window flag may be mistaken for an idle/releasable lease. */
 sm_lease.window=1;Q(sm_submit(&sm_mail,SM_RELEASE));block();Q(!take(SM_WINDOW_BUSY));Q(SM_C1_BLOCKED());sm_lease.window=0;
 mirror();fm1_c1_mb.bad=1;Q(sm_xip_probe());Q(sm_lease.phase==SML_FAULT&&!sm_lease.window&&!irq_mask);Q(!host_writes&&!host_erases);
 Q(sm_submit(&sm_mail,SM_LEASE_RECOVER));block();Q(!take(SM_RESET_REQUIRED));
 /* Restore only injected MOCK status for the next software case. Real bad /
  * gave_up flags are sticky and never cleared by maintenance production code. */
 fm1_c1_mb.bad=0;
 Q(sm_submit(&sm_mail,SM_LEASE_RECOVER));block();block();Q(!take(SM_LEASE_READY));
 sm_lease.job++;block();Q(sm_lease.phase==SML_FAULT);Q(sm_submit(&sm_mail,SM_LEASE_RECOVER));block();Q(!take(SM_RESET_REQUIRED));
 Q(SM_BLOCKED()&&fsr.mode==FSR_RESERVED&&SM_C1_BLOCKED());Q(!host_writes&&!host_erases&&!irq_errors);
 printf("U43b2a4 checks=%u dispatch/lease/no-I/O probe; physical XIP/NOR recovery UNQUALIFIED\n",checks);return 0;
}
