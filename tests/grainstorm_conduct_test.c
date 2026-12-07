/* SPDX-License-Identifier: GPL-3.0-only */
#include "release_no_main.h"
static void begin(void)
{release_start(V_POLY);Q(!ge.id);ga_config_t c=ga.config;c.energy=64;c.motion=17;c.chaos=23;c.space=41;Q(ga_configure(&c));}
static void command(unsigned id){Q(ge_request_trigger(id)==GE_ACCEPTED);render(1);Q(ge.id==id&&ge_mail.result==GE_ACCEPTED);}
static void tick(unsigned n){render(n);for(unsigned k=0;k<4;k++)Q(ge_value(k)<=127);}
int main(void)
{
 begin();ga_config_t base=ga.config;unsigned values[4]={64,17,23,41};uint32_t private_rng=gc_rng;
 for(unsigned id=1;id<=6;id++){
  command(id);const ge_spec_t*s=&GE_SPEC[id-1];Q(ge.phase==(s->attack?GE_ATTACK:GE_HOLD));for(unsigned k=0;k<4;k++)Q(ge_value(k)==(id==5&&k==0?0:values[k]));
  if(s->attack){tick(s->attack);Q(ge.phase==GE_HOLD);}
  for(unsigned k=0;k<4;k++)Q(ge_value(k)==(s->mask>>k&1u?s->target[k]:values[k]));tick(s->hold);Q(ge.phase==GE_RETURN);tick(s->ret);Q(!ge.id&&ge.phase==GE_IDLE);
  Q(!memcmp(&ga.config,&base,sizeof base)&&gc_rng==private_rng&&!ga.accepted);for(unsigned k=0;k<4;k++)Q(ge_value(k)==values[k]);
 }
 /* Replacement begins at the current values, except immediate BREAK removal. */
 command(2);tick(300);unsigned before[4];for(unsigned k=0;k<4;k++)before[k]=ge_value(k);Q(ge_request_trigger(3)==GE_ACCEPTED);render(1);for(unsigned k=0;k<4;k++)Q(ge_value(k)==before[k]);Q(ge.id==3);
 command(5);Q(!GE_ENERGY&&GE_MOTION==ga.config.motion&&GE_CHAOS==ga.config.chaos&&GE_SPACE==ga.config.space);
 /* Complete base edits are accepted during ATTACK/HOLD/RETURN, never lost. */
 for(unsigned phase=GE_ATTACK;phase<=GE_RETURN;phase++){
  command(1);if(phase>=GE_HOLD)tick(GE_SPEC[0].attack);if(phase==GE_RETURN)tick(GE_SPEC[0].hold);
  ga_config_t c=ga.config;c.energy=100+phase;c.motion=40+phase;c.chaos=50+phase;c.space=60+phase;unsigned left=ge.left;for(unsigned k=0;k<4;k++)before[k]=ge_value(k);Q(ga_configure(&c));Q(ge.left==left);for(unsigned k=0;k<4;k++)Q(ge_value(k)==before[k]);
  unsigned bound=GE_SPEC[0].attack+GE_SPEC[0].hold+GE_SPEC[0].ret+1;for(unsigned n=0;ge.id&&n<bound;n++)tick(1);Q(!ge.id);for(unsigned k=0;k<4;k++)Q(ge_value(k)==ge_base(k));
 }
 /* Repeated cancellation cannot pause or extend the original return deadline. */
 command(2);tick(400);Q(ge_request_cancel()==GE_ACCEPTED);render(1);Q(ge.cancelling&&ge.left==GE_BLOCKS(250));
 for(unsigned n=GE_BLOCKS(250);n;n--){Q(ge_request_cancel()==GE_ACCEPTED);render(1);Q(ge.left==n-1);}Q(!ge.id);
 /* Effective SPACE0 clears recency without changing the positive base value. */
 command(1);gs.recent[0]=GS_RECENT;tick(GE_SPEC[0].attack);Q(!GE_SPACE&&ga.config.space>0&&!gs.recent[0]);Q(!GE_CHAOS);uint32_t rng=gc_rng;tick(100);Q(gc_rng==rng);
 /* Base edits then TRIGGER at one boundary: selected targets win, base retained. */
 ga_config_t c=ga.config;c.energy=73;g2_ui.desired=c;g2_ui.dirty=1;g2_send(&g2_mailbox,&g2_ui);Q(ge_request_trigger(4)==GE_ACCEPTED);render(1);Q(ge.id==4&&ga.config.energy==73);
 /* All authoritative fences reject pending actions; no future resurrection. */
 for(unsigned reset=0;reset<6;reset++){
  close_all();begin();command(2);Q(ge_request_trigger(3)==GE_ACCEPTED);
  if(reset==0)ga_stop();if(reset==1)panic_req=15;if(reset==2)midi_in_overflow=1;if(reset==3){static project_t p;project_capture(&p);Q(!project_restore_runtime(&p));}if(reset==4)trk[1].p[P_VOICE]=V_MONO;if(reset==5)trk[1].eng_req=ENGI_SAMPLE;
  render(1);Q(!ge.id&&!ge_mail.ready);for(unsigned k=0;k<4;k++)Q(ge_value(k)==ge_base(k));if(reset==4)trk[1].p[P_VOICE]=V_POLY;close_all();render(8);Q(!ge.id);
 }
 begin();command(3);unsigned left=ge.left;ga_block(16);Q(ge.left==left&&ge.id==3);ga_end_events();ga_after();close_all();
 printf("Conduct actual checks=%u runtime=%zu mailbox=%zu base=%zu PASS\n",checks,sizeof ge,sizeof ge_mail,sizeof(ga_config_t));return 0;
}
