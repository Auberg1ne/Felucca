/* SPDX-License-Identifier: GPL-3.0-only */
static unsigned setup_divisions;
#define GX_SETUP_DIV(a,b) (setup_divisions++,(a)/(b))
#include "release_no_main.h"
static unsigned serial;
static void action(unsigned command,unsigned slot,unsigned arg)
{g2_packet_t p={0};p.memory_seq=++serial;p.memory_generation=g2_mailbox.memory_generation;p.memory_command=(uint8_t)command;p.memory_slot=(uint8_t)slot;p.morph_argument=arg;gb_consume(&p);}
static void begin(void)
{
 release_start(V_POLY);memset(&gb,0,sizeof gb);gx_cancel();ge_fence();
 for(unsigned s=0;s<4;s++){
  ga_config_t c=ga.config;c.duration=s==0?CTL:s==1?511:s==2?FS:4*FS;c.energy=(uint8_t)(s*41);c.motion=(uint8_t)(s*39);c.chaos=(uint8_t)(s*37);c.space=(uint8_t)(s*35);c.mask=(uint8_t)(15u^(1u<<s));
  for(unsigned k=0;k<4;k++){c.target[k]=(uint8_t)((k+s)&3u);c.link[k]=(uint8_t)(127-s*32-k);c.focus[k]=(uint8_t)(127-s*35-k);c.relation[k]=(uint8_t)((s+k)%3);c.interval[k]=(int8_t)(-24+12*s+k);}
  Q(gx_valid(&c));gb.slot[s]=c;
 }gb.valid=15;
}
static unsigned lerp(unsigned a,unsigned b,unsigned k,unsigned n)
{return a+(a>b?-1:1)*(int)((uint64_t)(a>b?a-b:b-a)*k/n);}
int main(void)
{
 begin();ga_config_t saved[4];memcpy(saved,gb.slot,sizeof saved);uint32_t rng=ga.rng,crng=gc_rng;
 for(unsigned a=0;a<4;a++)for(unsigned b=0;b<4;b++)if(a!=b)for(unsigned d=0;d<6;d++){
  memcpy(gb.slot,saved,sizeof saved);gb.valid=15;action(GB_MORPH_START,a,b|(d<<2));Q(gb.result==GB_OK&&gx.active&&g2_config_equal(&ga.config,&saved[a]));
  unsigned n=GX_BLOCKS[d],divs=setup_divisions;gx_block(1,1);Q(gx.left==n);gcp.valid=15;
  /* Slot overwrite/clear cannot mutate immutable accepted endpoint copies. */
  gb.slot[b]=saved[a];gb.valid&=(uint8_t)~(1u<<a);
  for(unsigned k=1;k<=n;k++){
   unsigned was_mid=gx.midpoint;gx_block(1,1);
   for(unsigned field=0;field<12;field++)Q(((uint8_t*)&ga.config)[GX_OFF[field]]==lerp(((uint8_t*)&saved[a])[GX_OFF[field]],((uint8_t*)&saved[b])[GX_OFF[field]],k,n));
   Q(ga.config.duration==lerp(saved[a].duration,saved[b].duration,k,n));
   const ga_config_t*discrete=k*2u<n?&saved[a]:&saved[b];Q(ga.config.mask==discrete->mask);
   for(unsigned j=0;j<4;j++)Q(ga.config.target[j]==discrete->target[j]&&ga.config.relation[j]==discrete->relation[j]&&ga.config.interval[j]==discrete->interval[j]);
   if(!was_mid&&gx.midpoint){Q(!gcp.valid);gcp.valid=15;}else Q(gcp.valid==15);
   Q(gx_valid(&ga.config)&&setup_divisions==divs);
  }
  Q(!gx.active&&g2_config_equal(&ga.config,&saved[b])&&ga.rng==rng&&gc_rng==crng);
 }
 memcpy(gb.slot,saved,sizeof saved);gb.valid=15;
 action(GB_MORPH_START,0,0);Q(gb.result==GB_INVALID&&!gx.active);gb.valid=1;action(GB_MORPH_START,0,1);Q(gb.result==GB_EMPTY&&!gx.active);gb.valid=15;
 ga_config_t before=ga.config;gb.slot[1].interval[0]=25;action(GB_MORPH_START,0,1);Q(gb.result==GB_INVALID&&g2_config_equal(&ga.config,&before));gb.slot[1]=saved[1];
 action(GB_MORPH_START,0,1|(3<<2));Q(gb.result==GB_OK);gx_block(1,1);gx_block(1,1);before=ga.config;
 action(GB_MORPH_START,2,3);Q(gb.result==GB_BUSY&&g2_config_equal(&before,&ga.config));action(GB_CAPTURE,2,0);Q(g2_config_equal(&gb.slot[2],&before));action(GB_CLEAR,1,0);Q(gx.active&&g2_config_equal(&gx.b,&saved[1]));action(GB_MORPH_CANCEL,0,0);Q(!gx.active&&g2_config_equal(&before,&ga.config));
 for(unsigned field=0;field<26;field++){
  memcpy(gb.slot,saved,sizeof saved);gb.valid=15;action(GB_MORPH_START,0,1|(3<<2));gx_block(1,1);for(unsigned n=0;n<100;n++)gx_block(1,1);
  before=ga.config;action(GB_MORPH_EDIT,field,7);Q(gb.result==GB_OK&&!gx.active&&gx_valid(&ga.config));if(field!=0)Q(ga.config.energy==before.energy);if(field!=25)Q(ga.config.duration==before.duration);
 }
 for(unsigned id=1;id<=6;id++){
  memcpy(gb.slot,saved,sizeof saved);gb.valid=15;action(GB_MORPH_START,0,1|(3<<2));Q(ge_request_trigger(id)==GE_ACCEPTED);render(1);Q(ge.id==id);unsigned divs=setup_divisions;
  for(unsigned n=0;n<18000;n++){gx_block(1,1);ge_block(1,1,g2_mailbox.stop_req,g2_mailbox.stop_ack);Q(gx_valid(&ga.config)&&setup_divisions==divs);if(!ge.id&&!gx.active)break;}
  Q(!gx.active&&!ge.id&&g2_config_equal(&ga.config,&saved[1]));for(unsigned k=0;k<4;k++)Q(ge_value(k)==ge_base(k));
  action(GB_MORPH_START,0,1|(3<<2));Q(ge_request_trigger(id)==GE_ACCEPTED);render(1);Q(ge_request_cancel()==GE_ACCEPTED);render(1);unsigned left=ge.left;Q(left==GE_BLOCKS(250));
  while(left--){gx_block(1,1);ge_block(1,1,g2_mailbox.stop_req,g2_mailbox.stop_ack);Q(ge.left==left);}Q(!ge.id&&gx.active);action(GB_RECALL,0,0);Q(!gx.active&&g2_config_equal(&ga.config,&saved[0]));
 }
 /* Actual macro-zero consumers after a MORPH, with retained HOLD seeds. */
 gx_cancel();ge_fence();ga_config_t z=ga.config;z.mask=15;z.energy=z.motion=z.chaos=z.space=127;gb.slot[0]=z;z.energy=z.motion=z.chaos=z.space=0;gb.slot[1]=z;gb.valid=3;
 action(GB_MORPH_START,0,1);gx_block(1,1);while(gx.left>1)gx_block(1,1);for(unsigned n=0;n<4;n++)gs.recent[n]=GS_RECENT;gx_block(1,1);Q(!gx.active&&!GE_ENERGY&&!GE_MOTION&&!GE_CHAOS&&!GE_SPACE);for(unsigned n=0;n<4;n++)Q(!gs.recent[n]);
 uint32_t phase=gm_phase,chaos_rng=gc_rng;unsigned admitted=ga.accepted;Q(gh_request_on());render(1);opportunity();input(0,60);Q(gh.valid&&ga.accepted==admitted&&rid(IO_LOCAL,0,255,0));render(64);Q(gm_phase==phase&&gc_rng==chaos_rng&&ga.accepted==admitted&&gh.valid);close_all();
 for(unsigned fence=0;fence<6;fence++){
  close_all();begin();action(GB_MORPH_START,0,1);Q(gx.active);if(fence==0)ga_stop();if(fence==1)panic_req=15;if(fence==2)midi_in_overflow=1;if(fence==3){static project_t p;project_capture(&p);Q(!project_restore_runtime(&p));}if(fence==4)trk[1].p[P_VOICE]=V_MONO;if(fence==5)trk[1].eng_req=ENGI_SAMPLE;
  render(1);Q(!gx.active);if(fence==4)trk[1].p[P_VOICE]=V_POLY;close_all();
 }
 begin();for(unsigned n=0;n<10000;n++){action(GB_MORPH_START,n&3,((n+1)&3)|(3<<2));Q(gx.active);gx_block(1,1);gx_block(1,1);action(GB_MORPH_CANCEL,0,0);Q(!gx.active);}close_all();
 printf("MORPH actual checks=%u all12 ordered pairs/six spans, midpoint/history, immutable endpoints, edits, six gestures/RETURN/CANCEL, fences and10000 cycles PASS state=%zu\n",checks,sizeof gx);return 0;
}
