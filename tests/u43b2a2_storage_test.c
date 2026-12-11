/* SPDX-License-Identifier: GPL-3.0-only */
static void interrupt_entry(void);
#define FSR_ENTRY_OBSERVE() interrupt_entry()
#define EDITOR_TEST_NO_MAIN 1
#include "editor_test.c"
static unsigned checks,inject;
static void interrupt_entry(void){if(inject){inject=0;sm_joined_poll(1);}}
#define Q(x) do{++checks;if(!(x)){fprintf(stderr,"U43b2a2 line%u %s\n",__LINE__,#x);return 2;}}while(0)
static int take(unsigned expected)
{unsigned r=0;Q(sm_take_result(&sm_mail,&r));Q(r==expected);return 0;}
static void fresh(void)
{memset(&fsr,0,sizeof fsr);memset(&sm_mail,0,sizeof sm_mail);reset();ed_bk_put=0;fvb_tx.on=0;}
int main(void)
{
 fresh();Q(sizeof fsr+sizeof sm_mail==8);
 Q(sm_submit(&sm_mail,SM_ACQUIRE));sm_joined_poll(1);Q(!take(SM_FENCE_UNAVAILABLE));
 fsr_arm();Q(sm_submit(&sm_mail,SM_ACQUIRE));sm_joined_poll(1);Q(!take(SM_STORAGE_RESERVED));Q(fsr.mode==FSR_RESERVED);
 Q(!ed_smp_maintenance_permitted());Q(!fsr_enter());
 Q(project_save_as(0,0)==1&&fsr.depth==0);Q(project_load(0)==1&&fsr.depth==0);
 Q(project_restore_runtime(&proj_scratch)==1&&fsr.depth==0);Q(up_load(0)==1&&fsr.depth==0);
 Q(st_save_to(0,0,0,-1)==-8&&fsr.depth==0);
 Q(sm_submit(&sm_mail,SM_RELEASE));sm_joined_poll(0);Q(!take(SM_JOIN_FAILED));Q(fsr.mode==FSR_RESERVED);
 Q(sm_submit(&sm_mail,SM_RELEASE));sm_joined_poll(1);Q(!take(SM_STORAGE_RELEASED));Q(fsr.mode==FSR_OPEN);
 /* The whole foreground operation remains owned across arbitrary nested
  * calls; a closing request must wait for the FINAL outer leave. */
 Q(fsr_enter());Q(sm_submit(&sm_mail,SM_ACQUIRE));sm_joined_poll(1);
 Q(sm_mail.phase==SM_REQUEST&&fsr.mode==FSR_CLOSING&&fsr.depth==1);
 Q(!sm_submit(&sm_mail,SM_RELEASE));Q(fsr_enter());Q(fsr.depth==2);
 Q(project_load(0)!=0&&fsr.depth==2); /* failing nested load still unwinds */
 fsr_leave(0);sm_joined_poll(1);Q(sm_mail.phase==SM_REQUEST&&fsr.depth==1);
 fsr_leave(0);sm_joined_poll(1);Q(!take(SM_STORAGE_RESERVED));Q(!fsr_enter());
 Q(sm_submit(&sm_mail,SM_RELEASE));sm_joined_poll(1);Q(!take(SM_STORAGE_RELEASED));
 /* Split the entrant at the exact preemption window: OPEN was observed,
  * IRQ reserves at depth0, entrant then publishes depth1 and MUST recheck. */
 Q(fsr.mode==FSR_OPEN);Q(sm_submit(&sm_mail,SM_ACQUIRE));inject=1;
 Q(!fsr_enter()&&!fsr.depth);Q(!take(SM_STORAGE_RESERVED));Q(fsr_release()); /* no operation ran */
 /* Multipart backup/FVB continuation prevents an inter-packet grant. */
 FSR_PIN(1,1);Q(sm_submit(&sm_mail,SM_ACQUIRE));sm_joined_poll(1);Q(!take(SM_STORAGE_BUSY));Q(fsr.mode==FSR_OPEN);
 FSR_PIN(1,0);Q(fsr_enter());Q(sm_submit(&sm_mail,SM_ACQUIRE));sm_joined_poll(1);FSR_PIN(2,1);fsr_leave(0);
 sm_joined_poll(1);Q(!take(SM_STORAGE_BUSY));Q(fsr.mode==FSR_OPEN);
 FSR_PIN(2,0);
 /* Failure before outer completion latches uncertain state BEFORE depth0. */
 Q(fsr_enter());Q(sm_submit(&sm_mail,SM_ACQUIRE));sm_joined_poll(1);fsr_leave(1);
 sm_joined_poll(1);Q(!take(SM_STORAGE_UNCERTAIN));Q(fsr.mode==FSR_CLOSING);
 Q(sm_submit(&sm_mail,SM_RELEASE));sm_joined_poll(1);Q(!take(SM_STORAGE_UNCERTAIN));Q(fsr.mode==FSR_CLOSING);
 fresh();Q(fsr_enter());fsr.depth=255;Q(!fsr_enter()&&fsr.fault&&fsr.depth==255);
 fresh();fsr_leave(0);Q(fsr.fault);fsr_arm();Q(fsr_reserve()==3);
 /* Actual project/preset early-return paths, with no reservation, keep
  * original return behavior and do not leak foreground ownership. */
 fresh();Q(project_load(0)!=0&&fsr.depth==0);Q(up_load(0)!=0&&fsr.depth==0);
 for(unsigned t=0;t<4;t++){set_engine_of(&trk[t],ENGI_GRAIN);trk[t].engine=ENGI_GRAIN;}
 Q(project_save_as(0,0)==0&&fsr.depth==0);Q(project_load(0)==0&&fsr.depth==0);
 Q(st_save_to(99,0,0,-1)==-1&&fsr.depth==0&&fsr.fault);
 /* Actual backup stage publications, including malformed early return. */
 fresh();uint8_t a[12]={0,2};a[2]=sizeof(project_store_t)&127;a[3]=(sizeof(project_store_t)>>7)&127;a[4]=(sizeof(project_store_t)>>14)&127;
 Q(ed_bk_write(a,12)==0&&ed_bk_put&&(fsr.pins&1)&&!fsr.depth);
 uint8_t abort[]={3,2};Q(ed_bk_write(abort,2)==0&&!ed_bk_put&&!(fsr.pins&1)&&!fsr.depth);
 Q(ed_bk_write(abort,1)!=0&&!fsr.depth);
 for(unsigned k=0;k<8;k++){Q(ed_smp_begin(k,256)==1);Q(ed_smp_erase(k)==1);}
 Q(!host_writes&&!host_erases&&!ed_smp_maintenance_permitted());
 printf("U43b2a2 checks=%u storage-only rendezvous; no sample-flash lease\n",checks);return 0;
}
