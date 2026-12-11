/* SPDX-License-Identifier: GPL-3.0-only */
/* Foreground-only settings/snapshot diagrams. No clocks, publishers or audio reads. */
#if FELUCCA_NATIVE_LAB
static int storm_lab_active(void){return palette_cur()==10u;}
static void storm_lab_head(const char *title,unsigned state)
{
 cv_rect(4,0,232,18,T_SURF);
 cv_text(9,1,&AF_S,title,T_TEXT);
 cv_text_r(230,1,&AF_S,g2_status_name(state),state>=GA_BLOCKED?T_ACCENT:T_THEME,T_SURF);
}
static void storm_lab_card(int x,int y,int w,int h,int selected)
{cv_rrect(x,y,w,h,-4,T_SURF,T_BG);cv_frame(x,y,w,h,selected?T_THEME:T_RAISE);}
static void storm_lab_note(const char *text)
{cv_text_in(4,109,232,&AF_S,text,T_MID,T_BG);}
static void storm_lab_links(const page_t *p)
{
 const ga_config_t*c=&g2_ui.desired;
 for(unsigned row=0;row<2;row++){
  unsigned source=(p->graph==GR_STORM_L1?0u:2u)+row,target=c->target[source];
  int y=24+(int)row*39;char label[12]={'G',(char)('1'+source),' ','>',' ','G',(char)('1'+target),0},value[16];
  storm_lab_card(8,y,224,35,0);cv_text(14,y+2,&AF_S,label,GRAIN_ACCENT[source]);
  g2_number(value,(c->link[source]*100u+63u)/127u);str_cpy(value+str_len(value),"%",2);
  cv_text_r(226,y+2,&AF_S,value,T_TEXT,T_SURF);
  cv_rect(16,y+24,208,3,T_RAISE);cv_rect(16,y+24,(int)c->link[source]*208/127,3,GRAIN_ACCENT[source]);
 }
 storm_lab_note("EDIT LINKS / PARTICIPATION APPLIES");
}
#if FELUCCA_GRAINSTORM_COUNTERPOINT
static void storm_lab_rel(void)
{
 const ga_config_t*c=&g2_ui.desired;
 for(unsigned k=0;k<4;k++){
  int y=21+(int)k*21;char label[10]={'G',(char)('1'+k),' ','>',' ','G',(char)('1'+c->target[k]),0},n[12];
  storm_lab_card(8,y,224,19,k==g2_ui.relation_source);cv_text(14,y+2,&AF_S,label,GRAIN_ACCENT[k]);
  cv_text(80,y+2,&AF_S,g2_relation_name(c->relation[k]),T_TEXT);
  if(c->relation[k]==GCP_ANSWER){fmt_int(n,c->interval[k]);cv_text_r(226,y+2,&AF_S,n,T_THEME,T_SURF);}
 }
 storm_lab_note("EDIT / SELECTED SOURCE OUTLINED");
}
#endif
#if FELUCCA_GRAINSTORM_CONDUCTOR
static void storm_lab_focus(void)
{
 for(unsigned k=0;k<4;k++){
  int x=8+(int)k*58;unsigned v=g2_ui.desired.focus[k];char s[12],name[3]={'G',(char)('1'+k),0};
  storm_lab_card(x,24,51,78,0);cv_text_in(x,26,51,&AF_S,name,GRAIN_ACCENT[k],T_SURF);
  cv_frame(x+15,45,21,36,T_DIM);cv_rect(x+17,79-(int)v*32/127,17,(int)v*32/127,GRAIN_ACCENT[k]);
  g2_number(s,v);cv_text_in(x,84,51,&AF_S,s,T_TEXT,T_SURF);
 }
 storm_lab_note("EDIT / FOUR SOURCE INFLUENCES");
}
#endif
#if FELUCCA_GRAINSTORM_MOTION
static void storm_lab_conductor(void)
{
 const ga_config_t*c=&g2_ui.desired;
 for(unsigned k=0;k<2u+FELUCCA_GRAINSTORM_CHAOS+FELUCCA_GRAINSTORM_SPACE;k++){
  unsigned v=k?c->motion:c->energy;const char*label=k?"MOTION":"ENERGY";
#if FELUCCA_GRAINSTORM_CHAOS
  if(k==2){v=c->chaos;label="CHAOS";}
#endif
#if FELUCCA_GRAINSTORM_SPACE
  if(k==3){v=c->space;label="SPACE";}
#endif
  int y=23+(int)k*21;char n[12];g2_number(n,v);cv_text(10,y,&AF_S,label,T_TEXT);cv_text_r(230,y,&AF_S,n,T_THEME,T_BG);
  cv_rect(92,y+5,95,5,T_RAISE);cv_rect(92,y+5,(int)v*95/127,5,T_THEME);
 }
 storm_lab_note("EDIT BASE / OVERLAYS REMAIN LIVE");
}
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
static void storm_lab_gesture(unsigned state)
{
 storm_lab_card(8,24,224,32,0);cv_text(14,26,&AF_S,"SELECT",T_MID);cv_text_r(226,26,&AF_S,ge_name(g2_ui.gesture_selection+1u),T_TEXT,T_SURF);
 storm_lab_card(8,60,224,42,1);cv_text(14,62,&AF_S,"RUN",T_MID);cv_text_r(226,62,&AF_S,state<6?ge_name(g2_ui.view.conduct&7u):"UNKNOWN",T_THEME,T_SURF);
 cv_text_in(8,82,224,&AF_S,state<6?ge_phase_name(g2_ui.view.conduct>>4):"UNAVAILABLE",T_TEXT,T_SURF);
 storm_lab_note(ge_command_name(state));
}
#endif
#if FELUCCA_GRAINSTORM_MEMORY
static void storm_lab_memory(unsigned state)
{
 for(unsigned k=0;k<4;k++){
  int x=8+(int)k*58;char s[2]={(char)('A'+k),0};int stored=state<6&&(g2_ui.view.memory>>k&1u);
  storm_lab_card(x,26,51,50,k==g2_ui.memory_selection);cv_text_in(x,28,51,&AF_M,s,stored?T_THEME:T_TEXT,T_SURF);
  cv_text_in(x,56,51,&AF_S,state>=6?"?":stored?"STORED":"EMPTY",T_TEXT,T_SURF);
 }
 cv_text_in(4,85,232,&AF_S,gb_result_name(state),T_MID,T_BG);
 storm_lab_note(g2_ui.memory_clear?"ARMED / LEFT CONFIRMS CLEAR":"SELECT / CAPTURE / RECALL / CLEAR");
}
#endif
#if FELUCCA_GRAINSTORM_MORPH
static void storm_lab_pair(int y,const char*label,unsigned from,unsigned to,int active)
{
 char a[2]={(char)('A'+from),0},b[2]={(char)('A'+to),0};
 cv_text(10,y+6,&AF_S,label,T_MID);storm_lab_card(82,y,42,27,active);storm_lab_card(184,y,42,27,active);
 cv_text_in(82,y+4,42,&AF_S,a,T_TEXT,T_SURF);cv_text_in(184,y+4,42,&AF_S,b,T_TEXT,T_SURF);
 cv_line(132,y+13,175,y+13,T_THEME);cv_line(170,y+9,175,y+13,T_THEME);cv_line(170,y+17,175,y+13,T_THEME);
}
static void storm_lab_morph(unsigned state)
{
 storm_lab_pair(25,"NEXT",g2_ui.morph_from,g2_ui.morph_to,0);
 uint32_t m=g2_ui.view.morph;
 if(state<6&&(m&1u))storm_lab_pair(62,"RUN",m>>1&3u,m>>3&3u,1);
 else cv_text_in(8,68,224,&AF_S,state>=6?"RUN UNAVAILABLE":"RUN IDLE",T_TEXT,T_BG);
 cv_text_in(4,91,232,&AF_S,gb_result_name(state),T_MID,T_BG);
 storm_lab_note(state>=6?"NEXT ENDPOINTS UNKNOWN":(g2_ui.view.memory>>g2_ui.morph_from&1u)&&(g2_ui.view.memory>>g2_ui.morph_to&1u)?"NEXT / BOTH STORED":"NEXT / EMPTY ENDPOINT");
}
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
static void storm_lab_score(const page_t*p,unsigned state)
{
 uint32_t seq=g2_ui.view.sequence;unsigned selected=g2_ui.sequence_selection;char text[40];
 if(p->graph==GR_STORM_SEQUENCE){
  for(unsigned i=0;i<8;i++){
   int x=8+(int)(i%4)*58,y=24+(int)(i/4)*30;gy_step_t s=g2_ui.view.score[i];
   char n[4]={(char)('1'+i),' ',state>=6?'?':"-WRMG"[s.action<=4?s.action:0],0};
   storm_lab_card(x,y,51,25,i==selected);cv_text_in(x,y+5,51,&AF_S,n,T_TEXT,T_SURF);
  }
 }else{
  str_cpy(text,"EDIT STEP 1",sizeof text);text[10]=(char)('1'+selected);cv_text_in(8,25,224,&AF_S,text,T_THEME,T_BG);
  storm_lab_card(8,48,224,32,1);cv_text_in(8,56,224,&AF_S,state>=6?"UNKNOWN":gy_name(g2_ui.view.score[selected].action),T_TEXT,T_SURF);
 }
 if(state>=6)str_cpy(text,"RUN UNAVAILABLE",sizeof text);
 else if(seq&64u)str_cpy(text,"RUN SCORE FAULT",sizeof text);
 else if(seq&1u){str_cpy(text,"RUN 1 / ",sizeof text);text[4]=(char)('1'+(seq>>1&7u));str_cpy(text+8,gy_name(gy_unpack(g2_ui.view.sequence_step).action),sizeof text-8);}
 else str_cpy(text,"RUN IDLE / EDIT NEXT START",sizeof text);
 cv_text_in(4,87,232,&AF_S,text,T_TEXT,T_BG);storm_lab_note(gb_result_name(state));
}
#endif
static void storm_lab_draw(const page_t*p,unsigned state)
{
 const char*title=p->graph==GR_STORM?"STORM / CONFIG":p->graph==GR_STORM_L1||p->graph==GR_STORM_L2?"LINK / EDIT":p->title;
 storm_lab_head(title,state);
 if(p->graph==GR_STORM_L1||p->graph==GR_STORM_L2)storm_lab_links(p);
#if FELUCCA_GRAINSTORM_COUNTERPOINT
 else if(p->graph==GR_STORM_REL)storm_lab_rel();
#endif
#if FELUCCA_GRAINSTORM_CONDUCTOR
 else if(p->graph==GR_STORM_FOCUS)storm_lab_focus();
#endif
#if FELUCCA_GRAINSTORM_MOTION
 else if(p->graph==GR_STORM_CONDUCTOR)storm_lab_conductor();
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
 else if(p->graph==GR_STORM_GESTURES)storm_lab_gesture(state);
#endif
#if FELUCCA_GRAINSTORM_MEMORY
 else if(p->graph==GR_STORM_MEMORY)storm_lab_memory(state);
#endif
#if FELUCCA_GRAINSTORM_MORPH
 else if(p->graph==GR_STORM_MORPH)storm_lab_morph(state);
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
 else if(p->graph==GR_STORM_SEQUENCE||p->graph==GR_STORM_STEP_EDIT)storm_lab_score(p,state);
#endif
 else {
  for(unsigned t=0;t<4;t++)g2_arrow(t,&g2_ui.desired);
  for(unsigned t=0;t<4;t++){
   int x=t&1?200:40,y=t<2?42:99;char label[3]={'G',(char)('1'+t),0};int on=g2_ui.desired.mask>>t&1;
   cv_rrect(x-18,y-18,36,36,-18,on?GRAIN_ACCENT[t]:T_RAISE,T_BG);
   cv_text_in(x-16,y-AF_M.h/2,32,&AF_M,label,on?T_INK:T_DIM,on?GRAIN_ACCENT[t]:T_RAISE);
  }
  cv_rrect(85,44,70,30,-5,T_SURF,T_BG);cv_text_in(85,51,70,&AF_S,"CONFIG",T_MID,T_SURF);
#if FELUCCA_GRAINSTORM_HOLD
  char text[24];g2_hold_text(g2_hold_code(),text);cv_rect(63,82,114,AF_S.h,T_BG);cv_text_in(63,82,114,&AF_S,text,T_THEME,T_BG);
#endif
 }
}
#endif
