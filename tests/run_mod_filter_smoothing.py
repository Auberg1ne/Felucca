#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import pathlib,subprocess,os,argparse,json,statistics
root=pathlib.Path(__file__).resolve().parents[1];p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);p.add_argument('--base-tree',required=True,type=pathlib.Path);a=p.parse_args();o=a.out.resolve();o.mkdir(exist_ok=True,parents=True);os.chdir(root)
assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=a.base_tree,text=True).strip()=='845edaac312aff0d3039c58002da37b3f275ef7e'
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests','-fsanitize=address,undefined','-fno-sanitize-recover=all']
for t in ['mod_filter_smoothing_test','mod_filter_smoothing_probe','grain_filter_transition_test']:
 subprocess.run(f+[f'tests/{t}.c','-lm','-o',str(o/t)],check=True);subprocess.run([str(o/t)],check=True)
s=(root/'tests/dualcore_test.c').read_text().replace('    t->p[P_ITYPE] =','    if(e==ENGI_GRAIN){t->mw=127;t->p[P_GTYPE]=0;t->p[P_GRC]=100;t->p[P_SPRD]=127;t->p[P_M1SRC]=MS_LFO;t->p[P_M1DST]=5;t->p[P_M1AMT]=32;t->p[P_M2SRC]=MS_LFO;t->p[P_M2DST]=2;t->p[P_M2AMT]=32;t->p[P_M3SRC]=MS_MODW;t->p[P_M3DST]=26;t->p[P_M3AMT]=32;}\n    t->p[P_ITYPE] =',1)
(o/'cpu2.c').write_text(s)
subprocess.run(f+['-fno-sanitize=signed-integer-overflow,shift','-DFELUCCA_GRAIN_ONLY=0',str(o/'cpu2.c'),'-lm','-pthread','-o',str(o/'cpu2')],check=True)
subprocess.run([str(o/'cpu2')],env={**os.environ,'SCENE':'GRAIN'},check=True)
s=(root/'tests/granular_quality_test.c').read_text().replace('  gr_part_t*g=gr_of(t);',"""  if(getenv("SMOOTH_ROUTES")){t->mw=127;t->p[P_LRATE]=127;t->p[P_M1SRC]=MS_LFO;t->p[P_M1DST]=2;t->p[P_M1AMT]=32;t->p[P_M2SRC]=MS_MODW;t->p[P_M2DST]=26;t->p[P_M2AMT]=32;t->p[P_M3SRC]=MS_LFO;t->p[P_M3DST]=5;t->p[P_M3AMT]=32;}
  gr_part_t*g=gr_of(t);""",1)
(o/'pcm.c').write_text(s)
for name,extra in [('pcm-base',[f'-DGRANULAR_QUALITY_UI_SOURCE="{a.base_tree.resolve()}/tests/ui_test.c"']),('pcm-new',[])]:
 subprocess.run(f+['-fno-sanitize=signed-integer-overflow,shift','-DGRANULAR_QUALITY_LEGACY_SHORT_PROBE=1']+extra+[str(o/'pcm.c'),'-lm','-o',str(o/name)],check=True)
checks=0
for amount in [0,25,50,100]:
 for kind in range(4):
  for case in range(6):
   results=[]
   for binary in ['pcm-base','pcm-new']:
    path=o/(binary+'.pcm');r=subprocess.run([str(o/binary),str(kind),str(case),str(path)],env={**os.environ,'GRC_VALUE':str(amount)},capture_output=True,text=True);assert r.returncode==0,(binary,r.stderr);results.append((r.stdout,path.read_bytes()))
   assert results[0]==results[1],(amount,kind,case);checks+=1
print(checks,'exact baseline PCM/state pairs: all four personalities/C0/25/50/100, including four tracks',flush=True)
for kind in range(4):
 records=[]
 for binary in ['pcm-base','pcm-new']:
  path=o/(binary+'.pcm');r=subprocess.run([str(o/binary),str(kind),'4',str(path)],env={**os.environ,'GRC_VALUE':'50','SMOOTH_ROUTES':'1'},capture_output=True,text=True);assert r.returncode==0,r.stderr;records.append((json.loads(r.stdout),path.read_bytes()))
 for key in ['rng_draws','admitted','reverse_admitted','max_load_q16','max_active']:assert records[0][0][key]==records[1][0][key],(kind,key)
 assert records[0][1]!=records[1][1],kind
print('Four active smoothing comparisons: intended PCM differences; RNG/admission/decoder load signatures unchanged',flush=True)
s=(root/'tests/grain_sparkle_bench.c').read_text().replace('t->p[P_GTYPE]=type;','t->p[P_GTYPE]=type;t->p[P_VOICE]=V_POLY;')
s=s.replace('if(k<tracks)trk_note_on(t,48+2*k,100);','''t->p[P_GCUT]=-25;t->p[P_GRES]=64;
 if(getenv("FILTER_ROUTES")){t->mw=127;t->p[P_LRATE]=127;t->p[P_M1SRC]=MS_LFO;t->p[P_M1DST]=2;t->p[P_M1AMT]=32;t->p[P_M2SRC]=MS_MODW;t->p[P_M2DST]=26;t->p[P_M2AMT]=32;t->p[P_M3SRC]=MS_LFO;t->p[P_M3DST]=5;t->p[P_M3AMT]=32;t->p[P_SPRD]=127;}
 if(k<tracks)for(unsigned j=0;j<2;j++)trk_note_on(t,24+2*k+j*7,100);''')
(o/'bench.c').write_text(s)
f=['cc','-O2','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-fstack-usage','-Ibuild/gen','-Ifirmware/src','-Itests']
for n,e in [('base',[f'-DSPARKLE_UI_SOURCE="{a.base_tree.resolve()}/tests/ui_test.c"']),('new',[])]:subprocess.run(f+e+[str(o/'bench.c'),'-lm','-o',str(o/n)],check=True)
subprocess.run(['size',str(o/'base'),str(o/'new')],check=True)
results={}
for tracks in [1,4]:
 for active in [0,1]:
  for binary in ['base','new']:
   env=dict(os.environ)
   if active:env['FILTER_ROUTES']='1'
   r=[subprocess.check_output([str(o/binary),'0',str(tracks),'0'],env=env,text=True).split() for _ in range(3)]
   assert len({tuple(x[1:]) for x in r})==1
   results[f'{tracks}-{active}-{binary}']=[statistics.median(float(x[0]) for x in r),*r[0][1:]]
  if not active:assert results[f'{tracks}-0-base'][1:]==results[f'{tracks}-0-new'][1:]
(o/'bench.json').write_text(json.dumps(results,indent=2)+'\n');print(json.dumps(results,indent=2))
