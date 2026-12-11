/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_GRAINSTORM_ALPHA
/* Foreground only, using the existing 240x124 canvas. Never clear the visible
 * body before transferring its finished replacement. No audio activity model. */
static struct {ga_config_t config;uint32_t serial,age;uint8_t page,state,command,applied,valid;
#if FELUCCA_GRAINSTORM_HOLD
 uint32_t attempts,accepted,failures,owner;uint8_t hold,holding;
#endif
#if FELUCCA_GRAINSTORM_RELEASE
 uint8_t release;
#endif
#if FELUCCA_GRAINSTORM_COUNTERPOINT
 uint8_t source;
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
 uint32_t conduct;uint8_t selection,notice,wait;
#endif
#if FELUCCA_GRAINSTORM_MEMORY
 uint32_t memory;uint8_t memory_selection,memory_notice,memory_pending,memory_clear;
#endif
#if FELUCCA_GRAINSTORM_MORPH
 uint32_t morph;uint8_t morph_from,morph_to,morph_duration,edit_feedback;
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
 gy_step_t score[8];uint32_t sequence,sequence_step;uint8_t sequence_selection;
#endif
} g2_graph;
static void g2_arrow(unsigned source,const ga_config_t*c)
{
 static const int16_t px[4]={40,200,40,200},py[4]={42,42,99,99};
 unsigned target=c->target[source];int x=px[source],y=py[source],tx=px[target],ty=py[target];
 int on=c->link[source]!=0,active=on&&(c->mask>>source&1)&&(c->mask>>target&1);
 uint16_t color=active?GRAIN_ACCENT[source]:T_DIM;
 if(source==target){
  if(on)cv_frame(x-22,y-22,44,42,color);
  else for(int k=0;k<4;k++){cv_rect(x-22+k*12,y-22,6,1,color);cv_rect(x-22+k*12,y+19,6,1,color);}
  cv_line(x+22,y+3,x+18,y-2,color);cv_line(x+22,y+3,x+26,y-2,color);return;
 }
 int dx=tx-x,dy=ty-y,n=dx?160:57,sx=(dx>0)-(dx<0),sy=(dy>0)-(dy<0),ox=3*sy,oy=-3*sx;
 int ax=x+dx*21/n+ox,ay=y+dy*21/n+oy,bx=tx-dx*21/n+ox,by=ty-dy*21/n+oy;
 if(on)cv_line(ax,ay,bx,by,color);
 else for(unsigned k=0;k<8;k+=2)cv_line(ax+(bx-ax)*(int)k/8,ay+(by-ay)*(int)k/8,ax+(bx-ax)*(int)(k+1)/8,ay+(by-ay)*(int)(k+1)/8,color);
 cv_line(bx,by,bx-5*sx+3*sy,by-5*sy-3*sx,color);cv_line(bx,by,bx-5*sx-3*sy,by-5*sy+3*sx,color);
}
#if FELUCCA_GRAINSTORM_COUNTERPOINT
static const char*g2_relation_name(unsigned mode)
{return mode==GCP_FOLLOW?"FOLLOW":mode==GCP_ANSWER?"ANSWER":"CONTRAST";}
static void g2_relation_draw(unsigned state)
{
 cv_text(8,0,&AF_S,"RELATION",T_TEXT);cv_text_r(232,0,&AF_S,g2_status_name(state),T_THEME,T_BG);
 for(unsigned source=0;source<4;source++){
  const ga_config_t*c=&g2_ui.desired;int y=20+(int)source*25;char from[8]={'G',(char)('1'+source),' ','>',' ','G',(char)('1'+c->target[source]),0},interval[12];
  uint16_t color=source==g2_ui.relation_source?T_THEME:T_DIM;
  cv_frame(4,y,232,23,color);cv_text(10,y+4,&AF_S,from,T_TEXT);
  cv_text(82,y+4,&AF_S,g2_relation_name(c->relation[source]),color);
  if(c->relation[source]==GCP_ANSWER){fmt_int(interval,c->interval[source]);cv_text_r(229,y+4,&AF_S,interval,T_TEXT,T_BG);}
 }
}
#endif
#if FELUCCA_GRAINSTORM_CONDUCTOR
static void gf_draw(unsigned state)
{
 cv_text(8,0,&AF_S,"FOCUS",T_TEXT);cv_text_r(232,0,&AF_S,g2_status_name(state),T_THEME,T_BG);
 for(unsigned k=0;k<4;k++){
  int x=8+(int)k*59;unsigned value=g2_ui.desired.focus[k];char label[3]={'G',(char)('1'+k),0},number[12];g2_number(number,value);
  cv_text_in(x,20,47,&AF_S,label,T_TEXT,T_BG);cv_frame(x+6,38,35,60,T_DIM);
  int height=(int)(value*56u/127u);cv_rect(x+8,96-height,31,height,GRAIN_ACCENT[k]);cv_text_in(x,103,47,&AF_S,number,T_TEXT,T_BG);
 }
}
#endif
#if FELUCCA_GRAINSTORM_MOTION
static void gm_draw(unsigned state)
{
#if FELUCCA_GRAINSTORM_CONDUCTING
 char title[24];str_cpy(title,"BASE / ",sizeof title);str_cpy(title+7,state<6?ge_name(g2_ui.view.conduct&7u):"UNKNOWN",sizeof title-7);
 cv_text(8,0,&AF_S,title,T_TEXT);cv_text_r(232,0,&AF_S,g2_status_name(state),T_THEME,T_BG);
#else
 cv_text(8,0,&AF_S,"CONDUCTOR",T_TEXT);cv_text_r(232,0,&AF_S,g2_status_name(state),T_THEME,T_BG);
#endif
#if FELUCCA_GRAINSTORM_CHAOS
#if FELUCCA_GRAINSTORM_SPACE
 for(unsigned row=0;row<4;row++){
  static const char*const labels[]={"ENERGY","MOTION","CHAOS","SPACE"};
  unsigned value=row==0?g2_ui.desired.energy:row==1?g2_ui.desired.motion:row==2?g2_ui.desired.chaos:g2_ui.desired.space;
  char number[12];int y=17+(int)row*23;g2_number(number,value);
#else
 for(unsigned row=0;row<3;row++){
  static const char*const labels[]={"ENERGY","MOTION","CHAOS"};
  unsigned value=row==0?g2_ui.desired.energy:row==1?g2_ui.desired.motion:g2_ui.desired.chaos;
  char number[12];int y=20+(int)row*28;g2_number(number,value);
#endif
  cv_text(8,y,&AF_S,labels[row],T_TEXT);cv_text_r(232,y,&AF_S,number,T_THEME,T_BG);
  cv_frame(8,y+17,224,8,T_DIM);cv_rect(10,y+19,(int)(value*220u/127u),4,T_THEME);
 }
#if !FELUCCA_GRAINSTORM_SPACE
 cv_text_in(0,110,240,&AF_S,"BOUNDED PITCH VARIATION",T_DIM,T_BG);
#endif
#else
 for(unsigned row=0;row<2;row++){
  unsigned value=row?g2_ui.desired.motion:g2_ui.desired.energy;char number[12];int y=24+(int)row*43;g2_number(number,value);
  cv_text(8,y,&AF_S,row?"MOTION":"ENERGY",T_TEXT);cv_text_r(232,y,&AF_S,number,T_THEME,T_BG);
  cv_frame(8,y+18,224,14,T_DIM);cv_rect(10,y+20,(int)(value*220u/127u),10,T_THEME);
 }
 cv_text_in(0,110,240,&AF_S,g2_ui.desired.motion?"8s LINK EVOLUTION":"MOTION NEUTRAL",T_DIM,T_BG);
#endif
}
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
static void ge_draw(unsigned state)
{
 cv_text(8,0,&AF_S,"GESTURES",T_TEXT);cv_text_r(232,0,&AF_S,g2_status_name(state),T_THEME,T_BG);
 cv_text(8,22,&AF_S,"SELECT",T_DIM);cv_text_r(232,22,&AF_S,ge_name(g2_ui.gesture_selection+1u),T_TEXT,T_BG);
 cv_text(8,45,&AF_S,"CONFIRMED",T_DIM);cv_text_r(232,45,&AF_S,state<6?ge_name(g2_ui.view.conduct&7u):"UNAVAILABLE",T_THEME,T_BG);
 cv_text(8,68,&AF_S,"PHASE",T_DIM);cv_text_r(232,68,&AF_S,state<6?ge_phase_name(g2_ui.view.conduct>>4):"UNAVAILABLE",T_TEXT,T_BG);
 cv_text_in(0,93,240,&AF_S,ge_command_name(state),T_DIM,T_BG);
 cv_text_in(0,109,240,&AF_S,"K2: LEFT CANCEL / RIGHT TRIG",T_DIM,T_BG);
}
#endif
#if FELUCCA_GRAINSTORM_MEMORY
static void gb_draw(unsigned state)
{
 cv_text(8,0,&AF_S,"MEMORY",T_TEXT);cv_text_r(232,0,&AF_S,g2_status_name(state),T_THEME,T_BG);
 for(unsigned k=0;k<4;k++){
  char slot[2]={(char)('A'+k),0};int x=8+(int)k*58;
  cv_frame(x,25,52,48,g2_ui.memory_selection==k?T_THEME:T_DIM);
  cv_text(x+20,29,&AF_S,slot,T_TEXT);
  cv_text_in(x,50,52,&AF_S,state>=6?"?":g2_ui.view.memory>>k&1u?"STORED":"EMPTY",T_TEXT,T_BG);
 }
 cv_text_in(0,86,240,&AF_S,gb_result_name(state),T_DIM,T_BG);
 cv_text_in(0,107,240,&AF_S,g2_ui.memory_clear?"K4 LEFT: CONFIRM CLEAR":"K4 RIGHT: ARM CLEAR",T_DIM,T_BG);
}
#endif
#if FELUCCA_GRAINSTORM_MORPH
static const uint8_t GX_SECONDS[6]={1,2,4,8,16,32};
static void gx_draw(unsigned state)
{
 cv_text(8,0,&AF_S,"MORPH",T_TEXT);cv_text_r(232,0,&AF_S,g2_status_name(state),T_THEME,T_BG);
 char line[24]="NEXT A > B";line[5]=(char)('A'+g2_ui.morph_from);line[9]=(char)('A'+g2_ui.morph_to);
 cv_text_in(0,23,240,&AF_S,line,T_TEXT,T_BG);
 uint32_t m=g2_ui.view.morph;line[0]=0;
 if(state>=6)str_cpy(line,"STATUS UNAVAILABLE",sizeof line);
 else if(m&1u){str_cpy(line,"ACTIVE A > B",sizeof line);line[7]=(char)('A'+(m>>1&3u));line[11]=(char)('A'+(m>>3&3u));}
 else str_cpy(line,"IDLE",sizeof line);
 cv_text_in(0,47,240,&AF_S,line,T_THEME,T_BG);
 unsigned a=g2_ui.view.memory>>g2_ui.morph_from&1u,b=g2_ui.view.memory>>g2_ui.morph_to&1u;
 cv_text_in(0,69,240,&AF_S,state>=6?"ENDPOINTS UNKNOWN":a&&b?"BOTH STORED":"EMPTY ENDPOINT",T_DIM,T_BG);
 cv_text_in(0,94,240,&AF_S,gb_result_name(state),T_DIM,T_BG);
 cv_text_in(0,109,240,&AF_S,"K4 LEFT CANCEL / RIGHT START",T_DIM,T_BG);
}
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
static void gy_draw(const page_t*p,unsigned state)
{
 char text[40];unsigned selected=g2_ui.sequence_selection;uint32_t seq=g2_ui.view.sequence;
 cv_text(8,0,&AF_S,p->title,T_TEXT);cv_text_r(232,0,&AF_S,g2_status_name(state),T_THEME,T_BG);
 if(p->graph==GR_STORM_SEQUENCE){
  for(unsigned i=0;i<8;i++){
   int x=8+(int)i*28;char n[2]={(char)('1'+i),0},a[2]={state>=6?'?':"-WRMG"[g2_ui.view.score[i].action<=4?g2_ui.view.score[i].action:0],0};
   cv_frame(x,22,25,42,i==selected?T_THEME:T_DIM);cv_text_in(x,24,25,&AF_S,n,T_TEXT,T_BG);cv_text_in(x,45,25,&AF_S,a,T_DIM,T_BG);
   if(state<6&&(seq&1u)&&(seq>>1&7u)==i)cv_rect(x,66,25,2,T_THEME);
  }
  if(state>=6)str_cpy(text,"RUN UNAVAILABLE",sizeof text);
  else if(seq&64u)str_cpy(text,"SCORE FAULT",sizeof text);
  else if(seq&1u){str_cpy(text,"RUN 1 LOOP ",sizeof text);text[4]=(char)('1'+(seq>>1&7u));if(!(seq&32u))str_cpy(text+6,"ONCE ",sizeof text-6);str_cpy(text+str_len(text),gy_name(gy_unpack(g2_ui.view.sequence_step).action),sizeof text-str_len(text));}
  else str_cpy(text,"RUN IDLE",sizeof text);
  cv_text_in(0,76,240,&AF_S,text,T_TEXT,T_BG);
 }else{
  str_cpy(text,"EDIT STEP 1",sizeof text);text[10]=(char)('1'+selected);cv_text_in(0,26,240,&AF_S,text,T_THEME,T_BG);
  cv_text_in(0,50,240,&AF_S,state>=6?"UNKNOWN":gy_name(g2_ui.view.score[selected].action),T_TEXT,T_BG);
  cv_text_in(0,73,240,&AF_S,"EDIT APPLIES TO NEXT START",T_DIM,T_BG);
 }
 cv_text_in(0,94,240,&AF_S,gb_result_name(state),T_DIM,T_BG);
 cv_text_in(0,109,240,&AF_S,p->graph==GR_STORM_SEQUENCE?"K2 LEFT STOP / RIGHT START":"ARP: NAVIGATE BACK TO SCORE",T_DIM,T_BG);
}
#endif
static void g2_controls(const page_t*p)
{
 const ga_config_t*c=&g2_ui.desired;
#if FELUCCA_GRAINSTORM_MOTION
#if !FELUCCA_GRAINSTORM_CHAOS
 if(p->graph==GR_STORM_CONDUCTOR){cv_text_in(122,28,115,&AF_S,"DEPTH ONLY",T_DIM,T_BG);cv_text_in(122,49,115,&AF_S,"8s CYCLE",T_DIM,T_BG);}
#endif
#endif
 for(unsigned k=0;k<4;k++){
#if FELUCCA_GRAINSTORM_CONDUCTING
  if(p->graph==GR_STORM_GESTURES&&k>=2)continue;
#endif
#if FELUCCA_GRAINSTORM_MOTION
#if FELUCCA_GRAINSTORM_CHAOS
#if !FELUCCA_GRAINSTORM_SPACE
  if(p->graph==GR_STORM_CONDUCTOR&&k>=3)continue;
#endif
#else
  if(p->graph==GR_STORM_CONDUCTOR&&k>=2)continue;
#endif
#endif
  char value[16],label[16],key[3]={'K',(char)('1'+k),0};int v=0,hi=127;
#if FELUCCA_GRAINSTORM_SEQUENCE
  if(p->graph==GR_STORM_SEQUENCE){static const char*const labels[]={"STEP","ACTION","MODE","PAGE"};str_cpy(label,labels[k],sizeof label);if(k==0){g2_number(value,g2_ui.sequence_selection+1u);v=g2_ui.sequence_selection;hi=7;}else str_cpy(value,k==1?"R / L":k==2?(g2_ui.view.sequence&16u?"LOOP":"ONCE"):"EDIT",sizeof value);}else
  if(p->graph==GR_STORM_STEP_EDIT){
   gy_step_t s=g2_ui.view.score[g2_ui.sequence_selection];
   if(k==0){str_cpy(label,"TYPE",sizeof label);str_cpy(value,gy_name(s.action),sizeof value);v=s.action;hi=4;}
   else if(k==1){str_cpy(label,s.action==GY_MORPH?"FROM":s.action==GY_GESTURE?"GESTURE":"MEMORY",sizeof label);if(s.action==GY_GESTURE){str_cpy(value,ge_name(s.a),sizeof value);v=s.a;hi=6;}else if(s.action==GY_RECALL||s.action==GY_MORPH){value[0]=(char)('A'+s.a);value[1]=0;v=s.a;hi=3;}else str_cpy(value,"--",sizeof value);}
   else if(k==2){str_cpy(label,"TO",sizeof label);if(s.action==GY_MORPH){value[0]=(char)('A'+s.b);value[1]=0;v=s.b;hi=3;}else str_cpy(value,"--",sizeof value);}
   else {str_cpy(label,"SECONDS",sizeof label);g2_number(value,GX_SECONDS[s.duration<6?s.duration:0]);v=s.duration;hi=5;}
  }else
#endif
#if FELUCCA_GRAINSTORM_MORPH
  if(p->graph==GR_STORM_MORPH){static const char*const labels[]={"FROM","TO","SECONDS","ACTION"};str_cpy(label,labels[k],sizeof label);if(k<2){value[0]=(char)('A'+(k?g2_ui.morph_to:g2_ui.morph_from));value[1]=0;v=k?g2_ui.morph_to:g2_ui.morph_from;hi=3;}else if(k==2){g2_number(value,GX_SECONDS[g2_ui.morph_duration]);v=g2_ui.morph_duration;hi=5;}else str_cpy(value,"R / L",sizeof value);}else
#endif
#if FELUCCA_GRAINSTORM_MEMORY
  if(p->graph==GR_STORM_MEMORY){static const char*const labels[]={"SLOT","CAPTURE","RECALL","CLEAR"};str_cpy(label,labels[k],sizeof label);value[0]=(char)('A'+g2_ui.memory_selection);value[1]=0;if(k)str_cpy(value,k==3?"R / L":"RIGHT",sizeof value);v=k?0:g2_ui.memory_selection;hi=k?127:3;}else
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
  if(p->graph==GR_STORM_GESTURES){str_cpy(label,k?"COMMAND":"SELECT",sizeof label);str_cpy(value,k?"R / L":ge_name(g2_ui.gesture_selection+1u),sizeof value);v=k?0:g2_ui.gesture_selection;hi=k?127:5;}else
#endif
#if FELUCCA_GRAINSTORM_COUNTERPOINT
#if FELUCCA_GRAINSTORM_CONDUCTOR
#if FELUCCA_GRAINSTORM_MOTION
#if FELUCCA_GRAINSTORM_CHAOS
#if FELUCCA_GRAINSTORM_SPACE
  if(p->graph==GR_STORM_CONDUCTOR){str_cpy(label,k==0?"ENERGY":k==1?"MOTION":k==2?"CHAOS":"SPACE",sizeof label);v=k==0?c->energy:k==1?c->motion:k==2?c->chaos:c->space;g2_number(value,(uint32_t)v);}else
#else
  if(p->graph==GR_STORM_CONDUCTOR){str_cpy(label,k==0?"ENERGY":k==1?"MOTION":"CHAOS",sizeof label);v=k==0?c->energy:k==1?c->motion:c->chaos;g2_number(value,(uint32_t)v);}else
#endif
#else
  if(p->graph==GR_STORM_CONDUCTOR){str_cpy(label,k?"MOTION":"ENERGY",sizeof label);v=k?c->motion:c->energy;g2_number(value,(uint32_t)v);}else
#endif
#endif
  if(p->graph==GR_STORM_FOCUS){
   str_cpy(label,"G1 FOCUS",sizeof label);label[1]=(char)('1'+k);v=c->focus[k];g2_number(value,(uint32_t)v);
  }else
#endif
  if(p->graph==GR_STORM_REL){
   unsigned source=g2_ui.relation_source;
   static const char*const labels[]={"SOURCE","RELATION","INTERVAL","LINK TO"};str_cpy(label,labels[k],sizeof label);
   if(k==0){v=source;hi=3;value[0]='G';value[1]=(char)('1'+source);value[2]=0;}
   if(k==1){v=c->relation[source];hi=2;str_cpy(value,g2_relation_name(v),sizeof value);}
   if(k==2){v=c->interval[source];hi=24;fmt_int(value,v);}
   if(k==3){v=c->target[source];hi=3;value[0]='G';value[1]=(char)('1'+v);value[2]=0;}
  }else
#endif
  if(p->graph==GR_STORM){
   static const char*const labels[]={"PLAY/STOP","ENERGY","ENGINES","DURATION"};str_cpy(label,labels[k],sizeof label);
   if(k==0){str_cpy(value,"R / L",sizeof value);v=g2_ui.available&&g2_ui.view.state==GA_PLAYING?127:0;}
   if(k==1){g2_number(value,c->energy);v=c->energy;}
   if(k==2){for(unsigned t=0;t<4;t++)value[t]=(c->mask>>t&1)?(char)('1'+t):'-';value[4]=0;v=c->mask;hi=15;}
   if(k==3){v=(int)((c->duration*1000u+FS-1)/FS);g2_number(value,(uint32_t)v);str_cpy(value+str_len(value),"ms",sizeof value-str_len(value));hi=4000;}
  }else{
   unsigned source=(p->graph==GR_STORM_L1?0:2)+k/2;
   str_cpy(label,k&1?"G1 PROB":"G1 TO",sizeof label);label[1]=(char)('1'+source);
   v=k&1?c->link[source]:c->target[source];hi=k&1?127:3;
   g2_number(value,k&1?(uint32_t)(v*100+63)/127:(uint32_t)v+1);if(k&1)str_cpy(value+str_len(value),"%",2);
  }
  int x=3+(int)k*59;
  cv_rrect(x,19,57,71,-6,T_RAISE,T_BG);cv_rrect(x+1,20,55,69,-5,T_SURF,T_RAISE);
  cv_text_in(x,20,57,&AF_S,key,T_DIM,T_SURF);cv_text_in(x,34,57,&AF_S,label,T_TEXT,T_SURF);
  knob(x+28-KNOB_SMALL_R,51,KNOB_SMALL_R,KNOB_SMALL_COV,KNOB_SMALL_ANG,v,
#if FELUCCA_GRAINSTORM_COUNTERPOINT
       p->graph==GR_STORM_REL&&k==2?-24:0,
#else
       0,
#endif
       hi,T_THEME);
  cv_text_in(x,72,57,&AF_S,value,T_TEXT,T_SURF);
 }
}

#include "ui_storm_laboratory.h"
static void g2_draw(void)
{
 const page_t*p=cur_page();g2_init(&g2_ui);unsigned state=g2_status_code(fm1_ms);
#if FELUCCA_GRAINSTORM_MEMORY
 unsigned config_pending=gb_config_pending();
#else
#define config_pending g2_mailbox.ready
#endif
 char l[24],v[24];g2_line(p,2,fm1_ms,l,v);unsigned command=g2_mailbox.stop_req!=g2_mailbox.stop_ack?3:g2_ui.play?2:config_pending?1:0;
 unsigned applied=g2_ui.available&&!g2_ui.dirty&&!g2_ui.play&&!config_pending&&g2_config_equal(&g2_ui.desired,&g2_ui.view.config);
 if(g2_initial_ready())applied=2;
 unsigned legacy=g2_legacy_mask(),shown=applied|(legacy<<2);
#if FELUCCA_GRAINSTORM_MORPH
 unsigned edit_feedback=g2_ui.morph_context&&(g2_ui.memory_pending||g2_ui.memory_notice==GB_BUSY)&&(gx_ui_field(p,0)>=0||gx_ui_field(p,1)>=0);
 unsigned config_same=
#if FELUCCA_GRAINSTORM_SEQUENCE
 p->graph==GR_STORM_SEQUENCE||p->graph==GR_STORM_STEP_EDIT||
#endif
 p->graph==GR_STORM_MORPH||g2_config_equal(&g2_graph.config,&g2_ui.desired);
#else
#define config_same g2_config_equal(&g2_graph.config,&g2_ui.desired)
#endif
 int info=p->graph==GR_STORM_INFO;uint32_t age=g2_ui.available?(fm1_ms-g2_ui.view.ms)/100u:0;
 #if FELUCCA_GRAINSTORM_HOLD
 unsigned hold=g2_hold_code(),holding=g2_hold_value(g2_ui.view.hold);
 int extra=g2_graph.hold!=hold||g2_graph.holding!=holding||(info&&(g2_graph.attempts!=g2_ui.view.attempts||g2_graph.accepted!=g2_ui.view.accepted||g2_graph.failures!=g2_ui.view.failures||g2_graph.owner!=g2_ui.view.owner));
#if FELUCCA_GRAINSTORM_RELEASE
 unsigned release=g2_release_code();extra|=g2_graph.release!=release;
#if FELUCCA_GRAINSTORM_COUNTERPOINT
 extra|=p->graph==GR_STORM_REL&&g2_graph.source!=g2_ui.relation_source;
#endif
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
 if(p->graph==GR_STORM_GESTURES||p->graph==GR_STORM_CONDUCTOR)extra|=g2_graph.conduct!=g2_ui.view.conduct;
 if(p->graph==GR_STORM_GESTURES)extra|=g2_graph.selection!=g2_ui.gesture_selection||g2_graph.notice!=g2_ui.gesture_notice||g2_graph.wait!=g2_ui.gesture_wait;
#endif
#if FELUCCA_GRAINSTORM_MEMORY
 if(p->graph==GR_STORM_MEMORY)extra|=g2_graph.memory!=g2_ui.view.memory||g2_graph.memory_selection!=g2_ui.memory_selection||g2_graph.memory_notice!=g2_ui.memory_notice||g2_graph.memory_pending!=!!g2_ui.memory_pending||g2_graph.memory_clear!=g2_ui.memory_clear;
#endif
#if FELUCCA_GRAINSTORM_MORPH
 extra|=g2_graph.edit_feedback!=edit_feedback||(edit_feedback&&(g2_graph.memory_notice!=g2_ui.memory_notice||g2_graph.memory_pending!=!!g2_ui.memory_pending));
 if(p->graph==GR_STORM_MORPH)extra|=g2_graph.morph!=g2_ui.view.morph||g2_graph.morph_from!=g2_ui.morph_from||g2_graph.morph_to!=g2_ui.morph_to||g2_graph.morph_duration!=g2_ui.morph_duration||g2_graph.memory!=g2_ui.view.memory||g2_graph.memory_notice!=g2_ui.memory_notice||g2_graph.memory_pending!=!!g2_ui.memory_pending;
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
 if(p->graph==GR_STORM_SEQUENCE||p->graph==GR_STORM_STEP_EDIT)extra|=g2_graph.sequence!=g2_ui.view.sequence||g2_graph.sequence_step!=g2_ui.view.sequence_step||g2_graph.sequence_selection!=g2_ui.sequence_selection||memcmp(g2_graph.score,g2_ui.view.score,sizeof g2_graph.score)||g2_graph.memory_notice!=g2_ui.memory_notice||g2_graph.memory_pending!=!!g2_ui.memory_pending;
#endif
 if(!ui.force&&g2_graph.valid&&g2_graph.page==p->graph&&g2_graph.state==state&&g2_graph.command==command&&g2_graph.applied==shown&&config_same&&!extra)return;
#else
#if FELUCCA_GRAINSTORM_MEMORY
 if(p->graph==GR_STORM_MEMORY)extra|=g2_graph.memory!=g2_ui.view.memory||g2_graph.memory_selection!=g2_ui.memory_selection||g2_graph.memory_notice!=g2_ui.memory_notice||g2_graph.memory_pending!=!!g2_ui.memory_pending||g2_graph.memory_clear!=g2_ui.memory_clear;
#endif
#if FELUCCA_GRAINSTORM_MORPH
 extra|=g2_graph.edit_feedback!=edit_feedback||(edit_feedback&&(g2_graph.memory_notice!=g2_ui.memory_notice||g2_graph.memory_pending!=!!g2_ui.memory_pending));
 if(p->graph==GR_STORM_MORPH)extra|=g2_graph.morph!=g2_ui.view.morph||g2_graph.morph_from!=g2_ui.morph_from||g2_graph.morph_to!=g2_ui.morph_to||g2_graph.morph_duration!=g2_ui.morph_duration||g2_graph.memory!=g2_ui.view.memory||g2_graph.memory_notice!=g2_ui.memory_notice||g2_graph.memory_pending!=!!g2_ui.memory_pending;
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
 if(p->graph==GR_STORM_SEQUENCE||p->graph==GR_STORM_STEP_EDIT)extra|=g2_graph.sequence!=g2_ui.view.sequence||g2_graph.sequence_step!=g2_ui.view.sequence_step||g2_graph.sequence_selection!=g2_ui.sequence_selection||memcmp(g2_graph.score,g2_ui.view.score,sizeof g2_graph.score)||g2_graph.memory_notice!=g2_ui.memory_notice||g2_graph.memory_pending!=!!g2_ui.memory_pending;
#endif
 if(!ui.force&&g2_graph.valid&&g2_graph.page==p->graph&&g2_graph.state==state&&g2_graph.command==command&&g2_graph.applied==shown&&g2_config_equal(&g2_graph.config,&g2_ui.desired)&&(!info||(g2_graph.serial==g2_ui.view.serial&&g2_graph.age==age)))return;
#endif
#if FELUCCA_GRAINSTORM_MEMORY
 g2_graph.memory=g2_ui.view.memory;g2_graph.memory_selection=g2_ui.memory_selection;g2_graph.memory_notice=g2_ui.memory_notice;g2_graph.memory_pending=!!g2_ui.memory_pending;g2_graph.memory_clear=g2_ui.memory_clear;
#endif
#if FELUCCA_GRAINSTORM_MORPH
 g2_graph.edit_feedback=(uint8_t)edit_feedback;g2_graph.morph=g2_ui.view.morph;g2_graph.morph_from=g2_ui.morph_from;g2_graph.morph_to=g2_ui.morph_to;g2_graph.morph_duration=g2_ui.morph_duration;
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
 for(unsigned i=0;i<8;i++)g2_graph.score[i]=g2_ui.view.score[i];g2_graph.sequence=g2_ui.view.sequence;g2_graph.sequence_step=g2_ui.view.sequence_step;g2_graph.sequence_selection=g2_ui.sequence_selection;
#endif
 g2_graph.config=g2_ui.desired;g2_graph.page=p->graph;g2_graph.state=state;g2_graph.command=command;g2_graph.applied=shown;g2_graph.serial=g2_ui.view.serial;g2_graph.age=age;g2_graph.valid=1;
#if FELUCCA_GRAINSTORM_CONDUCTING
 g2_graph.conduct=g2_ui.view.conduct;g2_graph.selection=g2_ui.gesture_selection;g2_graph.notice=g2_ui.gesture_notice;g2_graph.wait=g2_ui.gesture_wait;
#endif
 #if FELUCCA_GRAINSTORM_HOLD
 g2_graph.hold=(uint8_t)hold;g2_graph.holding=(uint8_t)holding;g2_graph.attempts=g2_ui.view.attempts;g2_graph.accepted=g2_ui.view.accepted;g2_graph.failures=g2_ui.view.failures;g2_graph.owner=g2_ui.view.owner;
#endif
#if FELUCCA_GRAINSTORM_RELEASE
 g2_graph.release=(uint8_t)release;
#endif
#if FELUCCA_GRAINSTORM_COUNTERPOINT
 g2_graph.source=g2_ui.relation_source;
#endif
 cv_oy=cv_scroll=cv_flip=0;
 /* Every region is fully composed before one blit, including gaps and corners. */
 for(unsigned pass=0;pass<2;pass++){
  cv_begin(240,pass?92:124,T_BG);
  if(info){
   for(unsigned row=pass?8:0;row<(pass?14:8);row++){
    if(row==13){
#if FELUCCA_GRAINSTORM_HOLD
     str_cpy(l,"K3 COMMAND",24);g2_hold_text(hold,v);
#else
     str_cpy(l,"OFF ONLY",24);str_cpy(v,"TURN K1/K2 LEFT",24);
#endif
#if FELUCCA_GRAINSTORM_RELEASE
    }else if(row==4){str_cpy(l,"K4 RELEASE L/R",24);g2_release_text(release,v);
#endif
    }else g2_line(p,row,fm1_ms,l,v);
    int y=pass?(int)(row-8)*15:(int)row*15;
#if FELUCCA_NATIVE_LAB
    if(storm_lab_active())cv_rect(4,y,232,15,row&1u?T_SURF:T_BG);
#endif
    cv_text(8,y,&AF_S,l,T_TEXT);cv_text_r(232,y,&AF_S,v,T_THEME,T_BG);
   }
#if FELUCCA_NATIVE_LAB
  }else if(!pass&&storm_lab_active()){storm_lab_draw(p,state);
#endif
#if FELUCCA_GRAINSTORM_COUNTERPOINT
  }else if(!pass&&p->graph==GR_STORM_REL){g2_relation_draw(state);
#if FELUCCA_GRAINSTORM_CONDUCTOR
  }else if(!pass&&p->graph==GR_STORM_FOCUS){gf_draw(state);
#if FELUCCA_GRAINSTORM_MOTION
  }else if(!pass&&p->graph==GR_STORM_CONDUCTOR){gm_draw(state);
#if FELUCCA_GRAINSTORM_CONDUCTING
  }else if(!pass&&p->graph==GR_STORM_GESTURES){ge_draw(state);
#if FELUCCA_GRAINSTORM_MEMORY
  }else if(!pass&&p->graph==GR_STORM_MEMORY){gb_draw(state);
#if FELUCCA_GRAINSTORM_MORPH
  }else if(!pass&&p->graph==GR_STORM_MORPH){gx_draw(state);
#if FELUCCA_GRAINSTORM_SEQUENCE
  }else if(!pass&&(p->graph==GR_STORM_SEQUENCE||p->graph==GR_STORM_STEP_EDIT)){gy_draw(p,state);
#endif
#endif
#endif
#endif
#endif
#endif
#endif
  }else if(!pass){
   cv_text(8,0,&AF_S,p->title,T_TEXT);cv_text_r(232,0,&AF_S,g2_status_name(state),state==GA_FAULT||state==GA_BLOCKED?T_ACCENT:T_THEME,T_BG);
   for(unsigned t=0;t<4;t++)g2_arrow(t,&g2_ui.desired);
   for(unsigned t=0;t<4;t++){
    int x=t&1?200:40,y=t<2?42:99;char name[3]={'G',(char)('1'+t),0};int on=g2_ui.desired.mask>>t&1;
    uint16_t fill=on?GRAIN_ACCENT[t]:T_RAISE;
    cv_rrect(x-18,y-18,36,36,-18,fill,T_BG);
    cv_text_in(x-16,y-AF_M.h/2,32,&AF_M,name,on?T_INK:T_DIM,fill);
   }
   cv_rrect(88,44,64,33,-7,T_SURF,T_BG);
   for(unsigned t=0;t<7;t++)cv_rrect(96+(t*11%44),49+(t*7%17),5,3,-1,T_THEME,T_SURF);
#if FELUCCA_GRAINSTORM_HOLD
   g2_hold_text(hold,l);cv_rect(62,81,116,AF_S.h,T_BG);cv_text_in(62,81,116,&AF_S,l,T_THEME,T_BG);
#endif
  }else{
#if FELUCCA_GRAINSTORM_MORPH
   cv_text_in(0,0,240,&AF_S,command?v:legacy?"ARP ON: INFO TO CLEAR":edit_feedback?gb_result_name(state):applied==2?"CONFIG ON PLAY":applied?"CONFIG APPLIED":"EDIT PENDING",T_MID,T_BG);g2_controls(p);
#else
   cv_text_in(0,0,240,&AF_S,command?v:legacy?"ARP ON: INFO TO CLEAR":applied==2?"CONFIG ON PLAY":applied?"CONFIG APPLIED":"EDIT PENDING",T_MID,T_BG);g2_controls(p);
#endif
  }
  cv_blit(0,pass?148:24);
 }
}
#endif
#if !FELUCCA_GRAINSTORM_MEMORY
#undef config_pending
#endif

#if !FELUCCA_GRAINSTORM_MORPH
#undef config_same
#endif
