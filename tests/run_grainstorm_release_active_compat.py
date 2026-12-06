#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import argparse,pathlib,subprocess,json
p=argparse.ArgumentParser();p.add_argument('--parent-tree',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];b=a.parent_tree.resolve();o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=b,text=True).strip()=='5cf93468b6c3fc5fdf4909feef8ebc9213bc0e90'
def run(cmd,name,tree=r):
 q=subprocess.run(list(map(str,cmd)),cwd=tree,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert not q.returncode,(name,q.stderr[-2000:]);return q.stdout
body=r'''
#include "hold_no_main.h"
int main(void){
 unsigned ids[]={0,2,3,13,14};
 for(unsigned source=0;source<5;source++)for(unsigned kind=0;kind<4;kind++){
  hold_start();uint64_t h=14695981039346656037ull;
  for(unsigned t=0;t<4;t++){track_t*p=&trk[t];p->p[P_E0]=ids[source];p->p[P_GTYPE]=kind;gr_part_t*g=gr_of(p);memset(g,0,sizeof *g);gr_reset(g,ids[source],gr_stamp(ids[source]));for(unsigned n=0;n<GR_NIDX;n++)gr_build(g,p);}
  for(unsigned n=0;n<8;n++){
   unsigned t=n%4;live(t,60+t,100);render(1);midi_event(0x80,t,60+t,0);
   for(unsigned block=0;block<256;block++){int32_t out[CTL*2];mix_block(out,CTL);h=hash(h,out,sizeof out);uint64_t state=physical_state();h=hash(h,&state,sizeof state);h=hash(h,&ga,sizeof ga);h=hash(h,&gh,sizeof gh);}
  }
  printf("%u/%u PCM/RNG/grain/decoder/ledger/GA/HOLD %016llx\n",ids[source],kind,(unsigned long long)h);close_all();
 }return 0;
}
'''
flags=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-I'+str(o),'-Ibuild/gen','-Ifirmware/src','-Itests','-DFELUCCA_GRAINSTORM_HOLD=1','-DFELUCCA_GRAINSTORM_ALPHA=1','-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1','-fsanitize=address,undefined','-fno-sanitize=signed-integer-overflow,shift','-fno-sanitize-recover=all']
res={}
for name,tree,extra in [('parent',b,[]),('release-off',r,['-DFELUCCA_GRAINSTORM_RELEASE=1'])]:
 s=(tree/'tests/grainstorm_alpha_test.c').read_text();s=s[:s.index('int main(void)')].replace('"ownership_shadow_test.c"','"'+str(tree/'tests/ownership_shadow_test.c')+'"');(o/'grainstorm_alpha_test_no_main.h').write_text(s);(o/'a2_no_main.h').write_text((tree/'tests/grainstorm_a2_test.c').read_text().replace('int main(', 'static int a2_main('));(o/'hold_no_main.h').write_text((tree/'tests/grainstorm_hold_test.c').read_text().replace('int main(void)','static int unused_hold(void)'));(o/'active.c').write_text(body)
 run(flags+extra+[o/'active.c','-lm','-o',o/name],'build-'+name,tree);res[name]=run([o/name],name,tree)
assert res['parent']==res['release-off'];(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print('20 active PRESS/HOLD exact S1 PCM/RNG/grain/decoder/ledger/GA/HOLD histories PASS')
