/* SPDX-License-Identifier: GPL-3.0-only */
static void entered(unsigned,unsigned);static void ended(unsigned,unsigned);
#define GY_ENTER_TRACE(i,a) entered(i,a)
#define GY_END_TRACE(i,a) ended(i,a)
#include "release_no_main.h"
static unsigned serial,frame_no,last_entry,entry_count,end_count,entries[8];
static void entered(unsigned i,unsigned action)
{Q(i<8&&action&&frame_no!=last_entry);last_entry=frame_no;entries[i]++;entry_count++;}
static void ended(unsigned i,unsigned action)
{Q(i<8);end_count++;if(action==GY_MORPH)Q(!gx.active&&!gx.left&&g2_config_equal(&ga.config,&gx.b));}
static void tick(unsigned full)
{if(full)frame_no++;gx_block(1,full);gy_block(full);ge_block(1,full,g2_mailbox.stop_req,g2_mailbox.stop_ack);}
static void action(unsigned command,unsigned slot,unsigned arg)
{g2_packet_t p={0};p.memory_seq=++serial;p.memory_generation=g2_mailbox.memory_generation;p.memory_command=(uint8_t)command;p.memory_slot=(uint8_t)slot;p.morph_argument=arg;gb_consume(&p);}
static void set(unsigned i,unsigned a,unsigned x,unsigned y,unsigned d)
{action(GB_SCORE_EDIT,i,gy_pack((gy_step_t){a,x,y,d}));Q(gb.result==GB_OK);}
static void begin(void)
{
 release_start(V_POLY);gy_reset(1);gx_cancel();ge_fence();memset(&gb,0,sizeof gb);memset(entries,0,sizeof entries);entry_count=end_count=0;last_entry=UINT32_MAX;
 for(unsigned i=0;i<4;i++){ga_config_t c=ga.config;c.energy=(uint8_t)(i*41);c.motion=(uint8_t)(i*39);c.chaos=(uint8_t)(i*37);c.space=(uint8_t)(i*35);c.duration=CTL+i*111;c.mask=15;
  for(unsigned j=0;j<4;j++){c.target[j]=(uint8_t)((i+j)&3);c.link[j]=127-i*10-j;c.focus[j]=127-i*8-j;c.relation[j]=(i+j)%3;c.interval[j]=(int8_t)(-24+12*i+j);}Q(gx_valid(&c));gb.slot[i]=c;
 }gb.valid=15;
}
int main(void)
{
 begin();ga_config_t original=ga.config;
 action(GB_SCORE_START,0,0);Q(gb.result==GB_EMPTY&&!gy.active&&g2_config_equal(&original,&ga.config));
 /* Every action, duration, recall slot, MORPH pair and gesture. */
 for(unsigned a=GY_WAIT;a<=GY_GESTURE;a++)for(unsigned x=0;x<(a==GY_MORPH||a==GY_RECALL?4:a==GY_GESTURE?6:1);x++)for(unsigned y=0;y<(a==GY_MORPH?4:1);y++)if(a!=GY_MORPH||x!=y)for(unsigned d=0;d<6;d++){
  memset(gy.edit,0,sizeof gy.edit);ge_fence();set(2,a,a==GY_GESTURE?x+1:x,y,d);action(GB_SCORE_START,0,0);Q(gb.result==GB_OK&&gy.active&&gy.entry&&gy.cursor==2);unsigned before=entry_count;tick(0);Q(gy.entry&&entry_count==before);tick(1);Q(entry_count==before+1&&gy.left==GX_BLOCKS[d]);
  ga_config_t latched=gy.memory[x<4?x:0];unsigned n=gy.left;
  while(gy.active){unsigned left=gy.left;tick(0);Q(gy.left==left);tick(1);Q(gy.left==(left?left-1:0));}
  Q(entry_count==before+1&&!gy.fault&&!gx.active);if(a==GY_RECALL)Q(g2_config_equal(&ga.config,&latched));if(a==GY_MORPH)Q(g2_config_equal(&ga.config,&gy.memory[y]));
  if(a==GY_GESTURE){uint8_t ref[sizeof ge];memcpy(ref,&ge,sizeof ge);ge_fence();Q(ge_request_trigger(x+1)==GE_ACCEPTED);ge_block(1,1,g2_mailbox.stop_req,g2_mailbox.stop_ack);for(unsigned k=0;k<n;k++)ge_block(1,1,g2_mailbox.stop_req,g2_mailbox.stop_ack);Q(!memcmp(ref,&ge,sizeof ge));}
 }
 /* Mixed ONCE: empties skipped, MORPH endpoint observed before next mutation. */
 memset(gy.edit,0,sizeof gy.edit);set(0,GY_WAIT,0,0,0);set(2,GY_RECALL,1,0,0);set(4,GY_MORPH,1,2,0);set(7,GY_GESTURE,1,0,0);unsigned count=entry_count;action(GB_SCORE_START,0,0);tick(1);for(unsigned k=0;k<4*GX_BLOCKS[0];k++)tick(1);Q(!gy.active&&entry_count==count+4&&g2_config_equal(&ga.config,&gb.slot[2])&&ge.id==1);action(GB_SCORE_STOP,0,0);Q(ge.id==1);
 /* LOOP and immutable score/memory; edit/mode/slot mutations affect next START. */
 memset(gy.edit,0,sizeof gy.edit);set(3,GY_MORPH,0,1,0);action(GB_SCORE_MODE,0,1);action(GB_SCORE_START,0,0);tick(1);ga_config_t target=gy.memory[1];gy_step_t run=gy.run[3];set(3,GY_EMPTY,0,0,0);action(GB_SCORE_MODE,0,0);action(GB_CAPTURE,1,0);action(GB_CLEAR,0,0);Q(gy.loop&&gy.mode==0&&!memcmp(&run,&gy.run[3],sizeof run)&&g2_config_equal(&target,&gy.memory[1]));count=entry_count;for(unsigned k=0;k<3*GX_BLOCKS[0];k++)tick(1);Q(gy.active&&entry_count==count+3);original=ga.config;action(GB_SCORE_STOP,0,0);Q(!gy.active&&!gx.active&&g2_config_equal(&original,&ga.config));
 /* Validation refuses before cancelling a manual MORPH or applying early steps. */
 begin();action(GB_MORPH_START,0,1);Q(gx.active);original=ga.config;action(GB_SCORE_START,0,0);Q(gb.result==GB_EMPTY&&gx.active&&g2_config_equal(&original,&ga.config));set(0,GY_RECALL,2,0,0);set(7,GY_MORPH,1,1,0);action(GB_SCORE_START,0,0);Q(gb.result==GB_INVALID&&gx.active&&g2_config_equal(&original,&ga.config));set(7,GY_MORPH,1,3,0);gb.slot[3].energy=128;action(GB_SCORE_START,0,0);Q(gb.result==GB_INVALID&&gx.active&&g2_config_equal(&original,&ga.config));gb.slot[3].energy=123;action(GB_SCORE_START,0,0);Q(gb.result==GB_OK&&!gx.active&&gy.active);tick(1);
 action(GB_MORPH_START,0,1);Q(gb.result==GB_BUSY&&gy.active);action(GB_RECALL,3,0);Q(!gy.active&&g2_config_equal(&ga.config,&gb.slot[3]));
 set(0,GY_WAIT,0,0,0);set(7,GY_EMPTY,0,0,0);action(GB_SCORE_START,0,0);tick(1);action(GB_CLEAR,3,0);action(GB_RECALL,3,0);Q(gb.result==GB_EMPTY&&gy.active);action(GB_MORPH_EDIT,0,7);Q(!gy.active);action(GB_SCORE_START,0,0);tick(1);action(GB_MORPH_CANCEL,0,0);Q(!gy.active);
 for(unsigned reset=0;reset<6;reset++){
  close_all();begin();set(0,GY_WAIT,0,0,0);action(GB_SCORE_START,0,0);tick(1);unsigned before=entry_count;
  if(reset==0)ga_stop();if(reset==1)panic_req=15;if(reset==2)midi_in_overflow=1;if(reset==3){static project_t p;project_capture(&p);Q(!project_restore_runtime(&p));}if(reset==4)trk[1].p[P_VOICE]=V_MONO;if(reset==5)trk[1].eng_req=ENGI_SAMPLE;
  render(1);Q(!gy.active&&entry_count==before);Q(reset==3?gy.edit[0].action==GY_EMPTY:gy.edit[0].action==GY_WAIT);if(reset==4)trk[1].p[P_VOICE]=V_POLY;close_all();
 }
 begin();set(0,GY_WAIT,0,0,0);for(unsigned n=0;n<10000;n++){action(GB_SCORE_START,0,0);Q(gy.active);tick(1);action(GB_SCORE_STOP,0,0);Q(!gy.active);}close_all();
 printf("SEQUENCE actual checks=%u all actions/references/spans, exact ONCE/LOOP/partial boundaries, endpoint-before-entry, immutable snapshots, overrides, fences and10000 cycles PASS state=%zu step=%zu\n",checks,sizeof gy,sizeof(gy_step_t));return 0;
}
