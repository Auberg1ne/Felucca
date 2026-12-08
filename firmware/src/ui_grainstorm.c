/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_GRAINSTORM_ALPHA
static int g2_page(const page_t*p)
{return (p->graph>=GR_STORM&&p->graph<=GR_STORM_INFO)
#if FELUCCA_GRAINSTORM_COUNTERPOINT
 ||p->graph==GR_STORM_REL
#endif
#if FELUCCA_GRAINSTORM_CONDUCTOR
 ||p->graph==GR_STORM_FOCUS
#endif
#if FELUCCA_GRAINSTORM_MOTION
 ||p->graph==GR_STORM_CONDUCTOR
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
 ||p->graph==GR_STORM_GESTURES
#if FELUCCA_GRAINSTORM_MEMORY
 ||p->graph==GR_STORM_MEMORY
#if FELUCCA_GRAINSTORM_MORPH
 ||p->graph==GR_STORM_MORPH
#if FELUCCA_GRAINSTORM_SEQUENCE
 ||p->graph==GR_STORM_SEQUENCE||p->graph==GR_STORM_STEP_EDIT
#endif
#endif
#endif
#endif
 ;}
#if FELUCCA_GRAINSTORM_HOLD
/* Explicit gestures only: BUSY is displayed, never queued or retried. */
static void g2_hold_edit(int32_t steps)
{
 unsigned notice=steps>0?1:2;
 if(g2_ui.hold_notice==notice&&g2_ui.hold_wait)return;
 if(steps>0&&!gh_request_on()){g2_ui.hold_notice=3;g2_ui.hold_wait=2;return;}
 if(steps<0)gh_request_off();
 g2_ui.hold_notice=(uint8_t)notice;g2_ui.hold_wait=2;
}
#endif
#if FELUCCA_GRAINSTORM_RELEASE
static void g2_release_edit(int32_t steps)
{
 unsigned notice=steps>0?1:2;
 if(g2_ui.release_notice==notice&&g2_ui.release_wait)return;
 if(steps>0&&!gp_request_on()){g2_ui.release_notice=3;g2_ui.release_wait=2;return;}
 if(steps<0)gp_request_off();
 g2_ui.release_notice=(uint8_t)notice;g2_ui.release_wait=2;
}
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
static const char*ge_name(unsigned id)
{static const char*const names[]={"NONE","GATHER","SCATTER","RISE","SUSPEND","BREAK","DISSOLVE"};return id<=6?names[id]:"INVALID";}
static const char*ge_phase_name(unsigned phase)
{static const char*const names[]={"IDLE","ATTACK","HOLD","RETURN"};return names[phase&3u];}
static const char*ge_command_name(unsigned state)
{
 if(state>=6)return "STATUS UNAVAILABLE";
 if(g2_ui.gesture_wait){unsigned n=g2_ui.gesture_notice;return n==GE_BUSY?"BUSY - NOT QUEUED":n==GE_EXHAUSTED?"GENERATION EXHAUSTED":n==GE_STALE?"STALE - NOT RETRIED":n==GE_BLOCKED?"REQUEST REFUSED":"COMMAND PENDING";}
 if(g2_ui.view.conduct&(1u<<12))return "COMMAND PENDING";
 unsigned result=g2_ui.view.conduct>>8&7u;
 return result==GE_BLOCKED?"REFUSED - NOT PLAYING":result==GE_STALE?"STALE - NOT RETRIED":result==GE_FENCED?"LIFECYCLE RESET":result==GE_EXHAUSTED?"GENERATION EXHAUSTED":result==GE_CANCELLED?"CANCEL ACKNOWLEDGED":result==GE_ACCEPTED?"TRIGGER ACKNOWLEDGED":"NO COMMAND";
}
#endif
#if FELUCCA_GRAINSTORM_MEMORY
#define g2_edit_impl g2_edit_inner
#else
#define g2_edit_impl g2_edit
#endif
static void g2_edit_impl(const page_t*p,unsigned slot,int32_t steps)
{
#if FELUCCA_GRAINSTORM_HOLD
 g2_init(&g2_ui);if(!steps||slot>3)return;
 if(p->graph==GR_STORM_INFO){
#if FELUCCA_GRAINSTORM_HOLD
  if(slot==2)g2_hold_edit(steps);
#if FELUCCA_GRAINSTORM_RELEASE
  if(slot==3)g2_release_edit(steps);
#endif
#endif
  return;
 }
 steps=clamp(steps,-4000,4000);
#else
 g2_init(&g2_ui);if(!steps||slot>3||p->graph==GR_STORM_INFO)return;steps=clamp(steps,-4000,4000);
#endif
#if FELUCCA_GRAINSTORM_MEMORY
 if(p->graph==GR_STORM_MEMORY){
  if(slot==0){g2_ui.memory_selection=(uint8_t)clamp((int32_t)g2_ui.memory_selection+steps,0,3);g2_ui.memory_clear=0;}
  else if(slot==3){
   if(steps>0)g2_ui.memory_clear=1;
   else if(g2_ui.memory_clear){g2_ui.memory_clear=0;g2_ui.memory_notice=(uint8_t)gb_send(&g2_mailbox,&g2_ui,GB_CLEAR,g2_ui.memory_selection);}
  }else if(steps>0){g2_ui.memory_clear=0;g2_ui.memory_notice=(uint8_t)gb_send(&g2_mailbox,&g2_ui,slot==1?GB_CAPTURE:GB_RECALL,g2_ui.memory_selection);}
  return;
 }
 g2_ui.memory_clear=0;
#endif
 ga_config_t*c=&g2_ui.desired;
#if FELUCCA_GRAINSTORM_CONDUCTING
 if(p->graph==GR_STORM_GESTURES){
  if(slot==0)g2_ui.gesture_selection=(uint8_t)clamp((int32_t)g2_ui.gesture_selection+steps,0,5);
  else if(slot==1){g2_ui.gesture_notice=(uint8_t)(steps>0?ge_request_trigger(g2_ui.gesture_selection+1u):ge_request_cancel());g2_ui.gesture_wait=2;}
  return;
 }
#endif
#if FELUCCA_GRAINSTORM_MOTION
 if(p->graph==GR_STORM_CONDUCTOR){
  if(slot==0)c->energy=(uint8_t)clamp((int32_t)c->energy+steps,0,127);
  else if(slot==1)c->motion=(uint8_t)clamp((int32_t)c->motion+steps,0,127);
#if FELUCCA_GRAINSTORM_CHAOS
  else if(slot==2)c->chaos=(uint8_t)clamp((int32_t)c->chaos+steps,0,127);
#if FELUCCA_GRAINSTORM_SPACE
  else if(slot==3)c->space=(uint8_t)clamp((int32_t)c->space+steps,0,127);
#endif
#endif
  else return;
  g2_ui.dirty=1;return;
 }
#endif
#if FELUCCA_GRAINSTORM_CONDUCTOR
 if(p->graph==GR_STORM_FOCUS){c->focus[slot]=(uint8_t)clamp((int32_t)c->focus[slot]+steps,0,127);g2_ui.dirty=1;return;}
#endif
#if FELUCCA_GRAINSTORM_COUNTERPOINT
 if(p->graph==GR_STORM_REL){
  unsigned source=g2_ui.relation_source;
  if(slot==0){g2_ui.relation_source=(uint8_t)clamp((int32_t)source+(steps>0?1:-1),0,3);return;}
  if(slot==1)c->relation[source]=(uint8_t)clamp((int32_t)c->relation[source]+(steps>0?1:-1),GCP_FOLLOW,GCP_CONTRAST);
  else if(slot==2)c->interval[source]=(int8_t)clamp((int32_t)c->interval[source]+steps,-24,24);
  else return;
  g2_ui.dirty=1;return;
 }
#endif
 if(p->graph==GR_STORM){
  if(slot==0){if(steps>0)g2_play(&g2_ui);else g2_stop(&g2_mailbox,&g2_ui);return;}
  if(slot==1)c->energy=(uint8_t)clamp((int32_t)c->energy+steps,0,127);
  if(slot==2)c->mask=(uint8_t)clamp((int32_t)c->mask+steps,0,15);
  if(slot==3){int32_t ms=(int32_t)((c->duration*1000u+FS-1)/FS);ms=clamp(ms+steps*10,1,4000);c->duration=(uint32_t)ms*FS/1000u;if(c->duration<CTL)c->duration=CTL;}
 }else{
  unsigned source=(p->graph==GR_STORM_L1?0:2)+slot/2;
  if(slot&1)c->link[source]=(uint8_t)clamp((int32_t)c->link[source]+steps,0,127);
  else c->target[source]=(uint8_t)clamp((int32_t)c->target[source]+(steps>0?1:-1),0,3);
 }
 g2_ui.dirty=1;
}
#undef g2_edit_impl
#if FELUCCA_GRAINSTORM_MEMORY
#if FELUCCA_GRAINSTORM_MORPH
static int gx_ui_field(const page_t*p,unsigned slot)
{
 if(slot>3)return -1;
 if(p->graph==GR_STORM_CONDUCTOR)return (int)slot;
 if(p->graph==GR_STORM_FOCUS)return 4+(int)slot;
 if(p->graph==GR_STORM_REL)return slot==1?16+g2_ui.relation_source:slot==2?20+g2_ui.relation_source:-1;
 if(p->graph==GR_STORM_L1||p->graph==GR_STORM_L2){unsigned source=(p->graph==GR_STORM_L1?0:2)+slot/2;return (int)((slot&1?12:8)+source);}
 if(p->graph==GR_STORM)return slot==1?0:slot==2?24:slot==3?25:-1;
 return -1;
}
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
static const char*gy_name(unsigned action)
{static const char*const names[]={"EMPTY","WAIT","RECALL","MORPH","GESTURE"};return action<=GY_GESTURE?names[action]:"INVALID";}
static void gy_ui_send(unsigned command,unsigned slot,uint32_t argument)
{
 if(command!=GB_SCORE_STOP&&(!g2_ui.available||fm1_ms-g2_ui.view.ms>1000u)){g2_ui.memory_notice=GB_STALE;return;}
 g2_ui.memory_notice=(uint8_t)gx_send(&g2_mailbox,&g2_ui,command,slot,argument);
}
static void gy_ui_edit(const page_t*p,unsigned slot,int32_t steps)
{
 if(!steps||slot>3)return;steps=clamp(steps,-4000,4000);
 if(p->graph==GR_STORM_SEQUENCE){
  if(slot==0)g2_ui.sequence_selection=(uint8_t)clamp((int32_t)g2_ui.sequence_selection+steps,0,7);
  else if(slot==1)gy_ui_send(steps>0?GB_SCORE_START:GB_SCORE_STOP,0,0);
  else if(slot==2)gy_ui_send(GB_SCORE_MODE,0,steps>0);
  else if(steps>0){for(unsigned i=0;i<NPAGES;i++)if(PAGES[i].graph==GR_STORM_STEP_EDIT){ui.page=i;ui.force=1;break;}}
  return;
 }
 unsigned index=g2_ui.sequence_selection;gy_step_t s=g2_ui.view.score[index];
 if(slot==0){s.action=(uint8_t)clamp((int32_t)s.action+steps,0,GY_GESTURE);s.a=s.action==GY_GESTURE?1:0;s.b=s.action==GY_MORPH?1:0;}
 else if(slot==1){if(s.action==GY_RECALL||s.action==GY_MORPH)s.a=(uint8_t)clamp((int32_t)s.a+steps,0,3);else if(s.action==GY_GESTURE)s.a=(uint8_t)clamp((int32_t)s.a+steps,1,6);else return;}
 else if(slot==2){if(s.action!=GY_MORPH)return;s.b=(uint8_t)clamp((int32_t)s.b+steps,0,3);}
 else {if(!s.action)return;s.duration=(uint8_t)clamp((int32_t)s.duration+steps,0,5);}
 gy_ui_send(GB_SCORE_EDIT,index,gy_pack(s));
}
#endif
static void g2_edit(const page_t*p,unsigned slot,int32_t steps)
{
#if FELUCCA_GRAINSTORM_MORPH
 g2_init(&g2_ui);
#if FELUCCA_GRAINSTORM_SEQUENCE
 if(p->graph==GR_STORM_SEQUENCE||p->graph==GR_STORM_STEP_EDIT){gy_ui_edit(p,slot,steps);return;}
#endif
 if(p->graph==GR_STORM_MORPH){
  if(!steps||slot>3)return;steps=clamp(steps,-4000,4000);
  if(slot==0)g2_ui.morph_from=(uint8_t)clamp((int32_t)g2_ui.morph_from+steps,0,3);
  else if(slot==1)g2_ui.morph_to=(uint8_t)clamp((int32_t)g2_ui.morph_to+steps,0,3);
  else if(slot==2)g2_ui.morph_duration=(uint8_t)clamp((int32_t)g2_ui.morph_duration+steps,0,5);
  else {
   unsigned command=steps>0?GB_MORPH_START:GB_MORPH_CANCEL;
   unsigned result=gx_send(&g2_mailbox,&g2_ui,command,g2_ui.morph_from,g2_ui.morph_to|((uint32_t)g2_ui.morph_duration<<2));
   g2_ui.memory_notice=(uint8_t)result;if(result==GB_NONE&&command==GB_MORPH_START)g2_ui.morph_context=1;
  }
  return;
 }
 int field=gx_ui_field(p,slot);
 if(g2_ui.morph_context&&field>=0&&steps){
  steps=clamp(steps,-4000,4000);g2_ui.memory_notice=(uint8_t)gx_send(&g2_mailbox,&g2_ui,GB_MORPH_EDIT,(unsigned)field,(uint16_t)(int16_t)steps);return;
 }
#endif
 ga_config_t before=g2_ui.desired;g2_edit_inner(p,slot,steps);gb_edits(&g2_ui,&before);
}
static unsigned gb_config_pending(void)
{return g2_mailbox.ready&&!g2_mailbox.packet.memory_command;}
static const char*gb_result_name(unsigned state)
{
 if(state>=6)return "STATUS UNAVAILABLE";
 if(g2_ui.memory_notice==GB_BUSY)return "BUSY - NOT QUEUED";
 if(g2_ui.memory_pending)return "COMMAND PENDING";
 static const char*const names[]={"NO COMMAND","ACKNOWLEDGED","EMPTY SLOT","INVALID CONFIG","DOMAIN REFUSED","STALE - NOT RETRIED","BUSY - NOT QUEUED","GENERATION EXHAUSTED"};
 return names[g2_ui.memory_notice&7u];
}
#endif
static const char*g2_state_name(uint32_t state)
{
 static const char*const names[]={"IDLE","STARTING","PLAYING","DRAINING","BLOCKED","FAULT"};
 return state<=GA_FAULT?names[state]:"INVALID";
}
static int g2_config_equal(const ga_config_t*a,const ga_config_t*b)
{
 if(a->duration!=b->duration||a->mask!=b->mask||a->energy!=b->energy)return 0;
 for(unsigned k=0;k<4;k++)if(a->target[k]!=b->target[k]||a->link[k]!=b->link[k])return 0;
#if FELUCCA_GRAINSTORM_COUNTERPOINT
 for(unsigned k=0;k<4;k++)if(a->relation[k]!=b->relation[k]||a->interval[k]!=b->interval[k])return 0;
#endif
#if FELUCCA_GRAINSTORM_CONDUCTOR
 for(unsigned k=0;k<4;k++)if(a->focus[k]!=b->focus[k])return 0;
#endif
#if FELUCCA_GRAINSTORM_MOTION
 if(a->motion!=b->motion)return 0;
#if FELUCCA_GRAINSTORM_CHAOS
 if(a->chaos!=b->chaos)return 0;
#if FELUCCA_GRAINSTORM_SPACE
 if(a->space!=b->space)return 0;
#endif
#endif
#endif
 return 1;
}
static void g2_number(char*b,uint32_t n)
{char tmp[11];unsigned i=0,j=0;do{tmp[i++]=(char)('0'+n%10);n/=10;}while(n&&i<10);while(i)b[j++]=tmp[--i];b[j]=0;}
/* Foreground snapshot only. WAIT/STALE/INVALID must never imply IDLE. */
static unsigned g2_status_code(uint32_t now)
{return !g2_ui.available?6:now-g2_ui.view.ms>1000u?7:g2_ui.view.state<=GA_FAULT?g2_ui.view.state:8;}
static const char*g2_status_name(unsigned code)
{return code==6?"WAIT":code==7?"STALE":g2_state_name(code);}
#if FELUCCA_GRAINSTORM_HOLD
/* Foreground snapshot and foreground-local command notices only. */
static unsigned g2_hold_value(uint32_t h)
{if(!(h&1u))return 0;unsigned n=(h>>1)&15u;n=(n&5u)+((n>>1)&5u);return 1+(n&3u)+(n>>2);}
static unsigned g2_hold_code(void)
{
 unsigned state=g2_status_code(fm1_ms);if(state>=6)return state==6?6:7;
 if(g2_ui.hold_notice)return g2_ui.hold_notice+7;
 uint32_t h=g2_ui.view.hold;
 if(h&512u)return 9;
 if(h&256u)return 8;
 unsigned result=(h>>5)&7u;
 if(result==GH_BLOCKED)return 11;
 if(result==GH_STALE)return 7;
 if(result==GH_EXHAUSTED)return 12;
 return g2_hold_value(h);
}
static void g2_hold_text(unsigned code,char*v)
{
 const char*s=code==0?"HOLD OFF":code<=5?"HOLD 0/4":code==6?"HOLD WAIT":code==7?"HOLD STALE":code==8?"HOLD ON...":code==9?"HOLD OFF...":code==10?"HOLD BUSY":code==11?"HOLD REFUSED":"HOLD LIMIT";
 str_cpy(v,s,24);if(code>=1&&code<=5)v[5]=(char)('0'+code-1);
}
#endif
#if FELUCCA_GRAINSTORM_RELEASE
static unsigned g2_release_code(void)
{
 unsigned state=g2_status_code(fm1_ms);if(state>=6)return state==6?6:7;
 if(g2_ui.release_notice)return g2_ui.release_notice+7;
 uint32_t h=g2_ui.view.release;
 if(h&512u)return 9;
 if(h&256u)return 8;
 unsigned result=(h>>5)&7u;
 if(result==GH_BLOCKED)return 11;
 if(result==GH_STALE)return 7;
 if(result==GH_EXHAUSTED)return 12;
 return h&1u;
}
static void g2_release_text(unsigned code,char*v)
{str_cpy(v,code==0?"REL OFF":code==1?"REL ON":code==6?"REL WAIT":code==7?"REL STALE":code==8?"REL ON...":code==9?"REL OFF...":code==10?"REL BUSY":code==11?"REL REFUSED":"REL LIMIT",24);}
#endif
/* Initial foreground defaults intentionally have no boot command. */
static int g2_initial_ready(void)
{return g2_status_code(fm1_ms)==GA_IDLE && g2_ui.view.owner==OW_OFF && !g2_ui.view.config.duration &&
 !g2_ui.dirty && !g2_ui.play && !g2_mailbox.ready && g2_mailbox.stop_req==g2_mailbox.stop_ack;}
/* A read-only warning scan, never a mutation or an activation exception. */
static unsigned g2_legacy_mask(void)
{unsigned mask=0;for(unsigned t=0;t<NTRK;t++)if(trk[t].p[P_AMODE]||trk[t].p[P_AHOLD])mask|=1u<<t;return mask;}
/* Engineering readout plus explicit, off-only legacy ARP recovery. */
static void g2_line(const page_t*p,unsigned row,uint32_t now,char*l,char*v)
{
 l[0]=v[0]=0;const ga_config_t*c=&g2_ui.desired;
 if(row==0){str_cpy(l,p->title,24);str_cpy(v,"KEYS G1",24);v[6]=(char)('1'+song.sel);return;}
 if(row==1){str_cpy(l,"LAST STATE",24);str_cpy(v,!g2_ui.available?"WAIT":now-g2_ui.view.ms>1000u?"STALE":g2_state_name(g2_ui.view.state),24);return;}
 if(row==2){
  str_cpy(l,"COMMAND",24);str_cpy(v,g2_mailbox.stop_req!=g2_mailbox.stop_ack?"STOP PENDING":g2_ui.play?"PLAY PENDING":g2_mailbox.ready?"UPDATE SENT":"ACK / NO CMD",24);return;
 }
 if(row==3){str_cpy(l,"CONFIG",24);str_cpy(v,g2_ui.available&&!g2_ui.dirty&&!g2_ui.play&&!g2_mailbox.ready&&g2_config_equal(c,&g2_ui.view.config)?"APPLIED":g2_initial_ready()?"CONFIG ON PLAY":"EDIT PENDING",24);return;}
 #if FELUCCA_GRAINSTORM_HOLD
 if(row==4){str_cpy(l,"K3 L OFF / R ON",24);str_cpy(v,"K4 --",24);return;}
 if(row==7){str_cpy(l,"STORM HOLD",24);unsigned state=g2_status_code(now);g2_hold_text(state>=6?(state==6?6:7):g2_hold_value(g2_ui.view.hold),v);return;}
#endif
 if(row==4){str_cpy(l,"AGE ms",24);if(g2_ui.available)g2_number(v,now-g2_ui.view.ms);else str_cpy(v,"N/A",24);return;}
 if(row==5){str_cpy(l,"ATTEMPTS",24);if(g2_ui.available)g2_number(v,g2_ui.view.attempts);else str_cpy(v,"N/A",24);}
 if(row==6){str_cpy(l,"ACCEPTED",24);if(g2_ui.available)g2_number(v,g2_ui.view.accepted);else str_cpy(v,"N/A",24);}
 if(row==7){str_cpy(l,"SNAPSHOT",24);if(g2_ui.available)g2_number(v,g2_ui.view.serial);else str_cpy(v,"N/A",24);}
 if(row==8){str_cpy(l,"OWNER STATE",24);str_cpy(v,!g2_ui.available?"N/A":g2_ui.view.owner==OW_OFF?"OFF":g2_ui.view.owner==OW_OWNED?"OWNED":g2_ui.view.owner==OW_DRAIN?"DRAIN":"INVALID",24);}
 if(row==9){str_cpy(l,"K1 LEFT: ARP",24);str_cpy(v,N_AMODE[clamp(TSEL->p[P_AMODE],0,NELEM(N_AMODE)-1)],24);}
 if(row==10){
#if FELUCCA_GRAINSTORM_HOLD
 str_cpy(l,"K2: ARP HOLD",24);
#else
 str_cpy(l,"K2 LEFT: HOLD",24);
#endif
 str_cpy(v,TSEL->p[P_AHOLD]?"ON":"OFF",24);}
 if(row==11){str_cpy(l,"ARP TRACKS",24);unsigned mask=g2_legacy_mask();for(unsigned t=0;t<4;t++)v[t]=(mask>>t&1)?(char)('1'+t):'-';v[4]=0;}
 if(row==12){str_cpy(l,"FAULTS",24);if(g2_ui.available)g2_number(v,g2_ui.view.failures);else str_cpy(v,"N/A",24);}
}
#endif
