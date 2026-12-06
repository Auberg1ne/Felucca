#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import argparse,pathlib,subprocess,json,hashlib,statistics
p=argparse.ArgumentParser();p.add_argument('--parent-tree',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];b=a.parent_tree.resolve();o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def run(cmd,name,cwd=r):
 q=subprocess.run(list(map(str,cmd)),cwd=cwd,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert not q.returncode,(name,q.stderr[-3000:]);return q.stdout
body=r'''
#include <time.h>
int main(int argc,char**argv){
 start(V_POLY);song.master_q12=4096;
 for(unsigned t=0;t<4;t++){track_t*p=&trk[t];p->p[P_LEVEL]=100;p->p[P_ATK]=p->p[P_DEC]=p->p[P_REL]=0;p->p[P_SUS]=127;p->p[P_E0]=13;p->p[P_E0+2]=80;p->p[P_E0+3]=100;gr_part_t*g=gr_of(p);memset(g,0,sizeof *g);gr_reset(g,13,gr_stamp(13));for(unsigned i=0;i<GR_NIDX;i++)gr_build(g,p);}
unsigned mode=argc>1?atoi(argv[1]):0;ga.config.energy=127;for(unsigned i=0;i<4;i++)ga.config.link[i]=127;
#if FELUCCA_GRAINSTORM_HOLD
 if(mode==2){Q(gh_request_on());render(1);Q(gh.enabled);}if(argc>100){gh_request_off();return gh_request_on();}
#endif
 uint64_t audio=14695981039346656037ull;unsigned nonzero=0;clock_t begin=clock();
 for(unsigned n=0;n<32768;n++){
  if(n%256==0){unsigned t=n/256%4;midi_in_q[mi_w%MQ]=9u|(0x90u|t)<<8|60u<<16|100u<<24;RING_PUBLISH();mi_w++;}
  if(n%256==128)for(unsigned t=0;t<4;t++)midi_event(0x80,t,60,0);
  int32_t out[CTL*2];mix_block(out,CTL);audio=hash(audio,out,sizeof out);for(unsigned j=0;j<CTL*2;j++)nonzero+=out[j]!=0;Q(!ga.failures);
 }
 Q(nonzero>10000);double elapsed=(double)(clock()-begin)/CLOCKS_PER_SEC;
 uint64_t state=hash(14695981039346656037ull,&ga,sizeof ga);state=hash(state,&ol_state,sizeof ol_state);state=hash(state,gr_rng,sizeof gr_rng);state=hash(state,&mod_seed,sizeof mod_seed);
 printf("{\"audio\":\"%016llx\",\"state\":\"%016llx\",\"seconds\":%.9f,\"attempts\":%u,\"admissions\":%u}\n",(unsigned long long)audio,(unsigned long long)state,elapsed,ga.attempts,ga.accepted);return 0;
}
'''
flags=['cc','-Os','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests','-DFELUCCA_GRAINSTORM_ALPHA=1','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1','-fstack-usage']
res={}
for name,tree,extra in [('parent',b,[]),('off',r,[]),('hold',r,['-DFELUCCA_GRAINSTORM_HOLD=1'])]:
 s=(tree/'tests/grainstorm_alpha_test.c').read_text();s=s[:s.index('int main(void)')].replace('"ownership_shadow_test.c"','"'+str(tree/'tests/ownership_shadow_test.c')+'"');src=o/(name+'.c');src.write_text(s+body)
 run(flags+extra+[src,'-lm','-o',o/name],'build-'+name,cwd=tree)
 res[name]={'sections':run(['size','-A',o/name],'size-'+name),'symbols':run(['nm','-S','--size-sort',o/name],'symbols-'+name),'runs':[]}
 for i in range(3):res[name]['runs'].append(json.loads(run([o/name,'1'],'timing-'+name+'-'+str(i))))
 for row in res[name]['runs']:assert {k:v for k,v in row.items() if k!='seconds'}=={k:v for k,v in res['parent']['runs'][0].items() if k!='seconds'}
 res[name]['median_seconds']=statistics.median(v['seconds'] for v in res[name]['runs'])
 for sec in ['.text','.rodata','.data']:
  path=o/(name+sec);run(['objcopy','-O','binary','--only-section='+sec,o/name,path],'bytes-'+name+sec);res[name][sec+'_sha256']=hashlib.sha256(path.read_bytes()).hexdigest()
 if name=='off':
  for sec in ['.text','.rodata','.data']:assert res[name][sec+'_sha256']==res['parent'][sec+'_sha256']
res['active']=[json.loads(run([o/'hold','2'],'active-'+str(i))) for i in range(3)]
res['paired_timings']=[{name:json.loads(run([o/name,'1'],'paired-'+str(i)+'-'+name)) for name in (['parent','hold'] if i%2 else ['hold','parent'])} for i in range(7)]
res['stack']={p.name:p.read_text() for p in o.glob('*.su')}
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print('Default-off sections and active HOLD-OFF PCM/RNG/ownership state exact; native timings/resources recorded')
