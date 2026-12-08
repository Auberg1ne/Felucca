#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Actual joined/fallback allocator/render paths with A2 command packets."""
import argparse,pathlib,subprocess,json,hashlib
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);p.add_argument('--midpoint',action='store_true');a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def run(cmd,name):
 q=subprocess.run(list(map(str,cmd)),cwd=r,capture_output=True,text=True,timeout=600);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert not q.returncode,(name,q.stderr);return q.stdout
prefix=(r/'tests/grainstorm_t1_cpu2_test.c').read_text().split('#define main hostsim_main')[0].replace('"c1_host.h"','"'+str(r/'tests/c1_host.h')+'"')
s=(r/'tests/grainstorm_alpha_test.c').read_text();s=s[:s.index('int main(void)')].replace('"ownership_shadow_test.c"','"'+str(r/'tests/ownership_shadow_test.c')+'"')
s+=r'''
int main(int argc,char**argv){
 Q(argc==6);failure=atoi(argv[1]);setenv("C1_MASK",argv[2],1);start(atoi(argv[3]));close_all();memset(&ga,0,sizeof ga);memset(&g2_mailbox,0,sizeof g2_mailbox);memset(&g2_ui,0,sizeof g2_ui);
 g2_init(&g2_ui);g2_ui.desired.energy=127;g2_ui.desired.duration=4*FS;for(unsigned i=0;i<4;i++){g2_ui.desired.link[i]=127;g2_ui.desired.relation[i]=atoi(argv[4]);g2_ui.desired.interval[i]=7;g2_ui.desired.focus[i]=127;g2_ui.desired.motion=64;g2_ui.desired.chaos=64;g2_ui.desired.space=64;}
 song.master_q12=4096;
 for(unsigned t=0;t<4;t++){track_t*p=&trk[t];p->p[P_LEVEL]=100;p->p[P_E0]=13;gr_part_t*g=gr_of(p);memset(g,0,sizeof *g);gr_reset(g,13,gr_stamp(13));for(unsigned i=0;i<GR_NIDX;i++)gr_build(g,p);}
 ga_config_t frozen={0};g2_play(&g2_ui);unsigned nonzero=0;uint64_t h=14695981039346656037ull;
 for(unsigned b=0;b<1024;b++){
  if(b==6)Q(ge_request_trigger((unsigned)atoi(argv[5]))==GE_ACCEPTED); if(b==7)Q(ge.id==(unsigned)atoi(argv[5]));
  if(b==8){Q(gh_request_on());Q(gp_request_on());} if(b==10)midi_in_q[mi_w++%MQ]=9u|0x94u<<8|60u<<16|100u<<24;
  if(b==30)midi_in_q[mi_w++%MQ]=9u|0x94u<<8|62u<<16|100u<<24;
  if(b==32)midi_in_q[mi_w++%MQ]=8u|0x84u<<8|62u<<16;
  if(b==50)Q(gp.events>0);
  if(b==60)Q(gb_send(&g2_mailbox,&g2_ui,GB_CAPTURE,0)==GB_NONE);
  if(b==61)Q(gb.valid==1&&gb.result==GB_OK);
  if(b==65){g2_ui.desired.energy=96;g2_ui.desired.motion=96;g2_ui.desired.space=96;g2_ui.dirty=1;}
  if(b==70)Q(gb_send(&g2_mailbox,&g2_ui,GB_CAPTURE,1)==GB_NONE);
  if(b==74){gy.edit[0]=(gy_step_t){GY_MORPH,0,1,0};gy.edit[2]=(gy_step_t){GY_GESTURE,(uint8_t)atoi(argv[5]),0,0};gy.edit[7]=(gy_step_t){GY_WAIT,0,0,0};}
  if(b==75)Q(gx_send(&g2_mailbox,&g2_ui,GB_SCORE_START,0,0)==GB_NONE);
  if(b==76)Q(gb.result==GB_OK&&gb.valid==3&&gx.active&&gy.active);
  if(b==12){Q(gh.enabled&&gh.valid);} if(b==90){gh_request_off();} if(b==100&&(failure&1))Q(gx_send(&g2_mailbox,&g2_ui,GB_MORPH_EDIT,24,(uint16_t)(int16_t)-15)==GB_NONE);
  if(b==150)Q(gx.active==!(failure&1)&&gy.active==!(failure&1));
  if(b==200){frozen=ga.config;Q(gb_send(&g2_mailbox,&g2_ui,GB_CLEAR,0)==GB_NONE);g2_play(&g2_ui);g2_send(&g2_mailbox,&g2_ui);g2_stop(&g2_mailbox,&g2_ui);}
  if(b==210)Q(gb.valid==3&&!g2_ui.memory_pending&&!g2_ui.morph_stop&&!gy.active&&g2_config_equal(&ga.config,&frozen));
  if(b==210)Q(!count_storm()&&rid(IO_MIDI,0,4,60)&&ow_state.state==OW_DRAIN);
  if(b==220)midi_event(0x80,4,60,0);
  if(b==500)Q(ow_state.state==OW_OFF&&ga.state==GA_IDLE);
  g2_poll(&g2_mailbox,&g2_ui,b*100u);int32_t out[CTL*2];mix_block(out,CTL);h=hash(h,out,sizeof out);for(unsigned j=0;j<CTL*2;j++)nonzero+=out[j]!=0;Q(!ga.failures);valid();
 }
 Q(nonzero>0);Q(!ge.id&&!ge_mail.ready);Q(g2_mailbox.stop_req==g2_mailbox.stop_ack&&ga.state==GA_IDLE&&g2_ui.available&&g2_ui.view.state==GA_IDLE);
 printf("P1.1 CPU2 %016llx admitted=%u serial=%u\n",(unsigned long long)h,ga.accepted,g2_serial);return 0;
}
'''
if a.midpoint:
 s=s.replace('b<1024','b<2600').replace('b==200','b==1600').replace('b==210','b==1610').replace('b==220','b==1620').replace('b==500','b==2300')
 s=s.replace('if(b==100&&(failure&1))','if(0)').replace('Q(gx.active==!(failure&1)&&gy.active==!(failure&1))','Q(gx.active&&gy.active)')
 s=s.replace('g2_ui.desired.energy=96;','g2_ui.desired.target[0]=2;g2_ui.desired.interval[0]=-7;g2_ui.desired.energy=96;')
 s=s.replace('  if(b==150)', '  if(b==800)Q(gy.active&&gx.midpoint&&gx.active&&ga.config.target[0]==2&&ga.config.interval[0]==-7);\n  if(b==150)')
(o/'cpu2.c').write_text(prefix+s)
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests','-DFELUCCA_GRAINSTORM_SEQUENCE=1','-DFELUCCA_GRAINSTORM_MORPH=1','-DFELUCCA_GRAINSTORM_MEMORY=1','-DFELUCCA_GRAINSTORM_CONDUCTING=1','-DFELUCCA_GRAINSTORM_SPACE=1','-DFELUCCA_GRAINSTORM_CHAOS=1','-DFELUCCA_GRAINSTORM_MOTION=1','-DFELUCCA_GRAINSTORM_CONDUCTOR=1','-DFELUCCA_GRAINSTORM_COUNTERPOINT=1','-DFELUCCA_GRAINSTORM_RELEASE=1','-DFELUCCA_GRAINSTORM_HOLD=1','-DFELUCCA_GRAINSTORM_ALPHA=1','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1','-fsanitize=address,undefined','-fno-sanitize=signed-integer-overflow,shift','-fno-sanitize-recover=all']
run(f+[o/'cpu2.c','-pthread','-lm','-o',o/'cpu2'],'build');res={}
for mode in range(4):
 for fault in range(4):
  for mask in ['auto','rot','5']:
   for relation in range(3):
    for focus in ([1] if a.midpoint else [1,2,3,4,5,6]):
     name=f'{mode}-{fault}-{mask}-{relation}-{focus}';s=run([o/'cpu2',str(fault),mask,str(mode),relation,focus],name);assert run([o/'cpu2',str(fault),mask,str(mode),relation,focus],name+'-replay')==s;res[name]=s
(o/'results.json').write_text(json.dumps({'cases':res,'generated_source_sha256':hashlib.sha256((o/'cpu2.c').read_bytes()).hexdigest()},indent=2)+'\n');print(str(len(res))+' SEQUENCE actual CPU2/fallback histories + exact replay PASS; midpoint='+str(a.midpoint))
