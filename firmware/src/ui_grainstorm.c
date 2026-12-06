/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_GRAINSTORM_ALPHA
static int g2_page(const page_t*p)
{return p->graph>=GR_STORM&&p->graph<=GR_STORM_INFO;}
static void g2_edit(const page_t*p,unsigned slot,int32_t steps)
{
 g2_init(&g2_ui);if(!steps||slot>3||p->graph==GR_STORM_INFO)return;steps=clamp(steps,-4000,4000);
 ga_config_t*c=&g2_ui.desired;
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
static const char*g2_state_name(uint32_t state)
{
 static const char*const names[]={"IDLE","STARTING","PLAYING","DRAINING","BLOCKED","FAULT"};
 return state<=GA_FAULT?names[state]:"INVALID";
}
static int g2_config_equal(const ga_config_t*a,const ga_config_t*b)
{
 if(a->duration!=b->duration||a->mask!=b->mask||a->energy!=b->energy)return 0;
 for(unsigned k=0;k<4;k++)if(a->target[k]!=b->target[k]||a->link[k]!=b->link[k])return 0;
 return 1;
}
static void g2_number(char*b,uint32_t n)
{char tmp[11];unsigned i=0,j=0;do{tmp[i++]=(char)('0'+n%10);n/=10;}while(n&&i<10);while(i)b[j++]=tmp[--i];b[j]=0;}
/* Foreground snapshot only. WAIT/STALE/INVALID must never imply IDLE. */
static unsigned g2_status_code(uint32_t now)
{return !g2_ui.available?6:now-g2_ui.view.ms>1000u?7:g2_ui.view.state<=GA_FAULT?g2_ui.view.state:8;}
static const char*g2_status_name(unsigned code)
{return code==6?"WAIT":code==7?"STALE":g2_state_name(code);}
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
 if(row==4){str_cpy(l,"AGE ms",24);if(g2_ui.available)g2_number(v,now-g2_ui.view.ms);else str_cpy(v,"N/A",24);return;}
 if(row==5){str_cpy(l,"ATTEMPTS",24);if(g2_ui.available)g2_number(v,g2_ui.view.attempts);else str_cpy(v,"N/A",24);}
 if(row==6){str_cpy(l,"ACCEPTED",24);if(g2_ui.available)g2_number(v,g2_ui.view.accepted);else str_cpy(v,"N/A",24);}
 if(row==7){str_cpy(l,"SNAPSHOT",24);if(g2_ui.available)g2_number(v,g2_ui.view.serial);else str_cpy(v,"N/A",24);}
 if(row==8){str_cpy(l,"OWNER STATE",24);str_cpy(v,!g2_ui.available?"N/A":g2_ui.view.owner==OW_OFF?"OFF":g2_ui.view.owner==OW_OWNED?"OWNED":g2_ui.view.owner==OW_DRAIN?"DRAIN":"INVALID",24);}
 if(row==9){str_cpy(l,"K1 LEFT: ARP",24);str_cpy(v,N_AMODE[clamp(TSEL->p[P_AMODE],0,NELEM(N_AMODE)-1)],24);}
 if(row==10){str_cpy(l,"K2 LEFT: HOLD",24);str_cpy(v,TSEL->p[P_AHOLD]?"ON":"OFF",24);}
 if(row==11){str_cpy(l,"ARP TRACKS",24);unsigned mask=g2_legacy_mask();for(unsigned t=0;t<4;t++)v[t]=(mask>>t&1)?(char)('1'+t):'-';v[4]=0;}
 if(row==12){str_cpy(l,"FAULTS",24);if(g2_ui.available)g2_number(v,g2_ui.view.failures);else str_cpy(v,"N/A",24);}
}
#endif
