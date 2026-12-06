/* SPDX-License-Identifier: GPL-3.0-only */
#include "grainstorm_alpha_test_no_main.h"
static unsigned storm_page(unsigned graph)
{for(unsigned i=0;i<NPAGES;i++)if(PAGES[i].graph==graph)return i;Q(0);return 0;}
static void ui_setup(void)
{
 /* Tests alone reset the bridge at simulated boot; page navigation never does. */
 memset(&g2_mailbox,0,sizeof g2_mailbox);memset(&g2_ui,0,sizeof g2_ui);g2_serial=0;
 start(V_POLY);close_all();memset(&ga,0,sizeof ga);g2_init(&g2_ui);ui.home=0;ui.page=storm_page(GR_STORM);ui.force=1;
}
static void flush_controls(void){for(unsigned k=0;k<3;k++){frame();render(1);}}
static void poll_status(void)
{g2_ui.poll_ms-=100;g2_poll(&g2_mailbox,&g2_ui,fm1_ms);render(1);g2_ui.poll_ms-=100;g2_poll(&g2_mailbox,&g2_ui,fm1_ms);}
int main(int argc,char**argv)
{
 (void)argc;(void)argv;ui_setup();Q(ga.state==GA_IDLE&&!g2_mailbox.ready);
 /* Actual encoder dispatcher, then only audio consumes the command. */
 turn(EN_K2,63);turn(EN_K3,1); /* default mask15 stays saturated */
 turn(EN_K1,1);Q(ga.state==GA_IDLE&&!ga.command);frame();render(1);poll_status();Q(ga.state==GA_PLAYING&&g2_ui.view.state==GA_PLAYING);
 unsigned accept=ga.accepted;
 midi_in_q[mi_w++%MQ]=9u|0x94u<<8|60u<<16|100u<<24;render(1);Q(ga.accepted==accept+1);
 uint64_t ticket=ga.note[0].ticket;uint32_t rng=ga.rng,now=ga.now;
 press(B_EDIT);Q(!g2_page(cur_page()));turn(EN_K2,1);press(B_HOME);render(8);Q(ga.state==GA_PLAYING&&ga.now>now&&ga.rng==rng&&ga_request(ticket));
 open_family(FAM_ARP);for(unsigned i=0;i<NPAGES&&!g2_page(cur_page());i++)open_family(FAM_ARP);Q(g2_page(cur_page()));Q(ga_request(ticket));
 /* Complete link edits across all4 sources and extremes use the real knobs. */
 for(unsigned pg=0;pg<2;pg++){
  ui.page=storm_page(pg?GR_STORM_L2:GR_STORM_L1);
  for(unsigned k=0;k<4;k++)turn(EN_K1+k,k&1?-400:4);
 }
 flush_controls();Q(ga.config.link[0]==0&&ga.config.link[1]==0&&ga.config.link[2]==0&&ga.config.link[3]==0);
 /* Masks include none and one-bit patterns, without releasing old tickets. */
 ui.page=storm_page(GR_STORM);
 for(unsigned bit=0;bit<4;bit++){edit_param(2,-100);edit_param(2,1u<<bit);flush_controls();Q(ga.config.mask==(1u<<bit));}
 edit_param(2,-100);flush_controls();Q(!ga.config.mask&&ga_request(ticket));
 press(B_HOME);render(FS/4/CTL+3);Q(ga.state==GA_PLAYING&&!ga_request(ticket)&&rid(IO_MIDI,0,4,60));
 open_family(FAM_ARP);for(unsigned n=0;n<NPAGES&&cur_page()->graph!=GR_STORM;n++)open_family(FAM_ARP);Q(cur_page()->graph==GR_STORM&&ga.state==GA_PLAYING);

 turn(EN_K1,-1);Q(g2_mailbox.stop_req!=g2_mailbox.stop_ack);render(1);poll_status();Q(ga.state==GA_DRAINING&&!count_storm()&&rid(IO_MIDI,0,4,60));
 midi_event(0x80,4,60,0);for(unsigned i=0;i<8192&&ow_state.state!=OW_OFF;i++)render(1);poll_status();Q(g2_ui.view.state==GA_IDLE);
 /* Physical transport remains transport even while the STORM page is shown. */
 press(B_PLAY);Q(transport_req==1&&ga.state==GA_IDLE);stop_transport();
 /* STOP cannot be starved by full component storage or a config burst. */
 ui_setup();g2_ui.desired.energy=127;for(unsigned k=0;k<4;k++)g2_ui.desired.link[k]=127;g2_play(&g2_ui);flush_controls();
 midi_in_q[mi_w++%MQ]=9u|0x94u<<8|60u<<16|100u<<24;render(1);Q(count_storm()==1);
 uint8_t chord[4]={60,64,67,71};unsigned key=0;
 while(OL_COMPONENTS-ol_state.used_components>=4){Q(candidate(IO_SEQ,key%4,255,key,4,chord));key++;}
 unsigned left=OL_COMPONENTS-ol_state.used_components;if(left)Q(candidate(IO_SEQ,0,255,120,left,chord));Q(comps()==OL_COMPONENTS);
 unsigned owners=reqs();for(unsigned k=0;k<200;k++){g2_ui.desired.energy=k%128;g2_ui.dirty=1;g2_send(&g2_mailbox,&g2_ui);}g2_stop(&g2_mailbox,&g2_ui);render(1);Q(!count_storm()&&reqs()==owners-1&&ow_state.state==OW_DRAIN);
 for(unsigned k=0;k<OL_REQUESTS;k++)if(ol_state.request[k].ticket&&ol_state.request[k].producer==IO_SEQ){
  ol_request_t r=ol_state.request[k];uint8_t notes[4];ol_context_t x={0};x.request=k+1;for(unsigned n=0;n<r.n;n++)notes[n]=ol_component(&x,n)->pitch;
  io_begin(IO_SEQ,&trk[r.track],r.channel,r.key,IO_OFF,r.root);for(unsigned n=0;n<r.n;n++){io_component(notes[n],IO_DISPATCH);trk_note_off(&trk[r.track],notes[n]);}io_end();
 }
 midi_event(0x80,4,60,0);for(unsigned k=0;k<8192&&ow_state.state!=OW_OFF;k++)render(1);Q(ow_state.state==OW_OFF);
 /* Unsafe mode/engine changes retain the A1 fail-closed drain contract. */
 ui_setup();g2_ui.desired.energy=127;for(unsigned k=0;k<4;k++)g2_ui.desired.link[k]=127;g2_play(&g2_ui);flush_controls();midi_in_q[mi_w++%MQ]=9u|0x94u<<8|60u<<16|100u<<24;render(1);trk[1].p[P_VOICE]=V_MONO;render(1);poll_status();Q(g2_ui.view.state==GA_DRAINING||g2_ui.view.state==GA_IDLE);trk[1].p[P_VOICE]=V_POLY;close_all();
 ui_setup();g2_ui.desired.energy=127;for(unsigned k=0;k<4;k++)g2_ui.desired.link[k]=127;g2_play(&g2_ui);flush_controls();midi_in_q[mi_w++%MQ]=9u|0x94u<<8|60u<<16|100u<<24;render(1);trk[1].eng_req=ENGI_SAMPLE;render(8);poll_status();Q(g2_ui.view.state!=GA_PLAYING);close_all();
 /* Saturation/invalid packet and exact state publication, including FAULT. */
 for(unsigned state=0;state<=GA_FAULT;state++){
  ga.state=state;ga.failures=state==GA_FAULT?UINT32_MAX:0;g2_serial=UINT32_MAX;g2_mailbox.request=1;g2_mailbox.status_ready=0;g2_publish();Q(g2_mailbox.status.state==state&&g2_mailbox.status.serial==UINT32_MAX);g2_ui.poll_ms-=100;g2_poll(&g2_mailbox,&g2_ui,fm1_ms);
 }
 ga_config_t old=ga.config;g2_mailbox.packet=(g2_packet_t){old,1,g2_mailbox.stop_req};g2_mailbox.packet.config.energy=128;g2_mailbox.ready=1;g2_consume();Q(ga.config.energy==old.energy);
 {char l[24],v[24];g2_ui.view.stop_ack=0;g2_mailbox.stop_req=0;g2_mailbox.stop_ack=1;g2_line(cur_page(),2,fm1_ms,l,v);Q(!strcmp(v,"STOP PENDING"));g2_mailbox.stop_ack=0;}
 {char l[24],v[24];g2_ui.available=1;g2_ui.view.config=g2_ui.desired;g2_mailbox.ready=1;g2_line(cur_page(),3,fm1_ms,l,v);Q(!strcmp(v,"EDIT PENDING"));g2_mailbox.ready=0;}
 /* Standard header notices still expire/queue while the STORM page is open. */
 ui.page=storm_page(GR_STORM);ui.msg_t=2;str_cpy(ui.msg2,"QUEUED",sizeof ui.msg2);ui_draw_page(0);Q(ui.msg_t==1);ui_draw_page(0);Q(ui.msg_t==60&&!ui.msg2[0]&&!strcmp(ui.msg,"QUEUED"));ui.msg_t=0;
 /* Maximum numerical values, stale/WAIT/invalid statuses and native pixels. */
 for(unsigned scenario=0;scenario<4;scenario++)for(unsigned graph=GR_STORM;graph<=GR_STORM_L2;graph++){
  ui.page=storm_page(graph);g2_ui.available=scenario!=0;g2_ui.view.ms=scenario==2?fm1_ms-2000:fm1_ms;g2_ui.view.state=scenario==3?UINT32_MAX:GA_FAULT;g2_ui.view.failures=UINT32_MAX;
  g2_ui.desired.duration=4*FS;g2_ui.desired.energy=127;
  for(unsigned row=0;row<13;row++){char label[24],value[24];g2_line(cur_page(),row,fm1_ms,label,value);Q(text_w(&AF_S,label)+8+text_w(&AF_S,value)<=224&&H_HEAD+1+15*row+AF_S.h<=240);}
  ui.force=1;ui_draw();
  if(argc>1){char path[512];snprintf(path,sizeof path,"%s/a2-%u-%u.rgb565",argv[1],scenario,graph-GR_STORM);FILE*f=fopen(path,"wb");Q(f);Q(fwrite(host_screen,sizeof host_screen,1,f)==1);fclose(f);}
 }
 printf("A2 UI/integration checks=%u runtime=%zu bridge=%zu fg=%zu\n",checks,sizeof ga,sizeof g2_mailbox,sizeof g2_ui);return 0;
}
