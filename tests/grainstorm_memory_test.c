/* SPDX-License-Identifier: GPL-3.0-only */
#include "release_no_main.h"
static void sync_memory(void){for(unsigned n=0;n<6;n++){g2_ui.poll_ms-=100;g2_poll(&g2_mailbox,&g2_ui,fm1_ms);render(1);}}
static void begin_memory(void){release_start(V_POLY);sync_memory();memset(&gb,0,sizeof gb);g2_ui.desired=ga.config;g2_ui.dirty=0;}
static void action(unsigned cmd,unsigned slot){Q(gb_send(&g2_mailbox,&g2_ui,cmd,slot)==GB_NONE);render(1);sync_memory();Q(!g2_ui.memory_pending);}
int main(void)
{
 begin_memory();ga_config_t saved[4];
 for(unsigned k=0;k<4;k++){
  ga_config_t c=ga.config;c.duration=CTL+111*k;c.mask=15-k;c.energy=31*k;c.motion=17*k;c.chaos=21*k;c.space=29*k;
  for(unsigned t=0;t<4;t++){c.target[t]=(t+k)&3;c.link[t]=127-t*13-k;c.focus[t]=127-t-k;c.relation[t]=(t+k)%3;c.interval[t]=(int8_t)(-24+3*t+k);}
  Q(ga_configure(&c));g2_ui.desired=c;action(GB_CAPTURE,k);Q(gb.result==GB_OK&&gb.valid>>k&1u);saved[k]=c;Q(!memcmp(&gb.slot[k],&c,sizeof c));
 }
 for(unsigned k=0;k<4;k++){action(GB_RECALL,k);Q(gb.result==GB_OK&&!memcmp(&ga.config,&saved[k],sizeof ga.config));Q(!memcmp(&g2_ui.desired,&saved[k],sizeof ga.config));}
 action(GB_CLEAR,1);ga_config_t old=ga.config;action(GB_RECALL,1);Q(gb.result==GB_EMPTY&&!memcmp(&old,&ga.config,sizeof old));
 gb.slot[2].relation[0]=255;action(GB_RECALL,2);Q(gb.result==GB_INVALID&&!memcmp(&old,&ga.config,sizeof old));gb.slot[2]=saved[2];
 Q(gb_send(&g2_mailbox,&g2_ui,GB_CAPTURE,4)==GB_INVALID);
 /* Same command epoch; capture base, never effective. Recall keeps every phase. */
 for(unsigned id=1;id<=6;id++)for(unsigned phase=GE_ATTACK;phase<=GE_RETURN;phase++){
  if(id==5&&phase==GE_ATTACK)continue;
  Q(ge_request_trigger(id)==GE_ACCEPTED);render(1);if(phase>=GE_HOLD&&ge.phase==GE_ATTACK)render(ge.left);if(phase==GE_RETURN)render(ge.left);
  unsigned actual_phase=ge.phase,left=ge.left;ga_config_t base=ga.config;
  action(GB_CAPTURE,3);Q(!memcmp(&gb.slot[3],&base,sizeof base));
  unsigned mask=ge_mask();unsigned before[4];for(unsigned k=0;k<4;k++)before[k]=ge_value(k);
  /* Consume without advancing a render tick to observe atomic base mutation. */
  Q(gb_send(&g2_mailbox,&g2_ui,GB_RECALL,0)==GB_NONE);g2_consume();Q(gb.result==GB_OK&&!memcmp(&ga.config,&saved[0],sizeof ga.config));
  Q(ge.phase==actual_phase&&ge.left<=left);for(unsigned k=0;k<4;k++)if(mask>>k&1u)Q(ge_value(k)==before[k]);sync_memory();
  Q(ge_request_cancel()==GE_ACCEPTED);render(1);Q(ge.cancelling);action(GB_RECALL,3);render(GE_BLOCKS(250)+8);Q(!ge.id&&!memcmp(&ga.config,&base,sizeof base));
 }
 /* Later encoder edits survive recall, including edit then return to old value. */
 g2_ui.desired=ga.config;Q(gb_send(&g2_mailbox,&g2_ui,GB_RECALL,0)==GB_NONE);
 ga_config_t before=g2_ui.desired;g2_ui.desired.energy=72;g2_ui.desired.duration=FS;gb_edits(&g2_ui,&before);g2_ui.dirty=1;
 render(1);sync_memory();Q(ga.config.energy==72&&ga.config.duration==FS&&ga.config.space==saved[0].space);Q(!g2_ui.memory_pending);
 /* Recall changes configuration, never the admitted notes or unrelated owners. */
 ga_config_t live=ga.config;live.energy=127;live.duration=4*FS;live.mask=15;live.target[0]=0;live.link[0]=127;live.motion=live.chaos=live.space=0;Q(ga_configure(&live));g2_ui.desired=live;
 ga.rng=1;opportunity();input(0,60);Q(count_storm()==1);unsigned local=rid(IO_LOCAL,0,255,0);Q(local);IO_ON_(IO_SEQ,&trk[0],60,96);unsigned seq=rid(IO_SEQ,0,255,60);Q(seq);uint64_t ticket=0;for(unsigned n=0;n<4;n++)if(ga.note[n].ticket)ticket=ga.note[n].ticket;Q(ticket);
 action(GB_RECALL,0);Q(ga_request(ticket)&&rid(IO_LOCAL,0,255,0)&&rid(IO_SEQ,0,255,60));
 /* STOP wins pending command; slots survive. */
 unsigned valid=gb.valid;Q(gb_send(&g2_mailbox,&g2_ui,GB_CLEAR,0)==GB_NONE);g2_stop(&g2_mailbox,&g2_ui);render(1);sync_memory();Q(gb.valid==valid&&!g2_ui.memory_pending);Q(rid(IO_SEQ,0,255,60));IO_OFF_(IO_SEQ,&trk[0],60);close_all();sync_memory();
 Q(ga.state==GA_IDLE&&ow_state.state==OW_OFF);action(GB_RECALL,0);Q(gb.result==GB_OK);action(GB_CAPTURE,0);Q(gb.result==GB_OK);
 /* Panic/overflow reject before mutation; project fences erase runtime slots. */
 for(unsigned reset=0;reset<3;reset++){
  begin_memory();action(GB_CAPTURE,0);Q(gb_send(&g2_mailbox,&g2_ui,GB_CLEAR,0)==GB_NONE);
  if(reset==0)panic_req=15;else if(reset==1)midi_in_overflow=1;else {static project_t p;project_capture(&p);Q(!project_restore_runtime(&p));}
  render(1);sync_memory();Q(!g2_ui.memory_pending);Q(reset==2?!gb.valid:gb.valid==1);close_all();
 }
 begin_memory();g2_ui.memory_next=UINT32_MAX;Q(gb_send(&g2_mailbox,&g2_ui,GB_CAPTURE,0)==GB_EXHAUSTED);g2_ui.memory_next=0;g2_mailbox.memory_generation=UINT32_MAX;Q(gb_send(&g2_mailbox,&g2_ui,GB_CAPTURE,0)==GB_EXHAUSTED);g2_mailbox.memory_generation=0;
 /* One boundary: MEMORY recall accepts base before pending TRIGGER. */
 action(GB_CAPTURE,0);Q(ge_request_trigger(3)==GE_ACCEPTED);Q(gb_send(&g2_mailbox,&g2_ui,GB_RECALL,0)==GB_NONE);render(1);sync_memory();Q(ge.id==3&&gb.result==GB_OK&&!memcmp(&ga.config,&gb.slot[0],sizeof ga.config));
 Q(ge_request_cancel()==GE_ACCEPTED);render(1);render(GE_BLOCKS(250));
 ga_config_t unchanged=ga.config;g2_packet_t bad={0};bad.memory_seq=1;bad.memory_command=GB_RECALL;bad.memory_slot=4;gb_consume(&bad);Q(gb.result==GB_INVALID&&!memcmp(&unchanged,&ga.config,sizeof unchanged));
 for(unsigned n=0;n<10000;n++){action(GB_CAPTURE,n&3);action(GB_RECALL,n&3);if(!(n%3))action(GB_CLEAR,n&3);}close_all();
 printf("MEMORY actual checks=%u slots=%zu state=%zu mailbox=%zu foreground=%zu status=%zu PASS\n",checks,sizeof gb.slot,sizeof gb,sizeof g2_mailbox,sizeof g2_ui,sizeof(g2_status_t));return 0;
}
