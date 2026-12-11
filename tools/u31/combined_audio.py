#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""ASan differential FX/filter histories; inherited signed-shift DSP is not UBSan-qualified."""
import argparse,pathlib,json,subprocess,os,hashlib
p=argparse.ArgumentParser();p.add_argument('--parent-tree',type=pathlib.Path,required=True);p.add_argument('--compat',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[2];o=a.out.resolve();assert not o.exists();o.mkdir(parents=True)
cmd=json.loads((a.compat/'pcm-build-on-command.json').read_text());flags=[x for x in cmd[:-4] if not x.startswith(('-fsanitize','-fno-sanitize','-DGRANULAR_QUALITY_UI_SOURCE'))]+['-fsanitize=address','-fno-sanitize-recover=all']
# Test-only injection; production files and original goldens remain untouched.
s=(r/'tests/granular_quality_test.c').read_text();needle=' FILE*f=fopen(argv[3],"wb");';assert needle in s
s=s.replace(needle,''' for(unsigned k=0;k<tracks;k++){
  track_t*t=&trk[k];t->p[P_ITYPE]=atoi(getenv("U31_FX_CASE"));t->p[P_IMIX]=80;
  t->p[P_IA]=64;t->p[P_IB]=96;t->p[P_IC]=96;t->p[P_DIST]=32;
  t->p[P_CHOR]=24;t->p[P_DLY]=48;t->p[P_REV]=32;
  t->p[P_GCUT]=atoi(getenv("U31_CUT"));t->p[P_GRES]=96;
 }
'''+needle,1)
needle=' REQUIRE(!fclose(f));';assert needle in s
# Hold the selected bipolar value through the fixture's live per-block updates.
old='if(scenario==4||scenario==5)for(unsigned p=0;p<tracks;p++)trk[p].p[P_GCUT]=(int[]){0,-1,-25,-50,0,1,25,50}[b/32%8];'
assert old in s
s=s.replace(old,'for(unsigned p=0;p<tracks;p++)trk[p].p[P_GCUT]=atoi(getenv("U31_CUT"));')
s=s.replace(needle,''' const uint8_t*regions[]={ (const uint8_t*)&fx,(const uint8_t*)ins,(const uint8_t*)dly_buf,(const uint8_t*)cho_buf,(const uint8_t*)rev_comb,(const uint8_t*)&rev_u };
 const unsigned lengths[]={sizeof fx,sizeof ins,sizeof dly_buf,sizeof cho_buf,sizeof rev_comb,sizeof rev_u};
 for(unsigned k=0;k<6;k++)for(unsigned j=0;j<lengths[k];j++)field(regions[k][j]);
'''+needle,1);(o/'combined.c').write_text(s)
def run(c,n,tree=r,env=None):
 q=subprocess.run(list(map(str,c)),cwd=tree,capture_output=True,text=True,env=env,timeout=900);(o/(n+'.log')).write_text(q.stdout+q.stderr);(o/(n+'-command.json')).write_text(json.dumps(list(map(str,c))));assert q.returncode==0,(n,q.stderr[-1500:]);return q.stdout
for name,tree in [('parent',a.parent_tree.resolve()),('on',r)]:
 run(flags+['-DGRANULAR_QUALITY_UI_SOURCE="'+str(tree/'tests/ui_test.c')+'"',o/'combined.c','-lm','-o',o/name],'build-'+name,tree)
result={'policy':'ASan differential only; inherited DSP signed-shift UBSan issue remains open','pairs':{}}
for effect in range(9):
 for cut in [-50,0,50]:
  pair=[]
  for name in ['parent','on']:
   data=o/(name+'.pcm');q=run([o/name,'0','5',data],f'{name}-fx{effect}-cut{cut}',env={**os.environ,'U31_FX_CASE':str(effect),'U31_CUT':str(cut),'GRC_VALUE':'50'})
   pair.append((q,hashlib.sha256(data.read_bytes()).hexdigest()))
  assert pair[0]==pair[1];result['pairs'][f'{effect}/{cut}']={'record':json.loads(pair[0][0]),'sha256':pair[0][1]}
(o/'results.json').write_text(json.dumps(result,indent=2)+'\n');print('PASS:27 four-track FX+LP/dry/HP PCM/grain/RNG/admission/FX-state pairs; ASan')
